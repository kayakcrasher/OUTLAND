#pragma once
#include <raylib.h>
#include <array>
#include <cmath>
#include <string_view>

// The player's own garages (docs/garage.md):
// - Garaĝo Okcidenta: the big private garage for sale in Verda City, on the empty block west of
//   downtown (between the streets at z -168 and z -84, west of Okcidenta). civic/home_garage.glb
//   from tools/generate_city_kit.py home_garage(); its roller door civic/home_garage_door.glb.
// - Garaĝo ĉe la Maro: the garage beside Domo ĉe la Maro, the house for sale on Suda Haveno's south
//   edge street, looking over the harbour; it comes with the house (suda/home_garage.glb, its door
//   suda/home_garage_door.glb; tools/generate_city_kit.py suda_home_garage()).
// Each is placed by the world kit (VerdaWorldKit home_garage()); the game lowers each door into its
// doorway (closed) or rolls it up out of sight (open).
//
// A model's frame: its origin in the middle of the floor, +Z to the back wall; the doorway in the
// front wall (z -half_depth), x -door_half..door_half, door_height tall; the apron runs from the
// doorway down to the street.
namespace outland::world::home_garage {

struct Garage {
    std::string_view id;          // in the save's properties when bought (a garage sold on its own)
    std::string_view name;
    std::string_view owner;       // the property whose owner it opens for (its own id, or the house's)
    int price;                    // 0: it comes with the house (no keypad sale)
    Vector3 origin;               // (y: the ground there)
    float yaw;                    // the door toward local -Z, the street
    float half_width, half_depth, height, wall;
    float door_half, door_height;
    float apron;                  // the doorway to the street
    std::string_view model, door_model;

    [[nodiscard]] Vector3 to_world(Vector3 local, float ground = 0) const {
        const float a = yaw * DEG2RAD;
        return {origin.x + local.x * std::cos(a) + local.z * std::sin(a), ground + local.y,
                origin.z - local.x * std::sin(a) + local.z * std::cos(a)};
    }
    [[nodiscard]] Vector3 to_local(Vector3 world) const {
        const float a = yaw * DEG2RAD, dx = world.x - origin.x, dz = world.z - origin.z;
        return {dx * std::cos(a) - dz * std::sin(a), world.y, dx * std::sin(a) + dz * std::cos(a)};
    }
    // Inside the walls (a vehicle's centre parked in it, the player on its floor).
    [[nodiscard]] bool inside(Vector3 world, float margin = 0) const {
        const auto p = to_local(world);
        return std::abs(p.x) < half_width - wall - margin && p.z > -half_depth + wall + margin && p.z < half_depth - wall - margin;
    }
    // Out front, on the apron or in the doorway (where the door rises for its owner).
    [[nodiscard]] bool out_front(Vector3 world) const {
        const auto p = to_local(world);
        return std::abs(p.x) < door_half + 6 && p.z < -half_depth + 3 && p.z > -half_depth - apron - 8;
    }
    // In the doorway (where the door won't come down on anything).
    [[nodiscard]] bool in_doorway(Vector3 world) const {
        const auto p = to_local(world);
        return std::abs(p.x) < door_half + 1 && std::abs(p.z + half_depth) < 5;
    }
    // The doorway's foot, in the middle (where the door model stands), and the keypad post beside it.
    [[nodiscard]] Vector3 door(float ground = 0) const { return to_world({0, 0, -half_depth}, ground); }
    [[nodiscard]] Vector3 keypad(float ground = 0) const { return to_world({door_half + 1.1F, 0, -half_depth - 1.9F}, ground); }
    [[nodiscard]] bool at_keypad(Vector3 feet) const {
        const auto k = keypad(feet.y);
        return std::hypot(feet.x - k.x, feet.z - k.z) < 1.8F;
    }
};

// (Keep the sizes in step with tools/generate_city_kit.py: HOME_* and SUDA_GARAGE_*.)
inline constexpr std::array<Garage, 2> garages{{
    {"garage_okcidenta", "Garaĝo Okcidenta", "garage_okcidenta", 100000, {-252, 0, -128}, 0, 13, 17, 9, .3F, 6, 6.6F, 19,
     "civic/home_garage.glb", "civic/home_garage_door.glb"},
    {"garage_ce_la_maro", "Garaĝo ĉe la Maro", "home_domo_ce_la_maro", 0, {349, 6, 1950}, 0, 6.5F, 11.0F, 5.0F, .25F, 3.5F, 4.0F, 11.5F,
     "suda/home_garage.glb", "suda/home_garage_door.glb"},
}};
inline constexpr const Garage& okcidenta = garages[0];

// The garage this door model belongs to, else nullptr.
[[nodiscard]] inline const Garage* by_door(std::string_view model_path) {
    for (const auto& g : garages) if (model_path.ends_with(g.door_model)) return &g;
    return nullptr;
}
[[nodiscard]] inline const Garage* by_id(std::string_view id) {
    for (const auto& g : garages) if (g.id == id) return &g;
    return nullptr;
}

} // namespace outland::world::home_garage
