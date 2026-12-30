#pragma once
// The whole island as the game builds it: the saved map, then everything the game lays on it when it
// loads, in Renderer.cpp's order. A pass added there belongs here too, and its option in the
// OUTLAND_WORLD_PASSES list in CMakeLists.txt.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#ifdef OUTLAND_GARDEN_HOUSES
#include "outland/world/garden-houses/Houses.hpp"
#endif
#ifdef OUTLAND_HOUSEWRIGHT
#include "outland/world/housewright/Buildings.hpp"
#endif
#ifdef OUTLAND_VERDAN_PORCH
#include "outland/world/verdan_porch/Porch.hpp"
#endif
#ifdef OUTLAND_HOMESTEAD
#include "outland/world/homestead/Board.hpp"
#endif
#ifdef OUTLAND_SIDEWALKS
#include "outland/world/sidewalks/Paving.hpp"
#endif
#ifdef OUTLAND_GRADE
#include "outland/world/grade/Street.hpp"
#endif
#ifdef OUTLAND_QUAY
#include "outland/world/quay/Approach.hpp"
#endif
#ifdef OUTLAND_DRIVEWAYS
#include "outland/world/driveways/Lamps.hpp"
#endif
#ifdef OUTLAND_BANKA
#include "outland/game/banka/Bank.hpp"
#endif
#ifdef OUTLAND_ROKA
#include "outland/world/roka/Park.hpp"
#include "outland/world/roka/Works.hpp"
#endif
#ifdef OUTLAND_HIGHLANDS
#include "outland/world/highlands/Highlands.hpp"
#endif
#ifdef OUTLAND_FORA_HAVENO
#include "outland/world/fora_haveno/ForaHaveno.hpp"
#endif
#ifdef OUTLAND_COAST
#include "outland/world/insulo/Insulo.hpp"
#include "outland/world/kabo/Kabo.hpp"
#endif
#ifdef OUTLAND_CROPS
#include "outland/world/crops/Crops.hpp"
#endif
#ifdef OUTLAND_LONE_FARM
#include "outland/world/lone_farm/Farm.hpp"
#endif
#ifdef OUTLAND_FISH_YARDS
#include "outland/world/fish_yards/FishYards.hpp"
#endif
#ifdef OUTLAND_BALLPARK_LOTS
#include "outland/world/ballpark_lots/Lots.hpp"
#endif
#ifdef OUTLAND_PAVEMENTS
#include "outland/world/pavements/Pavements.hpp"
#endif
#ifdef OUTLAND_STREET_FURNITURE
#include "outland/world/street_furniture/Furniture.hpp"
#endif
#include <string>

namespace outland::test {
inline bool load_installed_world(world::VerdaRegion& region, const std::string& root) {
    if (!creator::CreatorMapIO::load(region, root + "/maps/verda_world.map")) return false;
#ifdef OUTLAND_HOMESTEAD
    world::homestead::clear_kitchen(region);
#endif
#ifdef OUTLAND_SIDEWALKS
    world::sidewalks::install(region);
#endif
#ifdef OUTLAND_GRADE
    world::grade::install(region);
#endif
#ifdef OUTLAND_QUAY
    world::quay::install(region);
#endif
#ifdef OUTLAND_DRIVEWAYS
    world::driveways::install(region);
#endif
#ifdef OUTLAND_BANKA
    game::banka::clear_front(region);
#endif
#ifdef OUTLAND_ROKA
    world::roka::install(region);
    world::roka::install_park(region);
#endif
#ifdef OUTLAND_HIGHLANDS
    world::highlands::install(region);
#endif
#ifdef OUTLAND_FORA_HAVENO
    world::fora_haveno::install(region);
#endif
#ifdef OUTLAND_COAST
    world::kabo::install(region);
    world::insulo::install(region);
#endif
#ifdef OUTLAND_CROPS
    world::crops::install(region);
#endif
#ifdef OUTLAND_LONE_FARM
    world::lone_farm::install(region);
#endif
#ifdef OUTLAND_FISH_YARDS
    world::fish_yards::install(region);
#endif
#ifdef OUTLAND_BALLPARK_LOTS
    world::ballpark_lots::install(region);
#endif
#ifdef OUTLAND_PAVEMENTS
    world::pavements::install(region);
#endif
#ifdef OUTLAND_GARDEN_HOUSES
    world::garden_houses::install(region);
#endif
#ifdef OUTLAND_HOUSEWRIGHT
    world::housewright::install(region);
#endif
#ifdef OUTLAND_VERDAN_PORCH
    world::verdan_porch::install(region);
#endif
#ifdef OUTLAND_STREET_FURNITURE
    world::street_furniture::install(region);
#endif
    world::physics::WorldCollision::invalidate_index();
    return true;
}
}
