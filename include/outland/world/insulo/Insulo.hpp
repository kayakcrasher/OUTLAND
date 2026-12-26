#pragma once
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/coast/Coast.hpp"
#include "outland/world/coast/Builder.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <raylib.h>

// Marŝtono (docs/coast.md): the town on the islet off the south-west bay
// (coast::town_islet), its own harbour and lighthouse, and the high bridge that carries its road out
// from La Ringo. One road: a T-junction on the ring, straight out across the island to the cliff, over
// the bridge 45 m above the water - by Verdan law a bridge over open water leaves room for the largest
// ship beneath it - and on down the islet's hill, in line with the bridge all the way, into the square
// (the first street). The main street crosses it there and runs down to the harbour. The game's own
// models only.
namespace outland::world::insulo {

inline constexpr const char* id = "island_marstono";
inline constexpr const char* name = "Marŝtono";

inline float ease(float v) { v = std::clamp(v, 0.0F, 1.0F); return v * v * (3 - 2 * v); }

inline constexpr Vector2 centre{coast::town_islet.x, coast::town_islet.z};
// Out from the island's middle through the islet (the bridge's line), and a point by angle and distance
// from the islet's middle (degrees from +x toward +z).
inline Vector2 outward() { const float l = std::hypot(centre.x, centre.y); return {centre.x / l, centre.y / l}; }
inline Vector2 at(float degrees, float r) { return {centre.x + r * std::cos(degrees * DEG2RAD), centre.y + r * std::sin(degrees * DEG2RAD)}; }

// The levels (world y).
inline constexpr float deck = layout::sea_level + 45;         // the bridge's roadway (its girders 41 m over the water)
// The town's level ground. (Built up over the islet's own, 9 m above the sea: from the bridge's deck
// down to that would be too steep a street.)
inline constexpr float town = layout::sea_level + 18;
inline constexpr float lighthouse_ground = layout::sea_level + coast::town_islet.top + 1;
inline constexpr float quay = layout::sea_level + 4;          // the quay, level with the jetty's deck
inline constexpr float berth = layout::sea_level - 5;

// The bridge: from the island's cliff top to the islet's headland, nine 60 m spans.
inline constexpr float bridge_from = 2260, bridge_to = 2800, span = 60;
inline constexpr int spans = 9;

// The road out to the bridge, from the ring's centre line (at the ring's height there; its first piece is
// the junction's mouth, drawn by engine/junctions/Mouth): evened out from the land, never steeper than
// 7%, its ends pinned to the ring's and the deck's. Worked out once from the terrain (docs/coast.md).
inline constexpr std::array<Vector3, 32> approach{{
    {-1097.0F, 0.73F, 1023.0F},
    {-1114.6F, 0.73F, 1039.4F},
    {-1124.8F, 0.73F, 1048.9F},
    {-1143.1F, 2.48F, 1066.0F},
    {-1161.5F, 4.24F, 1083.1F},
    {-1179.8F, 5.46F, 1100.2F},
    {-1198.2F, 5.54F, 1117.3F},
    {-1216.5F, 4.70F, 1134.4F},
    {-1234.8F, 3.83F, 1151.5F},
    {-1253.2F, 3.24F, 1168.6F},
    {-1271.5F, 3.00F, 1185.7F},
    {-1289.8F, 3.20F, 1202.8F},
    {-1308.2F, 3.20F, 1219.9F},
    {-1326.5F, 2.75F, 1237.0F},
    {-1344.8F, 1.75F, 1254.1F},
    {-1363.2F, 0.11F, 1271.2F},
    {-1381.5F, -1.65F, 1288.3F},
    {-1399.8F, -3.40F, 1305.4F},
    {-1418.2F, -5.16F, 1322.5F},
    {-1436.5F, -6.66F, 1339.6F},
    {-1454.8F, -5.95F, 1356.7F},
    {-1473.2F, -4.20F, 1373.8F},
    {-1491.5F, -2.44F, 1390.9F},
    {-1509.8F, -0.69F, 1408.0F},
    {-1528.2F, 1.07F, 1425.1F},
    {-1546.5F, 2.82F, 1442.2F},
    {-1564.8F, 4.58F, 1459.3F},
    {-1583.2F, 6.33F, 1476.4F},
    {-1601.5F, 8.09F, 1493.5F},
    {-1619.8F, 9.84F, 1510.6F},
    {-1638.2F, 11.60F, 1527.7F},
    {-1652.8F, 13.00F, 1541.3F},
}};

// The junction's mouth: the ring's edge flares into the road on a curve of this radius each side, from
// `mouth_from` out from the island's middle to `mouth_to`. The ring climbs 7% past it.
inline constexpr float ring = 1500, ring_climb = -.07F;
inline constexpr float road_width = 7, bed_half = 4.2F, bank = 22;
inline constexpr float mouth_bend = 14.6F, mouth_from = ring + highways::paved_half, mouth_to = mouth_from + mouth_bend;
// Half the mouth's width, d metres out from the ring's paved edge; and how far out it has eaten into the
// ring's verge, w metres to the side of its middle (0 past its corners).
inline float mouth_half(float d) {
    const float u = mouth_bend - std::clamp(d, 0.0F, mouth_bend);
    return road_width * .5F + mouth_bend - std::sqrt(std::max(0.0F, mouth_bend * mouth_bend - u * u));
}
inline float mouth_depth(float w) {
    const float u = road_width * .5F + mouth_bend - std::abs(w);
    return u <= 0 ? 0 : u >= mouth_bend ? mouth_bend : mouth_bend - std::sqrt(mouth_bend * mouth_bend - u * u);
}
// Is this piece of road the mouth (engine/junctions draws it)?
inline bool is_mouth(Vector3 start, Vector3 end) { return start.x == approach[0].x && start.z == approach[0].z && end.x == approach[1].x && end.z == approach[1].z; }
// Out along the road's line from the island's middle, and to its side (the way the ring's points run).
inline Vector2 beside_road(float x, float z) { const Vector2 o = outward(); return {x * o.x + z * o.y, z * o.x - x * o.y}; }

// The bridge lands at -43 degrees, `landing` from the islet's middle where its abutment ends. From there
// the first street runs straight on down the bridge's own line, through the square in the middle and on
// toward the lighthouse. The main street crosses it at the square: from its west end (-159 degrees),
// level, to the harbour (21 degrees), then down onto the quay.
inline constexpr float landing = 250, landing_angle = -43, foot_angle = -159, foot = 262, west_end = 246, harbour_angle = 21;
inline constexpr float quay_face = 290;   // the quay's wall, out from the middle along harbour_angle
inline constexpr float lighthouse_angle = 135, lighthouse_r = 280;

// Down from one level to another at an even grade, eased in and out of it over `curve` metres.
inline float down(float from, float to, float length, float curve, float at) {
    const float t = std::clamp(at, 0.0F, length), grade = (from - to) / (length - curve);
    const float u = std::min(t, length - t);   // (the same curve at each end)
    const float fall = u < curve ? grade * u * u / (2 * curve) : grade * (u - curve * .5F);
    return t <= length * .5F ? from - fall : to + fall;
}
// The first street, `a` metres from the square toward the bridge (12.9%), and its south-west arm beyond.
inline constexpr float hill_top = 249, hill_foot = 22, first_end = -172;
inline float first_level(float a) { return down(deck, town, hill_top - hill_foot, 18, hill_top - a); }
inline Vector2 toward_bridge() { return {std::cos(landing_angle * DEG2RAD), std::sin(landing_angle * DEG2RAD)}; }
inline Vector3 first(float a) { const Vector2 p = at(landing_angle, a); return {p.x, first_level(a), p.y}; }
// The houses beside it: each on its own plot, level with the street at its door (the middle of the plot),
// a bank between one plot and the next.
inline constexpr float plot_first = 48, plot_last = 158, plot_every = 22, plot_half = 7.6F;
inline float plot_level(float a) {
    const float before = plot_first - plot_half;
    if (a <= before) return first_level(before - 11) + (first_level(plot_first) - first_level(before - 11)) * ease((a - before + 11) / 11);
    const float k = std::clamp(std::floor((a - plot_first) / plot_every), 0.0F, (plot_last - plot_first) / plot_every);
    const float here = plot_first + k * plot_every, past = a - here - plot_half;
    const float low = first_level(here);
    if (past <= 0) return low;
    return low + (first_level(std::min(here + plot_every, plot_last + plot_every)) - low) * ease(past / (plot_every - 2 * plot_half));
}
// The main street, `r` metres from the square toward the harbour.
inline constexpr float harbour_from = 146, harbour_foot = quay_face - 20.5F;   // (the quay's back edge)
inline float main_level(float r) { return r <= harbour_from ? town : down(town, quay, harbour_foot - harbour_from, 14, r - harbour_from); }
inline Vector3 main_street(float r) { const Vector2 p = at(harbour_angle, r); return {p.x, main_level(r), p.y}; }
inline Vector2 harbour_out() { return {std::cos(harbour_angle * DEG2RAD), std::sin(harbour_angle * DEG2RAD)}; }

// Distance from (x, z) to the segment a-b, and how far along it (0..1).
inline std::pair<float, float> to_segment(Vector2 a, Vector2 b, float x, float z) {
    const float dx = b.x - a.x, dz = b.y - a.y, l2 = dx * dx + dz * dz;
    const float t = l2 < 1e-6F ? 0 : std::clamp(((x - a.x) * dx + (z - a.y) * dz) / l2, 0.0F, 1.0F);
    return {std::hypot(x - (a.x + dx * t), z - (a.y + dz * t)), t};
}
template <std::size_t N> std::pair<float, float> bed(const std::array<Vector3, N>& line, float x, float z) {
    float best = 1e9F, y = 0;
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const auto [d, t] = to_segment({line[i].x, line[i].z}, {line[i + 1].x, line[i + 1].z}, x, z);
        if (d < best) {best = d; y = line[i].y + (line[i + 1].y - line[i].y) * t;}
    }
    return {best, y};
}

// A quick way out: all of it lies in here.
inline bool in_box(float x, float z) { return x > -2620 && x < -930 && z > 880 && z < 2470; }

// Up on the bridge's deck (its parapets keep you there): the sea under it is no matter.
inline bool on_bridge(float x, float y, float z) {
    if (y < deck - 2 || !in_box(x, z)) return false;
    const Vector2 o = outward();
    const float along = x * o.x + z * o.y, across = x * o.y - z * o.x;
    return along > bridge_from - 10 && along < bridge_to + 10 && std::abs(across) < 6.2F;
}

// The land at (x, z) cut and filled to the roads, the hill, the quay's berth and the lighthouse
// (inline: TerrainHeight.cpp is built into some test programs on its own).
inline float shaped(float x, float z, float h) {
    if (!in_box(x, z)) return h;
    const auto to = [&](float level, float w) { h += (level - h) * std::clamp(w, 0.0F, 1.0F); };
    // The road out to the bridge, on long banks. By the ring its bed is as wide as the junction's mouth,
    // and leans with the ring's climb where it meets it.
    // (Clear of the ring's own roadbed: its grading comes after this, and is worked out from this land.
    // And ending square at the landing: past it the cliff falls away under the bridge.)
    if (const Vector2 p = beside_road(x, z); p.x < bridge_from + 1 && p.x > ring && std::hypot(x, z) > ring + 14)
        if (auto [d, y] = bed(approach, x, z); d < bed_half + 20 + bank) {
            if (p.x < mouth_to + 20) {
                d = std::max(0.0F, d - mouth_half(p.x - mouth_from) + road_width * .5F);
                y += ring_climb * std::clamp(p.y, -40.0F, 40.0F) * (1 - ease((p.x - mouth_from) / 28));
            }
            to(y, 1 - ease((d - bed_half) / bank));
        }
    const float r = std::hypot(x - centre.x, z - centre.y);
    if (r > coast::town_islet.radius + 160) return h;
    const Vector2 up = toward_bridge(), o = harbour_out();
    const float dx = x - centre.x, dz = z - centre.y;
    const float a = dx * up.x + dz * up.y, across = std::abs(dx * up.y - dz * up.x);   // by the first street
    const float m = dx * o.x + dz * o.y, off = std::abs(dx * o.y - dz * o.x);          // by the main street
    // The town's level ground (less of it toward the harbour, where the land keeps its own height).
    {
        const float toward = m > 0 ? 1 - ease((off / std::max(m, 1.0F) - .12F) / .22F) : 0;
        const float flat = 250 - 84 * toward;
        to(town, 1 - ease((r - flat) / (50 + 20 * toward)));
    }
    // The hill the first street comes down, up to the bridge's landing.
    if (a > hill_foot && a < landing + 10) {
        const float flat = 30 - 16 * ease((a - 172) / 40);
        to(first_level(a), 1 - ease((across - flat) / 45));
    } else if (a >= landing + 10) {
        const Vector2 top = at(landing_angle, landing + 10);
        to(deck, 1 - ease((std::hypot(x - top.x, z - top.y) - 14) / 45));
        // (Square at the bridge's end: past it the land drops away under the deck, or a car coming up
        // onto the bridge would follow the slope down beneath it.)
        if (across < 7) h = std::min(h, deck - 5);
    }
    // The plots up the hill, either side of the street.
    if (a > plot_first - plot_half - 11 && a < 185 && across < 36)
        to(plot_level(a), (1 - ease((across - 28) / 8)) * (1 - ease((a - plot_last - plot_half - 3) / 12)));
    // The level ground beside the main street: its houses, the square and the terraced rows.
    if (m < harbour_from) to(town, (1 - ease((off - 19) / 8)) * (1 - ease((-m - west_end - 6) / 20)));
    // The streets' own beds.
    if (a > hill_foot && a < landing + 10 && across < bed_half + 4) to(first_level(a), 1 - ease((across - bed_half) / 4));
    if (m >= harbour_from && m < harbour_foot + 2) {
        const float cut = 6 + 18 * ease((m - harbour_from) / 40);   // (longer banks where it is cut down to the quay)
        to(main_level(m), 1 - ease((off - bed_half - 2) / cut));
    }
    // The quay: the ground under its deck, and the berth dredged before its wall.
    {
        const Vector2 face = at(harbour_angle, quay_face);
        const float out = (x - face.x) * o.x + (z - face.y) * o.y, along = std::abs(-(x - face.x) * o.y + (z - face.y) * o.x);
        if (out < 0 && out > -22 && along < 30) to(quay - .45F, 1);
        if (out > -.5F && out < 80 && along < 46) to(std::min(h, berth), (1 - ease((along - 30) / 16)) * (1 - ease((out - 60) / 20)));
    }
    // The lighthouse's level ground.
    {
        const Vector2 p = at(lighthouse_angle, lighthouse_r);
        if (const float d = std::hypot(x - p.x, z - p.y) - 9; d < 12) to(lighthouse_ground, 1 - ease(d / 12));
    }
    return h;
}

using Report = coast::Report;
Report install(VerdaRegion& region);

}
