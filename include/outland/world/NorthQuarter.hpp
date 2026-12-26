#pragma once
// Norda Kvartalo: Verda City's north side, built like a Chicago neighbourhood on downtown's grid
// (the world kit's north_quarter()). Two rows of 68 m blocks north of downtown - the avenues carry
// on north to two new east-west streets that cross the highway at grade - each block split by an
// alley down its middle, greystone three-flats and brick walk-ups fronting the streets, corner
// taverns, murals on the end walls. Over the second row's alley runs La Levita, the elevated
// railway: a steel deck on bents, three stations, and two trains running between its ends.
#include "raylib.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace outland::world::north {
inline constexpr std::array<float, 2> rows{-210, -294};      // the blocks' centres (z)
inline constexpr std::array<float, 2> streets{-252, -336};   // the new east-west streets (z)
inline constexpr std::array<float, 4> avenues{-171, -87, 87, 171};
inline constexpr float north_edge = 344;    // the level ground reaches z = -north_edge
inline constexpr float alley_half = 3;      // each block's alley, along x down its middle
inline constexpr float front = 30;          // the buildings' fronts: this far from a block's centre

// La Levita, the elevated railway: a loop round the whole city. Up the west suburbs' middle
// street at x = -330 on bents either side of it, round onto Norda Kvartalo's second-row alley and
// east along it over the avenues and the highway, round again and down the east suburbs' middle
// street at x = 330, round below the suburbs and west along the city's south side over the
// highway, and round up the west street again. The line runs on its centre line, its two tracks
// either side of it; where it crosses open country (the city's corners) the ground is levelled
// under it.
inline constexpr float l_z = rows[1];
inline constexpr float l_deck = 6.8F;       // the deck's top above the street; the rails on it
inline constexpr float l_rail = .16F;
inline constexpr float l_platform = 7.9F;
inline constexpr std::array<float, 2> l_tracks{-1.8F, 1.8F};   // the tracks either side of the centre line (+: to its left)
inline constexpr float l_piece = 20;        // a straight deck piece's length (round a curve, 4.4 m)
inline constexpr float suburb_street = 330; // the suburb streets the line runs down (x = -330, 330)
inline constexpr float l_south = 300;       // the south side's straight (z)
inline constexpr float car_length = 14.7F, car_gap = .6F;

// The line's pieces, round the loop (it ends where it starts): straights and quarter circles
// (centre, radius).
struct Piece { bool arc; Vector2 a, b, centre; float radius; };
inline constexpr std::array<Piece, 8> pieces{{
    {false, {-330, 256}, {-330, -250}, {}, 0},
    {true, {-330, -250}, {-286, -294}, {-286, -250}, 44},
    {false, {-286, -294}, {286, -294}, {}, 0},
    {true, {286, -294}, {330, -250}, {286, -250}, 44},
    {false, {330, -250}, {330, 256}, {}, 0},
    {true, {330, 256}, {286, 300}, {286, 256}, 44},
    {false, {286, 300}, {-286, 300}, {}, 0},
    {true, {-286, 300}, {-330, 256}, {-286, 256}, 44},
}};
struct Station { const char* name; Vector2 at; };
// Nine stations: Okcidenta Parko by the west suburbs' park, Norda Kvartalo's three, Orienta Verda,
// and four on the southern half (each between two cross streets, clear of the highway).
inline constexpr std::array<Station, 9> stations{{{"Okcidenta Parko", {-330, -42}}, {"Okcidento", {-130, -294}}, {"Centro", {45, -294}},
                                                 {"Oriento", {130, -294}}, {"Orienta Verda", {330, -136}}, {"Sudorienta", {330, 126}},
                                                 {"Suda Oriento", {150, 300}}, {"Suda Okcidento", {-150, 300}}, {"Sudokcidenta", {-330, 126}}}};
inline constexpr float station_half = 20, train_half = car_length + car_gap * .5F;

namespace detail {
inline float piece_length(const Piece& p) {
    if (!p.arc) return std::hypot(p.b.x - p.a.x, p.b.y - p.a.y);
    const float a0 = std::atan2(p.a.y - p.centre.y, p.a.x - p.centre.x), a1 = std::atan2(p.b.y - p.centre.y, p.b.x - p.centre.x);
    return std::abs(std::remainder(a1 - a0, 6.2831853F)) * p.radius;
}
// The point `d` metres into a piece and the way the line runs there.
inline Vector2 piece_at(const Piece& p, float d, Vector2& heading) {
    const float l = piece_length(p);
    if (!p.arc) {
        heading = {(p.b.x - p.a.x) / l, (p.b.y - p.a.y) / l};
        return {p.a.x + heading.x * d, p.a.y + heading.y * d};
    }
    const float a0 = std::atan2(p.a.y - p.centre.y, p.a.x - p.centre.x), a1 = std::atan2(p.b.y - p.centre.y, p.b.x - p.centre.x);
    const float turn = std::remainder(a1 - a0, 6.2831853F), a = a0 + turn * std::clamp(d / l, 0.0F, 1.0F);
    const float sense = turn > 0 ? 1.0F : -1.0F;
    heading = {-std::sin(a) * sense, std::cos(a) * sense};
    return {p.centre.x + std::cos(a) * p.radius, p.centre.y + std::sin(a) * p.radius};
}
}
// The line's length, and the point `s` metres along it from its west end (with the way it runs).
inline float length() {
    static const float total = [] {
        float t = 0;
        for (const auto& p : pieces) t += detail::piece_length(p);
        return t;
    }();
    return total;
}
// (s wraps round the loop.)
inline float wrap(float s) {
    const float l = length();
    s = std::fmod(s, l);
    return s < 0 ? s + l : s;
}
inline Vector2 at(float s, Vector2* heading = nullptr) {
    Vector2 h{};
    s = wrap(s);
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        const float l = detail::piece_length(pieces[i]);
        if (s <= l || i + 1 == pieces.size()) {
            const Vector2 p = detail::piece_at(pieces[i], std::min(s, l), h);
            if (heading) *heading = h;
            return p;
        }
        s -= l;
    }
    return {};
}
// How far along the line its nearest point to (x, z) is, and how far off it (x, z) lies.
inline float along(float x, float z, float* off = nullptr) {
    float best = 1e9F, best_s = 0, base = 0;
    for (const auto& p : pieces) {
        const float l = detail::piece_length(p);
        float d, s;
        if (!p.arc) {
            const float dx = p.b.x - p.a.x, dz = p.b.y - p.a.y;
            const float t = std::clamp(((x - p.a.x) * dx + (z - p.a.y) * dz) / (l * l), 0.0F, 1.0F);
            d = std::hypot(x - p.a.x - dx * t, z - p.a.y - dz * t);
            s = t * l;
        } else {
            const float a0 = std::atan2(p.a.y - p.centre.y, p.a.x - p.centre.x), a1 = std::atan2(p.b.y - p.centre.y, p.b.x - p.centre.x);
            const float turn = std::remainder(a1 - a0, 6.2831853F);
            float t = std::remainder(std::atan2(z - p.centre.y, x - p.centre.x) - a0, 6.2831853F) / turn;
            t = std::clamp(t, 0.0F, 1.0F);
            Vector2 h{};
            const Vector2 q = detail::piece_at(p, t * l, h);
            d = std::hypot(x - q.x, z - q.y);
            s = t * l;
        }
        if (d < best) {best = d; best_s = base + s;}
        base += l;
    }
    if (off) *off = best;
    return best_s;
}
// How far (x, z) is from the line (the ground under it is levelled within reach of it).
inline float distance(float x, float z) {
    float d = 0;
    along(x, z, &d);
    return d;
}
// How far (x, z) is outside the levelled strip under the line where it crosses open country (the
// city's corners: north of the suburbs, and the south side below the suburbs and downtown). Past
// those two boxes the distance keeps growing by how far outside the box (x, z) is, so the strip's
// levelling fades out across the box's edge: it used to stop dead there (1e9 outside), and where
// the line runs near an edge the land had a cliff along it - 1.4 to 3.8 m high at the south box's
// z = 360, an invisible wall to a car (BUG-057).
inline float corridor_outside(float x, float z) {
    const float ax = std::abs(x);
    // How far outside each box (0 inside).
    const float north = std::hypot(std::max({ax - 400, 150 - ax, 0.0F}), std::max({z - (-150), -360 - z, 0.0F}));
    const float south = std::hypot(std::max(ax - 400, 0.0F), std::max({z - 360, 170 - z, 0.0F}));
    return std::max(distance(x, z) - 14, 0.0F) + std::min(north, south);
}
inline float station_s(std::size_t i) { return along(stations[i].at.x, stations[i].at.y); }
// A point beside the line: `s` along it, `lateral` to the left of the way it runs.
inline Vector2 beside(float s, float lateral) {
    Vector2 h{};
    const Vector2 p = at(s, &h);
    return {p.x - h.y * lateral, p.y + h.x * lateral};
}

// The trains: four, round and round the loop, stopping at every station - braking into each and
// pulling away (cruise m/s, accel m/s^2), standing `dwell` s at each. Two go round one way on one
// track, half a round apart; two the other way on the other.
inline constexpr float cruise = 14, accel = 1.1F, dwell = 14;
inline constexpr int train_count = 4;
// The stations' places round the loop, in order.
inline const std::vector<float>& stops() {
    static const std::vector<float> list = [] {
        std::vector<float> s;
        for (std::size_t i = 0; i < stations.size(); ++i) s.push_back(station_s(i));
        std::sort(s.begin(), s.end());
        return s;
    }();
    return list;
}

// Time to run `d` metres from a stand to a stand.
inline float leg_time(float d) {
    const float ramp = cruise * cruise / accel;   // distance spent speeding up and slowing down
    return d >= ramp ? d / cruise + cruise / accel : 2 * std::sqrt(d / accel);
}
// Distance covered `t` s into a run of `d` metres.
inline float leg_distance(float d, float t) {
    const float total = leg_time(d);
    t = std::clamp(t, 0.0F, total);
    const float top = std::min(cruise, std::sqrt(d * accel)), ramp_t = top / accel;
    if (t < ramp_t) return .5F * accel * t * t;
    if (t > total - ramp_t) {const float r = total - t; return d - .5F * accel * r * r;}
    return .5F * accel * ramp_t * ramp_t + (t - ramp_t) * top;
}
// The run from stop i to the next round the loop (forward).
inline float leg(std::size_t i) {
    const auto& st = stops();
    return wrap(st[(i + 1) % st.size()] - st[i]);
}
inline float round_time() {
    float total = 0;
    for (std::size_t i = 0; i < stops().size(); ++i) total += dwell + leg_time(leg(i));
    return total;
}
struct Train { float s; float speed; bool standing; int track; };
// Train k (0..3) at `seconds` (any clock): how far round the loop its middle is (0..length), its
// speed (+ the way the line runs) and whether it stands at a station. 0 and 1 run forward on track
// 0, 2 and 3 backward on track 1; the second of each pair half a round behind the first.
inline Train train(int k, double seconds) {
    const auto& st = stops();
    const std::size_t n = st.size();
    const bool back = k >= 2;
    const int track = back ? 1 : 0;
    const double round = round_time();
    double t = std::fmod(seconds + ((k & 1) ? round * .5 : 0) + (back ? round * .25 : 0), round);
    if (t < 0) t += round;
    for (std::size_t j = 0; j < n; ++j) {
        // Forward: stop j to stop j+1. Backward: stop n-1-j to the one before it.
        const std::size_t from_i = back ? (n - 1 - j) : j;
        const std::size_t leg_i = back ? (from_i + n - 1) % n : j;
        const float from = st[from_i], d = leg(leg_i), dir = back ? -1.0F : 1.0F;
        if (t < dwell) return {from, 0, true, track};
        t -= dwell;
        const float run = leg_time(d);
        if (t < run) {
            const float s = leg_distance(d, static_cast<float>(t));
            const float ahead = leg_distance(d, static_cast<float>(t) + .05F);
            return {wrap(from + dir * s), dir * (ahead - s) / .05F, false, track};
        }
        t -= run;
    }
    return {st[0], 0, true, track};
}
// Where a car of a train stands: its middle on the rails (x, z; y the rails' top above the street)
// and its yaw (degrees, the model's +Z along the line). car 0 is the one behind (the way the line
// runs).
struct Car { Vector3 at; float yaw; };
inline Car car(const Train& t, int which) {
    const float s = wrap(t.s + (which ? 1.0F : -1.0F) * (car_length + car_gap) * .5F);
    Vector2 h{};
    at(s, &h);
    const Vector2 p = beside(s, l_tracks[static_cast<std::size_t>(t.track)]);
    return {{p.x, l_deck + l_rail, p.y}, std::atan2(h.x, h.y) * 180 / 3.14159265F};
}
}  // namespace outland::world::north
