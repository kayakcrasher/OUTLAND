#pragma once
#include "outland/world/VerdaRegion.hpp"

namespace outland::world::fora_haveno {
struct Report { int models{0}, homes{0}, shops{0}, lamps{0}, boats{0}, trees{0}, rocks{0}, cars{0}, missing{0}; };
// Builds the town as a settlement of its own: the streets, the quay, mole and lighthouse, the
// repair shed and towboat, the keepers' house, the square
// and chapel, the terraces and houses, boats, lamps and gardens. The ground under it is Town.hpp's,
// its road (Haveno vojo) one of the highlands'. Run once the map is loaded, after the highlands and
// before the pavements; running it again changes nothing.
Report install(VerdaRegion& region);
}
