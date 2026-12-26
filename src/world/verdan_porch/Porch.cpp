#include "outland/world/verdan_porch/Porch.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace outland::world::verdan_porch {
namespace {
bool is_house(const WorldAsset& a) { return a.model_path.find("/city/verdan/insula_domo_") != std::string::npos; }
// (x, z) in a's own frame.
Vector2 local(const WorldAsset& a, float x, float z) {
    const float r = a.rotation_y * DEG2RAD, dx = x - a.position.x, dz = z - a.position.z;
    return {dx * std::cos(r) - dz * std::sin(r), dx * std::sin(r) + dz * std::cos(r)};
}
}  // namespace

Report install(VerdaRegion& region) {
    Report report;
    auto& towns = region.runtime_settlements();
    for (const auto& t : towns)
        for (const auto& a : t.assets)
            if (a.model_path == model) return report;   // (laid already)
    struct Laid { std::size_t town; WorldAsset porch; };
    std::vector<Laid> laid;
    std::vector<const Road*> roads;
    for (const auto& t : towns) for (const auto& r : t.roads) roads.push_back(&r);
    for (std::size_t ti = 0; ti < towns.size(); ++ti)
        for (const auto& house : towns[ti].assets) {
            if (!is_house(house)) continue;
            WorldAsset p;
            const float r = house.rotation_y * DEG2RAD;
            const float lx = door_x, lz = back_wall + porch_half_depth;   // in the house's centred frame
            p.position = {house.position.x + lx * std::cos(r) + lz * std::sin(r), house.position.y, house.position.z - lx * std::sin(r) + lz * std::cos(r)};
            p.rotation_y = house.rotation_y;
            p.size = {porch_half_width * 2, 3.2F, porch_half_depth * 2};
            p.model_path = model;
            p.type = AssetType::Wall;
            p.collision = true;
            p.id = house.id + "_back_porch";
            // Room for it: points over its footprint, none in anything solid (but the house itself and trees), none
            // on a road.
            bool room = true;
            for (float u = -1; u <= 1.001F && room; u += .5F)
                for (float v = -1; v <= 1.001F && room; v += .5F) {
                    const float px = u * (porch_half_width + .1F), pz = v * (porch_half_depth + .1F);
                    const float x = p.position.x + px * std::cos(r) + pz * std::sin(r), z = p.position.z - px * std::sin(r) + pz * std::cos(r);
                    for (const auto* road : roads) {
                        const float dx = road->end.x - road->start.x, dz = road->end.z - road->start.z, l2 = dx * dx + dz * dz;
                        const float t = l2 > 0 ? std::clamp(((x - road->start.x) * dx + (z - road->start.z) * dz) / l2, 0.0F, 1.0F) : 0;
                        if (std::hypot(x - road->start.x - dx * t, z - road->start.z - dz * t) < road->width * .5F) {room = false; break;}
                    }
                    for (const auto& t : towns) {
                        if (!room) break;
                        for (const auto& o : t.assets) {
                            if (&o == &house || o.type == AssetType::Tree || !o.collision || o.model_path.empty() || !o.vehicle.definition.empty()) continue;
                            if (o.position.y > house.position.y + 3 || o.position.y + o.size.y < house.position.y + .3F) continue;   // (above or below it)
                            if (o.size.y < 1.2F && std::min(o.size.x, o.size.z) >= 2.4F) continue;   // (ground under it: paving, lawns, pads)
                            const Vector2 l = local(o, x, z);
                            if (std::abs(l.x) < o.size.x * .5F && std::abs(l.y) < o.size.z * .5F) {room = false; break;}
                        }
                    }
                }
            if (!room) {++report.skipped; continue;}
            laid.push_back({ti, p});
        }
    for (auto& [ti, p] : laid) {
        // Clear the trees standing where it goes.
        for (auto& t : towns) {
            const auto before = t.assets.size();
            std::erase_if(t.assets, [&](const WorldAsset& a) {
                if (a.type != AssetType::Tree) return false;
                const Vector2 l = local(p, a.position.x, a.position.z);
                return std::abs(l.x) < porch_half_width + .6F && std::abs(l.y) < porch_half_depth + .6F;
            });
            report.trees += static_cast<int>(before - t.assets.size());
        }
        towns[ti].assets.push_back(std::move(p));
        ++report.laid;
    }
    physics::WorldCollision::invalidate_index();
    return report;
}

}  // namespace outland::world::verdan_porch
