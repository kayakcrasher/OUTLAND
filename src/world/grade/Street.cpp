#include "outland/world/Ballparks.hpp"
#include "outland/world/grade/Street.hpp"
#include "outland/world/grade/Grade.hpp"
#include "outland/world/grade/Pieces.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"

namespace outland::world::grade {
namespace {
WorldAsset surface(std::string id,Piece piece,float yaw=0) {
    WorldAsset a;
    a.id=std::move(id);
    a.model_path=piece.path;
    a.type=AssetType::Wall;
    a.collision=false;
    a.position=a.vehicle.home=piece.at;
    a.rotation_y=a.vehicle.home_yaw=yaw;
    a.size=piece.size;
    return a;
}

bool replaced(const WorldAsset& a) {
    if (!a.id.starts_with("creator_city_sidewalk_strip_")) return false;
    const auto [x,y,z]=a.position;
    return (x==470.75F && z>=12 && z<=140) ||
           (x<472 && ((z==78.75F && x>455) || (z==89.25F && x>=455)));
}
}

// The usual radial asset check misses the corners of the ballpark.
bool clear_ballpark(Vector3 at) {
    return ballpark::footprint_distance(ballpark::parks[0],at.x,at.z)>10;
}

void forecourt(Settlement& town,Vector3 at) {
    if (std::hypot(at.x-x0,at.z-z0)>.1F) return;
    auto part=apron[0];
    part.at.x=x0+3*c-3*s;
    part.at.z=z0-3*s-3*c;
    town.assets.push_back(surface("patrol_outpost_verda_apron",part,208.33F));
}

void install(VerdaRegion& region) {
    if (!region.coastal_layout()) return;
    auto& towns=region.runtime_settlements();
    Settlement* east=nullptr;
    std::vector<WorldAsset> drives;
    constexpr float streets[]{-168,-84,84,168};
    for (auto& town:towns) for (const auto& a:town.assets) {
        if (a.id.starts_with("grade_")) return;
        if (replaced(a) && a.position.z==68) east=&town;
        const auto [x,y,z]=a.position;
        if (x<190 || x>442 || std::abs(y)>.02F ||
            !a.model_path.starts_with("assets/verda/residential/houses/house_")) continue;
        const float side=a.rotation_y==180 ? 1.F : -1.F;
        for (float street:streets) if (std::abs(z+side*21-street)<.01F)
            drives.push_back(surface("grade_drive_"+a.id,{"assets/grade/drive.glb",
                {x+side*5.15F,-.03F,z+side*10.075F},{3.4F,.18F,8.85F}},side>0 ? 0 : 180));
    }
    if (!east || drives.size()!=72) return;
    for (auto& town:towns) {
        std::erase_if(town.assets,replaced);
        for (auto& a:town.assets) {
            if (!a.model_path.ends_with("/street_light.glb")) continue;
            auto& p=a.position;
            const float x=p.x-.677F*std::cos(a.rotation_y*DEG2RAD);
            const float z=p.z+.677F*std::sin(a.rotation_y*DEG2RAD);
            for (auto& tile:hill) if (std::abs(x-tile.at.x)<=tile.size.x/2 &&
                                      std::abs(z-tile.at.z)<=tile.size.z/2) {
                p.y=terrain::TerrainHeight::sample(x,z)+.15F;
                a.vehicle.home=p;
            }
        }
    }
    auto& assets=east->assets;
    assets.insert(assets.end(),drives.begin(),drives.end());
    int id=0;
    for (auto& part:hill) assets.push_back(surface("grade_rise_"+std::to_string(++id),part));
    for (float street:streets) for (float side:{-5.25F,5.25F}) {
        for (bool across:{false,true}) {
            Vector3 at=across ? Vector3{330,.07F,street+side} : Vector3{330+side,.07F,street};
            assets.push_back(surface("grade_cross_"+std::to_string(++id),
                {"assets/grade/zebra.glb",at,{7.5F,.01F,2.3F}},across ? 0 : 90));
        }
    }
    physics::WorldCollision::invalidate_index();
}
}
