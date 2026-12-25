#pragma once
// Net fishing (docs/nets.md): the relaxed way to fill a boat's hold. The rules only - no drawing, no
// input, no world queries. Shoals gather on the sea; stop the boat by one, tap once, and the net is
// hauled again and again by itself. Every haul may bring fish in, every fish teaches a little, and a
// better fisher hauls fuller nets, knows more kinds of fish and reaches further grounds. After a
// while the shoal swims off, and so does the fisher.
#include "outland/game/fishing/Fishing.hpp"
#include <raylib.h>
#include <array>
#include <functional>
#include <optional>
#include <random>
#include <string>
#include <string_view>

namespace outland::game::nets {
using fishing::Catch;
using fishing::Species;
using fishing::Water;

// ---- The skill: levels 1 to 50, each a little longer in the learning than the last.
inline constexpr int max_level = 50;
[[nodiscard]] int xp_for(int level);        // all the XP it takes to reach it (level 1: none)
[[nodiscard]] int level_of(int xp);
[[nodiscard]] int needs(Water water);       // the level these grounds ask for
[[nodiscard]] int needs(Species species);   // the level this fish asks for; 0: never in a net (the rod's big game)
[[nodiscard]] int xp_of(Species species);
[[nodiscard]] float chance(int level);      // that a haul brings something in
[[nodiscard]] float pair(int level);        // that it brings in two

struct Skill {
    int xp{0};
    [[nodiscard]] int level() const { return level_of(xp); }
    [[nodiscard]] float progress() const;    // 0..1 of the way to the next level (1 at the top)
    [[nodiscard]] std::string serialise() const;
    bool parse(std::string_view text);       // leaves the skill alone if it can't be read
};
// What a level opens ("Skombro (mackerel)", "the open sea"); empty: only better hauls.
[[nodiscard]] std::string opened_at(int level);

// Each kind's weight in these waters at this hour, for this level: the rod's table without the big game.
[[nodiscard]] std::array<int, fishing::species_count> weights(Water water, int hour, int level);
[[nodiscard]] std::optional<Catch> roll(Water water, int hour, int level, std::mt19937& rng);

// ---- The shoals about a boat.
struct Shoal {
    Vector3 at{};
    Water water{Water::Beach};
    float left{0};           // seconds before it swims off
    float age{0};
    unsigned id{0};          // 0: none
    // Gathering, and thinning out before it goes: 0..1.
    [[nodiscard]] float strength() const;
};
// Which water is here for a boat with room to swing her net, if any.
using Sea = std::function<std::optional<Water>(float x, float z)>;

class Shoals {
public:
    static constexpr float reach = 26;             // stop this near one to net it
    static constexpr float nearest = 70, furthest = 380, apart = 110, forget = 650;
    static constexpr float shortest = 110, longest = 230;   // seconds one stays
    void clear();
    void update(float dt, Vector3 boat, int level, const Sea& sea, std::mt19937& rng);
    [[nodiscard]] const std::array<Shoal, 5>& all() const { return shoals_; }
    [[nodiscard]] const Shoal* near(Vector3 boat) const;    // within reach
    [[nodiscard]] const Shoal* find(unsigned id) const;
    [[nodiscard]] const Shoal* closest(Vector3 boat, int level) const;   // of those the fisher can net
    void put(Vector3 at, Water water, float left);          // (tests, the dev tools)
private:
    std::array<Shoal, 5> shoals_{};
    float look_{0};
    unsigned next_{1};
};

// ---- The hauling: started with one tap, and on by itself.
enum class Event : unsigned char { None, Empty, Caught, Moved, Full };
struct Haul { std::array<Catch, 2> fish{}; int count{0}, xp{0}; };

class Netting {
public:
    static constexpr float period = 3.2F;    // seconds a haul
    void start(const Shoal& shoal);
    void stop() { shoal_ = 0; }
    [[nodiscard]] bool active() const { return shoal_ != 0; }
    [[nodiscard]] unsigned shoal() const { return shoal_; }
    // `room`: free crates in the hold. The catch is in `last()`; it always fits in the room.
    Event update(float dt, const Shoals& shoals, int level, int hour, int room, std::mt19937& rng);
    [[nodiscard]] const Haul& last() const { return last_; }
    [[nodiscard]] float phase() const { return time_ / period; }      // 0..1 through this haul
    [[nodiscard]] float since_catch() const { return since_catch_; }  // seconds
private:
    unsigned shoal_{0};
    float time_{0}, since_catch_{1e9F};
    Haul last_{};
};
}
