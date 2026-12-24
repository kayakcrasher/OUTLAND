// The island as the game builds it (tests/support/InstalledWorld.hpp): every building stands on the
// ground, none is run into another, and no tree grows through one.
#include "../../support/InstalledWorld.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace outland;

namespace {
struct Box {
    const world::WorldAsset* asset;
    std::string town;
    Vector2 across, along;   // half its width and half its depth, turned as it stands
};
// How far two footprints reach into each other (metres; under 0 they stand apart).
float overlap(const Box& a, const Box& b) {
    float least = 1e9F;
    const Vector2 between{b.asset->position.x - a.asset->position.x, b.asset->position.z - a.asset->position.z};
    for (const Vector2 side : {a.across, a.along, b.across, b.along}) {
        const float l = std::hypot(side.x, side.y);
        const auto on = [&](Vector2 v) { return std::abs(v.x * side.x + v.y * side.y) / l; };
        least = std::min(least, on(a.across) + on(a.along) + on(b.across) + on(b.along) - on(between));
    }
    return least;
}
}

int main() {
    SetTraceLogLevel(LOG_WARNING);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) {std::printf("FAILED: load the world\n"); return 1;}
    std::vector<Box> buildings;
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            if (a.type != world::AssetType::House || a.model_path.empty() || !a.collision || a.size.y < 2.5F || std::min(a.size.x, a.size.z) < 4) continue;
            const float r = a.rotation_y * DEG2RAD;
            buildings.push_back({&a, town.id, {a.size.x * .5F * std::cos(r), -a.size.x * .5F * std::sin(r)}, {a.size.z * .5F * std::sin(r), a.size.z * .5F * std::cos(r)}});
        }
    // The land, or what else is laid there to stand on (a quay, a plaza), up to a step over the building's foot.
    const auto under = [&](const world::WorldAsset& a, float x, float z) {
        float ground = world::terrain::TerrainHeight::sample(x, z);
        for (const auto& town : region.settlements())
            for (const auto& o : town.assets) {
                if (&o == &a || o.type == world::AssetType::House || o.type == world::AssetType::Tree || o.model_path.empty() || !o.vehicle.definition.empty()) continue;
                const float dx = x - o.position.x, dz = z - o.position.z, reach = o.size.x + o.size.z;
                if (std::abs(dx) > reach || std::abs(dz) > reach) continue;
                const auto* mesh = world::physics::MeshCollisionLibrary::get(o.model_path);
                const float r = o.rotation_y * DEG2RAD;
                float y = 0;
                if (mesh && mesh->floor_below(dx * std::cos(r) - dz * std::sin(r), dx * std::sin(r) + dz * std::cos(r), a.position.y + .3F - o.position.y, y)) ground = std::max(ground, y + o.position.y);
            }
        return ground;
    };
    int floating = 0, buried = 0, crossed = 0;
    for (const auto& b : buildings) {
        const auto& a = *b.asset;
        float low = 1e9F, high = -1e9F;
        for (const float u : {-.8F, 0.0F, .8F})
            for (const float v : {-.8F, 0.0F, .8F}) {
                const float x = a.position.x + b.across.x * u + b.along.x * v, z = a.position.z + b.across.y * u + b.along.y * v;
                const float g = under(a, x, z);
                low = std::min(low, g); high = std::max(high, g);
            }
        if (a.position.y > high + .5F) {++floating; std::printf("  floating %.1f m: %s %s (%s) at %.0f, %.1f, %.0f\n", a.position.y - high, a.id.c_str(), a.model_path.c_str(), b.town.c_str(), a.position.x, a.position.y, a.position.z);}
        if (high > a.position.y + std::max(1.2F, a.size.y * .3F)) {++buried; std::printf("  buried %.1f m of %.1f: %s %s (%s) at %.0f, %.1f, %.0f\n", high - a.position.y, a.size.y, a.id.c_str(), a.model_path.c_str(), b.town.c_str(), a.position.x, a.position.y, a.position.z);}
    }
    for (std::size_t i = 0; i < buildings.size(); ++i)
        for (std::size_t j = i + 1; j < buildings.size(); ++j) {
            const auto &a = *buildings[i].asset, &b = *buildings[j].asset;
            if (std::hypot(a.position.x - b.position.x, a.position.z - b.position.z) > a.size.x + a.size.z + b.size.x + b.size.z) continue;
            if (a.position.y > b.position.y + b.size.y - .3F || b.position.y > a.position.y + a.size.y - .3F) continue;
            if (const float in = overlap(buildings[i], buildings[j]); in > .5F) {
                ++crossed;
                std::printf("  %.1f m into each other: %s %s and %s %s (%s) at %.0f, %.0f\n", in, a.id.c_str(), a.model_path.c_str(), b.id.c_str(), b.model_path.c_str(), buildings[i].town.c_str(), a.position.x, a.position.z);
            }
        }
    // No tree grows through a building.
    int through = 0;
    for (const auto& town : region.settlements())
        for (const auto& t : town.assets) {
            if (t.type != world::AssetType::Tree) continue;
            for (const auto& b : buildings) {
                const auto& a = *b.asset;
                const Vector2 to{t.position.x - a.position.x, t.position.z - a.position.z};
                if (std::hypot(to.x, to.y) > a.size.x + a.size.z || t.position.y > a.position.y + a.size.y) continue;
                const auto inside = [&](Vector2 half) { const float l = std::hypot(half.x, half.y); return std::abs(to.x * half.x + to.y * half.y) / l < l; };
                if (!inside(b.across) || !inside(b.along)) continue;
                ++through;
                std::printf("  a tree in a building: %s in %s %s (%s) at %.0f, %.0f\n", t.id.c_str(), a.id.c_str(), a.model_path.c_str(), b.town.c_str(), t.position.x, t.position.z);
            }
        }
    std::printf("%zu buildings: %d floating, %d buried, %d run into another, %d with a tree through them\n", buildings.size(), floating, buried, crossed, through);
    return floating || buried || crossed || through;
}
