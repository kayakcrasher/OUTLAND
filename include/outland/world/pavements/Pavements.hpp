#pragma once
#include "outland/world/VerdaRegion.hpp"

namespace outland::world::pavements {
struct Report {
    int fences{0};    // garden fences set back off the pavement's line
    int lifted{0};    // pieces taken up: across a street's mouth, sunk in a slope, stray scraps
    int laid{0};      // pieces laid: the gaps, the corners, the slopes
    int turned{0};    // lamps turned to reach over their street
    int moved{0};     // lamps brought to the kerb
    int stood{0};     // lamps stood on their ground (they floated over it, or were sunk in it)
    int filled{0};    // fill tiles laid: Transporto's yard, the Levita plazas, the gaps to lots and works
};
// Mends the town pavements and the street lamps once the map is loaded (docs/pavements.md). Run
// after everything else that lays paving. Running it again changes nothing.
Report install(VerdaRegion& region);
}
