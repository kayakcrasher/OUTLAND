// Net fishing's rules (docs/nets.md): the levels, what swims into a net and where, the shoals about a
// boat, and the hauling that goes on by itself until the fish move on or the hold is full.
#include "outland/game/nets/Nets.hpp"
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
using namespace outland::game;
using namespace outland::game::nets;
namespace {
int failed = 0;
void check(bool ok, const std::string& what, double a = 0, double b = 0) { if (!ok) {++failed; std::printf("FAIL: %s (%.2f %.2f)\n", what.c_str(), a, b);} }
constexpr Water waters[]{Water::Harbour, Water::Rocks, Water::Beach, Water::Open, Water::Deep};
}
int main() {
    // The ladder.
    check(level_of(0) == 1 && xp_for(1) == 0, "everyone starts at level 1");
    for (int level = 2; level <= max_level; ++level) {
        const int step = xp_for(level) - xp_for(level - 1);
        check(step > 0 && level_of(xp_for(level)) == level && level_of(xp_for(level) - 1) == level - 1, "level " + std::to_string(level) + " begins where it says", step);
        if (level > 2) check(step >= xp_for(level - 1) - xp_for(level - 2), "each level takes longer than the last", level);
        check(chance(level) > chance(level - 1) && pair(level) > pair(level - 1), "and hauls better");
    }
    check(level_of(2000000000) == max_level && chance(max_level) < 1, "a top");
    std::string all;
    for (int level = 1; level <= max_level; ++level) all += opened_at(level) + ";";
    check(all.find("the open sea") != std::string::npos && all.find("the deep sea") != std::string::npos && all.find("Moruo (cod)") != std::string::npos, "what the levels open is told");

    // The save.
    Skill skill{1234}, back;
    check(back.parse(skill.serialise()) && back.xp == 1234, "saved and read back");
    for (const char* bad : {"", "NETS 2 5", "NETS 1 ", "NETS 1 -4", "NETS 1 12x", "NETS 1 99999999999999"}) check(!back.parse(bad) && back.xp == 1234, std::string("not taken: ") + bad);
    check(Skill{xp_for(7)}.progress() == 0 && Skill{xp_for(max_level)}.progress() == 1, "progress");

    // Something swims in every water a fisher may net, day and night, and only what the level knows.
    std::mt19937 rng(7);
    for (int level = 1; level <= max_level; ++level) for (const auto water : waters) for (int hour = 0; hour < 24; ++hour) {
        const auto w = weights(water, hour, level);
        int total = 0;
        for (std::size_t i = 0; i < w.size(); ++i) {
            total += w[i];
            const auto kind = static_cast<Species>(i);
            if (w[i]) check(needs(kind) > 0 && needs(kind) <= level, "only fish the level knows");
        }
        if (needs(water) <= level) check(total > 0, std::string("fish to net: ") + fishing::water_name(water), level, hour);
    }
    for (const auto kind : {Species::Blusarko, Species::Tinuso, Species::Glavfiso, Species::Sunfiso}) check(needs(kind) == 0, "the big game is the rod's");
    for (int i = 0; i < 20000; ++i) {
        const auto fish = roll(waters[i % 5], i % 24, max_level, rng);
        const auto& kind = fishing::info(fish->species);
        check(fish && fish->kg >= kind.min_kg && fish->kg <= kind.max_kg, "a size the hold can save", fish->kg);
    }

    // The shoals: on the water only, near, apart; there soon, and gone after a while.
    const Sea sea = [](float x, float) -> std::optional<Water> { if (x < 0) return std::nullopt; return x < 200 ? Water::Beach : x < 500 ? Water::Open : Water::Deep; };
    const Vector3 boat{120, -32, 0};
    Shoals shoals;
    float first = -1;
    std::set<unsigned> seen;
    bool locked = false;
    for (int i = 0; i < 60 * 60 * 20; ++i) {
        shoals.update(1.0F / 60, boat, 1, sea, rng);
        int here = 0;
        for (const auto& s : shoals.all()) if (s.id) {
            ++here;
            seen.insert(s.id);
            locked |= needs(s.water) > 1;
            if (s.age < .02F) {
                const float d = std::hypot(s.at.x - boat.x, s.at.z - boat.z);
                check(s.at.x >= 0 && d >= Shoals::nearest - .1F && d <= Shoals::furthest + .1F, "in the water, in sight", s.at.x, d);
                for (const auto& o : shoals.all()) if (o.id && o.id != s.id) check(std::hypot(o.at.x - s.at.x, o.at.z - s.at.z) >= Shoals::apart, "apart from the others");
            }
            check(s.strength() >= 0 && s.strength() <= 1, "strength");
        }
        if (here && first < 0) first = static_cast<float>(i) / 60;
        if (i > 60 * 30) check(shoals.closest(boat, 1) != nullptr, "always one a beginner can net", i / 60.0);
    }
    check(first >= 0 && first < 8, "the first one soon", first);
    check(seen.size() > 12 && seen.size() < 90, "they come and go", static_cast<double>(seen.size()));
    check(locked, "and some for another day");
    shoals.update(1.0F / 60, {5000, -32, 5000}, 1, sea, rng);
    int left = 0;
    for (const auto& s : shoals.all()) left += s.id && std::hypot(s.at.x - 5000, s.at.z - 5000) > 700;
    check(left == 0, "left behind, forgotten");

    // Netting: one tap, then by itself. A trawler's hold fills in minutes; faster with the levels.
    const auto fill = [&](int level) {
        Shoals ground;
        ground.put(boat, Water::Beach, 1e6F);
        check(ground.near({boat.x + 20, 0, 0}) && !ground.near({boat.x + 40, 0, 0}), "by the shoal");
        Netting net;
        net.start(*ground.near(boat));
        int room = 80, fish = 0;
        float time = 0;
        while (net.active() && time < 3600) {
            const auto event = net.update(1.0F / 30, ground, level, 12, room, rng);
            time += 1.0F / 30;
            if (event != Event::Caught) continue;
            check(net.last().count >= 1 && net.last().count <= 2 && net.last().xp > 0 && net.since_catch() == 0, "a catch");
            for (int n = 0; n < net.last().count; ++n) room -= fishing::hold_space(net.last().fish[static_cast<std::size_t>(n)].species), ++fish;
            check(room >= 0, "never more than there is room for");
        }
        check(room == 0 && fish > 20, "until the hold is full", room, fish);
        return time;
    };
    float beginner = 0, master = 0;
    for (int i = 0; i < 12; ++i) beginner += fill(1) / 12, master += fill(max_level) / 12;
    std::printf("a trawler's 80 crates: %.1f min at level 1, %.1f at level %d\n", beginner / 60, master / 60, max_level);
    check(beginner > 6 * 60 && beginner < 14 * 60 && master < beginner * .6F && master > 2 * 60, "the time a hold takes", beginner, master);

    // The fish move on, and the net comes in.
    Shoals ground;
    ground.put(boat, Water::Beach, 10);
    Netting net;
    net.start(*ground.near(boat));
    Event last = Event::None;
    for (int i = 0; i < 60 * 12 && net.active(); ++i) {
        ground.update(1.0F / 60, boat, 1, [](float, float) { return std::optional<Water>{}; }, rng);
        last = net.update(1.0F / 60, ground, 1, 12, 80, rng);
    }
    check(last == Event::Moved && !net.active(), "the shoal swims off");
    ground.put(boat, Water::Beach, 100);
    net.start(*ground.near(boat));
    check(net.update(.1F, ground, 1, 12, 0, rng) == Event::Full && !net.active(), "no room, no net");
    net.start(*ground.near(boat));
    net.stop();
    check(net.update(10, ground, 1, 12, 80, rng) == Event::None, "brought in");

    if (failed) {std::printf("%d failed\n", failed); return 1;}
    std::puts("net tests passed");
}
