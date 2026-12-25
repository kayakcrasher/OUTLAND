// The fishing company's yards on the real island (docs/fishing-company.md): the boss has a floor to
// stand on, and from every berth the boat can be boarded, taken out to sea on the throttle alone, and
// stepped off again.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/fishing_company/Company.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/Marina.hpp"
#include "outland/world/VerdaRegion.hpp"
#ifdef OUTLAND_FISH_YARDS
#include "outland/world/fish_yards/FishYards.hpp"
#endif
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
using namespace outland;
using namespace outland::game::fishing_company;
using world::physics::WorldCollision;
namespace {
int failed = 0;
void check(bool ok, const std::string& what, float a = 0, float b = 0) { if (!ok) {++failed; std::printf("FAIL: %s (%.2f %.2f)\n", what.c_str(), a, b);} }
}

int main() {
    SetTraceLogLevel(LOG_WARNING);
    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, "maps/verda_world.map"), "the map");
#ifdef OUTLAND_FISH_YARDS
    world::fish_yards::install(region);
#endif
    game::vehicles::VehicleRegistry types;
    std::string error;
    check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), "the vehicles " + error);
    game::vehicles::VehicleSystem vehicles(types);
    const float sea = world::layout::sea_level;
    const auto* hull = types.find(boat_type);
    check(hull && hull->boat() && game::fishing::hold_room(hull->length) == 80, "a trawler, eighty crates");
    for (std::size_t y = 0; y < yards.size(); ++y) {
        const auto& yard = yards[y];
        const std::string town(yard.town);
        check(yard_of(yard.id) == static_cast<int>(y), "found by its name: " + town);
        for (const Vector3 place : {yard.boss, yard.drop}) {
            const float from = std::max(place.y, world::terrain::TerrainHeight::sample(place.x, place.z)) + 1.5F;   // (as the game does: under a roof, not on it)
            const float floor = WorldCollision::ground_height({place.x, from, place.z}, from, region);
            check(std::isfinite(floor) && floor > sea + 1 && floor < sea + 6, town + ": a quay to stand on", floor - sea);
            check(!WorldCollision::body_blocked({place.x, floor, place.z}, floor, region, .4F), town + ": room to stand");
        }
        check(!lies_at(yard, yards[1 - y].berths[0].at), town + ": not the other yard's");
        for (const auto& marina : world::marina::marinas)
            for (int i = 0; i < marina.slips(); ++i)
                check(!lies_at(yard, marina.berth(i, 4.8F)), town + ": a boat in the Boatejo's slip is not at the yard", static_cast<float>(i));
        for (std::size_t k = 0; k < yard.berths.size(); ++k) {
            const auto& berth = yard.berths[k];
            const std::string what = town + ", berth " + std::to_string(k + 1);
            check(lies_at(yard, berth.at), what + ": at the yard");
            check(vehicles.fits(region, berth.at, berth.yaw, boat_type), what + ": room and water for her");
            if (!vehicles.spawn(region, berth.at, berth.yaw, boat_type)) {check(false, what + ": put there"); continue;}
            const auto id = vehicles.last_spawned();
            vehicles.place(region, id, berth.at, berth.yaw);
            // From somewhere on the quay or the jetty.
            Vector3 from{};
            float best = 1e9F;
            for (float x = -10; x <= 10; x += 1) for (float z = -10; z <= 10; z += 1) {
                Vector3 p{berth.at.x + x, 0, berth.at.z + z};
                p.y = WorldCollision::ground_height({p.x, sea + 8, p.z}, sea + 8, region);
                if (!std::isfinite(p.y) || p.y < sea + 1 || p.y > sea + 5 || WorldCollision::body_blocked(p, p.y, region, .4F)) continue;
                const int near = vehicles.nearest(region, p);
                if (near >= 0 && vehicles.vehicles()[static_cast<std::size_t>(near)].id == id && std::hypot(x, z) < best) best = std::hypot(x, z), from = p;
            }
            check(best < 12, what + ": boarded from the quay", best);
            const bool aboard = best < 12 && vehicles.enter(region, vehicles.find(id), from);
            Vector3 ashore{};
            check(aboard && vehicles.landing(region, ashore) && ashore.y > sea + 1, what + ": and stepped off again", ashore.y - sea);
            for (int step = 0; aboard && step < 480; ++step) vehicles.update(1.0F / 60, {.throttle = 1}, region, vehicles.driver() ? vehicles.driver()->position : berth.at);
            const auto* a = vehicles.asset(region, id);
            const float out = std::hypot(a->position.x - berth.at.x, a->position.z - berth.at.z);
            check(out > 35 && !a->vehicle.destroyed && a->vehicle.health > 95, what + ": away on the throttle alone", out, a->vehicle.health);
            check(!lies_at(yard, a->position), what + ": and gone from the yard");
            Vector3 left{};
            if (aboard) vehicles.exit(region, left, true);
            vehicles.remove(region, id);
        }
    }
    if (failed) {std::printf("%d failed\n", failed); return 1;}
    std::puts("fishing yard tests passed");
}
