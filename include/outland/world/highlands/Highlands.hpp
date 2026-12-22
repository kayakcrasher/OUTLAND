#pragma once
#include "outland/world/VerdaRegion.hpp"

namespace outland::world::highlands {
struct Report {
    int roads{0}, trees{0}, rocks{0}, homes{0}, props{0}, cars{0};
    int reseated{0};   // the map's own trees set back on the land where it rose
};
// Lays the dirt roads on the island's north-west shoulder and settles it: the secluded beach, the
// camp and lookouts, the homes, the woods and rock faces (docs/highlands.md). The land itself is
// world/highlands/Land.hpp, shaped in TerrainHeight. Run once the map is loaded; running it again
// changes nothing.
Report install(VerdaRegion& region);
}
