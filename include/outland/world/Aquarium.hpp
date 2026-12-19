#pragma once
#include <raylib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

// Akvario de Suda Haveno (docs/aquarium.md): the aquarium on the old harbour yard's plot in Suda
// Haveno's upper town, where the old fish market hall stood, its front to the town's south edge
// street. One model, suda/aquarium.glb from tools/generate_city_kit.py aquarium(), placed by the
// world kit (VerdaWorldKit county_town's harbour yard). Four tanks inside; the model has their
// frames, backdrops, sand, rocks and kelp, the game draws the water and the fish in them.
//
// The model's frame: its origin in the middle of the floor, its front (the entrance) to -Z. Placed
// turned round (yaw 180), so its front faces +z, the street at z 1920.
namespace outland::world::aquarium {

inline constexpr std::string_view name = "Akvario de Suda Haveno";
inline constexpr Vector3 origin{380, 6.15F, 1888};    // on the block's paving
inline constexpr float yaw = 180;
inline constexpr float half_width = 22, half_depth = 14, height = 7.5F, wall = .3F;
inline constexpr float door_half = 1.6F;               // the glazed doors in the front wall

// A tank, in the model's frame: x0..x1, z0..z1, its sand at `floor`, the water to `top`. `glass`:
// the side the visitors look in from ('z' its -z face, 'X' its +x face, 'x' its -x face, 'a' all
// round). (Keep in step with tools/generate_city_kit.py AQ_TANKS.)
struct Tank {
    std::string_view id, name, english;
    float x0, x1, z0, z1, floor, top;
    char glass;
};
inline constexpr std::array<Tank, 4> tanks{{
    {"oceano", "Granda Oceano", "the great ocean", -16, 16, 4.6F, 13.6F, .6F, 5.8F, 'z'},
    {"haveno", "Haveno", "the harbour", -21.6F, -15.4F, -9, 2, .8F, 3.6F, 'X'},
    {"roka", "Roka Bordo", "the rocky shore", 15.4F, 21.6F, -8, 2, .8F, 3.6F, 'x'},
    {"malferma", "Malferma Maro", "the open sea", -4, 4, -5.5F, -.5F, .8F, 3.4F, 'a'},
}};

[[nodiscard]] inline Vector3 to_world(Vector3 local) {
    const float a = yaw * DEG2RAD;
    return {origin.x + local.x * std::cos(a) + local.z * std::sin(a), origin.y + local.y,
            origin.z - local.x * std::sin(a) + local.z * std::cos(a)};
}
[[nodiscard]] inline Vector3 to_local(Vector3 world) {
    const float a = yaw * DEG2RAD, dx = world.x - origin.x, dz = world.z - origin.z;
    return {dx * std::cos(a) - dz * std::sin(a), world.y - origin.y, dx * std::sin(a) + dz * std::cos(a)};
}
// A local heading (degrees, 0 = +z) as a world yaw.
[[nodiscard]] inline float world_yaw(float local) { return local + yaw; }

// In the hall (the player's feet, a margin in from the walls).
[[nodiscard]] inline bool inside(Vector3 world, float margin = 0) {
    const auto p = to_local(world);
    return std::abs(p.x) < half_width - wall - margin && std::abs(p.z) < half_depth - wall - margin && p.y > -1 && p.y < height;
}
// The tank whose box holds `world` (grown by `margin`), else -1.
[[nodiscard]] inline int in_tank(Vector3 world, float margin = 0) {
    const auto p = to_local(world);
    for (std::size_t i = 0; i < tanks.size(); ++i) {
        const auto& t = tanks[i];
        if (p.x > t.x0 - margin && p.x < t.x1 + margin && p.z > t.z0 - margin && p.z < t.z1 + margin && p.y < t.top + .7F) return static_cast<int>(i);
    }
    return -1;
}
// `world` moved out of any tank it has walked into (a body of `radius`), to the nearest glass side.
[[nodiscard]] inline Vector3 keep_out(Vector3 world, float radius) {
    auto p = to_local(world);
    for (const auto& t : tanks) {
        if (!(p.x > t.x0 - radius && p.x < t.x1 + radius && p.z > t.z0 - radius && p.z < t.z1 + radius) || p.y > t.top + .7F) continue;
        const float left = p.x - (t.x0 - radius), right = (t.x1 + radius) - p.x, front = p.z - (t.z0 - radius), back = (t.z1 + radius) - p.z;
        const float best = std::min({left, right, front, back});
        if (best == left) p.x = t.x0 - radius;
        else if (best == right) p.x = t.x1 + radius;
        else if (best == front) p.z = t.z0 - radius;
        else p.z = t.z1 + radius;
    }
    return to_world(p);
}
// A tank's water as a world box (yaw 180 keeps it square to the axes).
[[nodiscard]] inline BoundingBox water(const Tank& t) {
    const auto a = to_world({t.x0, t.floor, t.z0}), b = to_world({t.x1, t.top, t.z1});
    return {{std::min(a.x, b.x), a.y, std::min(a.z, b.z)}, {std::max(a.x, b.x), b.y, std::max(a.z, b.z)}};
}

// The ticket desk: where the visitor stands (USE here), and where the family member behind it stands.
[[nodiscard]] inline Vector3 desk() { return to_world({8.7F, 0, -12.0F}); }
[[nodiscard]] inline bool at_desk(Vector3 feet) {
    const auto d = desk();
    return std::hypot(feet.x - d.x, feet.z - d.z) < 2.0F && std::abs(feet.y - d.y) < 1.6F;
}
// The front door, outside (the map's mark).
[[nodiscard]] inline Vector3 front() { return to_world({0, 0, -half_depth - 2}); }

// The family at work (local points, local headings): Ana at the desk; Stefan at the big window;
// Nela by the harbour tank.
struct Post { Vector3 at; float heading; };
inline constexpr std::array<Post, 3> posts{{
    {{8.7F, 0, -9.7F}, 180},
    {{-11.0F, 0, 3.4F}, 180},
    {{-14.2F, 0, -3.5F}, 90},
}};

} // namespace outland::world::aquarium
