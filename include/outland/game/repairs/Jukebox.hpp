#pragma once
#include "outland/game/radio/Radio.hpp"
#include <raylib.h>
#include <cmath>
#include "outland/world/VerdaRegion.hpp"
#include <utility>
#include <vector>

namespace outland::game::repairs {
// Only the nearest pub is audible. Each cabinet keeps its own dial while
// the live broadcast clock and audio stream are shared with the car.
class Jukeboxes {
    struct Box { Vector3 at; int station; };
    std::vector<Box> boxes_;
public:
    radio::CarRadio receiver;
    void collect(const world::VerdaRegion& region) {
        std::vector<Box> fresh;
        for (const auto& town:region.settlements()) for (const auto& asset:town.assets) {
            Vector3 at=asset.position;
            if (asset.model_path.ends_with("/la_ringo_oriento.glb") ||
                asset.model_path.ends_with("/la_ringo_okcidento.glb")) {
                // Built into the diner shell at (-4.5,-7.3). Its ground-centred
                // model has an origin offset of (3.6,-.3,-3.61).
                const float r=asset.rotation_y*DEG2RAD;
                at.x-=8.1F*std::cos(r)+3.69F*std::sin(r);
                at.z+=8.1F*std::sin(r)-3.69F*std::cos(r);
                at.y+=.6F;
            } else if (!asset.model_path.ends_with("/jukebox.glb")) continue;
            Box box{at,static_cast<int>(fresh.size()%radio::station_count)};
            for (const auto& old:boxes_) if (old.at.x==box.at.x && old.at.y==box.at.y &&
                old.at.z==box.at.z) box.station=old.station;
            fresh.push_back(box);
        }
        boxes_=std::move(fresh);
    }

    float listen(Vector3 feet,bool use=false) {
        Box* nearest=nullptr;
        float best=144;
        for (auto& box:boxes_) {
            float dx=feet.x-box.at.x,dy=feet.y-box.at.y,dz=feet.z-box.at.z;
            if (std::abs(dy)>2.4F) continue;
            float d=dx*dx+dy*dy+dz*dz;
            if (d<best) {best=d;nearest=&box;}
        }
        if (!nearest || (use && best>4)) return 0;
        if (use) nearest->station=(nearest->station+1)%radio::station_count;
        receiver.set_station(nearest->station);
        return .8F*(1-std::sqrt(best)/12);
    }
};
}
