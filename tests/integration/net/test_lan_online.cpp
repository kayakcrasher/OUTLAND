// LAN play as a shared island: twelve people, a network that loses packets, phones that take a
// minute to load, joining and coming back while the game runs, and a character with a save of its
// own. Everything over loopback, on a clock of the test's own.
#include "outland/game/GameMode.hpp"
#include "outland/game/inventory/LootSave.hpp"
#include "outland/game/lan/OnlineCharacter.hpp"
#include "outland/game/lan/SharedLoot.hpp"
#include "outland/net/LanSession.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <memory>
#include <set>
#include <thread>
using namespace outland::net;
namespace {
int failures = 0;
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
constexpr std::uint8_t explore = 3, royale = 1;   // game::GameMode
struct Player {
    std::unique_ptr<LanSession> lan = std::make_unique<LanSession>();
    std::vector<Inbound> got;
    std::optional<Start> start;
    bool asleep{false};      // its game doesn't poll (loading, or the phone is locked)
    int count(Msg type, int from = -1) const {
        int n = 0;
        for (const auto& m : got) n += m.header.type == type && (from < 0 || m.header.from == from);
        return n;
    }
};
struct Table {
    double now = 100;
    std::vector<std::unique_ptr<Player>> everyone;     // [0]: the host
    Player& add() { everyone.push_back(std::make_unique<Player>()); return *everyone.back(); }
    Player& host() { return *everyone.front(); }
    HostInfo info() { return {"HOST", Address::loopback(host().lan->port()), {}, now}; }
    void run(double seconds, double step = 1.0 / 30) {
        for (double t = 0; t < seconds; t += step) {
            now += step;
            for (auto& p : everyone) {
                if (p->asleep) continue;
                p->lan->poll(now);
                for (auto& m : p->lan->take_inbox()) p->got.push_back(std::move(m));
                if (auto s = p->lan->take_start()) p->start = s;
            }
            std::this_thread::sleep_for(std::chrono::microseconds(150));
        }
    }
    Player& join(const std::string& name, std::uint64_t key = 0, const std::string& look = "") {
        const auto where = info();
        auto& p = add();
        p.lan->set_identity(key, look);
        p.lan->join(where, name, now);
        return p;
    }
    void open(std::uint8_t mode) {
        auto& h = add();
        h.lan->open_mode = explore;
        h.lan->announce = false;
        h.lan->set_identity(1, "look_host");
        check(h.lan->host("HOST", mode, 1, now), "host");
    }
};
}

int main() {
    if (!LanSession::supported()) {std::cout << "[SKIP] no sockets here\n"; return 0;}
    check(online && max_players == 12, "twelve people");
    {   // Twelve come in, the thirteenth is told; everyone starts though a fifth of all packets is lost.
        Table t;
        t.open(explore);
        for (int i = 1; i < 12; ++i) t.join("PLAYER " + std::to_string(i + 1), 1000U + static_cast<unsigned>(i), "look_" + std::to_string(i));
        for (auto& p : t.everyone) p->lan->lose = .2;
        t.run(6);
        std::set<int> slots;
        for (auto& p : t.everyone) {slots.insert(p->lan->slot()); check(p->lan->roster().players.size() == 12, "twelve in everyone's lobby");}
        check(slots.size() == 12, "twelve different places");
        auto& late = t.join("ONE TOO MANY");
        t.run(2);
        check(!late.lan->active() && late.lan->status().find("full") != std::string::npos, "the thirteenth is told it is full: " + late.lan->status());
        t.everyone.pop_back();
        t.host().lan->start_match(777);
        t.run(5);
        for (auto& p : t.everyone) check(p->start && p->start->seed == 777 && p->lan->in_match(), "the start reaches everyone, packets lost or not");
        check(t.host().lan->look_of(5) == t.everyone[3]->lan->look_of(5) && t.everyone[3]->lan->look_of(5).starts_with("look_"), "everyone's look is known");
        // Forty things each, from three people at once: all of them, once, in order, to everybody.
        for (int i = 0; i < 40; ++i) for (const std::size_t who : {0U, 4U, 9U})
            t.everyone[who]->lan->send(Msg::Taken, Taken{std::to_string(who) + "/" + std::to_string(i), 0});
        t.run(12);
        for (std::size_t k = 0; k < t.everyone.size(); ++k) {
            std::map<std::string, int> next;
            bool ordered = true;
            for (const auto& m : t.everyone[k]->got) {
                Taken taken;
                if (m.header.type != Msg::Taken || !decode(m.payload, taken)) continue;
                const auto slash = taken.pickup.find('/');
                ordered = ordered && next[taken.pickup.substr(0, slash)]++ == std::stoi(taken.pickup.substr(slash + 1));
            }
            for (const std::size_t who : {0U, 4U, 9U}) if (who != k) ordered = ordered && next[std::to_string(who)] == 40;
            check(ordered, "nothing lost, doubled or out of order for player " + std::to_string(k));
        }
        std::size_t left = 0;
        for (auto& p : t.everyone) left += p->lan->undelivered();
        check(left == 0, "every receipt came back");
        // A message for one person goes to that person.
        t.everyone[2]->lan->send(Msg::Hit, Hit{2, 10, {}, 1}, t.everyone[7]->lan->slot());
        t.run(2);
        int hits = 0;
        for (auto& p : t.everyone) hits += p->count(Msg::Hit);
        check(hits == 1 && t.everyone[7]->count(Msg::Hit, t.everyone[2]->lan->slot()) == 1, "a hit reaches only the one it is for");
        // Positions: bundled, and the clock with them.
        for (auto& p : t.everyone) {p->lan->lose = 0; p->got.clear();}
        t.run(.2);
        const auto before = t.host().lan->datagrams, weight = t.host().lan->bytes;
        t.host().lan->set_clock(600.25);
        for (int i = 0; i < 40; ++i) {
            for (auto& p : t.everyone) p->lan->send(Msg::State, PlayerState{static_cast<float>(i), {static_cast<float>(p->lan->slot()), 0, 0}, 0, 0, {}, 100, 0, StateAlive});
            t.run(.05, .025);
        }
        const auto sent = t.host().lan->datagrams - before;
        check(sent < 1100, "the host sends bundles, not one datagram per position (" + std::to_string(sent) + " in 2 s, " +
              std::to_string((t.host().lan->bytes - weight) / 2048) + " KB/s)");
        for (auto& p : t.everyone) {
            std::set<int> seen;
            for (const auto& m : p->got) if (m.header.type == Msg::State) {
                PlayerState s;
                if (decode(m.payload, s) && s.feet.x == m.header.from) seen.insert(m.header.from);
            }
            check(seen.size() == 11 && !seen.contains(p->lan->slot()), "everyone sees the other eleven");
        }
        check(t.everyone[6]->lan->clock() == 600.25, "one clock");
        // A change of clothes.
        t.everyone[3]->lan->set_look("look_new");
        t.run(1);
        check(t.everyone[8]->lan->look_of(t.everyone[3]->lan->slot()) == "look_new", "new clothes are seen");
        std::cout << "  twelve: " << sent / 2 << " datagrams/s from the host\n";
    }
    {   // Loading: a phone that doesn't answer for a minute and a half, and a host that is slow itself.
        Table t;
        t.open(explore);
        auto& slow = t.join("SLOW", 11);
        auto& quick = t.join("QUICK", 12);
        t.run(1);
        t.host().lan->start_match(5);
        t.run(.3);
        for (auto& p : t.everyone) p->lan->set_playing(false);
        t.run(.3);
        t.host().asleep = slow.asleep = true;
        quick.lan->set_playing(true);
        t.run(40, .1);
        t.host().asleep = false;
        t.host().lan->set_playing(true);
        t.run(50, .1);
        check(quick.lan->in_match() && t.host().lan->roster().players.size() == 3, "nobody is dropped while the world loads");
        t.host().lan->send(Msg::Feed, Feed{"while you were loading"});
        slow.asleep = false;
        slow.lan->set_playing(true);
        t.run(5);
        check(slow.lan->in_match() && slow.count(Msg::Feed) == 1 && t.host().count(Msg::Leave) == 0 && quick.count(Msg::Leave) == 0,
              "...and what happened meanwhile arrives");
        // Now one goes to sleep in play: dropped after a while, everyone is told, and they come back
        // to the same place in the same running game.
        const auto place = slow.lan->slot();
        const auto name = slow.lan->name_of(place);
        slow.asleep = true;
        t.run(20, .1);
        check(t.host().count(Msg::Leave, place) == 1 && quick.count(Msg::Leave, place) == 1, "gone for long: the others see them go");
        slow.lan->send(Msg::Taken, Taken{"taken while away", 0});
        slow.asleep = false;
        t.run(12, .1);
        check(slow.lan->in_match() && slow.lan->slot() == place && t.host().lan->name_of(place) == name && slow.lan->match() == t.host().lan->match(),
              "back by themselves, in the same place");
        check(t.host().count(Msg::Join, place) == 1 && quick.count(Msg::Join, place) == 1, "...and everyone is told");
        check(t.host().count(Msg::Taken, place) == 1 && quick.count(Msg::Taken, place) == 1, "...with what they did while away");
    }
    {   // Joining a game that runs; starting the app again; a copied save; the host going.
        Table t;
        t.open(explore);
        auto& bee = t.join("BEE", 21);
        t.run(1);
        t.host().lan->start_match(6);
        t.run(1);
        t.host().lan->set_clock(1234.5);
        auto& late = t.join("LATE", 22, "look_late");
        t.run(2);
        check(late.start && late.start->seed == 6 && late.start->clock == 1234.5 && late.lan->in_match(), "joined while it runs, at the island's hour");
        check(t.host().count(Msg::Join, late.lan->slot()) == 1 && bee.count(Msg::Join, late.lan->slot()) == 1 && late.count(Msg::Join) == 0, "...and announced");
        const auto place = late.lan->slot();
        t.host().got.clear(); bee.got.clear();
        late.asleep = true;                       // the app dies...
        t.run(5, .1);
        auto& again = t.join("LATE", 22, "look_late");   // ...and is started again before anyone has noticed
        t.run(2);
        check(again.start && again.lan->slot() == place && bee.lan->roster().players.size() == 3, "started again: their old place");
        check(bee.count(Msg::Leave, place) == 1 && bee.count(Msg::Join, place) == 1, "...as somebody new, for the others");
        auto& copy = t.join("COPY", 21);
        t.run(2);
        check(copy.start && copy.lan->slot() != bee.lan->slot() && bee.lan->in_match(), "a copied save doesn't throw its twin out");
        const auto gone = copy.lan->slot();
        copy.lan->stop();
        t.run(1);
        check(bee.count(Msg::Leave, gone) == 1, "a goodbye reaches everyone");
        t.host().lan->stop();
        t.run(1);
        check(!bee.lan->active() && bee.count(Msg::Leave, 0) == 1, "the host leaves, and the others know");
    }
    {   // Battle Royale can't be joined halfway, but somebody whose Wi-Fi dropped gets back in.
        Table t;
        t.open(royale);
        auto& bee = t.join("BEE", 31);
        t.run(1);
        t.host().lan->start_match(8);
        t.run(1);
        auto& late = t.join("LATE", 32);
        t.run(2);
        check(!late.lan->active() && late.lan->status().find("started") != std::string::npos, "no joining a Battle Royale halfway");
        bee.asleep = true;
        t.run(20, .1);
        bee.asleep = false;
        t.run(12, .1);
        check(bee.lan->in_match() && t.host().lan->roster().players.size() == 2, "...but coming back after a dropped connection");
        // To the lobby after being out: the running match doesn't pull them back in; the next one does.
        bee.start.reset();
        bee.lan->end_match();
        t.run(3);
        check(!bee.start && !bee.lan->in_match() && bee.lan->active(), "back in the lobby, left alone");
        t.host().lan->end_match();
        t.host().lan->start_match(9);
        t.run(2);
        check(bee.start && bee.start->seed == 9, "the next match takes them along");
    }
    {   // Rubbish from the network.
        std::string host;
        auto beacon = pack({Msg::Beacon, 0, everyone, 9}, encode(Beacon{"OLD FRIEND"}));
        check(!foreign_beacon(beacon, host), "a beacon of our own version is no stranger");
        beacon[4] = 4;
        check(foreign_beacon(beacon, host) && host == "OLD FRIEND", "another version's game is known by name");
        beacon.resize(15);
        check(!foreign_beacon(beacon, host), "...unless it is cut off");
        for (const auto net : LanSocket::subnets()) check(net != 0 && net != 0xFFFFFFFFU && (net >> 24) != 127, "real networks only: " + Address{net, 0}.text());
        SureItem item;
        std::uint32_t link = 0;
        check(!decode_sure({1, 2, 3}, link, item), "a cut-off message is refused");
        check(!decode_sure(encode_sure(1, {1, {Msg::Start, 0, 0, 0}, {}}), link, item), "...and one that has no business in there");
        Roster roster;
        for (std::uint8_t i = 0; i < 13; ++i) roster.players.push_back({i, "X"});
        Roster back;
        check(!decode(encode(roster), back), "no thirteen in a roster");
    }
    {   // The character and its save: apart from the campaign's.
        using outland::game::inventory::LootSave;
        namespace fs = std::filesystem;
        using namespace outland::game;
        lan::OnlineCharacter who{"Ĝoja Ŝtelisto", "look_character_07", lan::new_key()}, back;
        check(lan::parse(lan::serialise(who), back) && back.name == who.name && back.look == who.look && back.key == who.key, "a character round-trips");
        check(!lan::parse("OUTLAND_ONLINE 1\nNAME \"\"\nEND\n", back) && back.name == who.name, "half a character is refused");
        const auto root = fs::temp_directory_path() / ("outland_online_" + std::to_string(lan::new_key()));
        fs::create_directories(root / "profiles");
        const std::string map = (root / "maps" / "verda_world.map").string();
        std::set<std::string> paths;
        for (const int slot : {1, 2, 3, LootSave::online_slot}) paths.insert(LootSave::slot_path(map, slot));
        check(paths.size() == 4 && LootSave::slot_path(map, 0) == LootSave::slot_path(map, 1) && LootSave::slot_path(map, 99) == LootSave::slot_path(map, 3),
              "a file of its own, that no campaign slot reaches");
        LootSave::set_campaign_slot(2);
        const auto campaign = LootSave::profile_path(map, GameMode::Explore);
        LootSave::set_campaign_slot(LootSave::online_slot);
        const auto online_file = LootSave::profile_path(map, GameMode::Explore);
        check(online_file != campaign && fs::path(online_file).filename() == "online.loot", "in LAN play, the online character's");
        for (const auto& path : paths) for (const char* more : {"", ".career", ".character"}) std::ofstream(path + more) << "x";
        for (int slot = 1; slot <= 3; ++slot) LootSave::erase_slot(map, slot);
        check(fs::exists(online_file) && fs::exists(lan::character_path(online_file)), "erasing the campaign leaves the online character");
        std::ofstream(campaign) << "x";
        LootSave::erase_slot(map, LootSave::online_slot);
        check(fs::exists(campaign) && LootSave::slot_empty(map, LootSave::online_slot), "...and the other way round");
        LootSave::set_campaign_slot(1);

        // A new online character starts with what the player has in the campaign played last.
        const auto put = [&](const std::string& path, const std::string& text) {fs::create_directories(fs::path(path).parent_path()); std::ofstream(path) << text;};
        const auto get = [](const std::string& path) {std::stringstream s; s << std::ifstream(path).rdbuf(); return s.str();};
        for (const int slot : {1, 2, 3, LootSave::online_slot}) LootSave::erase_slot(map, slot);
        const auto online = LootSave::slot_path(map, LootSave::online_slot);
        check(LootSave::last_played(map) == 0 && !LootSave::begin_online(map, 0) && !LootSave::begin_online(map, 1), "no campaign: nothing to start with");
        const auto one = LootSave::slot_path(map, 1), two = LootSave::slot_path(map, 2);
        put(one, "old"); put(two, "money"); put(two + ".career", "cop"); put(two + ".career.stats", "fit"); put(two + ".vehicles", "car"); put(two + ".campaign", "Ron");
        fs::last_write_time(one, fs::last_write_time(two) - std::chrono::hours(5));
        check(LootSave::last_played(map) == 2 && LootSave::begin_online(map, 2), "the last campaign played");
        check(get(online) == "money" && get(online + ".career") == "cop" && get(online + ".career.stats") == "fit" && get(online + ".vehicles") == "car", "money, career, stats and cars come along");
        check(!fs::exists(online + ".campaign"), "the story doesn't");
        put(online, "richer"); put(two, "poorer");
        check(!LootSave::begin_online(map, 2) && get(online) == "richer" && get(two) == "poorer", "once: from then on each keeps their own");
        for (const int slot : {1, 2, 3, LootSave::online_slot}) LootSave::erase_slot(map, slot);
        fs::remove_all(root);
    }
    {   // What has been taken and put down, for somebody who comes later.
        outland::game::lan::SharedLoot loot;
        loot.took({"5:townA", 0});
        loot.took({"5:townB", 7});
        loot.took({"5:townB", 9});
        loot.put_down({"drop_s2_1", "medkit", 3, 0, {}});
        loot.put_down({"drop_s2_1", "medkit", 3, 0, {}});
        loot.put_down({"drop_s2_2", "medkit", 1, 0, {}});
        loot.took({"drop_s2_1", 1});
        loot.took({"drop_s2_2", 0});
        check(loot.taken().size() == 2 && loot.dropped().size() == 1 && loot.dropped().front().quantity == 1, "what is gone and what still lies there");
        for (const auto& t : loot.taken()) check(t.pickup != "5:townB" || t.remaining == 7, "never more than was left");
    }
    if (failures) return 1;
    std::cout << "[PASS] LAN play: the shared island\n";
    return 0;
}
