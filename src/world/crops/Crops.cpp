#include "outland/world/crops/Crops.hpp"
#include "outland/world/physics/WorldCollision.hpp"

namespace outland::world::crops {

int install(VerdaRegion& region) {
    int sown = 0;
    for (auto& town : region.runtime_settlements())
        for (auto& a : town.assets) {
            const bool corn = a.model_path == "assets/verda/ranch/crop_corn.glb";
            if (!corn && a.model_path != "assets/verda/ranch/crop_wheat.glb") continue;
            a.model_path = corn ? corn_model : wheat_model;
            a.size.y = corn ? 2.61F : 1.04F;
            if (sown++ % 2) {a.rotation_y += 180; a.vehicle.home_yaw = a.rotation_y;}
        }
    if (sown) physics::WorldCollision::invalidate_index();
    return sown;
}

}
