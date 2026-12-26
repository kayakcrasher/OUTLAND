#pragma once
#include "outland/world/Building.hpp"
#include "outland/world/Road.hpp"
#include "outland/world/TreeKinds.hpp"
#include <raylib.h>
#include <vector>

// The procedural world's drawing, one piece at a time and at an explicit level of detail, so it can
// be recorded once into static meshes (engine::GeometryRecorder) instead of rebuilt every frame.
namespace outland::world::geometry {
void building(const Building& building, bool detailed);   // detailed: within 90 m; without the front door
void building_door(const Building& building);              // the front door, as open as it is now
// lod 0 within 65 m, 1 within 140 m, 2 beyond; the kind and height as the tree asset carries them.
void tree(Vector3 position, int lod, TreeKind kind = TreeKind::Street, float height = 7);
int road_segments(const Road& road);                      // 2 m ribbon segments
int road_columns(const Road& road);                       // strips across it, none wider than 2 m
// The ribbon's vertex `i` segments along and `k` strips across (k 0 and road_columns: its two
// edges), on the land and 6 cm over it.
Vector3 road_vertex(const Road& road, int i, int k);
// The height of the ribbon as drawn over (x, z); NaN off the road.
float road_surface(const Road& road, float x, float z);
// Segments [begin, end). joints: 1 rounds the start, 2 the end - a disc under the ribbon that fills
// the notch a bend leaves where this road meets the next one at an angle.
inline constexpr unsigned road_joint_start = 1, road_joint_end = 2;
// over: the roads it gives way to (roads::give_way): it isn't drawn where they are.
void road(const Road& road, int begin, int end, unsigned joints = 0, const std::vector<Road>* over = nullptr);
}
