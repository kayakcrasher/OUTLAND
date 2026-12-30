// LAN stage 2 (docs/lan-npcs.md): two games on one island, each with its own player, told of each other only
// through the messages a LAN game sends (encoded, decoded, and one in twenty lost). Near both players the same
// people and the same cars must be in the same places; without the messages (the first run) they are not.
// The two games are two processes in step, as they are two machines in life.
#include "support/InstalledWorld.hpp"
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/game/ai/BattleRoyaleBots.hpp"
#include "outland/game/ai/BotDrivers.hpp"
#include "outland/game/lan/LanPeople.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/mafia/Mafio.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raymath.h>
#ifndef _WIN32
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>
using namespace outland;
namespace {
std::string who;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL (%s): %s\n", who.c_str(), what.c_str()); ++failures; }
}
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct Game {
    world::VerdaRegion region{true};
    game::vehicles::VehicleRegistry types;
    std::unique_ptr<game::vehicles::VehicleSystem> cars;
    characters::NpcSystem npcs;
    game::life::LifeSimulation life;
    game::ai::BattleRoyaleBots bots;
    game::ai::BotDrivers drivers;
    game::mafia::Mafio mafio;
    game::lan::LanPeople people;
    game::ai::BotWorld bot_world;
    std::uint8_t slot{0};
    Vector3 feet{};
    int most_bytes{0};

    bool load() {
        if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) return false;
        std::string error;
        if (!types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error)) return false;
        cars = std::make_unique<game::vehicles::VehicleSystem>(types);
        cars->reconcile(region);
        life.build(region, nullptr);
        life.bind_vehicles(cars.get(), &region);
        bot_world.environment.line_of_sight = [](Vector3, Vector3) { return true; };
        bot_world.environment.move = [](Vector3, Vector3 to) { return to; };
        return true;
    }
    void begin(game::life::WorldClock clock) {
        people.clear();
        npcs.reset_session();
        life.reset(npcs, game::life::WorldClock::at(0, 9, 30));
        life.set_clock(clock);
        if (mafio.active()) mafio.clear(bots, drivers, *cars);
        bots.clear();
        mafio.start(life.places(), region, bots, 77);
        bots.sync_bodies(npcs, nullptr);
    }
    game::lan::PeopleWorld world() { return {&life, npcs, &bots, *cars, region, nullptr}; }
    void step(double now, float dt, Vector3 other, bool together) {
        std::vector<game::lan::Companion> others;
        if (together) others.push_back({static_cast<std::uint8_t>(1 - slot), other});
        step(now, dt, others);
    }
    void step(double now, float dt, const std::vector<game::lan::Companion>& others) {
        cars->update(dt, {}, region, feet, false);
        characters::NpcContext context;
        context.player_position = feet;
        npcs.update(dt, context, region);
        life.update(dt, feet, npcs);
        auto w = world();
        people.update(now, dt, slot, feet, others, w);
        game::mafia::MafioFrame frame;
        frame.dt = dt; frame.now = now; frame.player_feet = feet;
        for (const auto& o : others) frame.others.push_back({900000 + o.slot, o.feet, {}, true, false});
        mafio.update(frame, bots, bot_world, drivers, *cars, region);
        bots.sync_bodies(npcs, nullptr);
    }
};
Game me;
Vector3 other{};
double now = 0;
int line = -1;
std::uint32_t luck = 1;

// Say this, and hear what the other game says at the same step.
std::vector<std::uint8_t> exchange(const std::vector<std::uint8_t>& mine) {
    const auto all = [](auto call, auto* data, std::size_t size) {
        for (std::size_t at = 0; at < size;) {
            const auto n = call(line, data + at, size - at);
            if (n <= 0) {std::printf("FAIL (%s): the other game has gone\n", who.c_str()); std::exit(1);}
            at += static_cast<std::size_t>(n);
        }
    };
    std::uint32_t size = static_cast<std::uint32_t>(mine.size());
    all(::write, reinterpret_cast<const char*>(&size), sizeof size);
    all(::write, reinterpret_cast<const char*>(mine.data()), mine.size());
    all(::read, reinterpret_cast<char*>(&size), sizeof size);
    std::vector<std::uint8_t> theirs(size);
    all(::read, reinterpret_cast<char*>(theirs.data()), theirs.size());
    return theirs;
}
template <class T> std::vector<T> exchange(const std::vector<T>& mine) {
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(mine.data());
    const auto heard = exchange(std::vector<std::uint8_t>(bytes, bytes + mine.size() * sizeof(T)));
    std::vector<T> out(heard.size() / sizeof(T));
    std::memcpy(static_cast<void*>(out.data()), heard.data(), heard.size());
    return out;
}
struct Person { int resident, bot; Vector3 at; };
struct Seen { int people{0}, strangers{0}, gangs{0}, gang_strangers{0}, cars{0}, moved{0}; };
// Everybody one game shows near both players who is not (within `slack`) in the same place in the other.
void compare(Seen& out) {
    constexpr float slack = 3;
    std::vector<Person> mine;
    for (const auto& actor : me.npcs.actors())
        if ((actor.resident >= 0 || actor.bot >= 0) && !actor.hidden) mine.push_back({actor.resident, actor.bot, actor.position});
    std::vector<Vector3> cars;
    for (const auto& v : me.cars->vehicles()) cars.push_back(v.position);
    const auto theirs = exchange(mine);
    const auto their_cars = exchange(cars);
    const auto look = [&](const std::vector<Person>& x, const std::vector<Person>& y) {
        for (const auto& p : x) {
            if (flat(p.at, me.feet) > 90 || flat(p.at, other) > 90) continue;
            const bool same = std::any_of(y.begin(), y.end(), [&](const Person& q) { return q.resident == p.resident && q.bot == p.bot && flat(p.at, q.at) < slack; });
            if (p.bot >= 0) {++out.gangs; out.gang_strangers += !same;}
            else {++out.people; out.strangers += !same;}
        }
    };
    look(mine, theirs); look(theirs, mine);
    check(cars.size() == their_cars.size(), "the same vehicles on both islands");
    for (std::size_t i = 0; i < cars.size() && i < their_cars.size(); ++i) {
        const auto near = [&](Vector3 p) { return flat(p, me.feet) < 150 && flat(p, other) < 150; };
        if (!near(cars[i]) && !near(their_cars[i])) continue;
        ++out.cars; out.moved += flat(cars[i], their_cars[i]) > 5;
    }
}
constexpr float dt = .05F;
Seen run(int seconds, bool together, Vector3 a_walk = {}, Vector3 b_walk = {}, bool look = true) {
    Seen seen;
    for (int k = 0; k < seconds * 20; ++k) {
        now += dt;
        const Vector3 mine = me.slot ? b_walk : a_walk, theirs = me.slot ? a_walk : b_walk;
        me.feet = Vector3Add(me.feet, Vector3Scale(mine, dt));
        other = Vector3Add(other, Vector3Scale(theirs, dt));
        // (A PC beside a phone: Anna's game takes three steps to Ben's one.)
        if (me.slot == 0) for (int n = 2; n >= 0; --n) me.step(now - n * dt / 3, dt / 3, other, together);
        else me.step(now, dt, other, together);
        std::vector<std::uint8_t> said;
        auto world = me.world();
        if (net::People people; together && me.people.snapshot(people, now, world)) {
            said = net::encode(people);
            me.most_bytes = std::max(me.most_bytes, static_cast<int>(said.size()));
        }
        const auto heard = exchange(said);
        luck = luck * 1664525U + 1013904223U;
        if (!heard.empty() && (luck >> 8) % 20 != 0) {   // (one in twenty is lost on the way)
            net::People people;
            check(net::decode(heard, people), "the people cross the network");
            me.people.received(static_cast<std::uint8_t>(1 - me.slot), people, now, world);
        }
        if (look && k % 20 == 19) compare(seen);
    }
    return seen;
}
void say(const char* when, const Seen& s) {
    if (me.slot == 0) std::printf("%s: islanders %d of %d not in the same place, gangs %d of %d, cars %d of %d\n", when, s.strangers, s.people, s.gang_strangers, s.gangs, s.moved, s.cars);
}

// Four in one street, each game hearing the other three (as 60, 20, 30 and 20 steps a second).
constexpr int crowd_size = 4;
int crowd(const std::array<int, crowd_size>& peers) {
    static constexpr std::array<Vector3, crowd_size> stand{{{0, 0, 0}, {25, 0, 10}, {60, 0, 0}, {-20, 0, 40}}};
    static constexpr std::array<Vector3, crowd_size> walk{{{1, 0, 0}, {0, 0, 0}, {-3, 0, 0}, {2, 0, -1}}};
    static constexpr std::array<int, crowd_size> parts{3, 1, 2, 1};
    who = "player " + std::to_string(me.slot);
    me.begin(game::life::WorldClock::at(0, 12, 10));
    std::array<Vector3, crowd_size> feet = stand;
    now = 0; luck = 7 + me.slot;
    Seen seen;
    int doubled = 0;
    const auto each = [&](auto call) { for (int i = 0; i < crowd_size; ++i) if (i != me.slot) {line = peers[static_cast<std::size_t>(i)]; call(i);} };
    for (int k = 0; k < 30 * 20; ++k) {
        now += dt;
        std::vector<game::lan::Companion> others;
        for (int i = 0; i < crowd_size; ++i) {
            auto& f = feet[static_cast<std::size_t>(i)];
            f = Vector3Add(f, Vector3Scale(walk[static_cast<std::size_t>(i)], dt));
            if (i != me.slot) others.push_back({static_cast<std::uint8_t>(i), f});
        }
        me.feet = feet[me.slot];
        const int n = parts[me.slot];
        for (int i = n - 1; i >= 0; --i) me.step(now - i * dt / static_cast<float>(n), dt / static_cast<float>(n), others);
        std::vector<std::uint8_t> said;
        auto world = me.world();
        if (net::People people; me.people.snapshot(people, now, world)) {
            said = net::encode(people);
            me.most_bytes = std::max(me.most_bytes, static_cast<int>(said.size()));
        }
        each([&](int i) {
            const auto heard = exchange(said);
            luck = luck * 1664525U + 1013904223U;
            net::People people;
            if (!heard.empty() && (luck >> 8) % 20 != 0 && net::decode(heard, people)) me.people.received(static_cast<std::uint8_t>(i), people, now, world);
        });
        if (k < 8 * 20 || k % 20 != 19) continue;
        // Everybody against everybody; and nobody is run by two games.
        std::vector<int> mine;
        for (const auto& a : me.npcs.actors()) if (a.resident >= 0 && !a.mirrored && !a.hidden) mine.push_back(a.resident);
        each([&](int i) {
            other = feet[static_cast<std::size_t>(i)];
            compare(seen);
            for (const int id : exchange(mine)) doubled += std::find(mine.begin(), mine.end(), id) != mine.end();
        });
    }
    std::printf("four in one street, %s: islanders %d of %d not in the same place, cars %d of %d, %d run by two games, %d bytes at most\n",
                who.c_str(), seen.strangers, seen.people, seen.moved, seen.cars, doubled, me.most_bytes);
    check(seen.people > 500 && seen.cars > 200, "there are people and cars about");
    check(seen.strangers * 50 < seen.people, "four players see the same islanders");
    check(seen.moved * 25 < seen.cars, "four players see the same cars");
    check(doubled * 50 < seen.people, "each islander is run by one game");
    check(me.most_bytes <= 1200, "a snapshot fits one Wi-Fi packet");
    return failures ? 1 : 0;
}

int play() {
    // The host began at half past nine; the other comes in a while later, on the host's clock.
    const auto morning = game::life::WorldClock::at(0, 9, 30);
    const auto both_begin = [&] {
        now = 0;
        me.begin(morning);
        me.feet = me.slot ? Vector3{25, 0, 10} : Vector3{};
        other = me.slot ? Vector3{} : Vector3{25, 0, 10};
        if (me.slot == 0) for (int k = 0; k < 400; ++k) me.step(now = k * dt, dt, {}, false);
        now = 20;
        const auto clock = exchange(std::vector<double>{me.life.clock().minutes});
        if (me.slot == 1) me.life.set_clock(game::life::WorldClock{clock.at(0)});
    };
    both_begin();
    run(8, false, {}, {}, false);
    const auto apart = run(20, false);
    say("two games that say nothing of their people (as before)", apart);
    check(apart.people > 100 && apart.strangers * 4 > apart.people, "without the messages they differ (or this test proves nothing)");

    both_begin();
    run(8, true, {}, {}, false);
    const auto together = run(25, true);
    say("the same, sharing them", together);
    check(together.people > 100 && together.cars > 100, "there are people and cars about");
    check(together.strangers * 50 < together.people, "the same islanders in the same places");
    check(together.moved * 25 < together.cars, "the same cars in the same places");

    // Down at the Verda gang's corner.
    const auto spot = [&](Vector3 anna, Vector3 ben) {me.feet = me.slot ? ben : anna; other = me.slot ? anna : ben;};
    spot({80, 0, 178}, {106, 0, 150});
    run(8, true, {}, {}, false);
    const auto gang = run(15, true);
    say("by the Verda gang", gang);
    check(gang.gangs > 50 && gang.gang_strangers * 50 <= gang.gangs, "the same gang members in the same places");
    spot({}, {25, 0, 10});
    run(8, true, {}, {}, false);

    // One walks off down the street and back past the other: whoever is nearer runs them, and nobody jumps.
    const auto parting = run(20, true, {}, {8, 0, 0});
    const auto meeting = run(25, true, {}, {-8, 0, 0});
    say("walking apart", parting);
    say("and back past each other", meeting);
    check(parting.strangers * 20 <= std::max(20, parting.people) && meeting.strangers * 20 < meeting.people, "still the same people as they part and meet");

    // Ben's phone stands still for four seconds (a call, another app): Anna's game carries on with everybody,
    // and when he is back they are the same people again.
    for (int k = 0; k < 4 * 20; ++k) {
        now += dt;
        if (me.slot == 1) continue;
        me.step(now, dt, other, true);
        net::People unheard;
        auto world = me.world();
        (void)me.people.snapshot(unheard, now, world);
    }
    run(2, true, {}, {}, false);
    const auto back = run(10, true);
    say("two seconds after one's phone stood still for four", back);
    check(back.people > 50 && back.strangers * 50 <= back.people && back.moved * 25 <= std::max(25, back.cars), "the same people again after a pause");

    // B shoots at somebody A's game runs.
    int victim = -1;
    net::PersonHit hit;
    if (me.slot == 1) {
        std::uint8_t whose = 9;
        for (const auto& r : me.life.residents()) if (r.mirrored && r.alive && me.people.owner(r.id, -1, whose, hit)) {victim = r.id; break;}
        check(victim >= 0 && whose == 0 && hit.id == victim, "somebody A's game runs");
        hit.amount = 500; hit.from = me.feet;
    }
    const auto heard = exchange(net::encode(hit));
    if (me.slot == 0) {
        check(net::decode(heard, hit), "the hit crosses the network");
        victim = hit.id;
        auto world = me.world();
        check(me.people.struck(hit, now, "BEN", world), "it kills them there");
    }
    run(3, true, {}, {}, false);
    if (victim >= 0) check(!me.life.residents()[static_cast<std::size_t>(victim)].alive, "dead in both games");
    // What became of them, for those too far away to see.
    if (me.slot == 0) {
        const auto fates = me.people.take_fates(me.life);
        check(std::any_of(fates.begin(), fates.end(), [&](const net::Fate& f) { return f.resident == victim && f.kind == net::FateKind::Dead; }), "A tells the others");
    } else {
        const net::Fate fate{static_cast<std::uint16_t>((victim + 700) % 1800), net::FateKind::Dead, 0, {}};
        net::Fate told;
        check(net::decode(net::encode(fate), told), "a fate crosses the network");
        auto world = me.world();
        me.people.apply(told, world);
        check(!me.life.residents()[fate.resident].alive, "a death told is a death here");
    }
    // A game of one's own after the LAN game: people about where the friend stood, too.
    me.life.set_companions({Vector3Add(me.feet, {25, 0, 10})});
    me.begin(morning);
    other = Vector3Add(me.feet, {25, 0, 10});
    for (int k = 0; k < 40; ++k) me.life.update(dt, me.feet, me.npcs);
    const auto& people = me.life.residents();
    check(std::any_of(people.begin(), people.end(), [&](const auto& r) { return r.physical && flat(r.body, other) < flat(r.body, me.feet); }),
          "nobody is missing where a friend stood in the last game");
    std::printf("%s: snapshots of %d bytes at most\n", who.c_str(), me.most_bytes);
    check(me.most_bytes <= 1200, "a snapshot fits one Wi-Fi packet");
    return failures ? 1 : 0;
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    if (!me.load()) {std::printf("FAIL: load the world\n"); return 1;}
    // Four players first, in four processes with a line between every two.
    int pairs[crowd_size][crowd_size]{};
    for (int a = 0; a < crowd_size; ++a) for (int b = a + 1; b < crowd_size; ++b) {
        int two[2]{};
        if (::socketpair(AF_UNIX, SOCK_STREAM, 0, two) != 0) {std::printf("FAIL: no socket\n"); return 1;}
        pairs[a][b] = two[0]; pairs[b][a] = two[1];
    }
    std::array<pid_t, crowd_size> children{};
    me.slot = 0;
    for (int i = 1; i < crowd_size; ++i) if ((children[static_cast<std::size_t>(i)] = ::fork()) == 0) {me.slot = static_cast<std::uint8_t>(i); break;}
    std::array<int, crowd_size> peers{};
    for (int a = 0; a < crowd_size; ++a) for (int b = 0; b < crowd_size; ++b) {
        if (a == me.slot) peers[static_cast<std::size_t>(b)] = pairs[a][b];
        else if (a != b) ::close(pairs[a][b]);
    }
    const int bad_crowd = crowd(peers);
    if (me.slot != 0) std::exit(bad_crowd);
    for (int i = 1; i < crowd_size; ++i) {
        int ended = 1;
        ::waitpid(children[static_cast<std::size_t>(i)], &ended, 0);
        if (ended) return 1;
    }
    for (const int peer : peers) if (peer) ::close(peer);
    if (bad_crowd) return 1;

    // Then two, more closely.
    me.most_bytes = 0; luck = 1;
    int lines[2]{};
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, lines) != 0) {std::printf("FAIL: no socket\n"); return 1;}
    const auto child = ::fork();
    me.slot = child == 0 ? 1 : 0;
    who = child == 0 ? "BEN" : "ANNA";
    line = lines[me.slot];
    ::close(lines[1 - me.slot]);
    const int bad = play();
    if (child == 0) std::exit(bad);
    int ben = 1;
    ::waitpid(child, &ben, 0);
    if (bad || ben) return 1;
    std::printf("[PASS] everyone sees the same people and cars\n");
    return 0;
}
#else
int main() { return 0; }   // (two processes in step: where there is fork())
#endif
