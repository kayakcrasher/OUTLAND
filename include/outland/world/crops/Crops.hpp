#pragma once
#include "outland/world/VerdaRegion.hpp"

namespace outland::world::crops {
inline constexpr const char* corn_model = "assets/crops/corn.glb";     // 12 m tiles
inline constexpr const char* wheat_model = "assets/crops/wheat.glb";
// Sows the ranches' fields with the better crops, in place of the map's own tiles, and turns every
// other tile half round so that no pattern shows. Returns the tiles sown. (docs/vakeroj.md)
int install(VerdaRegion& region);
}
