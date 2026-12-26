#pragma once
#include <raylib.h>

// The sea from the last of the streamed land out to the horizon, for a camera high over the coast.
// `land`: the metres of land and sea already drawn round it (TerrainWorld::reach).
namespace outland::world::terrain {
void draw_open_sea(Vector3 camera, float land);
}
