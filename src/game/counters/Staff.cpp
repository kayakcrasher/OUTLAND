#include "outland/game/counters/Staff.hpp"
#include "outland/game/life/LifeTypes.hpp"
#include <cmath>
#include <algorithm>

namespace outland::game::counters {
namespace {
// Coordinates in the unrotated shop models, facing the customer.
struct Layout { const char* model; float x,z,yaw; bool existing=false; };
constexpr Layout layouts[]{
    {"corner_tavern",-1.8F,6.25F,180},
    {"walkup_", -3.6F,-.55F,180},
    {"general_store",-2,.35F,180},
    {"gas_station",3.6F,10,180},
    {"mechanic_shop",6.35F,-1,-90},
    {"clinic",-3.3F,-1.6F,180},
    {"fish_market",-1.8F,4.1F,180},
    {"gun_shop",-.6F,1.7F,180,true},
    {"supermarket",-9.25F,-7.4F,90,true},
    {"pizzeria",-1,1.15F,180,true},
    {"la_ringo",-3.5F,5.9F,180,true},
    // Market Street (assets/arcade/): behind the counter (local z 1.2-1.95), facing the door.
    {"assets/arcade/",-1,2.45F,180}
};
Station local(Vector3 origin,float degrees,float x,float z,float facing,bool reuse=false) {
    const float a=degrees*DEG2RAD;
    origin.x+=x*std::cos(a)+z*std::sin(a);
    origin.z+=z*std::cos(a)-x*std::sin(a);
    return {origin,degrees+facing,reuse,true};
}
Station station(const life::Place& p,const world::VerdaRegion& region) {
    // These shops have solid facades. Staff the pavement outside the
    // display window rather than placing anyone inside the shell.
    if(p.model_id.find("harbour_row")!=std::string::npos)
        return local(p.interior,p.building_yaw,-1.3F,-.9F,180);
    for(const auto& town:region.settlements()) for(const auto& asset:town.assets) {
        if(asset.id!=p.model_id && asset.id!=p.building_id) continue;
        for(const auto& l:layouts)
            if(asset.model_path.find(l.model)!=std::string::npos)
                return local(asset.position,asset.rotation_y,l.x,l.z,l.yaw,l.existing);
    }
    // Separate markers may share one facade. Keep each attendant beside
    // their own entrance, clear of the central walking line.
    auto fallback=local(p.interior,p.building_yaw,-1.15F,.85F,135);
    fallback.mapped=false;
    return fallback;
}
}
Staff assign(const economy::Economy& e,const std::vector<life::Place>& places,const world::VerdaRegion& region) {
    Staff staff;
    for(const auto& s:e.shops()) {
        auto it=std::find_if(places.begin(),places.end(),[&](const auto& p){return p.id==s.id;});
        // The optional tackle booth is added after the population build.
        if(s.id=="strando_tackle") staff.push_back(local(s.inside,0,0,-2.F,0));
        else staff.push_back(it==places.end()?Station{s.inside}:station(*it,region));
    }
    return staff;
}
const economy::Shop* serve(const economy::Economy& e,const Staff& staff,Vector3 feet,
                           const std::function<bool(Vector3)>& visible) {
    const economy::Shop* best=nullptr;
    float nearest=3.4F*3.4F;
    for(std::size_t i=0;i<staff.size() && i<e.shops().size();++i) {
        auto p=staff[i].feet;
        float dx=p.x-feet.x,dz=p.z-feet.z;
        float d=dx*dx+dz*dz;
        if(d>=nearest || std::abs(p.y-feet.y)>=1.6F) continue;
        p.y+=1.5F; // trace above the countertop
        if(visible && !visible(p)) continue;
        nearest=d;
        best=&e.shops()[i];
    }
    return best;
}
}
