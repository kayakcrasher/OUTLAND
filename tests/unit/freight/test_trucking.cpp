// Driving for Verda Transporto: signing on with the boss (never a serving officer), loads from the
// ship, the depot and the ranches, the right rig, loading and unloading, and pay by the trip.
#include "outland/game/freight/Trucking.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
using namespace outland::game::freight;
namespace {
int failures = 0;
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
HaulWorld island() {
    HaulWorld w;
    w.depot = {-560, 0, -84};
    w.cargo_quay = {2214, -28, -481};
    w.cattle_quay = {2213, -28, -433};
    w.terminal = true;
    w.towns = {{"Verda", {-87, 0, -42}, -1}, {"Roka", {-1750, 0, 450}, -1}, {"Espera", {0, 0, -1800}, -1}};
    w.ranches = {{"Ranĉo Sunleviĝo", {700, 0, -240}, 0}, {"Ranĉo Kanoj", {-20, 0, 1430}, 1}};
    w.supermarkets = {{"Freŝa Verda", {-170, 0, 140}, -1, 0}, {"Freŝa Roka", {-1690, 0, 330}, -1, 1}, {"Freŝa Porto Luma", {1630, 0, -470}, -1, 2}};
    return w;
}
// Drive there in `rig` and sit still until the event comes (or give up).
TruckEvent sit(Trucking& t, Vector3 at, const std::string& rig, double& now, float seconds = 10) {
    TruckFrame f;
    f.dt = .1F; f.player = at; f.driving = rig; f.speed = 0;
    for (float s = 0; s < seconds; s += f.dt) {
        now += f.dt; f.now = now;
        const auto e = t.update(f);
        if (e != TruckEvent::None && e != TruckEvent::CallCattle) return e;
    }
    return TruckEvent::None;
}
}

int main() {
    const auto world = island();
    double now = 0;
    {
        Trucking t;
        check(t.talk(true, now, world).find("officer") != std::string::npos && !t.hired(), "the boss won't hire a serving officer");
        t.talk(true, now + 1, world);
        check(!t.hired(), "...not even asked twice");
    }
    // Every big rig on the island counts (they all wear the company's colours): the yard's rigs
    // for hire, the company drivers', the supply rig; the stock trailers for cattle.
    // (The game's ids, as VehicleSystem makes them from the depot's markers: all seven stand in one row.)
    for (const char* box : {"vehicle_marker_capital_verda_vehicle_spawn_semi_depot_2", "vehicle_marker_capital_verda_vehicle_spawn_semi_haul_1",
                            "vehicle_marker_capital_verda_vehicle_spawn_semi_haul_3", "vehicle_marker_ranch_bovbazaro_vehicle_spawn_semi_freight_1"})
        check(Trucking::company_rig(box) && !Trucking::stock_rig(box), std::string("a box-trailer rig: ") + box);
    for (const char* stock : {"vehicle_marker_capital_verda_vehicle_spawn_semi_depot_cattle_1", "vehicle_marker_ranch_bovbazaro_vehicle_spawn_semi_cattle_1"})
        check(Trucking::stock_rig(stock), std::string("a stock-trailer rig: ") + stock);
    check(!Trucking::company_rig("vehicle_spawn_truck_capital") && !Trucking::company_rig("vehicle_spawn_hatchback_capital"), "a truck or a car isn't a rig");
    // Diesel: on the company's account it fills free; otherwise it costs tank_price a tank, in
    // whole kronoj, and stops when the cash runs out.
    {
        using outland::game::freight::Diesel;
        float fuel = 0, owed = 0;
        std::int64_t money = 1000;
        for (int i = 0; i < 100; ++i) Diesel::fill(fuel, .1F, true, money, owed);
        check(fuel > .999F && money == 1000, "on the company's account: full, and free");
        fuel = 0;
        std::int64_t paid = 0;
        for (int i = 0; i < 100; ++i) paid += Diesel::fill(fuel, .1F, false, money, owed);
        check(fuel > .999F && paid >= Diesel::tank_price - 1 && paid <= Diesel::tank_price && money == 1000 - paid, "paying: a tank costs tank_price");
        fuel = 0; money = 75; owed = 0;
        for (int i = 0; i < 100; ++i) Diesel::fill(fuel, .1F, false, money, owed);
        check(money == 0 && std::abs(fuel - .25F) < .01F, "the cash runs out: a quarter tank");
        check(Diesel::fill(fuel, .1F, false, money, owed) == 0, "...and no more");
        // Long-range tanks hold more: slower to fill, dearer to fill.
        fuel = 0; money = 10000; owed = 0;
        std::int64_t big = 0;
        for (int i = 0; i < 100; ++i) big += Diesel::fill(fuel, .1F, false, money, owed, 2);
        check(fuel > .6F && fuel < .7F, "double tanks: 10 s fills five eighths");
        for (int i = 0; i < 100; ++i) big += Diesel::fill(fuel, .1F, false, money, owed, 2);
        check(fuel > .999F && big >= 2 * Diesel::tank_price - 1 && big <= 2 * Diesel::tank_price, "double tanks cost double");
    }
    Trucking t;
    t.seed(7);
    t.talk(false, now, world);
    check(!t.hired(), "the first word is an offer");
    t.talk(false, now + 2, world);
    check(t.hired() && t.job().stage == HaulStage::Pickup && t.job().kind != HaulKind::None, "USE again: signed on with a first load");
    // Run loads until each kind has come up, and every one is done right through.
    int done[6]{}, stores[3]{}, paid_total = 0, trips = 0;
    for (int round = 0; round < 40; ++round) {
        const auto job = t.job();
        const bool cattle = job.kind == HaulKind::Cattle;
        const std::string rig = cattle ? "vehicle_spawn_semi_depot_cattle_1" : "vehicle_spawn_semi_depot_2";
        check(job.pay >= Trucking::base_pay, "a load pays at least the base");
        // The wrong rig (and on foot, and moving) loads nothing.
        check(sit(t, job.from, cattle ? "vehicle_spawn_semi_depot_2" : "vehicle_spawn_semi_depot_cattle_1", now) == TruckEvent::None, "the wrong rig loads nothing");
        check(sit(t, job.from, "", now) == TruckEvent::None, "on foot, nothing");
        check(sit(t, job.from, "vehicle_spawn_hatchback_capital", now) == TruckEvent::None, "a car isn't a rig");
        {
            TruckFrame f; f.dt = .1F; f.player = job.from; f.driving = rig; f.speed = 8;
            for (int i = 0; i < 100; ++i) check(t.update(f) == TruckEvent::None, "rolling past doesn't load");
        }
        if (cattle) {
            check(sit(t, job.from, rig, now) == TruckEvent::LoadCattle, "at the ranch's chute: the cattle are loaded");
            t.cattle_loaded(0);
            check(t.job().stage == HaulStage::Pickup, "none in the corral yet: wait");
            check(sit(t, job.from, rig, now) == TruckEvent::LoadCattle, "...and try again");
            t.cattle_loaded(4);
            check(t.job().stage == HaulStage::Deliver && t.job().head == 4, "four head aboard");
        } else {
            check(sit(t, job.from, rig, now) == TruckEvent::Loaded && t.job().stage == HaulStage::Deliver, "loaded at the pickup");
        }
        check(sit(t, Vector3{job.from.x + 300, 0, job.from.z}, rig, now) == TruckEvent::None, "nothing happens on the road");
        const int rate = t.job().pay + (cattle ? 4 * Trucking::head_pay : 0);
        check(t.take_stocked() == -1, "no shelves filled before the drop");
        const auto drop = sit(t, job.to, rig, now);
        check(drop == (cattle ? TruckEvent::ShipCattle : TruckEvent::Delivered), "unloaded at the drop");
        if (job.kind == HaulKind::Supermarket) {
            check(job.store >= 0 && job.store < 3 && job.to_name.find("Freŝa") != std::string::npos && job.to_name.find("loading bay") != std::string::npos,
                  "a supermarket load goes to a Freŝa loading bay: " + job.to_name);
            check(t.take_stocked() == job.store && t.take_stocked() == -1, "delivered: that store's shelves are filled, once");
            ++stores[job.store];
        } else {
            check(t.take_stocked() == -1, "only a supermarket load fills shelves");
        }
        const int paid = t.take_pay();
        if (cattle) check(rate >= Trucking::base_pay + 4 * Trucking::head_pay, "cattle pay by the head too");
        // Paid on the spot by dispatch: on time and unmarked, a fifth over the rate, and the clean run.
        const auto& r = t.receipt();
        check(r.rate == rate && r.on_time && r.condition >= 99.9F, "an on-time, unmarked load");
        const float expect = static_cast<float>(rate) * (1 + Trucking::on_time_bonus) * (1 + Trucking::streak_step * static_cast<float>(std::min(r.streak, Trucking::streak_most)));
        check(paid == r.paid && std::abs(static_cast<float>(paid) - expect) <= 10, "paid the rate, on time, with the streak: " + std::to_string(paid) + " vs " + std::to_string(expect));
        check(r.streak == trips + 1, "every clean load adds to the streak");
        paid_total += paid;
        ++trips;
        ++done[static_cast<int>(job.kind)];
        check(t.job().stage == HaulStage::Pickup && t.job().kind != HaulKind::None, "dispatch sends the next load at once, no drive back to the boss");
    }
    // Grades: 40 loads make a Ĉefŝoforo, at 1.3 times the rate; rush loads came up past Sperta.
    check(t.grade() == 3 && std::string(t.grade_name()) == "Ĉefŝoforo", "40 loads: the top grade");
    check(truck_grade(0) == 0 && truck_grade(4) == 0 && truck_grade(5) == 1 && truck_grade(12) == 2 && truck_grade(25) == 3, "grades by loads");
    {
        bool rush = false;
        for (int i = 0; i < 30 && !rush; ++i) { t.talk(false, now += 30, world); t.talk(false, now += 1, world); t.talk(false, now += 30, world); rush = t.job().rush; }
        check(rush && t.job().allow > 0, "a senior driver gets rush loads");
    }
    // Late and knocked about: less pay, and the streak is broken.
    {
        Trucking late;
        late.seed(3);
        late.talk(false, 0, world);
        late.talk(false, 1, world);
        double clock = 10;
        while (late.job().kind == HaulKind::Cattle) { late.talk(false, clock += 30, world); late.talk(false, clock += 1, world); late.talk(false, clock += 30, world); }
        const auto job = late.job();
        check(job.allow > Trucking::due_slack, "a load has a due time");
        check(sit(late, job.from, "vehicle_spawn_semi_depot_2", clock) == TruckEvent::Loaded, "loaded");
        // On the road for twice the time it's allowed, the rig knocked from 100 to 80 on the way.
        TruckFrame f; f.dt = .5F; f.driving = "vehicle_spawn_semi_depot_2"; f.speed = 10; f.player = {job.to.x + 500, 0, job.to.z};
        for (float s = 0; s < job.allow * 2; s += f.dt) { f.health = s < job.allow ? 100.0F : 80.0F; late.update(f); }
        check(late.due_in() < 0, "overdue");
        TruckFrame stop = f; stop.speed = 0; stop.player = job.to;
        TruckEvent e = TruckEvent::None;
        for (int i = 0; i < 100 && e == TruckEvent::None; ++i) e = late.update(stop);
        const auto& r = late.receipt();
        check(e == TruckEvent::Delivered && !r.on_time && r.late > 0, "delivered late");
        check(std::abs(r.condition - (job.fragile ? 60.0F : 80.0F)) < .5F, "the cargo shows the knocks (double for fragile): " + std::to_string(r.condition));
        check(r.paid < r.rate && r.streak == 0, "late and damaged pays less, and no streak: " + std::to_string(r.paid) + " of " + std::to_string(r.rate));
    }
    check(done[1] > 0 && done[2] > 0 && done[3] > 0 && done[4] > 0 && done[5] > 0, "imports, exports, deliveries, cattle and supermarket hauls all come up");
    check(stores[0] + stores[1] + stores[2] == done[5] && (stores[0] > 0) + (stores[1] > 0) + (stores[2] > 0) >= 2, "supermarket loads go to more than one store");
    check(std::string(haul_name(HaulKind::Supermarket)) == "SUPERMARKET", "the kind's name");
    check(t.trips() == trips && t.earned() == paid_total, "trips and earnings counted");
    // Giving up a load: USE twice.
    t.talk(false, now += 30, world);
    t.talk(false, now += 1, world);
    check(t.job().stage == HaulStage::None, "a load given up");
    t.talk(false, now += 30, world);
    check(t.job().stage == HaulStage::Pickup, "...and a new one when asked");
    // Saved and restored.
    Trucking back;
    check(back.parse(t.serialise()) && back.hired() && back.trips() == t.trips() && back.earned() == t.earned() && back.streak() == t.streak(), "saved and restored");
    check(back.job().kind == t.job().kind && back.job().stage == t.job().stage && back.job().cargo == t.job().cargo && back.job().pay == t.job().pay &&
          std::abs(back.job().to.x - t.job().to.x) < .01F && back.job().to_name == t.job().to_name, "the load in hand is saved too");
    // A supermarket load in hand is saved with its store.
    {
        Trucking s;
        s.seed(11);
        s.talk(false, 0, world);
        s.talk(false, 1, world);
        double clock = 10;
        for (int i = 0; i < 60 && s.job().kind != HaulKind::Supermarket; ++i) { s.talk(false, clock += 30, world); s.talk(false, clock += 1, world); s.talk(false, clock += 30, world); }
        check(s.job().kind == HaulKind::Supermarket, "a supermarket load comes up");
        Trucking r;
        check(r.parse(s.serialise()) && r.job().kind == HaulKind::Supermarket && r.job().store == s.job().store && r.job().to_name == s.job().to_name, "...and is saved with its store");
    }
    // Without the cargo terminal: deliveries only.
    {
        auto plain = island();
        plain.terminal = false;
        plain.supermarkets.clear();
        Trucking d;
        d.talk(false, 0, plain);
        d.talk(false, 1, plain);
        check(d.job().kind == HaulKind::Delivery, "without the terminal, deliveries from the depot");
    }
    if (failures) { std::cerr << failures << " failures\n"; return 1; }
    std::cout << trips << " trips, " << paid_total << " kr - trucking ok\n";
    return 0;
}
