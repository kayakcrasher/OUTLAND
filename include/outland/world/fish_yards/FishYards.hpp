#pragma once
#include "outland/world/VerdaRegion.hpp"
#include <string>
// La Fiŝkompanio's yards (docs/fish-yards.md): a landing hall, a quay crane and the net gear at the
// east end of Suda Haveno's quay, and the same by the fishers' jetty at Porto Luma. Where the boss
// stands and the boats lie is in game/fishing_company/Yards.hpp; these are the buildings round them.
namespace outland::world::fish_yards {
inline constexpr const char* hall = "assets/fish_yards/hall.glb";
inline constexpr const char* crane = "assets/fish_yards/crane.glb";
inline constexpr const char* gear = "assets/fish_yards/gear.glb";
inline constexpr const char* gangway = "assets/fish_yards/gangway.glb";
inline constexpr const char* trawler = "assets/fish_yards/trawler.glb";   // the company's own boats
struct Placed { int models{0}, missing{0}; };
// Puts them up once the map is loaded. One that would stand on something of the map's (a player's own
// map) is left out and counted as missing; a second call does nothing.
Placed install(VerdaRegion& region);
}
