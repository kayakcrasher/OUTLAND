// The marinas on the published map (world::marina, docs/storage.md): each pontoon is in the world;
// every slip takes the boats it is meant for (afloat, clear of the fingers), the floats stop a
// hull, the kiosk's window is on the head where a walker stands, and the gangway comes down to it.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/Marina.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace outland;
namespace marina = world::marina;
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
    game::vehicles::VehicleSystem boats(types);
    boats.reconcile(region);
    const float sea = world::layout::sea_level;

    for (const auto& m : marina::marinas) {
        const std::string name(m.name);
        // On the map: its model, where the layout says.
        bool built = false;
        const std::string model = "assets/verda/city/civic/marina_" + std::string(m.id.substr(m.id.find('_') + 1)) + ".glb";
        for (const auto& town : region.settlements())
            for (const auto& a : town.assets) built |= a.model_path == model && std::abs(a.rotation_y - m.yaw) < .1F;
        check(built, name + " is on the map");
        check(marina::find(m.id) == &m, name + " is found by its id");
        // Every slip: the boats meant for it fit, afloat, and lie in it.
        for (int i = 0; i < m.slips(); ++i) {
            for (const char* type : {"boat_rowing", "boat_dinghy", "boat_trawler"}) {
                const auto* d = types.find(type);
                check(d != nullptr, type);
                if (d->length > m.longest || d->width > m.pitch - marina::finger_width - .5F) continue;
                const auto at = m.berth(i, d->length);
                check(m.slip_at(at) == i, name + " slip " + std::to_string(i) + ": a " + type + " lies in it");
                check(boats.fits(region, at, m.berth_yaw(i), type), name + " slip " + std::to_string(i) + " takes a " + type);
                check(sea - world::terrain::TerrainHeight::sample(at.x, at.z) > d->wheel_radius + .2F,
                      name + " slip " + std::to_string(i) + ": deep enough for a " + type);
            }
        }
        // The fingers' floats stop a hull (their sides: a hull's probe meets a wall), and the slips' water is open.
        const auto finger = m.to_world({marina::spine_half + 3, 0, m.spine_start() + m.pitch + .1F});
        check(WorldCollision::boat_blocked({finger.x, sea - .3F, finger.z}, region, .25F), name + ": a finger stops a hull");
        const auto water = m.berth(0, 4);
        check(!WorldCollision::boat_blocked({water.x, sea - .3F, water.z}, region, .25F), name + ": a slip's water is open");
        // The kiosk's window: a deck to stand on, nothing in the way.
        const auto desk = m.desk();
        check(m.at_desk(desk), name + ": the desk is at the kiosk's window");
        const float floor = WorldCollision::ground_height({desk.x, desk.y + 1, desk.z}, desk.y + 1, region, .5F);
        check(std::abs(floor - desk.y) < .2F, name + ": the head's deck under the kiosk's window (at " + std::to_string(floor - sea) + ")");
        check(!WorldCollision::body_blocked({desk.x, desk.y + 1, desk.z}, desk.y, region, .3F), name + ": room to stand at the window");
        // Down the gangway: halfway along, a deck between the quay's height and the pontoon's.
        const auto mid = m.to_world({0, 0, m.gangway * .5F});
        const float plank = WorldCollision::ground_height({mid.x, sea + 6, mid.z}, sea + 6, region, .5F) - sea;
        check(plank > marina::deck + .5F && plank < marina::deck + m.drop - .5F, name + ": the gangway slopes down (at " + std::to_string(plank) + ")");
        // Nothing in the way: the gangway, across the head to the window, down the spine - a walker
        // goes the whole way (the floor under their feet, no wall in their body).
        const auto clear = [&](Vector3 local, const char* what) {
            const auto p = m.to_world(local);
            const float y = WorldCollision::ground_height({p.x, sea + m.drop + 3, p.z}, sea + m.drop + 3, region, .3F);
            check(std::isfinite(y) && y > sea, name + ": a floor under " + what);
            check(!WorldCollision::body_blocked({p.x, y + 1, p.z}, y, region, .35F),
                  name + ": nothing in the way on " + what + " at local (" + std::to_string(local.x) + ", " + std::to_string(local.z) + ")");
        };
        for (float z = .6F; z < m.gangway - .2F; z += .5F) clear({0, 0, z}, "the gangway");
        for (float t = 0; t <= 1.0F; t += .1F) clear({2.6F * t, 0, m.gangway + .6F + 2.4F * t}, "the way to the window");
        for (float z = m.gangway + .6F; z < m.spine_end() - .5F; z += .5F) clear({0, 0, z}, "the spine");
        // The harbourmaster's place: inside the kiosk, on its floor, the hatch between them and the desk.
        const auto keeper = m.keeper();
        const float inside = WorldCollision::ground_height({keeper.x, keeper.y + 1, keeper.z}, keeper.y + 1, region, .3F);
        check(std::abs(inside - keeper.y) < .2F, name + ": the kiosk's floor under the harbourmaster");
        // And the nearest marina to its desk is itself.
        check(&marina::nearest(desk) == &m, name + " is the nearest to its own desk");
    }
    std::cout << "marina tests passed\n";
    return 0;
}
