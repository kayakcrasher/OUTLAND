#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/espera-tower/Tower.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace outland;
namespace et = world::espera_tower;
using world::physics::WorldCollision;
using world::physics::MeshCollisionLibrary;

int main(int argc, char** argv) {
    world::terrain::TerrainHeight::set_coastal_layout(true);
    world::VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    const auto world_point = [](float x,float y,float z) {
        return Vector3{et::site.x+x,et::site.y+y,et::site.z+z};
    };
    for (const auto& path : {et::model,et::distant}) {
        const auto* mesh=MeshCollisionLibrary::get(path);
        assert(mesh && mesh->knocked_out==0 && mesh->mesh_knocked_out.size()==1);
        assert(mesh->triangles.size() <= (path==et::model ? 8000U : 1500U));
        assert(std::abs(mesh->max.x-8)<.001F && std::abs(mesh->max.z-9)<.001F);
        assert(mesh->min.y==0 && std::abs(mesh->max.y-et::size.y)<.001F);
    }
    assert(!et::use_distant(false,40000) && !et::use_distant(true,10000) && et::use_distant(true,40000));
    const auto lobby=et::landing(et::Trip::Down), roof=et::landing(et::Trip::Up);
    assert(et::call(region,lobby)==et::Trip::None);
    auto& assets=region.runtime_settlements().front().assets;
    world::WorldAsset occupied;
    occupied.position=et::site;
    assets.push_back(occupied);
    assert(!et::install(region));
    assets.pop_back();
    assert(et::install(region));
    assert(!et::install(region));
    assert(et::call(region,lobby)==et::Trip::Up && et::call(region,roof)==et::Trip::Down);
    assert(et::call(region,world_point(4.5F,et::lobby,2.3F))==et::Trip::None);
    assert(!WorldCollision::vehicle_blocked(world_point(0,0,-19),region,1.3F));
    assert(!WorldCollision::vehicle_blocked(world_point(18,0,0),region,1.3F));
#ifdef OUTLAND_DEV_TOOLS
    if (argc>1) {
        assert(creator::CreatorMapIO::save(region,argv[1]));
        world::VerdaRegion reloaded(true);
        assert(creator::CreatorMapIO::load(reloaded,argv[1]));
        assert(et::call(reloaded,lobby)==et::Trip::None && et::install(reloaded));
        std::filesystem::remove(argv[1]);
        WorldCollision::invalidate_index();
    }
#else
    (void)argc; (void)argv;
#endif
    // Resolve every stride in map space. Reject blocked steps and unintended drops.
    Vector3 p=world_point(0,0,-10);
    const auto walk=[&](float x,float z,float floor) {
        Vector3 to=world_point(x,floor,z), start=p;
        int steps=static_cast<int>(std::ceil(std::hypot(to.x-p.x,to.z-p.z)/.075F));
        for(int j=1;j<=steps;++j) {
            const float t=float(j)/steps;
            Vector3 goal{start.x+t*(to.x-start.x),p.y,start.z+t*(to.z-start.z)};
            auto next=WorldCollision::resolve_body_movement(p,goal,p.y,region,.45F);
            next.y=WorldCollision::ground_height(next,p.y,region);
            if(std::hypot(goal.x-next.x,goal.z-next.z)>.01F || std::abs(p.y-next.y)>.21F) {
                std::cerr<<"Blocked or dropped at "<<p.x-et::site.x<<" "<<p.y-et::site.y<<" "<<p.z-et::site.z
                         <<" toward "<<x<<","<<z<<" next height "<<next.y-et::site.y<<"\n";
                std::exit(1);
            }
            p=next;
        }
        assert(std::abs(p.y-to.y)<.025F);
    };
    walk(0,.7F,et::lobby);
    walk(4.5F,1,et::lobby);
    assert(et::call(region,p)==et::Trip::Up);
    for (int i=0;i<11;++i) {
        float y=et::lobby+i*et::pitch;
        if(i>0) for (float side : {-1.F,1.F}) {
            walk(side*3.45F,.75F,y);
            walk(side*3.45F,-7.31F,y);
            assert(WorldCollision::body_blocked(world_point(3.45F*side,y,-8.49F),p.y,region,.32F));
            walk(side*3.45F,.75F,y);
            assert(et::call(region,world_point(4.5F,y,1))==et::Trip::None);
        }
        walk(-1.15F,.75F,y);
        walk(-1.15F,5.86F,y+1.8F);
        walk(1.15F,5.86F,y+1.8F);
        walk(1.15F,.75F,y+et::pitch);
    }
    walk(4.5F,1,et::terrace);
    assert(et::call(region,p)==et::Trip::Down);
    walk(0,0,et::terrace);
    walk(0,-7.2F,et::terrace);
    walk(0,0,et::terrace);
    for (int i=11;i>0;--i) {
        float y=et::lobby+i*et::pitch;
        walk(1.15F,.75F,y);
        walk(1.15F,5.86F,y-1.8F);
        walk(-1.15F,5.86F,y-1.8F);
        walk(-1.15F,.75F,y-et::pitch);
    }
    walk(0,.75F,et::lobby);
    walk(0,-10,0);
    std::cout<<"Espera Strando: lobby, 20 rooms and balconies, lookout, 220 risers each way and express lift calls passed\n";
}
