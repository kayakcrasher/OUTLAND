#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/sidewalks/Paving.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>

using namespace outland;
using namespace world;
struct Slab {
    float x,z,hx,hz,top;
    bool added;
    bool covers(float u,float v) const {
        return std::abs(u-x)<=hx+.001F && std::abs(v-z)<=hz+.001F;
    }
};

int main() {
    VerdaRegion region(true);
    physics::MeshCollisionLibrary::add_root(".");
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    const int n=sidewalks::install(region);
    assert(n>0 && sidewalks::install(region)==0);
    std::vector<Slab> slabs;
    std::set<std::string> ids;
    int paths=0, lights=0, errors=0;
    const auto check=[&](bool ok,const char* what,float x,float z) {
        if (!ok && ++errors<15) std::cerr<<what<<" at "<<x<<", "<<z<<"\n";
    };
    for(const auto& town:region.settlements()) for(const auto& a:town.assets) {
        const bool added=a.id.starts_with("sidewalk_");
        if (!added && a.model_path.find("sidewalk_strip_")==std::string::npos) continue;
        if (!added && a.rotation_y!=0 && std::abs(a.rotation_y)!=90) continue;
        const bool along_z=std::abs(a.rotation_y)==90;
        const auto [x,y,z]=a.position;
        slabs.push_back({x,z,(along_z?a.size.z:a.size.x)/2,(along_z?a.size.x:a.size.z)/2,y+.65F,added});
        if (!added) continue;
        assert(ids.insert(a.id).second);
        const auto* mesh=physics::MeshCollisionLibrary::get(a.model_path);
        assert(mesh);
        float floor=0;
        assert(mesh->floor_below(0,0,1,floor) && std::abs(floor-.65F)<.001F);
        assert(std::abs(mesh->source_max.x-mesh->source_min.x-a.size.x)<.001F);
        assert(std::abs(mesh->source_max.z-mesh->source_min.z-a.size.z)<.001F);
        if (a.model_path.ends_with("/porch.glb")) ++paths;
    }
    assert(paths==72 && int(ids.size())==n);
    for (auto& a:slabs) if (a.added) for(auto& b:slabs) if (&a!=&b)
        check(std::abs(a.x-b.x)>=a.hx+b.hx-.001F || std::abs(a.z-b.z)>=a.hz+b.hz-.001F,"overlap",a.x,a.z);
    const auto paved=[&](float x,float z,float h) {
        for(auto& s:slabs) if(s.covers(x,z) && std::abs(s.top-h)<.002F) return true;
        return false;
    };
    for(float street:{-168.F,-84.F,84.F,168.F}) for(float side:{-1.F,1.F}) {
        for(float x=179;x<=451;x+=.25F) {
            if (x>326 && x<334) continue;
            const float z=street+side*5.25F;
            check(paved(x,z,.15F),"gap",x,z);
        }
        assert(!paved(330,street+side*5.25F,.15F));
    }
    for (const auto& town:region.settlements()) for(const auto& a:town.assets) {
        const auto [x,y,z]=a.position;
        if (x>179 && x<450 && std::abs(z)<200 && a.model_path.starts_with("assets/verda/residential/houses/house_")) {
            const float dir=a.rotation_y==180 ? 1.F : -1.F;
            for(float d=5.75F;d<16;d+=.25F)
                check(paved(x+dir*2.41F,z+dir*d,.15F),"front walk",x,z);
        }
        if (a.model_path.find("/street_light")==std::string::npos) continue;
        const float angle=a.rotation_y*DEG2RAD;
        const float foot_x=x-.677F*std::cos(angle), foot_z=z+.677F*std::sin(angle);
        bool on=false;
        for(const auto& s:slabs) if(s.added && s.covers(foot_x,foot_z)) on=true;
        if(!on) continue;
        ++lights;
        for(float dx:{-.354F,.354F}) for(float dz:{-.354F,.354F})
            check(paved(foot_x+dx,foot_z+dz,y),"unsupported base",x,z);
    }
    assert(lights>=30 && paved(2236,-345,-27.84F) && paved(-129,261.25F,.15F));
    for(auto& s:slabs) if(s.added) {
        float floor=physics::WorldCollision::ground_height({s.x,s.top,s.z},s.top,region);

        check(std::abs(floor-s.top)<.01F,"ground mismatch",s.x,s.z);
    }
    std::cout<<n<<" pieces, "<<paths<<" paths, "<<lights<<" lamps, "<<errors<<" failures\n";
    return errors!=0;
}
