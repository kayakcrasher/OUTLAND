#include "outland/world/sidewalks/Paving.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace outland::world::sidewalks {
namespace {
// Runs are measured along the kerb. Match a real neighbouring slab before
// adding anything, including on older copies of the shipped world.
struct Run {
    float start, end, across;
    bool along_z;
    float anchor_x, anchor_z;
    bool lot=false;
};
constexpr Run runs[]{
    // Verda, southern boulevard. Leave the highway and side street mouths open.
    {-163,-155,261.25F,false,-151,261.25F},
    {-131,-127,261.25F,false,-135,261.25F},
    {-99,-95,261.25F,false,-103,261.25F},
    {-79,-11,261.25F,false,-103,261.25F},
    {-47,-31,263.75F,false,-103,261.25F}, // transit shelter landing
    {13,21,261.25F,false,25,261.25F},
    {61,77,261.25F,false,57,261.25F},
    {-36,-20,-467.75F,true,-467.75F,-40},
    {-36,-16,470.75F,true,470.75F,-38},
    // Suda Haveno and Porto Luma.
    {1858,1866,427.25F,true,427.25F,1854},
    {1924,1936,-368.25F,false,1920,-368.25F},
    {2170,2238,-344.75F,false,2204,-380,true}
};
bool fixture(std::string_view path) {
    return path.ends_with("/street_light.glb") || path.ends_with("/street_light_clean.glb") ||
           path.ends_with("/lamppost_01.glb") || path.ends_with("/bus_stop_alt.glb") ||
           path.ends_with("/bus_stop_sign_01.glb") || path.ends_with("/transit/concrete.glb");
}
bool near_point(Vector3 p,float x,float z) {
    return std::abs(p.x-x)<.02F && std::abs(p.z-z)<.02F;
}
constexpr float streets[]{-168,-84,84,168};
bool porch_house(const WorldAsset& a) {
    if (!a.model_path.starts_with("assets/verda/residential/houses/house_") ||
        a.position.x<190 || a.position.x>442 || std::abs(a.position.y)>.02F) return false;
    for (float z:streets)
        if (std::abs(a.position.z+(a.rotation_y==180 ? 21.F : -21.F)-z)<.01F) return true;
    return false;
}

// Only replace kit tiles on these level blocks. Retain the sloping approach
// at the east end. The transverse runs own the whole corner square.
float east_end(float line) {
    return line==-173.25F || line==89.25F || line>160 ? 451.F : 455.F;
}
bool old_strip(const WorldAsset& a) {
    if (!a.id.starts_with("creator_city_sidewalk_strip_")) return false;
    const auto [x,y,z]=a.position;
    if (std::abs(a.rotation_y)==90)
        return (x==180.25F || x==324.75F || x==335.25F) && std::abs(z)<176;
    for (float street:streets)
        if (std::abs(z-street)==5.25F && x>179 && x<east_end(z)) return true;
    return false;
}

WorldAsset tile(float x,float base,float z,float width,bool vertical,bool path=false) {
    WorldAsset a;
    a.id="sidewalk_"+std::to_string(std::lround(x*100))+"_"+std::to_string(std::lround(z*100));
    a.type=AssetType::Wall;
    a.model_path=path ? "assets/sidewalks/porch.glb" :
        width==8 ? "assets/verda/city/ground/sidewalk_strip_8.glb" :
        width==4 ? "assets/verda/city/ground/sidewalk_strip_4.glb" :
        width==3 ? "assets/sidewalks/three.glb" :
        width==1.5F ? "assets/sidewalks/short.glb" : "assets/sidewalks/one.glb";
    a.position={x,base-.5F,z};
    a.size={width,.15F,path ? 1.6F : 2.5F};
    a.rotation_y=vertical ? -90.F : 0.F;
    a.vehicle.home=a.position;
    a.vehicle.home_yaw=a.rotation_y;
    return a;
}

int east(VerdaRegion& region) {
    auto& towns=region.runtime_settlements();
    int homes=0;
    for (const auto& town:towns) for (const auto& a:town.assets) {
        if (a.id.starts_with("sidewalk_") && a.model_path.ends_with("/porch.glb")) return 0;
        if (porch_house(a)) ++homes;
    }
    if (homes!=72) return 0;
    std::vector<WorldAsset> paving;
    const auto lay=[&](float start,float end,float across,bool vertical) {
        while (start<end) {
            const float left=end-start;
            const float width=left>=8 ? 8 : left>=4 ? 4 : left;
            const float u=start+width*.5F;
            paving.push_back(tile(vertical ? across : u,0,vertical ? u : across,width,vertical));
            start+=width;
        }
    };
    for (float street:streets) for (float side:{-1.F,1.F}) {
        const float z=street+side*5.25F;
        lay(179,326,z,false);
        lay(334,east_end(z),z,false);
    }
    for (float x:{180.25F,324.75F,335.25F}) {
        lay(-161.5F,-90.5F,x,true);
        lay(-77.5F,-8,x,true);
        lay(8,77.5F,x,true);
        lay(90.5F,161.5F,x,true);
    }
    lay(174.5F,176,180.25F,true);
    lay(-176,-174.5F,180.25F,true);
    for (auto& town:towns) {
        std::erase_if(town.assets,old_strip);
        for (auto& a:town.assets) {
            auto& p=a.position;
            if (porch_house(a)) {
                // The actual doorway is beside the porch, at local x -2.41.
                // Stop just inside the threshold, clear of the garage.
                const float side=a.rotation_y==180 ? 1.F : -1.F;
                paving.push_back(tile(p.x+side*2.41F,0,p.z+side*(14.5F-8.85F*.5F),8.85F,true,true));
            }
            if (p.x<179 || p.x>455) continue;
            for (float street:streets) {
                const float d=p.z-street;
                if (std::abs(std::abs(d)-4.51F)<.03F && a.model_path.ends_with("/metalfence_one_side_topbar.glb")) {
                    p.z=street+std::copysign(6.95F,d);
                    a.vehicle.home=p;
                }
                if (fixture(a.model_path) && std::abs(std::abs(d)-5.25F)<1.2F && std::abs(p.y)<.2F) {
                    // The pole sits .677 m behind the model centre. Keep the
                    // full foot of the lamp to the curb side of the walkway.
                    const float yaw=a.rotation_y*DEG2RAD;
                    p.z=street+std::copysign(4.55F,d)-.677F*std::sin(yaw);
                    p.y=.15F;
                    a.vehicle.home=p;
                }
            }
        }
    }
    auto& dest=towns.front().assets;
    dest.insert(dest.end(),paving.begin(),paving.end());
    return static_cast<int>(paving.size());
}
}

int install(VerdaRegion& region) {
    if (!region.coastal_layout()) return 0;
    int count=east(region);
    auto& towns=region.runtime_settlements();
    for (const auto& run:runs) {
        for (auto& town:towns) {
            auto anchor=std::find_if(town.assets.begin(),town.assets.end(),[&](const WorldAsset& a) {
                return near_point(a.position,run.anchor_x,run.anchor_z) &&
                    (run.lot ? a.model_path.ends_with("/parking_lot_68.glb") :
                     a.model_path.find("/ground/sidewalk_strip_")!=std::string::npos);
            });
            if (anchor==town.assets.end()) continue;
            // ModelCache and mesh collision both ground-centre the GLB. The
            // 15 cm paving has an extra 50 cm skirt below grade, the lot doesn't.
            const float base=anchor->position.y+(run.lot ? 0.F : .5F);
            const float top=base+.15F;
            const float mid=(run.start+run.end)*.5F, half=(run.end-run.start)*.5F;
            const float x=run.along_z ? run.across : mid, z=run.along_z ? mid : run.across;
            const float hx=run.along_z ? 1.25F : half, hz=run.along_z ? half : 1.25F;
            // Keep edited lots intact and never stack a surface on a saved run.
            bool clear=true;
            for (const auto& other:towns) for (const auto& a:other.assets) {
                float dx=std::abs(a.position.x-x), dz=std::abs(a.position.z-z);
                if (dx>hx+a.size.x+a.size.z || dz>hz+a.size.x+a.size.z ||
                    !a.vehicle.definition.empty() || fixture(a.model_path)) continue;
                float c=std::abs(std::cos(a.rotation_y*DEG2RAD)), s=std::abs(std::sin(a.rotation_y*DEG2RAD));
                if (dx<hx+.5F*(a.size.x*c+a.size.z*s)-.01F &&
                    dz<hz+.5F*(a.size.z*c+a.size.x*s)-.01F) clear=false;
            }
            for (float dx=-hx; clear && dx<=hx; dx+=.5F)
                for (float dz=-hz; dz<=hz; dz+=.5F) {
                    const float ground=terrain::TerrainHeight::sample(x+dx,z+dz);
                    if (ground>top-.02F || ground<base-.48F) clear=false;
                }
            if (!clear) break;
            for (float start=run.start;start<run.end;) {
                const float width=std::min(8.F,run.end-start), u=start+.5F*width;
                town.assets.push_back(tile(run.along_z ? x : u,base,run.along_z ? u : z,width,run.along_z));
                start+=width;
                ++count;
            }
            for (auto& other:towns) for (auto& a:other.assets) {
                auto& p=a.position;
                if (std::abs(p.y-base)>.05F || !fixture(a.model_path)) continue;
                // Shift this single highway-side lamp onto the first full tile.
                if (x==17 && near_point(p,11,261.3F)) p.x=15;
                if (std::abs(p.x-x)<=hx && std::abs(p.z-z)<=hz) {
                    // The old stop pads are 15.48 cm thick after the model
                    // transform. Recess them under the continuous walk.
                    p.y=a.model_path.ends_with("/transit/concrete.glb") ? base-.04F : top;
                    a.vehicle.home=p;
                }
            }
            break;
        }
    }
    if (count) physics::WorldCollision::invalidate_index();
    return count;
}
}
