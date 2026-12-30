#pragma once
// Where a police patrol shows the flag: every town but the Vakeroj's ranches, at the point of its
// streets nearest its centre. (Five towns are built round a square: their centre is 40 m from the
// nearest street, as far as Career::patrol_radius reaches, so driving through town counted for
// nothing. BUG-076.)
#include "outland/game/career/Career.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include <vector>

namespace outland::game::career {

[[nodiscard]] inline std::vector<TownSpot> patrol_stops(const world::VerdaRegion& region, const world::roads::RoadGraph& graph) {
    std::vector<TownSpot> stops;
    for (const auto& town : region.settlements()) {
        if (town.id.starts_with("ranch_")) continue;
        const auto spot = graph.nearest(town.center);
        stops.push_back({town.name, spot.edge >= 0 ? spot.point : town.center});
    }
    return stops;
}

} // namespace outland::game::career
