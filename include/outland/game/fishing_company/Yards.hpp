#pragma once
#include "outland/world/VerdaLayout.hpp"
#include <raylib.h>
#include <array>
#include <cmath>
#include <string_view>

// The fishing company's two yards (docs/fishing-company.md): all the career knows of them. Whoever
// builds the yards moves these places; nothing else in the career names a position.
namespace outland::game::fishing_company {

struct Berth { Vector3 at; float yaw; };   // at sea level; degrees, like a vehicle's

struct Yard {
    std::string_view id;      // in the save
    std::string_view town;
    Vector3 boss;             // where the boss stands (y is found from the ground)
    float boss_yaw;           // degrees
    Vector3 drop;             // where the load is put ashore, on foot
    std::array<Berth, 2> berths;   // for the company's boat, the likelier first
    float reach;              // a boat this near a berth lies at the yard
};

// Places to work from until the yards themselves stand there: the east end of Suda Haveno's quay, and
// the head of Porto Luma's fishers' jetty. The boats lie bow out: throttle, and they are away.
inline constexpr std::array<Yard, 2> yards{{
    {"suda", "Suda Haveno", {272, 0, 2134}, 180, {272, 0, 2134},
     {{{{276, world::layout::sea_level, world::layout::suda_quay_z1 + 6.9F}, 0}, {{162, world::layout::sea_level, world::layout::suda_quay_z1 + 6.9F}, 0}}}, 24},
    {"luma", "Porto Luma", {2234, 0, -356}, 270, {2234, 0, -356},
     {{{{2276, world::layout::sea_level, -354.8F}, 90}, {{2290, world::layout::sea_level, -354.8F}, 90}}}, 24},
}};

[[nodiscard]] constexpr int yard_of(std::string_view id) {
    for (std::size_t i = 0; i < yards.size(); ++i) if (yards[i].id == id) return static_cast<int>(i);
    return -1;
}
[[nodiscard]] inline bool lies_at(const Yard& yard, Vector3 boat) {
    for (const auto& b : yard.berths) if (std::hypot(boat.x - b.at.x, boat.z - b.at.z) < yard.reach) return true;
    return false;
}

} // namespace outland::game::fishing_company
