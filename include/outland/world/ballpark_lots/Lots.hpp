#pragma once
#include "outland/world/Ballparks.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <vector>

// The ballparks' car parks (BUG-052, docs/ballpark_lots.md). Each park's own lot is mostly bus bays and
// gate, so its paving is carried on across the empty grass either side, inside the park's own ground,
// the same at all five. This is the plan of it, in the park's model frame (world::ballpark: front -Z);
// tools/ballpark_lots_build.py draws the model to it.
//
// Every bay is driven straight through: in from the lane in front of it, out to the lane behind, so
// nobody has to back out among the people going home.
//
//        lane B  =====    [locker room]  (stand)            =============  lane B
//        row 2   ||||||                                     ||||||||||||   row 2
//        lane A  ===========================      gate      ==============  lane A
//        row 1   |||||||||||| column ||| bus  .      . bus ||| column |||| row 1
//        front lane ==================================================== (the mouth: the road in)
namespace outland::world::ballpark_lots {

inline constexpr float bay_width = 2.75F, bay_length = 5.2F;
inline constexpr float front_lane = -76.6F, lane_a = -65.5F, lane_b = -55.1F;   // the lanes' middles (z)
inline constexpr float row_1 = -70.9F, row_2 = -60.2F;                          // the rows' (z)
inline constexpr float column = 31.2F, far_column = -65.05F;                    // the ways between the lanes (x)
inline constexpr Vector3 mouth{0, 0, -82};                                   // on the road in
inline constexpr int bays = 48;

struct Bay {
    Vector3 at{};    // its middle; a car in it faces +Z
    bool back{false};
};

// Nearest the gate first, the two sides turn about.
[[nodiscard]] inline const std::array<Bay, bays>& plan() {
    static const std::array<Bay, bays> all = [] {
        std::array<Bay, bays> out{};
        std::size_t n = 0;
        for (int k = 0; k < 3; ++k) for (const float side : {-1.0F, 1.0F}) out[n++] = {{side * (21.2F + bay_width * static_cast<float>(k)), 0, row_1}, false};
        for (int k = 0; k < 12; ++k) for (const float side : {-1.0F, 1.0F}) out[n++] = {{side * (35.7F + bay_width * static_cast<float>(k)), 0, row_1}, false};
        for (int k = 0; k < 12; ++k) out[n++] = {{35.7F + bay_width * static_cast<float>(k), 0, row_2}, true};
        for (int k = 0; k < 6; ++k) out[n++] = {{-46.5F - bay_width * static_cast<float>(k), 0, row_2}, true};
        return out;
    }();
    return all;
}

// The way from the mouth to a bay, and from it back to the mouth (the bay itself not among the points).
[[nodiscard]] inline std::vector<Vector3> way_in(const Bay& bay) {
    if (!bay.back) return {{0, 0, front_lane}, {bay.at.x, 0, front_lane}};
    const float c = bay.at.x < 0 ? -column : column;
    return {{0, 0, front_lane}, {c, 0, front_lane}, {c, 0, lane_a}, {bay.at.x, 0, lane_a}};
}
[[nodiscard]] inline std::vector<Vector3> way_out(const Bay& bay) {
    const float c = bay.at.x < 0 ? -column : column;
    std::vector<Vector3> way;
    if (!bay.back) way = {{bay.at.x, 0, lane_a}, {c, 0, lane_a}};
    else if (bay.at.x < 0) way = {{bay.at.x, 0, lane_b}, {far_column, 0, lane_b}, {far_column, 0, lane_a}, {c, 0, lane_a}};   // (round the locker room)
    else way = {{bay.at.x, 0, lane_b}, {c, 0, lane_b}};
    way.push_back({c, 0, front_lane});
    way.push_back({0, 0, front_lane});
    return way;
}

// Metres of each: from a bay to the mouth, from the mouth to a bay.
[[nodiscard]] inline float length(Vector3 from, const std::vector<Vector3>& way, Vector3 to) {
    float sum = 0;
    for (const auto& p : way) {sum += std::hypot(p.x - from.x, p.z - from.z); from = p;}
    return sum + std::hypot(to.x - from.x, to.z - from.z);
}

// The bay (index into plan()) a car standing at `world` is in, or -1.
[[nodiscard]] inline int bay_at(const ballpark::Site& site, Vector3 world) {
    if (site.team < 0) return -1;
    const Vector3 p = site.to_local(world);
    if (p.z > -52 || p.z < -80 || std::abs(p.x) > 70) return -1;
    const auto& all = plan();
    for (std::size_t i = 0; i < all.size(); ++i)
        if (std::abs(p.x - all[i].at.x) < bay_width * .5F && std::abs(p.z - all[i].at.z) < 2.2F) return static_cast<int>(i);
    return -1;
}

inline constexpr const char* model = "assets/ballpark_lots/ground/lot.glb";
// The model's bounds, in the park's frame.
inline constexpr Vector3 model_min{-68, -.25F, -78.7F}, model_max{68, .08F, -52.4F};

// The car parks' ground at (x, z), for wheels: the paving, not the land bedded under it. NaN off them.
[[nodiscard]] inline float surface(const std::array<ballpark::Site, 5>& sites, Vector3 world) {
    for (const auto& site : sites) {
        if (site.team < 0 || std::abs(world.x - site.origin.x) > 110 || std::abs(world.z - site.origin.z) > 110) continue;
        const Vector3 p = site.to_local(world);
        if (std::abs(p.x) < model_max.x && p.z > model_min.z && p.z < model_max.z) return site.origin.y + .05F;
    }
    return std::numeric_limits<float>::quiet_NaN();
}

// Lays the paving at every park on the island map, and takes up the ends of the pavements beside the
// road in where the front lane crosses them. Returns how many were laid; again: 0.
int install(VerdaRegion& region);
[[nodiscard]] bool installed(const VerdaRegion& region);
}
