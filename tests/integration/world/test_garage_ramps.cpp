// Garaĝo Okcidenta and the boat ramps on the published map (docs/garage.md, docs/trailers.md):
// the garage and its door are on the map, its plot otherwise clear; a big rig and its trailer fit
// inside nose to tail; the doorway takes a rig; the door blocks while down. Each ramp is on the
// map, its slipway runs from land into the sea, the ground never stands above its concrete, and a
// dinghy floats where she's launched off its foot.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/freight/Freight.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/BoatRamps.hpp"
#include "outland/world/HomeGarage.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace outland;
namespace home = world::home_garage;
namespace ramps = world::boat_ramps;
using world::physics::WorldCollision;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
}

int main() {
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    world::physics::MeshCollisionLibrary::preload(region);
    std::string error;
    game::vehicles::VehicleRegistry types;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    game::vehicles::VehicleSystem cars(types);
    cars.reconcile(region);

    // ---- The garage.
    bool garage = false, door = false;
    world::WorldAsset* door_asset = nullptr;
    for (auto& town : region.runtime_settlements())
        for (auto& a : town.assets) {
            garage |= a.model_path.ends_with("civic/home_garage.glb");
            if (a.model_path.ends_with("civic/home_garage_door.glb")) { door = true; door_asset = &a; }
        }
    check(garage && door, "Garaĝo Okcidenta and its door are on the map");
    // Nothing else on its plot (walls to the apron's end), bar street lights at the kerb.
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            if (a.model_path.find("home_garage") != std::string::npos || !a.vehicle.definition.empty() || a.model_path.empty()) continue;
            const auto p = home::to_local(a.position);
            const bool on_plot = std::abs(p.x) < home::half_width && p.z < home::half_depth && p.z > -home::half_depth - home::apron + 2;
            check(!on_plot, "nothing stands on the garage's plot: " + a.model_path);
        }
    // A big rig and its 16 m trailer, nose to tail inside (the tractor's nose a metre off the back wall).
    const auto* semi = types.find("semi");
    check(semi != nullptr, "the semi");
    const float tractor_back = home::half_depth - home::wall - 1 - semi->length;
    const float trailer_back = tractor_back + 2.0F - game::freight::trailer_length;   // (the trailer's nose over the fifth wheel)
    check(trailer_back > -home::half_depth + home::wall, "a rig and its trailer fit inside, nose to tail");
    check(home::inside(home::to_world({0, 0, trailer_back + .5F})) && home::inside(home::to_world({0, 0, home::half_depth - 2})),
          "both ends are inside()");
    check(home::door_half * 2 > semi->width + 2 && home::door_height > 4.5F, "the doorway takes a rig (and a box trailer's 4.1 m)");
    const float ground = world::terrain::TerrainHeight::sample(home::origin.x, home::origin.z);
    // The door blocks a car while it's down; up (collision off), the doorway is clear.
    const Vector3 doorway = home::door(ground);
    check(WorldCollision::vehicle_blocked({doorway.x, ground + .8F, doorway.z}, region, .5F), "the door blocks the doorway while down");
    door_asset->collision = false;
    WorldCollision::invalidate_index();
    check(!WorldCollision::vehicle_blocked({doorway.x, ground + .8F, doorway.z}, region, .5F), "up, the doorway is clear");
    check(cars.fits(region, home::to_world({0, 0, 0}, ground), 0, "semi"), "a rig fits on the floor");
    check(cars.fits(region, home::to_world({-8, 0, 5}, ground), 0, "truck"), "a pickup fits beside");
    door_asset->collision = true;
    WorldCollision::invalidate_index();

    // ---- The ramps.
    const float sea = world::layout::sea_level;
    const auto* dinghy = types.find("boat_dinghy");
    check(dinghy != nullptr, "the dinghy");
    for (const auto& r : ramps::ramps) {
        const std::string name(r.name);
        bool built = false;
        const std::string model = "assets/verda/city/civic/boat_ramp_" + std::string(r.id.substr(r.id.find('_') + 1)) + ".glb";
        for (const auto& town : region.settlements())
            for (const auto& a : town.assets) built |= a.model_path == model && std::abs(a.rotation_y - r.yaw) < .1F;
        check(built, name + " is on the map");
        check(r.origin.y > sea + .5F, name + ": its top is on dry land");
        check(r.surface(r.length) < sea - .5F, name + ": its foot is under the sea");
        check(r.waterline() > 0 && r.waterline() < r.length, name + ": it meets the water part way down");
        // The ground never stands over the concrete (down the middle and both edges).
        for (float z = 0; z <= r.length; z += 1)
            for (const float x : {-ramps::half_width + .3F, 0.0F, ramps::half_width - .3F}) {
                const auto p = r.to_world({x, 0, z});
                check(world::terrain::TerrainHeight::sample(p.x, p.z) < r.surface(z) + .35F,
                      name + ": the ground is under the slipway at " + std::to_string(z) + " m");
            }
        // A dinghy launched off the foot floats, clear.
        const auto at = r.launch(dinghy->length);
        check(sea - world::terrain::TerrainHeight::sample(at.x, at.z) > dinghy->wheel_radius + .2F, name + ": deep enough off the foot");
        check(cars.fits(region, at, r.launch_yaw(), "boat_dinghy"), name + ": a dinghy floats off the foot");
        check(ramps::at(r.top()) == &r && ramps::off_foot(r.foot(), 5) == &r, name + ": found from its top and its foot");
        // Its top is reachable from the road (the boat haulers'), or it says it isn't.
        if (r.road) check(r.top().y > sea, name + ": a road ramp's top is dry");
    }
    std::cout << "garage and ramps ok\n";
    return 0;
}
