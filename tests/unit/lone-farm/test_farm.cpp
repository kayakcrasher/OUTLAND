// The Lone Farm in the world: every piece on the ground and clear of the rest, the house and the
// stable walked through, and a truck driven in from the highway and out of the carport.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/lone_farm/Farm.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <iostream>
#include <set>
using namespace outland;
using Collision = world::physics::WorldCollision;
namespace farm = world::lone_farm;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) { if (!ok) {++failures; std::cerr << "FAIL: " << what << '\n';} }
}
int main() {
    world::physics::MeshCollisionLibrary::add_root(".");
    creator::CreatorAssetRegistry registry;
    farm::add(registry);
    for (const auto& m : farm::models) {
        const auto* piece = registry.find(std::string("lone_farm_") + m.file);
        const auto* mesh = world::physics::MeshCollisionLibrary::get(farm::path(m));
        check(piece && mesh, std::string(m.file) + ": in the builder, with its model");
        if (mesh) check(std::abs(mesh->max.x * 2 - m.size.x) < .02F && std::abs(mesh->max.y - m.size.y) < .02F && std::abs(mesh->max.z * 2 - m.size.z) < .02F, std::string(m.file) + ": its size as catalogued");
    }
    world::VerdaRegion region(true);
    if (!creator::CreatorMapIO::load(region, "maps/verda_world.map")) return 2;
    const int placed = farm::install(region);
    check(placed > 20 && farm::install(region) == 0, "the farm is put up, once: " + std::to_string(placed));
    float base = 0;
    std::set<std::string> kinds;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        if (!a.id.starts_with("lone_farm_placed_")) continue;
        kinds.insert(a.model_path);
        const float land = world::terrain::TerrainHeight::sample(a.position.x, a.position.z);
        check(a.position.y >= land - .01F && a.position.y < land + .15F, a.id + ": on the ground, " + std::to_string(a.position.y - land));
        if (a.model_path.ends_with("farmhouse.glb")) base = a.position.y;
    }
    check(kinds.size() == 10, "a house, a stable and the yard's pieces");
    // On foot: from the highway's side up the steps, through the house and out the back; the stable's aisle.
    const auto walk = [&](std::initializer_list<Vector2> way, const std::string& what) {
        Vector3 p = farm::yard(way.begin()->x, way.begin()->y);
        for (const Vector2 to : way) {
            const Vector3 goal = farm::yard(to.x, to.y);
            int step = 0;
            for (; step < 900 && std::hypot(goal.x - p.x, goal.z - p.z) > .1F; ++step) {
                const float d = std::hypot(goal.x - p.x, goal.z - p.z);
                p = Collision::resolve_body_movement(p, {p.x + (goal.x - p.x) / d * .05F, p.y, p.z + (goal.z - p.z) / d * .05F}, p.y, region, .35F);
                p.y = Collision::ground_height(p, p.y, region);
            }
            if (step >= 900) {check(false, what + ": blocked on the way to " + std::to_string(to.x) + ", " + std::to_string(to.y)); return p;}
        }
        return p;
    };
    const Vector3 inside = walk({{3.34F, -12}, {3.34F, -2}}, "into the house");
    check(std::abs(inside.y - base - .48F) < .06F, "standing on its floor");
    walk({{3.34F, -12}, {3.34F, 8}, {9.9F, 7}}, "through the house to the pump");
    const float t = 6 * DEG2RAD;   // (the stable's own axes, turned 6 degrees)
    walk({{19.4F - 14 * std::sin(t), 14.3F - 14 * std::cos(t)}, {19.4F + 13 * std::sin(t), 14.3F + 13 * std::cos(t)}}, "through the stable");
    // At the wheel: from the highway's edge up the track and into the carport.
    std::string error;
    game::vehicles::VehicleRegistry types;
    check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    {
        const float lane = -6.06F;   // (the farm's own truck stands in the other)
        game::vehicles::VehicleSystem cars(types);
        cars.reconcile(region);
        const Vector3 bay = farm::yard(-9.2F, -.45F);
        bool parked = false;
        for (const auto& v : cars.vehicles()) parked |= std::hypot(v.position.x - bay.x, v.position.z - bay.z) < .5F;
        check(parked, "the farm's truck in its bay");
        const Vector3 from = farm::yard(lane, -42);
        check(cars.spawn(region, from, farm::yaw, "truck"), "a truck at the end of the track");
        const auto id = cars.last_spawned();
        cars.place(region, id, from, farm::yaw);
        const int index = cars.find(id);
        check(index >= 0 && cars.enter(region, index, from), "at its wheel");
        const Vector3 stop = farm::yard(lane, -.45F);
        float left = 1e9F;
        for (int i = 0; i < 1200 && left > .5F; ++i) {
            cars.begin_frame();
            const auto& v = cars.vehicles()[static_cast<std::size_t>(index)];
            left = std::hypot(v.position.x - stop.x, v.position.z - stop.z);
            cars.update(1 / 60.0F, {v.speed < 5 ? .5F : 0.0F, 0}, region, v.position);
            if (cars.events().collision) {check(false, "the truck hits something " + std::to_string(left) + " m short of the carport"); break;}
        }
        check(left <= .5F, "a truck driven into the carport");
        for (auto& town : region.runtime_settlements()) std::erase_if(town.assets, [&](const auto& a) {return a.id == id;});
        Collision::invalidate_index();
    }
    if (failures) return 1;
    std::cout << "Lone Farm: " << placed << " pieces, walked and driven through\n";
    return 0;
}
