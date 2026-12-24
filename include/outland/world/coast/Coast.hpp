#pragma once
#include "outland/world/VerdaLayout.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <raylib.h>

// The island's new coast (docs/coast.md, OUTLAND_COAST): the egg-shaped shore of layout::shore_radius
// grown out into capes, headlands, coves and islets along the south-east and south-west, where
// nothing was built at the water. Land is only ever added: everything inside the old coast, and the
// north beach, Porto Luma's quay, Suda Haveno's harbour, Roka's ramp, the highlands and the oil rigs
// out at sea, stay exactly as they were.
namespace outland::world::coast {

inline float ease(float v) { v = std::clamp(v, 0.0F, 1.0F); return v * v * (3 - 2 * v); }
// Degrees from +x toward +z (south is +z), as world::highlands counts them.
inline float bearing_of(float x, float z) { const float b = std::atan2(z, x) * RAD2DEG; return b < 0 ? b + 360 : b; }

// How far past the old waterline the new one runs, by bearing (metres). Zero at both ends of a stretch.
struct Reach { float bearing, metres; };
// The south-east, between Porto Luma's oil rig and Suda's lighthouse: a small point, then
// Kabo Sudorienta (the long cape) and a second, shorter point beside it.
inline constexpr std::array<Reach, 17> south_east{{
    {16, 0}, {20, 70}, {24, 150}, {27, 90}, {30, 130}, {33, 100}, {36, 210}, {39, 450}, {41, 760},
    {43, 980}, {45, 1010}, {47, 780}, {50, 330}, {53, 200}, {57, 400}, {62, 150}, {68, 0},
}};
// The south-west, from Suda's harbour round toward Roka's ramp: two headlands with a bay between.
inline constexpr std::array<Reach, 17> south_west{{
    {112, 0}, {116, 70}, {119, 190}, {122, 380}, {124, 500}, {126, 450}, {129, 210}, {133, 90},
    {138, 60}, {143, 80}, {148, 70}, {151, 170}, {154, 390}, {157, 540}, {160, 430}, {164, 170}, {170, 0},
}};

template <std::size_t N> float along(const std::array<Reach, N>& points, float bearing) {
    if (bearing <= points.front().bearing || bearing >= points.back().bearing) return 0;
    std::size_t i = 1;
    while (points[i].bearing < bearing) ++i;
    // (A smooth curve through the points: Catmull-Rom.)
    const auto at = [&](std::size_t k) { return points[std::min(k, N - 1)].metres; };
    const float t = (bearing - points[i - 1].bearing) / (points[i].bearing - points[i - 1].bearing);
    const float p0 = i > 1 ? at(i - 2) : 0, p1 = at(i - 1), p2 = at(i), p3 = at(i + 1);
    return std::max(0.0F, .5F * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t * t * t));
}
inline float reach(float bearing) { return along(south_east, bearing) + along(south_west, bearing); }

// The islets (x, z, radius, height of the top above the sea, and how even that top is: 0 rough, 1 a
// level pad). The big one off the south-west bay is level enough for a small town, 300 m of water
// from the island; two small ones beside it, and one off the cape's point.
struct Islet { float x, z, radius, top, level; };
inline constexpr std::array<Islet, 4> islets{{
    {-2238, 2087, 330, 9, 1}, {-2560, 1760, 62, 7, 0}, {-1880, 2420, 55, 6, 0}, {2010, 2490, 95, 12, 0},
}};
inline constexpr const Islet& town_islet = islets[0];
// The level ground on the town islet: everything this far in from its edge.
inline constexpr float town_pad = 240;

// The hills on the new land (x, z, height above its plain, spread in metres).
struct Hill { float x, z, height, spread; };
inline constexpr std::array<Hill, 5> hills{{
    {1950, 1950, 34, 220},   // Kabo Sudorienta's back
    {2200, 2230, 22, 150},   // toward its point
    {1400, 2250, 12, 130},   // the second point
    {-1100, 2300, 18, 170},  // the bay's eastern headland
    {-2150, 1100, 24, 170},  // its western headland
}};

// The same kind of deterministic noise as the land's own.
inline float noise(float x, float z) {
    return (std::sin(x * .0173F + z * .0117F) + .65F * std::sin(x * .0091F - z * .0153F + 1.73F) + .35F * std::cos(x * .0237F + z * .0191F + .81F)) / 2;
}

// The quick way out: the new coast is all south of this line and outside this circle.
inline bool near(float x, float z) { return z > 300 && x * x + z * z > 1850.0F * 1850.0F && x * x + z * z < 3900.0F * 3900.0F; }

// How far inside the new waterline (metres; negative: out in the water), the islets included.
inline float inland(float x, float z) {
    float best = -1e9F;
    const float r = reach(bearing_of(x, z));
    if (r > 0) {
        const float out = std::hypot(x, z) - layout::shore_radius(x, z);
        // Coves and points: slow waves and quicker ones, dying away where the new coast meets the old.
        const float wild = ease(r / 140);
        best = (r - out) * .85F + wild * (80 * noise(x * .62F + 410, z * .62F - 230) + 52 * noise(x * 1.7F - 90, z * 1.7F + 50) + 24 * noise(x * 4.3F, z * 4.3F + 170) + 9 * noise(x * 11.0F - 40, z * 11.0F));
    }
    for (const auto& i : islets)
        best = std::max(best, i.radius * (1 + (.22F - .14F * i.level) * noise(x * 2.3F + i.x, z * 2.3F - i.z)) - std::hypot(x - i.x, z - i.z));
    return best;
}

// The new land's height at (x, z), sea floor and all, on its own.
inline float shoulder(float x, float z) {
    const float d = inland(x, z);
    float top = layout::sea_level + 26 + 8 * noise(x * .8F, z * .8F) + 3 * noise(x * 2.7F + 60, z * 2.7F);
    for (const auto& h : hills) {
        const float dx = (x - h.x) / h.spread, dz = (z - h.z) / h.spread;
        top += h.height * std::exp(-dx * dx - dz * dz);
    }
    for (const auto& i : islets) {
        const float dist = std::hypot(x - i.x, z - i.z);
        if (dist < i.radius * 1.6F) {
            // (A level pad over the middle of a town islet; rocks and a rise elsewhere.)
            const float even = i.level * (1 - ease((dist - town_pad) / 50));
            top = std::min(top, layout::sea_level + i.top + 2.5F * noise(x * 3.1F, z * 3.1F) * (1 - even));
        }
    }
    // A low, rocky shore up from the water, the land rising behind it; the sea floor shelving off
    // (steeper round an islet, or a small one would never clear the water).
    float shore = ease((d + 60) / 200);
    for (const auto& i : islets)
        if (std::hypot(x - i.x, z - i.z) < i.radius * 1.6F) shore = std::max(shore, ease((d + 25) / 70));
    return top * shore + (layout::sea_level - 8) * (1 - shore);
}

// The land at (x, z), given the island's own height there: never lower, and unchanged away from the
// new coast (where the reach is nothing and there's no islet).
inline float raised(float x, float z, float island) {
    if (!near(x, z)) return island;
    const float s = shoulder(x, z);
    if (s <= island) return island;
    // On the old coast's stretches with no reach, only the islets (out at sea) may add anything.
    const float r = reach(bearing_of(x, z));
    float w = r > 0 ? ease(r / 120) * ease((std::hypot(x, z) - layout::shore_radius(x, z) + 160) / 100) : 0;
    for (const auto& i : islets) w = std::max(w, 1 - ease((std::hypot(x - i.x, z - i.z) - i.radius * 1.6F) / 80));
    return island + (s - island) * w;
}

}
