#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/fora-docks/Port.hpp"
#include "outland/world/fora_haveno/ForaHaveno.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>

using namespace outland;
using world::physics::WorldCollision;
namespace docks = world::fora_docks;

int main() {
    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    assert(world::fora_haveno::install(region).missing == 0);
    const auto& m = docks::port;
    assert(docks::find("marina_fora")->at_desk(m.desk()));
    for (const auto& site : docks::marinas) {
        assert(docks::nearest(site.desk()).id == site.id);
        assert(docks::find(site.id) == &site);
    }
    assert(docks::harbour_water(m.desk().x, m.desk().z));
    assert(!docks::harbour_water(0, 0));

    // Follow the actual collision solver down the gangway, to the counter,
    // along both sides of each finger and back up from the fishing platform.
    auto p = m.to_world({0, 3.12F, -3});
    const auto walk = [&](float x, float z) {
        const auto to = m.to_world({x, 0, z});
        for (int k = 0; k < 600; ++k) {
            const float dx = to.x - p.x, dz = to.z - p.z, distance = std::hypot(dx, dz);
            if (distance < .06F) return;
            p = WorldCollision::resolve_body_movement(p, {p.x + dx*.08F/distance, p.y, p.z + dz*.08F/distance}, p.y, region, .35F);
            p.y = WorldCollision::ground_height(p, p.y, region);
            const auto q = m.to_local(p);
            const float expected = .5F + m.drop * std::clamp(1 - q.z / m.gangway, 0.F, 1.F);
            assert(std::abs(q.y - expected) < .12F);
        }
        const auto q = m.to_local(p);
        std::fprintf(stderr, "Walk to %.2f %.2f blocked at %.2f %.2f\n", x, z, q.x, q.z);
        assert(false);
    };
    walk(0, 15);
    walk(2.6F, 15);
    assert(m.at_desk(p));
    const auto keeper = m.keeper();
    assert(std::abs(WorldCollision::ground_height(keeper, keeper.y, region) - keeper.y) < .05F);
    walk(0, 15);
    for (int k = 0; k <= m.per_side; ++k) {
        const float z = m.spine_start() + k*m.pitch + .5F;
        walk(0, z);
        for (float side : {-1.F, 1.F}) {
            walk(side*12.5F, z);
            walk(0, z);
            assert(WorldCollision::boat_blocked(m.to_world({side*4, -.3F, z-.42F}), region, .25F));
        }
    }
    walk(0, 43);
    walk(0, -3);

    std::string error;
    game::vehicles::VehicleRegistry types;
    assert(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error));
    game::vehicles::VehicleSystem boats(types);
    boats.reconcile(region);
    for (int i = 0; i < m.slips(); ++i) {
        for (const char* type : {"boat_rowing", "boat_dinghy", "boat_trawler"}) {
            std::fprintf(stderr, "Slip %d %s\n", i+1, type);
            const auto* def = types.find(type);
            assert(def && def->length <= m.longest);
            const auto berth = m.berth(i, def->length);
            const auto yaw = m.berth_yaw(i);
            assert(m.slip_at(berth) == i);
            auto line = m.to_local(berth);
            for (int k = 0; k <= 32; ++k) {
                assert(boats.fits(region, m.to_world(line), yaw, type));
                line.x += .5F*m.side(i);
            }
            assert(boats.spawn(region, berth, yaw, type));
            const auto id = boats.last_spawned();
            boats.place(region, id, berth, yaw);
            const auto feet = m.to_world({m.side(i)*.94F, .5F, m.slip_z(i)});
            const int index = boats.nearest(region, feet);
            assert(index >= 0 && boats.enter(region, index, feet));
            // Back completely clear of the outside pile, then nose back
            // into the slip under power and stop before stepping ashore.
            const auto off = [&]() {
                return m.side(i)*m.to_local(boats.driver()->position).x;
            };
            const float start = off();
            const auto drive = [&](float throttle, bool brake = false) {
                boats.update(.1F, {.throttle=throttle, .brake=brake}, region, feet);
            };
            for (int t = 0; t < 360 && off() < start+14; ++t) drive(-1);
            assert(off() >= start+14);
            for (int t = 0; t < 360 && off() > start+.9F; ++t)
                drive(off() > start+6 ? .55F : .16F, off() < start+6 && boats.driver()->speed > 1.5F);
            for (int t = 0; t < 30; ++t) drive(0, true);
            assert(std::abs(off() - start) < 1.F);
            assert(m.slip_at(boats.driver()->position) == i);
            Vector3 landing{};
            assert(boats.landing(region, landing));
            assert(boats.exit(region, landing));
            assert(std::abs(m.to_local(landing).y - .5F) < .15F);
            assert(boats.remove(region, id));
        }
    }

    // All six slips in use together. Restoring a boat takes precedence
    // over spawning the public skiff or another owner's boat on top.
    for (int i = 0; i < m.slips(); ++i) {
        const auto at = m.berth(i, types.find("boat_trawler")->length);
        const float yaw = m.berth_yaw(i);
        assert(boats.fits(region, at, yaw, "boat_trawler"));
        assert(boats.spawn(region, at, yaw, "boat_trawler"));
        boats.place(region, boats.last_spawned(), at, yaw);
        assert(!boats.fits(region, m.berth(i, types.find("boat_rowing")->length), yaw, "boat_rowing"));
    }
}
