#pragma once
#include "outland/world/VerdaRegion.hpp"

namespace outland::world::driveways {
// Moves the street lamps that stand in a rig's way: in front of the depot's parked rigs, in the
// mouths of the freight yards, in Freŝa Roka's loading driveway, at its
// workshop's doors - and the tree in La Ringo's truck park. Returns how many it moved.
int install(VerdaRegion& region);
}
