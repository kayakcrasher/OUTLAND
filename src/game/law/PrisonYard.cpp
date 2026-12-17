#include "outland/game/law/PrisonYard.hpp"
#include "outland/world/StatePrison.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::law {
namespace {
using namespace world::prison;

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
            return {at, 8 + random() * 12};
        }
        if (r < .55F) {            // a picnic table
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
    return people_.size() != before;
}

const PrisonPerson* PrisonYard::find(int bot) const {
    for (const auto& p : people_) if (p.bot == bot) return &p;
    return nullptr;
}

int PrisonYard::inmates() const {
    return static_cast<int>(std::count_if(people_.begin(), people_.end(), [](const PrisonPerson& p) { return !p.guard; }));
}

void PrisonYard::update(float dt, float hour) {
    if (!(dt > 0) || !std::isfinite(dt)) return;
    dt = std::min(dt, .25F);
    phase_ = phase_at(hour);
    for (auto& p : people_) {
        const bool moves = !p.guard || p.rover || p.patrol_a.x != 0 || p.patrol_b.x != 0;
        if (!moves) continue;   // at a post
        if (!p.phase_known || p.phase != phase_) {   // the bell: off to the next thing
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
            continue;
        }
        if (p.route.empty()) {
            plan(p, phase_);
            if (p.route.empty()) continue;
        }
        const PrisonLeg leg = p.route.front();
        p.target = {leg.at.x, p.local.y, leg.at.y};
        Vector3 to = Vector3Subtract(p.target, p.local);
        to.y = 0;
        const float left = Vector3Length(to);
        // Late for the bell: a brisk walk.
        const float speed = p.guard ? patrol_speed : (p.route.size() > 2 ? walk_speed * 1.35F : walk_speed);
        const float step = speed * dt;
        if (left <= step) {
            p.local = {p.target.x, p.local.y, p.target.z};
            p.route.erase(p.route.begin());
            p.walking = false;
            p.wait = leg.dwell;
            if (p.route.empty() && !p.guard) {   // arrived: face what he came for
                switch (p.phase) {
                case PrisonPhase::Count: p.yaw = 180; break;
                case PrisonPhase::Breakfast: case PrisonPhase::Lunch: case PrisonPhase::Dinner:
                    p.yaw = p.local.x < mess_tables[static_cast<std::size_t>(p.slot) % mess_tables.size()].x ? 90 : -90; break;
                case PrisonPhase::Yard: case PrisonPhase::FreeTime:
                    if (p.gang && p.local.z < bleachers_z0) p.yaw = 180 + (random() * 2 - 1) * 60;
                    break;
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
