#include "outland/world/VerdaLayout.hpp"
#include "outland/world/repairs/Pier.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <limits>

namespace outland::world::repairs {
namespace {
// The old model included all four hulls. Restore the centre of its deck
// before adding separate boats so their waterlines follow sea level.
void moor(Settlement& town) {
    std::vector<WorldAsset> boats;
    for (auto& a:town.assets) {
        if (a.model_path!="assets/verda/city/civic/fishers_jetty.glb") continue;
        const float r=a.rotation_y*DEG2RAD,c=std::cos(r),s=std::sin(r);
        a.position.x-=.85F*c+6.3F*s;
        a.position.z-=6.3F*c-.85F*s;
        a.vehicle.home=a.position;
        a.model_path="assets/repairs/fishers_jetty.glb";
        a.size={6.2F,14,44};
        auto berth=[&](const char* name,float x,float z,float yaw,bool skiff=false) {
            WorldAsset boat;
            boat.id=a.id+"_mooring_"+name;
            boat.type=a.type;
            boat.model_path=std::string("assets/waterfront/")+name+".glb";
            boat.position=boat.vehicle.home={a.position.x+c*x+s*z,layout::sea_level-(skiff ? .3F : 1.5F),
                                             a.position.z+c*z-s*x};
            boat.rotation_y=boat.vehicle.home_yaw=a.rotation_y+yaw;
            boat.size=skiff ? Vector3{1.68F,1.01F,4.2F} : Vector3{9.36F,9.47F,12.5F};
            boat.collision=true;
            boats.push_back(boat);
        };
        berth("trawler_blue",5.9F,-10,0);
        berth("trawler_green",5.9F,5,180);
        berth("trawler_yellow",0,25,90);
        berth("active_skiff",-4.3F,-1.5F,0,true);
    }
    if (!boats.empty()) {
        town.assets.insert(town.assets.end(),boats.begin(),boats.end());
        physics::WorldCollision::invalidate_index();
    }
}
}
Pier install(VerdaRegion& region) {
    if (!region.coastal_layout()) return {};
    for (auto& town:region.runtime_settlements()) moor(town);
    constexpr auto replacement="assets/repairs/strando_pier.glb";
    for (auto& town:region.runtime_settlements()) for (auto& a:town.assets) {
        if ((a.model_path=="assets/verda/city/beach/strando_pier.glb" || a.model_path==replacement)
            && std::abs(a.position.x)<.05F && std::abs(a.position.z+2626.08F)<.1F &&
            std::abs(std::abs(a.rotation_y)-180)<.01F) {
            a.model_path=replacement;
            physics::WorldCollision::invalidate_index();
            return {a.position,true};
        }
    }
    return {};
}

void Pier::add_shop(std::vector<game::life::Place>& places) const {
    if (!present) return;
    game::life::Place booth;
    booth.id=booth.building_id="strando_tackle";
    booth.kind=game::life::PlaceKind::Shop;
    booth.indoor=false;
    booth.door=booth.interior={center.x+6.6F,center.y+11,center.z-90.4F};
    places.push_back(booth);
}

float Pier::surface(Vector3 p,float from) const {
    // Ground-centred GLB. Pile bottoms sit 11 m below the boards. The end
    // fascia extends .12 m past the last plank, shifting the centre by .06.
    const float deck=center.y+11;
    const float along=center.z+100.06F-p.z;
    if (present && from>=deck-1 && along>=0 && along<=200 &&
        std::abs(p.x-center.x)<=(along<186 ? 3.F : 10.F)) return deck;
    return std::numeric_limits<float>::quiet_NaN();
}
}
