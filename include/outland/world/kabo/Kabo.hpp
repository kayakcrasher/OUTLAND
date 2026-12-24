#pragma once
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/coast/Builder.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <raylib.h>

// Lumkabo (working name, docs/coast.md): a small fishing village in the cove under Kabo Sudorienta,
// the new cape east of Suda Haveno (world/coast/Coast.hpp). One street winds down through it: in from
// the dirt road from Suda Haveno along the top of the slope, round a hairpin at the east end, and down
// the lower leg onto the quay. The houses step down the hill along it, each on its own plot at the
// street's level with its door onto it; the fish market, the pub and the boat shed stand along the
// quay, the jetty and the boats off it. A track climbs the cape's back from the hairpin to the light.
// Built only from the game's own models (tools/generate_city_kit.py, the Fora Haveno and street
// furniture sets).
namespace outland::world::kabo {

inline constexpr const char* id = "village_lumkabo";
inline constexpr const char* name = "Lumkabo";

inline float ease(float v) { v = std::clamp(v, 0.0F, 1.0F); return v * v * (3 - 2 * v); }

// The levels (world y).
inline constexpr float top = layout::sea_level + 22;       // the top of the village, where the road comes in
inline constexpr float quay = layout::sea_level + 4;       // the quay, level with the jetty's deck
inline constexpr float berth = layout::sea_level - 5;      // the dredged water off the quay
// The quay and the dredged berth (x0, x1, z0, z1; the sea is to +z).
struct Box { float x0, x1, z0, z1; };
inline constexpr Box quay_box{1462, 1678, 1882, 1912};    // (paved: Fora Haveno's harbour apron, its wall down into the berth)
// The ground stops short of the wall, under the apron's stones (they are the ground there): the land is
// drawn on a coarse grid, and would slope out past the wall as a strip of sand.
inline constexpr float quay_front = quay_box.z1 - 9;
inline constexpr Box berth_box{1462, 1678, 1913, 1985};   // (in front of the quay's wall, all of it water)
// The cove west of the quay, open water between its wall's end and the next point: down the middle of
// it, how far either side the full depth goes, and the shore's slope beyond (the waterline about 13 m up it).
inline constexpr std::array<Vector3, 3> cove{{{1440, berth, 1968}, {1442, berth, 2050}, {1450, berth, 2120}}};
inline constexpr float cove_half = 45, cove_bank = 45;
// The street: level along the top, round the hairpin, then down the lower leg (7%) onto the quay.
inline constexpr float street_width = 6.5F, street_half = 3.6F, street_bank = 10;
inline constexpr std::array<Vector3, 12> street{{
    {1430, top, 1815}, {1500, top, 1818}, {1580, top, 1822}, {1650, top, 1826}, {1700, top, 1830},
    {1713, top - .5F, 1846}, {1700, top - 2, 1862}, {1640, top - 6.4F, 1866}, {1580, top - 10.8F, 1870},
    {1520, top - 15.2F, 1874}, {1480, quay, 1878}, {1468, quay, 1888},
}};
// A house's plot: level with the street before its door (x, z: the footprint's middle; yaw 180 faces the sea).
struct Lot { float x, z, yaw, y, half_w, half_d; };
// The lighthouse on the cape's point.
inline constexpr Vector3 lighthouse{2280, layout::sea_level + 40.8F, 2242};
inline constexpr float lighthouse_flat = 13, lighthouse_blend = 16;

// The dirt road from the end of Suda Haveno's east street to the top of the village street (Kaba vojo), and the track
// up the cape to the lighthouse (Luma vojeto): bed heights evened out from the land, no steeper than
// 9% and 12% (worked out once from the terrain; docs/coast.md).
inline constexpr float road_width = 5.5F, bed_half = 3.6F, bank = 18;
inline constexpr std::array<Vector3, 37> road{{
    {426.0F, 6.0F, 1840.0F},
    {454.2F, 6.0F, 1841.5F},
    {481.8F, 5.43F, 1842.9F},
    {507.2F, 4.31F, 1844.3F},
    {534.6F, 3.42F, 1845.8F},
    {563.4F, 3.26F, 1847.6F},
    {592.7F, 3.99F, 1849.5F},
    {621.4F, 6.25F, 1851.7F},
    {649.8F, 8.41F, 1854.2F},
    {679.7F, 7.81F, 1857.0F},
    {710.8F, 5.56F, 1860.0F},
    {736.1F, 3.26F, 1862.4F},
    {761.7F, 0.95F, 1864.6F},
    {787.3F, -1.36F, 1866.6F},
    {812.7F, -2.64F, 1868.3F},
    {837.7F, -2.75F, 1869.6F},
    {868.4F, -1.98F, 1870.5F},
    {899.5F, -0.04F, 1870.9F},
    {924.7F, 1.47F, 1871.0F},
    {949.9F, 3.05F, 1870.8F},
    {975.0F, 3.49F, 1870.4F},
    {1006.1F, 2.22F, 1869.6F},
    {1036.5F, 0.16F, 1868.4F},
    {1066.1F, -2.02F, 1867.0F},
    {1094.5F, -2.5F, 1865.4F},
    {1120.3F, -2.35F, 1863.5F},
    {1147.0F, -2.21F, 1861.0F},
    {1173.0F, -2.47F, 1858.1F},
    {1198.2F, -3.28F, 1855.0F},
    {1228.6F, -4.69F, 1850.8F},
    {1257.5F, -5.83F, 1846.5F},
    {1284.6F, -6.34F, 1842.3F},
    {1314.9F, -6.91F, 1837.6F},
    {1344.0F, -7.7F, 1832.5F},
    {1371.1F, -8.5F, 1827.2F},
    {1400.7F, -9.2F, 1821.1F},
    {1430.0F, -10.0F, 1815.0F},
}};
inline constexpr std::array<Vector3, 27> track{{
    {1700.0F, -10.0F, 1830.0F},
    {1727.1F, -6.7F, 1829.6F},
    {1753.0F, -3.52F, 1835.2F},
    {1782.4F, 0.24F, 1846.1F},
    {1807.3F, 3.68F, 1860.2F},
    {1830.9F, 7.09F, 1875.9F},
    {1856.2F, 10.83F, 1894.1F},
    {1877.2F, 13.97F, 1909.7F},
    {1898.4F, 17.17F, 1925.9F},
    {1919.6F, 20.36F, 1942.1F},
    {1943.8F, 24.02F, 1960.6F},
    {1967.5F, 27.63F, 1979.1F},
    {1991.7F, 26.38F, 1998.3F},
    {2015.9F, 22.77F, 2017.8F},
    {2039.7F, 19.09F, 2037.1F},
    {2062.6F, 15.54F, 2055.8F},
    {2085.2F, 12.05F, 2074.2F},
    {2105.6F, 8.89F, 2090.9F},
    {2125.3F, 7.58F, 2107.2F},
    {2149.0F, 9.69F, 2126.9F},
    {2171.4F, 12.81F, 2145.6F},
    {2192.2F, 15.78F, 2163.3F},
    {2211.7F, 16.43F, 2180.2F},
    {2234.4F, 15.31F, 2200.4F},
    {2254.8F, 12.91F, 2218.9F},
    {2274.5F, 9.73F, 2237.0F},
    {2280.0F, 8.84F, 2242.0F},
}};

// The street's height at x on its lower leg (for the plots along it).
inline float lower_street(float x) {
    for (std::size_t i = 6; i + 1 < street.size(); ++i)
        if (x <= street[i].x && x >= street[i + 1].x) return street[i].y + (street[i + 1].y - street[i].y) * (street[i].x - x) / (street[i].x - street[i + 1].x);
    return quay;
}
inline float lower_street_z(float x) {
    for (std::size_t i = 6; i + 1 < street.size(); ++i)
        if (x <= street[i].x && x >= street[i + 1].x) return street[i].z + (street[i + 1].z - street[i].z) * (street[i].x - x) / (street[i].x - street[i + 1].x);
    return street.back().z;
}
// The plots: the top row above the street's top, its doors to the street and the sea; a lower row
// between the legs, on the lower leg; the general store among the top row.
inline constexpr std::array<float, 7> top_row{1452, 1480, 1508, 1536, 1574, 1612, 1640};   // (1574: the store)
inline constexpr std::array<float, 3> lower_row{1530, 1580, 1630};
inline constexpr float top_row_z = 1803;
inline Lot lot_top(float x) { return {x, top_row_z, 180, top, 7.5F, 8.5F}; }
inline Lot lot_lower(float x) { return {x, lower_street_z(x) - 12, 180, lower_street(x), 7.5F, 8}; }
// The church's plot at the lower street's west end, its front to the street and the harbour (the east
// of the island is Esperanto Orthodox).
inline constexpr float church_x = 1486;
inline Lot lot_church() { return {church_x, lower_street_z(church_x) - 14, 180, lower_street(church_x), 8.5F, 10.5F}; }

// Distance from (x, z) to a box (0 inside).
inline float outside(const Box& b, float x, float z) {
    return std::hypot(std::max({b.x0 - x, x - b.x1, 0.0F}), std::max({b.z0 - z, z - b.z1, 0.0F}));
}
// The nearest point of a line of bed points: distance, and the bed's height there.
template <std::size_t N> std::pair<float, float> bed(const std::array<Vector3, N>& line, float x, float z) {
    float best = 1e9F, y = 0;
    for (std::size_t i = 0; i + 1 < N; ++i) {
        const Vector3 a = line[i], b = line[i + 1];
        const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
        const float t = l2 < 1e-6F ? 0 : std::clamp(((x - a.x) * dx + (z - a.z) * dz) / l2, 0.0F, 1.0F);
        const float d = std::hypot(x - (a.x + dx * t), z - (a.z + dz * t));
        if (d < best) {best = d; y = a.y + (b.y - a.y) * t;}
    }
    return {best, y};
}

// A quick way out: all of it lies in here.
inline constexpr bool in_box(float x, float z) { return x > 380 && x < 2330 && z > 1700 && z < 2300; }

// The land at (x, z) cut and filled to the village, its road and track, given its height there.
inline float shaped(float x, float z, float h) {
    if (!in_box(x, z)) return h;
    const auto to = [&](float level, float w) { h += (level - h) * std::clamp(w, 0.0F, 1.0F); };
    // The lighthouse's level ground.
    if (const float d = std::hypot(x - lighthouse.x, z - lighthouse.z) - lighthouse_flat; d < lighthouse_blend) to(lighthouse.y, 1 - ease(d / lighthouse_blend));
    // The road's and the track's beds, banks easing back into the land (they meet the street level).
    for (const auto& [d, y] : {bed(road, x, z), bed(track, x, z)})
        if (d < bed_half + bank) to(y, 1 - ease((d - bed_half) / bank));
    // The cove (first of all, so that the street and the quay keep their own ground).
    if (const float d = bed(cove, x, z).first - cove_half; d < cove_bank && h > berth) to(berth, 1 - ease(d / cove_bank));
    // Each house's plot, level with the street at its door, the slope eased round it.
    const auto plot = [&](const Lot& l) {
        const float d = std::hypot(std::max(std::abs(x - l.x) - l.half_w, 0.0F), std::max(std::abs(z - l.z) - l.half_d, 0.0F));
        if (d < 7) to(l.y, 1 - ease(d / 7));
    };
    if (x > 1430 && x < 1660 && z > 1780 && z < 1885) {
        for (const float px : top_row) plot(lot_top(px));
        for (const float px : lower_row) plot(lot_lower(px));
        plot(lot_church());
    }
    // The street through the village.
    if (const auto [d, y] = bed(street, x, z); d < street_half + street_bank) to(y, 1 - ease((d - street_half) / street_bank));
    // The berth dredged, then the quay level to its wall above it.
    // (Only seaward of the quay's wall, and easing out to the cove's own floor beyond the berth.)
    if (z > quay_front)
        if (const float d = outside(berth_box, x, z); d < 24 && h > berth) to(berth, 1 - ease(d / 24));
    if (const float d = outside(quay_box, x, z); d < 4 && z <= quay_front) to(quay, 1 - ease(d / 4));
    return h;
}

using Report = coast::Report;
// Builds the village (a settlement of its own) and its roads, and clears trees off its ground.
Report install(VerdaRegion& region);

}
