#include "outland/game/transit/Levita.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::transit::levita {
namespace north = world::north;
namespace {
// Signed distance from a to b round the loop, the short way.
float gap(float a, float b) {
    const float l = north::length();
    float d = std::fmod(b - a, l);
    if (d > l * .5F) d -= l;
    if (d < -l * .5F) d += l;
    return d;
}
// How far left of the way the line runs (x, z) lies, at `s`.
float lateral(float s, float x, float z) {
    Vector2 h{};
    const Vector2 p = north::at(s, &h);
    return -(x - p.x) * h.y + (z - p.y) * h.x;
}
constexpr float platform_inner = 3.9F, platform_outer = 6.9F;   // across from the line (l_station.glb)
constexpr float step_off = 4.4F;    // clear of the platform edge, the benches and the canopy posts
constexpr float car_floor = 1.0F;   // above the rails (l_car.glb)
constexpr float reach = 13.5F;      // the places along a two-car train, from its middle
}

int station_at(float s) {
    for (std::size_t i = 0; i < north::stations.size(); ++i)
        if (std::abs(gap(north::station_s(i), s)) < 1) return static_cast<int>(i);
    return -1;
}

Platform platform_at(Vector3 feet, float street) {
    const float up = feet.y - street;
    if (up < north::l_platform - .6F || up > north::l_platform + 1.0F) return {};
    float off = 0;
    const float s = north::along(feet.x, feet.z, &off);
    if (off < platform_inner - .3F || off > platform_outer + .3F) return {};
    for (std::size_t i = 0; i < north::stations.size(); ++i)
        if (std::abs(gap(north::station_s(i), s)) < north::station_half)
            return {static_cast<int>(i), lateral(s, feet.x, feet.z) < 0 ? 0 : 1};
    return {};
}

int train_standing(int station, int track, double seconds) {
    if (station < 0) return -1;
    const float s = north::station_s(static_cast<std::size_t>(station));
    for (int k = 0; k < north::train_count; ++k) {
        const auto t = north::train(k, seconds);
        if (t.standing && t.track == track && std::abs(gap(t.s, s)) < 1) return k;
    }
    return -1;
}

double last_called(int station, int track, double seconds, double step, double limit) {
    if (!(step > 0)) step = 2;
    double at = std::floor(seconds / step) * step;
    const double earliest = at - limit;
    while (at > earliest && train_standing(station, track, at) < 0) at -= step;
    return at;
}

float next_train_in(int station, int track, double seconds) {
    if (station < 0) return 1e9F;
    const double round = north::round_time();
    for (double dt = 0; dt < round; dt += 1)
        if (train_standing(station, track, seconds + dt) >= 0) return static_cast<float>(dt);
    return 1e9F;
}

int standing_at(int train, double seconds) {
    const auto t = north::train(train, seconds);
    return t.standing ? station_at(t.s) : -1;
}

int next_stop(int train, double seconds) {
    const auto t = north::train(train, seconds);
    if (t.standing) {
        // Standing: the one after this.
        const auto& stops = north::stops();
        const int n = static_cast<int>(stops.size());
        int here = 0;
        for (int i = 0; i < n; ++i) if (std::abs(gap(stops[static_cast<std::size_t>(i)], t.s)) < 1) here = i;
        return station_at(stops[static_cast<std::size_t>((here + (forward(train) ? 1 : n - 1)) % n)]);
    }
    // Running: the first stop ahead the way it goes.
    float best = 1e9F;
    int next = -1;
    for (std::size_t i = 0; i < north::stations.size(); ++i) {
        float d = north::wrap((forward(train) ? 1.0F : -1.0F) * (north::station_s(i) - t.s));
        if (d < 1e-4F) d += north::length();   // (just leaving one: the next)
        if (d < best) {best = d; next = static_cast<int>(i);}
    }
    return next;
}

Place place(int train, float offset, double seconds, float street) {
    const auto t = north::train(std::max(0, train), seconds);
    const float s = north::wrap(t.s + offset);
    Vector2 h{};
    north::at(s, &h);
    const Vector2 p = north::beside(s, north::l_tracks[static_cast<std::size_t>(t.track)]);
    float yaw = std::atan2(h.x, h.y);
    if (!forward(train)) yaw += 3.14159265F;
    return {{p.x, street + north::l_deck + north::l_rail + car_floor, p.y}, yaw};
}

Vector3 platform_point(int train, float offset, double seconds, float street) {
    const auto t = north::train(std::max(0, train), seconds);
    float s = north::wrap(t.s + offset);
    if (const int station = station_at(t.s); station >= 0) {
        const float centre = north::station_s(static_cast<std::size_t>(station));
        s = north::wrap(centre + std::clamp(gap(centre, s), -north::station_half + 1.5F, north::station_half - 1.5F));
    }
    const float side = t.track == 0 ? -1.0F : 1.0F;
    const Vector2 p = north::beside(s, side * step_off);
    return {p.x, street + north::l_platform, p.y};
}

bool Ride::board(Vector3 feet, double seconds, float street) {
    const auto platform = platform_at(feet, street);
    const int k = train_standing(platform.station, platform.track, seconds);
    if (k < 0) return false;
    const auto t = north::train(k, seconds);
    const float s = north::along(feet.x, feet.z);
    train_ = k;
    offset_ = std::clamp(gap(t.s, s), -reach, reach);
    if (std::abs(offset_) < .8F) offset_ = offset_ < 0 ? -.8F : .8F;   // (not in the gangway)
    return true;
}

bool Ride::alight(double seconds, float street, Vector3& feet) {
    if (train_ < 0 || standing_at(train_, seconds) < 0) return false;
    feet = platform_point(train_, offset_, seconds, street);
    train_ = -1;
    return true;
}

std::string Ride::status(double seconds) const {
    if (train_ < 0) return {};
    const std::string head = std::string("LA LEVITA  ·  ") + heading(train_) + "  ·  ";
    if (const int here = standing_at(train_, seconds); here >= 0)
        return head + "at " + north::stations[static_cast<std::size_t>(here)].name + "  ·  USE to get off here";
    const int next = next_stop(train_, seconds);
    return head + "next: " + (next >= 0 ? north::stations[static_cast<std::size_t>(next)].name : "?") + "  ·  USE at a station to get off";
}

}  // namespace outland::game::transit::levita
