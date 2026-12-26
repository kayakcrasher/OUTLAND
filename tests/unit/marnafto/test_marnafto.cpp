#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/game/marnafto/Pump.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/economy/Economy.hpp"
#ifdef OUTLAND_MARNAFTO_COUNTER_TEST
#include "outland/game/counters/Staff.hpp"
#endif
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cassert>
#include <cstdio>

using namespace outland;
using namespace game::marnafto;
using world::physics::WorldCollision;

int main() {
    assert(quote(0,200,0).paid==120 && quote(0,200,0).fuel==1);
    assert(quote(.5F,5,0).paid==5 && std::abs(quote(.5F,5,0).litres-2.5F)<.001F);
    assert(!quote(1,200,0).paid && !quote(.95F,200,1).paid && !quote(0,39,2).paid);
    assert(!quote(0,0,0).paid && !quote(.7F,100,2).paid && !quote(.7F,100,-1).paid);
    for (int n:{1,2}) {
        const auto q=quote(.12F,100,n);
        assert(q.paid==n*20 && std::abs(q.litres-n*10)<.001F);
    }
    world::physics::MeshCollisionLibrary::add_root(".");
    const auto* mesh=world::physics::MeshCollisionLibrary::get(world::motor::gas_model);
    assert(mesh && mesh==world::physics::MeshCollisionLibrary::get(model));
    assert(mesh->source_min.x==-12 && mesh->source_max.x==12);
    assert(mesh->source_min.z==-11 && mesh->source_max.z==11);
    assert(std::abs(mesh->source_max.y-6.2F)<.01F && mesh->triangles.size()<=3500);
    world::VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
#ifdef OUTLAND_MARNAFTO_COUNTER_TEST
    const auto island=game::life::build_island(region,nullptr);
    game::economy::Economy economy;
    economy.build(island.places);
    const auto staff=game::counters::assign(economy,island.places,region);
#endif
    game::vehicles::VehicleRegistry types;
    std::string error;
    assert(types.load("assets/verda/vehicles/vehicle_manifest.tsv",error));
    game::vehicles::VehicleSystem cars(types);
    int stations=0;
    for(const auto& site:world::motor::sites(region)) {
        if(site.kind!=world::motor::Kind::Gas) continue;
        ++stations;
        const auto at=[&](float x,float z,float y=.16F){return site.to_world({x,y,z});};
        for(float s:{-1.F,1.F}) {
            for(float x:{1.34F*s,5.85F*s}) {
                for(int j=-40;j<=6;++j) {
                    const float z=j*.25F;
                    if(WorldCollision::vehicle_blocked(at(x,z,.07F),region,.98F)) {
                        std::fprintf(stderr,"%s blocked at %.2f %.2f\n",site.asset.c_str(),x,z);
                        assert(false);
                    }
                }
                for(float z:{-7.02F,-.98F}) {
                    for (auto id:{"truck","sedan"}) {
                        if(!cars.fits(region,at(x,z,.06F),site.yaw,id)) {
                            std::fprintf(stderr,"%s %s at %.2f %.2f\n",site.asset.c_str(),id,x,z);
                            assert(false);
                        }
                    }
                    assert(world::motor::at_pump(site,at(x,z)));
                    assert(pump(site.to_local(at(x,z)))==(s<0?1:3)+(z>-4));
                    assert(WorldCollision::vehicle_blocked(at(3.5F*s,z),region,.6F));
                }
            }
        }
        assert(!world::motor::at_pump(site,at(0,-4)) && !world::motor::at_pump(site,at(3,7)));
        assert(!world::motor::at_pump(site,at(2,-5,8)) && !world::motor::at_pump(site,at(-5,-10.5F)));
        auto clear=[&](float x,float z) {
            const auto p=at(x,z);
            if(WorldCollision::body_blocked(p,p.y,region,.42F)) {
                std::fprintf(stderr,"%s aisle %.2f %.2f\n",site.asset.c_str(),x,z);
                assert(false);
            }
        };
        for(int i=0;i<32;++i) clear(0,2+i*.23F);
        for(int i=0;i<20;++i) {
            clear(i*.19F,7.7F);
            clear(-i*.16F,9.18F);
        }
        clear(3.6F,10);
#ifdef OUTLAND_MARNAFTO_COUNTER_TEST
        const auto* shop=game::counters::serve(economy,staff,at(3.6F,7.7F),{});
        assert(shop);
        const auto clerk=site.to_local(staff[shop-economy.shops().data()].feet);
        assert(std::abs(clerk.x-3.6F)<.01F && std::abs(clerk.z-10)<.01F);
#endif
    }
    assert(stations==7);
}
