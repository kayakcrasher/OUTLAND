#pragma once
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/coast/Coast.hpp"
#include "outland/world/coast/Builder.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <raylib.h>

// Marŝtono (docs/coast.md): the town on the islet off the south-west bay
// (coast::town_islet), its own harbour and lighthouse, and the high bridge that carries its road out
// from La Ringo. Off the ring's outer carriageway by a slip road and back on by another (laid like the
// ring's rest areas'), the road runs out across the island to the cliff, over the bridge 45 m above the
// water - by Verdan law a bridge over open water leaves room for the largest ship beneath it - onto the
// islet's headland, and down round its north side into the town. The main street runs straight across
// the islet from there to the harbour. The game's own models only.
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
inline constexpr float town = layout::sea_level + coast::town_islet.top;   // the islet's level ground
inline constexpr float quay = layout::sea_level + 4;          // the quay, level with the jetty's deck
inline constexpr float berth = layout::sea_level - 5;

// The bridge: from the island's cliff top to the islet's headland, nine 60 m spans.
inline constexpr float bridge_from = 2260, bridge_to = 2800, span = 60;
inline constexpr int spans = 9;

// The slip roads off the ring and back on (each point as high as the ring at its distance along it), the
// short road between them, and the road out to the bridge (evened out from the land, never steeper than
// 7%, its ends pinned to the slips' and the deck's). Worked out once from the terrain (docs/coast.md).
inline constexpr std::array<Vector3, 7> off{{
    {-1193.7F, -8.84F, 908.4F},
    {-1193.7F, -8.76F, 915.9F},
    {-1185.1F, -8.17F, 929.6F},
    {-1170.3F, -5.57F, 966.8F},
    {-1164.7F, -3.75F, 996.7F},
    {-1160.5F, -2.91F, 1009.3F},
    {-1152.4F, -2.07F, 1018.6F},
}};
inline constexpr std::array<Vector3, 7> on{{
    {-1096.4F, 3.53F, 1078.5F},
    {-1087.8F, 4.33F, 1087.3F},
    {-1075.5F, 4.89F, 1092.4F},
    {-1046.1F, 5.63F, 1100.0F},
    {-1010.0F, 6.21F, 1117.4F},
    {-997.0F, 6.35F, 1126.9F},
    {-989.4F, 6.38F, 1127.4F},
}};
inline constexpr std::array<Vector3, 3> aisle{{
    {-1152.4F, -2.07F, 1018.6F},
    {-1124.8F, 0.73F, 1048.9F},
    {-1096.4F, 3.53F, 1078.5F},
}};
inline constexpr std::array<Vector3, 30> approach{{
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

// Off the bridge (it lands at -43 degrees, `landing` from the islet's middle where its abutment ends)
// the road bends right on a 20 m curve, then runs down from the headland round the islet's north side,
// out from the curve's end to radius 262 (7.3%), to -159 degrees; then the main street straight across
// through the middle to the harbour (21 degrees), level, and down onto the quay.
inline constexpr float rim = 262, landing = 250, landing_angle = -43, bend = 20, descent_from = -47.97F, descent_to = -159, harbour_angle = 21;
inline constexpr float quay_face = 290;   // the quay's wall, out from the middle along harbour_angle
inline constexpr float lighthouse_angle = 135, lighthouse_r = 280;
inline constexpr float road_width = 7, bed_half = 4.2F, bank = 22;

// A point on the headland: r from the islet's middle toward the bridge, w to the right of the road off it.
inline Vector2 headland(float r, float w) {
    const float c = std::cos(landing_angle * DEG2RAD), s = std::sin(landing_angle * DEG2RAD);
    return {centre.x + r * c + w * s, centre.y + r * s - w * c};
}
// The curve off the bridge, level with it, at a fraction t.
inline Vector3 curve(float t) {
    const Vector2 p = headland(landing - bend * std::sin(t * 90 * DEG2RAD), bend * (1 - std::cos(t * 90 * DEG2RAD)));
    return {p.x, deck, p.y};
}
// The descent's bed at a fraction t (0 the curve's end, 1 the bottom).
inline float descent_radius(float t) { const float in = std::hypot(landing - bend, bend); return in + (rim - in) * ease(t / .4F); }
inline Vector3 descent(float t) {
    const Vector2 p = at(descent_from + (descent_to - descent_from) * t, descent_radius(t));
    return {p.x, deck + (town - deck) * t, p.y};
}
// The main street: the descent's foot, the middle, then down to the quay.
inline Vector3 street(int i) {
    const Vector2 foot = at(descent_to, rim), mid = centre, harbour = at(harbour_angle, 190), down = at(harbour_angle, quay_face - 20.5F);   // (the quay's back edge)
    switch (i) {
    case 0: return {foot.x, town, foot.y};
    case 1: return {mid.x, town, mid.y};
    case 2: return {harbour.x, town, harbour.y};
    default: return {down.x, quay, down.y};
    }
}
inline constexpr int street_points = 4;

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

inline float degrees_of(float x, float z) { return std::atan2(z - centre.y, x - centre.x) * RAD2DEG; }
inline Vector2 harbour_out() { return {std::cos(harbour_angle * DEG2RAD), std::sin(harbour_angle * DEG2RAD)}; }
// The descent's bed nearest (x, z): distance and height (a large distance off its arc).
inline std::pair<float, float> descent_bed(float x, float z) {
    const float a = degrees_of(x, z), r = std::hypot(x - centre.x, z - centre.y);
    const float t = (a - descent_from) / (descent_to - descent_from);
    if (t < -.05F || t > 1.05F) return {1e9F, 0};
    return {std::abs(r - descent_radius(std::clamp(t, 0.0F, 1.0F))), deck + (town - deck) * std::clamp(t, 0.0F, 1.0F)};
}

// Up on the bridge's deck (its parapets keep you there): the sea under it is no matter.
inline bool on_bridge(float x, float y, float z) {
    if (y < deck - 2 || !in_box(x, z)) return false;
    const Vector2 o = outward();
    const float along = x * o.x + z * o.y, across = x * o.y - z * o.x;
    return along > bridge_from - 10 && along < bridge_to + 10 && std::abs(across) < 6.2F;
}

// The land at (x, z) cut and filled to the roads, the headland, the quay's berth and the lighthouse
// (inline: TerrainHeight.cpp is built into some test programs on its own).
inline float shaped(float x, float z, float h) {
    if (!in_box(x, z)) return h;
    const auto to = [&](float level, float w) { h += (level - h) * std::clamp(w, 0.0F, 1.0F); };
    // The slip roads and the road between them, on short banks beside the ring; the road out to the
    // bridge on longer ones.
    // (Clear of the ring's own roadbed: its grading comes after this, and is worked out from this land.)
    if (std::abs(std::hypot(x, z) - 1500) > 14)
        for (const auto& [d, y] : {bed(off, x, z), bed(on, x, z), bed(aisle, x, z)})
            if (d < bed_half + 8) to(y, 1 - ease((d - bed_half) / 8));
    // (Ending square at the landing: past it the cliff falls away under the bridge.)
    if (const Vector2 o = outward(); x * o.x + z * o.y < bridge_from + 1)
        if (const auto [d, y] = bed(approach, x, z); d < bed_half + bank) to(y, 1 - ease((d - bed_half) / bank));
    const float r = std::hypot(x - centre.x, z - centre.y);
    if (r > coast::town_islet.radius + 160) return h;
    // The islet's headland, built up under the bridge's landing, and the road's bed down round it.
    {
        const Vector2 top = headland(240, 8);   // (level under the abutment and the curve)
        if (const float d = std::hypot(x - top.x, z - top.y) - 24; d < 40) to(deck, 1 - ease(d / 40));
        // (Square at the bridge's end: past it the land drops away under the deck, or a car coming up
        // onto the bridge would follow the slope down beneath it.)
        const float c = std::cos(landing_angle * DEG2RAD), s = std::sin(landing_angle * DEG2RAD), dx = x - centre.x, dz = z - centre.y;
        if (dx * c + dz * s > landing + 10 && std::abs(dx * s - dz * c) < 7) h = std::min(h, deck - 5);
        if (const auto [d, y] = descent_bed(x, z); d < bed_half + bank) to(y, 1 - ease((d - bed_half) / bank));
    }
    // The main street across the islet and down onto the quay.
    for (int i = 0; i + 1 < street_points; ++i) {
        const Vector3 a = street(i), b = street(i + 1);
        const auto [d, t] = to_segment({a.x, a.z}, {b.x, b.z}, x, z);
        const float half = i + 2 < street_points ? bed_half : bed_half + 2;   // (wider where it is cut down to the quay)
        if (d < half + 10) to(a.y + (b.y - a.y) * t, 1 - ease((d - half) / 10));
    }
    // The quay: the ground under its deck, and the berth dredged before its wall.
    {
        const Vector2 o = harbour_out(), face = at(harbour_angle, quay_face);
        const float out = (x - face.x) * o.x + (z - face.y) * o.y, along = std::abs(-(x - face.x) * o.y + (z - face.y) * o.x);
        if (out < 0 && out > -22 && along < 30) to(quay - .45F, 1);
        if (out > -.5F && out < 80 && along < 46) to(std::min(h, berth), (1 - ease((along - 30) / 16)) * (1 - ease((out - 60) / 20)));
    }
    // The lighthouse's level ground.
    {
        const Vector2 p = at(lighthouse_angle, lighthouse_r);
        if (const float d = std::hypot(x - p.x, z - p.y) - 9; d < 12) to(town + 1, 1 - ease(d / 12));
    }
    return h;
}


using Report = coast::Report;
Report install(VerdaRegion& region);

}
