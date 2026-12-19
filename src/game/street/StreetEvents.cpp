#include "outland/game/street/StreetEvents.hpp"
#include "outland/game/ai/BattleRoyaleBots.hpp"
#include "outland/game/ai/BotDrivers.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::street {
namespace {
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
std::uint64_t mix(std::uint64_t z) {
    z += 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
float unit(std::uint64_t& h) { h = mix(h); return static_cast<float>(h % 10000) / 10000.0F; }
Vector3 ground(Vector3 p, const world::VerdaRegion& region) {
    const float terrain = world::terrain::TerrainHeight::sample(p.x, p.z);
    const float probe = std::max(terrain, p.y) + 1.2F;
    return {p.x, world::physics::WorldCollision::ground_height({p.x, probe, p.z}, probe, region), p.z};
}
float yaw_of(Vector3 out) { return std::atan2(out.x, out.z) * RAD2DEG; }
Vector3 side_of(Vector3 out) { return {out.z, 0, -out.x}; }
constexpr const char* stranded_cars[]{"sedan", "hatchback", "wagon"};
constexpr const char* stolen_cars[]{"muscle", "sedan", "hatchback", "wagon"};
}

const char* event_name(EventKind kind) {
    switch (kind) {
        case EventKind::Mugging: return "MUGGING";
        case EventKind::CarThief: return "CAR THIEF";
        case EventKind::Stranded: return "STRANDED DRIVER";
        case EventKind::Ambush: return "AMBUSH";
        case EventKind::CashVan: return "CASH VAN";
    }
    return "";
}

EventKind StreetEvents::pick(std::uint64_t roll, bool driving) {
    static constexpr EventKind on_foot[]{EventKind::Mugging, EventKind::Mugging, EventKind::Stranded, EventKind::Stranded,
                                         EventKind::CarThief, EventKind::CarThief, EventKind::CashVan};
    static constexpr EventKind at_wheel[]{EventKind::Mugging, EventKind::Stranded, EventKind::Stranded, EventKind::CarThief,
                                          EventKind::CarThief, EventKind::CashVan, EventKind::Ambush, EventKind::Ambush};
    roll = mix(roll);
    return driving ? at_wheel[roll % std::size(at_wheel)] : on_foot[roll % std::size(on_foot)];
}

int StreetEvents::reward(EventKind kind, std::uint64_t roll) {
    roll = mix(roll ^ 0x7e3d);
    switch (kind) {
        case EventKind::Mugging: return 220 + static_cast<int>(roll % 9) * 25;
        case EventKind::CarThief: return 380 + static_cast<int>(roll % 9) * 25;
        case EventKind::Stranded: return 140 + static_cast<int>(roll % 6) * 20;
        case EventKind::Ambush: return crew * ambush_pay;
        case EventKind::CashVan: return 4 * bag_pay;
    }
    return 0;
}

void StreetEvents::start(ai::BattleRoyaleBots& bots, Vector3 park, std::uint64_t seed) {
    *this = StreetEvents{};
    seed_ = seed;
    // Street hoods, not soldiers: two pistols and one SMG (the third man of an ambush or a setup).
    constexpr combat::WeaponId arms[crew]{combat::WeaponId::Pistol, combat::WeaponId::Revolver, combat::WeaponId::Smg};
    for (int i = 0; i < crew; ++i) {
        auto& bot = bots.add_bot(park, arms[i], ai::BotLevel::Easy, seed + 7717 + static_cast<std::uint64_t>(i) * 131);
        bots_[static_cast<std::size_t>(i)] = bot.id();
        bots.retire(bot.id());
        bots.set_hidden(bot.id(), true);
    }
}

bool StreetEvents::ours(int bot) const {
    if (bot < 0) return false;
    for (int i = 0; i < crew; ++i) if (bots_[static_cast<std::size_t>(i)] == bot && used_[static_cast<std::size_t>(i)]) return true;
    return false;
}

bool StreetEvents::hostile(int a, int b) const {
    const int other = a == ai::BattleRoyaleBots::player_id ? b : b == ai::BattleRoyaleBots::player_id ? a : -1;
    if (other < 0) return false;
    for (int i = 0; i < crew; ++i)
        if (bots_[static_cast<std::size_t>(i)] == other) return used_[static_cast<std::size_t>(i)] && role_[static_cast<std::size_t>(i)] == Role::Fighting;
    return false;
}

bool StreetEvents::fighting() const {
    for (int i = 0; i < crew; ++i) if (used_[static_cast<std::size_t>(i)] && role_[static_cast<std::size_t>(i)] == Role::Fighting) return true;
    return false;
}

bool StreetEvents::armed(int bot) const {
    for (int i = 0; i < crew; ++i)
        if (bots_[static_cast<std::size_t>(i)] == bot) return role_[static_cast<std::size_t>(i)] == Role::Fighting;
    return false;
}

Vector3 StreetEvents::where(ai::BattleRoyaleBots& bots, vehicles::VehicleSystem& cars) const {
    if (kind_ == EventKind::CarThief && role_[0] == Role::Driving)
        if (const int v = cars.find(car_); v >= 0) return cars.vehicles()[static_cast<std::size_t>(v)].position;
    if ((kind_ == EventKind::Mugging || kind_ == EventKind::CarThief) && used_[0])
        if (const auto* b = bots.find(bots_[0]); b && b->alive()) return b->position();
    return scene_.door;
}

bool StreetEvents::can_help(Vector3 feet, ai::BattleRoyaleBots& bots) const {
    if (!kind_set_ || kind_ != EventKind::Stranded || help_from_ >= 0 || role_[0] != Role::Calm) return false;
    const auto* b = bots.find(bots_[0]);
    return b && b->alive() && flat(b->position(), feet) < help_reach;
}

void StreetEvents::help(double now) { if (kind_set_ && kind_ == EventKind::Stranded) help_from_ = now; }

float StreetEvents::helping(double now) const {
    return help_from_ < 0 ? -1.0F : std::clamp(static_cast<float>((now - help_from_) / help_seconds), 0.0F, 1.0F);
}

void StreetEvents::place(int slot, Vector3 at, float yaw, ai::BattleRoyaleBots& bots, world::VerdaRegion& region, Role role) {
    const auto i = static_cast<std::size_t>(slot);
    const int id = bots_[i];
    bots.respawn(id, ground(at, region), yaw, seed_ + roll_ % 1000 + i);
    bots.set_hidden(id, false);
    bots.set_asleep(id, role == Role::Calm);
    if (auto* b = bots.find(id)) b->set_roam_center(b->position(), 3);
    used_[i] = true;
    tidy_[i] = false;
    role_[i] = role;
}

void StreetEvents::fight(int slot, ai::BattleRoyaleBots& bots) {
    const auto i = static_cast<std::size_t>(slot);
    role_[i] = Role::Fighting;
    bots.set_asleep(bots_[i], false);
    if (auto* b = bots.find(bots_[i])) b->set_roam_center(b->position(), 7);
}

bool StreetEvents::begin(const StreetFrame& frame, const std::vector<career::CallScene>& scenes, ai::BattleRoyaleBots& bots,
                         ai::BotDrivers& drivers, vehicles::VehicleSystem& cars, world::VerdaRegion& region, std::uint64_t roll) {
    if (bots_[0] < 0 || scenes.empty()) return false;
    const EventKind kind = wanted_ >= 0 ? static_cast<EventKind>(wanted_) : pick(roll, frame.driving);
    const Vector3 forward{std::sin(frame.yaw), 0, std::cos(frame.yaw)};
    std::vector<const career::CallScene*> pool;
    for (const auto& s : scenes) {
        const float d = flat(s.door, frame.player);
        if (kind == EventKind::Ambush) {
            // Up the road ahead.
            if (d < 160 || d > 450) continue;
            const Vector3 to{(s.door.x - frame.player.x) / d, 0, (s.door.z - frame.player.z) / d};
            if (to.x * forward.x + to.z * forward.z < .6F) continue;
        } else if (d < scene_near || d > scene_far) continue;
        if (kind == EventKind::CashVan && !s.shop) continue;
        pool.push_back(&s);
    }
    if (pool.empty()) return false;
    std::uint64_t h = mix(roll ^ 0xa11e);
    const auto& scene = *pool[h % pool.size()];
    roll_ = h;
    kind_ = kind;
    scene_ = scene;
    used_ = {};
    role_ = {};
    bags_.clear();
    car_.clear();
    setup_ = robbed_ = engaged_ = false;
    help_from_ = -1;
    taken_ = 0;
    pay_ = reward(kind, h);
    const Vector3 out = scene.out;
    const Vector3 side = side_of(out);
    const float facing = yaw_of(out);
    const Vector3 kerb = Vector3Add(scene.door, Vector3Scale(out, 6));
    const std::string where = scene.place + " in " + scene.town;
    // A far scene to drive off to (a thief's getaway, a driver on his way again).
    const career::CallScene* far = nullptr;
    for (const auto& s : scenes)
        if (flat(s.door, scene.door) > 600 && (!far || flat(s.door, scene.door) < flat(far->door, scene.door))) far = &s;
    switch (kind) {
        case EventKind::Mugging:
            place(0, Vector3Add(scene.door, Vector3Scale(out, 3)), facing + 180, bots, region, Role::Calm);
            detail_ = "Someone's being robbed outside " + where + ". Stop the mugger";
            break;
        case EventKind::CarThief: {
            if (!far) return false;
            if (!cars.spawn(region, kerb, facing + 90, stolen_cars[(h >> 8) % std::size(stolen_cars)])) return false;
            car_ = cars.last_spawned();
            place(0, kerb, facing + 90, bots, region, Role::Driving);
            if (!drivers.dispatch(bots, cars, region, {bots_[0]}, kerb, far->door, 40, car_)) {
                cars.remove(region, car_);
                car_.clear();
                bots.retire(bots_[0]);
                bots.set_hidden(bots_[0], true);
                used_[0] = false;
                return false;
            }
            detail_ = "A car just stolen outside " + where + ". Ram it or shoot it till he bails, then stop him";
            break;
        }
        case EventKind::Stranded:
            if (!cars.spawn(region, kerb, facing + 90, stranded_cars[(h >> 8) % std::size(stranded_cars)])) return false;
            car_ = cars.last_spawned();
            if (auto* a = cars.asset(region, car_)) a->vehicle.marker = "street_" + car_;
            place(0, Vector3Add(Vector3Add(scene.door, Vector3Scale(out, 3.6F)), Vector3Scale(side, 1.5F)), facing, bots, region, Role::Calm);
            setup_ = unit(h) < .25F;
            detail_ = "A driver with a flat outside " + where + ". Walk up and USE to change the wheel";
            break;
        case EventKind::Ambush:
            for (int i = 0; i < crew; ++i)
                place(i, Vector3Add(Vector3Add(scene.door, Vector3Scale(out, 2.5F + static_cast<float>(i % 2) * 3)),
                                    Vector3Scale(side, static_cast<float>(i - 1) * 4)), facing, bots, region, Role::Calm);
            for (int i = 0; i < crew; ++i) bots.set_asleep(bots_[static_cast<std::size_t>(i)], false);
            detail_ = "Gunmen waiting on the road ahead, by " + where + ". Fight them or drive through";
            break;
        case EventKind::CashVan: {
            if (!cars.spawn(region, kerb, facing + 90, "van")) return false;
            car_ = cars.last_spawned();
            if (auto* a = cars.asset(region, car_)) { a->vehicle.health = 28; a->vehicle.marker = "street_" + car_; }
            for (int k = 0; k < 4; ++k)
                bags_.push_back(ground(Vector3Add(Vector3Add(scene.door, Vector3Scale(out, 2.4F + static_cast<float>(k % 2) * 1.2F)),
                                                  Vector3Scale(side, -3.0F + static_cast<float>(k) * 2.0F)), region));
            place(0, Vector3Add(kerb, Vector3Scale(side, 3.5F)), facing + 180, bots, region, Role::Calm);
            place(1, Vector3Add(kerb, Vector3Scale(side, -3.5F)), facing + 180, bots, region, Role::Calm);
            detail_ = "An armoured van crashed outside " + where + ", money everywhere. Grab the bags (it's robbery) - the guards won't like it";
            break;
        }
    }
    title_ = event_name(kind);
    wanted_ = -1;
    kind_set_ = true;
    started_ = frame.now;
    return true;
}

void StreetEvents::finish(StreetNews& news, const std::string& said, int pay, bool counted, ai::BattleRoyaleBots& bots,
                          ai::BotDrivers&, vehicles::VehicleSystem&) {
    for (int i = 0; i < crew; ++i) {
        const auto s = static_cast<std::size_t>(i);
        if (!used_[s]) continue;
        tidy_[s] = true;
        if (role_[s] != Role::Driving) { bots.set_asleep(bots_[s], true); role_[s] = Role::Off; }
    }
    if (!car_.empty() && kind_ != EventKind::CarThief) stale_car_ = car_;   // (a recovered car stays for whoever wants it)
    car_.clear();
    bags_.clear();
    help_from_ = -1;
    kind_set_ = false;
    engaged_ = false;
    news.said = said;
    news.pay += pay;
    news.done = counted;
    done_ += counted ? 1 : 0;
    next_at_ = started_ + gap_min + (gap_max - gap_min) * static_cast<double>(unit(roll_));
    next_at_ = std::max(next_at_, started_ + 60);
}

StreetNews StreetEvents::update(const StreetFrame& frame, const std::vector<career::CallScene>& scenes, ai::BattleRoyaleBots& bots,
                                ai::BotDrivers& drivers, vehicles::VehicleSystem& cars, world::VerdaRegion& region) {
    StreetNews news;
    // Put the last event's people away once nobody's looking.
    for (int i = 0; i < crew; ++i) {
        const auto s = static_cast<std::size_t>(i);
        if (!tidy_[s] || kind_set_) continue;
        const auto* b = bots.find(bots_[s]);
        const bool riding = drivers.ride_of(bots_[s]) != nullptr;
        const Vector3 at = riding ? frame.player : b ? b->position() : frame.player;
        if (b && !riding && flat(at, frame.player) < 90) continue;
        if (riding) {
            // Driving off: put away once the car is well out of sight.
            const int v = cars.find(car_.empty() ? stale_car_ : car_);
            if (v >= 0 && flat(cars.vehicles()[static_cast<std::size_t>(v)].position, frame.player) < 150) continue;
            drivers.cancel(bots_[s], bots, cars);
        }
        bots.set_asleep(bots_[s], false);
        bots.retire(bots_[s]);
        bots.set_hidden(bots_[s], true);
        tidy_[s] = used_[s] = false;
        role_[s] = Role::Off;
    }
    if (!stale_car_.empty()) {
        const int v = cars.find(stale_car_);
        const bool aboard = std::any_of(bots_.begin(), bots_.end(), [&](int id) { const auto* r = drivers.ride_of(id); return r != nullptr; });
        if (v < 0) stale_car_.clear();
        else if (!aboard && flat(cars.vehicles()[static_cast<std::size_t>(v)].position, frame.player) > 160 && cars.remove(region, stale_car_)) stale_car_.clear();
    }

    if (!kind_set_) {
        if (next_at_ < 0) next_at_ = frame.now + first_after;
        if (frame.busy || !frame.alive || frame.now < next_at_) return news;
        if (std::any_of(tidy_.begin(), tidy_.end(), [](bool t) { return t; })) { next_at_ = frame.now + 15; return news; }
        const std::uint64_t roll = mix(seed_ ^ static_cast<std::uint64_t>(frame.now * 1000) ^ static_cast<std::uint64_t>(done_) * 977);
        if (!begin(frame, scenes, bots, drivers, cars, region, roll)) { next_at_ = frame.now + 20; return news; }
        news.started = true;
        // Just the job's name: its details are in the mission panel (no second copy over the car).
        news.said = title_ + "!";
        return news;
    }

    const float distance = flat(where(bots, cars), frame.player);
    if (!engaged_ && distance < engage) engaged_ = true;
    if (!frame.alive) { finish(news, "", 0, false, bots, drivers, cars); return news; }
    if (!engaged_ && (frame.now - started_ > unseen_expiry || frame.busy)) {
        finish(news, "", 0, false, bots, drivers, cars);   // (passed by: it simply didn't happen)
        return news;
    }
    if (engaged_ && distance > leave) {
        if (kind_ == EventKind::CashVan && taken_ > 0) finish(news, "Away with " + std::to_string(taken_ * bag_pay) + " kr of the bank's money", 0, true, bots, drivers, cars);
        else if (kind_ == EventKind::Ambush) finish(news, "You got away from the ambush", 0, false, bots, drivers, cars);
        else finish(news, "You left the " + std::string(event_name(kind_)) + " behind", 0, false, bots, drivers, cars);
        return news;
    }
    const auto bot = [&](int slot) { return bots.find(bots_[static_cast<std::size_t>(slot)]); };
    const auto hurt = [&](int slot) { const auto* b = bot(slot); return b && b->alive() && b->health() < 99.5F; };
    const auto down = [&](int slot) { const auto* b = bot(slot); return !b || !b->alive(); };
    const auto near = [&](int slot) { const auto* b = bot(slot); return b ? flat(b->position(), frame.player) : 1e9F; };
    // A man on the run (the mugger, the thief out of the car): away from the player until caught or hurt.
    const auto run_away = [&](int slot) {
        if (auto* b = bot(slot)) {
            Vector3 away{b->position().x - frame.player.x, 0, b->position().z - frame.player.z};
            away = Vector3Length(away) > .1F ? Vector3Normalize(away) : Vector3{1, 0, 0};
            b->set_roam_center(Vector3Add(b->position(), Vector3Scale(away, 30)), 3);
        }
    };
    const auto give_up = [&](int slot) {
        role_[static_cast<std::size_t>(slot)] = Role::GaveUp;
        bots.set_asleep(bots_[static_cast<std::size_t>(slot)], true);
    };
    // The one man of a mugging or a car theft: decide, run, fight, give up or go down.
    const auto lone = [&](const std::string& stopped) {
        auto& role = role_[0];
        if (down(0)) { finish(news, stopped + " - +" + std::to_string(pay_) + " kr reward", pay_, true, bots, drivers, cars); return; }
        if (role == Role::Calm && (near(0) < face_off || hurt(0))) {
            if (unit(roll_) < .55F) { role = Role::Running; bots.set_asleep(bots_[0], false); news.said = "He runs for it - catch him"; }
            else { fight(0, bots); news.said = "He pulls a gun!"; }
        }
        if (role == Role::Running) {
            if (near(0) < 3.5F || (bot(0) && bot(0)->health() < give_up_health)) give_up(0);
            else run_away(0);
        }
        if (role == Role::Fighting && bot(0) && bot(0)->health() < give_up_health) give_up(0);
        if (role == Role::GaveUp) finish(news, "He gives up. " + stopped + " - +" + std::to_string(pay_) + " kr reward", pay_, true, bots, drivers, cars);
    };
    switch (kind_) {
        case EventKind::Mugging:
            lone("The mugger's stopped, the wallet back with its owner");
            break;
        case EventKind::CarThief: {
            if (role_[0] == Role::Driving) {
                const auto* ride = drivers.ride_of(bots_[0]);
                const auto* a = cars.asset(region, car_);
                const bool wrecked = !a || a->vehicle.destroyed || a->vehicle.health < 60;
                if (!ride && !wrecked && near(0) > 250) {
                    finish(news, "The car thief got away", 0, false, bots, drivers, cars);
                    break;
                }
                if (wrecked || !ride) {
                    if (ride) drivers.halt(bots_[0], bots, cars, region);
                    role_[0] = Role::Calm;
                    news.said = "He bails out of the car!";
                    if (unit(roll_) < .45F) { role_[0] = Role::Running; bots.set_asleep(bots_[0], false); }
                    else fight(0, bots);
                }
            }
            if (role_[0] != Role::Driving) lone("The thief's stopped, the car back with its owner");
            break;
        }
        case EventKind::Stranded: {
            if (setup_ && (role_[1] == Role::Fighting || role_[0] == Role::Fighting)) {
                if (down(0) && down(1) && down(2)) finish(news, "They picked the wrong driver - +" + std::to_string(pay_ * 2) + " kr on them", pay_ * 2, true, bots, drivers, cars);
                break;
            }
            if (down(0)) { finish(news, "The driver is dead", 0, false, bots, drivers, cars); break; }
            const bool sprung = setup_ && (hurt(0) || (help_from_ >= 0 && frame.now - help_from_ > help_seconds * .5));
            if (sprung) {
                // A setup: his friends out of the house, and he pulls a gun too.
                const Vector3 side = side_of(scene_.out);
                place(1, Vector3Add(scene_.door, Vector3Scale(side, 2)), yaw_of(scene_.out), bots, region, Role::Fighting);
                place(2, Vector3Add(scene_.door, Vector3Scale(side, -2)), yaw_of(scene_.out), bots, region, Role::Fighting);
                fight(0, bots);
                fight(1, bots);
                fight(2, bots);
                help_from_ = -1;
                news.said = "It's a setup!";
                break;
            }
            if (hurt(0) && role_[0] == Role::Calm) {
                role_[0] = Role::Running;
                bots.set_asleep(bots_[0], false);
                run_away(0);
                finish(news, "You shot the man you came to help - he runs", 0, false, bots, drivers, cars);
                break;
            }
            if (help_from_ >= 0) {
                if (near(0) > help_reach + 1.5F) { help_from_ = -1; news.said = "You walked off from the wheel"; break; }
                if (frame.now - help_from_ >= help_seconds) {
                    // Done: he pays and drives on.
                    help_from_ = -1;
                    const std::string car = car_;
                    if (auto* a = cars.asset(region, car)) a->vehicle.marker.clear();
                    const career::CallScene* far = nullptr;
                    for (const auto& s : scenes)
                        if (flat(s.door, scene_.door) > 500 && (!far || flat(s.door, scene_.door) < flat(far->door, scene_.door))) far = &s;
                    bots.set_asleep(bots_[0], false);
                    const bool off = far && bot(0) && drivers.dispatch(bots, cars, region, {bots_[0]}, bot(0)->position(), far->door, 20, car);
                    if (off) role_[0] = Role::Driving;
                    finish(news, "Wheel changed - he pays you " + std::to_string(pay_) + " kr. Safe travels", pay_, true, bots, drivers, cars);
                    if (off) stale_car_ = car;   // (put away with him, out of sight)
                }
            }
            break;
        }
        case EventKind::Ambush: {
            for (int i = 0; i < crew; ++i)
                if (role_[static_cast<std::size_t>(i)] == Role::Calm && !down(i) && (near(i) < 95 || hurt(i))) {
                    for (int k = 0; k < crew; ++k) if (!down(k)) fight(k, bots);
                    news.said = "AMBUSH!";
                    break;
                }
            if (down(0) && down(1) && down(2)) finish(news, "Ambush beaten - +" + std::to_string(pay_) + " kr on them", pay_, true, bots, drivers, cars);
            break;
        }
        case EventKind::CashVan: {
            if (!frame.driving)
                for (std::size_t k = 0; k < bags_.size();) {
                    if (flat(bags_[k], frame.player) < bag_reach && std::abs(bags_[k].y - frame.player.y) < 2) {
                        bags_.erase(bags_.begin() + static_cast<std::ptrdiff_t>(k));
                        ++taken_;
                        news.pay += bag_pay;
                        news.said = "+" + std::to_string(bag_pay) + " kr - a money bag";
                        if (!robbed_) { robbed_ = true; news.crime = true; }
                    } else ++k;
                }
            for (int i = 0; i < 2; ++i)
                if (role_[static_cast<std::size_t>(i)] == Role::Calm && !down(i) && (robbed_ || hurt(i))) fight(i, bots);
            if (bags_.empty()) {
                const int got = taken_ * bag_pay;
                finish(news, "Every bag taken: " + std::to_string(got) + " kr. Keep your head down", 0, true, bots, drivers, cars);
            }
            break;
        }
    }
    return news;
}

} // namespace outland::game::street
