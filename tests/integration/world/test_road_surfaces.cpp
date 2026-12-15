// The land never shows through the roads.
//
// Every settlement road is drawn as a ribbon over the land (world::geometry::road), and the land as
// a grid of chunks (TerrainChunk) whose triangles span several metres. Where the grid's triangles
// stand higher than the ribbon, grass shows through the asphalt. This samples each road's surface
// as drawn and the land as drawn beneath it, at the grid each chunk is built at (and drawn a little
// lower under the roads: TerrainChunk::sink).
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/RegionGeometry.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/terrain/TerrainChunk.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/terrain/TerrainWorld.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <map>
#include <string>

using namespace outland;
namespace terrain = world::terrain;

int main() {
    world::VerdaRegion region(true);
    if (!creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map")) { std::cerr << "no map\n"; return 1; }
    const auto& highways = world::highways::network(region);
    terrain::TerrainChunk::pave(region);   // as the game does once the map is loaded
    constexpr float chunk = 128;
    // The land as a chunk draws it at (x, z).
    const auto drawn = [&](float x, float z) {
        const int cx = static_cast<int>(std::floor(x / chunk)), cz = static_cast<int>(std::floor(z / chunk));
        const int cells = std::clamp(terrain::TerrainWorld::resolution_for(cx, cz, 0), 1, 254);
        return terrain::TerrainChunk::drawn_height(cx, cz, chunk, cells, x, z);
    };
    struct Tally { int samples = 0, through = 0; float worst = 0; Vector3 at{}; };
    std::map<std::string, Tally> tallies;
    int roads = 0;
    for (const auto& town : region.settlements())
        for (std::size_t i = 0; i < town.roads.size(); ++i) {
            const auto& road = town.roads[i];
            if (highways.info(static_cast<std::size_t>(&town - region.settlements().data()), i)) continue;
            if (road.type == world::RoadType::Ramp || road.type == world::RoadType::Roundabout) continue;
            const float dx = road.end.x - road.start.x, dz = road.end.z - road.start.z, length = std::hypot(dx, dz);
            if (length < .01F || road.width <= 0) continue;
            ++roads;
            auto& tally = tallies[town.id];
            for (float s = 0; s <= length; s += .7F)
                for (float u = -.5F; u <= .5F; u += .125F) {
                    const float x = road.start.x + dx * s / length + dz / length * road.width * u;
                    const float z = road.start.z + dz * s / length - dx / length * road.width * u;
                    const float surface = world::geometry::road_surface(road, x, z);
                    const float land = drawn(x, z);
                    ++tally.samples;
                    if (land > surface - .005F) {
                        ++tally.through;
                        if (land - surface > tally.worst) {tally.worst = land - surface; tally.at = {x, land, z};}
                    }
                }
        }
    int through = 0, samples = 0;
    float worst = 0;
    for (const auto& [id, t] : tallies) {
        samples += t.samples; through += t.through; worst = std::max(worst, t.worst);
        if (t.through) std::printf("%-28s %7d of %8d samples under the land, worst %.2f m at (%.0f, %.0f)\n", id.c_str(), t.through, t.samples, t.worst, t.at.x, t.at.z);
    }
    std::printf("%d roads, %d of %d samples with the land over the road\n", roads, through, samples);
    // Before: 3685 samples, up to a metre (the ribbons' two edges only, the backroads' banks on the
    // coarse grid, the land drawn as it lies). Now a handful remain, a few centimetres, where a
    // track's edge runs onto its bank - well inside the road shader's depth pull.
    bool ok = true;
    const auto check = [&](bool condition, const char* what) { if (!condition) {std::cerr << "FAILED: " << what << '\n'; ok = false;} };
    check(roads > 800, "the map's roads loaded");
    check(through * 10000 < samples, "the land under fewer than one sample in 10000");
    check(worst < .08F, "nowhere more than 8 cm over the road");
    return ok ? 0 : 1;
}
