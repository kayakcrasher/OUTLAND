#pragma once
#include "outland/world/VerdaLayout.hpp"
#include <raylib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

// The boat ramps, Lanĉejoj (docs/trailers.md): a concrete slipway down into the sea in each
// coastal town, where a boat comes off her trailer and goes back on. Each is one model,
// civic/boat_ramp_<town>.glb from tools/generate_city_kit.py boat_ramp(length, drop), placed by
// the world kit (VerdaWorldKit boat_ramps()).
//
// The model's frame: its origin at the top of the slipway in the middle, +Z down it to the sea.
// The slipway is half_width either side, `length` long, and falls `drop` from the top to its
// foot (1.4 m under the sea, or near it). A wooden jetty runs along its +x side.
namespace outland::world::boat_ramps {

inline constexpr float half_width = 3.5F;

struct Ramp {
    std::string_view id, name;
    Vector3 origin;   // the top of the slipway, in the middle
    float yaw;        // degrees: down the slipway toward (sin yaw, cos yaw)
    float length, drop;
    bool road;        // a road runs to its top (the island's own boat haulers call here)

    [[nodiscard]] Vector3 to_world(Vector3 local) const {
        const float a = yaw * DEG2RAD;
        return {origin.x + local.x * std::cos(a) + local.z * std::sin(a), origin.y + local.y,
                origin.z - local.x * std::sin(a) + local.z * std::cos(a)};
    }
    [[nodiscard]] Vector3 to_local(Vector3 world) const {
        const float a = yaw * DEG2RAD, dx = world.x - origin.x, dz = world.z - origin.z;
        return {dx * std::cos(a) - dz * std::sin(a), world.y - origin.y, dx * std::sin(a) + dz * std::cos(a)};
    }
    // The slipway's surface `z` metres down it (local; the top's height at z <= 0).
    [[nodiscard]] float surface(float z) const { return origin.y - drop * std::clamp(z / length, 0.0F, 1.0F); }
    // On the slipway (its concrete, within `margin` of its edges).
    [[nodiscard]] bool on(Vector3 world, float margin = 0) const {
        const auto p = to_local(world);
        return std::abs(p.x) < half_width + margin && p.z > -margin && p.z < length + margin;
    }
    // Where the slipway meets the sea (metres down it).
    [[nodiscard]] float waterline() const { return std::clamp((origin.y - layout::sea_level) / drop * length, 0.0F, length); }
    // Near enough to work the slipway: on it, or on the ground just above its top.
    [[nodiscard]] bool near(Vector3 world, float margin = 6) const {
        const auto p = to_local(world);
        return std::abs(p.x) < half_width + margin && p.z > -margin - 10 && p.z < length + margin;
    }
    // Where a boat `boat_length` long floats off the foot (in the water, her bow up the slipway).
    [[nodiscard]] Vector3 launch(float boat_length) const {
        auto p = to_world({0, 0, length + boat_length * .5F + 1.5F});
        p.y = layout::sea_level;
        return p;
    }
    [[nodiscard]] float launch_yaw() const { return yaw + 180; }
    // The water off the foot, where a boat comes to be winched back on.
    [[nodiscard]] Vector3 foot() const {
        auto p = to_world({0, 0, length + 3});
        p.y = layout::sea_level;
        return p;
    }
    // The top, on the road side (a sign stands here).
    [[nodiscard]] Vector3 top() const { return to_world({0, 0, -4}); }
};

// (Keep the numbers in step with tools/generate_city_kit.py boat_ramp: length, drop.)
// Espera Strando: down the beach west of the pier. Porto Luma: the shore south of the fishers'
// quay. Suda Haveno: off the shore just west of the quay. Roka: the shore west of the trailer
// park, down the hill: Vojo al Lanĉejo (roka_road) comes down from the end of the park's track.
inline constexpr std::array<Ramp, 4> ramps{{
    {"ramp_strando", "Lanĉejo Espera Strando", {-227.34F, layout::sea_level + 1.88F, -2540.61F}, 195, 78, 2.74F, true},
    {"ramp_luma", "Lanĉejo Porto Luma", {2131.0F, layout::sea_level + 4.24F, -500.41F}, 150, 35, 5.33F, true},
    {"ramp_suda", "Lanĉejo Suda Haveno", {34.66F, layout::sea_level + 5.54F, 2110.61F}, 345, 36, 6.67F, true},
    {"ramp_roka", "Lanĉejo Roka", {-2144.0F, layout::sea_level + 3.38F, -26.0F}, 270, 37, 4.60F, true},
}};

// Vojo al Lanĉejo, Roka's ramp road: 7 m of gravel (Sovaĝejo's roads are dirt; this one takes
// trailers) off the trailer park's track at (-1938, -19), south-west down the gentle side of the
// hill, then north along the shore to just above the top of the slipway (the last point, on its
// centre line: back down it from there). It follows the land: mostly 10%, 17% at the steepest.
inline constexpr float roka_road_width = 7;
inline constexpr std::array<Vector3, 8> roka_road{{
    {-1938.07F, 0, -18.78F}, {-1950.0F, 0, 25.0F}, {-1965.0F, 0, 90.0F}, {-2050.0F, 0, 140.0F}, {-2120.0F, 0, 145.0F},
    {-2136.0F, 0, 60.0F}, {-2136.0F, 0, 10.0F}, {-2132.0F, 0, -26.0F},
}};

// The ramp whose slipway (or the ground just above it) holds `world`, else nullptr.
[[nodiscard]] inline const Ramp* at(Vector3 world, float margin = 6) {
    for (const auto& r : ramps) if (r.near(world, margin)) return &r;
    return nullptr;
}
// The ramp whose foot is within `radius` of `world` (a boat come to be winched on), else nullptr.
[[nodiscard]] inline const Ramp* off_foot(Vector3 world, float radius) {
    for (const auto& r : ramps) {
        const auto f = r.foot();
        if (std::hypot(f.x - world.x, f.z - world.z) < radius) return &r;
    }
    return nullptr;
}

} // namespace outland::world::boat_ramps
