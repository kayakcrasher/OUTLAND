#pragma once
#include "outland/world/VerdaLayout.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <raylib.h>

// Fora Haveno (Far Harbour), the little harbour town at the far end of the north-west highlands
// (docs/fora-haveno.md): where it lies, the ground it stands on, its streets. Header-only, like the
// highlands' own land: the terrain asks it for every point near by.
//
// Its plan is laid out in its own frame: x along the quay (east), z inland from the quay's face, so
// the sea is at negative z. tools/fora_haveno_models.py builds its models in the same frame.
namespace outland::world::fora_haveno {

inline constexpr const char* id = "fora_haveno";
inline constexpr const char* name = "Fora Haveno";

// The middle of the quay's face, and the way the town is turned: the quay faces north-north-west.
inline constexpr Vector2 quay{-2640, -2566};
inline constexpr float yaw = 25;
inline constexpr float yaw_cos = .90630779F, yaw_sin = .42261826F;

inline constexpr Vector3 at(float x, float z, float y = 0) {
    return {quay.x + x * yaw_cos + z * yaw_sin, y, quay.y - x * yaw_sin + z * yaw_cos};
}
inline constexpr Vector2 local(float world_x, float world_z) {
    const float dx = world_x - quay.x, dz = world_z - quay.y;
    return {dx * yaw_cos - dz * yaw_sin, dx * yaw_sin + dz * yaw_cos};
}

// Two levels: the quay and its street, 3 m over the sea, and the upper town, 2.6 m above that.
inline constexpr float low = layout::sea_level + 3, high = low + 2.6F;
inline constexpr float berth = layout::sea_level - 7;
inline constexpr float quay_half = 98, quay_deep = 24;
inline constexpr float half = 101, back = 141;                 // the level ground's half width, and how far it goes inland
inline constexpr float slope_from = 47, slope_to = 80;         // where the side streets climb
inline constexpr float square_half = 25, square_z0 = 34.5F, square_step = 52;

// The streets: three across, four up and down, 7 m wide (the quay street 8).
inline constexpr float quay_street = 28, middle_street = 86, back_street = 132;
inline constexpr std::array<float, 4> cross_streets{-94.5F, -31.5F, 31.5F, 94.5F};
inline constexpr float street = 7, quay_street_width = 8, pavement = 2.5F;

// The mole and the lighthouse at its end.
inline constexpr Vector2 mole_elbow{-94, -84}, mole_head{-26, -106};
inline constexpr float mole_half = 4, head_radius = 9.5F, quay_top = .12F;
inline constexpr float gallery = 19.8F, lamp_height = 24.2F;   // over the lighthouse's foot

// The family trade at the quay's west end - the tackle shop in the terrace, the boat repair shed on
// the quay, the towboat at her berth - and the lighthouse keepers' yard, built out from the mole's
// harbour side this far along its second leg.
inline constexpr Vector2 boat_shed{-73.5F, 15}, towboat{-81.2F, -3.2F};
inline constexpr float keepers_along = 50;
inline constexpr float keepers_reach = 16, keepers_half = 9;    // how far the yard goes out from the mole's middle, and along it
// Their markers, by name: who lives and works there is settled in game::fora_haveno.
inline constexpr const char *tackle_post = "fora_place_tackle", *tackle_home = "fora_home_tackle", *shed_post = "fora_place_boat_shed",
                            *towboat_post = "fora_quay_towboat", *lighthouse_post = "fora_place_lighthouse", *keepers_home = "fora_home_keepers";

// (The quay's model carries the stage from the stair's head to the towboat's bow: move one, move both.)
// The rowing boat anyone may take, at the landing stage below the quay's water stair (she lies along it).
inline constexpr Vector2 row_boat{-59, -4.3F};

// The house that stands empty, up the hill and looking down it to the quay: the towboat's skipper lends
// it to whoever the sea brings in (game::fora_haveno::lodging), with a pickup on the plot beside it.
inline constexpr const char* lodging = "fora_lodging";
inline constexpr Vector2 lodging_house{-63, 99.5F}, lodging_pickup{-55.6F, 97.5F}, skipper{-74.2F, 2.4F}, ashore{-70.6F, 4.4F};
inline constexpr float lodging_pickup_yaw = yaw + 180;   // nose to the street: W drives off
inline constexpr Vector3 lodging_size{9, 3.4F, 8};

// The land under the town, `x`, `z` in its own frame (inside the level ground).
inline float level(float x, float z) {
    const auto rise = [](float from, float to, float v) { return std::clamp((v - from) / (to - from), 0.0F, 1.0F); };
    const float streets = rise(slope_from, slope_to, z), square = rise(square_step + 2, slope_to, z);   // (the square stays level up to its steps)
    const float w = std::clamp((square_half + .5F - std::abs(x)) / 2, 0.0F, 1.0F);
    return low + (high - low) * (streets + (square - streets) * w);
}

// Reach of anything here: outside this the land is as it was.
inline constexpr float reach = 230;
inline bool close(float world_x, float world_z) {
    const Vector2 p = local(world_x, world_z);
    return std::abs(p.x) < half + 75 && p.y > -reach && p.y < back + 75;
}

// The land at a world point, given what it was: levelled for the town, banked up to the hill behind
// and down to the shore either side, and dredged along the quay.
inline float shaped(float world_x, float world_z, float height) {
    if (!close(world_x, world_z)) return height;
    const Vector2 p = local(world_x, world_z);
    // (Under the quay the ground stops short of its face: the wall stands in the water.)
    constexpr float front = 6;
    const float cx = std::clamp(p.x, -half, half), cz = std::clamp(p.y, front, back);
    const float off = std::hypot(p.x - cx, p.y - cz);
    if (p.y >= front || std::abs(p.x) > quay_half) {
        float ground = level(cx, cz);
        if (p.y < quay_deep && std::abs(p.x) < quay_half) ground = low - .55F * std::clamp((quay_deep - p.y) / 2, 0.0F, 1.0F);   // (the quay's own stones are the ground there)
        // Cut banks at about 1 in 1.6, eased at the foot; fill at 1 in 2.6, as rough ground tips.
        const float run = off * off / (off + 5);
        height = std::clamp(height, ground - .38F * run, ground + .62F * run);
    }
    // The berth: deep water along the whole face and out past the mole.
    if (p.y < front) {
        const float along = std::max(0.0F, std::abs(p.x) - quay_half + 2) / 16, out = std::max(0.0F, -p.y - 150) / 60;
        const float w = std::clamp(1 - along, 0.0F, 1.0F) * std::clamp(1 - out, 0.0F, 1.0F) * std::clamp((front - p.y) / 5, 0.0F, 1.0F);
        height = std::min(height, height + (berth - height) * w);
    }
    return height;
}

// On the level ground itself, or its slope up.
inline bool on_level(float world_x, float world_z) {
    const Vector2 p = local(world_x, world_z);
    return std::abs(p.x) < half + 1 && p.y > quay_deep - 2 && p.y < back + 1;
}

// Whether the town's ground (or the quay, or the mole) is within `margin` metres.
inline bool near(float world_x, float world_z, float margin) {
    if (!close(world_x, world_z)) return false;
    const Vector2 p = local(world_x, world_z);
    if (std::abs(p.x) < half + margin && p.y > -margin && p.y < back + margin) return true;
    const auto leg = [&](Vector2 a, Vector2 b) {
        const float dx = b.x - a.x, dz = b.y - a.y, t = std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dz) / (dx * dx + dz * dz), 0.0F, 1.0F);
        return std::hypot(p.x - a.x - dx * t, p.y - a.y - dz * t) < head_radius + margin;
    };
    const float length = std::hypot(mole_head.x - mole_elbow.x, mole_head.y - mole_elbow.y);
    const Vector2 way{(mole_head.x - mole_elbow.x) / length, (mole_head.y - mole_elbow.y) / length}, off{p.x - mole_elbow.x, p.y - mole_elbow.y};
    const float along = off.x * way.x + off.y * way.y - keepers_along, out = off.y * way.x - off.x * way.y;
    if (std::abs(along) < keepers_half + margin && out > -margin && out < keepers_reach + margin) return true;
    return leg({mole_elbow.x, 0}, mole_elbow) || leg(mole_elbow, mole_head);
}

} // namespace outland::world::fora_haveno
