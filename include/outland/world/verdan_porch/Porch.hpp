#pragma once
// The Verdan island house's back porch (BUG-058): a tiled terrace at the house's floor level outside its back door,
// two steps down to the garden, a parapet and a pot each side, an awning over the door (tools/verdan_porch.py,
// assets/verdan-porch/back_porch.glb, one draw). Laid at load behind every Insula Domo, so the house models, the map
// and the lots stay as they are.
#include "outland/world/VerdaRegion.hpp"
#include <string>

namespace outland::world::verdan_porch {

inline const std::string model = "assets/verdan-porch/back_porch.glb";

// The Insula Domo, as the model cache centres it (its model: front -z, x -6.2..6.2, z -6.925..6.925): its back wall
// at z = 6.475 (generate_city_kit.py: d = 5, the footprint 8.4 in front of it, 5.45 behind), the back door's middle at
// x = 2.1; the porch model's own footprint is 2.14 m deep, so its centre stands 1.07 m out from the wall.
inline constexpr float door_x = 2.1F, back_wall = 6.475F, porch_half_depth = 1.07F, porch_half_width = 1.4F;

struct Report { int laid{0}, skipped{0}, trees{0}; };
// A porch behind every Insula Domo with room for it (nothing solid on its footprint, off the roads); young trees
// standing where it goes are cleared. Once (a second call finds them laid).
Report install(VerdaRegion& region);

}  // namespace outland::world::verdan_porch
