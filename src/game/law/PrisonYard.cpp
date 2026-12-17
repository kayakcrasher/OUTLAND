#include "outland/game/law/PrisonYard.hpp"
#include "outland/world/StatePrison.hpp"
#include "outland/characters/SkeletalGait.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::law {
namespace {
using namespace world::prison;
void stop_for(PrisonPerson& p);

enum class Area { Yard, Mess, Block, Cell };
Area area_of(Vector2 at) {
    if (at.y > block_z0) return at.y > cell_front - .1F && at.x < shu_x0 ? Area::Cell : Area::Block;
    if (at.x > mess_x0 - .2F && at.y > mess_z0 && at.y < mess_z1) return Area::Mess;
    return Area::Yard;
}
int cell_of(float x) { return std::clamp(static_cast<int>(std::floor((x - cell_x0) / cell_w)), 0, cells - 1); }
float cell_door_x(int k) { return cell_x0 + static_cast<float>(k) * cell_w + .8F; }
bool indoors(Area a) { return a == Area::Block || a == Area::Cell; }
// Day room seats: the steel tables' stools.
constexpr std::array<float, 6> day_tables_x{-30.0F, -22.0F, -14.0F, -6.0F, 10.0F, 18.0F};
constexpr std::array<float, 2> day_tables_z{25.0F, 30.5F};
}

PrisonPhase phase_at(float hour) {
    if (!std::isfinite(hour)) hour = 12;
    hour = std::fmod(std::fmod(hour, 24.0F) + 24.0F, 24.0F);
    if (hour < 6.5F) return PrisonPhase::LightsOut;
    if (hour < 7) return PrisonPhase::Count;
    if (hour < 8) return PrisonPhase::Breakfast;
    if (hour < 12) return PrisonPhase::Yard;
    if (hour < 13) return PrisonPhase::Lunch;
    if (hour < 17) return PrisonPhase::Yard;
    if (hour < 18) return PrisonPhase::Dinner;
    if (hour < 21.5F) return PrisonPhase::FreeTime;
    if (hour < 22) return PrisonPhase::Count;
    return PrisonPhase::LightsOut;
}

const char* phase_name(PrisonPhase phase) {
    switch (phase) {
    case PrisonPhase::LightsOut: return "Lights out - in your cell";
    case PrisonPhase::Count: return "Count - stand at your cell door";
    case PrisonPhase::Breakfast: return "Breakfast - the mess hall";
    case PrisonPhase::Yard: return "Yard time";
    case PrisonPhase::Lunch: return "Lunch - the mess hall";
    case PrisonPhase::Dinner: return "Dinner - the mess hall";
    case PrisonPhase::FreeTime: return "Free time - the day room or the yard";
    }
    return "";
}

float PrisonYard::random() {
    rng_ ^= rng_ << 13; rng_ ^= rng_ >> 7; rng_ ^= rng_ << 17;
    return static_cast<float>(rng_ >> 40) / 16777216.0F;
}

Vector3 PrisonYard::yard_spot() {
    return {yard_x0 + (yard_x1 - yard_x0) * random(), 0, yard_z0 + (yard_z1 - yard_z0) * random()};
}

PrisonLeg PrisonYard::activity(const PrisonPerson& p, PrisonPhase phase) {
    const auto jitter = [&](float r) { return (random() * 2 - 1) * r; };
    const float x0 = cell_x0 + static_cast<float>(p.cell) * cell_w;
    switch (phase) {
    case PrisonPhase::LightsOut:   // in his cell, between the door and the bunk
        return {{x0 + 1.9F + jitter(.2F), cell_front + 2.2F + random() * 2.2F}, 20 + random() * 30};
    case PrisonPhase::Count:       // at his cell door, facing out
        return {{cell_door_x(p.cell) + .4F, cell_front - .9F}, 60};
    case PrisonPhase::Breakfast:
    case PrisonPhase::Lunch:
    case PrisonPhase::Dinner: {    // a seat at the long tables
        const Vector2 t = mess_tables[static_cast<std::size_t>(p.slot) % mess_tables.size()];
        const float side = (p.slot / static_cast<int>(mess_tables.size())) % 2 == 0 ? -1.0F : 1.0F;
        return {{t.x + side * 1.05F, t.y + jitter(1.7F)}, 60};
    }
    case PrisonPhase::FreeTime:
        if (p.slot % 2 == 0) {     // the day room: a table, the TV, the phones
            const float r = random();
            if (r < .2F) return {{-34.5F + jitter(1.5F), block_z0 + 2.2F + random()}, 15 + random() * 25};
            if (r < .32F) return {{-38.8F, 24.25F + 1.4F * static_cast<float>(static_cast<int>(random() * 3))}, 10 + random() * 15};
            const float tx = day_tables_x[static_cast<std::size_t>(random() * 6) % 6];
            const float tz = day_tables_z[static_cast<std::size_t>(random() * 2) % 2];
            return {{tx + jitter(.7F), tz + (random() < .5F ? -1.4F : 1.4F)}, 15 + random() * 30};
        }
        [[fallthrough]];
    case PrisonPhase::Yard: {
        if (p.gang)                // the gangs hold the bleachers and the court's edge
            return {{bleachers_x0 + 1 + random() * (bleachers_x1 - bleachers_x0 - 2), bleachers_z0 - .9F - random() * 2.2F}, 6 + random() * 14};
        const float r = random();
        if (r < .3F) {             // the weights: a bench, the rack or a bar
            const std::size_t k = static_cast<std::size_t>(random() * 6) % 6;
            const Vector2 at = k < benches.size() ? benches[k] : pullup_bars[k - benches.size()];
            const Vector3 me = player_local();
            if (!player_here_ || std::hypot(me.x - at.x, me.z - at.y) > 1.6F) return {at, 10 + random() * 14};
        }
        if (r < .6F) {             // a picnic table
            const Vector2 t = tables[static_cast<std::size_t>(random() * 6) % tables.size()];
            return {{t.x + jitter(.9F), t.y + (random() < .5F ? -.9F : .9F)}, 8 + random() * 16};
        }
        const Vector3 at = yard_spot();   // a walk, round the yard
        return {{at.x, at.z}, 2 + random() * 6};
    }
    }
    return {{p.local.x, p.local.z}, 5};
}

void PrisonYard::route_to(PrisonPerson& p, PrisonLeg goal, bool via_counter) {
    p.route.clear();
    const Vector2 from{p.local.x, p.local.z};
    Area a = area_of(from);
    const Area b = area_of(goal.at);
    const int from_cell = cell_of(from.x), to_cell = cell_of(goal.at.x);
    const auto leg = [&](float x, float z) { p.route.push_back({{x, z}, 0}); };
    if (a == Area::Cell && !(b == Area::Cell && from_cell == to_cell)) {   // out of his cell
        leg(cell_door_x(from_cell), cell_front + .8F);
        leg(cell_door_x(from_cell), cell_front - 1.3F);
        a = Area::Block;
    }
    if (a == Area::Block && !indoors(b)) {                                 // out of the block's yard door
        leg(0, block_z0 + 1.5F);
        leg(0, block_z0 - 1.5F);
        a = Area::Yard;
    }
    if (a == Area::Mess && b != Area::Mess) {                              // out of the mess hall
        leg(mess_x0 + 1.5F, mess_door.y);
        leg(mess_x0 - 1.5F, mess_door.y);
        a = Area::Yard;
    }
    if (b == Area::Mess && a != Area::Mess) {
        leg(mess_x0 - 1.5F, mess_door.y);
        leg(mess_x0 + 1.5F, mess_door.y);
    }
    if (indoors(b) && !indoors(a)) {
        leg(0, block_z0 - 1.5F);
        leg(0, block_z0 + 1.5F);
    }
    if (b == Area::Cell && !(area_of(from) == Area::Cell && from_cell == to_cell)) {
        leg(cell_door_x(to_cell), cell_front - 1.3F);
        leg(cell_door_x(to_cell), cell_front + .8F);
    }
    if (via_counter) p.route.push_back({{mess_counter.x, mess_counter.y + (random() * 2 - 1) * 2.5F}, 2.5F});
    p.route.push_back(goal);
}

void PrisonYard::plan(PrisonPerson& p, PrisonPhase phase) {
    if (p.to_shu || p.shu > 0 || p.foe != no_foe || p.responding != no_foe || p.down > 0) return;   // busy
    p.watching = -1;
    const bool changed = !p.phase_known || p.phase != phase;
    p.phase = phase;
    p.phase_known = true;
    if (p.guard) {
        if (!p.rover && !(p.patrol_a.x != 0 || p.patrol_b.x != 0)) return;   // at a post
        Vector3 a = p.patrol_a, b = p.patrol_b;
        if (p.rover) {
            switch (phase) {
            case PrisonPhase::Breakfast: case PrisonPhase::Lunch: case PrisonPhase::Dinner:
                a = {mess_x0 + 2.5F, 0, mess_z0 + 3}; b = {mess_x0 + 2.5F, 0, mess_z1 - 3}; break;
            case PrisonPhase::LightsOut: case PrisonPhase::Count: case PrisonPhase::FreeTime:
                a = {cell_x0 + 2, 0, cell_front - 2.6F}; b = {shu_x0 - 2, 0, cell_front - 2.6F}; break;
            case PrisonPhase::Yard:
                a = {yard_x0 + 1, 0, 12}; b = {yard_x1 - 1, 0, 12}; break;
            }
            p.patrol_a = a;
            p.patrol_b = b;
        }
        if (changed) {
            route_to(p, {{a.x, a.z}, 2});
            return;
        }
        const Vector3 next = Vector3Distance(p.local, a) < 1.5F ? b : a;
        p.route.push_back({{next.x, next.z}, 3 + random() * 2});
        return;
    }
    const bool meal = phase == PrisonPhase::Breakfast || phase == PrisonPhase::Lunch || phase == PrisonPhase::Dinner;
    route_to(p, activity(p, phase), meal && changed);
}

void PrisonYard::start(Vector3 centre, float yaw, std::uint64_t seed, const Chooser& choose, float hour) {
    people_.clear();
    phase_ = phase_at(hour);
    snitch_ = -1;
    centre_ = centre;
    yaw_ = yaw;
    seed_ = seed;
    rng_ = (seed ^ 0x9e3779b97f4a7c15ULL) | 1;
    next_bot_ = first_bot;
    next_slot_ = 0;
    const auto guard = [&](Vector3 at, float facing) {
        PrisonPerson p;
        p.bot = next_bot_++;
        p.guard = true;
        p.character = choose ? choose(true, false, seed + static_cast<std::uint64_t>(p.bot)) : std::string();
        p.local = at;
        p.yaw = facing;
        p.target = at;
        people_.push_back(std::move(p));
        return &people_.back();
    };
    // The towers (looking into the yard), the gate (looking out), and two on the yard's beat.
    for (const float sx : {-1.0F, 1.0F})
        for (const float sz : {-1.0F, 1.0F})
            guard({sx * tower_at, tower_floor, sz * tower_at}, std::atan2(-sx, -sz) * RAD2DEG);
    for (const float sx : {-1.0F, 1.0F}) guard({sx * (gate_half + 2.4F), 0, -wall_half - 1.6F}, 180);   // either side of the gate
    guard({desk.x, 0, desk.y + 1.0F}, 180);   // at the desk inside the cell block's door
    // The yard's guard walks its middle all day; the rover follows the inmates.
    for (const float z : {-11.0F, 12.0F}) {
        auto* p = guard({yard_x0 + 1, 0, z}, 90);
        p->patrol_a = {yard_x0 + 1, 0, z};
        p->patrol_b = {yard_x1 - 1, 0, z};
        p->rover = z > 0;
    }
    // The yard's own: law breakers, and a few gangsters already doing time.
    for (int k = 0; k < 9; ++k) admit(k % 3 == 0, choose);
    pick_dealer();
}

void PrisonYard::pick_dealer() {
    if (dealer_ >= 0 && find(dealer_)) return;
    dealer_ = -1;
    for (const auto& p : people_)
        if (!p.guard && p.gang && p.bot != snitch_) { dealer_ = p.bot; return; }
}

bool PrisonYard::guard_near(Vector3 w, float radius) const {
    const Vector3 l = world::prison::to_local(centre_, yaw_, w);
    return std::any_of(people_.begin(), people_.end(), [&](const PrisonPerson& p) {
        return p.guard && std::hypot(p.local.x - l.x, p.local.z - l.z) < radius;
    });
}

bool PrisonYard::shakedown_coming() const {
    return std::any_of(people_.begin(), people_.end(), [](const PrisonPerson& p) { return p.guard && p.search && p.responding == player_foe; });
}

bool PrisonYard::shakedown_player() {
    if (!player_here_ || shakedown_coming()) return false;
    const Vector3 me = player_local();
    PrisonPerson* guard = nullptr;
    for (auto& p : people_)
        if (p.guard && (p.rover || p.patrol_a.x != 0 || p.patrol_b.x != 0) && p.responding == no_foe &&
            (!guard || Vector3Distance(p.local, me) < Vector3Distance(guard->local, me)))
            guard = &p;
    if (!guard) return false;
    stop_for(*guard);
    guard->responding = player_foe;
    guard->search = true;
    guard->chase = 0;
    return true;
}

int PrisonYard::admit(bool gang, const Chooser& choose) {
    if (inmates() >= max_inmates) return -1;
    PrisonPerson p;
    p.bot = next_bot_++;
    p.gang = gang;
    p.character = choose ? choose(false, gang, seed_ + static_cast<std::uint64_t>(p.bot) * 31ULL) : std::string();
    p.slot = next_slot_++;
    // A cell of his own (two to a cell once the house is full), never the player's.
    const int k = p.slot % (cells - 1);
    p.cell = k < player_cell ? k : k + 1;
    // He starts where the day has everyone (straight there, not walked).
    const PrisonLeg at = activity(p, phase_);
    p.local = {at.at.x, 0, at.at.y};
    p.yaw = random() * 360;
    p.target = p.local;
    p.wait = random() * 4;
    p.phase = phase_;
    p.phase_known = true;
    people_.push_back(std::move(p));
    return people_.back().bot;
}

int PrisonYard::recruit(int bot, const Chooser& choose) {
    for (auto& p : people_) {
        if (p.bot != bot || p.guard) continue;
        if (snitch_ == bot) snitch_ = -1;
        if (dealer_ == bot) dealer_ = -1;
        p.bot = next_bot_++;
        p.gang = true;
        p.character = choose ? choose(false, true, seed_ + static_cast<std::uint64_t>(p.bot) * 31ULL) : std::string();
        return p.bot;
    }
    return -1;
}

int PrisonYard::mark_snitch() {
    if (snitch_ >= 0 && find(snitch_)) return snitch_;
    snitch_ = -1;
    std::vector<int> pool;
    for (const auto& p : people_) if (!p.guard && !p.gang) pool.push_back(p.bot);
    if (pool.empty()) for (const auto& p : people_) if (!p.guard) pool.push_back(p.bot);
    if (!pool.empty()) snitch_ = pool[static_cast<std::size_t>(random() * static_cast<float>(pool.size())) % pool.size()];
    return snitch_;
}

void PrisonYard::pause(int bot, float seconds) {
    for (auto& p : people_)
        if (p.bot == bot && !p.guard) {
            p.walking = false;
            p.held = std::max(p.held, seconds);
        }
}

bool PrisonYard::remove(int bot) {
    const auto before = people_.size();
    std::erase_if(people_, [&](const PrisonPerson& p) { return p.bot == bot && !p.guard; });
    if (bot == snitch_) snitch_ = -1;
    if (bot == dealer_) { dealer_ = -1; pick_dealer(); }
    return people_.size() != before;
}

const PrisonPerson* PrisonYard::find(int bot) const {
    for (const auto& p : people_) if (p.bot == bot) return &p;
    return nullptr;
}

int PrisonYard::inmates() const {
    return static_cast<int>(std::count_if(people_.begin(), people_.end(), [](const PrisonPerson& p) { return !p.guard; }));
}

PrisonPerson* PrisonYard::person(int bot) {
    for (auto& p : people_) if (p.bot == bot) return &p;
    return nullptr;
}

Vector3 PrisonYard::player_local() const {
    Vector3 l = world::prison::to_local(centre_, yaw_, player_);
    l.y = 0;
    return l;
}

bool PrisonYard::player_fighting() const {
    return player_here_ && std::any_of(people_.begin(), people_.end(), [](const PrisonPerson& p) { return p.foe == player_foe; });
}

bool PrisonYard::fight_on() const {
    return std::any_of(people_.begin(), people_.end(), [](const PrisonPerson& p) { return p.foe != no_foe; });
}

namespace {
// Stop what he's doing (a fight, a search, a crowd to join).
void stop_for(PrisonPerson& p) {
    p.route.clear();
    p.wait = 0;
    p.walking = false;
    p.move = PrisonMove::None;
    p.local.y = 0;
}
}

bool PrisonYard::start_fight(int a, int b) {
    PrisonPerson* x = person(a);
    PrisonPerson* y = b == player_foe ? nullptr : person(b);
    const auto free = [](const PrisonPerson* p) { return p && !p->guard && p->foe == no_foe && p->down <= 0 && p->shu <= 0 && !p->to_shu; };
    if (!free(x) || (b != player_foe && !free(y)) || a == b) return false;
    const Vector3 at = y ? Vector3Lerp(x->local, y->local, .5F) : player_local();
    for (PrisonPerson* f : {x, y}) {
        if (!f) continue;
        stop_for(*f);
        f->foe = f == x ? b : a;
        f->health = 100;
        f->punch = -1;
        f->punch_wait = .4F + random() * .8F;
        f->watching = -1;
    }
    // The yard gathers round.
    const Area where = area_of({at.x, at.z});
    for (auto& p : people_) {
        if (p.guard || p.foe != no_foe || p.down > 0 || p.shu > 0 || p.to_shu || p.watching >= 0 || p.held > 0) continue;
        if (area_of({p.local.x, p.local.z}) != where || Vector3Distance(p.local, at) > 18) continue;
        if (phase_ == PrisonPhase::LightsOut || phase_ == PrisonPhase::Count) continue;
        stop_for(p);
        p.watching = a;
        const float t = random() * 2 * PI, r = 2.8F + random() * 1.4F;
        route_to(p, {{at.x + std::cos(t) * r, at.z + std::sin(t) * r}, 0});
    }
    // The nearest guard on his feet comes to break it up.
    PrisonPerson* guard = nullptr;
    for (auto& p : people_)
        if (p.guard && (p.rover || p.patrol_a.x != 0 || p.patrol_b.x != 0) && p.responding == no_foe && !p.to_shu &&
            (!guard || Vector3Distance(p.local, at) < Vector3Distance(guard->local, at)))
            guard = &p;
    if (guard) {
        stop_for(*guard);
        guard->responding = a;
        guard->chase = 0;
    }
    return true;
}

PrisonYard::Punch PrisonYard::player_punch(Vector3 w, float facing_degrees, float damage) {
    const Vector3 me = player_local();
    (void)w;
    const float f = (facing_degrees - yaw_) * DEG2RAD;
    const Vector3 ahead{std::sin(f), 0, std::cos(f)};
    PrisonPerson* best = nullptr;
    float best_d = punch_reach;
    for (auto& p : people_) {
        if (p.guard || p.down > 0 || p.shu > 0) continue;
        Vector3 to = Vector3Subtract(p.local, me);
        to.y = 0;
        const float d = Vector3Length(to);
        if (d > best_d || d < 1e-3F || Vector3DotProduct(Vector3Scale(to, 1 / d), ahead) < .55F) continue;
        best = &p;
        best_d = d;
    }
    if (!best) return {};
    Punch hit{best->bot, false};
    if (best->foe != player_foe) {
        if (best->foe != no_foe) end_fight(best->bot, false);   // he was busy with someone else: now it's you
        start_fight(best->bot, player_foe);
        for (auto& g : people_) if (g.guard && g.responding == best->bot) g.responding = player_foe;   // you started it
        for (auto& w : people_) if (w.watching == best->bot) w.watching = player_foe;
    }
    best->health -= damage;
    best->punch = -1;
    best->punch_wait = std::max(best->punch_wait, .35F);       // rocked
    if (best->health <= 0) {
        hit.knocked_out = true;
        best->down = 25;
        best->foe = no_foe;
        best->move = PrisonMove::None;
        best->route.clear();
    }
    return hit;
}

void PrisonYard::player_beaten() {
    for (auto& p : people_)
        if (p.foe == player_foe) {
            p.foe = no_foe;
            p.move = PrisonMove::None;
            p.phase_known = false;
            p.wait = 2;
        }
}

void PrisonYard::end_fight(int bot, bool shu) {
    PrisonPerson* p = person(bot);
    if (!p) return;
    const int foe = p->foe;
    p->foe = no_foe;
    p->move = PrisonMove::None;
    p->punch = -1;
    p->route.clear();
    if (shu && p->down <= 0) {
        p->to_shu = true;
        route_to(*p, {{0, block_z0 + 1.5F}, 0});   // marched to the block, and on to the SHU
    } else {
        p->phase_known = false;
    }
    if (foe >= 0)
        if (PrisonPerson* q = person(foe); q && q->foe == bot) {
            q->foe = no_foe;
            q->move = PrisonMove::None;
            q->punch = -1;
            q->phase_known = false;
        }
}

void PrisonYard::fight_step(PrisonPerson& p, float dt) {
    Vector3 there{};
    PrisonPerson* other = nullptr;
    if (p.foe == player_foe) {
        there = player_local();
        if (!player_here_ || area_of({there.x, there.z}) != area_of({p.local.x, p.local.z})) {   // you got away
            p.foe = no_foe;
            p.move = PrisonMove::None;
            p.phase_known = false;
            return;
        }
    } else {
        other = person(p.foe);
        if (!other || other->foe != p.bot || other->down > 0 || other->shu > 0) {
            p.foe = no_foe;
            p.move = PrisonMove::None;
            p.phase_known = false;
            return;
        }
        there = other->local;
    }
    Vector3 to = Vector3Subtract(there, p.local);
    to.y = 0;
    const float d = Vector3Length(to);
    if (d > 1e-3F) p.yaw = std::atan2(to.x, to.z) * RAD2DEG;
    if (d > 1.15F) {   // close in
        const float step = std::min(d - 1.0F, 2.2F * dt);
        p.local = Vector3Add(p.local, Vector3Scale(to, step / d));
        p.walking = true;
        p.move = PrisonMove::Guard;
        p.punch = -1;
        return;
    }
    p.walking = false;
    if (p.punch < 0) {
        p.punch_wait -= dt;
        p.move = PrisonMove::Guard;
        p.move_phase = 0;
        if (p.punch_wait <= 0) p.punch = 0;
        return;
    }
    const float was = p.punch;
    p.punch += dt / .45F;
    p.move = PrisonMove::Punch;
    p.move_phase = std::min(p.punch, 1.0F);
    if (was < .5F && p.punch >= .5F && d < punch_reach && random() < .65F) {   // it lands
        const float hit = 8 + random() * 7;
        if (!other) player_damage_ += hit * .8F;
        else {
            other->health -= hit;
            other->punch_wait = std::max(other->punch_wait, .3F);
            if (other->health <= 0) {   // down: the fight's over; the guard comes for the one standing
                other->down = 25;
                other->foe = no_foe;
                other->move = PrisonMove::None;
                other->punch = -1;
                for (auto& g : people_) if (g.guard && g.responding == other->bot) g.responding = p.bot;
                p.foe = no_foe;
                p.move = PrisonMove::Guard;
                p.punch = -1;
                p.wait = 2;
                p.phase_known = false;
                return;
            }
        }
    }
    if (p.punch >= 1) {
        p.punch = -1;
        p.punch_wait = .7F + random() * 1.0F;
    }
}

void PrisonYard::update(float dt, float hour) {
    if (!(dt > 0) || !std::isfinite(dt)) return;
    dt = std::min(dt, .25F);
    clock_ += dt;
    phase_ = phase_at(hour);
    // Now and then two inmates in the yard go at it.
    if (phase_ == PrisonPhase::Yard || phase_ == PrisonPhase::FreeTime) {
        next_fight_ -= dt;
        if (next_fight_ <= 0) {
            next_fight_ = fight_every_min + random() * (fight_every_max - fight_every_min);
            std::vector<PrisonPerson*> yard;
            for (auto& p : people_)
                if (!p.guard && p.foe == no_foe && p.down <= 0 && p.shu <= 0 && !p.to_shu && p.watching < 0 &&
                    area_of({p.local.x, p.local.z}) == Area::Yard && p.bot != snitch_ && p.bot != dealer_)
                    yard.push_back(&p);
            if (yard.size() >= 2) {
                PrisonPerson* a = yard[static_cast<std::size_t>(random() * static_cast<float>(yard.size())) % yard.size()];
                PrisonPerson* b = nullptr;
                float score = 1e9F;
                for (PrisonPerson* q : yard) {
                    if (q == a) continue;
                    const float s = Vector3Distance(a->local, q->local) + (q->gang == a->gang ? 10.0F : 0.0F);   // the other side
                    if (s < score) { score = s; b = q; }
                }
                if (b && Vector3Distance(a->local, b->local) < 24) start_fight(a->bot, b->bot);
            }
        }
    }
    for (auto& p : people_) {
        // In the SHU: out at the block door when the time's done.
        if (p.shu > 0) {
            p.shu -= dt;
            if (p.shu <= 0) {
                p.local = {0, 0, block_z0 + 1.5F};
                p.phase_known = false;
            }
            continue;
        }
        if (p.down > 0) {   // out cold, then up and back to the day
            p.down -= dt;
            p.walking = false;
            if (p.down <= 0) { p.health = 60; p.phase_known = false; p.wait = 1; }
            continue;
        }
        if (p.foe != no_foe) { fight_step(p, dt); continue; }
        // A guard on his way to a fight: run, and break it up when he gets there.
        if (p.guard && p.responding != no_foe) {
            p.chase += dt;
            Vector3 there{};
            PrisonPerson* who = p.responding == player_foe ? nullptr : person(p.responding);
            const bool gone = p.responding == player_foe ? !player_here_ : (!who || who->shu > 0 || who->to_shu);
            if (who) there = who->local; else there = player_local();
            if (gone || p.chase > (p.search ? 60.0F : 35.0F)) { p.responding = no_foe; p.search = false; p.phase_known = false; continue; }
            Vector3 to = Vector3Subtract(there, p.local);
            to.y = 0;
            const float d = Vector3Length(to);
            if (d < 2.0F) {
                if (!who && p.search) {   // hands on the wall
                    player_searched_ = true;
                    p.search = false;
                    p.responding = no_foe;
                    p.phase_known = false;
                    p.wait = 2;
                } else if (!who) {
                    player_caught_ = true;
                    player_beaten();
                    p.responding = no_foe;
                    p.phase_known = false;
                } else {
                    end_fight(who->bot, true);   // to the SHU (he's marched off; the guard walks behind)
                    p.responding = no_foe;
                    p.route.clear();
                    route_to(p, {{1.2F, block_z0 - 1.0F}, 3});
                    p.phase_known = true;
                }
                continue;
            }
            // Another room: through the doors (the route's legs up to the last), then straight at them.
            if (area_of({p.local.x, p.local.z}) != area_of({there.x, there.z})) {
                if (p.route.size() < 2) route_to(p, {{there.x, there.z}, 0});
                if (p.route.size() >= 2) {
                    to = Vector3Subtract({p.route.front().at.x, 0, p.route.front().at.y}, p.local);
                    to.y = 0;
                    const float dl = Vector3Length(to);
                    const float pace = p.search ? patrol_speed * 1.3F : run_speed;
                    if (dl <= pace * dt) {
                        p.local = {p.route.front().at.x, p.local.y, p.route.front().at.y};
                        p.route.erase(p.route.begin());
                        continue;
                    }
                    p.yaw = std::atan2(to.x, to.z) * RAD2DEG;
                    p.local = Vector3Add(p.local, Vector3Scale(to, pace * dt / dl));
                    p.walking = true;
                    continue;
                }
            }
            p.route.clear();
            p.yaw = std::atan2(to.x, to.z) * RAD2DEG;
            p.local = Vector3Add(p.local, Vector3Scale(to, std::min(d, (p.search ? patrol_speed * 1.3F : run_speed) * dt) / d));
            p.walking = true;
            continue;
        }
        // The crowd: cheering until it's over.
        if (p.watching != -1) {
            const PrisonPerson* f = p.watching == player_foe ? nullptr : find(p.watching);
            const bool on = p.watching == player_foe ? player_fighting() : (f && f->foe != no_foe);
            if (!on) { p.watching = -1; p.move = PrisonMove::None; p.phase_known = false; p.wait = random() * 2; }
            else if (p.route.empty()) {
                const Vector3 at = f ? f->local : player_local();
                p.yaw = std::atan2(at.x - p.local.x, at.z - p.local.z) * RAD2DEG;
                p.move = PrisonMove::Cheer;
                p.move_phase = std::fmod(clock_ * .8F + static_cast<float>(p.slot) * .37F, 1.0F);
                p.walking = false;
                continue;
            }
        }
        const bool moves = !p.guard || p.rover || p.patrol_a.x != 0 || p.patrol_b.x != 0;
        if (!moves) continue;   // at a post
        if (!p.to_shu && (!p.phase_known || p.phase != phase_)) {   // the bell: off to the next thing
            p.move = PrisonMove::None;
            p.local.y = 0;
            plan(p, phase_);
            p.wait = std::min(p.wait, random() * 3);
        }
        if (p.held > 0) {   // stopped for someone
            p.held -= dt;
            p.walking = false;
            continue;
        }
        if (p.wait > 0) {
            p.wait -= dt;
            p.walking = false;
            // At the weights: reps.
            if (p.move == PrisonMove::Press || p.move == PrisonMove::PullUp) {
                p.move_phase = std::fmod(p.move_phase + dt / 2.2F, 1.0F);
                p.local.y = p.move == PrisonMove::PullUp ? .12F + .42F * characters::pullup_rise(p.move_phase) : 0;
            }
            continue;
        }
        if (p.move != PrisonMove::None && p.watching == -1) { p.move = PrisonMove::None; p.local.y = 0; }
        if (p.route.empty()) {
            if (p.to_shu) {   // through the block door and into the SHU
                p.to_shu = false;
                p.local = {shu_mid + 1.6F, 0, shu_front + 5.0F};
                p.shu = shu_seconds;
                p.phase_known = false;
                continue;
            }
            plan(p, phase_);
            if (p.route.empty()) continue;
        }
        const PrisonLeg leg = p.route.front();
        p.target = {leg.at.x, p.local.y, leg.at.y};
        Vector3 to = Vector3Subtract(p.target, p.local);
        to.y = 0;
        const float left = Vector3Length(to);
        // Late for the bell: a brisk walk.
        const float speed = p.guard ? patrol_speed : (p.route.size() > 2 || p.watching != -1 ? walk_speed * 1.35F : walk_speed);
        const float step = speed * dt;
        if (left <= step) {
            p.local = {p.target.x, p.local.y, p.target.z};
            p.route.erase(p.route.begin());
            p.walking = false;
            p.wait = leg.dwell;
            if (p.route.empty() && !p.guard && p.watching == -1) {   // arrived: face what he came for
                switch (p.phase) {
                case PrisonPhase::Count: p.yaw = 180; break;
                case PrisonPhase::Breakfast: case PrisonPhase::Lunch: case PrisonPhase::Dinner:
                    p.yaw = p.local.x < mess_tables[static_cast<std::size_t>(p.slot) % mess_tables.size()].x ? 90 : -90; break;
                case PrisonPhase::Yard: case PrisonPhase::FreeTime: {
                    if (p.gang && p.local.z < bleachers_z0) p.yaw = 180 + (random() * 2 - 1) * 60;
                    const Vector2 at{p.local.x, p.local.z};
                    for (const Vector2 b : benches)
                        if (std::hypot(at.x - b.x, at.y - b.y) < .05F) { p.move = PrisonMove::Press; p.yaw = 90; p.move_phase = 0; }
                    for (const Vector2 b : pullup_bars)
                        if (std::hypot(at.x - b.x, at.y - b.y) < .05F) { p.move = PrisonMove::PullUp; p.yaw = 90; p.move_phase = 0; }
                    break;
                }
                default: break;
                }
            }
            continue;
        }
        p.walking = true;
        p.local = Vector3Add(p.local, Vector3Scale(to, step / left));
        p.yaw = std::atan2(to.x, to.z) * RAD2DEG;
    }
}

Vector3 PrisonYard::world(const PrisonPerson& p) const {
    const float a = yaw_ * DEG2RAD;
    return {centre_.x + p.local.x * std::cos(a) + p.local.z * std::sin(a), centre_.y + p.local.y + .12F,
            centre_.z - p.local.x * std::sin(a) + p.local.z * std::cos(a)};
}

bool PrisonYard::inside(Vector3 w) const {
    return world::prison::inside(world::prison::to_local(centre_, yaw_, w));
}

} // namespace outland::game::law
