// The DEV builder's ROAD tool on the real island: a street drawn off an existing road joins the
// network, a house and a bus shelter put beside it are found by island life and Linio 1, and a
// bus runs out to the new stop.
#include "outland/creator/CreatorController.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/transit/BusLine.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include "outland/world/terrain/TerrainEdits.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace outland;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
std::size_t count_roads(const world::VerdaRegion& region) {
    std::size_t n = 0;
    for (const auto& town : region.settlements()) n += town.roads.size();
    return n;
}
// Metres from p to the nearest road (any kind).
// Ground distance (the graph's nodes sit at y = 0).
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
float clearance(const world::VerdaRegion& region, Vector3 p) {
    float best = 1e9F;
    for (const auto& town : region.settlements()) for (const auto& road : town.roads) {
        const float dx = road.end.x - road.start.x, dz = road.end.z - road.start.z, l2 = dx * dx + dz * dz;
        const float t = l2 > 0 ? std::clamp(((p.x - road.start.x) * dx + (p.z - road.start.z) * dz) / l2, 0.0F, 1.0F) : 0;
        best = std::min(best, std::hypot(p.x - road.start.x - dx * t, p.z - road.start.z - dz * t) - road.width * .5F);
    }
    return best;
}
bool blocked(const world::VerdaRegion& region, Vector3 p, float radius) {
    for (const auto& town : region.settlements()) {
        for (const auto& b : town.buildings) if (std::hypot(b.position.x - p.x, b.position.z - p.z) < radius + std::max(b.size.x, b.size.z)) return true;
        for (const auto& a : town.assets) if (std::hypot(a.position.x - p.x, a.position.z - p.z) < radius + std::max(a.size.x, a.size.z) * .5F) return true;
    }
    return false;
}
std::size_t registry_index(const creator::CreatorController& controller, const std::string& id) {
    const auto& all = controller.registry().assets();
    for (std::size_t i = 0; i < all.size(); ++i) if (all[i].id == id) return i;
    return all.size();
}
}

int main() {
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    world::terrain::TerrainEdits::replace({});
    creator::CreatorController controller;
    controller.set_enabled(true);
    controller.state().grid_step = 0;
    const std::size_t before = count_roads(region);

    // Open country beside a plain road: a 120 m street off it at right angles, with nothing in
    // the way of it or of a house and a shelter beside its far end.
    Vector3 junction{}, far{}, side{};
    bool found = false;
    for (const auto& town : region.settlements()) for (const auto& road : town.roads) {
        if (found || road.type == world::RoadType::Highway || road.type == world::RoadType::Ramp ||
            road.type == world::RoadType::Roundabout || Vector3Distance(road.start, road.end) < 60) continue;
        const Vector3 along = Vector3Normalize(Vector3Subtract(road.end, road.start));
        for (const float s : {-1.0F, 1.0F}) {
            if (found) break;
            side = {-along.z * s, 0, along.x * s};
            const Vector3 on = Vector3Lerp(road.start, road.end, .5F);
            if (std::hypot(on.x, on.z) > 1400 || world::terrain::TerrainHeight::sample(on.x, on.z) < 2) continue;   // dry land, on the island
            const Vector3 out = Vector3Add(on, Vector3Scale(side, 120));
            bool clear = true;
            for (float d = 30; d <= 135 && clear; d += 10) {
                const Vector3 p = Vector3Add(on, Vector3Scale(side, d));
                if (clearance(region, p) < 18 || blocked(region, p, 14) || world::terrain::TerrainHeight::sample(p.x, p.z) < 2) clear = false;
            }
            if (!clear) continue;
            junction = controller.snap_road_point(region, Vector3Add(on, Vector3Scale(side, 3)));
            far = controller.snap_road_point(region, out);
            found = std::hypot(junction.x - on.x, junction.z - on.z) < .5F && std::hypot(far.x - out.x, far.z - out.z) < .01F;
        }
    }
    check(found, "open country beside a road for a new street");
    std::cout << "street from " << junction.x << "," << junction.z << " to " << far.x << "," << far.z << '\n';

    // Drawn like the ROAD tool does: the first point snapped onto the road, the land levelled.
    check(controller.lay_road(region, junction, far, 2, 7, true), "the street is laid");
    check(count_roads(region) == before + 1, "one road more");
    check(!controller.lay_road(region, far, Vector3Add(far, {1, 0, 0}), 2, 7, true), "a road under 2 m is refused");
    const Vector3 middle = Vector3Lerp(junction, far, .5F);
    check(std::abs(world::terrain::TerrainHeight::sample(middle.x, middle.z) - (junction.y + far.y) * .5F) < .3F, "the land under it is graded");

    // It joins the island's roads: from its far end to the capital.
    const world::roads::RoadGraph graph(region);
    const auto to_capital = graph.route(far, {3, 0, -30});
    check(to_capital.complete, "a way from the new street to the capital");
    check(flat(graph.nearest(middle).point, middle) < 1, "the graph has the new street");

    // A house and a bus shelter beside its far end, put down the way BUILD places models.
    const Vector3 house_at = Vector3Add(Vector3Add(far, Vector3Scale(side, -14)), {side.z * 13, 0, -side.x * 13});
    const Vector3 shelter_at = Vector3Add(Vector3Add(far, Vector3Scale(side, -30)), {-side.z * 6.5F, 0, side.x * 6.5F});
    const auto place = [&](const std::string& id, Vector3 at) {
        check(controller.assign_hotbar_slot(0, registry_index(controller, id)), "the catalog has " + id);
        check(controller.aim_preview(region, Ray{{at.x, world::terrain::TerrainHeight::sample(at.x, at.z) + 30, at.z}, {0, -1, 0}}), "aim at " + id);
        check(controller.place_selected(region), "place " + id);
    };
    place("rural_house", house_at);
    place("transit_bus_stop", shelter_at);
    std::string house_id, shelter_id;
    for (const auto& town : region.settlements()) {
        for (const auto& b : town.buildings) if (b.id.starts_with("creator_building_rural_house_") && Vector3Distance(b.position, house_at) < 2) house_id = b.id;
        for (const auto& a : town.assets) if (a.model_path.ends_with("transit/bus_stop.glb") && std::hypot(a.position.x - shelter_at.x, a.position.z - shelter_at.z) < 2) shelter_id = a.id;
    }
    check(!house_id.empty() && !shelter_id.empty(), "the house and the shelter stand by the street");

    // Linio 1 calls at the new shelter, and a bus gets there.
    game::vehicles::VehicleRegistry types;
    std::string error;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    game::vehicles::VehicleSystem vehicles(types);
    vehicles.reconcile(region);
    game::transit::BusLine line;
    check(line.build(region, vehicles, nullptr, 7), "the bus line builds");
    const game::transit::BusStop* ours = nullptr;
    for (const auto& s : line.stops()) if (s.asset == shelter_id) ours = &s;
    check(ours != nullptr, "Linio 1 calls at the builder's shelter");
    check(flat(graph.nearest(ours->kerb).point, ours->kerb) < 1 && std::abs((ours->kerb.x - far.x) * side.z - (ours->kerb.z - far.z) * side.x) < 1, "its kerb is on the new street");
    line.start(region, vehicles);
    std::vector<float> dwell(line.buses().size(), 0);
    bool arrived = false;
    float waited = 0;
    for (; waited < 2400 && !arrived; waited += .1F) {
        line.update(.1F, region, vehicles, {0, 0, 9000}, nullptr);
        for (std::size_t i = 0; i < line.buses().size(); ++i) {
            const auto& bus = line.buses()[i];
            if (bus.dwell > 0 && dwell[i] <= 0 && flat(ours->kerb, bus.position) < 30) arrived = true;
            dwell[i] = bus.dwell;
        }
    }
    std::cout << "a bus reached the builder's stop after " << waited << " s\n";
    check(arrived, "a bus calls at the new stop");
    line.stop(region, vehicles);

    // Island life: the house is a home, and its kerb is on the new street (where its cars park
    // and set off from).
    game::life::LifeSimulation life;
    life.build(region, nullptr);
    const game::life::Place* home = nullptr;
    for (const auto& p : life.places()) if (p.building_id == house_id) home = &p;
    check(home != nullptr, "island life has the builder's house");
    const auto kerb = life.roads().nearest(home->door);
    check(kerb.edge >= 0 && flat(kerb.point, graph.nearest(home->door).point) < .5F &&
          std::abs((kerb.point.x - far.x) * side.z - (kerb.point.z - far.z) * side.x) < 1, "the house's kerb is the new street");
    const auto drive = life.roads().route(home->door, {3, 0, -30});
    check(drive.complete && drive.points.size() > 2, "residents can drive from it to the capital");

    world::terrain::TerrainEdits::replace({});
    std::cout << "[PASS] Builder roads join the network: routes, Linio 1 and island life use them\n";
}
