#include "outland/game/life/Roadhouse.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::life {
namespace {
constexpr float floor_y = .3F;          // the bar's floor (and the terrace's deck)
constexpr float court_y = .15F;         // the forecourt's pavers
constexpr float diner_pace = 1.25F, staff_pace = 1.5F;
constexpr Vector3 pass_front{1.6F, floor_y, 2.7F};    // the waitresses' side of the pass
constexpr Vector3 pass_kitchen{1.8F, floor_y, 3.95F}; // the cooks' side
constexpr Vector3 bar_pass{.4F, floor_y, 4.4F};       // the bartenders reach it from the gap by the bar's end
constexpr float bar_aisle = 5.9F;                     // behind the bar, between the counter and the back bar

Vector3 at(float x, float y, float z) { return {x, y, z}; }
float yaw_to(Vector3 from, Vector3 to) { return std::atan2(to.x - from.x, to.z - from.z) * 180.0F / 3.14159265F; }
} // namespace

const std::vector<RoadhouseSeat>& Roadhouse::seats() {
    static const std::vector<RoadhouseSeat> all = [] {
        std::vector<RoadhouseSeat> out;
        // The nine stools along the bar, facing it.
        for (int i = 0; i < 9; ++i) {
            const float x = -10.2F + 1.1F * static_cast<float>(i);
            RoadhouseSeat s;
            s.seat = at(x, floor_y + .82F, 3.45F); s.yaw = 0;
            s.plate = at(x, floor_y + 1.12F, 4.3F); s.serve = at(x, floor_y, 5.3F);
            s.bar = true;
            out.push_back(s);
        }
        // The booths down the west wall: a diner on each bench, facing across the table.
        for (const float zc : {-6.0F, -3.0F, 0.0F})
            for (const float side : {-1.0F, 1.0F}) {
                RoadhouseSeat s;
                s.seat = at(-11.7F, floor_y + .48F, zc + side * .85F); s.yaw = side < 0 ? 0.0F : 180.0F;
                s.plate = at(-11.8F, floor_y + .79F, zc + side * .22F); s.serve = at(-10.0F, floor_y, zc);
                out.push_back(s);
            }
        // The brotherhood's long table: four a side.
        for (const float side : {-1.0F, 1.0F})
            for (const float x : {5.0F, 6.5F, 8.0F, 9.5F}) {
                RoadhouseSeat s;
                s.seat = at(x, floor_y + .45F, -5.2F + side * .95F); s.yaw = side < 0 ? 0.0F : 180.0F;
                s.plate = at(x, floor_y + .81F, -5.2F + side * .3F); s.serve = at(x + .55F, floor_y, side < 0 ? -7.0F : -3.4F);
                s.long_table = true;
                out.push_back(s);
            }
        // The terrace's picnic tables: two a bench.
        for (const float zc : {-4.5F, -.5F, 3.5F})
            for (const float side : {-1.0F, 1.0F})
                for (const float x : {17.1F, 18.1F}) {
                    RoadhouseSeat s;
                    s.seat = at(x, floor_y + .46F, zc + side * .75F); s.yaw = side < 0 ? 0.0F : 180.0F;
                    s.plate = at(x, floor_y + .79F, zc + side * .22F); s.serve = at(16.1F, floor_y, zc + side * .3F);
                    s.terrace = true;
                    out.push_back(s);
                }
        return out;
    }();
    return all;
}

Vector3 Roadhouse::pass_plate(int k) { return at(1.5F + .45F * static_cast<float>(k % 6), floor_y + 1.17F, 3.32F); }

float Roadhouse::busy(float hour) {
    const float h = std::fmod(std::fmod(hour, 24.0F) + 24.0F, 24.0F);
    if (h >= 1 && h < 5) return .15F;            // the small hours: a few night drivers
    if (h >= 7 && h < 9.5F) return .6F;          // breakfast
    if (h >= 11.5F && h < 14) return .8F;        // lunch
    if (h >= 17.5F && h < 21) return .85F;       // supper, the brotherhood's evening
    return .35F;
}

float Roadhouse::random(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); }

// In from the car park to the spot in front of the seat (the last point: then they sit).
std::vector<Vector3> Roadhouse::way_in(const RoadhouseSeat& s) const {
    if (s.terrace)
        return {at(17, court_y, -10.5F), at(17, court_y, -9.1F), at(17, floor_y, -7.4F), at(15.2F, floor_y, -7.4F),
                at(15.2F, floor_y, s.seat.z), at(s.seat.x - .9F, floor_y, s.seat.z)};
    std::vector<Vector3> w{at(0, court_y, -9.4F), at(0, floor_y, -7.2F), at(0, floor_y, -6.0F)};
    if (s.bar) {
        for (const auto& p : {at(-2, floor_y, -3.2F), at(-2, floor_y, 2.4F), at(s.seat.x, floor_y, 2.4F), at(s.seat.x, floor_y, 2.95F)}) w.push_back(p);
    } else if (s.long_table) {
        if (s.seat.z < -5.2F) w.push_back(at(s.seat.x, floor_y, -7.0F));
        else for (const auto& p : {at(3, floor_y, -3.4F), at(s.seat.x, floor_y, -3.4F)}) w.push_back(p);
    } else {
        for (const auto& p : {at(-9.9F, floor_y, s.seat.z), at(-10.9F, floor_y, s.seat.z)}) w.push_back(p);
    }
    return w;
}

// From the pass to where a waitress sets the plate down.
std::vector<Vector3> Roadhouse::way_from_pass(const RoadhouseSeat& s) const {
    if (s.terrace) return {at(12, floor_y, 0), at(14.4F, floor_y, 0), at(14.4F, floor_y, s.serve.z), s.serve};
    if (s.long_table) {
        if (s.seat.z < -5.2F) return {at(3, floor_y, 1), at(3, floor_y, -3.4F), at(3.2F, floor_y, -7.0F), s.serve};
        return {at(3, floor_y, 1), at(3, floor_y, -3.4F), s.serve};
    }
    return {at(-3, floor_y, 1.9F), at(-9.6F, floor_y, s.serve.z), s.serve};
}

void Roadhouse::walk(Person& p, std::vector<Vector3> path, float face) {
    p.path = std::move(path);
    p.face = face;
    p.body.motion = p.path.empty() ? RoadhouseMotion::Stand : RoadhouseMotion::Walk;
}

bool Roadhouse::advance(Person& p, float dt) {
    const float pace = p.body.role == RoadhouseRole::Diner ? diner_pace : staff_pace;
    float budget = pace * dt;
    while (!p.path.empty() && budget > 0) {
        const Vector3 to = p.path.front();
        const float dx = to.x - p.body.at.x, dz = to.z - p.body.at.z, d = std::hypot(dx, dz);
        if (d > 1e-3F) p.body.yaw = yaw_to(p.body.at, to);
        if (d <= budget) {
            p.body.at = to;
            budget -= d;
            p.path.erase(p.path.begin());
        } else {
            p.body.at.x += dx / d * budget;
            p.body.at.z += dz / d * budget;
            // (Up the step at the door, or the terrace's, as they reach it.)
            p.body.at.y += (to.y - p.body.at.y) * std::min(1.0F, budget / d);
            budget = 0;
        }
    }
    p.body.speed = p.path.empty() ? 0.0F : pace;
    if (!p.path.empty()) return false;
    p.body.motion = RoadhouseMotion::Stand;
    p.body.yaw = p.face;
    return true;
}

void Roadhouse::start(std::uint32_t seed, float hour) {
    rng_.seed(seed);
    faces_ = seed * 2654435761U;
    people_.clear(); orders_.clear(); ready_.clear();
    taken_.assign(seats().size(), false);
    served_ = 0;
    const auto staff = [&](RoadhouseRole role, Vector3 home, float yaw) {
        Person p;
        p.body.role = role; p.body.at = home; p.body.yaw = yaw; p.home = home; p.face = yaw;
        p.body.seed = ++faces_;
        p.body.motion = role == RoadhouseRole::Cook ? RoadhouseMotion::Work : RoadhouseMotion::Stand;
        p.timer = random(2, 8);
        people_.push_back(std::move(p));
    };
    staff(RoadhouseRole::Bartender, at(-8, floor_y, bar_aisle), 180);
    staff(RoadhouseRole::Bartender, at(-3.5F, floor_y, bar_aisle), 180);
    staff(RoadhouseRole::Cook, at(5.2F, floor_y, 6.3F), 0);
    staff(RoadhouseRole::Cook, at(7.0F, floor_y, 6.3F), 0);
    staff(RoadhouseRole::Waitress, at(2.6F, floor_y, 2.2F), 0);
    staff(RoadhouseRole::Waitress, at(-.6F, floor_y, 2.0F), 0);
    // The diners already in when you arrive: most eating, a few waiting on the kitchen.
    const int already = static_cast<int>(busy(hour) * static_cast<float>(seats().size()) * .8F);
    for (int n = 0; n < already; ++n) {
        std::vector<int> free;
        for (std::size_t k = 0; k < seats().size(); ++k) if (!taken_[k]) free.push_back(static_cast<int>(k));
        if (free.empty()) break;
        const int k = free[std::uniform_int_distribution<std::size_t>(0, free.size() - 1)(rng_)];
        const auto& s = seats()[static_cast<std::size_t>(k)];
        Person p;
        p.body.role = RoadhouseRole::Diner; p.body.seed = ++faces_; p.body.seat = k;
        p.body.at = s.seat; p.body.yaw = s.yaw; p.body.motion = RoadhouseMotion::Sit;
        taken_[static_cast<std::size_t>(k)] = true;
        if (random(0, 1) < .75F) {
            p.step = Step::Eating; p.body.plate = true;
            p.body.eaten = random(0, .8F);
            p.timer = random(60, 200) * (1 - p.body.eaten);
        } else {
            p.step = Step::Waiting;
            orders_.push_back(k);
        }
        people_.push_back(std::move(p));
    }
    next_arrival_ = random(1, 4);
    update(0, hour);
}

void Roadhouse::arrive(float hour) {
    int in = 0;
    for (const auto& p : people_) in += p.body.role == RoadhouseRole::Diner;
    if (static_cast<float>(in) >= busy(hour) * static_cast<float>(seats().size())) return;
    // A seat: the brotherhood's table and the terrace a little more often (the rigs' drivers).
    std::vector<int> free;
    for (std::size_t k = 0; k < seats().size(); ++k) {
        if (taken_[k]) continue;
        const auto& s = seats()[k];
        for (int w = 0; w < (s.long_table || s.terrace ? 2 : 1); ++w) free.push_back(static_cast<int>(k));
    }
    if (free.empty()) return;
    const int k = free[std::uniform_int_distribution<std::size_t>(0, free.size() - 1)(rng_)];
    const auto& s = seats()[static_cast<std::size_t>(k)];
    Person p;
    p.body.role = RoadhouseRole::Diner; p.body.seed = ++faces_; p.body.seat = k;
    p.body.at = s.terrace ? at(17 + random(-1, 1), court_y, -15.5F) : at(random(-1.5F, 1.5F), court_y, -15.5F);
    taken_[static_cast<std::size_t>(k)] = true;
    p.step = Step::Going;
    walk(p, way_in(s), s.yaw);
    people_.push_back(std::move(p));
}

void Roadhouse::update(float dt, float hour) {
    if (dt > 0 && (next_arrival_ -= dt) <= 0) {
        arrive(hour);
        next_arrival_ = random(3, 9) / std::max(.3F, busy(hour));
    }
    const auto diner_at = [&](int seat) -> Person* {
        for (auto& p : people_) if (p.body.role == RoadhouseRole::Diner && p.body.seat == seat) return &p;
        return nullptr;
    };
    for (auto& p : people_) {
        switch (p.body.role) {
            case RoadhouseRole::Diner: {
                const auto& s = seats()[static_cast<std::size_t>(p.body.seat)];
                if (p.step == Step::Going && advance(p, dt)) {
                    // Sit down and order.
                    p.body.at = s.seat; p.body.yaw = s.yaw; p.body.motion = RoadhouseMotion::Sit;
                    p.step = Step::Waiting;
                    orders_.push_back(p.body.seat);
                } else if (p.step == Step::Eating) {
                    p.timer -= dt;
                    p.body.eaten = std::clamp(p.body.eaten + dt / 240.0F, 0.0F, 1.0F);
                    if (p.timer <= 0) {
                        // Up and out the way they came.
                        p.body.plate = false;
                        auto out = way_in(s);
                        std::reverse(out.begin(), out.end());
                        out.push_back(s.terrace ? at(17 + random(-1, 1), court_y, -15.5F) : at(random(-1.5F, 1.5F), court_y, -15.5F));
                        p.body.at = out.front();
                        p.step = Step::Leaving;
                        walk(p, out, 180);
                    }
                } else if (p.step == Step::Leaving && advance(p, dt)) {
                    p.step = Step::Gone;
                }
                break;
            }
            case RoadhouseRole::Cook: {
                if (p.step == Step::Idle) {
                    p.body.motion = RoadhouseMotion::Work;
                    if (!orders_.empty()) {
                        const auto n = std::min<std::size_t>(3, orders_.size());
                        p.batch.assign(orders_.begin(), orders_.begin() + static_cast<std::ptrdiff_t>(n));
                        orders_.erase(orders_.begin(), orders_.begin() + static_cast<std::ptrdiff_t>(n));
                        p.step = Step::Fetch;   // to the fridge first
                        walk(p, {at(p.home.x, floor_y, 5.4F), at(11.4F, floor_y, 5.6F)}, 0);
                    }
                } else if (p.step == Step::Fetch && advance(p, dt)) {
                    p.step = Step::Going;
                    walk(p, {at(p.home.x, floor_y, 5.4F), p.home}, 0);
                } else if (p.step == Step::Going && advance(p, dt)) {
                    p.step = Step::Cooking;
                    p.body.motion = RoadhouseMotion::Work;
                    p.timer = random(14, 24);
                } else if (p.step == Step::Cooking && (p.timer -= dt) <= 0) {
                    p.step = Step::Deliver;
                    p.body.carrying = true;
                    walk(p, {at(p.home.x, floor_y, 5.0F), pass_kitchen}, 180);
                } else if (p.step == Step::Deliver && advance(p, dt)) {
                    ready_.insert(ready_.end(), p.batch.begin(), p.batch.end());
                    p.batch.clear();
                    p.body.carrying = false;
                    p.step = Step::Back;
                    walk(p, {at(p.home.x, floor_y, 5.0F), p.home}, 0);
                } else if (p.step == Step::Back && advance(p, dt)) {
                    p.step = Step::Idle;
                }
                break;
            }
            case RoadhouseRole::Waitress:
            case RoadhouseRole::Bartender: {
                const bool bar = p.body.role == RoadhouseRole::Bartender;
                if (p.step == Step::Idle) {
                    // Take the oldest plate on the pass that is theirs to carry.
                    const auto mine = std::find_if(ready_.begin(), ready_.end(), [&](int seat) {
                        return seats()[static_cast<std::size_t>(seat)].bar == bar;
                    });
                    if (mine != ready_.end()) {
                        p.order = *mine;
                        ready_.erase(mine);
                        p.step = Step::Fetch;
                        if (bar) walk(p, {at(p.body.at.x, floor_y, bar_aisle), at(.2F, floor_y, bar_aisle), bar_pass}, 90);
                        else walk(p, {pass_front}, 0);
                    } else if (bar && (p.timer -= dt) <= 0) {
                        // Along the bar: wiping down, pouring, a word with a regular.
                        p.timer = random(5, 14);
                        walk(p, {at(random(-10.4F, -1.6F), floor_y, bar_aisle)}, random(0, 1) < .8F ? 180.0F : 0.0F);
                        p.step = Step::Back;
                    }
                } else if (p.step == Step::Fetch && advance(p, dt)) {
                    p.body.carrying = true;
                    const auto& s = seats()[static_cast<std::size_t>(p.order)];
                    p.step = Step::Deliver;
                    if (bar) walk(p, {at(.2F, floor_y, bar_aisle), s.serve}, 180);
                    else walk(p, way_from_pass(s), yaw_to(s.serve, s.plate));
                    p.timer = 1.2F;
                } else if (p.step == Step::Deliver && advance(p, dt) && (p.timer -= dt) <= 0) {
                    // Set it down: the diner starts.
                    p.body.carrying = false;
                    if (Person* d = diner_at(p.order); d && d->step == Step::Waiting) {
                        d->step = Step::Eating;
                        d->body.plate = true;
                        d->body.eaten = 0;
                        d->timer = random(150, 330);
                    }
                    const auto& s = seats()[static_cast<std::size_t>(p.order)];
                    p.order = -1;
                    p.step = Step::Back;
                    if (bar) walk(p, {p.home}, 180);
                    else {
                        auto back = way_from_pass(s);
                        std::reverse(back.begin(), back.end());
                        back.push_back(p.home);
                        walk(p, back, 0);
                    }
                } else if (p.step == Step::Back && advance(p, dt)) {
                    p.step = Step::Idle;
                }
                break;
            }
        }
    }
    // The diners who have gone: their seats free again.
    for (const auto& p : people_)
        if (p.body.role == RoadhouseRole::Diner && p.step == Step::Gone) {
            taken_[static_cast<std::size_t>(p.body.seat)] = false;
            ++served_;
        }
    std::erase_if(people_, [](const Person& p) { return p.body.role == RoadhouseRole::Diner && p.step == Step::Gone; });
    view_.clear();
    for (const auto& p : people_) view_.push_back(p.body);
}

} // namespace outland::game::life
