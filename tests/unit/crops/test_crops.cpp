// The ranches' fields: every tile sown with the new crops, still something to walk through.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/Ranches.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/crops/Crops.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>

using namespace outland::world;

int main() {
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(outland::creator::CreatorMapIO::load(region, "maps/verda_world.map"));
    const int tiles = static_cast<int>(ranches::ranches.size()) * (9 + 6);
    assert(crops::install(region) == tiles && crops::install(region) == 0);
    int corn = 0, wheat = 0;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        assert(a.model_path.find("/crop_") == std::string::npos);
        const bool is_corn = a.model_path == crops::corn_model;
        if (!is_corn && a.model_path != crops::wheat_model) continue;
        ++(is_corn ? corn : wheat);
        // The model is the size of its tile, light enough for a phone, and stands on the land.
        const auto* mesh = physics::MeshCollisionLibrary::get(a.model_path);
        assert(mesh && mesh->triangles.size() < 5000);
        assert(std::abs(mesh->max.x - mesh->min.x - 12) < .01F && std::abs(mesh->max.z - mesh->min.z - 12) < .01F);
        assert(std::abs(mesh->max.y - mesh->min.y - a.size.y) < .02F);
        const float land = terrain::TerrainHeight::sample(a.position.x, a.position.z);
        assert(std::abs(a.position.y - land) < .1F);
        // Nobody climbs onto a crop, or is stopped by it.
        assert(physics::WorldCollision::ground_height({a.position.x, land + .2F, a.position.z}, land + .2F, region) < land + .25F);
    }
    assert(corn == static_cast<int>(ranches::ranches.size()) * 9 && wheat == static_cast<int>(ranches::ranches.size()) * 6);
    assert(std::filesystem::file_size(crops::corn_model) < 200000 && std::filesystem::file_size(crops::wheat_model) < 200000);
    std::puts("crops tests passed");
}
