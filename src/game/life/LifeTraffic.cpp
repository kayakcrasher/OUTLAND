// Island life's cars: households drive their own vehicles on longer trips. Off-screen a car moves
// along its road route on the island clock; near the player the real vehicle is driven by an
// autopilot through VehicleSystem's physics, keeping right, slowing for corners and stopping for
// people and cars ahead. The driver walks out to the car, drives, parks near the destination and
// walks in.
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#ifdef OUTLAND_BALLPARK_LOTS
#include "outland/world/ballpark_lots/Lots.hpp"
#endif
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::life {
namespace {
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
Vector3 rotate(Vector3 local, float yaw_degrees) {
    const float a = yaw_degrees * DEG2RAD;
    return {local.x * std::cos(a) + local.z * std::sin(a), 0, -local.x * std::sin(a) + local.z * std::cos(a)};
}
constexpr float walk_speed = 1.4F; // m/s, island time
// Whether a car parked at p would stand in the way of traffic: in any road's lanes. (A street 10 m wide
// or more has a parking lane at its kerb.)
bool in_the_lanes(const world::roads::RoadGraph& roads, Vector3 p) {
    for (const auto& edge : roads.edges()) {
        const Vector3 a = roads.nodes()[static_cast<std::size_t>(edge.a)], b = roads.nodes()[static_cast<std::size_t>(edge.b)];
        const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
        const float t = l2 < 1e-6F ? 0 : std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l2, 0.0F, 1.0F);
        const float clear = edge.width >= 10 ? edge.width * .5F - 2.6F : edge.width * .5F + 1;
        if (std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t) < clear) return true;
    }
    return false;
}
#ifdef OUTLAND_BALLPARK_LOTS
// The ballpark whose car park a spot is in a bay of, and the bay (-1: none).
int ballpark_bay(const std::array<world::ballpark::Site, 5>& sites, Vector3 spot, const world::ballpark::Site*& site) {
    for (const auto& s : sites)
        if (const int bay = world::ballpark_lots::bay_at(s, spot); bay >= 0) {site = &s; return bay;}
    return -1;
}
#endif
}

void LifeSimulation::bind_vehicles(vehicles::VehicleSystem* vehicles, world::VerdaRegion* region) {
    if (vehicles_ && vehicles_ != vehicles)
        for (const auto& car : island_.cars) vehicles_->clear_autopilot(car.vehicle);
    vehicles_ = vehicles && region ? vehicles : nullptr;
    region_ = vehicles_ ? region : nullptr;
    car_parks_ = {};
#ifdef OUTLAND_BALLPARK_LOTS
    if (region_ && world::ballpark_lots::installed(*region_)) car_parks_ = world::ballpark::find(*region_);
#endif
    signals_ = region_ ? world::roads::find_signals(*region_) : std::vector<world::roads::Signal>{};
    cars_.assign(island_.cars.size(), {});
    for (std::size_t i = 0; i < cars_.size(); ++i) {cars_[i].position = island_.cars[i].spot; cars_[i].yaw = island_.cars[i].yaw;}
}

void LifeSimulation::reset_cars() {
    cars_.assign(island_.cars.size(), {});
    for (std::size_t i = 0; i < cars_.size(); ++i) {
        const auto& info = island_.cars[i];
        auto& car = cars_[i];
        car.position = info.spot; car.yaw = info.yaw;
        if (!vehicles_) continue;
        vehicles_->clear_autopilot(info.vehicle);
        // Every session starts with the cars parked at home.
        car.lost = vehicles_->find(info.vehicle) < 0 || !vehicles_->place(*region_, info.vehicle, info.spot, info.yaw);
    }
}

Vector3 LifeSimulation::car_door(int index) const {
    const auto& car = cars_[static_cast<std::size_t>(index)];
    const Vector3 side = rotate({-1.5F, 0, .3F}, car.yaw); // driver's side, on the left
    return {car.position.x + side.x, car.position.y, car.position.z + side.z};
}

int LifeSimulation::car_of(std::string_view vehicle) const {
    for (std::size_t i = 0; i < island_.cars.size(); ++i) if (island_.cars[i].vehicle == vehicle) return static_cast<int>(i);
    return -1;
}

bool LifeSimulation::car_moving(std::string_view vehicle) const {
    const int i = car_of(vehicle);
    return i >= 0 && i < static_cast<int>(cars_.size()) && !cars_[static_cast<std::size_t>(i)].lost && cars_[static_cast<std::size_t>(i)].driving;
}

bool LifeSimulation::wants_car(const Resident& r, Vector3 from) const {
    if (!vehicles_ || r.car < 0 || static_cast<std::size_t>(r.car) >= cars_.size() || r.place < 0) return false;
    const auto& car = cars_[static_cast<std::size_t>(r.car)];
    if (car.lost || car.driving) return false;
    const Vector3 door = island_.places[static_cast<std::size_t>(r.place)].door;
    return flat(from, door) > config_.drive_distance && flat(from, car.position) < config_.car_reach &&
           flat(car.position, door) > config_.drive_distance * .5F;
}

void LifeSimulation::parking(int index, int place, Vector3& spot, float& yaw) const {
    const auto& info = island_.cars[static_cast<std::size_t>(index)];
    if (place == info.home) {spot = info.spot; yaw = info.yaw; return;}
    const Vector3 door = island_.places[static_cast<std::size_t>(place)].door;
    const auto* asset = vehicles_->asset(*region_, info.vehicle);
    const auto* definition = asset ? vehicles_->definition(*asset) : nullptr;
    const float scale = asset && definition ? asset->size.x / definition->width : 1;
    const auto free = [&](Vector3 p, float facing, float room = 5.5F) {
        for (std::size_t j = 0; j < cars_.size(); ++j) {
            if (static_cast<int>(j) == index || cars_[j].lost) continue;
            if (flat(cars_[j].position, p) < room || (cars_[j].driving && flat(cars_[j].park, p) < room)) return false;
        }
        return !definition || !vehicles_->blocked(*region_, p, facing, *definition, scale, info.vehicle);
    };
#ifdef OUTLAND_BALLPARK_LOTS
    // To a ball game: a bay in the park's own car park, the nearest the gate that is free.
    if (island_.places[static_cast<std::size_t>(place)].kind == PlaceKind::Ballpark)
        for (const auto& site : car_parks_) {
            if (site.team < 0 || flat(site.to_world({0, 0, world::ballpark::gate.z}), door) > 30) continue;
            for (const auto& bay : world::ballpark_lots::plan())
                if (const Vector3 p = site.to_world(bay.at); free({p.x, p.y + .1F, p.z}, site.yaw, 2.4F)) {spot = {p.x, p.y + .1F, p.z}; yaw = site.yaw; return;}   // (on the paving, not the land under it)
        }
#endif
    const auto road = roads_.nearest(door);
    if (road.edge >= 0 && road.distance < 150) {
        // Kerbside on the door's side, facing the way that side's traffic runs, and walk the rest
        // (a yard or a field is no place to drive). Wide streets have a parking lane; narrower
        // roads park on the verge.
        const Vector3 right{-road.direction.z, 0, road.direction.x};
        const float side = (door.x - road.point.x) * right.x + (door.z - road.point.z) * right.z >= 0 ? 1.0F : -1.0F;
        const float offset = road.width >= 10 ? road.width * .5F - 2.2F : road.width * .5F + 1.4F;
        const Vector3 base{road.point.x + right.x * side * offset, 0, road.point.z + right.z * side * offset};
        const Vector3 facing = side > 0 ? road.direction : Vector3Scale(road.direction, -1);
        const float facing_yaw = std::atan2(facing.x, facing.z) * RAD2DEG;
        for (const int k : {0, 1, -1, 2, -2, 3, -3, 4, -4, 5, -5}) {
            const Vector3 p{base.x + road.direction.x * 6.5F * k, 0, base.z + road.direction.z * 6.5F * k};
            if (free(p, facing_yaw) && !in_the_lanes(roads_, p)) {spot = p; yaw = facing_yaw; return;}
        }
    }
    // No road near, or the kerb is full: a clear patch near the door.
    for (const float radius : {6.0F, 9.0F, 12.0F, 16.0F})
        for (int a = 0; a < 12; ++a) {
            const float angle = a * 2 * PI / 12;
            const Vector3 p{door.x + std::cos(angle) * radius, 0, door.z + std::sin(angle) * radius};
            const float facing_yaw = std::atan2(door.x - p.x, door.z - p.z) * RAD2DEG + 90;
            if (free(p, facing_yaw) && !in_the_lanes(roads_, p)) {spot = p; yaw = facing_yaw; return;}
        }
    // All taken: the nearest free kerb of any street round about, and a longer walk. Never the road
    // itself: every car with nowhere to go used to be left there, one on top of another (BUG-052).
    float best = 1e9F;
    for (const auto& edge : roads_.edges()) {
        const Vector3 a = roads_.nodes()[static_cast<std::size_t>(edge.a)], b = roads_.nodes()[static_cast<std::size_t>(edge.b)];
        if (edge.one_way || edge.ramp || edge.length < 6.5F) continue;
        const Vector3 along{(b.x - a.x) / edge.length, 0, (b.z - a.z) / edge.length}, right{-along.z, 0, along.x};
        const float offset = edge.width >= 10 ? edge.width * .5F - 2.2F : edge.width * .5F + 1.4F;
        for (float at = 3.25F; at < edge.length - 3; at += 6.5F)
            for (const float side : {1.0F, -1.0F}) {
                const Vector3 p{a.x + along.x * at + right.x * side * offset, 0, a.z + along.z * at + right.z * side * offset};
                const float walk = flat(p, door);
                if (walk >= best || walk > 400) continue;
                const float facing_yaw = std::atan2(along.x * side, along.z * side) * RAD2DEG;
                if (free(p, facing_yaw) && !in_the_lanes(roads_, p)) {best = walk; spot = p; yaw = facing_yaw;}
            }
    }
    if (best < 1e8F) return;
    // Nowhere at all: at the door.
    spot = door;
    yaw = road.edge >= 0 ? std::atan2(road.direction.x, road.direction.z) * RAD2DEG : 0;
}

void LifeSimulation::start_drive(Resident& r) {
    auto& car = cars_[static_cast<std::size_t>(r.car)];
    if (car.lost) {leave_car(r, false); return;}
    r.trip = Trip::Driving;
    car.driving = true;
    route_car(r);
}

void LifeSimulation::route_car(Resident& r) {
    auto& car = cars_[static_cast<std::size_t>(r.car)];
    car.destination = r.place;
    parking(r.car, r.place, car.park, car.park_yaw);
    // Pull straight out of the space before turning for the road, and come into the next one
    // straight: turning on the spot clips whatever the car is parked beside.
    const Vector3 ahead = rotate({0, 0, 7}, car.yaw), into = rotate({0, 0, 7}, car.park_yaw);
    const Vector3 out{car.position.x + ahead.x, 0, car.position.z + ahead.z};
    const Vector3 in{car.park.x - into.x, 0, car.park.z - into.z};
    // (A ballpark's car park has its own ways between the bays and the road in.)
    std::vector<Vector3> leaving{out}, coming{in};
    car.lot_out = car.lot_in = 0;
#ifdef OUTLAND_BALLPARK_LOTS
    namespace lots = world::ballpark_lots;
    const world::ballpark::Site* site = nullptr;
    const auto lot_way = [&](const std::vector<Vector3>& way) {
        std::vector<Vector3> points;
        for (const auto& p : way) {const Vector3 w = site->to_world(p); points.push_back({w.x, 0, w.z});}
        return points;
    };
    if (const int bay = ballpark_bay(car_parks_, car.position, site); bay >= 0) {
        // (Nose first out of the back of the bay, if that is the way the car stands in it.)
        const auto turn = std::abs(std::remainder(car.yaw - site->yaw, 360.0F));
        const auto& from = lots::plan()[static_cast<std::size_t>(bay)];
        if (turn < 60) {
            leaving = lot_way(lots::way_out(from)); leaving.push_back(lot_way({lots::mouth})[0]);
            car.lot_out = lots::length(from.at, lots::way_out(from), lots::mouth);
        }
    }
    if (const int bay = ballpark_bay(car_parks_, car.park, site); bay >= 0) {
        const auto& to = lots::plan()[static_cast<std::size_t>(bay)];
        coming = lot_way(lots::way_in(to));
        coming.insert(coming.begin(), lot_way({lots::mouth})[0]);
        car.lot_in = lots::length(lots::mouth, lots::way_in(to), to.at);
    }
#endif
    const auto middle = roads_.route(leaving.back(), coming.front());
    car.route = {};
    car.route.points.push_back({car.position.x, 0, car.position.z});
    const auto add = [&](Vector3 p, float lane) {car.route.lane.push_back(lane); car.route.points.push_back({p.x, 0, p.z});};
    for (std::size_t i = 0; i + 1 < leaving.size(); ++i) add(leaving[i], 0);
    for (std::size_t i = 0; i < middle.points.size(); ++i) add(middle.points[i], i == 0 ? 0.0F : middle.lane[i - 1]);
    for (std::size_t i = 1; i < coming.size(); ++i) add(coming[i], 0);
    add(car.park, 0);
    for (std::size_t i = 0; i + 1 < car.route.points.size(); ++i) car.route.length += flat(car.route.points[i], car.route.points[i + 1]);
    car.route.complete = middle.complete;
    car.progress = 0;
    car.stuck = car.reverse = car.waiting = car.yielding = 0;
    car.attempts = 0;
    car.drift = {}; car.crawl = 0;
    // Somewhere this close is no drive at all, and no road goes there: get out and walk.
    if (car.route.length < 25 || !car.route.complete) {park_car(r.car, true); leave_car(r, false);}
}

void LifeSimulation::park_car(int index, bool where_it_stands) {
    auto& car = cars_[static_cast<std::size_t>(index)];
    const auto& id = island_.cars[static_cast<std::size_t>(index)].vehicle;
    car.driving = false;
    if (!vehicles_) return;
    if (car.physical) {
        vehicles_->clear_autopilot(id);
        car.physical = false;
        if (const int v = vehicles_->find(id); v >= 0) {
            car.position = vehicles_->vehicles()[static_cast<std::size_t>(v)].position;
            car.yaw = vehicles_->vehicles()[static_cast<std::size_t>(v)].yaw;
        }
        return;
    }
    if (!where_it_stands) {car.position = car.park; car.yaw = car.park_yaw;}
    vehicles_->place(*region_, id, car.position, car.yaw);
}

void LifeSimulation::leave_car(Resident& r, bool frightened) {
    const Vector3 out = r.car >= 0 ? car_door(r.car) : position(r);
    r.trip = Trip::Walk;
    r.from = out; r.body = out;
    r.depart = clock_.minutes;
    const Vector3 door = r.place >= 0 ? island_.places[static_cast<std::size_t>(r.place)].door : out;
    r.arrive = clock_.minutes + flat(out, door) / walk_speed / 60;
    if (frightened) {
        r.fear = 1;
        r.shelter_until = std::max(r.shelter_until, clock_.minutes + config_.shelter_minutes);
    }
}

LifeSimulation::Taken LifeSimulation::take_car(std::string_view vehicle) {
    const int index = car_of(vehicle);
    if (index < 0 || static_cast<std::size_t>(index) >= cars_.size() || cars_[static_cast<std::size_t>(index)].lost) return {};
    auto& car = cars_[static_cast<std::size_t>(index)];
    const int owner = island_.cars[static_cast<std::size_t>(index)].owner;
    Taken taken{owner, false, car.position};
    if (vehicles_) vehicles_->clear_autopilot(vehicle);
    if (car.driving) {
        taken.occupied = true;
        car.driving = car.physical = false;
        auto& r = island_.residents[static_cast<std::size_t>(owner)];
        leave_car(r, true);
        replan(r);
    }
    car.lost = true;
    return taken;
}

void LifeSimulation::creep(int index, float dt, Vector3 player, characters::NpcSystem& npcs, int& driven) {
    auto& car = cars_[static_cast<std::size_t>(index)];
    const auto& info = island_.cars[static_cast<std::size_t>(index)];
    auto& r = island_.residents[static_cast<std::size_t>(info.owner)];
    // The way, its corners rounded: the middle of a stretch of it some metres long, which is square to
    // the bay again by the time the car is in it.
    constexpr float half = 3;
    const auto way = [&](float at, float* yaw = nullptr) {
        const float reach = std::clamp(std::min(at, car.route.length - at), .05F, half);
        Vector3 sum{};
        for (int k = -4; k <= 4; ++k) sum = Vector3Add(sum, world::roads::route_point(car.route, at + reach * static_cast<float>(k) / 4));
        if (yaw) {
            const Vector3 a = world::roads::route_point(car.route, at - reach), b = world::roads::route_point(car.route, at + reach);
            *yaw = std::atan2(b.x - a.x, b.z - a.z) * RAD2DEG;
        }
        return Vector3Scale(sum, 1.0F / 9);
    };
    if (car.physical) {
        // In off the road: on from where the autopilot had it.
        car.progress = std::max(car.progress, world::roads::route_progress(car.route, car.position, car.progress));
        if (const int v = vehicles_->find(info.vehicle); v >= 0) car.crawl = std::clamp(vehicles_->vehicles()[static_cast<std::size_t>(v)].speed, 0.0F, 6.0F);
        const Vector3 on = way(car.progress);
        car.drift = {car.position.x - on.x, 0, car.position.z - on.z};
        vehicles_->clear_autopilot(info.vehicle);
        car.physical = false; --driven;
    }
    // Whoever is in the way over the next few metres.
    const float remaining = car.route.length - car.progress;
    bool person = false, player_there = false, vehicle = false;
    const characters::NpcInstance* in_the_way = nullptr;
    const auto* wheel = vehicles_->driver();
    for (const float ahead : {2.6F, 4.2F, 5.8F, 7.0F}) {
        if (ahead > remaining + 2.4F) break;
        const Vector3 p = way(std::min(car.progress + ahead, car.route.length));
        player_there = player_there || (!wheel && flat(p, player) < 1.5F);
        for (const auto& actor : npcs.actors())
            if (!person && actor.active && actor.state != characters::NpcState::Dead && ahead < 6 && flat(p, actor.position) < 1.4F) {person = true; in_the_way = &actor;}
        for (const auto& other : vehicles_->vehicles())
            if (other.id != info.vehicle && std::abs(other.position.y - car.position.y) < 4 && flat(p, other.position) < 2.2F && flat(car.position, other.position) > 1.2F) {
                if (wheel && wheel->id == other.id) player_there = true;
                else vehicle = true;
            }
    }
    const bool wait = player_there || (person && car.waiting < 15) || (vehicle && car.waiting < 6.0F + static_cast<float>(index % 7));
    if (person || vehicle || player_there) car.waiting += dt;
    else car.waiting = std::max(0.0F, car.waiting - dt * 2);
    if (person && car.waiting > 1.5F && in_the_way->resident >= 0) {   // (asked to step aside)
        const Vector3 side = rotate({3, 0, 0}, car.yaw);
        const float away = (in_the_way->position.x - car.position.x) * side.x + (in_the_way->position.z - car.position.z) * side.z >= 0 ? 1.0F : -1.0F;
        npcs.direct_resident(in_the_way->resident, Vector3Add(in_the_way->position, Vector3Scale(side, away)), .5F, false);
    }
    const float want = wait ? 0.0F : std::min(4.0F, .5F + remaining * .7F);
    car.crawl = car.crawl > want ? std::max(want, car.crawl - 6 * dt) : std::min(want, car.crawl + 2.2F * dt);
    car.progress += car.crawl * dt;
    if (car.progress >= car.route.length - .03F) {park_car(index, false); leave_car(r, false); return;}
    car.drift = Vector3Scale(car.drift, std::max(0.0F, 1 - car.crawl * dt * .35F));
    float yaw = car.yaw;
    const Vector3 at = Vector3Add(way(car.progress, &yaw), car.drift);
    // (Turned no faster than it rolls: it comes round, never snaps.)
    const float turn = std::clamp(std::remainder(yaw - car.yaw, 360.0F), -(car.crawl * dt * 25 + .01F), car.crawl * dt * 25 + .01F);
    if (car.crawl <= 0) return;
    vehicles_->place(*region_, info.vehicle, {at.x, car.position.y, at.z}, car.yaw + turn);
    if (const int v = vehicles_->find(info.vehicle); v >= 0) {car.position = vehicles_->vehicles()[static_cast<std::size_t>(v)].position; car.yaw = vehicles_->vehicles()[static_cast<std::size_t>(v)].yaw;}
}

void LifeSimulation::drive(int index, float dt, Vector3 player, characters::NpcSystem& npcs, int& driven) {
    auto& car = cars_[static_cast<std::size_t>(index)];
    const auto& info = island_.cars[static_cast<std::size_t>(index)];
    auto& r = island_.residents[static_cast<std::size_t>(info.owner)];
    if (car.progress < car.lot_out || car.route.length - car.progress < car.lot_in)
        if (flat(car.position, player) < 450 && !theirs(car.position, player, config_.car_release)) {creep(index, dt, player, npcs, driven); return;}
    if (!car.physical) {
        const float near = flat(car.position, player);
        const bool other_game = theirs(car.position, player, config_.car_release);   // (LAN: seen when its game says so)
        if (near < config_.car_radius && driven < config_.max_driven && !other_game) {
            car.physical = true; ++driven;
            vehicles_->place(*region_, info.vehicle, car.position, car.yaw);
            car.stuck = car.reverse = car.waiting = car.yielding = 0; car.attempts = 0;
        } else {
            // Within sight it keeps to real speeds; far off it runs on the island clock.
            const float speed = near < 450 ? 12.0F : config_.car_speed * config_.time_scale;
            car.progress += dt * speed;
            if (car.progress >= car.route.length) {park_car(index, false); leave_car(r, false); return;}
            float yaw = car.yaw;
            car.position = world::roads::route_point(car.route, car.progress, &yaw);
            car.yaw = yaw;
            if (near < 450 && !other_game) vehicles_->place(*region_, info.vehicle, car.position, car.yaw);
            return;
        }
    }
    const int v = vehicles_->find(info.vehicle);
    if (v < 0) return;
    const auto& runtime = vehicles_->vehicles()[static_cast<std::size_t>(v)];
    car.position = runtime.position; car.yaw = runtime.yaw;
    if (flat(runtime.position, player) > config_.car_release) {
        // Out of sight again: back to the island clock from where it got to.
        vehicles_->clear_autopilot(info.vehicle);
        car.physical = false; --driven;
        car.progress = world::roads::route_progress(car.route, runtime.position, car.progress);
        return;
    }
    car.progress = world::roads::route_progress(car.route, runtime.position, car.progress);
    const float remaining = car.route.length - car.progress, speed = runtime.speed;
    vehicles::VehicleInput input;
    if (remaining < 2.5F || (remaining < 6 && std::abs(speed) < .6F)) {
        // Stopping is the foot brake (reverse throttle while rolling): the handbrake slides.
        input.throttle = speed > .5F ? -1.0F : 0.0F;
        input.parking = std::abs(speed) <= .5F;
        vehicles_->set_autopilot(info.vehicle, input);
        if (std::abs(speed) < .3F) {park_car(index, true); leave_car(r, false);}
        return;
    }
    // Who is in the lane ahead. People: stop and wait for them. Cars: keep a gap, following at
    // the speed that holds it rather than stopping dead and pulling away again (that is how a
    // queue turns into a jam), and go round one standing in the road - parked, broken down, or a
    // queue that has not moved for a long while - once the other lane is clear.
    const Vector3 forward{std::sin(runtime.yaw * DEG2RAD), 0, std::cos(runtime.yaw * DEG2RAD)};
    const Vector3 left{forward.z, 0, -forward.x};
    if (car.passing > 0) car.passing -= dt;
    const float shift = car.passing > 0 ? 3.2F : 0.0F;   // the lane being driven in: ours, or the other one while passing
    const auto relative = [&](Vector3 p, float& ahead, float& side) {
        const float x = p.x - runtime.position.x, z = p.z - runtime.position.z;
        ahead = x * forward.x + z * forward.z;
        side = x * left.x + z * left.z;
    };
    // Pure pursuit on the lane-offset route (over in the other lane while passing).
    Vector3 target = world::roads::route_point(car.route, car.progress + 4.5F + std::abs(speed) * .7F);
    target = Vector3Add(target, Vector3Scale(left, shift));
    const float want = std::atan2(target.x - runtime.position.x, target.z - runtime.position.z) * RAD2DEG;
    const float error = std::remainder(want - runtime.yaw, 360.0F);
    input.steer = std::clamp(error / 25.0F, -1.0F, 1.0F);
    // Bends: slow for each in good time, to the speed its radius allows (a gentle sweep at
    // nearly full speed, a right-angle turn at walking-to-jogging pace), not a flat 5 m/s.
    float limit = world::roads::route_speed_limit(car.route, car.progress, 11.0F, 8.0F + speed * speed / 5.0F, 2.6F, 3.0F);
    if (std::abs(error) > 45) limit = std::min(limit, 3.5F);
    if (car.passing > 0) limit = std::min(limit, 6.0F);
    // Pulling out of and into a parking space, gently.
    const float first_leg = car.route.points.size() > 1 ? flat(car.route.points[0], car.route.points[1]) : 0;
    const float last_leg = car.route.points.size() > 1 ? flat(car.route.points[car.route.points.size() - 2], car.route.points.back()) : 0;
    if (car.progress < first_leg + 3 || remaining < last_leg + 3) limit = std::min(limit, 4.0F);
    limit = std::min(limit, std::max(1.5F, std::sqrt(2 * 2.5F * remaining)));
    const float reach = 4.0F + std::abs(speed) * 1.3F + 2.5F;
    const auto in_lane = [&](Vector3 p) {
        float ahead = 0, side = 0;
        relative(p, ahead, side);
        return ahead > 1.5F && ahead < reach && std::abs(side - shift) < 1.6F;
    };
    // People at the edge of the lane (on the kerb, stepping out, crossing towards us): ease off
    // so a step into the road is a stop, not a hit.
    const auto beside_lane = [&](Vector3 p) {
        float ahead = 0, side = 0;
        relative(p, ahead, side);
        return ahead > 1.5F && ahead < reach + 8 && std::abs(side - shift) < 3.4F;
    };
    // (The player at the wheel is a car, met in the cars below - followed, and gone round when it
    // stands; only the player on foot is a person to stop for. A player's car stopped in a lane
    // used to hold the traffic both ways for good.)
    const bool on_foot = !vehicles_->driver();
    const bool player_in_lane = on_foot && in_lane(player);
    bool blocked = player_in_lane, wary = on_foot && beside_lane(player);
    const characters::NpcInstance* in_the_way = nullptr;
    for (const auto& actor : npcs.actors())
        if (actor.active && actor.state != characters::NpcState::Dead) {
            if (!in_the_way && in_lane(actor.position)) in_the_way = &actor;
            wary = wary || beside_lane(actor.position);
        }
    blocked = blocked || in_the_way;
    // Someone standing in the road (chatting outside a trailer, waiting about) is asked to step
    // aside once the car has waited a moment; whoever won't (or can't) is driven round, slowly,
    // once the other lane is clear - a person in the lane used to hold a car, and everything
    // behind it, for as long as they stood there: on a narrow lane, both ways at once.
    if (in_the_way && car.waiting > 1.5F && in_the_way->resident >= 0) {
        float ahead = 0, side = 0;
        relative(in_the_way->position, ahead, side);
        const float away = side - shift >= 0 ? 1.0F : -1.0F;
        npcs.direct_resident(in_the_way->resident, Vector3Add(in_the_way->position, Vector3Scale(left, away * (3.6F - std::abs(side - shift)))), .5F, false);
    }
    if (wary) limit = std::min(limit, 5.0F);
    // The car ahead in the lane, and whether the other lane is clear to pass.
    float gap = 1e9F, lead_speed = 0;
    bool lead_standing = false, lead_parked = false, give_way = false, other_lane_clear = true;
    // Crossing traffic: a car coming across our path (at a junction without lights, or one
    // running them) that will be where we are going within the next couple of seconds. We give
    // way to it if it gets there first, or it comes from our right; the other car, seeing us on
    // its left, carries on, so the two never both wait.
    bool crossing = false;
    const float own = std::max(std::abs(speed), 2.0F);
    for (const auto& other : vehicles_->vehicles()) {
        if (other.id == info.vehicle) continue;
        float ahead = 0, side = 0;
        relative(other.position, ahead, side);
        if (side > 1.8F && side < 5.2F && ahead > -8 && ahead < 45) other_lane_clear = false;
        if (std::abs(other.speed) > 1.5F && ahead > -2 && ahead < 30 && std::abs(side) < 30) {
            const Vector3 heading{std::sin(other.yaw * DEG2RAD), 0, std::cos(other.yaw * DEG2RAD)};
            const float across = heading.x * forward.x + heading.z * forward.z;
            if (std::abs(across) < .6F) {   // roughly at right angles to us
                for (float t = .4F; t <= 2.4F; t += .4F) {
                    const Vector3 them = Vector3Add(other.position, Vector3Scale(heading, other.speed * t));
                    const Vector3 us = world::roads::route_point(car.route, car.progress + 2.5F + own * t);
                    if (flat(them, us) < 3.2F) {
                        float a = 0, s2 = 0;
                        relative(them, a, s2);
                        // From our right (negative side) or there sooner: theirs.
                        crossing = side < 0 || std::abs(side) / std::abs(other.speed) < a / own;
                        break;
                    }
                }
            }
        }
        if (ahead <= 1.5F || ahead > 40 || std::abs(side - shift) > 1.7F) continue;
        if (ahead < gap) {
            gap = ahead;
            const float along = std::sin(other.yaw * DEG2RAD) * forward.x + std::cos(other.yaw * DEG2RAD) * forward.z;
            lead_speed = std::max(0.0F, other.speed * along);
            lead_standing = std::abs(other.speed) < .3F;
            lead_parked = lead_standing && !vehicles_->autopiloted(other.id) && !(vehicles_->driver() && vehicles_->driver()->id == other.id);
            give_way = other.id < info.vehicle;
        }
    }
    // The traffic signal ahead: stop at the line on red, and on amber when there's room to. Held
    // at a light, nobody tries to go round the queue.
    bool at_light = false;
    world::roads::SignalAhead light;
    if (!signals_.empty() && world::roads::signal_ahead(signals_, runtime.position, forward, signal_clock_, 60, light)) {
        if (world::roads::must_stop(light, speed)) {
            const float room = std::max(0.0F, light.distance - 2.5F);   // the front bumper on the line
            limit = std::min(limit, room < .4F ? 0.0F : std::sqrt(2 * 3.0F * room));
        }
        at_light = light.aspect != world::roads::Aspect::Green;
    }
    const bool following = gap < 40;
    if (following) {
        // A second and a bit of headway (five metres standing), closing gently on a slower car,
        // and never faster than lets us stop behind it should it brake hard.
        const float safe = 5.0F + std::abs(speed) * 1.2F;
        limit = std::min(limit, gap < 5.5F ? 0.0F : std::max(0.0F, lead_speed + (gap - safe) * .8F));
        limit = std::min(limit, std::sqrt(lead_speed * lead_speed + 2 * 3.5F * std::max(0.0F, gap - 5.0F)));
    }
    // Giving way to crossing traffic, unless we have waited long enough to go anyway (someone has
    // to, if it never thins out) or we're already in the junction.
    if (crossing && !at_light && car.yielding < 6) {
        car.yielding += dt;
        limit = std::min(limit, .0F);
    } else if (!crossing) car.yielding = std::max(0.0F, car.yielding - dt);
    // Something standing in our lane: go round it when the way is clear (sooner for a parked car).
    if (car.passing <= 0 && !at_light && following && lead_standing && gap < 16 && !blocked && other_lane_clear && remaining > gap + 15 &&
        car.waiting > (lead_parked ? 2.5F : 10.0F))
        car.passing = 3.0F + (gap + 10) / 4.0F;
    if (car.passing <= 0 && !at_light && blocked && other_lane_clear && remaining > 20 && car.waiting > 8)
        car.passing = 4.0F;
    if (car.passing > 0 && !other_lane_clear && shift > 0) limit = std::min(limit, 2.0F);
    // Standoffs (two or three cars nosing into the same junction, each waiting on another): after
    // a few seconds the one with the right of way (the lowest id) creeps on; after longer, each
    // takes its turn by its id, so no ring of cars waits for ever.
    const bool stopped_for_car = following && limit < .5F;
    const float turn = 7.0F + static_cast<float>(std::hash<std::string>{}(info.vehicle) % 50) * .1F;
    const bool priority = stopped_for_car && !at_light && !blocked && gap > 3.5F && ((!give_way && car.waiting > 3) || car.waiting > turn);
    if (priority) {limit = 2.5F; car.waiting += dt;}
    else if (blocked) {limit = 0; car.waiting += dt;}
    else if (stopped_for_car && !at_light) car.waiting += dt;
    else car.waiting = 0;
    // Wedged against something: back off and try again; after a few tries, park and walk.
    if (car.reverse > 0) {
        car.reverse -= dt;
        input.throttle = -.7F; input.steer = -input.steer;
        vehicles_->set_autopilot(info.vehicle, input);
        return;
    }
    if (!blocked && !at_light && limit > 1 && std::abs(speed) < .25F) car.stuck += dt;
    else car.stuck = 0;
    if (car.stuck > 2) {
        car.stuck = 0; car.reverse = 1.4F;
        if (++car.attempts > 5) {park_car(index, true); leave_car(r, false); return;}
    }
    // Throttle by how far below the limit we are; braking graded by how far over (a light touch
    // for a little, the full pedal well over or for a stop), never into reverse.
    input.throttle = std::clamp((limit - speed) * .35F, -1.0F, 1.0F);
    if (speed > limit + .8F) input.throttle = speed > .5F ? -std::clamp((speed - limit) * .35F, .25F, 1.0F) : 0.0F;
    if (limit <= .01F) input.throttle = speed > .5F ? -1.0F : 0.0F;
    if (limit <= .01F && std::abs(speed) <= .5F) input.parking = true;
    vehicles_->set_autopilot(info.vehicle, input);
}

bool LifeSimulation::mirror_car(int index, bool driven, characters::NpcSystem& npcs) {
    if (!vehicles_ || index < 0 || static_cast<std::size_t>(index) >= cars_.size() || cars_[static_cast<std::size_t>(index)].lost) return false;
    auto& car = cars_[static_cast<std::size_t>(index)];
    const auto& info = island_.cars[static_cast<std::size_t>(index)];
    if (!car.mirrored) {
        car.mirrored = true;
        if (car.physical) {vehicles_->clear_autopilot(info.vehicle); car.physical = false;}
    }
    // Its owner has set off there and not yet here (or has got there, and is still on the road here).
    if (info.owner < 0) return true;
    auto& r = island_.residents[static_cast<std::size_t>(info.owner)];
    if (driven && !car.driving && r.alive && !r.responding && r.place >= 0 && !in_hospital(r) && !in_jail(r)) {
        if (r.physical) {npcs.despawn_resident(r.id); r.physical = r.mirrored = false;}
        r.trip = Trip::Driving;
        car.driving = true;
        route_car(r);
        car.physical = false;
    } else if (!driven && car.driving) {
        car.driving = false;
        leave_car(r, false);
    }
    return true;
}

void LifeSimulation::unmirror_car(int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= cars_.size() || !cars_[static_cast<std::size_t>(index)].mirrored) return;
    auto& car = cars_[static_cast<std::size_t>(index)];
    car.mirrored = false;
    if (car.driving) car.progress = world::roads::route_progress(car.route, car.position, car.progress);
}

void LifeSimulation::update_traffic(float dt, Vector3 player, characters::NpcSystem& npcs) {
    if (!vehicles_ || cars_.size() != island_.cars.size()) return;
    const auto* player_car = vehicles_->driver();
    int driven = 0;
    for (const auto& car : cars_) driven += car.physical && !car.lost;
    for (std::size_t i = 0; i < cars_.size(); ++i) {
        auto& car = cars_[i];
        if (car.lost) continue;
        const auto& id = island_.cars[i].vehicle;
        const auto* asset = vehicles_->asset(*region_, id);
        if (vehicles_->find(id) < 0 || !asset || asset->vehicle.destroyed || (player_car && player_car->id == id)) {
            // Wrecked, or the player has it: out of island life. A driver inside gets out.
            if (car.driving) {
                auto& r = island_.residents[static_cast<std::size_t>(island_.cars[i].owner)];
                vehicles_->clear_autopilot(id);
                car.driving = car.physical = false;
                leave_car(r, true);
            }
            car.lost = true;
            continue;
        }
        if (!car.driving || car.mirrored) {car.position = asset->position; car.yaw = asset->rotation_y;} // pushed about
    }
    for (std::size_t i = 0; i < cars_.size(); ++i)
        if (!cars_[i].lost && cars_[i].driving && !cars_[i].mirrored) drive(static_cast<int>(i), dt, player, npcs, driven);
    for (auto& r : island_.residents) {
        if (!r.alive || r.trip != Trip::ToCar || r.car < 0) continue;
        if (cars_[static_cast<std::size_t>(r.car)].lost) {
            const Vector3 here = position(r);
            r.trip = Trip::Walk; r.from = here; r.depart = clock_.minutes;
            r.arrive = clock_.minutes + flat(here, trip_target(r)) / walk_speed / 60;
            continue;
        }
        // Off-screen walkers reach the car on the clock; bodies do it in sync_bodies.
        if (!r.physical && clock_.minutes >= r.arrive) start_drive(r);
    }
}
}
