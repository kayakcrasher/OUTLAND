#pragma once
// The Policio's buildings (the city kit's civic/police_*.glb, tools/generate_city_kit.py):
//   police_hq.glb       Ĉefejo de la Policio, Verda City's headquarters - Art Deco, three storeys
//                       and a basement with the shooting range (the recruits' training: game::career::
//                       TrainingCamp), the Ĉefo's office on the top floor. Its forecourt runs to the kerb.
//   police_garage.glb   the headquarters' motor pool round the corner: four bays, the city's patrol
//                       cars parked in them, nose out.
//   police_station.glb  every other town's station: two storeys, an open garage on its +X side with
//                       the town's patrol car parked in it, nose out.
// Every model's front is its -Z; positions here are in its own frame (its design origin), turned by
// the yaw the world kit places it at.
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raylib.h>
#include <array>
#include <cmath>

namespace outland::world::policio {

inline constexpr const char* hq_model = "assets/verda/city/civic/police_hq.glb";
inline constexpr const char* garage_model = "assets/verda/city/civic/police_garage.glb";
inline constexpr const char* station_model = "assets/verda/city/civic/police_station.glb";

// A model's frame to the world (as the world kit's to_world): `origin` on the ground.
inline Vector3 to_world(Vector3 origin, float yaw, float x, float y, float z) {
    const float a = yaw * DEG2RAD;
    return {origin.x + x * std::cos(a) + z * std::sin(a), origin.y + y, origin.z - x * std::sin(a) + z * std::cos(a)};
}
inline Vector2 to_local(Vector3 origin, float yaw, float x, float z) {
    const float a = yaw * DEG2RAD, dx = x - origin.x, dz = z - origin.z;
    return {dx * std::cos(a) - dz * std::sin(a), dx * std::sin(a) + dz * std::cos(a)};
}

// ---- the headquarters, on Verdkerno's south street beside the highway, its forecourt to the kerb
inline constexpr Vector3 hq_origin{-28, 0, -198};
inline constexpr float hq_yaw = 180;
inline constexpr float storey = 4.0F, slab = .25F;
// The floors' tops: level -1 the basement, 0 the ground floor, 1 the first, 2 the second (the Ĉefo's).
inline constexpr float level(int n) { return static_cast<float>(n) * storey + slab; }
inline constexpr float inner_half_x = 12.7F, inner_half_z = 9.7F;   // inside the outer walls
inline constexpr float lobby_z = -6.5F;                             // just inside the doors (the place's marker)
// The range across the basement's front half: the firing line (x) with the booths behind it,
// downrange +X to the backstop's face; the lanes from z0 to z1 (five, side by side).
inline constexpr float range_line_x = -7.0F, range_backstop_x = 11.1F, range_z0 = -9.7F, range_z1 = -.4F;
inline constexpr int range_lanes = 5;
inline constexpr float range_lane = (range_z1 - range_z0) / range_lanes;
// Where a recruit stands to shoot: in the booths, behind the counter, in the middle lane.
inline constexpr Vector2 range_stand{range_line_x - .55F, (range_z0 + range_z1) * .5F};
// The range officer: in the range office behind the line, at the console, looking out through its
// open window at the booths (local +X, downrange).
inline constexpr Vector2 range_officer{-11.55F, -8.0F};
inline constexpr float range_officer_turn = 90;   // added to hq_yaw
// The Ĉefo, standing behind his desk (beside his chair) before the great window, looking at the
// door (+Z); you talk to him across the desk, from a little further than anyone else.
inline constexpr Vector2 chief_desk{.9F, -6.8F};
inline constexpr float chief_talk = 3.0F;

inline float hq_ground() { return terrain::TerrainHeight::sample(hq_origin.x, hq_origin.z); }
inline Vector3 hq_point(float x, float y, float z) {
    return to_world({hq_origin.x, hq_ground(), hq_origin.z}, hq_yaw, x, y, z);
}
// Under the headquarters the land is dug out for the basement: inside its walls the ground under
// you is its floors, never the land's surface (the land would hold you up at street level, and
// stop a bullet fired along the range).
inline bool in_cellar(float x, float z) {
    if (std::abs(x - hq_origin.x) > 20 || std::abs(z - hq_origin.z) > 20) return false;
    const Vector2 l = to_local(hq_origin, hq_yaw, x, z);
    return std::abs(l.x) < inner_half_x && std::abs(l.y) < inner_half_z;
}
// The basement floor's height in the world (under the cellar).
inline float cellar_floor() { return hq_ground() + level(-1); }
// The gold panel on the lintel over the main doors, where the name goes (its face, in the model's
// frame: the frontispiece's piers stand 1.2 m proud of the front).
inline constexpr Vector3 hq_name_board{0, 3.8F, -11.2F};

// ---- the headquarters' garage: round the corner on the avenue west of it, its doors to the street
inline constexpr Vector3 garage_origin{-66.5F, 0, -205};
inline constexpr float garage_yaw = 90;
inline constexpr float garage_half_x = 11.0F, garage_half_z = 8.0F;   // its walls (the apron reaches out front)
inline constexpr std::array<float, 4> garage_bays{-7.5F, -2.5F, 2.5F, 7.5F};
inline constexpr float garage_bay_z = .5F;                              // a parked car's centre

// The Interceptor the Ĉefo gives a new officer: out on the garage's apron, nose to the street.
inline Vector3 interceptor_at() {
    const Vector3 g{garage_origin.x, terrain::TerrainHeight::sample(garage_origin.x, garage_origin.z), garage_origin.z};
    return to_world(g, garage_yaw, 0, 0, -8.8F);   // (VehicleSystem::spawn sets it 2 m on and 4-8 m aside)
}
inline constexpr float interceptor_yaw = garage_yaw + 180;

// ---- a town's station: its patrol car in the open garage, nose out to the street
inline constexpr Vector2 station_bay{10.0F, -.5F};

} // namespace outland::world::policio
