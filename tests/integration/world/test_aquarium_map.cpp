// Akvario de Suda Haveno and its lost fish on the published map (docs/aquarium.md): the aquarium on
// the old harbour yard's plot, nothing else left standing in it; its tanks inside its walls, clear of
// each other and of the desk; each lost fish in the sea, the deep's far out and the open sea's off
// the shore, the quays' near enough an edge to net from.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/aquarium/Aquarium.hpp"
#include "outland/world/Aquarium.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace outland;
namespace aq = world::aquarium;
using world::terrain::TerrainHeight;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
float to_land(float x, float z, float limit) {
    for (float r = 2; r < limit; r += 4)
        for (int k = 0; k < 48; ++k) {
            const float a = static_cast<float>(k) * 6.2832F / 48;
            if (TerrainHeight::sample(x + r * std::cos(a), z + r * std::sin(a)) > world::layout::sea_level) return r;
        }
    return limit;
}
// The nearest spot to stand on (the land, or a quay, pontoon, slipway or breakwater) within `limit`
// of (x, z), no higher than a netting reach above the sea; `limit` + 1 if none.
// A moored boat's deck or a crane is no place to net from: those don't count.
bool afloat(const world::VerdaRegion& region, Vector3 p) {
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            const auto& m = a.model_path;
            if (m.find("trawler") == std::string::npos && m.find("boat") == std::string::npos && m.find("crane") == std::string::npos &&
                m.find("ship") == std::string::npos && a.vehicle.definition.empty()) continue;
            if (m.find("boat_ramp") != std::string::npos) continue;   // (a slipway and its jetty are footing)
            if (std::hypot(a.position.x - p.x, a.position.z - p.z) < std::max(a.size.x, a.size.z) * .6F) return true;
        }
    return false;
}
float to_footing(const world::VerdaRegion& region, float x, float z, float limit) {
    const float sea = world::layout::sea_level, top = sea + 6.5F;
    for (float r = 0; r <= limit; r += .5F)
        for (int k = 0; k < (r == 0 ? 1 : 64); ++k) {
            const float a = static_cast<float>(k) * 6.2832F / 64;
            const Vector3 p{x + r * std::cos(a), top, z + r * std::sin(a)};
            const float g = world::physics::WorldCollision::ground_height(p, top, region);
            if (g > sea + .3F && g < top && !afloat(region, p)) return r;
        }
    return limit + 1;
}
}

int main() {
    TerrainHeight::set_coastal_layout(true);
    world::VerdaRegion region(true);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    world::physics::MeshCollisionLibrary::preload(region);
    bool there = false;
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            if (a.model_path.ends_with("suda/aquarium.glb")) {
                there = true;
                check(std::abs(a.rotation_y - aq::yaw) < .5F || std::abs(std::abs(a.rotation_y - aq::yaw) - 360) < .5F, "turned to the street");
                continue;
            }
            // Nothing else inside its walls (the old hall's pieces, its pallets).
            if (a.model_path.empty() || !a.vehicle.definition.empty()) continue;
            const auto p = aq::to_local(a.position);
            check(!(std::abs(p.x) < aq::half_width && std::abs(p.z) < aq::half_depth && std::abs(p.y) < 3) || a.model_path.find("sidewalk") != std::string::npos,
                  "nothing left standing in the aquarium: " + a.model_path);
        }
    check(there, "Akvario de Suda Haveno is on the map");
    for (const auto& m : region.settlements())
        for (const auto& marker : m.gameplay_markers) {
            const auto p = aq::to_local(marker.position);
            check(!(std::abs(p.x) < aq::half_width - 1 && std::abs(p.z) < aq::half_depth - 1) || marker.id.find("loot") == std::string::npos ||
                      aq::in_tank(marker.position, .5F) < 0,
                  "no loot in a tank: " + marker.id);
        }
    // The tanks: inside the walls, none on another, the desk and the door clear.
    for (std::size_t i = 0; i < aq::tanks.size(); ++i) {
        const auto& t = aq::tanks[i];
        check(t.x0 >= -aq::half_width + aq::wall - .01F && t.x1 <= aq::half_width - aq::wall + .01F && t.z0 >= -aq::half_depth + aq::wall && t.z1 <= aq::half_depth - aq::wall + .01F,
              std::string(t.name) + " inside the walls");
        for (std::size_t j = i + 1; j < aq::tanks.size(); ++j) {
            const auto& u = aq::tanks[j];
            check(t.x1 + 1.5F < u.x0 || u.x1 + 1.5F < t.x0 || t.z1 + 1.5F < u.z0 || u.z1 + 1.5F < t.z0, "room to walk between the tanks");
        }
        check(t.top > t.floor + 2, "deep enough to swim in");
    }
    check(aq::in_tank(aq::desk(), 1) < 0 && aq::inside(aq::desk()), "the desk is in the hall, clear of the tanks");
    check(aq::in_tank(aq::to_world({0, 0, -aq::half_depth + 1}), 1) < 0, "the doorway is clear");
    // The lost fish: in the sea; the deep's far out, the open sea's off the shore, the quays' close in.
    const float sea = world::layout::sea_level;
    for (std::size_t i = 0; i < game::aquarium::lost_count; ++i) {
        const auto& f = game::aquarium::lost[i];
        const std::string name = std::string(f.where);
        check(TerrainHeight::sample(f.at.x, f.at.z) < sea - .8F, name + ": in water deep enough to swim in");
        const float land = to_land(f.at.x, f.at.z, 900);
        switch (f.reach) {
            case game::aquarium::Reach::Deep: check(land >= game::fishing::deep_sea_from, name + ": the deep sea (" + std::to_string(land) + " m)"); break;
            case game::aquarium::Reach::Open: check(land >= game::fishing::open_sea_from, name + ": the open sea (" + std::to_string(land) + " m)"); break;
            // (Off the rocks: Suda Haveno's breakwater and its lighthouse are a model, not the
            // land, so those read further out than they are.)
            case game::aquarium::Reach::Shore: check(land < 140, name + ": off the rocks (" + std::to_string(land) + " m)"); break;
            default: check(land < 70, name + ": close in (" + std::to_string(land) + " m)"); break;
        }
        // The quays' and the rocks' are netted from where you stand: something to stand on in reach.
        if (!game::aquarium::needs_boat(f.reach)) {
            const float reach = game::aquarium::net_reach(f.reach) - 1;
            const float footing = to_footing(region, f.at.x, f.at.z, reach);
            check(footing <= reach, name + ": nothing to stand on within " + std::to_string(reach) + " m");
        }
    }
    std::cout << "aquarium map ok\n";
    return 0;
}
