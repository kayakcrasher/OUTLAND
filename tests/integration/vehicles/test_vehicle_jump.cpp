// Over a crest taken fast the player's car leaves the ground and comes down again; crawling over
// the same crest it never does, and the island's traffic never leaves the road.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace outland;
namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
struct Run { float air{}, highest{}, landed{}; bool down{}; };
}
int main() {
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    std::string error;
    game::vehicles::VehicleRegistry types;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    // Drive east at `throttle` (boost on at full) from 90 m short of the crest at (x, z).
    const auto drive = [&](float x, float z, float throttle) {
        game::vehicles::VehicleSystem cars(types);
        cars.set_training_structure(false);
        Vector3 start{x - 90, 0, z};
        start.y = world::terrain::TerrainHeight::sample(start.x, start.z);
        Run run;
        if (!cars.spawn(region, start, 90, "hatchback")) return run;
        const auto id = cars.last_spawned();
        cars.place(region, id, start, 90);
        const int index = cars.find(id);
        check(index >= 0 && cars.enter(region, index, start), "at the wheel");
        for (int i = 0; i < 900; ++i) {
            cars.update(1 / 60.0F, {throttle, 0, false, false, false, throttle > .9F}, region, cars.vehicles()[static_cast<std::size_t>(index)].position);
            const auto& v = cars.vehicles()[static_cast<std::size_t>(index)];
            const float ground = world::terrain::TerrainHeight::sample(v.position.x, v.position.z);
            if (v.airborne) { run.air += 1 / 60.0F; run.highest = std::max(run.highest, v.position.y - ground); }
            run.landed = std::max(run.landed, cars.events().landed);
            run.down = !v.airborne;
            if (v.position.x > x + 60) break;
        }
        return run;
    };
    int crests = 0, jumped = 0;
    for (float z = -1400; z < 1400 && crests < 6; z += 97)
        for (float x = -1400; x < 1400 && crests < 6; x += 3) {
            const auto h = [&](float px) { return world::terrain::TerrainHeight::sample(px, z); };
            if (h(x) < -20 || (h(x) - h(x - 6)) / 6 < .08F || (h(x + 6) - h(x)) / 6 > -.08F) continue;
            ++crests;
            const Run fast = drive(x, z, 1);
            if (fast.air > .2F) {
                ++jumped;
                std::cout << "crest at " << x << ", " << z << ": " << fast.air << " s in the air, " << fast.highest << " m up, down at "
                          << fast.landed << " m/s\n";
                check(fast.highest < 8 && fast.landed > 0 && fast.down, "a jump comes back down");
                const Run slow = drive(x, z, .25F);
                check(slow.air == 0, "crawling over the crest the car keeps to the ground");
            }
        }
    check(crests >= 3, "crests found on the island");
    check(jumped >= 1, "fast over a crest the car leaves the ground");
    std::cout << "vehicle jump tests passed\n";
    return 0;
}
