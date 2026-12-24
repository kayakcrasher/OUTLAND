#pragma once
// Freŝa ("Fresh"), the island's supermarket chain: a supermarket in each of the three biggest
// cities - Verda City, Roka and Porto Luma (the world kit's supermarkets(); the city kit's
// civic/supermarket.glb - the green apple on the roof), each on a quiet street (never a highway:
// the rigs back in off it). Each is a Shop place (the grocery counter: food, drink and household
// things) and has a loading bay round the east side: a driveway from the street down to a raised
// dock under a roller shutter, facing the street, so a rig pulls past and backs straight down the
// driveway onto it. There Verda Transporto's trucks bring its stock: the player's
// SUPERMARKET loads (game::freight::Trucking) and the company's own supply rig. Its windows are
// real openings (no glass) all round, to look and shoot through; in Explore a cashier stands at the
// first till (the Renderer).
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <raylib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

namespace outland::world::supermarkets {

inline constexpr const char* model = "assets/verda/city/civic/supermarket.glb";
inline constexpr const char* chain = "Freŝa";
// The model's bounds' centre (the forecourt reaches 8 m in front of the building, the driveway and
// the loading annex out to the east and back): where the kit stores it, against its design origin.
inline constexpr float centre_x = 4.2F, centre_z = -.9F;
// In the model's frame (front -Z): the building's front wall, the forecourt in front of it; just
// inside the sliding doors (the place's marker); the loading dock's front edge, at the end of the
// driveway (x 15-23.6; the shutter at x 16.4-22.4), and where a rig stands to unload, backed down
// the driveway onto the dock.
inline constexpr float front = 11.0F, apron = 8.0F;
inline constexpr Vector2 door{-12.0F, -9.4F};
inline constexpr Vector2 dock{19.4F, 8.6F};
inline constexpr Vector2 unload{19.4F, -1.0F};
// The lot the kit keeps clear for one: the building, its forecourt, the driveway and the loading
// annex, about the lot's centre - all but the forecourt's last 2.5 m, the pavement along the street
// (its lamps and trees stay).
inline constexpr float lot_x = 4.2F, lot_z = .45F, lot_half_x = 19.8F, lot_half_z = 16.95F;

inline constexpr std::array<const char*, 3> town_ids{"capital_verda", "west_roka", "port_luma"};
inline constexpr std::array<const char*, 3> names{"Freŝa Verda", "Freŝa Roka", "Freŝa Porto Luma"};

struct Store {
    int index{0};          // into town_ids / names
    std::string name;
    Vector3 origin{};      // the design origin, on the ground
    float yaw{0};          // front (-Z) to the street
    [[nodiscard]] Vector3 at(float x, float y, float z) const {
        const float a = yaw * DEG2RAD;
        return {origin.x + x * std::cos(a) + z * std::sin(a), origin.y + y, origin.z - x * std::sin(a) + z * std::cos(a)};
    }
    [[nodiscard]] Vector3 door_point() const { return at(door.x, 0, door.y); }
    [[nodiscard]] Vector3 dock_point() const { return at(dock.x, 0, dock.y); }
    [[nodiscard]] Vector3 unload_point() const { return at(unload.x, 0, unload.y); }
};

// The supermarkets on the map (each named for the town it is nearest).
inline std::vector<Store> find(const VerdaRegion& region) {
    std::vector<Store> out;
    for (const auto& town : region.settlements())
        for (const auto& asset : town.assets) {
            if (asset.model_path != model) continue;
            Store s;
            s.yaw = asset.rotation_y;
            const float a = s.yaw * DEG2RAD;
            s.origin = {asset.position.x - centre_x * std::cos(a) - centre_z * std::sin(a), asset.position.y,
                        asset.position.z + centre_x * std::sin(a) - centre_z * std::cos(a)};
            float best = 1e9F;
            for (std::size_t i = 0; i < town_ids.size(); ++i)
                if (const auto* site = layout::find(town_ids[i])) {
                    const float d = std::hypot(site->center.x - s.origin.x, site->center.z - s.origin.z);
                    if (d < best) { best = d; s.index = static_cast<int>(i); }
                }
            s.name = names[static_cast<std::size_t>(s.index)];
            out.push_back(std::move(s));
        }
    std::ranges::sort(out, {}, &Store::index);
    return out;
}

} // namespace outland::world::supermarkets
