#pragma once
#include "outland/world/VerdaLayout.hpp"
#include <raylib.h>
#include <array>
#include <cmath>
#include <string_view>

// The marinas (docs/storage.md): a floating pontoon in each harbour town, its numbered slips where
// the player's boats lie, and the harbourmaster's kiosk on its head (the boats' storage desk; at
// Suda Haveno, the boatyard too). Each is one model, civic/marina_<town>.glb from
// tools/generate_city_kit.py marina(), placed by the world kit (VerdaWorldKit marinas()).
//
// The model's frame: its origin at sea level on the quay's face (or the pier's edge), +Z out to sea.
//   - The gangway: from z 0 at the quay's height (`drop` over the pontoon) down to z `gangway`.
//   - The head: a platform x -1..7, z gangway..gangway+6, the kiosk on its +x side.
//   - The spine: x -1.25..1.25, from the head out to the last finger.
//   - The fingers: 1 m wide, `finger` long either side of the spine, every `pitch` metres.
//   - A slip between each pair of fingers, both sides: a boat lies in it bow to the spine.
// The deck is `deck` over the water; the floats reach `draft` under it.
namespace outland::world::marina {

inline constexpr float deck = .5F, draft = .6F;
inline constexpr float spine_half = 1.25F, finger_width = 1.0F, head_length = 6.0F;
inline constexpr float bow_gap = .7F;   // a boat's bow off the spine

struct Marina {
    std::string_view id;      // its storage place in the save ("marina_suda", ...)
    std::string_view name;    // for the player
    Vector3 origin;           // the model's origin: on the quay face, at sea level
    float yaw;                // degrees: +Z of the model toward (sin yaw, cos yaw)
    float drop;               // the quay (or pier) over the pontoon's deck
    float gangway;            // the gangway's run
    int per_side;             // slips each side of the spine
    float finger;             // a finger's length
    float pitch;              // finger to finger
    float longest;            // the longest boat a slip takes
    bool boatyard;            // boats are sold here

    [[nodiscard]] int slips() const { return per_side * 2; }
    [[nodiscard]] Vector3 to_world(Vector3 local) const {
        const float a = yaw * DEG2RAD;
        return {origin.x + local.x * std::cos(a) + local.z * std::sin(a), origin.y + local.y,
                origin.z - local.x * std::sin(a) + local.z * std::cos(a)};
    }
    [[nodiscard]] Vector3 to_local(Vector3 world) const {
        const float a = yaw * DEG2RAD, dx = world.x - origin.x, dz = world.z - origin.z;
        return {dx * std::cos(a) - dz * std::sin(a), world.y - origin.y, dx * std::sin(a) + dz * std::cos(a)};
    }
    [[nodiscard]] float spine_start() const { return gangway + head_length; }
    [[nodiscard]] float spine_end() const { return spine_start() + static_cast<float>(per_side) * pitch + finger_width; }
    // Slip `i`: pairs along the spine, outward (k = i / 2), the +x side first (i even).
    [[nodiscard]] float side(int i) const { return i % 2 == 0 ? 1.0F : -1.0F; }
    [[nodiscard]] float slip_z(int i) const { return spine_start() + static_cast<float>(i / 2) * pitch + (pitch + finger_width) * .5F; }
    // Where a boat `length` long lies in slip `i`, and her heading (degrees): bow to the spine.
    [[nodiscard]] Vector3 berth(int i, float length) const {
        const float x = side(i) * (spine_half + bow_gap + length * .5F);
        return to_world({x, -origin.y + layout::sea_level, slip_z(i)});
    }
    [[nodiscard]] float berth_yaw(int i) const { return yaw + (side(i) > 0 ? -90.0F : 90.0F); }
    // The slip whose water holds `world` (-1: none).
    [[nodiscard]] int slip_at(Vector3 world) const {
        const auto p = to_local(world);
        if (std::abs(p.x) < spine_half || std::abs(p.x) > spine_half + finger + 2) return -1;
        const float along = p.z - spine_start() - finger_width;
        if (along < 0) return -1;
        const int k = static_cast<int>(along / pitch);
        if (k >= per_side || along - static_cast<float>(k) * pitch > pitch - finger_width) return -1;
        return k * 2 + (p.x > 0 ? 0 : 1);
    }
    // The kiosk's window, where the player stands at the desk (on the head, facing +x).
    [[nodiscard]] Vector3 desk() const { return to_world({2.6F, deck - origin.y + layout::sea_level, gangway + 3}); }
    // Feet on the head in front of the kiosk's counter window (where its list opens).
    // The harbourmaster, inside the kiosk behind its hatch, facing the desk (yaw in degrees).
    [[nodiscard]] Vector3 keeper() const { return to_world({4.25F, deck - origin.y + layout::sea_level, gangway + 3}); }
    [[nodiscard]] float keeper_yaw() const { return yaw - 90.0F; }
    [[nodiscard]] bool at_desk(Vector3 feet) const {
        const auto p = to_local(feet);
        return p.x > .6F && p.x < 3.6F && p.z > gangway + .6F && p.z < gangway + 5.4F && std::abs(p.y - deck) < 1.5F;
    }
    // On or over the marina's water (the slips, the spine, the head): its neighbourhood.
    [[nodiscard]] bool near(Vector3 world, float margin = 0) const {
        const auto p = to_local(world);
        return std::abs(p.x) < spine_half + finger + 3 + margin && p.z > -2 - margin && p.z < spine_end() + 3 + margin;
    }
};

// Suda Haveno: off the quay's face east of the fish market, the boatyard in the kiosk.
// Porto Luma: off the fishers' quay's face, between the cargo berth and the fishers' jetty.
// Espera Strando: off the beach pier's east side, out where the water is deep enough for a dinghy.
inline constexpr std::array<Marina, 3> marinas{{
    {"marina_suda", "Boatejo Suda Haveno", {190, layout::sea_level, layout::suda_quay_z1}, 0, layout::suda_quay_height - layout::sea_level - deck, 9, 4,
     12, 7.2F, 13, true},
    {"marina_luma", "Boatejo Porto Luma", {layout::cargo_quay_x1, layout::sea_level, -400}, 90, layout::cargo_quay_height - layout::sea_level - deck, 12,
     3, 12, 7.2F, 13, false},
    {"marina_strando", "Boatejo Espera Strando", {3.12F, layout::sea_level, -2690}, 90, layout::beach_top + .6F - layout::sea_level - deck, 10, 3, 7,
     5, 6, false},
}};

// A marina by its storage id (nullptr: none).
[[nodiscard]] inline const Marina* find(std::string_view id) {
    for (const auto& m : marinas) if (m.id == id) return &m;
    return nullptr;
}
// The marina nearest `world` (by its desk).
[[nodiscard]] inline const Marina& nearest(Vector3 world) {
    const Marina* best = &marinas[0];
    float d = 1e30F;
    for (const auto& m : marinas) {
        const auto k = m.desk();
        if (const float e = std::hypot(k.x - world.x, k.z - world.z); e < d) d = e, best = &m;
    }
    return *best;
}

} // namespace outland::world::marina
