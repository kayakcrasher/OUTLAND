#include "outland/game/vehicles/Cabin.hpp"
#include "outland/characters/SeatFit.hpp"
#include "outland/game/autos/Autos.hpp"
#include <cstdio>
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/combat/WeaponSystem.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <raymath.h>
using namespace outland;
using namespace game::vehicles;
namespace autos = game::autos;
using namespace game::combat;
namespace fs = std::filesystem;
int main() {
    const std::string root = OUTLAND_SOURCE_DIR;
    VehicleRegistry registry;
    std::string error;
    assert(registry.load(root + "/assets/verda/vehicles/vehicle_manifest.tsv", error));
    // The sitting pose must win over standing bind bounds, even for a Z-up rig.
    float bind[]{0,0,0, 0,0,1.9F}, sitting[]{0,0,.30F, 0,0,1.74F};
    Mesh seatedMesh{}; seatedMesh.vertexCount=2; seatedMesh.vertices=bind; seatedMesh.animVertices=sitting;
    Model seatedModel{}; seatedModel.meshCount=1; seatedModel.meshes=&seatedMesh; seatedModel.transform=MatrixRotateX(-PI*.5F);
    for(const auto& d : registry.definitions()) {
        if(d.two_wheeled()) continue;
        const auto cab=cabin(d);
        assert(cab.roof>cab.floor && cab.roof<=d.height && cab.floor>=d.body_offset);
        for(float factor : {.9F, d.world_scale(), 1.3F}) {
            const Vector2 limits{cab.floor*factor+.015F, cab.roof*factor-.035F};
            float y=d.seat.y*factor-.82F, scale=1;
            characters::fit_seated_model(seatedModel,limits,y,scale);
            assert(scale>0 && scale<=1);
            assert(y+.30F*scale>=limits.x-.0001F && y+1.74F*scale<=limits.y+.0001F);
            assert(std::abs(scale-std::min(1.F,(limits.y-limits.x)/1.44F))<.0001F);
        }
    }
    const auto invalid = fs::temp_directory_path() / "outland_bad_vehicle.tsv";
    {
        std::ifstream in(root + "/assets/verda/vehicles/vehicle_manifest.tsv");
        std::string data((std::istreambuf_iterator<char>(in)), {});
        auto at = data.find("\t4.2\t");
        assert(at != std::string::npos);
        data.replace(at, 5, "\tnan\t");
        std::ofstream out(invalid);
        out << data;
    }
    assert(!registry.load(invalid.string(), error));
    fs::remove(invalid);
    const auto *def = registry.find("hatchback");
    assert(def && !def->wheel.empty() && def->length == 4.2F && !registry.find("missing"));
    const auto anchors = def->anchors();
    assert(anchors[0].x < 0 && anchors[1].x > 0 && anchors[0].z > anchors[2].z &&
           anchors[0].y == def->wheel_radius);
    // Normalization uses real CPU mesh bounds, without loading a GPU model.
    float vertices[]{-1, 0, -4, 1, 2, 4};
    Mesh mesh{};
    mesh.vertexCount = 2;
    mesh.vertices = vertices;
    Model model{};
    model.transform = MatrixIdentity();
    model.meshCount = 1;
    model.meshes = &mesh;
    assert(VehicleRegistry::normalize(model, 4.2F));
    auto bounds = GetModelBoundingBox(model);
    assert(std::abs(bounds.max.z - bounds.min.z - 4.2F) < .001F);
    assert(!VehicleRegistry::normalize(model, 0));
    auto region = world::VerdaRegion{};
    VehicleSystem cars(registry);
    assert(cars.reconcile(region));
    assert(cars.vehicles().size() == 1);
    assert(!cars.reconcile(region));
    auto *car = cars.asset(region, cars.vehicles()[0].id);
    assert(car && car->vehicle.marker == "vehicle_spawn_hatchback_capital");
    // Move onto the open flat capital pad, retaining the marker's authored home.
    car->position = {25, 0, 25};
    car->rotation_y = 0;
    cars.reconcile(region);
    assert(cars.nearest(region, {25, 0, 27}) == 0);
    assert(cars.nearest(region, {100, 0, 100}) == -1);
    // Not through a floor: a car on the deck below is out of reach (a parking garage's levels).
    assert(cars.nearest(region, {25, 3.2F, 27}) == -1);
    // A car on show at the lot is bought, not taken - unless the showroom is open (Battle Royale).
    car->vehicle.marker = "vehicle_spawn_hatchback_forsale_1";
    assert(cars.nearest(region, {25, 0, 27}) == -1);
    cars.set_showroom_open(true);
    assert(cars.nearest(region, {25, 0, 27}) == 0);
    cars.set_showroom_open(false);
    car->vehicle.marker = "vehicle_spawn_hatchback_capital";
    assert(!cars.enter(region, -1, {25, 0, 27}));
    assert(!cars.enter(region, 0, {100, 0, 100}));
    assert(cars.enter(region, 0, {25, 0, 27}));
    assert(!cars.enter(region, 0, {25, 0, 27}));
    assert(cars.events().started && cars.events().door);
    assert(std::abs(cars.seat(region).y - def->seat.y * def->world_scale()) < .001F);
    for (int i = 0; i < 50; ++i) {
        cars.begin_frame();
        cars.update(.02F, {1, 0}, region, {25, 0, 25});
    }
    assert(cars.driver()->speed > 4 && car->position.z > 27 &&
           std::abs(cars.driver()->wheel_angle) > 1);
    Vector3 exit{};
    assert(!cars.exit(region, exit));
    float speed = cars.driver()->speed;
    for (int i = 0; i < 10; ++i)
        cars.update(.02F, {0, 0, true}, region, car->position);
    assert(cars.driver()->speed < speed);
    for (int i = 0; i < 50; ++i)
        cars.update(.02F, {-1, .6F}, region, car->position);
    assert(cars.driver()->speed < 0 && cars.driver()->steering > 0 &&
           std::abs(cars.driver()->yaw) > .1F);
    for (int i = 0; i < 50; ++i)
        cars.update(.02F, {0, 0, true}, region, car->position);
    assert(std::abs(cars.driver()->speed) < .01F);
    assert(cars.exit(region, exit));
    {   // A game saved at the wheel: the player stands beside the car, not in it; anywhere else stays put.
        Vector3 feet = car->position, away{car->position.x + 9, car->position.y, car->position.z};
        assert(cars.step_clear(region, feet) && Vector3Distance(feet, exit) < .01F);
        assert(!cars.step_clear(region, feet) && !cars.step_clear(region, away) && away.x == car->position.x + 9);
    }
    assert(!cars.driver());
    assert(!world::physics::WorldCollision::blocked(exit, region, .45F));
    cars.update(.02F, {}, region, {1500, 0, 1500});
    assert(cars.vehicles()[0].sleeping);
    // Reach is measured to the car body: standing at the bumper 1.5 m away is close enough.
    car->position = {25, 0, 25};
    car->rotation_y = 0;
    cars.reconcile(region);
    assert(cars.nearest(region, {25, 0, 25 + def->length * .5F + 1.5F}) == 0);
    assert(cars.nearest(region, {25, 0, 25 + def->length * .5F + 3}) == -1);
    // A car placed overlapping something (a post landed on its spawn) can still drive out.
    {
        world::WorldAsset post;
        post.id = "test_post"; post.model_path = "assets/missing_post.glb"; post.collision = true;
        post.position = {25, 0, 25.3F}; post.size = {.6F, 3, .6F};
        region.runtime_settlements().front().assets.push_back(post);
        assert(cars.enter(region, 0, {23.5F, 0, 25}));
        assert(world::physics::WorldCollision::blocked(car->position, region, .2F, car->id));
        const float start = car->position.z;
        for (int i = 0; i < 60; ++i) cars.update(.02F, {-1, 0}, region, car->position);
        assert(car->position.z < start - 1);
        for (int i = 0; i < 60; ++i) cars.update(.02F, {0, 0, true}, region, car->position);
        assert(cars.exit(region, exit));
        assert(car->vehicle.health == 100); // escaping is not a crash
        auto& assets = region.runtime_settlements().front().assets;
        assets.erase(std::remove_if(assets.begin(), assets.end(), [](const auto& a) { return a.id == "test_post"; }), assets.end());
    }
    // Battle-royale handling: the handbrake throws the tail out (sideways slip), boost pulls
    // harder, and a crash costs body health in proportion to the impact.
    {
        const auto run = [&](bool boost, bool handbrake) {
            cars.leave_session();
            car->position = {25, 0, 25}; car->rotation_y = 0; car->vehicle.health = 100;
            cars.reconcile(region);
            assert(cars.enter(region, 0, {25, 0, 27}));
            for (int i = 0; i < 100; ++i) cars.update(.02F, {1, 0, false, false, false, boost}, region, car->position);
            const float speed = cars.driver()->speed;
            float slip = 0;
            for (int i = 0; i < 20; ++i) {
                cars.update(.02F, {0, 1, handbrake}, region, car->position);
                slip = std::max(slip, std::abs(cars.driver()->slip));
            }
            return std::pair{speed, slip};
        };
        const auto plain = run(false, false), boosted = run(true, false), drift = run(false, true);
        std::fprintf(stderr, "handling: plain %.2f/%.2f boosted %.2f drift %.2f/%.2f\n", plain.first, plain.second, boosted.first, drift.first, drift.second);
        assert(boosted.first > plain.first * 1.2F);
        assert(drift.second > plain.second * 2 && drift.second > 1);
        cars.leave_session();
        world::WorldAsset wall;
        wall.id = "test_wall"; wall.model_path = "assets/missing_wall.glb"; wall.collision = true;
        wall.position = {25, 0, 45}; wall.size = {8, 3, 1};
        region.runtime_settlements().front().assets.push_back(wall);
        car->position = {25, 0, 25}; car->rotation_y = 0; car->vehicle.health = 100;
        cars.reconcile(region);
        assert(cars.enter(region, 0, {25, 0, 27}));
        for (int i = 0; i < 200 && car->vehicle.health == 100; ++i) cars.update(.02F, {1, 0}, region, car->position);
        assert(car->vehicle.health < 100 && cars.driver()->speed <= 0 && car->position.z < 45);
        cars.leave_session();
        // A parking bump (well under 25 km/h) costs nothing, and the car is not left pinned.
        car->position = {25, 0, 40}; car->rotation_y = 0; car->vehicle.health = 100;
        cars.reconcile(region);
        assert(cars.enter(region, 0, {25, 0, 42}));
        for (int i = 0; i < 60; ++i) cars.update(.02F, {.5F, 0}, region, car->position);
        assert(car->vehicle.health == 100 && car->position.z < 45);
        for (int i = 0; i < 60; ++i) cars.update(.02F, {-1, 0}, region, car->position);
        assert(car->position.z < 39.5F); // backs straight off the wall
        cars.leave_session();
        auto& assets = region.runtime_settlements().front().assets;
        assets.erase(std::remove_if(assets.begin(), assets.end(), [](const auto& a) { return a.id == "test_wall"; }), assets.end());
        car->vehicle.health = 100;
        // Light street furniture (a picket fence) is brushed aside, not crashed into.
        world::WorldAsset fence;
        fence.id = "test_fence"; fence.model_path = "assets/verda/urban/Walls & Fences/white_picket_fence/white_picket_fence_closed_left.glb";
        fence.collision = true; fence.position = {25, 0, 35}; fence.size = {2.4F, 1.37F, .26F};
        assets.push_back(fence);
        assert(world::physics::WorldCollision::light_prop(fence));
        car->position = {25, 0, 25}; car->rotation_y = 0;
        cars.reconcile(region);
        assert(cars.enter(region, 0, {25, 0, 27}));
        for (int i = 0; i < 150; ++i) cars.update(.02F, {1, 0}, region, car->position);
        assert(car->position.z > 40 && car->vehicle.health == 100);
        cars.leave_session();
        assets.erase(std::remove_if(assets.begin(), assets.end(), [](const auto& a) { return a.id == "test_fence"; }), assets.end());
    }
    // Body blocks bullets; logical side glass allows a continued shot into the driver.
    car->position = {25, 0, 25};
    car->rotation_y = 0;
    cars.reconcile(region);
    assert(cars.enter(region, 0, {25, 0, 27}));
    auto hit = cars.trace(region, {22, .6F, 25}, {28, .6F, 25});
    assert(hit.kind == HitKind::Vehicle && hit.penetration == 0 &&
           hit.zone == static_cast<int>(VehicleZone::Body));
    hit = cars.trace(region, {22, 1.1F, 25.1F}, {28, 1.1F, 25.1F});
    assert(hit.kind == HitKind::VehicleWindow && hit.penetration > .5F);
    auto second = cars.trace(region, Vector3Add(hit.position, {.04F, 0, 0}), {28, 1.1F, 25.1F});
    assert(second.kind == HitKind::VehicleOccupant);
    float occupant_damage = 0;
    cars.bind_occupant_damage([&](float amount) { occupant_damage += amount; });
    CombatWorld combat(region);
    combat.bind_vehicles(
        [&](Vector3 a, Vector3 b, bool occupants) { return cars.trace(region, a, b, occupants); },
        [&](const BulletHit &h, float amount) { cars.damage(region, h, amount); });
    WeaponSystem weapons;
    weapons.reset(true);
    weapons.update(.02F, {.fire = true}, {{22, 1.1F, 25.1F}, {1, 0, 0}}, combat);
    assert(occupant_damage > 0 && occupant_damage < weapons.weapon().damage);
    assert(!combat.trace_segment({22, 1.1F, 25.1F}, {28, 1.1F, 25.1F}, false, false, false).hit());
    auto engine = cars.trace(region, {25, .7F, 29}, {25, .7F, 26});
    assert(engine.zone == static_cast<int>(VehicleZone::Engine));
    cars.damage(region, engine, 20);
    // Rounds mostly pass through the bodywork: 20 damage takes 7% of a 100-health hatchback.
    assert(car->vehicle.engine == 70 && std::abs(car->vehicle.health - 93) < .01F);
    auto tire = cars.trace(region, {23, .2F, 25 + def->front_z}, {25, .2F, 25 + def->front_z});
    assert(tire.zone == static_cast<int>(VehicleZone::Tire0));
    cars.damage(region, tire, 100);
    assert(car->vehicle.tires[0] == 0);
    cars.bind_fuel([](const std::string &, float) { return .1F; });
    cars.update(.02F, {1, 0}, region, car->position);
    assert(car->vehicle.fuel < 1);
    car->vehicle.fuel = 0;
    for (int i = 0; i < 20; ++i)
        cars.update(.02F, {1, 0}, region, car->position);
    assert(cars.driver()->speed == 0);
    cars.damage(region, engine, 1000);
    assert(car->vehicle.destroyed && car->vehicle.engine == 0);
    cars.leave_session();
    assert(!cars.enter(region, 0, car->position));
    // Companion runtime saves are transactional and stale authored anchors cannot be overridden.
    const auto dir = fs::temp_directory_path() / "outland_vehicle_runtime_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    const auto state = (dir / "map.vehicles").string();
    car->position.x = 33;
    assert(cars.save_state(region, state, error));
    car->position.x = 25;
    car->vehicle.health = 100;
    assert(cars.load_state(region, state, error));
    assert(car->position.x == 33 && car->vehicle.destroyed);
    car->vehicle.home.x += 1;
    for (auto &site : region.runtime_settlements())
        for (auto &marker : site.gameplay_markers)
            if (marker.id == car->vehicle.marker)
                marker.position.x = car->vehicle.home.x;
    car->position.x = 44;
    assert(cars.load_state(region, state, error));
    assert(car->position.x == 44);
    // A wreck is towed home and repaired once the player has been far away for a while.
    {
        const Vector3 parked = car->position;
        car->vehicle.destroyed = true;
        car->vehicle.health = car->vehicle.engine = 0;
        const Vector3 far{car->position.x + 600, 0, car->position.z};
        for (int i = 0; i < 850; ++i) cars.update(.1F, {}, region, far); // 85 s
        assert(car->vehicle.destroyed);
        for (int i = 0; i < 60; ++i) cars.update(.1F, {}, region, far);
        assert(!car->vehicle.destroyed && car->vehicle.health == 100 && car->vehicle.engine == 100);
        assert(car->position.x == car->vehicle.home.x && car->position.z == car->vehicle.home.z);
        // Not while the player stands by it.
        car->vehicle.destroyed = true;
        for (int i = 0; i < 1200; ++i) cars.update(.1F, {}, region, car->position);
        assert(car->vehicle.destroyed);
        car->vehicle.destroyed = false;
        car->vehicle.health = car->vehicle.engine = 100;
        car->position = parked;
    }
    {
        std::ofstream out(dir / "bad");
        out << "OUTLAND_VEHICLES 1\nVEHICLE truncated\n";
    }
    assert(!cars.load_state(region, (dir / "bad").string(), error));
    assert(car->position.x == 44);
    assert(cars.blocked(region, {2700, -40, 0}, 0, *def, 1));
    assert(cars.blocked(region, {0, 0, 0}, 0, *def, 1));
    // Deleting a marker-derived car disables its source instead of respawning it.
    const auto id = car->id;
#ifdef OUTLAND_DEV_TOOLS
    assert(region.delete_world_asset(id));
#else
    for (auto &site : region.runtime_settlements())
        for (auto &marker : site.gameplay_markers)
            marker.enabled = false;
    for (auto &site : region.runtime_settlements())
        std::erase_if(site.assets, [&](const auto &a) { return a.id == id; });
#endif
    cars.reconcile(region);
    assert(cars.vehicles().empty());
    assert(!cars.reconcile(region));
    assert(cars.spawn(region, {25, 0, 25}, 0));
    assert(cars.vehicles().size() == 1);
    assert(cars.asset(region, cars.vehicles()[0].id)->vehicle.marker.empty());
    // A car bought at the lot carries "owned_<id>" (and a scene's getaway "getaway_<id>"): no map
    // marker has that name, and reconciling the map's markers must not take the car away.
    {
        assert(cars.spawn(region, {40, 0, 25}, 0));
        const std::string bought = cars.last_spawned();
        cars.asset(region, bought)->vehicle.marker = "owned_" + bought;
        cars.reconcile(region);
        cars.reconcile(region);
        assert(cars.asset(region, bought) && cars.vehicles().size() == 2);
        // Another car can't be delivered on top of it; a clear spot beside it is fine.
        assert(!cars.fits(region, cars.asset(region, bought)->position, 0, "hatchback"));
        assert(!cars.fits(region, Vector3Add(cars.asset(region, bought)->position, {1.2F, 0, 1}), 0, "hatchback"));
        assert(cars.fits(region, Vector3Add(cars.asset(region, bought)->position, {6, 0, 0}), 0, "hatchback"));
        assert(cars.remove(region, bought) && cars.vehicles().size() == 1);
    }
#ifdef OUTLAND_DEV_TOOLS
    const auto map = (dir / "world.map").string();
    auto *placed = cars.asset(region, cars.vehicles()[0].id);
    placed->vehicle.health = 62;
    placed->vehicle.tires[2] = 33;
    assert(creator::CreatorMapIO::save(region, map));
    world::VerdaRegion restored;
    assert(creator::CreatorMapIO::load(restored, map));
    VehicleSystem saved(registry);
    saved.reconcile(restored);
    assert(saved.vehicles().size() == 1);
    const auto *roundtrip = saved.asset(restored, saved.vehicles()[0].id);
    assert(roundtrip->vehicle.health == 62 && roundtrip->vehicle.tires[2] == 33 &&
           roundtrip->vehicle.definition == "hatchback");
#endif
    // Battle Royale uses healthy vehicles without changing Explore/Creator placement or damage.
    auto* persistent=cars.asset(region,cars.vehicles()[0].id);
    persistent->vehicle.health=42;persistent->vehicle.engine=31;persistent->vehicle.tires[0]=20;
    persistent->vehicle.destroyed=true;persistent->position.x+=5;
    cars.reconcile(region);
    const auto checkpoint=cars.checkpoint(region);
    const auto vehicle_id=persistent->id;
    const auto position=persistent->position;
    cars.reset_match_fleet(region);
    const auto* match_car=cars.asset(region,vehicle_id);
    assert(match_car->vehicle.health==100 && match_car->vehicle.engine==100 && !match_car->vehicle.destroyed);
    assert(match_car->vehicle.tires[0]==100);
    cars.restore_checkpoint(region,checkpoint);
    const auto* original=cars.asset(region,vehicle_id);
    assert(original->vehicle.health==42 && original->vehicle.engine==31 && original->vehicle.destroyed);
    assert(original->vehicle.tires[0]==20 && original->position.x==position.x);
    assert(cars.vehicles()[0].position.x==position.x && !cars.driver());
    // A heavy rig into a parked car shoves it out of the way (and barely slows); armour plating
    // takes most of a round's damage.
    {
        world::VerdaRegion yard;
        for (auto &site : yard.runtime_settlements()) site.gameplay_markers.clear();
        VehicleSystem traffic(registry);
        traffic.reconcile(yard);
        assert(traffic.spawn(yard, {30, 0, 38}, 0, "hatchback"));
        const auto parked = traffic.last_spawned();
        assert(traffic.spawn(yard, {30, 0, 22}, 0, "semi"));
        const auto rig = traffic.last_spawned();
        const float start = traffic.asset(yard, parked)->position.z;
        traffic.set_autopilot(rig, {1, 0});
        float rig_speed = 0;
        for (int i = 0; i < 250; ++i) {
            traffic.update(.02F, {}, yard, {30, 0, 30});
            rig_speed = std::max(rig_speed, std::abs(traffic.vehicles()[static_cast<std::size_t>(traffic.find(rig))].speed));
        }
        const float moved = traffic.asset(yard, parked)->position.z - start;
        std::cout << "  the rig shoved the car " << moved << " m\n";
        assert(moved > 1.5F && rig_speed > 3);
        auto *armoured = traffic.asset(yard, rig);
        game::autos::Mods plated;
        plated.plating = 2;
        game::autos::apply(plated, armoured->vehicle);
        const float before = armoured->vehicle.health;
        BulletHit round;
        round.kind = HitKind::Vehicle;
        round.target = traffic.find(rig);
        round.zone = static_cast<int>(VehicleZone::Body);
        traffic.damage(yard, round, 100);
        const float plated_loss = before - armoured->vehicle.health;
        armoured->vehicle.health = before;
        game::autos::apply(game::autos::Mods{}, armoured->vehicle);
        traffic.damage(yard, round, 100);
        assert(plated_loss > 0 && plated_loss < (before - armoured->vehicle.health) * .3F);
        // Pulled over: a held car brakes to a stop whatever its driver wants, and drives on when let go.
        traffic.hold(rig, true);
        for (int i = 0; i < 300; ++i) traffic.update(.02F, {}, yard, {30, 0, 30});
        assert(traffic.held(rig) && std::abs(traffic.vehicles()[static_cast<std::size_t>(traffic.find(rig))].speed) < .5F);
        traffic.hold(rig, false);
        // A no-entry rule refuses a move like a wall.
        const auto& runtime = traffic.vehicles()[static_cast<std::size_t>(traffic.find(rig))];
        const float line = runtime.position.z + 3;
        traffic.bind_barrier([&](std::string_view id, Vector3 from, Vector3 to, float) { return id == rig && to.z > line && from.z <= line; });
        for (int i = 0; i < 300; ++i) traffic.update(.02F, {}, yard, {30, 0, 30});
        assert(runtime.position.z <= line + .01F);
        traffic.bind_barrier({});
        std::cout << "  held and barred\n";
    }
    world::VerdaRegion bounded;
    for (auto &site : bounded.runtime_settlements())
        site.gameplay_markers.clear();
    for (int i = 0; i < static_cast<int>(VehicleSystem::max_vehicles) + 16; ++i)
        bounded.runtime_settlements().front().gameplay_markers.push_back(
            {"vehicle_spawn_hatchback_" + std::to_string(i),
             world::GameplayMarkerType::VehicleSpawn,
             {25.0F + i * 5, 0, 25},
             {3, 1.8F, 5},
             0,
             true});
    VehicleSystem fleet(registry);
    fleet.reconcile(bounded);
    assert(fleet.vehicles().size() == VehicleSystem::max_vehicles);
    assert(!fleet.spawn(bounded, {25, 0, 25}, 0));
    assert(!fleet.reconcile(bounded));
    // Slopes are gravity and grip, not walls; a sheer step still stops a car. A made-up ground
    // (bind_surface) far out on the empty pad: flat, a 10 degree climb, a 40 degree bank, a wall.
    {
        auto hills = world::VerdaRegion{};
        VehicleSystem rides(registry);
        assert(rides.spawn(hills, {0, 0, 0}, 0));
        const std::string id = rides.last_spawned();
        const int index = rides.find(id);
        auto *ride = rides.asset(hills, id);
        float grade = 0, wall_at = 1e9F;
        rides.bind_surface([&](Vector3 p, float) {
            const float rise = p.z > 0 ? p.z * std::tan(grade * DEG2RAD) : 0;
            return rise + (p.z > wall_at ? 1.2F : 0);
        });
        const auto drive = [&](Vector3 at, float yaw, float throttle, float seconds) {
            at.y = rides.ground(at, 0);
            assert(rides.place(hills, id, at, yaw));
            Vector3 feet = ride->position;
            if (!rides.driver()) assert(rides.enter(hills, index, feet));
            for (int f = 0; f < static_cast<int>(seconds * 60); ++f) rides.update(1 / 60.0F, {throttle, 0}, hills, feet);
            const float moved = ride->position.z - at.z;
            Vector3 out;
            rides.exit(hills, out, true);
            return moved;
        };
        const float flat = drive({1500, 0, -200}, 0, 1, 4);
        grade = 10;
        const float climb = drive({1500, 0, 5}, 0, 1, 4);
        assert(climb > 15 && climb < flat);                      // up a 10 degree hill: slower, but up it
        assert(std::abs(drive({1500, 0, 30}, 0, 0, 3)) < .2F);   // stopped on it, the brakes hold
        grade = 40;                                              // past what a hatchback climbs (28)
        assert(drive({1500, 0, 20}, 0, 1, 3) < 0);               // the wheels spin: it slides back down
        assert(drive({1500, 0, 20}, 180, .3F, 2) < -3);          // and drives down it freely
        grade = 0; wall_at = -150;                               // a 1.2 m wall across the flat
        const float stopped = drive({1500, 0, -175}, 0, 1, 4);
        assert(stopped < 25 - def->length * .5F + .5F);          // its bumper meets the wall
        wall_at = 1e9F;
        // A lamp post half a metre off the car's centre line - between the bumper's sample points.
        // The car meets it with its bumper, not its back seat, and can back away from it.
        {
            world::WorldAsset post;
            post.id = "test_post";
            post.model_path = "assets/verda/urban/Traffic lights/street_light.glb";
            post.position = {1500.5F, 0, -280};
            post.size = {1.2F, 6, 3};
            hills.runtime_settlements().front().assets.push_back(post);
            ride = rides.asset(hills, id);   // (the assets may have moved)
            world::physics::WorldCollision::invalidate_index();
            // The model is drawn centred on its bounds, arm and all: the post itself stands 0.68 m
            // toward -x, under the lamp's base, not at the asset's position out under the arm.
            world::physics::MeshCollisionLibrary::add_root(root);
            assert(world::physics::WorldCollision::vehicle_footprint_blocked({1499.2F, 0, -280}, 0, .8F, 2.2F, hills));
            assert(!world::physics::WorldCollision::vehicle_footprint_blocked({1501.4F, 0, -280}, 0, 1, 2.2F, hills));
            assert(!world::physics::WorldCollision::vehicle_blocked({1500.7F, 0, -280}, hills, .2F));
            assert(world::physics::WorldCollision::vehicle_blocked({1500.1F, 0, -280}, hills, .2F));
            const float met = drive({1499.6F, 0, -300}, 0, 1, 4);
            assert(met < 20 - def->length * .5F + .2F);
            const float backed = drive({1499.6F, 0, -300 + met}, 0, -1, 2);
            assert(backed < -2);
            // Swinging the tail past it - the post alongside, between the side's sample points - the
            // body stops at the post instead of closing round it, and the car can still drive on.
            const Vector3 beside{1499.82F - def->width * .5F - .5F, 0, -280.6F};
            assert(rides.place(hills, id, beside, 0));
            Vector3 feet = ride->position;
            assert(rides.enter(hills, index, feet));
            int inside = 0;
            for (int f = 0; f < 240; ++f) {
                rides.update(1 / 60.0F, {f < 120 ? -.6F : .8F, 1}, hills, feet);
                const float a = ride->rotation_y * DEG2RAD, dx = 1499.82F - ride->position.x, dz = -280 - ride->position.z;
                const float lx = dx * std::cos(a) - dz * std::sin(a), lz = dx * std::sin(a) + dz * std::cos(a);
                if (std::abs(lx) < def->width * .5F * (ride->size.x / def->width) && std::abs(lz) < def->length * .5F * (ride->size.x / def->width)) ++inside;
            }
            std::cout << "  post: met " << met << " backed " << backed << " inside " << inside << "\n";
            assert(inside == 0);
            Vector3 out;
            rides.exit(hills, out, true);
            hills.runtime_settlements().front().assets.pop_back();
            ride = rides.asset(hills, id);
            world::physics::WorldCollision::invalidate_index();
        }
        assert(VehicleSystem::offroad_pace(*registry.find("sxs"), 1) == 1 && VehicleSystem::offroad_pace(*def, 1) < .9F &&
               VehicleSystem::offroad_pace(*def, 1.6F) > VehicleSystem::offroad_pace(*def, 1));   // built for the rough, or bigger tyres
    }
    {   // Parked on a hill and bumped, it slides to a stop: it doesn't roll away to the bottom.
        auto hill = world::VerdaRegion{};
        VehicleSystem parked(registry);
        assert(parked.reconcile(hill));
        const std::string id = parked.vehicles()[0].id;
        parked.bind_surface([](Vector3 p, float) { return 100 - (p.z + 300) * .13F; });   // about 7 degrees
        assert(parked.place(hill, id, {1500, 100, -300}, 0));
        const auto *bumped = parked.asset(hill, id);
        parked.set_autopilot(id, {1, 0});
        for (int f = 0; f < 600 && parked.vehicles()[0].speed < 3; ++f) parked.update(1 / 60.0F, {}, hill, bumped->position);
        assert(parked.vehicles()[0].speed >= 3);
        parked.clear_autopilot(id);
        const float from = bumped->position.z;
        for (int f = 0; f < 60 * 30; ++f) parked.update(1 / 60.0F, {}, hill, bumped->position);
        std::cout << "  bumped on a hill: slid " << bumped->position.z - from << " m\n";
        assert(bumped->position.z - from < 12 && std::abs(parked.vehicles()[0].speed) < .1F);
        // Wrecked, nobody gets in; seen to and put back at the house (the first mission's second try), they do.
        auto *wreck = parked.asset(hill, id);
        wreck->vehicle.health = wreck->vehicle.engine = 0;
        wreck->vehicle.destroyed = true;
        assert(!parked.enter(hill, 0, Vector3Add(wreck->position, {2, 0, 0})));
        autos::repair(wreck->vehicle);
        assert(parked.place(hill, id, {1500, 100, -300}, 0) && parked.enter(hill, 0, Vector3Add(wreck->position, {2, 0, 0})));
    }
    fs::remove_all(dir);
    std::cout << "[PASS] Vehicle definitions, scale, anchors, marker reconciliation, driving, "
                 "exit, sleep, cover, glass penetration, damage, fuel hook and persistence\n";
}
