#pragma once
#include <raylib.h>

namespace outland::world::terrain {
// Cuts a pit in a drawn piece of land (before it is uploaded): between (x0, z0) and (x1, z1) the land
// is drawn at `floor` instead, its edges exactly on the rectangle's whatever the mesh's grid. Only
// what is drawn; the ground people stand on is WorldCollision's. False if the mesh lies clear of it.
bool dig(Mesh& mesh, float x0, float z0, float x1, float z1, float floor);
}
