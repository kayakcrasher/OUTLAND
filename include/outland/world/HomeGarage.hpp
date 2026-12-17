#pragma once
#include <raylib.h>
#include <cmath>
#include <string_view>

// Garaĝo Okcidenta (docs/garage.md): the big private garage for sale in Verda City, on the empty
// block west of downtown (between the streets at z -168 and z -84, west of Okcidenta). One model,
// civic/home_garage.glb from tools/generate_city_kit.py home_garage(), placed by the world kit
// (VerdaWorldKit home_garage()); its roller door is civic/home_garage_door.glb, which the game
// lowers into the doorway (closed) or sinks out of sight (open).
//
// The model's frame: its origin in the middle of the floor, +Z to the back wall; the doorway in
// the front wall (z -half_depth), x -door_half..door_half, door_height tall; the apron runs from
// the doorway 19 m down to the street.
namespace outland::world::home_garage {

inline constexpr std::string_view id = "garage_okcidenta";   // in the save's properties when bought
inline constexpr std::string_view name = "Garaĝo Okcidenta";
inline constexpr int price = 100000;
inline constexpr Vector3 origin{-252, 0, -128};               // (y: the ground there)
inline constexpr float yaw = 0;                               // the door toward -Z, the street
inline constexpr float half_width = 13, half_depth = 17, height = 9, wall = .3F;
inline constexpr float door_half = 6, door_height = 6.6F;
inline constexpr float apron = 19;                            // the doorway to the street

[[nodiscard]] inline Vector3 to_world(Vector3 local, float ground = 0) {
    const float a = yaw * DEG2RAD;
    return {origin.x + local.x * std::cos(a) + local.z * std::sin(a), ground + local.y,
            origin.z - local.x * std::sin(a) + local.z * std::cos(a)};
}
[[nodiscard]] inline Vector3 to_local(Vector3 world) {
    const float a = yaw * DEG2RAD, dx = world.x - origin.x, dz = world.z - origin.z;
    return {dx * std::cos(a) - dz * std::sin(a), world.y, dx * std::sin(a) + dz * std::cos(a)};
}
// Inside the walls (a vehicle's centre parked in it, the player on its floor).
[[nodiscard]] inline bool inside(Vector3 world, float margin = 0) {
    const auto p = to_local(world);
    return std::abs(p.x) < half_width - wall - margin && p.z > -half_depth + wall + margin && p.z < half_depth - wall - margin;
}
// Out front, on the apron or in the doorway (where the door rises for its owner).
[[nodiscard]] inline bool out_front(Vector3 world) {
    const auto p = to_local(world);
    return std::abs(p.x) < door_half + 6 && p.z < -half_depth + 3 && p.z > -half_depth - apron - 8;
}
// The doorway's foot, in the middle (where the door model stands), and the keypad post beside it.
[[nodiscard]] inline Vector3 door(float ground = 0) { return to_world({0, 0, -half_depth}, ground); }
[[nodiscard]] inline Vector3 keypad(float ground = 0) { return to_world({door_half + 1.1F, 0, -half_depth - 1.9F}, ground); }
[[nodiscard]] inline bool at_keypad(Vector3 feet) {
    const auto k = keypad(feet.y);
    return std::hypot(feet.x - k.x, feet.z - k.z) < 1.8F;
}

} // namespace outland::world::home_garage
