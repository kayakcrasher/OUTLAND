// LAN play: the car a friend drives, in a game whose own list of vehicles is another (BUG-042).
#include "outland/characters/NpcSystem.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/lan/LanPlay.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raymath.h>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace outland;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) {std::cerr << "FAIL: " << message << '\n'; std::exit(1);}
}
}

int main() {
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    std::string error;
    game::vehicles::VehicleRegistry types;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    game::vehicles::VehicleSystem cars(types);
    cars.reconcile(region);
    characters::NpcSystem npcs;
    game::lan::LanPlay play;
    int asked = 0;
    bool free_to_take = true;
    play.claim = [&](const std::string&) { ++asked; return free_to_take; };

    float time = 0;
    const auto drive = [&](std::uint8_t slot, const std::string& id, const std::string& kind, Vector3 at, float yaw, int frames = 40) {
        net::PlayerState s;
        s.flags = net::StateAlive;
        s.feet = s.car = at;
        s.health = 100;
        if (!id.empty()) {
            s.flags |= net::StateDriving;
            s.vehicle = 3;   // (their number for it: another car here)
            s.car_key = net::name_hash(id); s.car_kind = net::name_hash(kind);
            s.car_yaw = yaw; s.car_speed = 9;
            s.paint[0] = 200; s.paint[3] = 1;
        }
        net::PlayerState heard;
        check(net::decode(net::encode(s), heard) && heard.car_key == s.car_key && heard.car_kind == s.car_kind && heard.paint[0] == s.paint[0], "the car crosses the network");
        for (int i = 0; i < frames; ++i) {
            heard.time = time += .05F;
            play.received(slot, "BEN", heard, time);
            play.update(.05F, npcs, nullptr, cars, region);
        }
    };
    const auto where = [&](const std::string& id) { const int i = cars.find(id); return i < 0 ? Vector3{1e9F, 0, 0} : cars.vehicles()[static_cast<std::size_t>(i)].position; };
    const auto flat = [](Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); };

    const auto count = cars.vehicles().size();
    const Vector3 road{40, 0, -1600}, further{60, 0, -1600};
    const auto third = cars.vehicles()[3];

    // BUG-065: a friend is seen facing the way they look, not the other way. (A body and the player's own
    // look are drawn by the same CharacterRenderer: one yaw, in degrees and in radians.)
    for (const float look : {0.0F, 1.2F, -2.5F}) {
        net::PlayerState s;
        s.flags = net::StateAlive; s.health = 100; s.feet = road; s.yaw = look;
        for (int i = 0; i < 60; ++i) {
            s.time = time += .05F;
            play.received(1, "BEN", s, time);
            play.update(.05F, npcs, nullptr, cars, region);
        }
        const int body = npcs.find_bot(game::lan::LanPlay::body_base + 1);
        check(body >= 0 && std::abs(std::remainder(npcs.actors()[static_cast<std::size_t>(body)].yaw_degrees - look * RAD2DEG, 360.0F)) < 1,
              "a friend faces the way they look");
    }

    // A car only Ben has: a stand-in of its kind and colour, driven where he drives it.
    drive(1, "creator_vehicle_77", "muscle", road, 90);
    check(cars.vehicles().size() == count + 1, "one stand-in");
    const std::string stand_in = play.find(1)->car_id;
    const auto* asset = cars.asset(region, stand_in);
    check(asset && asset->vehicle.definition == "muscle" && asset->vehicle.painted && asset->vehicle.paint.r == 200, "of the right kind and colour");
    check(flat(where(stand_in), road) < 1 && flat(where(third.id), third.position) < .1F, "where he is; the car with his number stays where it was");
    check(play.driver_of(stand_in) && play.driver_of(stand_in)->slot == 1 && !play.driver_of(third.id), "Ben is at its wheel");
    check(cars.nearest(region, {road.x, asset->position.y, road.z}, 3) < 0, "and nobody gets in on top of him");
    drive(1, "creator_vehicle_77", "muscle", further, 90);
    check(flat(where(stand_in), further) < 1, "it goes along");

    // Not part of this player's save.
    const auto file = std::filesystem::temp_directory_path() / "outland_lan_cars.vehicles";
    check(cars.save_state(region, file.string(), error), error);
    std::stringstream saved;
    saved << std::ifstream(file).rdbuf();
    check(saved.str().find('"' + stand_in + '"') == std::string::npos && saved.str().find('"' + third.id + '"') != std::string::npos, "a friend's car isn't saved, the island's are");
    std::filesystem::remove(file);

    // He gets out: it stays, solid, and can be driven; back in, it is the same one.
    drive(1, {}, {}, further, 0);
    check(!play.driver_of(stand_in) && flat(where(stand_in), further) < 1 && cars.asset(region, stand_in)->collision, "parked where he left it");
    drive(1, "creator_vehicle_77", "muscle", road, 90);
    check(play.find(1)->car_id == stand_in && cars.vehicles().size() == count + 1, "the same stand-in again");

    // A car of the island's own: that very car, wherever it stands here.
    check(asked == 0, "no island car asked for yet");
    drive(1, third.id, cars.asset(region, third.id)->vehicle.definition, further, 45);
    check(play.find(1)->car_id == third.id && asked == 1 && flat(where(third.id), further) < 1, "the island's car is the same car in every game");
    check(cars.vehicles().size() == count + 1 && !play.driver_of(stand_in), "and his own stays parked");
    // ...unless it is on duty here.
    free_to_take = false;
    const auto fourth = cars.vehicles()[4];
    drive(2, fourth.id, cars.asset(region, fourth.id)->vehicle.definition, road, 0);
    check(flat(where(fourth.id), fourth.position) < .1F && cars.vehicles().size() == count + 2 && play.find(2)->car_id == play.find(2)->stand_in, "a patrol car stays on its patrol: a stand-in");

    // A boat floats: not down on the seabed.
    drive(2, "creator_vehicle_9", "boat_dinghy", {-3400, .2F, -2500}, 0);
    check(cars.asset(region, play.find(2)->car_id)->vehicle.definition == "boat_dinghy" && std::abs(where(play.find(2)->car_id).y - .2F) < .3F, "a boat stays at the height its driver says");
    check(cars.vehicles().size() == count + 2, "one stand-in each");

    // In a Battle Royale match no stand-ins; and one of an unknown kind is left out.
    play.stand_ins = false;
    drive(3, "creator_vehicle_5", "sedan", road, 0);
    check(!play.find(3)->at_wheel && cars.vehicles().size() == count + 2, "no stand-ins in a match");
    play.stand_ins = true;
    drive(3, "creator_vehicle_5", "a_car_of_tomorrow", road, 0);
    check(!play.find(3)->at_wheel && cars.vehicles().size() == count + 2, "an unknown kind is no car");

    // Gone home: their stand-ins go too.
    for (const std::uint8_t slot : {1, 2, 3}) play.remove(slot, npcs, cars, &region);
    check(cars.vehicles().size() == count && play.remotes().empty(), "their cars go with them");
    std::cout << "[PASS] LAN play: friends' cars\n";
}
