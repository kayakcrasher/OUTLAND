// Ĝardenkvartalo (the world kit's garden_quarter()): the garden quarter in La Levita's two curves -
// level ground, the garden street on from Norda Kvartalo's into a ring round the fountain plaza,
// the row of three-flats, a walk-up, a tavern and pastel bungalows, the linear park; cars drive
// the street and the ring and stop at the fountain. And what cars meet: a model's real shape, not
// its bounding box (no invisible walls round porches, carports, barns' bays), a lamp post brushed
// in passing is a scrape, not a crash, and no tree stands inside a lamp or a fence.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <vector>
using namespace outland;
using world::physics::WorldCollision;
namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
std::string at(float x, float z) { return std::to_string(x) + "," + std::to_string(z); }
}

int main() {
    world::terrain::TerrainHeight::set_coastal_layout(true);
    // Level ground in both pockets (it dipped 3 m in the west and rose 4 m in the east).
    for (const float sx : {-1.0F, 1.0F})
        for (float a = 182; a <= 330; a += 4)
            for (float z = -296; z <= -192; z += 4) {
                const float h = world::terrain::TerrainHeight::sample(sx * a, z);
                check(std::abs(h) < .06F, "level ground in the garden quarter at " + at(sx * a, z) + " (" + std::to_string(h) + ")");
            }

    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    world::physics::MeshCollisionLibrary::preload(region);
    std::map<std::string, int> count;
    std::vector<const world::WorldAsset*> plazas;
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            const auto& p = a.model_path;
            const bool west = a.position.x < 0;
            if (std::abs(a.position.z + 235) > 16 || std::abs(a.position.x) < 180 || std::abs(a.position.x) > 280) {
                if (p.ends_with("ground/garden_plaza.glb")) plazas.push_back(&a);
                continue;
            }
            if (p.find("north/bungalow_") != std::string::npos) ++count[west ? "west bungalows" : "east bungalows"];
            if (p.find("north/three_flat_") != std::string::npos) ++count[west ? "west three-flats" : "east three-flats"];
            if (p.find("north/walkup_") != std::string::npos) ++count[west ? "west walk-ups" : "east walk-ups"];
            if (p.find("north/corner_tavern_") != std::string::npos) ++count[west ? "west taverns" : "east taverns"];
        }
    for (const char* side : {"west", "east"}) {
        const std::string s = side;
        check(count[s + " bungalows"] == 3 && count[s + " three-flats"] == 2 && count[s + " walk-ups"] == 1 && count[s + " taverns"] == 1,
              "the " + s + " row: three bungalows, two three-flats, a walk-up, a tavern");
    }
    check(plazas.size() == 2, "two fountain plazas");

    // The street: on from Norda Kvartalo's avenue to the ring round the plaza and back.
    const world::roads::RoadGraph graph(region);
    for (const float sx : {-1.0F, 1.0F}) {
        const auto route = graph.route({sx * 171, 0, -230}, {sx * 314, 0, -252});
        check(route.complete && route.length < 220, "a way from the avenue round to the far side of the ring (" + std::to_string(route.length) + " m)");
        for (float d = 0; d < route.length; d += 3) {
            const Vector3 p = world::roads::route_point(route, d);
            if (std::abs(p.x) < 182) continue;   // (the avenue and Norda Kvartalo's corner are another test's)
            check(!WorldCollision::vehicle_blocked({p.x, 0, p.z}, region, 1.0F), "a car drives the garden street and the ring at " + at(p.x, p.z));
        }
    }
    // The fountain stops a car (the plaza is solid where it stands).
    for (const auto* p : plazas) check(WorldCollision::vehicle_blocked({p->position.x, 0, p->position.z}, region, .5F), "the fountain is solid");

    // No invisible walls: a car meets a model's real shape. For models whose box takes in open
    // ground (a porch corner, a carport, a barn's bay), a car fits somewhere inside the box.
    for (const char* model : {"residential/houses/house_white.glb", "city/civic/police_station.glb", "ranch/barn.glb"}) {
        const world::WorldAsset* found = nullptr;
        for (const auto& town : region.settlements())
            for (const auto& a : town.assets) if (!found && a.model_path.ends_with(model) && a.collision) found = &a;
        check(found != nullptr, std::string("a ") + model + " on the map");
        bool open = false;
        const float yaw = found->rotation_y * DEG2RAD;
        for (float lx = -found->size.x * .5F + 1.2F; lx < found->size.x * .5F - 1.2F && !open; lx += .5F)
            for (float lz = -found->size.z * .5F + 1.2F; lz < found->size.z * .5F - 1.2F && !open; lz += .5F) {
                const Vector3 p{found->position.x + lx * std::cos(yaw) + lz * std::sin(yaw), found->position.y,
                                found->position.z - lx * std::sin(yaw) + lz * std::cos(yaw)};
                open = !WorldCollision::vehicle_blocked(p, region, 1.0F);
            }
        check(open, std::string("open ground inside a ") + model + "'s box is open to a car");
    }
    // No tree inside a lamp, a signal or a fence.
    for (const auto& town : region.settlements())
        for (const auto& t : town.assets) {
            if (!t.id.starts_with("creator_kit_tree_")) continue;
            for (const auto& u : town.assets)
                if (u.model_path.find("street_light") != std::string::npos || u.model_path.find("ence") != std::string::npos)
                    check(std::hypot(u.position.x - t.position.x, u.position.z - t.position.z) > 1.2F, "no tree inside " + u.id);
        }

    // A lamp post brushed in passing: a scrape (on past it, unhurt); driven square into: a crash.
    game::vehicles::VehicleRegistry types;
    std::string error;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    game::vehicles::VehicleSystem cars(types);
    cars.reconcile(region);
    int index = -1;
    std::string id;
    for (std::size_t i = 0; i < cars.vehicles().size() && index < 0; ++i)
        if (const auto* a = cars.asset(region, cars.vehicles()[i].id); a && a->vehicle.definition == "hatchback") { index = static_cast<int>(i); id = a->id; }
    check(index >= 0, "a hatchback");
    const world::WorldAsset* lamp = nullptr;
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets)
            if (!lamp && a.model_path.ends_with("street_light.glb") && std::hypot(a.position.x + 196, a.position.z + 173.4F) < 1) lamp = &a;
    check(lamp != nullptr, "the street light on the suburb street");
    float post_x = 0, post_z = 0;
    int cells = 0;
    for (float x = lamp->position.x - 3; x <= lamp->position.x + 3; x += .05F)
        for (float z = lamp->position.z - 3; z <= lamp->position.z + 3; z += .05F)
            if (WorldCollision::vehicle_blocked({x, 0, z}, region, .01F)) { post_x += x; post_z += z; ++cells; }
    check(cells > 0, "the post is solid");
    post_x /= static_cast<float>(cells);
    post_z /= static_cast<float>(cells);
    const auto drive = [&](float lateral, float& health, float& reached) {
        const float z = post_z + lateral;
        cars.place(region, id, {post_x + 16, 0, z}, 270);
        auto* car = cars.asset(region, id);
        car->vehicle.health = 100;
        check(cars.enter(region, index, {post_x + 16, 0, z + 2.5F}), "into the car");
        for (int f = 0; f < 200; ++f) { cars.begin_frame(); cars.update(.02F, {1, 0}, region, car->position); }
        health = car->vehicle.health;
        reached = car->position.x;
        Vector3 out{};
        cars.exit(region, out, true);
    };
    const float half = 1.64F * 1.08F * .5F;
    float health = 0, reached = 0;
    drive(half + .3F + .15F, health, reached);   // its side 0.15 m off the post's edge
    check(reached < post_x - 8 && health > 99, "a lamp post brushed in passing is a scrape (" + std::to_string(reached - post_x) + " m on, health " + std::to_string(health) + ")");
    drive(0, health, reached);
    check(reached > post_x - 2, "a lamp post driven square into stops the car");
    std::cout << "Garden quarter: level, 14 buildings, 2 plazas, the street and the ring driven; no invisible walls; lamp posts scrape: GREEN\n";
}
