#include "outland/game/freight/Trucking.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace outland::game::freight {
namespace {
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
constexpr const char* goods[]{"machine parts", "coffee", "timber", "fertiliser", "furniture", "olive oil", "tinned fish",
                              "building supplies", "electronics", "tyres", "paper", "wine"};
// What Freŝa's supermarkets take in: the first few can come off the ship.
constexpr const char* groceries[]{"fresh fruit and veg", "coffee and tea", "bananas", "chilled dairy", "frozen food", "bread and cakes",
                                  "bottled drinks", "tinned goods", "eggs", "household goods"};
constexpr std::size_t imported_groceries = 3;
bool breakable(const std::string& cargo) {
    for (const char* f : {"furniture", "olive oil", "electronics", "wine", "eggs", "bottled drinks"}) if (cargo.find(f) != std::string::npos) return true;
    return false;
}
std::string clock(float seconds) {
    const int s = static_cast<int>(std::ceil(std::abs(seconds)));
    return std::to_string(s / 60) + ":" + (s % 60 < 10 ? "0" : "") + std::to_string(s % 60);
}
std::string point(Vector3 p) {
    std::ostringstream out;
    out << p.x << ',' << p.y << ',' << p.z;
    return out.str();
}
Vector3 read_point(const std::string& text) {
    Vector3 p{};
    char comma = 0;
    std::istringstream in(text);
    in >> p.x >> comma >> p.y >> comma >> p.z;
    return p;
}
}

int truck_grade(int trips) {
    int g = 0;
    for (int i = 0; i < static_cast<int>(std::size(truck_grades)); ++i) if (trips >= truck_grades[i].trips) g = i;
    return g;
}

const char* haul_name(HaulKind kind) {
    switch (kind) {
        case HaulKind::Import: return "IMPORT";
        case HaulKind::Export: return "EXPORT";
        case HaulKind::Delivery: return "DELIVERY";
        case HaulKind::Cattle: return "CATTLE HAUL";
        case HaulKind::Supermarket: return "SUPERMARKET";
        default: return "";
    }
}

float Trucking::random() {
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 7; rng_ ^= rng_ << 17;
    return static_cast<float>(rng_ >> 40) / 16777216.0F;
}

Haul Trucking::next_job(const HaulWorld& world, Vector3 start) {
    std::vector<HaulKind> kinds;
    if (!world.towns.empty()) kinds.push_back(HaulKind::Delivery);
    if (world.terminal && !world.towns.empty()) kinds.insert(kinds.end(), {HaulKind::Import, HaulKind::Import, HaulKind::Export});
    if (world.terminal && !world.ranches.empty()) kinds.insert(kinds.end(), {HaulKind::Cattle, HaulKind::Cattle});
    if (!world.supermarkets.empty()) kinds.insert(kinds.end(), {HaulKind::Supermarket, HaulKind::Supermarket, HaulKind::Supermarket});
    Haul job;
    if (kinds.empty()) return job;
    const auto pick = [&](std::size_t n) { return std::min(n - 1, static_cast<std::size_t>(random() * static_cast<float>(n))); };
    job.kind = kinds[pick(kinds.size())];
    job.stage = HaulStage::Pickup;
    job.cargo = goods[pick(std::size(goods))];
    const auto town = [&] { return world.towns[pick(world.towns.size())]; };
    switch (job.kind) {
        case HaulKind::Import: {
            const auto to = town();
            job.from_name = "the cargo terminal at Porto Luma"; job.from = world.cargo_quay;
            job.to_name = to.name; job.to = to.point;
            job.cargo = "a container of " + job.cargo;
            break;
        }
        case HaulKind::Export:
            job.from_name = "the depot"; job.from = world.depot;
            job.to_name = "the cargo terminal at Porto Luma"; job.to = world.cargo_quay;
            break;
        case HaulKind::Delivery: {
            const auto to = town();
            job.from_name = "the depot"; job.from = world.depot;
            job.to_name = to.name; job.to = to.point;
            break;
        }
        case HaulKind::Supermarket: {
            // Groceries for one of Freŝa's: from the depot, or now and then fruit, coffee or
            // bananas straight off the ship at the cargo terminal.
            const auto& store = world.supermarkets[pick(world.supermarkets.size())];
            const bool ship = world.terminal && random() < .35F;
            job.cargo = groceries[ship ? pick(imported_groceries) : pick(std::size(groceries))];
            if (ship) { job.from_name = "the cargo terminal at Porto Luma"; job.from = world.cargo_quay; job.cargo = "a container of " + job.cargo; }
            else { job.from_name = "the depot"; job.from = world.depot; }
            job.to_name = store.name + "'s loading bay"; job.to = store.point; job.store = store.store;
            break;
        }
        case HaulKind::Cattle: {
            const auto& ranch = world.ranches[pick(world.ranches.size())];
            job.from_name = ranch.name; job.from = ranch.point; job.ranch = ranch.ranch;
            job.to_name = "the cattle quay at Porto Luma"; job.to = world.cattle_quay;
            job.cargo = "cattle";
            call_pending_ = true;
            cattle_tries_ = 0;
            break;
        }
        default: break;
    }
    // By the trip: the run from where the driver is (the yard, or the last drop) to the pickup
    // counts for half; at the grade's rate.
    const float km = (flat(job.from, job.to) + .5F * flat(start, job.from)) / 1000;
    float rate = truck_grades[truck_grade(trips_)].rate;
    job.fragile = job.kind == HaulKind::Cattle || breakable(job.cargo);
    job.allow = flat(job.from, job.to) * 1.2F / due_speed + due_slack;
    // A senior driver gets rush loads now and then: less time, half again the pay.
    if (truck_grade(trips_) >= 2 && job.kind != HaulKind::Cattle && random() < .3F) {
        job.rush = true;
        job.allow *= rush_time;
        rate *= rush_rate;
    }
    job.pay = static_cast<int>(std::lround((base_pay + km * pay_per_km) * rate / 10)) * 10;
    return job;
}

std::string Trucking::talk(bool cop, double now, const HaulWorld& world) {
    world_ = world;
    depot_ = world.depot;
    if (cop) return "Boss: \"Verda Transporto doesn't hire serving officers. Hand in your badge first, then come and drive for us.\"";
    const bool confirming = now < offer_until_;
    if (!hired_) {
        if (confirming && !offer_quit_) {
            hired_ = true;
            offer_until_ = -1;
            job_ = next_job(world);
            return "Boss: \"Welcome to Verda Transporto. Take a rig from the yard. First load: " + detail() + ".\"";
        }
        offer_until_ = now + confirm_seconds;
        offer_quit_ = false;
        return "Boss: \"Looking for work? We haul for the ship at Porto Luma, the towns, Freŝa's supermarkets and the ranches, and pay by the trip. USE again to sign on.\"";
    }
    switch (job_.stage) {
        case HaulStage::Report: {   // (a load delivered before dispatch paid on the spot)
            const int paid = job_.pay;
            pay_ += paid;
            earned_ += paid;
            ++trips_;
            job_ = next_job(world);
            return "Boss: \"Good run - " + std::to_string(paid) + " kr. Next load: " + detail() + ".\"";
        }
        case HaulStage::None:
            job_ = next_job(world);
            return "Boss: \"Here's a load for you: " + detail() + ".\"";
        default:
            if (confirming && offer_quit_) {
                job_ = {};
                offer_until_ = -1;
                return "Boss: \"Fine, someone else will take it. Come back when you want another load.\"";
            }
            offer_until_ = now + confirm_seconds;
            offer_quit_ = true;
            {
                const int g = grade();
                std::string standing = std::string("You're ") + truck_grades[g].name + ", " + std::to_string(trips_) + " loads";
                if (g + 1 < static_cast<int>(std::size(truck_grades)))
                    standing += " - " + std::to_string(truck_grades[g + 1].trips - trips_) + " more to " + truck_grades[g + 1].name;
                return "Boss: \"You've a load to move - " + detail() + ". " + standing + ". (USE again to give it up.)\"";
            }
    }
}

Vector3 Trucking::target() const {
    switch (job_.stage) {
        case HaulStage::Pickup: return job_.from;
        case HaulStage::Deliver: return job_.to;
        case HaulStage::Report: return depot_;
        default: return {};
    }
}

std::string Trucking::title() const { return haul_name(job_.kind); }

std::string Trucking::detail() const {
    switch (job_.stage) {
        case HaulStage::Pickup:
            return job_.kind == HaulKind::Cattle ? "pick up cattle at " + job_.from_name + " (the stock-trailer rig) for " + job_.to_name
                                                 : std::string(job_.rush ? "RUSH: " : "") + "pick up " + job_.cargo + " at " + job_.from_name + " for " + job_.to_name +
                                                       (job_.fragile ? " (fragile)" : "");
        case HaulStage::Deliver: return "take " + job_.cargo + " to " + job_.to_name + (job_.rush ? " (RUSH)" : "");
        case HaulStage::Report: return "back to the boss at the depot for your pay (" + std::to_string(job_.pay) + " kr)";
        default: return "";
    }
}

TruckEvent Trucking::update(const TruckFrame& frame) {
    message_time_ = std::max(0.0F, message_time_ - frame.dt);
    nag_ = std::max(0.0F, nag_ - frame.dt);
    if (call_pending_) { call_pending_ = false; return TruckEvent::CallCattle; }
    if (!hired_ || (job_.stage != HaulStage::Pickup && job_.stage != HaulStage::Deliver)) return TruckEvent::None;
    const bool pickup = job_.stage == HaulStage::Pickup;
    if (!pickup) {
        // On the road with it: the clock runs, and every knock the rig takes is a knock to the load.
        job_.elapsed += frame.dt;
        if (!frame.driving.empty() && right_rig(frame.driving)) {
            if (frame.driving == job_.rig && job_.rig_health >= 0) job_.damage += std::max(0.0F, job_.rig_health - frame.health);
            job_.rig = frame.driving;
            job_.rig_health = frame.health;
        }
    }
    if (flat(frame.player, target()) > stop_radius) { job_.work = 0; return TruckEvent::None; }
    const auto nag = [&](std::string text) { if (nag_ <= 0) { say(std::move(text)); nag_ = 5; } };
    if (frame.driving.empty()) { nag("Bring a Verda Transporto rig here to " + std::string(pickup ? "load" : "unload")); return TruckEvent::None; }
    if (!right_rig(frame.driving)) {
        nag(job_.kind == HaulKind::Cattle ? "Cattle go in the company's stock-trailer rig - it's in the yard at the depot"
                                          : "Take one of Verda Transporto's box-trailer rigs from the yard at the depot");
        return TruckEvent::None;
    }
    if (std::abs(frame.speed) > still) { job_.work = 0; nag("Stop here to " + std::string(pickup ? "load" : "unload")); return TruckEvent::None; }
    job_.work += frame.dt;
    if (job_.work < work_seconds) {
        say(pickup ? (job_.kind == HaulKind::Cattle ? "Loading cattle up the chute..." : job_.kind == HaulKind::Import ? "The crane is loading a container..." : "Loading...")
                   : (job_.kind == HaulKind::Cattle ? "Unloading the cattle..." : job_.kind == HaulKind::Supermarket ? "Unloading at the dock - the shelf-stackers are waiting..." : "Unloading..."), .4F);
        return TruckEvent::None;
    }
    job_.work = 0;
    if (pickup) {
        if (job_.kind == HaulKind::Cattle) { job_.work = work_seconds - 3; return TruckEvent::LoadCattle; }   // (again in 3 s if none)
        job_.stage = HaulStage::Deliver;
        job_.elapsed = job_.damage = 0;
        job_.rig = frame.driving; job_.rig_health = frame.health;
        say("Loaded: " + job_.cargo + ". Due at " + job_.to_name + " in " + clock(job_.allow) + (job_.fragile ? " - fragile, mind the knocks" : ""), 6);
        return TruckEvent::Loaded;
    }
    const bool cattle = job_.kind == HaulKind::Cattle;
    if (cattle) job_.pay += job_.head * head_pay;
    if (job_.kind == HaulKind::Supermarket) stocked_ = job_.store;
    settle(frame.player);
    return cattle ? TruckEvent::ShipCattle : TruckEvent::Delivered;
}

int Trucking::settle(Vector3 here) {
    // The pay: the trip's rate, on time or late, in what condition, and the run of clean ones.
    HaulReceipt r;
    r.rate = job_.pay;
    r.late = std::max(0.0F, job_.elapsed - job_.allow);
    r.on_time = r.late <= 0;
    r.condition = job_.condition();
    const float timing = r.on_time ? 1 + on_time_bonus : 1 - std::min(late_most, r.late / std::max(1.0F, job_.allow) * .8F);
    const bool clean = r.on_time && r.condition >= 95;
    streak_ = clean ? streak_ + 1 : 0;
    r.streak = streak_;
    const float bonus = 1 + streak_step * static_cast<float>(std::min(streak_, streak_most));
    r.paid = std::max(10, static_cast<int>(std::lround(static_cast<float>(r.rate) * timing * (.5F + .5F * r.condition / 100) * bonus / 10)) * 10);
    receipt_ = r;
    pay_ += r.paid;
    earned_ += r.paid;
    const int before = grade();
    ++trips_;
    // Dispatch: paid on the spot, and the next load over the radio (no drive back to the boss).
    std::string text = "Dispatch: " + std::to_string(r.paid) + " kr - " +
                       (r.on_time ? "on time" : "late by " + clock(r.late)) + ", cargo " + std::to_string(static_cast<int>(r.condition)) + "%";
    if (streak_ >= 2) text += ", " + std::to_string(streak_) + " clean in a row";
    if (grade() > before) text += std::string(". Promoted: ") + grade_name() + (grade() == 2 ? " - rush loads now" : "");
    job_ = next_job(world_, here);
    text += job_.kind != HaulKind::None ? ". Next: " + detail() : std::string(". See the boss for the next load");
    say(text, 9);
    return r.paid;
}

void Trucking::cattle_loaded(int head) {
    if (job_.kind != HaulKind::Cattle || job_.stage != HaulStage::Pickup) return;
    if (head > 0) {
        job_.head = head;
        job_.cargo = std::to_string(head) + " head of cattle";
        job_.stage = HaulStage::Deliver;
        job_.work = 0;
        say(job_.cargo + " up the chute. Take them to " + job_.to_name, 5);
        return;
    }
    // None in the corral yet: the family is bringing them (ask again now and then).
    if (++cattle_tries_ % 5 == 0) call_pending_ = true;
    say("No cattle in the corral yet - the family is bringing them in. Wait here", 3);
}

std::int64_t Diesel::fill(float& fuel, float dt, bool company, std::int64_t& money, float& owed, float tanks) {
    if (fuel >= 1 || dt <= 0) return 0;
    tanks = std::max(1.0F, tanks);
    const float price = tank_price * tanks;
    float add = std::min(1 - fuel, fill_per_second / tanks * dt);
    if (company) { fuel = std::min(1.0F, fuel + add); return 0; }
    add = std::min(add, std::max(0.0F, (static_cast<float>(money) - owed) / price));
    if (add <= 0) return 0;
    fuel = std::min(1.0F, fuel + add);
    owed += add * price;
    const auto whole = std::min(money, static_cast<std::int64_t>(owed));
    owed -= static_cast<float>(whole);
    money -= whole;
    return whole;
}

std::string Trucking::serialise() const {
    std::ostringstream out;
    out << "hired=" << (hired_ ? 1 : 0) << "\ntrips=" << trips_ << "\nearned=" << earned_ << "\nstreak=" << streak_ << "\n";
    // The load in hand, so a load on the road survives a reload.
    if (job_.kind != HaulKind::None && (job_.stage == HaulStage::Pickup || job_.stage == HaulStage::Deliver)) {
        out << "job=" << static_cast<int>(job_.kind) << "\nstage=" << static_cast<int>(job_.stage) << "\ncargo=" << job_.cargo
            << "\nfrom_name=" << job_.from_name << "\nto_name=" << job_.to_name << "\nfrom=" << point(job_.from) << "\nto=" << point(job_.to)
            << "\nranch=" << job_.ranch << "\nstore=" << job_.store << "\nhead=" << job_.head << "\npay=" << job_.pay << "\nallow=" << job_.allow
            << "\nelapsed=" << job_.elapsed << "\ndamage=" << job_.damage << "\nfragile=" << job_.fragile << "\nrush=" << job_.rush << "\n";
    }
    return out.str();
}

bool Trucking::parse(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    bool any = false;
    Haul job;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq), value = line.substr(eq + 1);
        try {
            if (key == "hired") { hired_ = std::stoi(value) != 0; any = true; }
            else if (key == "trips") trips_ = std::max(0, std::stoi(value));
            else if (key == "earned") earned_ = std::max<std::int64_t>(0, std::stoll(value));
            else if (key == "streak") streak_ = std::max(0, std::stoi(value));
            else if (key == "job") job.kind = static_cast<HaulKind>(std::clamp(std::stoi(value), 0, static_cast<int>(HaulKind::Supermarket)));
            else if (key == "stage") job.stage = static_cast<HaulStage>(std::clamp(std::stoi(value), 0, 3));
            else if (key == "cargo") job.cargo = value;
            else if (key == "from_name") job.from_name = value;
            else if (key == "to_name") job.to_name = value;
            else if (key == "from") job.from = read_point(value);
            else if (key == "to") job.to = read_point(value);
            else if (key == "ranch") job.ranch = std::stoi(value);
            else if (key == "store") job.store = std::stoi(value);
            else if (key == "head") job.head = std::max(0, std::stoi(value));
            else if (key == "pay") job.pay = std::max(0, std::stoi(value));
            else if (key == "allow") job.allow = std::stof(value);
            else if (key == "elapsed") job.elapsed = std::stof(value);
            else if (key == "damage") job.damage = std::stof(value);
            else if (key == "fragile") job.fragile = std::stoi(value) != 0;
            else if (key == "rush") job.rush = std::stoi(value) != 0;
        } catch (...) { return false; }
    }
    job_ = {};
    if (hired_ && job.kind != HaulKind::None && (job.stage == HaulStage::Pickup || job.stage == HaulStage::Deliver)) {
        job_ = job;
        // Cattle not yet loaded: the family is asked to bring them again.
        if (job_.kind == HaulKind::Cattle && job_.stage == HaulStage::Pickup) { call_pending_ = true; cattle_tries_ = 0; }
    }
    return any;
}

} // namespace outland::game::freight
