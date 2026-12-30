#pragma once

#include "outland/world/Marina.hpp"
#include "outland/world/fora_haveno/Town.hpp"

namespace outland::world::fora_docks {

// The world kit bakes only the three original marinas. Fora is installed at
// runtime with the rest of its town. Keep the boatyard at index zero.
inline constexpr float quay_x = 74;
inline constexpr marina::Marina port{
    "marina_fora", "Boatejo Fora Haveno", fora_haveno::at(quay_x, 0, layout::sea_level),
    fora_haveno::yaw + 180, 2.62F, 12, 3, 12, 7.2F, 13, false};
inline constexpr auto marinas = [] {
    std::array<marina::Marina, marina::marinas.size() + 1> sites{};
    for (std::size_t i = 0; i < marina::marinas.size(); ++i) sites[i] = marina::marinas[i];
    sites.back() = port;
    return sites;
}();

inline const marina::Marina* find(std::string_view id) {
    for (const auto& site : marinas) if (site.id == id) return &site;
    return nullptr;
}

inline const marina::Marina& nearest(Vector3 at) {
    const auto distance = [at](const marina::Marina& m) {
        const auto desk = m.desk();
        return std::hypot(at.x - desk.x, at.z - desk.z);
    };
    const auto& old = marina::nearest(at);
    return distance(port) < distance(old) ? port : old;
}

inline bool harbour_water(float x, float z) {
    const auto p = fora_haveno::local(x, z);
    return std::abs(p.x) <= 98 && p.y <= 0 && p.y >= -106;
}

} // namespace outland::world::fora_docks
