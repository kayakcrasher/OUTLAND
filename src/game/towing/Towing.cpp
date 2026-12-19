#include "outland/game/towing/Towing.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/BoatRamps.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <raymath.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <sstream>

namespace outland::game::towing {
namespace {
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
Vector3 heading(float yaw) { return {std::sin(yaw * DEG2RAD), 0, std::cos(yaw * DEG2RAD)}; }
// The trailer's line, back to front (unit, flat).
Vector3 line(const Trailer& t) {
    Vector3 d{t.coupler.x - t.axles.x, 0, t.coupler.z - t.axles.z};
    const float n = Vector3Length(d);
    return n > 1e-4F ? Vector3Scale(d, 1 / n) : Vector3{0, 0, 1};
}
// A boat sits this far over her keel (the hull is drawn body_offset under her position, its
// keel as deep again under its waterline).
float boat_lift(const vehicles::VehicleDefinition& d) { return -2 * d.body_offset; }
}

bool can_tow(std::string_view definition) {
    static constexpr std::array<std::string_view, 6> towing{"truck", "flatbed", "van", "wagon", "sxs", "sedan"};
    return std::find(towing.begin(), towing.end(), definition) != towing.end();
}

bool fits(bool boat, float length, float width) {
    return width <= widest && length > 0 && length <= (boat ? longest_boat : longest_car);
}

Pose pose(const Trailer& t) {
    const Vector3 d = line(t);
    Pose p;
    // The model's origin, on the ground under the deck's middle: `-axles` ahead of the tandem.
    const float ground_front = t.coupler.y - ball_height;
    const float rise = (ground_front - t.axles.y) / coupler_to_axles;   // per metre along
    p.centre = Vector3Add(t.axles, Vector3Scale(d, -axles));
    p.centre.y = t.axles.y + rise * -axles;
    p.yaw = std::atan2(d.x, d.z) * RAD2DEG;
    p.pitch = std::atan(rise) * RAD2DEG;
    return p;
}

void trail(Trailer& t, Vector3 ball_point, Vector3 forward) {
    t.coupler = ball_point;
    Vector3 d{t.coupler.x - t.axles.x, 0, t.coupler.z - t.axles.z};
    const float n = Vector3Length(d);
    if (n < 1e-3F || n > coupler_to_axles + 4) {
        d = forward;   // (new, or torn away: lined up behind afresh)
    } else {
        d = Vector3Scale(d, 1 / n);
        const float fold = std::atan2(forward.x * d.z - forward.z * d.x, forward.x * d.x + forward.z * d.z);
        constexpr float limit = max_fold * DEG2RAD;
        if (std::abs(fold) > limit) {
            const float a = std::copysign(limit, fold), c = std::cos(a), s = std::sin(a);
            d = {forward.x * c - forward.z * s, 0, forward.x * s + forward.z * c};
        }
    }
    const float y = t.axles.y;
    t.axles = {t.coupler.x - d.x * coupler_to_axles, y, t.coupler.z - d.z * coupler_to_axles};
}

void cargo_place(const Trailer& t, bool boat, float lift, Vector3& at, float& yaw, float& pitch) {
    const auto p = pose(t);
    const Vector3 d = line(t);
    const float along = boat ? boat_middle : car_middle;
    const float rise = std::tan(p.pitch * DEG2RAD);
    at = Vector3Add(p.centre, Vector3Scale(d, along));
    at.y = p.centre.y + rise * along + (boat ? bunks + lift : deck);
    yaw = p.yaw;
    pitch = p.pitch;
}

Vector3 behind(const Trailer& t, float distance) {
    const auto p = pose(t);
    return Vector3Add(p.centre, Vector3Scale(line(t), deck_back - distance));
}

std::string serialise(const Trailer& t, std::string_view cargo_definition, Vector3 cargo_at) {
    char text[200];
    std::snprintf(text, sizeof text, "trailer %.2f %.2f %.2f %.2f %.2f %.2f", t.coupler.x, t.coupler.y, t.coupler.z, t.axles.x, t.axles.y, t.axles.z);
    std::string out = text;
    if (!cargo_definition.empty()) {
        std::snprintf(text, sizeof text, " %.*s %.2f %.2f %.2f", static_cast<int>(cargo_definition.size()), cargo_definition.data(),
                      cargo_at.x, cargo_at.y, cargo_at.z);
        out += text;
    }
    return out;
}

bool parse(std::string_view text, Trailer& out, std::string& cargo_definition, Vector3& cargo_at) {
    std::istringstream in{std::string(text)};
    std::string word;
    Trailer t;
    if (!(in >> word) || word != "trailer" ||
        !(in >> t.coupler.x >> t.coupler.y >> t.coupler.z >> t.axles.x >> t.axles.y >> t.axles.z)) return false;
    for (const float v : {t.coupler.x, t.coupler.y, t.coupler.z, t.axles.x, t.axles.y, t.axles.z})
        if (!std::isfinite(v) || std::abs(v) > 100000) return false;
    if (flat(t.coupler, t.axles) > coupler_to_axles + 1 || flat(t.coupler, t.axles) < coupler_to_axles - 1) return false;
    std::string definition;
    Vector3 at{};
    if (in >> definition) {
        if (!(in >> at.x >> at.y >> at.z) || !std::isfinite(at.x) || !std::isfinite(at.y) || !std::isfinite(at.z) || definition.size() > 40)
            return false;
        for (const char c : definition)
            if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_')) return false;
    }
    if (in >> word) return false;
    out = t;
    cargo_definition = definition;
    cargo_at = at;
    return true;
}

bool Towing::add(const Trailer& t) {
    if (trailers_.size() >= max_trailers) return false;
    trailers_.push_back(t);
    return true;
}

void Towing::follow(world::VerdaRegion& region, vehicles::VehicleSystem& cars) {
    const auto* driven = cars.driver();
    for (auto& t : trailers_) {
        if (!t.tow.empty()) {
            const auto* a = cars.asset(region, t.tow);
            const auto* d = a ? cars.definition(*a) : nullptr;
            if (!a || !d || a->vehicle.destroyed) t.tow.clear();   // (its tow wrecked or gone: left on its jack)
            else {
                const Vector3 forward = heading(a->rotation_y);
                Vector3 ball_point = Vector3Add(a->position, Vector3Scale(forward, ball(d->length * d->world_scale())));
                ball_point.y = std::clamp(cars.ground(ball_point, a->position.y + 1.5F), a->position.y - 1.0F, a->position.y + 1.0F) + ball_height;
                trail(t, ball_point, forward);
                const float ground = cars.ground(t.axles, a->position.y + 1.5F);
                t.axles.y = std::clamp(ground, t.coupler.y - ball_height - 2.0F, t.coupler.y - ball_height + 2.0F);
            }
        }
        if (t.cargo.empty()) continue;
        auto* c = cars.asset(region, t.cargo);
        const auto* cd = c ? cars.definition(*c) : nullptr;
        // Driven off (the player took the wheel) or gone: no longer aboard.
        if (!c || !cd || (driven && driven->id == t.cargo)) {
            if (c) c->collision = true;
            cars.release(t.cargo);
            t.cargo.clear();
            continue;
        }
        Vector3 at{};
        float yaw = 0, pitch = 0;
        cargo_place(t, t.boat, cd->boat() ? boat_lift(*cd) : 0.0F, at, yaw, pitch);
        cars.carry(region, t.cargo, at, yaw, pitch);
    }
}

int Towing::hitched_to(std::string_view vehicle) const {
    for (std::size_t i = 0; i < trailers_.size(); ++i) if (!vehicle.empty() && trailers_[i].tow == vehicle) return static_cast<int>(i);
    return -1;
}

int Towing::carrying(std::string_view vehicle) const {
    for (std::size_t i = 0; i < trailers_.size(); ++i) if (!vehicle.empty() && trailers_[i].cargo == vehicle) return static_cast<int>(i);
    return -1;
}

int Towing::hitchable(const world::VerdaRegion& region, const vehicles::VehicleSystem& cars, std::string_view vehicle, std::string* why) const {
    const auto* a = cars.asset(region, vehicle);
    const auto* d = a ? cars.definition(*a) : nullptr;
    if (!a || !d || !can_tow(d->id) || hitched_to(vehicle) >= 0) return -1;
    const Vector3 forward = heading(a->rotation_y);
    const Vector3 ball_point = Vector3Add(a->position, Vector3Scale(forward, ball(d->length * d->world_scale())));
    int best = -1;
    float nearest = 1e9F;
    for (std::size_t i = 0; i < trailers_.size(); ++i) {
        const auto& t = trailers_[i];
        if (!t.tow.empty()) continue;
        const float gap = flat(ball_point, t.coupler);
        if (gap > 8 || gap >= nearest) continue;
        const Vector3 along = line(t);
        const float angle = std::acos(std::clamp(forward.x * along.x + forward.z * along.z, -1.0F, 1.0F)) * RAD2DEG;
        if (gap > hitch_reach) { if (why) *why = "Back up to the trailer's coupler to hitch it"; continue; }
        if (angle > hitch_angle) { if (why) *why = "Line up with the trailer to hitch it"; continue; }
        nearest = gap;
        best = static_cast<int>(i);
    }
    return best;
}

std::string Towing::drop_or_hitch(const world::VerdaRegion& region, const vehicles::VehicleSystem& cars, std::string_view vehicle) {
    if (const int i = hitched_to(vehicle); i >= 0) {
        trailers_[static_cast<std::size_t>(i)].tow.clear();
        return "Trailer dropped - back up to its coupler and press HITCH to take it again";
    }
    std::string why;
    const int i = hitchable(region, cars, vehicle, &why);
    if (i < 0) return why;
    trailers_[static_cast<std::size_t>(i)].tow = std::string(vehicle);
    return "Trailer hitched";
}

int Towing::loadable(const world::VerdaRegion& region, const vehicles::VehicleSystem& cars, std::string_view vehicle) const {
    const auto* a = cars.asset(region, vehicle);
    const auto* d = a ? cars.definition(*a) : nullptr;
    if (!a || !d || d->boat() || carrying(vehicle) >= 0 || hitched_to(vehicle) >= 0) return -1;
    if (!fits(false, d->length * d->world_scale(), d->width * d->world_scale())) return -1;
    const Vector3 forward = heading(a->rotation_y);
    const Vector3 front = Vector3Add(a->position, Vector3Scale(forward, d->length * d->world_scale() * .5F));
    for (std::size_t i = 0; i < trailers_.size(); ++i) {
        const auto& t = trailers_[i];
        if (!t.cargo.empty()) continue;
        const Vector3 back = behind(t, 0);
        const Vector3 along = line(t);
        // Behind the trailer, facing up onto it.
        if (flat(front, back) < load_reach && forward.x * along.x + forward.z * along.z > std::cos(40 * DEG2RAD)) return static_cast<int>(i);
    }
    return -1;
}

std::string Towing::load(world::VerdaRegion& region, vehicles::VehicleSystem& cars, int i, std::string_view vehicle) {
    if (i < 0 || static_cast<std::size_t>(i) >= trailers_.size()) return "No trailer there";
    auto& t = trailers_[static_cast<std::size_t>(i)];
    auto* a = cars.asset(region, vehicle);
    const auto* d = a ? cars.definition(*a) : nullptr;
    if (!a || !d) return "Nothing to load";
    if (!t.cargo.empty()) return "The trailer's already loaded";
    if (!fits(d->boat(), d->length * d->world_scale(), d->width * d->world_scale()))
        return d->boat() ? "She's too big for the trailer - keep her in a slip at a Boatejo" : "Too big for the trailer";
    t.cargo = std::string(vehicle);
    t.boat = d->boat();
    Vector3 at{};
    float yaw = 0, pitch = 0;
    cargo_place(t, t.boat, t.boat ? boat_lift(*d) : 0.0F, at, yaw, pitch);
    cars.carry(region, t.cargo, at, yaw, pitch);
    return t.boat ? "Winched up onto the trailer" : "Driven up onto the trailer and strapped down";
}

bool Towing::unload(world::VerdaRegion& region, vehicles::VehicleSystem& cars, int i) {
    if (i < 0 || static_cast<std::size_t>(i) >= trailers_.size()) return false;
    auto& t = trailers_[static_cast<std::size_t>(i)];
    auto* a = t.cargo.empty() ? nullptr : cars.asset(region, t.cargo);
    const auto* d = a ? cars.definition(*a) : nullptr;
    if (!a || !d || d->boat()) return false;
    const float yaw = pose(t).yaw;
    const Vector3 at = behind(t, d->length * d->world_scale() * .5F + 1.2F);
    if (!cars.fits(region, at, yaw, d->id)) return false;
    cars.release(t.cargo);
    a->collision = true;
    cars.place(region, t.cargo, at, yaw);
    t.cargo.clear();
    return true;
}

bool Towing::launch(world::VerdaRegion& region, vehicles::VehicleSystem& cars, int i, const world::boat_ramps::Ramp& ramp) {
    if (i < 0 || static_cast<std::size_t>(i) >= trailers_.size()) return false;
    auto& t = trailers_[static_cast<std::size_t>(i)];
    auto* a = t.cargo.empty() || !t.boat ? nullptr : cars.asset(region, t.cargo);
    const auto* d = a ? cars.definition(*a) : nullptr;
    if (!a || !d || !d->boat() || !ramp.on(pose(t).centre, 2)) return false;
    const float length = d->length * d->world_scale();
    // Off the foot, her bow up the slipway; a little further out if something is there.
    for (const float extra : {0.0F, 3.0F, 6.0F}) {
        auto at = ramp.launch(length + extra * 2);
        const float yaw = ramp.launch_yaw();
        if (!cars.fits(region, at, yaw, d->id)) continue;
        cars.release(t.cargo);
        a->collision = true;
        cars.place(region, t.cargo, at, yaw);
        t.cargo.clear();
        t.boat = false;
        return true;
    }
    return false;
}

int Towing::on_ramp(const world::boat_ramps::Ramp& ramp) const {
    for (std::size_t i = 0; i < trailers_.size(); ++i)
        if (trailers_[i].cargo.empty() && ramp.on(pose(trailers_[i]).centre, 2)) return static_cast<int>(i);
    return -1;
}

int Towing::nearest(Vector3 p, float radius) const {
    int best = -1;
    float d = radius;
    for (std::size_t i = 0; i < trailers_.size(); ++i)
        if (const float e = flat(pose(trailers_[i]).centre, p); e < d) { d = e; best = static_cast<int>(i); }
    return best;
}

} // namespace outland::game::towing
