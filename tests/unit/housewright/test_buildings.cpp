#include "InstalledWorld.hpp"
#include "outland/game/economy/Homes.hpp"
#include "outland/world/housewright/Buildings.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>

using namespace outland;
using namespace world;
using namespace world::physics;
using namespace world::housewright;

int main() {
    SetTraceLogLevel(LOG_WARNING);
    MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(test::load_installed_world(region,"."));
    std::map<std::string,std::string> prior;
    for (const auto& town:region.settlements()) for (const auto& a:town.assets)
        prior[a.id]=a.model_path;
    const auto changed=install(region);
    assert(install(region)==0);
    std::map<std::string,int> counts;
    for (const auto& town:region.settlements()) for (const auto& a:town.assets) {
        assert(saved_path(a.model_path)==prior.at(a.id));
#ifdef OUTLAND_GARDEN_HOUSES
        for (const auto& source:buildings) assert(a.model_path!=source.original);
#endif
        if (const auto* b=installed(a.model_path)) {
            assert(saved_path(a.model_path)==b->original);
            ++counts[a.model_path];
        }
    }
    std::printf("replacements %d\n",changed);
    for (auto& [path,count]:counts) std::printf("%s %d\n",path.c_str(),count);
    assert(counts.size()==buildings.size());
#ifdef OUTLAND_HIGHLANDS
    assert(changed==792);
#endif
    const auto homes=game::economy::plan_homes(region);
    assert(homes.size()==game::economy::home_listings && homes.back().id==game::economy::sea_house_id);
    int stairs=0,doorways=0,residences=0;
    for (const auto& town:region.settlements()) for (const auto& a:town.assets) {
        const auto* b=installed(a.model_path);
        if (!b) continue;
        const float angle=a.rotation_y*DEG2RAD, c=std::cos(angle), s=std::sin(angle);
        const auto at=[&](float x,float z) {
            return Vector3{a.position.x+c*x+s*z,a.position.y,a.position.z-s*x+c*z};
        };
        const auto visit=[&](float x,float z,float height) {
            auto p=at(x,z);
            const float h=a.position.y+height;
            const float floor=WorldCollision::ground_height(p,h,region);
            if (std::abs(floor-h)>(a.model_path.ends_with("_door.glb") ? .25F : .025F) || WorldCollision::body_blocked(p,floor,region,.32F)) {
                std::fprintf(stderr,"%s at %.2f %.2f, floor %.2f expected %.2f\n",a.id.c_str(),x,z,floor,h);
                assert(false);
            }
        };
        if (a.model_path.ends_with("_door.glb")) {
            // Two outdoor approaches in Porto Luma are 20 cm below the sill.
            // Walk the threshold both ways, including the actual terrain step.
            for (const float direction:{-1.F,1.F}) {
                auto p=at(-.6F*direction,0);
                p.y=WorldCollision::ground_height(p,a.position.y,region);
                for (int k=-5;k<=6;++k) {
                    const auto q=at(.1F*k*direction,0);
                    auto next=WorldCollision::resolve_body_movement(p,{q.x,p.y,q.z},p.y,region,.42F);
                    next.y=WorldCollision::ground_height(next,p.y,region);
                    assert(std::hypot(next.x-q.x,next.z-q.z)<.01F && std::abs(p.y-next.y)<.25F);
                    visit(.1F*k*direction,0,0);
                    p=next;
                }
            }
            ++doorways;
        }
        if (a.model_path.ends_with("/stairs.glb")) {
            for (int i=0;i<5;++i) visit(-.3F+i*.2F,0,.2F*(i+1));
            ++stairs;
        }
        if (!b->far.empty()) {
            for(int i=0;i<=55;++i) visit(-2.41F,-8.4F+i*.1F,.06F);
            for(int i=0;i<17;++i) visit(-2.85F,-2.F+.28F*(i+.5F),.06F+(i+1)*3.24F/17);
            visit(-2.85F,3.5F,3.3F);
            ++residences;
        }
    }
    assert(doorways==29 && stairs==30 && residences==5);
    WorldAsset custom;
    custom.id="placed_by_player";
    custom.model_path=buildings.front().original;
    VerdaRegion scratch(true);
    scratch.runtime_settlements().emplace_back().assets.push_back(custom);
    assert(install(scratch)==0);
    for (const auto& b:buildings) {
        const auto* mesh=MeshCollisionLibrary::get(b.model);
        const auto* old=MeshCollisionLibrary::get(b.original);
        assert(mesh && old && mesh->mesh_knocked_out.size()==1 && !mesh->knocked_out);
        if (!b.model.ends_with("_corner.glb")) {
            assert(std::abs(mesh->max.x-old->max.x)<.01F);
            assert(std::abs(mesh->max.y-old->max.y)<.01F);
            assert(std::abs(mesh->max.z-old->max.z)<.01F);
        }
        auto hit=[&](Vector3 from,Vector3 to) {
            float t=1;
            Vector3 normal{};
            return mesh->segment(from,to,t,normal);
        };
        if (b.model.find("/Building Parts/")!=std::string::npos) {
            const bool door=b.model.ends_with("_door.glb");
            const bool window=b.model.find("_window")!=std::string::npos;
            if (!b.model.ends_with("_corner.glb")) {
                assert(hit({-1,1,1},{1,1,1}));
                assert(hit({-1,1,0},{1,1,0})==!(door||window));
                assert(hit({-1,.18F,0},{1,.18F,0})==!door);
            }
        }
        if (b.model.ends_with("/hangar.glb")) {
            for (float z:{-1.F,0.F,1.F})
                assert(!hit({7,2,z},{-4,2,z}));
        }
        if (b.model.ends_with("/shack.glb") || b.model.ends_with("/short.glb") || b.model.ends_with("/long.glb")) {
            const float x=b.model.ends_with("/long.glb")?-.643F:-.5F;
            assert(!hit({x,1,-4},{x,1,0}));
        }
        if (!b.far.empty()) {
            const auto* far=MeshCollisionLibrary::get(b.far);
            assert(mesh->triangles.size()<2600 && far && far->triangles.size()<=700);
            assert(exterior(b.model)==&b.far);
        }
    }
#ifdef OUTLAND_DEV_TOOLS
    const auto file=std::filesystem::temp_directory_path()/("housewright-"+std::to_string(
        std::filesystem::file_time_type::clock::now().time_since_epoch().count())+".map");
    assert(creator::CreatorMapIO::save(region,file.string()));
    VerdaRegion reloaded(true);
    assert(creator::CreatorMapIO::load(reloaded,file.string()));
    std::filesystem::remove(file);
    int restored=0;
    for (const auto& town:reloaded.settlements()) for (const auto& a:town.assets) {
        assert(!installed(a.model_path));
        for (const auto& b:buildings) if (a.model_path==b.original && prior.contains(a.id) && prior.at(a.id)==b.original)
            ++restored;
    }
#ifdef OUTLAND_GARDEN_HOUSES
    assert(restored>=789);  // Highland camps are added at run time.
#endif
#endif
}
