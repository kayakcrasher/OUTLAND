#include "outland/game/lan/LanPeople.hpp"
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/game/ai/BattleRoyaleBots.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::lan {
namespace {
constexpr int services_crew = 100000;          // (EmergencyServices::crew_base and up are not islanders)
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
float wrap(float degrees) { return std::remainder(degrees, 360.0F); }
bool finite(Vector3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
// A player's own cars are another car in every game.
bool shared(const std::string& id) { return !id.starts_with("creator_vehicle_"); }
net::FateKind fate_of(const life::Resident& r, double now) {
    return !r.alive ? net::FateKind::Dead : r.hospital_until > now ? net::FateKind::Hospital : r.jail_until > now ? net::FateKind::Prison : net::FateKind::Free;
}
net::Fate tell(const life::Resident& r, net::FateKind kind) {
    return {static_cast<std::uint16_t>(r.id), kind, kind == net::FateKind::Hospital ? r.hospital_until : kind == net::FateKind::Prison ? r.jail_until : 0.0,
            kind == net::FateKind::Hospital ? r.hospital_at : kind == net::FateKind::Prison ? r.jail_at : r.body};
}
}

void LanPeople::clear() {
    people_.clear(); cars_.clear(); players_.clear(); firing_.clear(); moved_.clear(); keys_.clear(); heard_shots_.clear(); fates_.clear();
    parked_next_ = 0; next_ = 0; sent_people_ = sent_cars_ = 0; angry = 0;
}

LanPeople::Known* LanPeople::player(std::uint8_t slot) {
    for (auto& p : players_) if (p.slot == slot) return &p;
    return nullptr;
}
const LanPeople::Known* LanPeople::player(std::uint8_t slot) const {
    for (const auto& p : players_) if (p.slot == slot) return &p;
    return nullptr;
}
float LanPeople::distance(std::uint8_t slot, Vector3 at) const {
    if (slot == me_) return flat(feet_, at);
    const auto* p = player(slot);
    return p && p->here ? flat(p->feet, at) : 1e9F;
}
bool LanPeople::angry_with(std::uint8_t slot, int gang) const {
    const auto* p = player(slot);
    return p && p->here && gang >= 0 && gang < 8 && (p->angry >> gang & 1);
}
bool LanPeople::near_others(Vector3 at, float reach) const {
    return std::any_of(players_.begin(), players_.end(), [&](const Known& p) { return p.here && flat(p.feet, at) < reach; });
}
// Two games both have it: with whoever holds it, else whoever is nearer (else the lower slot). The two
// may have it in different places (one set out on a walk before the other): each player's distance is to
// their own, so both games come to the same answer and one of the two always goes.
bool LanPeople::mine_is_better(std::uint8_t theirs, bool they_hold, bool i_hold, Vector3 mine_at, Vector3 theirs_at) const {
    if (they_hold != i_hold) return i_hold;
    if (i_hold) return me_ < theirs;
    const float mine = distance(me_, mine_at), other = distance(theirs, theirs_at);
    return std::abs(mine - other) < .5F ? me_ < theirs : mine < other;
}

int LanPeople::find_car(std::uint32_t key, const PeopleWorld& world) {
    const auto& vehicles = world.cars.vehicles();
    for (int again = 0; again < 2; ++again) {
        if (keys_.size() == vehicles.size())
            for (std::size_t i = 0; i < keys_.size(); ++i)
                if (keys_[i] == key && net::name_hash(vehicles[i].id) == key) return shared(vehicles[i].id) ? static_cast<int>(i) : -1;
        if (again == 1) break;
        // (Vehicles have come or gone since: once more, with fresh numbers.)
        keys_.clear();
        for (const auto& v : vehicles) keys_.push_back(net::name_hash(v.id));
    }
    return -1;
}

void LanPeople::received(std::uint8_t slot, const net::People& people, double now, PeopleWorld& world) {
    if (slot == me_ || !finite(people.at)) return;
    auto* p = player(slot);
    if (!p) {players_.push_back({slot}); p = &players_.back();}
    p->heard = now; p->angry = people.angry; p->feet = people.at; p->here = true;
    for (const auto& person : people.persons) hear_person(slot, person, now, world);
    for (const auto& car : people.cars) {
        if (car.flags & net::CarParked) park(slot, car, world);
        else hear_car(slot, car, now, world);
    }
}

void LanPeople::hear_person(std::uint8_t slot, const net::PersonState& p, double now, PeopleWorld& world) {
    const bool they_hold = (p.flags & net::PersonHeld) != 0;
    const int local = p.kind == net::PersonKind::Crew ? crew_base + slot * 65536 + p.id : p.id;
    const bool bot = p.kind == net::PersonKind::Bot;
    Body* known = nullptr;
    for (auto& b : people_) if (b.local == local && (b.last.kind == net::PersonKind::Bot) == bot) known = &b;
    if (known && known->slot != slot) {
        // Two others both have them.
        const bool held = (known->last.flags & net::PersonHeld) != 0;
        if (held && !they_hold) return;
        if (held == they_hold && distance(slot, p.feet) + 3 > distance(known->slot, p.feet)) return;
        known->slot = slot;
    }
    if (!known) {
        if (flat(feet_, p.feet) > body_reach + 60) return;
        if (p.kind == net::PersonKind::Resident) {
            if (!world.life || static_cast<std::size_t>(p.id) >= world.life->residents().size() || (islanders && p.id >= islanders)) return;
            const auto& r = world.life->residents()[p.id];
            if (r.physical && mine_is_better(slot, they_hold, r.responding, r.body, p.feet)) return;
            world.life->mirror(p.id, p.feet, world.npcs);
            if (!world.life->residents()[p.id].mirrored) return;
        } else if (bot) {
            const auto* own = world.bots ? world.bots->find(p.id) : nullptr;
            if (!own) return;
            const bool awake = !world.bots->asleep(p.id) && !world.bots->hidden(p.id);
            if (awake && mine_is_better(slot, they_hold, held_bot && held_bot(p.id), own->position(), p.feet)) return;
            world.bots->set_mirrored(p.id, true, (p.flags & net::PersonHidden) != 0);
        } else {
            characters::ResidentSpawn spawn;
            spawn.resident = local;
            if (world.registry && p.look < world.registry->assets().size()) spawn.character_id = world.registry->assets()[p.look].id;
            spawn.pool = characters::CharacterPool::Emergency;
            spawn.position = spawn.anchor = p.feet;
            spawn.yaw_degrees = p.yaw;
            spawn.health = p.health;
            world.npcs.spawn_resident(spawn);
            world.npcs.set_mirrored(local, true);
        }
        people_.push_back({p, local, slot, p.feet, {}, p.yaw, now, 0});
        known = &people_.back();
        if (const int at = bot ? -1 : world.npcs.find_resident(local); at >= 0) known->shown = world.npcs.actors()[static_cast<std::size_t>(at)].position;
        else if (bot) known->shown = world.bots->find(local)->position();
    } else {
        const double since = now - known->heard;
        known->velocity = since > .03 && since < .5 ? Vector3Scale(Vector3Subtract(p.feet, known->last.feet), static_cast<float>(1 / since)) : Vector3{};
        if (Vector3Length(known->velocity) > 12) known->velocity = {};
        known->last = p;
        known->heard = now;
    }
    if (p.flags & net::PersonFiring) heard_shots_.emplace_back(Vector3{p.feet.x, p.feet.y + 1.4F, p.feet.z}, p.weapon);
}

void LanPeople::hear_car(std::uint8_t slot, const net::MovingCar& c, double now, PeopleWorld& world) {
    const bool they_hold = (c.flags & net::CarHeld) != 0;
    for (auto& known : cars_) {
        if (known.last.key != c.key) continue;
        if (known.slot != slot) {
            const bool held = (known.last.flags & net::CarHeld) != 0;
            if (held && !they_hold) return;
            if (held == they_hold && distance(slot, c.position) + 5 > distance(known.slot, c.position)) return;
            known.slot = slot;
        }
        known.velocity = {std::sin(c.yaw * DEG2RAD) * c.speed, 0, std::cos(c.yaw * DEG2RAD) * c.speed};
        const bool resident = ((c.flags ^ known.last.flags) & net::CarResident) != 0;
        known.last = c;
        known.heard = now;
        if (resident && world.life) if (const int i = world.life->car_of(known.id); i >= 0) world.life->mirror_car(i, (c.flags & net::CarResident) != 0, world.npcs);
        return;
    }
    const int index = find_car(c.key, world);
    if (index < 0 || flat(feet_, c.position) > car_reach + 100) return;
    const auto& vehicle = world.cars.vehicles()[static_cast<std::size_t>(index)];
    const std::string id = vehicle.id;
    if ((world.cars.driver() && world.cars.driver()->id == id) || (driven_car && driven_car(id))) return;
    const bool moving = static_cast<std::size_t>(index) < moved_.size() && moved_[static_cast<std::size_t>(index)].until > now;
    if (moving && mine_is_better(slot, they_hold, held_car && held_car(id), vehicle.position, c.position)) return;
    if (world.life) if (const int i = world.life->car_of(id); i >= 0) world.life->mirror_car(i, (c.flags & net::CarResident) != 0, world.npcs);
    cars_.push_back({c, id, slot, {std::sin(c.yaw * DEG2RAD) * c.speed, 0, std::cos(c.yaw * DEG2RAD) * c.speed}, now});
}

// Where a car stands in another game: here too. (The lower slot's word goes, unless this one's car
// is nowhere near anybody.)
void LanPeople::park(std::uint8_t slot, const net::MovingCar& c, PeopleWorld& world) {
    const int index = find_car(c.key, world);
    if (index < 0) return;
    const auto& vehicle = world.cars.vehicles()[static_cast<std::size_t>(index)];
    if (Vector3Distance(vehicle.position, c.position) < .6F && std::abs(wrap(vehicle.yaw - c.yaw)) < 8) return;
    const std::string id = vehicle.id;
    if ((world.cars.driver() && world.cars.driver()->id == id) || (driven_car && driven_car(id)) || (held_car && held_car(id)) || mirrored_car(id)) return;
    if (slot > me_ && (flat(feet_, vehicle.position) < car_reach || near_others(vehicle.position, car_reach))) return;
    if (world.life) if (const int i = world.life->car_of(id); i >= 0 && world.life->mirror_car(i, false, world.npcs)) {
        world.cars.place(world.region, id, c.position, c.yaw);
        world.life->unmirror_car(i);
        return;
    }
    if (!world.cars.autopiloted(id) && !world.cars.kinematic(id)) world.cars.place(world.region, id, c.position, c.yaw);
}

void LanPeople::release(const Body& b, bool here, PeopleWorld& world) {
    switch (b.last.kind) {
    case net::PersonKind::Resident: if (world.life) world.life->unmirror(b.local, here, world.npcs); break;
    case net::PersonKind::Bot: if (world.bots) world.bots->set_mirrored(b.local, false); break;
    case net::PersonKind::Crew: world.npcs.despawn_resident(b.local); break;
    }
}
void LanPeople::release(const Car& c, PeopleWorld& world) {
    world.cars.release(c.id);
    if (world.life) if (const int i = world.life->car_of(c.id); i >= 0) world.life->unmirror_car(i);
}

void LanPeople::update(double now, float dt, std::uint8_t me, Vector3 feet, const std::vector<Companion>& others, PeopleWorld& world) {
    me_ = me; feet_ = feet;
    // Who is about, and running their part of the island.
    for (auto& p : players_) p.here = false;
    near_.clear();
    for (const auto& o : others) {
        auto* p = player(o.slot);
        if (!p) {players_.push_back({o.slot}); p = &players_.back();}
        p->feet = o.feet;
        p->here = now - p->heard < quiet;
        if (p->here && flat(feet, o.feet) < net::people_reach) near_.push_back(o.feet);
    }
    if (world.life) world.life->set_companions(near_);
    // Who fired, kept until the next snapshot says so.
    const auto fired = [&](int key) { if (std::find(firing_.begin(), firing_.end(), key) == firing_.end()) firing_.push_back(key); };
    if (!near_.empty()) {
        for (const auto& shot : world.npcs.events().shots) if (shot.resident >= 0) fired(-1 - shot.resident);
        if (world.bots) for (const auto& tracer : world.bots->tracers())
            for (const auto& bot : world.bots->bots())
                if (std::hypot(tracer.start.x - bot.position().x, tracer.start.z - bot.position().z) < 1.6F && !world.bots->mirrored(bot.id())) {fired(bot.id()); break;}
    }

    const float follow = 1 - std::exp(-12 * std::max(0.0F, dt));
    for (std::size_t i = 0; i < people_.size();) {
        auto& b = people_[i];
        const bool held = (b.last.flags & net::PersonHeld) != 0;
        const float mine = flat(feet, b.last.feet), theirs = distance(b.slot, b.last.feet);
        bool drop = now - b.heard > forget || mine > body_reach + 80, here = false;
        if (drop) here = mine <= body_reach && !near_others(b.last.feet, mine);
        else if (!held && b.last.kind != net::PersonKind::Crew && mine + take_over < theirs) {
            // Nearer now than whoever has them: this game carries on with them.
            drop = here = b.last.kind == net::PersonKind::Resident ? world.life != nullptr :
                          world.bots && !world.bots->asleep(b.local) && !world.bots->hidden(b.local) && !world.bots->mounted(b.local);
        } else if (!held && b.last.kind == net::PersonKind::Resident && world.life && world.life->residents()[static_cast<std::size_t>(b.local)].responding)
            drop = here = true;   // an officer this player's crime has called
        if (drop) {
            release(b, here, world);
            people_[i] = people_.back();
            people_.pop_back();
            continue;
        }
        const Vector3 target = Vector3Add(b.last.feet, Vector3Scale(b.velocity, static_cast<float>(std::min(now - b.heard, .15))));
        b.shown = Vector3Distance(b.shown, target) > 8 ? target : Vector3Lerp(b.shown, target, follow);
        b.yaw += wrap(b.last.yaw - b.yaw) * follow;
        const bool down = now < b.down_until;
        const float health = down ? 0.0F : static_cast<float>(b.last.health);
        const auto state = down ? characters::NpcState::Dead : static_cast<characters::NpcState>(b.last.state);
        if (b.last.kind == net::PersonKind::Bot) {
            auto* bot = world.bots ? world.bots->find(b.local) : nullptr;
            if (bot) {
                world.bots->set_mirrored(b.local, true, (b.last.flags & net::PersonHidden) != 0);
                bot->puppet(b.shown, b.yaw, dt);
                bot->set_health(health);
            }
        } else world.npcs.set_resident(b.local, b.shown, b.yaw, health, state, (b.last.flags & net::PersonArmed) != 0);
        ++i;
    }

    // Cars. First which of this game's own have moved lately (before the mirrors are put in place).
    const auto& vehicles = world.cars.vehicles();
    if (moved_.size() != vehicles.size()) {
        moved_.assign(vehicles.size(), {});
        for (std::size_t i = 0; i < vehicles.size(); ++i) moved_[i].at = vehicles[i].position;
        keys_.clear();
    }
    for (std::size_t i = 0; i < cars_.size();) {
        auto& c = cars_[i];
        const int index = world.cars.find(c.id);
        const bool taken = index < 0 || (world.cars.driver() && world.cars.driver()->id == c.id) || (driven_car && driven_car(c.id));
        const float mine = flat(feet, c.last.position);
        const bool mine_now = !(c.last.flags & net::CarHeld) && (c.last.flags & net::CarResident) && mine + take_over * 2 < distance(c.slot, c.last.position);
        if (taken || now - c.heard > forget || mine > car_reach + 120 || mine_now) {
            if (!taken) release(c, world);
            else if (world.life) if (const int k = world.life->car_of(c.id); k >= 0) world.life->unmirror_car(k);
            if (mine_now && index >= 0) moved_[static_cast<std::size_t>(index)].until = now + 1;
            cars_[i] = cars_.back();
            cars_.pop_back();
            continue;
        }
        const auto& v = vehicles[static_cast<std::size_t>(index)];
        const Vector3 target = Vector3Add(c.last.position, Vector3Scale(c.velocity, static_cast<float>(std::min(now - c.heard, .15))));
        const bool far = Vector3Distance(v.position, target) > 15;
        const float k = far ? 1 : follow;
        const Vector3 at = Vector3Lerp(v.position, target, k);
        const float yaw = v.yaw + wrap(c.last.yaw - v.yaw) * k;
        const auto* asset = world.cars.asset(world.region, c.id);
        const auto* kind = asset ? world.cars.definition(*asset) : nullptr;
        if (kind && kind->boat()) world.cars.carry(world.region, c.id, at, yaw, 0);
        else world.cars.glide(world.region, c.id, at, yaw, c.last.speed, 0, dt);
        moved_[static_cast<std::size_t>(index)] = {at, -1e9};
        ++i;
    }
    for (std::size_t i = 0; i < vehicles.size(); ++i) {
        auto& m = moved_[i];
        const auto& v = vehicles[i];
        if (Vector3DistanceSqr(v.position, m.at) > .0025F) m.until = now + 2;
        m.at = v.position;
    }
}

bool LanPeople::snapshot(net::People& out, double now, PeopleWorld& world) {
    if (now < next_) return false;
    next_ = now + rate;
    if (!std::any_of(players_.begin(), players_.end(), [&](const Known& p) { return flat(p.feet, feet_) < net::people_reach; })) {firing_.clear(); return false;}
    out.at = feet_; out.angry = angry;
    out.persons.clear(); out.cars.clear();
    const auto nearest = [&](Vector3 at) {
        float best = 1e9F;
        for (const auto& p : players_) if (now - p.heard < quiet) best = std::min(best, flat(p.feet, at));
        return best;
    };
    const auto shot = [&](int key) { return std::find(firing_.begin(), firing_.end(), key) != firing_.end(); };
    for (const auto& actor : world.npcs.actors()) {
        if (actor.mirrored || (actor.resident < 0 && actor.bot < 0) || flat(actor.position, feet_) > 600 || nearest(actor.position) > body_reach) continue;
        net::PersonState p;
        p.feet = actor.position; p.yaw = actor.yaw_degrees; p.state = static_cast<std::uint8_t>(actor.state);
        p.health = static_cast<std::uint8_t>(std::clamp(std::ceil(actor.health), 0.0F, 255.0F));
        if (actor.armed) p.flags |= net::PersonArmed;
        if (actor.weapon >= 0) p.weapon = static_cast<std::uint8_t>(actor.weapon);
        if (actor.bot >= 0) {
            if (!world.bots || actor.bot > 65535 || !world.bots->find(actor.bot) || world.bots->mirrored(actor.bot) || world.bots->asleep(actor.bot) || world.bots->hidden(actor.bot)) continue;
            p.kind = net::PersonKind::Bot; p.id = static_cast<std::uint16_t>(actor.bot);
            if (world.bots->mounted(actor.bot)) p.flags |= net::PersonHidden;
            if (held_bot && held_bot(actor.bot)) p.flags |= net::PersonHeld;
            if (shot(actor.bot)) p.flags |= net::PersonFiring;
        } else {
            if (world.life && static_cast<std::size_t>(actor.resident) < world.life->residents().size()) {
                if (islanders && static_cast<std::size_t>(actor.resident) >= islanders) continue;
                p.id = static_cast<std::uint16_t>(actor.resident);
                if (world.life->residents()[p.id].responding) p.flags |= net::PersonHeld;
            } else if (actor.resident >= services_crew) {
                p.kind = net::PersonKind::Crew; p.id = static_cast<std::uint16_t>(actor.resident % 65536);
                p.flags |= net::PersonHeld;
                if (world.registry) for (std::size_t k = 0; k < world.registry->assets().size() && k < 256; ++k)
                    if (world.registry->assets()[k].id == actor.character_id) {p.look = static_cast<std::uint8_t>(k); break;}
            } else continue;
            if (shot(-1 - actor.resident)) p.flags |= net::PersonFiring;
        }
        out.persons.push_back(p);
    }
    firing_.clear();
    // Too many for one packet: those the others are nearest to.
    if (out.persons.size() > net::People::most_persons) {
        std::sort(out.persons.begin(), out.persons.end(), [&](const net::PersonState& a, const net::PersonState& b) { return nearest(a.feet) < nearest(b.feet); });
        out.persons.resize(net::People::most_persons);
    }
    const auto& vehicles = world.cars.vehicles();
    const auto own = [&](const std::string& id) {
        return shared(id) && !(world.cars.driver() && world.cars.driver()->id == id) && !(driven_car && driven_car(id)) && !mirrored_car(id);
    };
    if (moved_.size() == vehicles.size()) {
        if (keys_.size() != vehicles.size()) {keys_.clear(); for (const auto& v : vehicles) keys_.push_back(net::name_hash(v.id));}
        const auto say = [&](std::size_t i, std::uint8_t flags) {
            const auto& v = vehicles[i];
            if (held_car && held_car(v.id)) flags |= net::CarHeld;
            if (siren_on && siren_on(v.id)) flags |= net::CarSiren;
            if (world.life && !(flags & net::CarParked) && world.life->car_moving(v.id)) flags |= net::CarResident;
            out.cars.push_back({keys_[i], v.position, v.yaw, v.speed, flags});
        };
        for (std::size_t i = 0; i < vehicles.size(); ++i)
            if (moved_[i].until > now && flat(vehicles[i].position, feet_) < 640 && nearest(vehicles[i].position) < car_reach && own(vehicles[i].id)) say(i, 0);
        if (out.cars.size() > net::People::most_cars) {
            std::sort(out.cars.begin(), out.cars.end(), [&](const net::MovingCar& a, const net::MovingCar& b) { return nearest(a.position) < nearest(b.position); });
            out.cars.resize(net::People::most_cars);
        }
        sent_cars_ = static_cast<int>(out.cars.size());
        // Then where the parked ones stand, a few at a time.
        for (std::size_t n = 0; n < vehicles.size() && out.cars.size() < net::People::most_cars; ++n) {
            const std::size_t i = parked_next_ = (parked_next_ + 1) % vehicles.size();
            if (moved_[i].until <= now && flat(vehicles[i].position, feet_) < 640 && nearest(vehicles[i].position) < car_reach && own(vehicles[i].id) &&
                !(world.life && world.life->car_moving(vehicles[i].id))) say(i, net::CarParked);
        }
    }
    sent_people_ = static_cast<int>(out.persons.size());
    return true;
}

bool LanPeople::owner(int resident, int bot, std::uint8_t& slot, net::PersonHit& hit) const {
    for (const auto& b : people_) {
        if (b.local != (bot >= 0 ? bot : resident) || (b.last.kind == net::PersonKind::Bot) != (bot >= 0)) continue;
        slot = b.slot; hit.kind = b.last.kind; hit.id = b.last.id;
        return true;
    }
    return false;
}
void LanPeople::felled(int resident, int bot, double now) {
    for (auto& b : people_)
        if (b.local == (bot >= 0 ? bot : resident) && (b.last.kind == net::PersonKind::Bot) == (bot >= 0)) b.down_until = now + 1;
}
bool LanPeople::struck(const net::PersonHit& hit, double now, const std::string& who, PeopleWorld& world) {
    if (hit.kind == net::PersonKind::Bot) return world.bots && world.bots->damage_bot_by(hit.id, hit.amount, hit.from, now, who);
    const auto& actors = world.npcs.actors();
    for (std::size_t i = 0; i < actors.size(); ++i) {
        const int id = actors[i].resident;
        if (id < 0 || actors[i].mirrored) continue;
        const bool crew = !world.life || static_cast<std::size_t>(id) >= world.life->residents().size();
        if (crew != (hit.kind == net::PersonKind::Crew) || (crew ? id % 65536 : id) != hit.id) continue;
        return world.npcs.damage(i, hit.amount, hit.from) && world.npcs.actors()[i].health <= 0;
    }
    return false;
}

std::vector<net::Fate> LanPeople::take_fates(const life::LifeSimulation& life) {
    std::vector<net::Fate> out;
    const auto& residents = life.residents();
    const bool first = fates_.empty();
    fates_.resize(std::min<std::size_t>(residents.size(), 65535), 0);
    for (std::size_t i = 0; i < fates_.size(); ++i) {
        const auto kind = fate_of(residents[i], life.clock().minutes);
        if (static_cast<std::uint8_t>(kind) == fates_[i]) continue;
        // (Free again by the clock needs no telling: every game has the same clock. A mirror's death is
        // for the game that runs it to tell.)
        const bool told = first || kind == net::FateKind::Free ? kind != net::FateKind::Free : !residents[i].mirrored;
        fates_[i] = static_cast<std::uint8_t>(kind);
        if (told) out.push_back(tell(residents[i], kind));
    }
    return out;
}
std::vector<net::Fate> LanPeople::all_fates(const life::LifeSimulation& life) const {
    std::vector<net::Fate> out;
    for (const auto& r : life.residents())
        if (const auto kind = fate_of(r, life.clock().minutes); kind != net::FateKind::Free && r.id <= 65535) out.push_back(tell(r, kind));
    return out;
}
void LanPeople::apply(const net::Fate& fate, PeopleWorld& world) {
    if (!world.life || static_cast<std::size_t>(fate.resident) >= world.life->residents().size()) return;
    auto& life = *world.life;
    const auto& r = life.residents()[fate.resident];
    if (static_cast<std::size_t>(fate.resident) < fates_.size()) fates_[fate.resident] = static_cast<std::uint8_t>(fate.kind);
    if (fate.kind == net::FateKind::Dead) {
        // (Lying there still, if they are a mirror: their game says when the body goes.)
        if (!r.mirrored) life.kill(fate.resident, world.npcs);
        return;
    }
    if (fate.kind == net::FateKind::Free) {life.set_free(fate.resident); return;}
    if (!r.alive || fate.until <= life.clock().minutes) return;
    std::erase_if(people_, [&](const Body& b) { return b.last.kind == net::PersonKind::Resident && b.local == fate.resident; });
    life.unmirror(fate.resident, true, world.npcs);
    world.npcs.despawn_resident(fate.resident);
    if (fate.kind == net::FateKind::Hospital) life.hospitalise(fate.resident, fate.at, fate.until - life.clock().minutes);
    else life.imprison(fate.resident, fate.at, fate.until);
}

bool LanPeople::siren(const std::string& vehicle) const {
    return std::any_of(cars_.begin(), cars_.end(), [&](const Car& c) { return (c.last.flags & net::CarSiren) && c.id == vehicle; });
}
bool LanPeople::mirrored_car(const std::string& vehicle) const {
    return std::any_of(cars_.begin(), cars_.end(), [&](const Car& c) { return c.id == vehicle; });
}

}
