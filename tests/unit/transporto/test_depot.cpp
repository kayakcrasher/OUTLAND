// Exercise the replacement through the same paths as a driver and a pedestrian.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/transporto/Depot.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace outland;
namespace motor = world::motor;
namespace hq = game::transporto;
using world::physics::MeshCollisionLibrary;
using world::physics::WorldCollision;

namespace {
void check(bool ok, const std::string& message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}
}

int main() {
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, "maps/verda_world.map"), "load world");
    const auto sites = motor::sites(region);
    const auto it = std::find_if(sites.begin(), sites.end(),
        [](const auto& site) { return site.kind == motor::Kind::Depot; });
    check(it != sites.end(), "motor trade still finds the depot");
    const auto& depot = *it;
    const auto* mesh = MeshCollisionLibrary::get(motor::depot_model);
    check(mesh && mesh == MeshCollisionLibrary::get(hq::building), "use the rebuilt collision mesh");
    const auto* lot = "assets/verda/city/ground/parking_lot_68.glb";
    const auto* hire = hq::display(lot, {-524, 0, -126});
    const auto* fleet = hq::display(lot, {-592, 0, -126});
    check(hire && fleet && std::string(hire) != fleet && MeshCollisionLibrary::get(hire)
          && MeshCollisionLibrary::get(fleet), "two distinct fleet aprons");
    check(!hq::display(lot, {-524, 0, 126}) && !hq::display(lot, {-456, 0, -126})
          && !hq::display("other.glb", {-524, 0, -126}), "leave other lots and assets alone");

    // Test the new paint itself against the current map. The long lines run
    // 3.22 m either side of each tractor, past the end of the 16 m trailer.
    int marked = 0;
    for (const auto& town : region.settlements()) {
        for (const auto& marker : town.gameplay_markers) {
            if (!marker.enabled || (!marker.id.starts_with("vehicle_spawn_semi_depot_")
                && !marker.id.starts_with("vehicle_spawn_semi_haul_"))) continue;
            bool aligned = false;
            for (const auto& owner : region.settlements()) {
                for (const auto& asset : owner.assets) {
                    if (asset.model_path != lot) continue;
                    const auto* path = hq::display(asset.model_path, asset.position);
                    if (!path) continue;
                    const float x = marker.position.x - asset.position.x;
                    const float z = marker.position.z - asset.position.z;
                    if (std::abs(x) > 34 || std::abs(z) > 34) continue;
                    check(marker.rotation_y == 0 && asset.rotation_y == 0, "rig faces the road");
                    const auto* pad = MeshCollisionLibrary::get(path);
                    for (float side : {-3.22F, 3.22F}) {
                        for (float dz : {-17.5F, 3.6F}) {
                            float y = 0;
                            check(pad && pad->floor_below(x + side, z + dz, .2F, y) && y > .16F,
                                  "missing stall line beside " + marker.id);
                        }
                    }
                    aligned = true;
                }
            }
            check(aligned, "rig outside the marked lots");
            ++marked;
        }
    }
    check(marked == 7, "four hire rigs and three fleet rigs");

    MeshCollisionLibrary::preload(region);
    auto p = depot.to_world({0, 1, -22});
    const auto walk = [&](float x, float z) {
        const auto target = depot.to_world({x, 0, z});
        const float dx = target.x - p.x, dz = target.z - p.z;
        const int steps = std::max(1, int(std::ceil(std::hypot(dx, dz) / .15F)));
        for (int i = 0; i < steps; ++i) {
            p = WorldCollision::resolve_player_body(p, {p.x + dx / steps, p.y, p.z + dz / steps}, p.y - 1, region);
            p.y = WorldCollision::ground_height(p, p.y - 1, region) + 1;
            check(std::abs(p.y - depot.origin.y - 1) < .3F, "level walking route");
        }
        const auto local = depot.to_local(p);
        check(std::hypot(local.x - x, local.z - z) < .08F,
              "route to " + std::to_string(x) + ", " + std::to_string(z) +
              " stopped at " + std::to_string(local.x) + ", " + std::to_string(local.z));
    };
    walk(3.5F, -21);
    const auto boss = world::layout::freight_boss;
    check(std::hypot(boss.x - p.x, boss.z - p.z) < 2.6F, "within hiring range");
    walk(0, -21);
    walk(0, -14.5F);
    walk(-3.5F, -14.5F);
    walk(-3.5F, -12.2F); // visitor side of the counter
    walk(0, -12.2F);
    walk(0, -7.4F);
    for (float x : motor::depot_bays) {
        walk(x, -7.4F);
        walk(0, -7.4F);
    }
    walk(0, 14);

    game::vehicles::VehicleRegistry types;
    std::string error;
    check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    game::vehicles::VehicleSystem cars(types);
    cars.set_training_structure(false);
    cars.reconcile(region);
    check(cars.spawn(region, depot.to_world({motor::depot_bays.front(), 0, -22}), depot.yaw, "semi"), "spawn tractor");
    const auto rig = cars.last_spawned();
    game::vehicles::VehicleInput drive;
    drive.throttle = .5F;
    for (std::size_t i = 0; i < motor::depot_bays.size(); ++i) {
        const auto start = depot.to_world({motor::depot_bays[i], 0, -22});
        check(cars.place(region, rig, start, depot.yaw), "line up tractor");
        cars.set_autopilot(rig, drive);
        bool serviced = false, through = false;
        for (int frame = 0; frame < 900; ++frame) {
            cars.update(1.F / 60, {}, region, depot.origin);
            const auto pos = cars.vehicles().at(static_cast<std::size_t>(cars.find(rig))).position;
            serviced |= motor::bay_at(depot, pos) == static_cast<int>(i);
            if (depot.to_local(pos).z > 17) { through = true; break; }
        }
        check(serviced && through, "reach service trigger and clear rear door in lane " + std::to_string(i));
    }
}
