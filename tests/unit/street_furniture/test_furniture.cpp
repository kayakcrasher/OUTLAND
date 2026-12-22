#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/build/PlayerBuilds.hpp"
#include "outland/game/culture/Signage.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/transit/BusLine.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/sky/DayNight.hpp"
#include "outland/world/street_furniture/Furniture.hpp"
#ifdef OUTLAND_QUAY
#include "outland/world/quay/Approach.hpp"
#endif
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>

using namespace outland;
using namespace world;
namespace sf = street_furniture;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) { if (!ok) {std::fprintf(stderr, "FAILED: %s\n", what.c_str()); ++failures;} }
Vector2 ahead(const WorldAsset& a) { const float y = a.rotation_y * DEG2RAD; return {std::cos(y), -std::sin(y)}; }
// The nearest road's edge, and the way to it.
float road_from(const VerdaRegion& region, float px, float pz, Vector2* way = nullptr) {
    float best = 1e9F;
    for (const auto& town : region.settlements()) for (const auto& r : town.roads) {
        const float dx = r.end.x - r.start.x, dz = r.end.z - r.start.z, l2 = dx * dx + dz * dz;
        const float t = l2 < 1e-6F ? 0 : std::clamp(((px - r.start.x) * dx + (pz - r.start.z) * dz) / l2, 0.0F, 1.0F);
        const float x = r.start.x + dx * t - px, z = r.start.z + dz * t - pz, d = std::hypot(x, z);
        if (d - r.width * .5F >= best) continue;
        best = d - r.width * .5F;
        if (way && d > .01F) *way = {x / d, z / d};
    }
    return best;
}
// Two footprints, each a turned rectangle, sharing ground (trees: the trunk; lamps: the post).
bool overlap(const WorldAsset& a, const WorldAsset& b) {
    const auto half = [](const WorldAsset& w) { return w.type == AssetType::Tree ? Vector2{.3F, .3F} : sf::lamp(w.model_path) ? Vector2{.35F, .35F} : Vector2{w.size.x * .5F, w.size.z * .5F}; };
    const Vector2 ha = half(a), hb = half(b), ua = ahead(a), ub = ahead(b), va{-ua.y, ua.x}, vb{-ub.y, ub.x};
    const float x = b.position.x - a.position.x - (sf::lamp(b.model_path) ? ub.x * .677F : 0), z = b.position.z - a.position.z - (sf::lamp(b.model_path) ? ub.y * .677F : 0);
    for (const Vector2 n : {ua, va, ub, vb}) {
        const auto along = [&](Vector2 v) { return std::abs(n.x * v.x + n.y * v.y); };
        if (std::abs(n.x * x + n.y * z) >= ha.x * along(ua) + ha.y * along(va) + hb.x * along(ub) + hb.y * along(vb)) return false;
    }
    return true;
}
std::set<std::string> stops(VerdaRegion& region, const game::vehicles::VehicleRegistry& types) {
    game::vehicles::VehicleSystem vehicles(types);
    vehicles.reconcile(region);
    game::transit::BusLine line;
    check(line.build(region, vehicles, nullptr, 7), "Linio 1 runs");
    std::set<std::string> out;
    for (const auto& s : line.stops()) out.insert(s.asset);
    return out;
}
int stop_signs(const VerdaRegion& region) {
    int n = 0;
    for (const auto& s : game::culture::build_signage(region, game::life::build_island(region, nullptr)).signs) n += s.kind == game::culture::SignKind::BusStop;
    return n;
}
}

int main() {
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, "maps/verda_world.map"), "the world loads");
#ifdef OUTLAND_QUAY
    quay::install(region);
#endif
    game::vehicles::VehicleRegistry types;
    std::string error;
    check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), error);

    std::map<std::string, WorldAsset> before;
    int lamps = 0, shelters = 0, signs = 0;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        const auto& p = a.model_path;
        const bool lamp = p.find("street_light") != std::string::npos || p.find("lamppost") != std::string::npos;
        const bool sign = p.find("transit/bus_stop_sign") != std::string::npos;
        if (!lamp && !sign && !sf::shelter(p)) continue;
        ++(lamp ? lamps : sign ? signs : shelters);
        check(before.emplace(a.id, a).second, "one of " + a.id);
    }
    const auto stops_before = stops(region, types);
    const auto lights_before = sky::collect_lights(region).size();
    const int boards_before = stop_signs(region);

    const auto swapped = sf::install(region);
    std::printf("%d lamps, %d shelters, %d signs; %zu stops on the line\n", swapped.lamps, swapped.shelters, swapped.signs, stops_before.size());
    check(swapped.lamps == lamps && swapped.shelters == shelters && swapped.signs == signs, "every one swapped");
    check(lamps >= 917 && shelters == 21 && signs == 7, "the world's lamps and stops are there");
    check(stops(region, types) == stops_before && stops_before.size() == 7, "Linio 1 keeps its stops, and gains none");
    check(sky::collect_lights(region).size() == lights_before, "every lamp still lights the street");
    check(stop_signs(region) == boards_before, "the stops keep their name boards");

    int port = 0;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        for (const char* old : {"street_light", "lamppost", "transit/bus_stop", "busstop_clean_bench"})
            check(a.model_path.find(old) == std::string::npos, "old model left: " + a.id);
        if (!a.model_path.starts_with("assets/street-furniture/")) continue;
        const auto found = before.find(a.id);
        if (found == before.end()) {check(false, "keeps its id: " + a.id); continue;}
        const auto& was = found->second;
        port += a.model_path.ends_with("-port.glb");
        const auto* mesh = physics::MeshCollisionLibrary::get(a.model_path);
        check(mesh, "loads: " + a.model_path);
        if (mesh) check(std::abs(mesh->max.x - mesh->min.x - a.size.x) < .02F && std::abs(mesh->max.y - mesh->min.y - a.size.y) < .02F &&
                        std::abs(mesh->max.z - mesh->min.z - a.size.z) < .02F, "its size: " + a.model_path);
        const Vector2 front = ahead(a);
        if (sf::lamp(a.model_path)) {
            if (was.model_path.find("street_light") != std::string::npos)
                check(Vector3Distance(a.position, was.position) < .001F && a.rotation_y == was.rotation_y, "a street light stays put: " + a.id);
            else check(std::hypot(a.position.x - front.x * .677F - was.position.x, a.position.z - front.y * .677F - was.position.z) < .01F, "a post stands where it stood: " + a.id);
            continue;
        }
        if (!sf::shelter(a.model_path)) {check(Vector3Distance(a.position, was.position) < .001F, "a sign stays put: " + a.id); continue;}
        if (Vector3Distance(a.position, was.position) > .6F) std::printf("%s moved %.2f m\n", a.id.c_str(), Vector3Distance(a.position, was.position));
        check(Vector3Distance(a.position, was.position) < 3.2F, "a shelter stays by its stop: " + a.id);
        // Open to the road, clear of it, and with nothing standing in it.
        Vector2 way{};
        road_from(region, a.position.x, a.position.z, &way);
        check(front.x * way.x + front.y * way.y > .99F, "faces its road: " + a.id);
        for (const float u : {-.5F, .5F}) for (const float v : {-.5F, .5F})
            check(road_from(region, a.position.x + front.x * u * a.size.x - front.y * v * a.size.z, a.position.z + front.y * u * a.size.x + front.x * v * a.size.z) > .3F, "off the road: " + a.id);
        for (const auto& other_town : region.settlements()) for (const auto& o : other_town.assets) {
            if (&o == &a || !o.collision || !o.vehicle.definition.empty() || o.size.y < .5F) continue;
            if (o.size.x * o.size.z < 12) {check(!overlap(a, o), o.id + " stands in " + a.id); continue;}
            // A building: its walls, not its awnings.
            const auto* walls = physics::MeshCollisionLibrary::get(o.model_path);
            if (!walls || std::hypot(o.position.x - a.position.x, o.position.z - a.position.z) > o.size.x + o.size.z) continue;
            const Vector2 u = ahead(o);
            for (const float deep : {-.5F, .5F}) for (const float wide : {-.5F, -.25F, 0.0F, .25F, .5F}) for (const float up : {.6F, 1.5F, 2.4F}) {
                const float x = a.position.x + front.x * deep * a.size.x - front.y * wide * a.size.z - o.position.x;
                const float z = a.position.z + front.y * deep * a.size.x + front.x * wide * a.size.z - o.position.z;
                check(!walls->sphere_blocked({x * u.x + z * u.y, walls->min.y + up + a.position.y - o.position.y, -x * u.y + z * u.x}, .01F), a.id + " is in the wall of " + o.id);
            }
        }
    }
    check(port > 100, "the harbour towns have the port set");

    // A car meets the post, and drives under the arm.
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        if (!sf::lamp(a.model_path) || a.id != "creator_urban_traffic_lights_street_light_kit1") continue;
        const Vector2 arm = ahead(a);
        const auto hit = [&](float out) { return physics::WorldCollision::vehicle_blocked({a.position.x + arm.x * out, a.position.y, a.position.z + arm.y * out}, region, .3F); };
        check(hit(-.677F), "the post stops a car");
        check(!hit(.9F), "the arm does not");
    }

    const auto again = sf::install(region);
    check(again.lamps + again.shelters + again.signs == 0, "a second pass finds nothing");

    // What the player builds is of the same kind, and faces the street.
    using game::build::PlayerBuilds; using game::build::Piece; using game::build::Placed;
    PlayerBuilds builds;
    Placed street;
    street.piece = Piece::Road; street.position = {600, 0, 420}; street.end = {660, 0, 420};
    builds.add(street);
    Placed stop; stop.piece = Piece::BusStop;
    builds.apply(region);
    check(PlayerBuilds::snap_bus_stop(region, {630, 0, 428}, stop.position, stop.yaw), "a stop snaps to the player's street");
    builds.add(stop);
    Placed lamp; lamp.piece = Piece::Lamp; lamp.position = {645, 0, 426};
    builds.add(lamp);
    builds.apply(region);
    int mine = 0;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) if (a.id.starts_with("player_")) {
        ++mine;
        check(a.model_path.starts_with("assets/street-furniture/"), "the player's " + a.id);
        check(ahead(a).y < -.99F, "turned to the street: " + a.id);
        if (sf::shelter(a.model_path)) check(sf::line_stop(a), "buses call at the player's stop");
    }
    check(mine == 2, "both built");
    if (failures == 0) std::puts("street furniture: all good");
    return failures == 0 ? 0 : 1;
}
