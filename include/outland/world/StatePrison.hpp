#pragma once
#include <raylib.h>
#include <array>
#include <cmath>

// Ŝtata Malliberejo's layout (city kit civic/state_prison.glb, tools/generate_city_kit.py
// state_prison() and its PRISON_* constants, which mirror these), in the prison's own frame: x
// across, z from the gate (-) to the back (+), metres from the compound's centre. The model's front
// (-Z) faces the ring road (world::layout::prison_center, prison_yaw).
namespace outland::world::prison {

// The perimeter: an 88 x 88 m concrete wall 6.5 m high (razor wire on top), and an outer fence
// 3.5 m beyond it - the patrol strip between - with the gate in the front of both.
inline constexpr float wall_half = 44.0F, wall_height = 6.5F, wall_thick = .6F;
inline constexpr float fence_half = 47.5F, fence_height = 4.2F;
inline constexpr float gate_half = 5.0F;
inline constexpr float inside_half = wall_half - wall_thick;   // the inner face of the wall
// Corner towers: the cabin floor, where a guard stands.
inline constexpr float tower_at = 41.2F, tower_floor = 10.2F;

// Where the police hand prisoners over (outside the fence gate), and where the released walk out.
inline constexpr Vector2 intake{0, -51};
inline constexpr Vector2 release{0, -50};

// The front strip, behind an inner security fence across at z = inner_fence (its gate the middle
// 6 m, a guard booth beside it): the admin block (left), the intake canopy, the infirmary (right).
inline constexpr float inner_fence = -25.0F, inner_gate_half = 3.0F;
inline constexpr Vector2 booth{-5.0F, -26.4F};

// The yard, between the inner fence and the cell block: where the inmates spend the day.
inline constexpr float yard_x0 = -26.0F, yard_x1 = 28.0F, yard_z0 = -23.0F, yard_z1 = 18.0F;
// In it: the basketball court (hoops at each end), the weights pit, the bleachers and the tables.
inline constexpr float court_x0 = -22.0F, court_x1 = -2.0F, court_z0 = -20.0F, court_z1 = -6.0F;
inline constexpr float weights_x0 = 4.0F, weights_x1 = 18.0F, weights_z0 = -20.0F, weights_z1 = -8.0F;
// The weights pit's stations: where you stand to use each (benches and the squat rack, then the
// pull-up bars), facing +x.
inline constexpr std::array<Vector2, 4> benches{{{6.0F, -17.0F}, {6.0F, -13.0F}, {11.0F, -17.0F}, {11.0F, -13.0F}}};
inline constexpr std::array<Vector2, 2> pullup_bars{{{16.0F, -17.5F}, {16.0F, -12.5F}}};
inline constexpr float bleachers_x0 = -22.0F, bleachers_x1 = -8.0F, bleachers_z0 = 2.0F, bleachers_z1 = 6.5F;
inline constexpr std::array<Vector2, 6> tables{{{6.0F, 2.0F}, {12.0F, 2.0F}, {18.0F, 2.0F}, {6.0F, 9.0F}, {12.0F, 9.0F}, {18.0F, 9.0F}}};
// The storm drain in the yard's back corner (an iron grate), and where its culvert comes out
// beyond the back wall (escape).
inline constexpr Vector2 drain{-24.5F, 16.0F};
inline constexpr Vector2 culvert_out{-24.5F, 46.0F};
inline constexpr Vector2 culvert_exit{-24.5F, 50.5F};   // where a man who got down the drain crawls out, past the fence

// The laundry (enterable): west of the yard, its door on the yard side, its loading door to the
// service bay in the front strip, where the laundry truck backs up.
inline constexpr float laundry_x0 = -43.4F, laundry_x1 = -28.0F, laundry_z0 = -22.0F, laundry_z1 = -2.0F;
inline constexpr Vector2 laundry_door{-28.0F, -12.0F};
inline constexpr Vector2 laundry_hamper{-31.5F, -18.5F};   // the dirty-laundry carts by the loading door
inline constexpr Vector2 laundry_truck{-36.5F, -29.5F};   // the truck at the dock, nose to the gate
inline constexpr Vector2 truck_drop{8.0F, -64.0F};        // down the road, where a man in the laundry rolls out

// The mess hall (enterable): east of the yard, its door on the yard side, the serving counter
// along the far wall.
inline constexpr float mess_x0 = 30.0F, mess_x1 = 43.4F, mess_z0 = -22.0F, mess_z1 = 14.0F;
inline constexpr Vector2 mess_door{30.0F, -4.8F};
inline constexpr Vector2 mess_counter{40.0F, -4.0F};      // in front of the counter
inline constexpr std::array<Vector2, 6> mess_tables{{{33.5F, -17.0F}, {33.5F, -10.0F}, {33.5F, 3.0F}, {33.5F, 10.0F}, {37.0F, -17.0F}, {37.0F, 10.0F}}};

// The cell block across the back (two storeys; the ground floor enterable): the yard door in its
// front wall, a day room, sixteen cells along the back wall (open barred fronts, a bunk and a toilet
// each) and, walled off at the east end, the SHU's two solitary cells behind steel doors.
inline constexpr float block_x0 = -40.0F, block_x1 = 40.0F, block_z0 = 20.0F, block_z1 = 43.4F;
inline constexpr float yard_door_half = 1.6F;
inline constexpr float cell_x0 = -38.0F, cell_w = 4.0F, cell_front = 37.4F, cell_back = 43.0F;
inline constexpr int cells = 16;
inline constexpr float shu_x0 = cell_x0 + cells * cell_w, shu_x1 = block_x1 - .4F, shu_front = 34.4F;
inline constexpr float shu_mid = (shu_x0 + shu_x1) * .5F;
inline constexpr Vector2 desk{4.1F, 21.8F};                // the guard's desk inside the yard door
// The player's cell (the sixth from the west), and where to stand to lie on its bunk.
inline constexpr int player_cell = 5;
inline constexpr Vector2 cell_floor{cell_x0 + player_cell * cell_w + 2.1F, cell_front + 2.6F};
inline constexpr Vector2 cell_bunk{cell_x0 + player_cell * cell_w + 3.4F, cell_front + 3.6F};
inline constexpr Vector2 shu_floor{shu_mid - 1.6F, shu_front + 5.4F};
inline constexpr Vector2 shu_bunk{shu_mid - .7F, shu_front + 6.5F};

// A point in the prison's frame to the world (y left as given).
inline Vector3 to_world(Vector3 centre, float yaw_degrees, float x, float y, float z) {
    const float a = yaw_degrees * DEG2RAD;
    return {centre.x + x * std::cos(a) + z * std::sin(a), centre.y + y, centre.z - x * std::sin(a) + z * std::cos(a)};
}
// The world to the prison's frame (y left as given).
inline Vector3 to_local(Vector3 centre, float yaw_degrees, Vector3 p) {
    const float a = yaw_degrees * DEG2RAD, dx = p.x - centre.x, dz = p.z - centre.z;
    return {dx * std::cos(a) - dz * std::sin(a), p.y, dx * std::sin(a) + dz * std::cos(a)};
}
// Inside the walls.
inline bool inside(Vector3 local) { return local.x > -inside_half && local.x < inside_half && local.z > -inside_half && local.z < inside_half; }

}  // namespace outland::world::prison
