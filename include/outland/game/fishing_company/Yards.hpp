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
    Vector3 boss;             // where the boss stands (the floor near this height is found)
    float boss_yaw;           // degrees
    Vector3 drop;             // where the load is put ashore, on foot
    std::array<Berth, 2> berths;   // for the company's boat, the likelier first
    float reach;              // a boat this near a berth lies at the yard
};

// The boss under the landing hall's roof (world/fish_yards), out of the rain; the load ashore under the
// crane; the boats along the east end of Suda Haveno's quay, and along Porto Luma's fishers' jetty. They
// lie bow out: throttle, and they are away.
inline constexpr std::array<Yard, 2> yards{{
    {"suda", "Suda Haveno", {290.1F, world::layout::suda_quay_height, 2126.1F}, 0, {279, world::layout::suda_quay_height, 2134.5F},
     {{{{276, world::layout::sea_level, world::layout::suda_quay_z1 + 6.9F}, 0}, {{249.6F, world::layout::sea_level, world::layout::suda_quay_z1 + 6.9F}, 0}}}, 24},
    {"luma", "Porto Luma", {2228.4F, world::layout::cargo_quay_height, -340.3F}, 180, {2264, world::layout::cargo_quay_height, -359.5F},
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
