#pragma once
#include "outland/world/WorldAsset.hpp"
#include <string_view>

namespace outland::world { class VerdaRegion; }

// Verda's own street lamps, bus shelters and stop signs (assets/street-furniture) in place of the
// downloaded ones the saved map names. Ids stay as they were, so whatever knows a stop by its id
// still finds it. Benches and the ferry's waiting shelter are left alone.
namespace outland::world::street_furniture {

// The new lamps: post at local x -.677, arm along +x, lens at 6.14 m.
bool lamp(std::string_view model_path);
// A bus shelter of either kind, old or new, on the island line or not.
bool shelter(std::string_view model_path);
// A shelter Linio 1 calls at: the transit kit's, and those put in their place. The wooden shelters
// in the squares never were stops of the line, and are not now that they share its model.
bool line_stop(const WorldAsset& asset);

// Swaps one asset's model, if it is one of the old ones. Shelters and the tall posts turn to the
// nearest road; street lights keep their place and heading.
bool dress(WorldAsset& asset, const VerdaRegion& region);

struct Swapped { int lamps{0}, shelters{0}, signs{0}; };
// The whole region. Runs after everything that looks for the old models by name; again does nothing.
Swapped install(VerdaRegion& region);

}
