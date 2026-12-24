#include "outland/world/quay/Approach.hpp"
#include "outland/world/quay/Profile.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"

namespace outland::world::quay {
namespace {
void streetscape(Settlement& town) {
    int number=0;
    auto add=[&](std::string model,Vector3 p,Vector3 size,float yaw=0,bool lamp=false) {
        WorldAsset a;
        a.id="quay_avenue_"+std::to_string(++number);
        a.type=lamp ? AssetType::Sign : AssetType::Wall;
        a.position=a.vehicle.home=p;
        a.rotation_y=a.vehicle.home_yaw=yaw;
        a.size=size;
        a.collision=lamp;
        a.model_path=std::move(model);
        town.assets.push_back(std::move(a));
    };
    for (float x:{210.F,218.F})
        add("assets/verda/city/ground/sidewalk_strip_8.glb",{x,5.5F,1927.25F},{8,.65F,2.5F});

    const auto h=[](float z) { return 6-35*descent(z); };
    for (float side:{-1.F,1.F}) {
        const auto walk=[&](int model,float a,float b) {
            add("assets/quay/walk"+std::to_string(model)+".glb",
                {avenue+7.25F*side,h(b)-.5F,(a+b)/2},{2.5F,h(a)-h(b)+.65F,b-a});
        };
        walk(1928,1928.5F,1950);
        walk(1950,1950,1962);
        for (int z=1962;z<2070;z+=12) walk(1962,z,z+12);
        walk(2070,2070,2080);
        walk(2080,2080,2092);
        walk(2092,2092,2106);
        // The pole is offset .677 m from the centre of the street light.
        for (int z=1938;z<=2098;z+=32)
            add("assets/verda/urban/Traffic lights/street_light.glb",
                {avenue+side*(6.55F-.677F),h(z)+.15F,static_cast<float>(z)},
                {2.061F,6.608F,.707F},side<0 ? 0 : 180,true);
    }
    // Continue the footways across the two level junctions.
    for (float z:{1927.25F,2104.875F})
        add("assets/quay/crossing.glb",{avenue,h(z)+.085F,z},{11.5F,.01F,2});
    // Shopfront paths stop at the avenue's two corner squares.
    for (float x:{103.5F,268.5F}) {
        const float end=x<avenue ? 251.5F : 296.5F;
        while (x<end) {
            const float w=std::min(8.F,end-x);
            add(w==8 ? "assets/quay/front8.glb" : "assets/quay/front4.glb",
                {x+w/2,-29.5F,2104.875F},{w,.65F,2.25F});
            x+=w;
        }
    }
}
}

bool install(VerdaRegion& region) {
    aligned=false;
    if (!region.coastal_layout()) return false;
    auto& towns=region.runtime_settlements();
    Settlement* haven=nullptr;
    Road* ramp=nullptr;
    WorldAsset* terrace=nullptr;
    WorldAsset* quay_wall=nullptr;
    std::vector<GameplayMarker*> shops;
    bool saved=false,street=false,lane=false;
    for (auto& town:towns) {
        for (auto& r:town.roads) {
            if (r.start.x==220 && r.start.z==1920 && r.end.x==70 && r.end.z==2110) ramp=&r;
            if (r.start.x==260 && r.start.z==1926 && r.end.x==260 && r.end.z==2110) saved=true;
            if (r.start.x==260 && r.end.x==260 && r.end.z==1926) street=true;
            if (r.start.x==70 && r.start.z==2110 && r.end.x==292 && r.end.z==2110) lane=true;
        }
        if (town.id=="south_haven") haven=&town;
        for (auto& a:town.assets) {
            if (a.id=="creator_city_suda_fishing_quay_kit1" && a.position.x==180 && a.rotation_y==0 &&
                std::abs(a.position.z-2115.21F)<.01F) quay_wall=&a;
            if (a.id=="creator_city_suda_harbour_row_c_kit2" && a.position.x==250 &&
                std::abs(a.position.z-2098.175F)<.01F) terrace=&a;
        }
        for (auto& m:town.gameplay_markers) {
            const auto p=m.position;
            if (m.type==GameplayMarkerType::BuildingPurpose && m.id.starts_with("creator_marker_building_purpose_kit_") &&
                p.x>237 && p.x<263 && std::abs(p.z-2102.8F)<.01F) shops.push_back(&m);
        }
    }
    if (!haven || !street || !lane) return false;
    if (saved) {aligned=true;return false;}
    if (!ramp || !quay_wall || !terrace || shops.size()!=4) return false;

    *ramp={{avenue,0,1926},{avenue,0,2110},12,RoadType::Asphalt};
    quay_wall->model_path="assets/quay/fishing_quay.glb";
    terrace->position.x+=32;
    terrace->vehicle.home=terrace->position;
    for (auto* shop:shops) shop->position.x+=32;
    aligned=true;
    for (auto& town:towns) {
        std::erase_if(town.assets,[](const WorldAsset& a) {
            return a.id.starts_with("creator_city_sidewalk_strip_") && a.position.z>2050 &&
                   a.position.z<2092 && a.position.x>78 && a.position.x<122 &&
                   std::abs(a.rotation_y+128.29F)<.01F;
        });
        for (auto& a:town.assets) {
            auto& p=a.position;
            if (a.id.starts_with("creator_city_sidewalk_strip_") && p.z==1927.25F && p.x>=188 && p.x<=224) {
                p.y=terrain::TerrainHeight::sample(p.x,p.z)-.5F;
                a.vehicle.home=p;
            }
        }
    }
    streetscape(*haven);
    physics::WorldCollision::invalidate_index();
    return true;
}
}
