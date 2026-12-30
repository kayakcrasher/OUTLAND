// Jumps, and no walls in empty air (docs/airtime-handoff.md).
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/airtime/Flight.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <iostream>
#include <string>
using namespace outland;
using Collision = world::physics::WorldCollision;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) { if (!ok) {++failures; std::cerr << "FAIL: " << what << '\n';} }
float land(float x, float z) { return world::terrain::TerrainHeight::sample(x, z); }
}
int main() {
    namespace air = game::airtime;
    check(air::impact(-10, 0) == 10 && air::impact(-10, -6) == 4 && air::impact(-4, -9) == 0, "a slope falling away makes a soft landing");
    check(air::impact(-10, 5) == 10 && air::impact(3, 0) == 0, "a rising one no harder, and going up is no landing");
    check(std::abs(air::slope_rate(-.3F, 3, 20) + 2) < 1e-4F && air::slope_rate(1, 0, 20) == 0, "the ground's rise under the car");
    check(!air::lifts(1, .3F) && air::lifts(4, .3F) && air::lifts(0, 1.5F), "a small bump keeps the wheels down; a fast crest or a drop doesn't");
    check(air::springs(12) > .3F && air::springs(20) < .13F && air::springs(45) == air::springs(20), "slow, the springs soak a crest up");

    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    if (!creator::CreatorMapIO::load(region, "maps/verda_world.map")) return 2;
    std::string error;
    game::vehicles::VehicleRegistry types;
    check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), error);

    // The boulevard's median stops a car on the road and nothing above its hedges.
    const auto& network = world::highways::network(region);
    for (const float x : {60.0F, -300.0F, -440.0F}) {
        const float y = land(x, 0);
        check(network.barrier_hit({x, y, 0}, .2F), "a median at x " + std::to_string(x));
        for (const float up : {1.0F, 3.0F, 9.0F}) check(!Collision::vehicle_blocked({x, y + up, 0}, region, .2F, {}, true), "clear air over the median at x " + std::to_string(x));
    }

    // A drawn house: walls up to the roof, open sky over it, and a roof that holds.
    int houses = 0;
    for (const auto& town : region.settlements()) for (const auto& b : town.buildings) {
        const float a = b.rotation_y * DEG2RAD, half = b.size.x * .5F, base = land(b.position.x, b.position.z);
        const Vector3 wall{b.position.x + half * std::cos(a), base, b.position.z - half * std::sin(a)};
        const float ridge = base + .44F + b.size.y + b.size.x * .22F;
        check(Collision::vehicle_blocked(wall, region, .2F), b.id + ": its wall stops a car");
        const float roof = Collision::rooftop(b.position, ridge + .2F, region);
        check(std::isfinite(roof) && roof >= ridge - .05F, b.id + ": a car comes down on its ridge");
        check(!std::isfinite(Collision::rooftop(b.position, base + .5F, region)), b.id + ": but not from inside, on the ground");
        ++houses;
    }
    check(houses > 50, "the island's houses");

    // Cars over and under one of the ring's bridges are not in each other's way.
    {
        const auto& x = world::highways::interchanges().front();
        const Vector3 side{x.at.x + x.outward.x * 5, 0, x.at.z + x.outward.z * 5};
        float deck = 0;
        check(world::highways::deck(side.x, side.z, deck), "a bridge");
        world::WorldAsset car;
        car.id = "airtime_test_car"; car.position = {side.x, deck, side.z}; car.size = {1.9F, 1.5F, 4.3F};
        car.vehicle.definition = "hatchback"; car.vehicle.enabled = true; car.collision = true;
        region.runtime_settlements().front().assets.push_back(car);
        Collision::invalidate_index();
        check(Collision::vehicle_blocked({side.x, deck, side.z}, region, .2F), "a car on the bridge stops one behind it");
        check(!Collision::vehicle_blocked({side.x, land(side.x, side.z), side.z}, region, .2F), "and not one on the road beneath");
        check(!Collision::vehicle_blocked({side.x, deck + 2, side.z}, region, .2F), "nor one jumping it");
        check(!Collision::body_blocked({side.x, 0, side.z}, land(side.x, side.z), region, .4F), "nor someone walking under it");
        region.runtime_settlements().front().assets.pop_back();
        Collision::invalidate_index();
    }

    struct Run { float air{}, highest{}, hop_top{}; int crashes{}, hops{}, flights{}; bool was_air{}; bool sank{}, seated{true}, dry{}; float health{100}, hurt{}, landed{}; };
    const auto drive = [&](Vector3 from, float yaw, float seconds, float fps) {
        game::vehicles::VehicleSystem cars(types);
        cars.set_training_structure(false);
        cars.bind_surface([&](Vector3 p, float y) {return Collision::rooftop(p, y, region);});
        Run run;
        from.y = land(from.x, from.z);
        cars.bind_occupant_damage([&](float amount) {run.hurt += amount;});
        if (!cars.spawn(region, from, yaw, "hatchback")) return run;
        const auto id = cars.last_spawned();
        cars.place(region, id, from, yaw);
        const int index = cars.find(id);
        if (index >= 0 && cars.enter(region, index, from))
            for (int i = 0; i < static_cast<int>(seconds * fps) && !run.sank; ++i) {
                cars.begin_frame();
                const auto& v = cars.vehicles()[static_cast<std::size_t>(index)];
                cars.update(1 / fps, {1, 0, false, false, false, true}, region, v.position);
                if (v.airborne) {run.air += 1 / fps; const float up = v.position.y - land(v.position.x, v.position.z); run.highest = std::max(run.highest, up); run.hop_top = std::max(run.hop_top, up);}
                if (run.was_air && !v.airborne) {++run.flights; if (run.hop_top < .6F) ++run.hops; run.hop_top = 0;}
                run.was_air = v.airborne;
                if (cars.events().collision) ++run.crashes;
                run.landed = std::max(run.landed, cars.events().landed);
                run.sank = cars.events().sank;
                run.seated = cars.driver() != nullptr;
                run.dry = land(v.position.x, v.position.z) > world::layout::sea_level + 1 && std::abs(v.position.y - land(v.position.x, v.position.z)) < .5F;
                run.health = cars.asset(region, id)->vehicle.health;
            }
        // (It is still at the wheel, so remove() would leave the car standing in the next one's way.)
        for (auto& town : region.runtime_settlements()) std::erase_if(town.assets, [&](const auto& a) {return a.id == id;});
        Collision::invalidate_index();
        return run;
    };
    // The same crests throw the car as far on a slow phone as on a fast one.
    float at60 = 0, at30 = 0, hardest = 0;
    int crests = 0;
    for (float z = -1400; z < 1400 && crests < 8; z += 97)
        for (float x = -1400; x < 1400 && crests < 8; x += 24) {
            if (land(x, z) < -20 || (land(x, z) - land(x - 12, z)) / 12 < .08F || (land(x + 12, z) - land(x, z)) / 12 > -.08F) continue;
            const Run a = drive({x - 90, 0, z}, 90, 6, 60), b = drive({x - 90, 0, z}, 90, 6, 30);
            if (a.crashes || b.crashes) continue;   // (something in the way)
            ++crests; at60 += a.air; at30 += b.air;
            hardest = std::max({hardest, a.landed, b.landed});
            check(a.hurt == 0 && b.hurt == 0, "a landing never hurts the driver");
            check(a.health > 90 && b.health > 90, "a crest jump leaves the car in one piece");
            check(a.highest < 12 && b.highest < 12, "a jump, not a launch");
        }
    // Ordinary ground (no crest): little hops, the car leaving the road over every small bump.
    {
        int hops = 0, flights = 0, runs = 0;
        for (float z = -1300; z < 1300 && runs < 40; z += 131)
            for (float x = -1300; x < 1300 && runs < 40; x += 173) {
                if (land(x, z) < 2) continue;
                const Run r = drive({x, 0, z}, 90, 8, 60);
                if (r.crashes) continue;
                ++runs; hops += r.hops; flights += r.flights;
            }
        std::cout << runs << " ordinary drives: " << flights << " times in the air, " << hops << " of them little hops (under 0.6 m)\n";
        // (Before the small-bump rule: 23 times in the air and 9 little hops on these drives.)
        check(runs >= 30 && hops <= 4, "the car doesn't hop over every small bump");
    }
    std::cout << "hardest landing off a crest: " << hardest << " m/s\n";
    std::cout << crests << " crests: " << at60 << " s in the air at 60 frames a second, " << at30 << " s at 30\n";
    check(crests >= 4 && at60 > crests * .5F && std::abs(at60 - at30) < .1F * at60, "crests throw a car, at any frame rate");

    // Big drops: the car comes down from height (off a cliff, a bridge) in one piece, and the
    // driver is never hurt by a landing (only a direct collision hurts the people inside).
    const auto drop = [&](float height) {
        game::vehicles::VehicleSystem cars(types);
        cars.set_training_structure(false);
        Run run;
        float hurt = 0;
        cars.bind_occupant_damage([&](float amount) {hurt += amount;});
        Vector3 at{40, 0, 40};
        for (float x = -1200; x < 1200; x += 37) {   // flat, open ground
            const float y = land(x, 300);
            if (y > 3 && std::abs(land(x + 6, 300) - y) < .1F && std::abs(land(x, 306) - y) < .1F
                && !Collision::vehicle_blocked({x, y, 300}, region, .2F)) {at = {x, y, 300}; break;}
        }
        if (!cars.spawn(region, at, 0, "hatchback")) return run;
        const auto id = cars.last_spawned();
        cars.place(region, id, at, 0);
        const int index = cars.find(id);
        if (index < 0 || !cars.enter(region, index, at)) return run;
        auto& v = const_cast<game::vehicles::VehicleRuntime&>(cars.vehicles()[static_cast<std::size_t>(index)]);
        auto* car = cars.asset(region, id);
        car->position.y += height; v.position = car->position;
        v.airborne = true; v.climb = 0; v.speed = 0;
        for (int i = 0; i < 300; ++i) {
            cars.begin_frame();
            cars.update(1 / 60.F, {0, 0, false, false, false, true}, region, v.position);
            run.landed = std::max(run.landed, cars.events().landed);
            if (!v.airborne && run.landed > 0) break;
        }
        run.health = car->vehicle.health;
        run.hurt = hurt;
        for (auto& town : region.runtime_settlements()) std::erase_if(town.assets, [&](const auto& a) {return a.id == id;});
        Collision::invalidate_index();
        return run;
    };
    for (const float height : {6.0F, 12.0F, 16.0F, 30.0F}) {
        const Run r = drop(height);
        std::cout << "a " << height << " m drop: lands at " << r.landed << " m/s, car " << r.health << ", driver hurt " << r.hurt << '\n';
        check(r.landed > 0, "it comes down from " + std::to_string(height) + " m");
        check(r.hurt == 0, "a landing never hurts the driver");
        check(height > 16.5F || r.health == 100, "a drop up to 16 m leaves the car as it was");
        check(r.health > 50, "and a bigger one dents it, no more");
    }

    // Off the coast: no wall at the shoreline. It goes in, the driver is out, the car is back on land.
    int sank = 0;
    for (int bearing = 0; bearing < 360; bearing += 10) {
        const float b = static_cast<float>(bearing) * DEG2RAD, dx = std::sin(b), dz = std::cos(b);
        float r = world::layout::shore_radius(dx * 2100, dz * 2100) + 40;
        while (r > 1900 && land(dx * r, dz * r) < world::layout::sea_level + 9) r -= 5;   // (up on the land: a cliff, a quay)
        const Run run = drive({dx * (r - 60), 0, dz * (r - 60)}, static_cast<float>(bearing), 9, 60);
        if (!run.sank) continue;
        ++sank;
        check(run.hurt == 0, "bearing " + std::to_string(bearing) + ": going off the coast doesn't hurt the driver");
        check(!run.seated && run.dry && run.health > 0, "bearing " + std::to_string(bearing) + ": the driver out and the car on dry land");
    }
    std::cout << sank << " of 36 runs at the coast went into the sea\n";
    check(sank >= 1, "a car can jump into the sea");
    if (failures) return 1;
    std::cout << "airtime tests passed\n";
    return 0;
}
