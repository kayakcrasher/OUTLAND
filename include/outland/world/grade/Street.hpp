#pragma once
#include "outland/world/VerdaRegion.hpp"

namespace outland::world::grade {
bool clear_ballpark(Vector3 at);
void install(VerdaRegion& region);
void forecourt(Settlement& town,Vector3 at);
}
