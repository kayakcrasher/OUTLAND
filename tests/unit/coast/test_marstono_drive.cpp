// Marŝtono by road: a car, a pickup and a big rig driven from La Ringo's slip road over the bridge and
// down to the quay, and back again, by the game's own driving. On foot the bridge is open too.
#include <raylib.h>
#include <raymath.h>
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/insulo/Insulo.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

using namespace outland;
namespace I = world::insulo;
using Collision = world::physics::WorldCollision;

int main() {
    SetTraceLogLevel(LOG_WARNING);
    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    int failures = 0;
    const auto check = [&](bool ok, const std::string& what) { if (!ok) { ++failures; std::printf("FAILED: %s\n", what.c_str()); } };
    check(creator::CreatorMapIO::load(region, "maps/verda_world.map"), "the map");
    I::install(region);

    // The way there, a point every 2 m.
    const Vector2 out = I::outward();
    std::vector<Vector3> way(I::off.begin(), I::off.end());
    way.push_back(I::aisle[1]);
    way.insert(way.end(), I::approach.begin() + 1, I::approach.end());
    for (float s = I::bridge_from + 10; s < I::bridge_to; s += 20) way.push_back({out.x * s, I::deck, out.y * s});
    for (int i = 0; i <= 5; ++i) way.push_back(I::curve(static_cast<float>(i) / 5));
    for (int i = 1; i <= 24; ++i) way.push_back(I::descent(static_cast<float>(i) / 24));
    for (int i = 1; i < I::street_points; ++i) way.push_back(I::street(i));
    const Vector2 onto = I::at(I::harbour_angle, I::quay_face - 14);
    way.push_back({onto.x, I::quay, onto.y});
    std::vector<Vector3> line;
    for (std::size_t i = 0; i + 1 < way.size(); ++i)
        for (float s = 0, l = Vector3Distance(way[i], way[i + 1]); s < l; s += 2) line.push_back(Vector3Lerp(way[i], way[i + 1], s / l));

    for (float s = I::bridge_from + 2; s < I::bridge_to; s += 2)
        for (const float side : {-4.0F, 0.0F, 4.0F}) {
            const Vector3 p{out.x * s + out.y * side, I::deck + .2F, out.y * s - out.x * side};
            if (Collision::body_blocked(p, p.y, region, .45F)) { check(false, "on foot over the bridge, " + std::to_string(s)); break; }
        }

    std::string error;
    game::vehicles::VehicleRegistry catalog;
    check(catalog.load("assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    for (const bool back : {false, true}) {
        if (back) std::reverse(line.begin(), line.end());
        for (const char* id : {"hatchback", "truck", "semi"}) {
            game::vehicles::VehicleSystem cars(catalog);
            cars.set_training_structure(false);
            cars.bind_surface([&](Vector3 p, float from) { return Collision::rooftop(p, from, region); });   // (as the game does)
            const float yaw = std::atan2(line[8].x - line[0].x, line[8].z - line[0].z) * RAD2DEG;
            if (!cars.spawn(region, line[0], yaw, id)) { check(false, std::string("spawn ") + id); continue; }
            const std::string name = cars.last_spawned();
            const int index = cars.find(name);
            cars.place(region, name, line[4], yaw);
            check(cars.enter(region, index, line[4]), std::string("get in the ") + id);
            std::size_t at = 0;
            float still = 0, off = 0, t = 0;
            bool there = false;
            for (; t < 400 && !there && still < 4; t += 1.0F / 30) {
                const auto& car = cars.vehicles()[static_cast<std::size_t>(index)];
                const auto bearing = [&](Vector3 a, Vector3 b) { return std::remainder(std::atan2(b.x - a.x, b.z - a.z) * RAD2DEG - car.yaw, 360.0F); };
                const auto flat = [&](std::size_t i) { return std::hypot(line[i].x - car.position.x, line[i].z - car.position.z); };
                while (at + 1 < line.size() && flat(at) < 9) ++at;
                there = at + 1 >= line.size() && flat(at) < 9;
                const float bend = std::abs(bearing(line[at], line[std::min(at + 12, line.size() - 1)])), top = at + 14 >= line.size() || bend > 25 ? 4.0F : bend > 10 ? 8.0F : 16.0F;
                game::vehicles::VehicleInput input;
                input.steer = std::clamp(bearing(car.position, line[at]) / 25, -1.0F, 1.0F);
                input.throttle = car.speed < top ? .7F : 0;
                input.brake = car.speed > top + 2;
                cars.update(1.0F / 30, input, region, car.position);
                const auto& now = cars.vehicles()[static_cast<std::size_t>(index)];
                off = std::max(off, std::abs(now.position.y - line[at].y));
                still = now.speed < .3F ? still + 1.0F / 30 : 0;
            }
            const Vector3 p = cars.vehicles()[static_cast<std::size_t>(index)].position;
            std::printf("%s %s: %s in %.0f s, never more than %.1f m off the road's height\n", id, back ? "back to the ring" : "to the harbour",
                        there ? "there" : "stuck", t, off);
            check(there, std::string(id) + (back ? " back" : "") + " stuck at " + std::to_string(p.x) + ", " + std::to_string(p.y) + ", " + std::to_string(p.z));
            check(off < 2, std::string(id) + " off the road");
        }
    }
    std::printf(failures ? "%d failed\n" : "Marŝtono drive tests passed\n", failures);
    return failures != 0;
}
