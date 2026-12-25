#include "outland/world/fish_yards/FishYards.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cmath>

namespace outland::world::fish_yards {
namespace {
// Each model's size, and where the middle of it (x, z) and its foot (y) are from the point it is
// placed by: the game stands a model on the middle of its base.
struct Model { const char* path; Vector3 size, middle; };
constexpr Model hall_model{hall, {16.8F, 9.94F, 12.2F}, {0, -3, .5F}};
constexpr Model crane_model{crane, {1.234F, 6.82F, 7.333F}, {.016F, -1.2F, 3.064F}};
constexpr Model gear_model{gear, {4.731F, 1.631F, 1.84F}, {-.035F, 0, .17F}};
constexpr Model gangway_model{gangway, {5.2F, 10.02F, 1.95F}, {0, -9, -.025F}};
struct Piece { const char* town; const Model& model; float x, z, yaw; bool on_deck; };
constexpr Piece pieces[]{
    // Suda Haveno: past the net racks, open to the sea; the crane over the first berth.
    {"south_haven", hall_model, 289.5F, 2122.4F, 0, false},
    {"south_haven", crane_model, 280.4F, 2136.4F, -46, false},
    {"south_haven", gear_model, 277.4F, 2123.6F, 90, false},
    // Porto Luma: on the shore just south of the quay, where it is most level, open to the quay; the crane
    // out on the fishers' jetty, and a way on to that past the fish stall that fills its head.
    {"port_luma", hall_model, 2229, -336.6F, 180, false},
    {"port_luma", crane_model, 2266.8F, -357.8F, 61, true},
    {"port_luma", gear_model, 2216.4F, -339.6F, 180, false},
    {"port_luma", gangway_model, 2240.5F, -356, 0, true},
};
Vector2 turned(float x, float z, float yaw) {
    const float a = yaw * DEG2RAD;
    return {x * std::cos(a) + z * std::sin(a), -x * std::sin(a) + z * std::cos(a)};
}
// On the highest ground under it, so none comes up through a floor.
float ground_under(const Piece& p) {
    float top = -1e9F;
    for (int i = -4; i <= 4; ++i) for (int k = -4; k <= 4; ++k) {
        const auto o = turned(p.model.middle.x + p.model.size.x * .125F * static_cast<float>(i), p.model.middle.z + p.model.size.z * .125F * static_cast<float>(k), p.yaw);
        top = std::max(top, terrain::TerrainHeight::sample(p.x + o.x, p.z + o.y));
    }
    return top;
}
bool taken(const VerdaRegion& region, const Piece& p) {
    const auto mid = turned(p.model.middle.x, p.model.middle.z, p.yaw);
    const auto apart = [&](Vector3 at, Vector3 size, float yaw) {
        // Two turned boxes: apart if some side of either keeps them so. (The crane's jib is overhead: its foot counts.)
        const Vector2 half{p.on_deck || p.model.path == crane ? .6F : p.model.size.x * .5F, p.model.path == crane ? .6F : p.model.size.z * .5F};
        const Vector2 centre = p.model.path == crane ? Vector2{p.x, p.z} : Vector2{p.x + mid.x, p.z + mid.y};
        for (const float turn : {p.yaw, p.yaw + 90, yaw, yaw + 90}) {
            const auto axis = turned(1, 0, turn);
            const auto reach = [&](Vector2 h, float own) {
                const auto u = turned(1, 0, own), v = turned(0, 1, own);
                return h.x * std::abs(u.x * axis.x + u.y * axis.y) + h.y * std::abs(v.x * axis.x + v.y * axis.y);
            };
            if (std::abs((at.x - centre.x) * axis.x + (at.z - centre.y) * axis.y) > reach(half, p.yaw) + reach({size.x * .5F, size.z * .5F}, yaw)) return true;
        }
        return false;
    };
    for (const auto& town : region.settlements()) {
        for (const auto& a : town.assets) {
            if (std::hypot(a.position.x - p.x, a.position.z - p.z) > 60 || a.size.y < .3F) continue;   // (paving is no matter)
            if (p.on_deck && a.model_path.ends_with("fishers_jetty.glb")) continue;                    // (it stands on this one)
            if (!apart(a.position, a.size, a.rotation_y)) return true;
        }
        for (const auto& b : town.buildings)
            if (std::hypot(b.position.x - p.x, b.position.z - p.z) < 60 && !apart(b.position, b.size, 0)) return true;
    }
    return false;
}
}

Placed install(VerdaRegion& region) {
    Placed out;
    if (!region.coastal_layout()) return out;
    auto& towns = region.runtime_settlements();
    for (const auto& town : towns) for (const auto& a : town.assets) if (a.id.starts_with("fish_yard_")) return out;
    int n = 0;
    for (const auto& p : pieces) {
        const auto town = std::find_if(towns.begin(), towns.end(), [&](const Settlement& s) { return s.id == p.town; });
        ++n;
        if (town == towns.end() || taken(region, p)) {++out.missing; continue;}
        const auto mid = turned(p.model.middle.x, p.model.middle.z, p.yaw);
        const float floor = p.on_deck ? layout::cargo_quay_height : ground_under(p) + (p.model.path == hall ? .06F : 0);
        WorldAsset a;
        a.id = "fish_yard_" + std::to_string(n);
        a.model_path = p.model.path;
        a.position = {p.x + mid.x, floor + p.model.middle.y, p.z + mid.y};
        a.size = p.model.size;
        a.rotation_y = p.yaw;
        a.collision = true;
        a.vehicle.home = a.position;
        a.vehicle.home_yaw = p.yaw;
        town->assets.push_back(std::move(a));
        ++out.models;
    }
    physics::WorldCollision::invalidate_index();
    return out;
}
}
