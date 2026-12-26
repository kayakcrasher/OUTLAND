// Riding in a friend's car over LAN (game::lan::Ride, OUTLAND_LAN_RIDE): every vehicle's seats, who gets
// which, where a round through the glass goes, and what the others see of a passenger. No window.
#include "outland/characters/NpcSystem.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/lan/LanPlay.hpp"
#include "outland/game/lan/Ride.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/net/LanProtocol.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raymath.h>
#include <cmath>
#include <cstdio>
#include <string>
using namespace outland;
using namespace outland::game;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {std::printf("FAIL: %s\n", what.c_str()); ++failures;}
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    vehicles::VehicleRegistry types;
    std::string error;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), error);

    // Every vehicle takes at least one along; nobody sits in another's lap, or outside it.
    check(types.definitions().size() >= 20, "the whole fleet");
    for (const auto& type : types.definitions()) {
        const auto seats = lan::passenger_seats(type);
        check(seats.count >= 1 && seats.count <= static_cast<int>(seats.at.size()), type.id + ": a seat for a friend");
        for (int i = 0; i < seats.count; ++i) {
            const Vector3 a = seats.at[static_cast<std::size_t>(i)].at;
            check(std::abs(a.x) < type.width * .5F && std::abs(a.z) < type.length * .5F && a.y > 0 && a.y < type.height + .2F, type.id + ": seat " + std::to_string(i) + " is inside it");
            check(std::hypot(a.x - type.seat.x, a.z - type.seat.z) > .4F, type.id + ": seat " + std::to_string(i) + " is not the driver's");
            for (int k = 0; k < i; ++k) {
                const Vector3 b = seats.at[static_cast<std::size_t>(k)].at;
                check(std::hypot(a.x - b.x, a.z - b.z) > .4F, type.id + ": seats " + std::to_string(k) + " and " + std::to_string(i) + " apart");
            }
        }
    }
    check(lan::passenger_seats(*types.find("sedan")).count == 3 && lan::passenger_seats(*types.find("truck")).count == 3 &&
          lan::passenger_seats(*types.find("bus")).count == 6 && lan::passenger_seats(*types.find("motorcycle")).count == 1, "family cars take four, a bus seven, a motorcycle two");

    // Who gets which seat.
    check(lan::free_seat(3, 0) == 0 && lan::free_seat(3, 0b001) == 1 && lan::free_seat(3, 0b101) == 1 && lan::free_seat(3, 0b111) == -1, "the first free seat, or none");
    check(lan::keep_seat(0, 3, 0, 0b001) == 0, "both in one seat: ours, if theirs is the higher slot");
    check(lan::keep_seat(0, 3, 0b001, 0b001) == 1 && lan::keep_seat(0, 1, 0b001, 0b001) == -1, "else we move over, or out");

    // How far a car's side is, and whose window that was (standing at (10, 20), facing +x).
    const auto& sedan = *types.find("sedan");
    const Vector3 at{10, 0, 20};
    check(std::abs(lan::gap(sedan, 1, at, 90, {10 + sedan.length * .5F + 1, 0, 20}) - 1) < .01F && std::abs(lan::gap(sedan, 1, at, 90, {10, 0, 20 + sedan.width * .5F + 2}) - 2) < .01F, "measured to the body");
    check(lan::gap(sedan, 1, at, 90, at) == 0, "inside is no distance");
    const auto seats = lan::passenger_seats(sedan);
    const auto through = [&](Vector3 seat, std::uint32_t taken) {return lan::struck_seat(sedan, 1.08F, at, 90, vehicles::VehicleSystem::world_point(seat, at, 90, 1.08F), taken);};
    check(through(sedan.seat, 0b111) == -1, "the driver's own window");
    for (int i = 0; i < seats.count; ++i) check(through(seats.at[static_cast<std::size_t>(i)].at, 0b111) == i, "passenger " + std::to_string(i) + "'s window");
    check(through(seats.at[0].at, 0) == -1, "alone, it is always the driver");

    // Over the network, and as the others see it.
    net::PlayerState s;
    s.flags = net::StateAlive; s.health = 80; s.ride = 2; s.seat = 1;
    net::PlayerState heard;
    check(net::decode(net::encode(s), heard) && heard.ride == 2 && heard.seat == 1, "a passenger crosses the network");
    check(net::decode(net::encode(net::PlayerState{}), heard) && heard.ride == 255, "and somebody on foot is nobody's");

    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    vehicles::VehicleSystem cars(types);
    cars.reconcile(region);
    characters::NpcSystem npcs;
    lan::LanPlay play;
    play.claim = [](const std::string&) {return true;};
    float time = 0;
    const Vector3 road{40, 0, -1600};
    const auto hear = [&](std::uint8_t slot, bool driving, std::uint8_t ride, std::uint8_t seat) {
        net::PlayerState p;
        p.flags = net::StateAlive; p.health = 100; p.feet = p.car = road; p.ride = ride; p.seat = seat;
        if (driving) {p.flags |= net::StateDriving; p.vehicle = 1; p.car_key = net::name_hash("creator_vehicle_5"); p.car_kind = net::name_hash("sedan");}
        for (int i = 0; i < 4; ++i) {p.time = time += .05F; play.received(slot, "P" + std::to_string(slot), p, time); play.update(.05F, npcs, nullptr, cars, region);}
    };
    hear(2, true, 255, 0);
    check(play.find(2)->at_wheel && play.car_near({road.x + 2, cars.asset(region, play.find(2)->car_id)->position.y, road.z}, 2.4F, cars, region) == play.find(2), "standing by a friend's car");
    check(!play.car_near({road.x + 30, 0, road.z}, 2.4F, cars, region), "not from across the road");
    hear(4, false, 2, 0);
    hear(7, false, 2, 0);
    check(play.taken_seats(2) == 0b001 && play.taken_seats(2, 4) == 0 && play.taken_seats(2, 5) == 0b001 && play.rider(2, 0)->slot == 4, "two in one seat: the lower slot's");
    hear(7, false, 2, 1);
    check(play.taken_seats(2) == 0b011 && play.rider(2, 1)->slot == 7 && !play.rider(2, 2) && play.taken_seats(3) == 0, "each in their own");
    for (const auto& actor : npcs.actors()) if (actor.bot == lan::LanPlay::body_base + 4) check(actor.hidden, "no body stands where a passenger sits");
    for (const auto& other : play.others()) if (other.id == lan::LanPlay::body_base + 4) check(other.in_vehicle, "in a car, as others see it");
    hear(4, false, 255, 0);
    check(play.taken_seats(2) == 0b010, "out: the seat is free again");
    for (const auto& actor : npcs.actors()) if (actor.bot == lan::LanPlay::body_base + 4) check(!actor.hidden, "and they stand beside it");
    if (failures == 0) std::puts("[PASS] LAN play: riding together");
    return failures == 0 ? 0 : 1;
}
