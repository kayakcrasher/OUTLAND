// The truckers' lots (docs/driveways.md): a rig rolls from the road onto each without a ledge or a
// kerb, no grass stands over the way in or the lot, and no lamp stands in the way.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/Supermarkets.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/driveways/Driveways.hpp"
#include "outland/world/driveways/Lamps.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/terrain/TerrainChunk.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/terrain/TerrainWorld.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace outland::world;
using terrain::TerrainHeight;

namespace {
float drawn(float x, float z) {
    const int cx = static_cast<int>(std::floor(x / 128)), cz = static_cast<int>(std::floor(z / 128));
    return terrain::TerrainChunk::drawn_height(cx, cz, 128, std::clamp(terrain::TerrainWorld::resolution_for(cx, cz, 0), 1, 254), x, z);
}
float ground(const VerdaRegion& region, float x, float z) {
    const float top = TerrainHeight::sample(x, z) + 1;
    return physics::WorldCollision::ground_height({x, top, z}, top, region);
}

// Rolling up a cut, from the road onto the lot's asphalt, at every wheel track across it.
void rolls_in(const VerdaRegion& region, const driveways::Cut& cut, float steepest) {
    constexpr float step = .25F;
    float worst = 0;
    for (float across = -cut.half + 1; across <= cut.half - 1; across += 1) {
        float before = 0;
        bool first = true;
        for (float along = cut.length + 1; along >= -2; along -= step) {
            const auto p = cut.at(along, across);
            const float y = ground(region, p.x, p.z);
            if (!first) worst = std::max(worst, std::abs(y - before));
            before = y;
            first = false;
        }
    }
    std::printf("cut at %.0f %.0f: worst step %.3f\n", cut.inner.x, cut.inner.y, worst);
    assert(worst < steepest);
}

// No grass over the apron, right out to its edges.
void shows(const highways::Network& network, const driveways::Cut& cut) {
    for (float along = 0; along <= cut.length; along += .5F)
        for (float t = -1; t <= 1.001F; t += .1F) {
            const auto p = cut.at(along, cut.half_at(along) * t);
            assert(network.on_apron(p.x, p.z));
            const float lot = along <= driveways::kerb ? TerrainHeight::sample(p.x, p.z) + .15F - driveways::lip : -1e9F;
            assert(drawn(p.x, p.z) < std::max(TerrainHeight::sample(p.x, p.z) + .08F, lot));
        }
    const auto off = cut.at(cut.length * .5F, cut.half_at(cut.length * .5F) + 1.5F);
    assert(!network.on_apron(off.x, off.z));
}
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(outland::creator::CreatorMapIO::load(region, "maps/verda_world.map"));
    // Container rows stand clear of each other, one to a freight yard (BUG-080: two were laid through each other).
    std::vector<WorldAsset> rows;
    for (const auto& town : region.settlements())
        for (const auto& asset : town.assets)
            if (asset.model_path.find("container_stack.glb") != std::string::npos) rows.push_back(asset);
    for (const auto& yard : layout::freight_yards)
        assert(std::count_if(rows.begin(), rows.end(), [&](const auto& r) {
            return std::hypot(r.position.x - yard.centre.x, r.position.z - yard.centre.z) < 80; }) == 1);
    const auto apart = [](const WorldAsset& a, const WorldAsset& b) {
        // Along one of the two boxes' own axes there is a gap between them.
        for (const auto* box : {&a, &b})
            for (const float turn : {0.0F, 90.0F}) {
                const float yaw = (box->rotation_y + turn) * DEG2RAD;
                const Vector2 axis{std::sin(yaw), std::cos(yaw)};
                const auto half = [&](const WorldAsset& r) {
                    const float t = r.rotation_y * DEG2RAD;
                    return std::abs(axis.x * std::sin(t) + axis.y * std::cos(t)) * r.size.z * .5F +
                           std::abs(axis.x * std::cos(t) - axis.y * std::sin(t)) * r.size.x * .5F;
                };
                const float gap = std::abs((a.position.x - b.position.x) * axis.x + (a.position.z - b.position.z) * axis.y);
                if (gap >= half(a) + half(b)) return true;
            }
        return false;
    };
    for (std::size_t i = 0; i < rows.size(); ++i)
        for (std::size_t j = i + 1; j < rows.size(); ++j) assert(apart(rows[i], rows[j]));
    std::printf("container rows: %zu, none overlapping\n", rows.size());
    assert(rows.size() == 8);
    const int moved = driveways::install(region);
    std::printf("lamps moved: %d\n", moved);
    assert(moved == 9 && driveways::install(region) == 0);   // two at the depot, one a yard, Freŝa Roka's, the workshop's, a tree
    terrain::TerrainChunk::pave(region);
    const auto& network = highways::network(region);

    std::vector<driveways::Cut> cuts(driveways::depot_cuts.begin(), driveways::depot_cuts.end());
    for (const auto& cut : cuts) rolls_in(region, cut, .06F);
    for (const auto& yard : layout::freight_yards) {
        cuts.push_back(driveways::yard_cut(yard));
        rolls_in(region, cuts.back(), .06F);
        // The lot: level ground under it all, and none of the hill over its edges.
        const float level = TerrainHeight::sample(yard.centre.x, yard.centre.z);
        for (float a = -34; a <= 34; a += 1)
            for (float b = -34; b <= 34; b += 1) {
                const float x = yard.centre.x + yard.out.x * a - yard.out.z * b, z = yard.centre.z + yard.out.z * a + yard.out.x * b;
                assert(std::abs(TerrainHeight::sample(x, z) - level) < driveways::lip + .01F);
                assert(drawn(x, z) < level + driveways::lot_top - .01F);
            }
        // The highway beside it, and the land past the yard, as they were.
        const auto slope = [](float x, float z) { return x * .02F - z * .01F; };
        for (const float along : {23.0F, 31.4F, 40.0F, -76.0F}) {
            const auto p = cuts.back().at(along, 3);
            assert(std::abs(driveways::graded(p.x, p.z, slope) - slope(p.x, p.z)) < .001F);
        }
    }
    for (const auto& cut : cuts) shows(network, cut);
    // La Ringo's truck parks: paved right across from the car park, flat, and nothing growing in them.
    for (const auto& rest : highways::rest_areas()) {
        for (const auto& cut : driveways::rest_cuts(rest)) {
            const auto p = cut.at(cut.length, 0);
            assert(std::hypot(p.x - rest.truck_park.x, p.z - rest.truck_park.z) < std::hypot(15.1F, 20.1F));
            rolls_in(region, cut, .06F);
            for (float along = 0; along <= cut.length; along += .5F)
                for (const float across : {-6.9F, 0.0F, 6.9F}) {
                    const auto q = cut.at(along, across);
                    assert(network.on_apron(q.x, q.z) && drawn(q.x, q.z) < TerrainHeight::sample(q.x, q.z) + .06F);
                }
        }
        const float a = rest.truck_park_yaw * DEG2RAD;
        for (const auto& town : region.settlements())
            for (const auto& asset : town.assets) {
                if (asset.type != AssetType::Tree) continue;
                const float dx = asset.position.x - rest.truck_park.x, dz = asset.position.z - rest.truck_park.z;
                assert(std::abs(dx * std::cos(a) - dz * std::sin(a)) > 42 || std::abs(dx * std::sin(a) + dz * std::cos(a)) > 16);
            }
    }

    // Every rig parked at the depot has a way out ahead of it, and no lamp stands in any way in.
    int rigs = 0;
    for (const auto& town : region.settlements())
        for (const auto& marker : town.gameplay_markers)
            if (marker.id.starts_with("vehicle_spawn_semi_depot") || marker.id.starts_with("vehicle_spawn_semi_haul")) {
                ++rigs;
                for (const float side : {-1.6F, 1.6F}) assert(network.on_apron(marker.position.x + side, -92));
            }
    assert(rigs == 7);
    const auto stores = supermarkets::find(region);
    assert(stores.size() == 3);
    for (const auto& town : region.settlements())
        for (const auto& asset : town.assets) {
            if (asset.model_path.find("street_light") == std::string::npos) continue;
            assert(!network.on_apron(asset.position.x, asset.position.z));
            for (const auto& store : stores)
                for (float z = -19; z < 8; z += 1) {
                    const auto p = store.at(supermarkets::dock.x, 0, z);
                    assert(std::hypot(p.x - asset.position.x, p.z - asset.position.z) > 4.4F);
                }
        }
    std::puts("driveways ok");
}
