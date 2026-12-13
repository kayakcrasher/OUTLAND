// Street events: muggings, car thieves, stranded drivers, ambushes and crashed cash vans come up
// near the player as they roam, pay when seen through, and tidy themselves away afterwards.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/ai/BattleRoyaleBots.hpp"
#include "outland/game/ai/BotDrivers.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/street/StreetEvents.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <set>

using namespace outland;
using game::street::EventKind;
using game::street::StreetEvents;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
}

int main() {
    // The deck: every event comes up; ambushes only at the wheel.
    {
        std::set<int> foot, wheel;
        for (std::uint64_t r = 0; r < 400; ++r) {
            foot.insert(static_cast<int>(StreetEvents::pick(r, false)));
            wheel.insert(static_cast<int>(StreetEvents::pick(r, true)));
        }
        check(foot.size() == 4 && !foot.contains(static_cast<int>(EventKind::Ambush)), "on foot: four kinds, no ambush");
        check(wheel.size() == 5, "at the wheel: all five");
        for (const auto k : {EventKind::Mugging, EventKind::CarThief, EventKind::Stranded, EventKind::Ambush, EventKind::CashVan})
            check(StreetEvents::reward(k, 3) >= 140 && StreetEvents::reward(k, 3) <= 1100, std::string("a fair reward: ") + game::street::event_name(k));
    }

    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    world::physics::MeshCollisionLibrary::preload(region);
    std::string error;
    game::vehicles::VehicleRegistry types;
    check(types.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/vehicles/vehicle_manifest.tsv", error), error);
    game::vehicles::VehicleSystem cars(types);
    cars.reconcile(region);
    game::life::LifeSimulation life;
    life.build(region, nullptr);
    // The scenes, as the game makes them: shops, pubs and houses.
    std::vector<game::career::CallScene> scenes;
    for (const auto& place : life.places()) {
        const bool shop = place.kind == game::life::PlaceKind::Shop || place.kind == game::life::PlaceKind::Pub;
        const bool house = place.kind == game::life::PlaceKind::Home && !place.mixed_home && place.indoor;
        if (!shop && !house) continue;
        Vector3 out = Vector3Subtract(place.door, place.interior);
        out.y = 0;
        if (Vector3Length(out) < .1F) continue;
        game::career::CallScene s;
        s.door = place.door; s.out = Vector3Normalize(out); s.shop = shop; s.town = "Testurbo"; s.place = shop ? "the shop" : "a house";
        scenes.push_back(s);
    }
    check(scenes.size() > 50, "scenes on the island");
    // The player: in the middle of a town, with scenes a few hundred metres off.
    Vector3 home = scenes[scenes.size() / 2].door;
    home = Vector3Add(home, {40, 0, 40});
    home.y = world::terrain::TerrainHeight::sample(home.x, home.z);

    game::ai::BattleRoyaleBots bots;
    game::ai::BotDrivers drivers;
    StreetEvents street;
    street.start(bots, home, 5);
    double now = 0;
    game::street::StreetFrame frame;
    frame.dt = .1F; frame.player = home; frame.alive = true;
    const auto step = [&](int frames = 1) {
        game::street::StreetNews all;
        for (int i = 0; i < frames; ++i) {
            frame.now = now += frame.dt;
            const auto news = street.update(frame, scenes, bots, drivers, cars, region);
            all.pay += news.pay; all.done |= news.done; all.started |= news.started; all.crime |= news.crime;
            if (!news.said.empty()) all.said = news.said;
        }
        return all;
    };
    const auto begin = [&](EventKind kind) {
        for (int tries = 0; tries < 30 && !street.active(); ++tries) {
            street.want(kind);
            street.bring_forward(now);
            step();
        }
        check(street.active() && street.kind() == kind, std::string("the event comes up: ") + game::street::event_name(kind));
        std::cout << game::street::event_name(kind) << ": " << street.detail() << '\n';
    };
    // Nothing while busy; the first one only after a while.
    frame.busy = true;
    step(20);
    street.bring_forward(now);
    step();
    check(!street.active(), "nothing comes up while busy (on duty, on a job's clock)");
    frame.busy = false;
    // Away from everything, in time, put away: walk off to the far side of the island.
    const auto walk_off = [&] {
        frame.player = Vector3Add(home, {0, 0, 900});
        step(5);
        frame.player = home;
        for (const auto& b : bots.bots()) check(!street.ours(b.id()) || bots.hidden(b.id()), "the event's people put away out of sight");
    };

    int done = 0;
    // MUGGING: walk up; whether he runs or fights, put him down: the reward.
    begin(EventKind::Mugging);
    {
        const int mugger = bots.bots()[0].id();
        (void)mugger;
        int id = -1;
        for (const auto& b : bots.bots()) if (street.ours(b.id())) id = b.id();
        check(id >= 0 && !street.hostile(id, game::ai::BattleRoyaleBots::player_id), "the mugger leaves the player alone at first");
        const auto* m = bots.find(id);
        check(m && flat(m->position(), street.where(bots, cars)) < 1, "the mugger at the scene");
        frame.player = Vector3Add(m->position(), {6, 0, 0});
        step(2);
        while (bots.find(id)->alive()) bots.damage_bot(id, 40, frame.player, now);
        const auto news = step();
        check(news.done && news.pay >= 220 && !street.active() && street.done() == ++done, "the mugger stopped: paid, counted");
        walk_off();
    }
    // CASH VAN: four bags, the guards turn on the robber, a crime once.
    begin(EventKind::CashVan);
    {
        check(street.bags().size() == 4, "four money bags");
        int crimes = 0, pay = 0;
        const auto bags = street.bags();
        for (const auto bag : bags) {
            frame.player = bag;
            const auto news = step();
            crimes += news.crime ? 1 : 0;
            pay += news.pay;
            if (street.active()) check(street.fighting(), "the guards fight for the money");
        }
        check(pay == 4 * StreetEvents::bag_pay && crimes == 1, "every bag paid, one robbery");
        check(!street.active() && street.done() == ++done, "the van cleared: counted");
        walk_off();
    }
    // STRANDED DRIVER: USE beside him and stay: paid (or a setup: put all three down).
    int setups = 0;
    for (int round = 0; round < 14; ++round) {
        begin(EventKind::Stranded);
        int driver = -1;
        for (const auto& b : bots.bots()) if (street.ours(b.id())) driver = b.id();
        frame.player = Vector3Add(bots.find(driver)->position(), {1, 0, 0});
        check(street.can_help(frame.player, bots), "USE: change the wheel");
        street.help(now);
        auto news = step(static_cast<int>(StreetEvents::help_seconds / frame.dt) + 3);
        if (street.active()) {
            check(street.fighting(), "a setup: they pull guns");
            for (const auto& b : bots.bots())
                if (street.ours(b.id())) while (bots.find(b.id())->alive()) bots.damage_bot(b.id(), 50, frame.player, now);
            news = step();
            ++setups;
        }
        check(news.done && news.pay >= 140 && street.done() == ++done, "the driver helped (or the setup beaten): paid");
        walk_off();
    }
    check(setups > 0 && setups < 14, "now and then it's a setup: " + std::to_string(setups));
    // AMBUSH: at the wheel, gunmen up the road ahead; close in and they open fire; put them down.
    {
        frame.driving = true;
        // Face a scene well ahead.
        for (const auto& s : scenes) {
            const float d = flat(s.door, home);
            if (d > 200 && d < 400) { frame.yaw = std::atan2(s.door.x - home.x, s.door.z - home.z); break; }
        }
        begin(EventKind::Ambush);
        std::vector<int> gunmen;
        for (const auto& b : bots.bots()) if (street.ours(b.id())) gunmen.push_back(b.id());
        check(gunmen.size() == 3 && !street.fighting(), "three gunmen waiting");
        frame.player = Vector3Add(street.where(bots, cars), {30, 0, 0});
        step();
        check(street.fighting() && street.hostile(gunmen[1], game::ai::BattleRoyaleBots::player_id), "close in: they open fire");
        for (const int g : gunmen) while (bots.find(g)->alive()) bots.damage_bot(g, 50, frame.player, now);
        const auto news = step();
        check(news.done && news.pay == 3 * StreetEvents::ambush_pay && street.done() == ++done, "the ambush beaten: their cash");
        frame.driving = false;
        walk_off();
    }
    // CAR THIEF: off in a car; wreck it and he bails; stop him.
    begin(EventKind::CarThief);
    {
        int thief = -1;
        for (const auto& b : bots.bots()) if (street.ours(b.id())) thief = b.id();
        check(drivers.ride_of(thief) != nullptr, "the thief drives off");
        step(10);
        const Vector3 car = street.where(bots, cars);
        frame.player = Vector3Add(car, {8, 0, 0});
        const int v = drivers.ride_of(thief) ? cars.find(drivers.ride_of(thief)->vehicle) : -1;
        check(v >= 0, "his car");
        if (auto* a = cars.asset(region, cars.vehicles()[static_cast<std::size_t>(v)].id)) a->vehicle.health = 30;
        step();
        check(!drivers.ride_of(thief) && street.active(), "wrecked: he bails out");
        while (bots.find(thief)->alive()) bots.damage_bot(thief, 40, frame.player, now);
        const auto news = step();
        check(news.done && news.pay >= 380 && street.done() == ++done, "the thief stopped: the owner pays");
        walk_off();
    }
    // Left unseen, an event passes by on its own.
    begin(EventKind::Mugging);
    frame.player = Vector3Add(home, {0, 0, 2000});
    now += StreetEvents::unseen_expiry + 1;
    step();
    check(!street.active() && street.done() == done, "unseen, it passes: not counted");
    std::cout << "street events ok (" << done << " seen through)\n";
}
