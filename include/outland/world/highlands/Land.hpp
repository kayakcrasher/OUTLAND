#pragma once
#include "outland/world/VerdaLayout.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <raylib.h>

// The land beyond Sovaĝa Monto (docs/highlands.md): the island's north-west shoulder, carried up to
// 1.2 km further out to sea, and a second range along it. It swells out of the old coast above
// Sovaĝejo, runs out to two headlands with a bay between them, and comes back to the north beach.
// Everything inside the old coast road stays as it was.
namespace outland::world::highlands {

inline float ease(float v) { v = std::clamp(v, 0.0F, 1.0F); return v * v * (3 - 2 * v); }

// The box it all lies in (a quick way out for the rest of the island).
inline constexpr float box_x0 = -3300, box_x1 = -700, box_z0 = -3400, box_z1 = -400;
inline constexpr bool in_box(float x, float z) { return x > box_x0 && x < box_x1 && z > box_z0 && z < box_z1; }
inline float bearing_of(float x, float z) { const float b = std::atan2(z, x) * RAD2DEG; return b < 0 ? b + 360 : b; }

// How far past the old waterline the new one runs, by bearing from the island's middle (degrees from
// +x toward +z): the coast from above Sovaĝejo (193) round to the north beach (252).
struct Reach { float bearing, metres; };
inline constexpr std::array<Reach, 14> coast{{
    {193, 0}, {198, 130}, {203, 400}, {208, 690}, {213, 860}, {218, 1090}, {222, 1200}, {226, 1010},
    {230, 760}, {234, 900}, {238, 930}, {242, 600}, {247, 200}, {251, 0},
}};
inline float reach(float bearing) {
    if (bearing <= coast.front().bearing || bearing >= coast.back().bearing) return 0;
    std::size_t i = 1;
    while (coast[i].bearing < bearing) ++i;
    // (A smooth curve through the points: Catmull-Rom.)
    const auto at = [](std::size_t k) { return coast[std::min(k, coast.size() - 1)].metres; };
    const float t = (bearing - coast[i - 1].bearing) / (coast[i].bearing - coast[i - 1].bearing);
    const float p0 = i > 1 ? at(i - 2) : 0, p1 = at(i - 1), p2 = at(i), p3 = at(i + 1);
    return std::max(0.0F, .5F * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (3 * p1 - p0 - 3 * p2 + p3) * t * t * t));
}

// The range, laid along the coast like Sovaĝa Monto's own (bearing, distance out, height, and its
// spread along and across the coast in metres).
struct Peak { float bearing, radius, height, along, across; };
inline constexpr std::array<Peak, 10> peaks{{
    {204.5F, 2440, 46, 190, 120},
    {210, 2660, 104, 200, 150},
    {215.5F, 2900, 138, 210, 170},
    {221.5F, 3110, 192, 220, 190},     // the highest, over the western headland
    {227.5F, 2920, 146, 210, 170},
    {234.5F, 3010, 134, 220, 180},     // over the northern headland
    {240.5F, 2790, 72, 190, 140},
    {219, 2620, 50, 160, 100},         // the foothills facing Sovaĝa Monto
    {231.5F, 2660, 62, 170, 110},
    {224.5F, 3340, 88, 130, 110},      // the western headland's own hill
}};

// The same kind of deterministic noise as the land's own.
inline float noise(float x, float z) {
    return (std::sin(x * .0173F + z * .0117F) + .65F * std::sin(x * .0091F - z * .0153F + 1.73F) + .35F * std::cos(x * .0237F + z * .0191F + .81F)) / 2;
}

// The mountains alone, above the low ground they stand on.
inline float massif(float x, float z) {
    if (!in_box(x, z)) return 0;
    float h = 0;
    const float r = std::hypot(x, z), bearing = bearing_of(x, z);
    for (const auto& p : peaks) {
        const float along = (bearing - p.bearing) * DEG2RAD * p.radius / p.along, across = (r - p.radius) / p.across;
        h += p.height * std::exp(-along * along - across * across);
    }
    // Crags and gullies, stronger with height.
    const float rough = std::min(h, 80.0F) / 80;
    const float ridge = 1 - std::abs(noise(x * 1.7F + 400, z * 1.7F - 900));
    return h * (1 + .09F * noise(x * 1.2F - 57, z * 1.2F + 210)) + rough * (13 * (ridge - .6F) + 3.5F * noise(x * 5.1F, z * 5.1F));
}

// How far inside the new waterline (about, metres; negative: out in the water).
inline float inland(float x, float z) {
    const float out = std::hypot(x, z) - layout::shore_radius(x, z), r = reach(bearing_of(x, z));
    // Coves and points: slow waves and quicker ones, dying away where the new coast meets the old.
    const float wild = ease(r / 420);
    return (r - out) * .85F + wild * (120 * noise(x * .62F + 260, z * .62F - 140) + 42 * noise(x * 1.7F, z * 1.7F - 300) + 12 * noise(x * 4.3F + 90, z * 4.3F));
}

// The secluded beach, at the head of the bay between the headlands, the mountains all round it.
inline constexpr Vector2 beach{-2195, -2415};
inline constexpr float beach_half = 130;

// The height of the new land at (x, z), sea floor and all, on its own.
inline float shoulder(float x, float z) {
    const float base = layout::sea_level + 17 + 5 * noise(x * .8F, z * .8F) + 2 * noise(x * 2.7F + 60, z * 2.7F);
    const float d = inland(x, z), shore = ease((d + 70) / 230);
    const float land = (base + massif(x, z)) * shore + (layout::sea_level - 8) * (1 - shore);
    const float sand = 1 - ease((std::hypot(x - beach.x, z - beach.y) - beach_half) / 90);
    if (sand <= 0) return land;
    // Dry sand up from the water, then the slope behind; the sea floor shelving gently off it.
    const float profile = layout::sea_level + (d < 0 ? std::max(.05F * d, -7.0F) : d < 80 ? .045F * d : 3.6F + .42F * (d - 80));
    return land + ((d < 80 ? profile : std::min(land, profile)) - land) * sand;
}

// The land at (x, z), given the island's own height there: unchanged inside the old coast.
// Where the new land begins, inside the old waterline: 125 m by the homes on Borda vojo; further on,
// where nothing was built, behind the back of the old beach (or it would be left as a strip of sand).
inline float old_coast(float bearing) { return 125 + 60 * ease((bearing - 211.5F) / 3); }
inline float raised(float x, float z, float island) {
    if (!in_box(x, z)) return island;
    const float out = std::hypot(x, z) - layout::shore_radius(x, z);
    if (out < -185) return island;
    const float bearing = bearing_of(x, z), r = reach(bearing), from = old_coast(bearing);
    if (r <= 0 || out < -from) return island;
    const float w = ease((out + from) / (255 - from)) * ease(r / 160);
    return island + (std::max(island, shoulder(x, z)) - island) * w;
}

} // namespace outland::world::highlands
