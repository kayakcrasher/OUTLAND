#pragma once
#include <array>
#include <cstdint>

// What moves inside Ŝtata Malliberejo. Cigarettes are the money (the career keeps the player's
// count between stays); the dealer - a gang inmate in the yard - sells the rest for them, and
// cigarettes themselves for kroner ("money on your books", through his cousin outside).
//
// A shank and a file are contraband: carry one through a shakedown and it's the SHU. Your cell's
// shelf hides them, unless the guards toss the cell. Painkillers are taken on the spot. Nothing
// but cigarettes leaves with you.
namespace outland::game::law {

enum class Goods { Cigarettes, Painkillers, Shank, File };

struct Deal {
    Goods goods;
    const char* name;      // English, for the HUD
    int cigarettes;        // the price in cigarettes (0: paid in kroner)
    int kroner;            // the price in kroner (0: paid in cigarettes)
    int count;             // how many you get
};

inline constexpr std::array<Deal, 4> deals{{
    {Goods::Cigarettes, "a pack of cigarettes", 0, 250, 5},
    {Goods::Painkillers, "painkillers (+40 health)", 3, 0, 1},
    {Goods::Shank, "a shank (punches hurt 2.5x)", 6, 0, 1},
    {Goods::File, "a file (for the drain's grate)", 10, 0, 1},
}};

inline constexpr float shank_damage = 2.5F;
inline constexpr float painkillers_heal = 40;
// Shakedowns: the next one comes this long (seconds) after the last, while you're inside.
inline constexpr float shakedown_min = 50, shakedown_max = 110;
inline constexpr float cell_toss_chance = .3F;       // the guards toss your cell as well

// Escapes. Down the drain (a file for the grate's bolts, the work done unseen) or out in the
// laundry (in a cart on the truck, while it calls in the day, past the gate's check). Out is
// wanted; caught is the SHU with time on top.
namespace escape {
inline constexpr float drain_seconds = 12;     // working the grate's bolts
inline constexpr float cart_seconds = 7;       // in the cart till it's on the truck and at the gate
inline constexpr float watch_radius = 11;      // a guard this close sees what you're doing
inline constexpr float gate_check = .35F;      // the gate's guard prods the laundry
inline constexpr float caught_seconds = 60;    // on top of the sentence, in the SHU
inline constexpr int wanted_stars = 3;
// The laundry truck calls in the day.
inline bool truck_in(float hour) { return hour >= 8 && hour < 17; }
}

class Contraband {
public:
    int shank{0}, file{0};               // on you
    int stash_shank{0}, stash_file{0};   // on your cell's shelf

    [[nodiscard]] bool carrying() const { return shank > 0 || file > 0; }
    [[nodiscard]] bool stashed() const { return stash_shank > 0 || stash_file > 0; }
    // Onto the shelf, or back off it.
    void stash() { stash_shank += shank; stash_file += file; shank = file = 0; }
    void take() { shank += stash_shank; file += stash_file; stash_shank = stash_file = 0; }

    // A deal with the dealer: what it costs from what you have. False when you can't pay (nothing
    // changes); painkillers are yours to take at once (the caller heals).
    bool buy(const Deal& deal, int& cigarettes, std::int64_t& kroner);

    // A shakedown: what they found (and took). `toss` says whether they tossed the cell as well.
    enum class Found { Nothing, OnYou, InCell };
    Found shakedown(bool toss);

    // Out the gate: everything but cigarettes stays behind.
    void released() { *this = {}; }
};

} // namespace outland::game::law
