// Every shop on the finished island (tests/support/InstalledWorld.hpp) has its worker, standing clear of
// the walls and furniture, and a customer who walks in from the street gets to where they are served: at
// the counter, not at the door (BUG-009). The quay's terraces are the exception: solid buildings that sell
// at a window on the pavement.
#include "../../support/InstalledWorld.hpp"
#include "outland/game/combat/CombatWorld.hpp"
#include "outland/game/counters/Staff.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <utility>

using namespace outland;
using world::physics::WorldCollision;

int main(int argc, char**) {
    SetTraceLogLevel(LOG_WARNING);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) {std::printf("FAILED: load the world\n"); return 1;}
    game::life::LifeSimulation life;
    life.build(region, nullptr);
    game::economy::Economy economy;
    economy.build(life.places());
    auto staff = game::counters::assign(economy, life.places(), region);
    // As Renderer.cpp stands them on the floor.
    const auto floor_at = [&](Vector3 at) {
        const float land = world::terrain::TerrainHeight::sample(at.x, at.z), top = std::max(at.y, land) + 1.5F;
        const float floor = WorldCollision::ground_height({at.x, top, at.z}, top, region);
        return Vector3{at.x, std::isfinite(floor) ? floor : land, at.z};
    };
    for (auto& s : staff) s.feet = floor_at(s.feet);
    int bad = 0;
    // Each counter the stations bring lands on open floor.
    const auto desks = game::counters::desks(staff);
    for (const auto& desk : desks) {
        const Vector3 size = game::interiors::footprint(desk.model);
        const float a = desk.yaw * DEG2RAD;
        bool clear = true;
        for (float x = -size.x * .5F; x <= size.x * .5F; x += .15F)
            for (float z = -size.z * .5F; z <= size.z * .5F; z += .15F)
                clear &= !WorldCollision::body_blocked({desk.at.x + x * std::cos(a) + z * std::sin(a), desk.at.y, desk.at.z - x * std::sin(a) + z * std::cos(a)}, desk.at.y, region, .1F);
        bad += !clear;
        if (!clear) std::printf("BAD  %s at %.1f,%.1f runs into something\n", desk.model.c_str(), desk.at.x, desk.at.z);
    }
    // The furniture, as Renderer.cpp's furnish_island lays it.
    auto pieces = game::interiors::furnish(life.places(), [](float x, float z) {return world::terrain::TerrainHeight::sample(x, z);});
    pieces.insert(pieces.end(), desks.begin(), desks.end());
    for (std::size_t n = 0; n < pieces.size(); ++n) {
        auto& towns = region.runtime_settlements();
        const auto away = [&](const auto& town) {return std::hypot(town.center.x - pieces[n].at.x, town.center.z - pieces[n].at.z);};
        auto& town = *std::min_element(towns.begin(), towns.end(), [&](const auto& a, const auto& b) {return away(a) < away(b);});
        world::WorldAsset asset;
        asset.id = "furnish_" + std::to_string(n);
        asset.type = world::AssetType::Sign;
        asset.model_path = pieces[n].model;
        asset.position = pieces[n].at;
        asset.rotation_y = pieces[n].yaw;
        asset.size = game::interiors::footprint(pieces[n].model);
        asset.collision = pieces[n].solid;
        town.assets.push_back(std::move(asset));
    }
    world::physics::MeshCollisionLibrary::preload(region);
    WorldCollision::invalidate_index();
    const game::combat::CombatWorld combat(region);
    const auto served = [&](Vector3 feet) {
        const Vector3 eye{feet.x, feet.y + 1.5F, feet.z};
        return game::counters::serve(economy, staff, feet, [&](Vector3 head) {return !combat.trace_segment(eye, head, false, false).hit();});
    };
    int windows = 0;
    for (std::size_t i = 0; i < staff.size(); ++i) {
        const auto& shop = economy.shops()[i];
        const auto& w = staff[i];
        const auto& place = *std::find_if(life.places().begin(), life.places().end(), [&](const auto& p) {return p.id == shop.id;});
        const bool inside_wall = WorldCollision::body_blocked(w.feet, w.feet.y, region, .1F);
        const Vector3 door = floor_at(shop.door);
        constexpr float cell = .4F;
        std::deque<std::pair<int, int>> next{{0, 0}};
        std::set<std::pair<int, int>> seen{{0, 0}};
        std::map<std::pair<int, int>, float> height{{{0, 0}, door.y}};
        bool reached = false;
        Vector3 spot{};
        float closest = 1e9F;
        while (!next.empty()) {
            const auto at = next.front(); next.pop_front();
            const Vector3 feet{door.x + at.first * cell, height[at], door.z + at.second * cell};
            closest = std::min(closest, std::hypot(feet.x - w.feet.x, feet.z - w.feet.z));
            const auto* s = served(feet);
            if (s == &shop) {reached = true; spot = feet; break;}
            for (const auto& [dx, dz] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
                const std::pair to{at.first + dx, at.second + dz};
                Vector3 p{door.x + to.first * cell, feet.y, door.z + to.second * cell};
                if (std::hypot(p.x - w.feet.x, p.z - w.feet.z) > 25 || !seen.insert(to).second) continue;
                p.y = WorldCollision::ground_height(p, feet.y, region);
                if (!std::isfinite(p.y) || p.y < feet.y - 1 || WorldCollision::body_blocked(p, p.y, region, .4F)) continue;
                height[to] = p.y;
                next.push_back(to);
            }
        }
        const float from_door = std::hypot(spot.x - door.x, spot.z - door.z);
        const bool window = place.model_id.find("harbour_row") != std::string::npos;
        const bool ok = reached && !inside_wall && w.mapped && (window || from_door > 1.5F);
        bad += !ok;
        windows += window;
        if (!ok || argc > 1) std::printf("%s %-14s %-30s %-34s %s%s wall %d reached %d walk %.1f nearest %.1f floor %+.2f at %.1f,%.1f\n", ok ? "ok  " : "BAD ", shop.name.c_str(), shop.id.c_str(),
                    (place.model_id.empty() ? place.building_id : place.model_id).c_str(), w.existing ? "existing" : w.mapped ? "mapped" : "FALLBACK", place.sealed ? " sealed" : "",
                    inside_wall, reached, from_door, closest, w.feet.y - door.y, w.feet.x, w.feet.z);
    }
    std::printf("%zu shops, %zu counters added, %d windows, %d bad\n", staff.size(), desks.size(), windows, bad);
    return bad || staff.size() < 85 || windows > 11 ? 1 : 0;
}
