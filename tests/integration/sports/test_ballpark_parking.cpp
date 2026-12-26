// Where the crowd parks (BUG-052): a full house sent to each of the five ballparks the way the game
// does it (the visitors with cars first), and every fan's car found a place - in the ballpark's own car
// parks, off the carriageway, no two in one spot.
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/sports/League.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/Ballparks.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "../../support/InstalledWorld.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
using namespace outland;
using namespace outland::game::life;
namespace {
int failures = 0;
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
// How far (x, z) is from the edge of the lanes traffic drives in (negative: in them). A street 10 m
// wide or more has a parking lane at its kerb; a narrower one is parked beside.
float from_lanes(const world::VerdaRegion& region, Vector3 p) {
    float best = 1e9F;
    for (const auto& town : region.settlements()) for (const auto& road : town.roads) {
        const float dx = road.end.x - road.start.x, dz = road.end.z - road.start.z, l2 = dx * dx + dz * dz;
        const float t = l2 < 1e-6F ? 0 : std::clamp(((p.x - road.start.x) * dx + (p.z - road.start.z) * dz) / l2, 0.0F, 1.0F);
        best = std::min(best, std::hypot(p.x - road.start.x - dx * t, p.z - road.start.z - dz * t) - road.width * .5F + (road.width >= 10 ? 3.0F : 0.0F));
    }
    return best;
}
}

int main(int argc, char** argv) {
    namespace B = world::ballpark;
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) { std::cerr << "FAIL: load the island\n"; return 1; }
    world::physics::MeshCollisionLibrary::preload(region);
    characters::CharacterRegistry characters; std::string error;
    game::vehicles::VehicleRegistry catalog;
    if (!characters.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/characters/character_manifest.tsv", error) ||
        !catalog.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error)) { std::cerr << "FAIL: " << error << '\n'; return 1; }
    game::vehicles::VehicleSystem vehicles(catalog);
    vehicles.set_training_structure(false);
    vehicles.reconcile(region);
#ifdef OUTLAND_BALLPARK_LOTS
    vehicles.bind_surface([sites = B::find(region)](Vector3 p, float) { return world::ballpark_lots::surface(sites, p); });   // (as the game does)
#endif
    characters::NpcSystem npcs;
    LifeSimulation life;
    life.build(region, &characters);
    life.bind_vehicles(&vehicles, &region);
    const auto sites = B::find(region);
#ifdef OUTLAND_BALLPARK_LOTS
    {
        // The plan: no bay on another, on a bus's bay, the gate's approach or the locker room's door;
        // each inside the paving, and each reached from the mouth and left again without crossing a bay.
        namespace L = world::ballpark_lots;
        const auto& plan = L::plan();
        const auto crosses = [](Vector3 a, Vector3 b, Vector3 bay) {   // (a car's half width either side of the way)
            for (float t = 0; t <= 1; t += .01F) {
                const float x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
                if (std::abs(x - bay.x) < 1 + .95F && std::abs(z - bay.z) < L::bay_length * .5F + .2F) return true;
            }
            return false;
        };
        for (std::size_t i = 0; i < plan.size(); ++i) {
            const auto& bay = plan[i];
            check(std::abs(bay.at.x) + L::bay_width * .5F < 68 && bay.at.z - L::bay_length * .5F > L::model_min.z && bay.at.z + L::bay_length * .5F < L::model_max.z, "inside the park's ground");
            for (const auto& bus : {B::home_bus, B::away_bus})
                check(std::abs(bay.at.x - bus.x) > L::bay_width * .5F + 1.5F || std::abs(bay.at.z - bus.z) > L::bay_length * .5F + 5.6F, "clear of the buses");
            check(std::abs(bay.at.x) > 14, "the gate's approach left open");
            check(flat(bay.at, B::locker_door) > 4, "clear of the locker room's door");
            const auto in = L::way_in(bay), out = L::way_out(bay);
            for (std::size_t j = 0; j < plan.size(); ++j) {
                if (i == j) continue;
                check(std::abs(plan[j].at.x - bay.at.x) > L::bay_width - .01F || std::abs(plan[j].at.z - bay.at.z) > L::bay_length - .01F, "bays apart");
                for (std::size_t k = 0; k + 1 < in.size(); ++k) check(!crosses(in[k], in[k + 1], plan[j].at), "the way in to bay " + std::to_string(i) + " keeps off bay " + std::to_string(j));
                for (std::size_t k = 0; k + 1 < out.size(); ++k) check(!crosses(out[k], out[k + 1], plan[j].at), "the way out of bay " + std::to_string(i) + " keeps off bay " + std::to_string(j));
            }
        }
        // And on the island: nothing standing on any of it, and laid once.
        check(L::installed(region) && L::install(region) == 0, "laid, once");
        for (const auto& site : sites) for (const auto& bay : plan) {
            const Vector3 p = site.to_world(bay.at);
            const float ground = world::physics::WorldCollision::ground_height({p.x, 0, p.z}, site.origin.y + .1F, region);
            check(std::abs(ground - site.origin.y) < .1F, "level paving at park " + std::to_string(site.team) + ": " + std::to_string(ground - site.origin.y));
            for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
                if (a.size.y < .3F || a.model_path == L::model || a.model_path == B::model(site.team) || flat(a.position, p) > 60) continue;
                const float r = a.rotation_y * DEG2RAD, dx = p.x - a.position.x, dz = p.z - a.position.z;
                check(std::abs(dx * std::cos(r) - dz * std::sin(r)) > a.size.x * .5F + .9F || std::abs(dx * std::sin(r) + dz * std::cos(r)) > a.size.z * .5F + .9F,
                      a.id + " stands in a bay at park " + std::to_string(site.team));
            }
        }
    }
#endif
    const Vector3 far_away{0, 0, 9000};

#ifdef OUTLAND_BALLPARK_LOTS
    if (argc > 1 && std::string(argv[1]) == "drive") {
        // Seen from the gate at Roka: the cars really driven in from the trailer park down the road
        // (the town itself has hardly a home), each into its own bay, and out again.
        namespace L = world::ballpark_lots;
        const auto& site = sites[4];
        const int venue = life.ballpark(4);
        LifeConfig config;
        config.max_physical = 0;   // (their walk is on the clock: it is the cars that are watched)
        life.configure(config);
        life.reset(npcs, WorldClock::at(1, 11, 0));
        const double now = life.clock().minutes;
        std::vector<int> fans;
        for (const auto& r : life.residents())
            if (r.car >= 0 && r.alive && flat(life.places()[static_cast<std::size_t>(r.home)].door, {-1790, 0, 90}) < 250 && r.occupation != Occupation::PoliceOfficer &&
                r.occupation != Occupation::Doctor && fans.size() < 30 && life.attend(r.id, venue, now + static_cast<double>(fans.size()), now + 100)) fans.push_back(r.id);
        const Vector3 player = site.to_world({0, 0, -63});
        characters::NpcContext context; context.player_position = player;
        const auto step = [&] {
            npcs.update(.05F, context, region);
            vehicles.update(.05F, {}, region, player);
            life.update(.05F, player, npcs);
        };
        std::vector<bool> driven(life.cars().size(), false);
        const auto report = [&](const char* when) {
            int parked = 0, astray = 0, lanes = 0, out = 0;
            for (const int id : fans) {
                const int c = life.residents()[static_cast<std::size_t>(id)].car;
                const auto& car = life.cars()[static_cast<std::size_t>(c)];
                if (!driven[static_cast<std::size_t>(c)] || car.lost) continue;
                ++out;
                const bool bay = L::bay_at(site, car.position) >= 0;
                parked += bay && !car.driving && std::abs(std::remainder(car.yaw - site.yaw, 360.0F)) < 6;
                const bool in_lot = std::abs(site.to_local(car.position).x) < 70 && std::abs(site.to_local(car.position).z + 66) < 14;
                astray += in_lot && !bay && !car.driving;
                lanes += !car.driving && from_lanes(region, car.position) < 0;
                if (std::getenv("OUTLAND_PARKING_DEBUG")) {
                    const auto l = site.to_local(car.position);
                    std::cout << "    " << l.x << " " << l.z << " turned " << std::remainder(car.yaw - site.yaw, 360.0F) << " driving " << car.driving << " attempts " << car.attempts << " bay " << L::bay_at(site, car.position) << '\n';
                }
            }
            std::cout << when << " (" << life.clock().label() << "): of " << out << " cars driven, " << parked << " in bays, " << astray << " left about the car park, " << lanes << " in the traffic lanes\n";
            return std::array<int, 4>{out, parked, astray, lanes};
        };
        while (life.clock().minutes < now + 90) {
            step();
            for (const int id : fans) {
                const auto c = static_cast<std::size_t>(life.residents()[static_cast<std::size_t>(id)].car);
                if (life.cars()[c].driving && life.cars()[c].physical) driven[c] = true;
            }
        }
        const auto arrived = report("arrived");
        check(arrived[0] >= 6, "cars driven for real");
        check(arrived[1] == arrived[0], "each square in a bay");
        while (life.clock().minutes < now + 170) step();
        if (std::getenv("OUTLAND_PARKING_DEBUG"))
            for (const int id : fans) {
                const auto& r = life.residents()[static_cast<std::size_t>(id)];
                const auto& car = life.cars()[static_cast<std::size_t>(r.car)];
                std::cout << "  " << life.describe(r) << " trip " << static_cast<int>(r.trip) << " physical " << r.physical << " from gate " << flat(life.position(r), player)
                          << " car " << flat(car.position, player) << " driving " << car.driving << " lost " << car.lost << '\n';
            }
        const auto gone = report("gone home");
        check(gone[1] + gone[2] == 0, "the car park empties");
        check(arrived[3] + gone[3] == 0, "none left in the traffic lanes");
        return failures ? 1 : 0;
    }
#else
    (void)argc; (void)argv;
#endif

    for (int home = 0; home < 5; ++home) {
        life.reset(npcs, WorldClock::at(1, 11, 0));
        const int venue = life.ballpark(home), away = (home + 1) % 5;
        check(venue >= 0, "park " + std::to_string(home) + " is on the map");
        const double now = life.clock().minutes, pitch = now + 120;
        const auto& island = life.island();
        const auto town_of = [&](int team) {
            Vector3 c{};
            for (const auto& site : world::layout::sites) if (std::string_view(site.id) == B::parks[static_cast<std::size_t>(team)].site) c = site.center;
            int best = -1; float d = 1e9F;
            for (std::size_t k = 0; k < island.settlement_centers.size(); ++k)
                if (const float e = flat(island.settlement_centers[k], c); e < d) { d = e; best = static_cast<int>(k); }
            return best;
        };
        // The biggest crowd the game sends: 70 of the town, 40 from away, those with cars first.
        std::vector<int> fans;
        for (const bool home_side : {true, false}) {
            const int town = town_of(home_side ? home : away);
            std::vector<int> with, without;
            for (const auto& r : island.residents)
                if (r.settlement == town && r.alive && r.occupation != Occupation::PoliceOfficer && r.occupation != Occupation::Doctor) (r.car >= 0 ? with : without).push_back(r.id);
            with.insert(with.end(), without.begin(), without.end());
            const int want = home_side ? 70 : 40;
            for (int k = 0; k < want && k < static_cast<int>(with.size()); ++k)
                if (life.attend(with[static_cast<std::size_t>(k)], venue, now + k % 40, pitch + 240)) fans.push_back(with[static_cast<std::size_t>(k)]);
        }
        characters::NpcContext context; context.player_position = far_away;
        while (life.clock().minutes < pitch + 60) { npcs.update(.05F, context, region); life.update(.05F, far_away, npcs); }

        const auto& site = sites[static_cast<std::size_t>(home)];
        int drove = 0, own = 0, near = 0, in_lanes = 0, stacked = 0, arrived = 0;
        float farthest = 0;
        std::vector<Vector3> cars;
        for (const int id : fans) {
            const auto& r = life.residents()[static_cast<std::size_t>(id)];
            arrived += life.in_the_stands(r);
            if (r.car < 0 || life.cars()[static_cast<std::size_t>(r.car)].lost) continue;
            const auto& car = life.cars()[static_cast<std::size_t>(r.car)];
            if (flat(car.position, island.cars[static_cast<std::size_t>(r.car)].spot) < 1 || car.driving) continue;   // walked
            ++drove;
            const Vector3 local = site.to_local(car.position);
            const float away_from_gate = flat(car.position, life.places()[static_cast<std::size_t>(venue)].door);
#ifdef OUTLAND_BALLPARK_LOTS
            const int bay = world::ballpark_lots::bay_at(site, car.position);
            own += bay >= 0;
            check(bay < 0 || (flat(site.to_world(world::ballpark_lots::plan()[static_cast<std::size_t>(bay)].at), car.position) < .5F && std::abs(std::remainder(car.yaw - site.yaw, 360.0F)) < 3), "stood square in its bay");
            const auto& body = vehicles.vehicles()[static_cast<std::size_t>(vehicles.find(island.cars[static_cast<std::size_t>(r.car)].vehicle))];
            check(bay < 0 || std::abs(body.position.y - site.origin.y - .05F) < .06F, "on the paving, not sunk in it: " + std::to_string(body.position.y - site.origin.y));
#else
            own += std::abs(local.x) < 30 && local.z > -76 && local.z < -52;
#endif
            near += away_from_gate < 120;
            farthest = std::max(farthest, away_from_gate);
            in_lanes += from_lanes(region, car.position) < 0;
            for (const auto& other : cars) if (flat(other, car.position) < 2) { ++stacked; break; }
            cars.push_back(car.position);
            if (std::getenv("OUTLAND_PARKING_DEBUG")) std::cout << "    " << local.x << " " << local.z << "  lanes " << from_lanes(region, car.position) << '\n';
        }
        std::cout << B::parks[static_cast<std::size_t>(home)].site << ": " << fans.size() << " fans, " << arrived << " in the stands, " << drove << " cars; "
                  << own << " in its own car park, " << near << " within 120 m (farthest " << farthest << "), " << in_lanes << " in the traffic lanes, " << stacked << " on top of another\n";
        check(in_lanes == 0, std::string(B::parks[static_cast<std::size_t>(home)].site) + ": no car left in the traffic lanes");
        check(stacked == 0, std::string(B::parks[static_cast<std::size_t>(home)].site) + ": one car to a place");
#ifdef OUTLAND_BALLPARK_LOTS
        check(own == std::min(drove, world::ballpark_lots::bays), std::string(B::parks[static_cast<std::size_t>(home)].site) + ": the park's own bays are used, and first");
#endif
    }
    return failures ? 1 : 0;
}
