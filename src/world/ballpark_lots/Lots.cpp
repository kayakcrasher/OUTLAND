#include "outland/world/ballpark_lots/Lots.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <string>

namespace outland::world::ballpark_lots {

bool installed(const VerdaRegion& region) {
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) if (a.model_path == model) return true;
    return false;
}

int install(VerdaRegion& region) {
    if (!region.coastal_layout() || installed(region)) return 0;
    int laid = 0;
    const auto sites = ballpark::find(region);
    for (auto& town : region.runtime_settlements()) {
        for (const auto& site : sites) {
            if (site.team < 0) continue;
            // The kerbed pavement either side of the road in, where the front lane crosses it. (The
            // town pavements' own pass, after this, lays short pieces up to the lane again.)
            std::erase_if(town.assets, [&](const WorldAsset& a) {
                if (a.model_path.find("/sidewalk_strip_") == std::string::npos && !a.model_path.starts_with("assets/sidewalks/")) return false;
                const Vector3 p = site.to_local(a.position);
                return std::abs(p.x) < 8 && p.z > model_min.z - a.size.x * .5F && p.z < -70;
            });
            if (town.id != ballpark::parks[static_cast<std::size_t>(site.team)].site) continue;
            WorldAsset a;
            a.id = "ballpark_lot_" + std::to_string(site.team);
            a.type = AssetType::Wall;   // (drawn as far as the park is)
            a.model_path = model;
            a.position = site.to_world({(model_min.x + model_max.x) * .5F, model_min.y, (model_min.z + model_max.z) * .5F});
            a.size = {model_max.x - model_min.x, model_max.y - model_min.y, model_max.z - model_min.z};
            a.rotation_y = site.yaw;
            a.vehicle.home = a.position;
            a.vehicle.home_yaw = site.yaw;
            town.assets.push_back(std::move(a));
            ++laid;
        }
    }
    if (laid) physics::WorldCollision::invalidate_index();
    return laid;
}
}
