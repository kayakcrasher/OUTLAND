#include "outland/world/roka/Park.hpp"
#include "Footprint.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roka/Works.hpp"
#include <algorithm>
#include <string>

namespace outland::world::roka {
namespace {
constexpr int team = 4;
constexpr float slant = .70710678F;
constexpr float side_x = slant * (terrace_t + terrace_d), side_z = -36 + slant * (terrace_t - terrace_d);
constexpr ParkPiece placed[]{
    {"park_front", 0, -59.4F, 0, {54.2F, 13.45F, 3.44F}},
    {"park_terrace", -side_x, side_z, 45, {34.3F, 8.2F, 7.2F}},
    {"park_terrace", side_x, side_z, -45, {34.3F, 8.2F, 7.2F}},
    {"park_boiler", 0, 61.6F, 0, {33.3F, 24.045F, 4.1F}},
    {"park_tower", park_masts[0].x, park_masts[0].z, 0, {3.5F, 19.75F, 3.4F}},
    {"park_tower", park_masts[1].x, park_masts[1].z, 0, {3.5F, 19.75F, 3.4F}},
    {"park_tower", park_masts[2].x, park_masts[2].z, 0, {3.5F, 19.75F, 3.4F}},
    {"park_tower", park_masts[3].x, park_masts[3].z, 0, {3.5F, 19.75F, 3.4F}},
    {"park_batter", 9, -71, 0, {3.4F, 5.082F, 3.4F}},
    {"park_ladle", -9, -71, 0, {3.4F, 2.82F, 3.4F}},
};
}

std::span<const ParkPiece> park_pieces() { return placed; }

Standing terrace_place(const ballpark::Site& park, bool home, int k) {
    // Anyone's place is his own: along the step by the golden ratio, so that a small crowd is spread out.
    const int place = (k * 23) % terrace_places, step = 1 + (k * 5 + place) % (terrace_steps - 1);
    const float t = terrace_t - terrace_half + 1 + (2 * terrace_half - 2) * (static_cast<float>(place) + .5F) / terrace_places;
    // (The steps' front edge is 2.65 m in front of the model's middle.)
    const float d = terrace_d - 2.65F + (static_cast<float>(step) + .55F) * terrace_depth;
    return {park.to_world(ballpark::along(home, t, d, static_cast<float>(step + 1) * terrace_rise)), park.yaw + ballpark::facing_field(home) + (home ? 14.0F : -14.0F)};
}

bool park_installed(const VerdaRegion& region) {
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) if (a.id.starts_with("roka_park_")) return true;
    return false;
}

ballpark::Site park(const VerdaRegion& region) {
    return park_installed(region) ? ballpark::find(region)[team] : ballpark::Site{};
}

bool install_park(VerdaRegion& region) {
    if (!region.coastal_layout() || !installed(region) || park_installed(region)) return false;
    const auto site = ballpark::find(region)[team];
    if (site.team != team || std::hypot(site.origin.x - ballpark::parks[team].centre.x, site.origin.z - ballpark::parks[team].centre.z) > 3) return false;

    // All or nothing, as the works are.
    const auto hits = [&](Vector3 at, Vector3 size, float yaw) {
        if (std::hypot(at.x - site.origin.x, at.z - site.origin.z) > 160) return false;
        const Box other = footprint(at.x, at.z, size, yaw);
        return std::any_of(std::begin(placed), std::end(placed), [&](const ParkPiece& p) {
            const auto c = site.to_world({p.x, 0, p.z});
            return overlap(footprint(c.x, c.z, p.size, site.yaw + p.yaw), other);
        });
    };
    for (const auto& town : region.settlements()) {
        for (const auto& a : town.assets)
            if (a.vehicle.definition.empty() && a.model_path != ballpark::model(team) && a.model_path.find("/city/ground/") == std::string::npos &&
                hits(a.position, a.size, a.rotation_y)) return false;
        for (const auto& b : town.buildings) if (hits(b.position, b.size, b.rotation_y)) return false;
    }

    for (auto& town : region.runtime_settlements()) {
        if (town.id != "west_roka") continue;
        int number = 0;
        for (const auto& p : placed) {
            WorldAsset a;
            a.id = "roka_" + std::string(p.model) + "_" + std::to_string(++number);
            a.type = AssetType::Wall;   // drawn as far as a building is
            a.model_path = "assets/roka/" + std::string(p.model) + ".glb";
            a.position = a.vehicle.home = site.to_world({p.x, 0, p.z});
            a.rotation_y = a.vehicle.home_yaw = site.yaw + p.yaw;
            a.size = p.size;
            town.assets.push_back(std::move(a));
        }
        physics::WorldCollision::invalidate_index();
        return true;
    }
    return false;
}
}
