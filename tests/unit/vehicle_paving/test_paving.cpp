// BUG-047: cars rest on paving laid over the land - Fora Haveno's quay apron and square - not on the land beneath it
// (they sat half sunk, "as if the pavement were water"). The game binds VehicleSystem's surface to
// WorldCollision::paving (Renderer.cpp); this test binds it the same way.
#include "support/InstalledWorld.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
using namespace outland;
namespace fh = world::fora_haveno;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) { std::printf("FAIL: load the world\n"); return 1; }
    game::vehicles::VehicleRegistry types;
    std::string error;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), "the vehicles: " + error);
    game::vehicles::VehicleSystem cars(types);
    cars.set_training_structure(false);
    const auto paved = [&](Vector3 p, float from) {
        const float v = world::physics::WorldCollision::paving(p, from, region);
        return std::isfinite(v) ? std::max(v, world::terrain::TerrainHeight::sample(p.x, p.z)) : std::numeric_limits<float>::quiet_NaN();
    };
    cars.bind_surface(paved);

    // Parked on the quay apron and on the square: on the paving, not in it.
    struct Spot { const char* name; float x, z; };
    for (const Spot s : {Spot{"the quay apron", 20, 10}, Spot{"the square's edge", 15, fh::square_z0 + 5}}) {
        const Vector3 w = fh::at(s.x, s.z);
        const float land = world::terrain::TerrainHeight::sample(w.x, w.z), top = paved({w.x, land, w.z}, land);
        check(std::isfinite(top) && top > land + .05F, std::string(s.name) + ": paving above the land (" + std::to_string(top - land) + " m)");
        check(cars.spawn(region, {w.x, land, w.z}, fh::yaw, "sedan"), std::string(s.name) + ": a sedan");
        const auto id = cars.last_spawned();
        cars.place(region, id, {w.x, land, w.z}, fh::yaw);
        for (int f = 0; f < 300; ++f) cars.update(1 / 60.0F, {}, region, {0, 0, 0});
        const float y = cars.asset(region, id)->position.y;
        check(std::abs(y - top) < .03F, std::string(s.name) + ": the car rests on the paving (" + std::to_string(y) + ", paving " + std::to_string(top) + ")");
    }

    // Driven off the quay street onto the apron: it climbs on and drives across, on top of it.
    {
        const Vector3 from = fh::at(0, fh::quay_street), to = fh::at(0, 4);
        const float heading = std::atan2(to.x - from.x, to.z - from.z) * RAD2DEG;
        check(cars.spawn(region, from, heading, "sedan"), "a sedan on the quay street");
        const auto id = cars.last_spawned();
        cars.place(region, id, from, heading);
        Vector3 feet = cars.asset(region, id)->position;
        check(cars.enter(region, cars.find(id), feet), "at the wheel");
        if (auto* a = cars.asset(region, id)) { a->vehicle.fuel = 1; a->vehicle.engine = 100; }
        float lowest_under = 0;
        for (int f = 0; f < 240; ++f) {
            cars.update(1 / 60.0F, {.6F, 0}, region, cars.asset(region, id)->position);
            const auto p = cars.asset(region, id)->position;
            const float top = paved(p, p.y);
            if (std::isfinite(top)) lowest_under = std::min(lowest_under, p.y - top);
        }
        const auto p = cars.asset(region, id)->position;
        check(Vector3Distance(p, from) > 8, "it drove onto the apron (" + std::to_string(Vector3Distance(p, from)) + " m)");
        check(lowest_under > -.05F, "never sunk into the paving on the way (" + std::to_string(lowest_under) + " m)");
    }
    if (failures) return 1;
    std::printf("[PASS] cars ride on the paving\n");
    return 0;
}
