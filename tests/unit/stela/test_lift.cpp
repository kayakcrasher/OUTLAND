#include "outland/game/stela/Lift.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <iostream>
#include <cmath>
using namespace outland;
using namespace outland::game;
using namespace outland::game::stela;
#define CHECK(condition) do { if(!(condition)) {std::cerr<<__LINE__<<" failed "<<#condition<<"\n";return 1;} } while(false)

int main() {
    using world::physics::MeshCollisionLibrary;
    economy::Penthouse tower;
    Lift lift;
    CHECK(!lift.open(tower,landing(0)));
    world::VerdaRegion region;
    CHECK(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    CHECK(tower.locate(region));
    const auto* mesh=MeshCollisionLibrary::get(economy::Penthouse::model);
    CHECK(mesh && mesh==MeshCollisionLibrary::get(detail));
    const auto* skyline=MeshCollisionLibrary::get(distant);
    CHECK(skyline && skyline!=mesh && skyline->triangles.size()<1300);
    CHECK(mesh->triangles.size()<54000 && mesh->triangles.size()>40000);
    CHECK(std::abs(mesh->max.y-86.2F)<.01F && std::abs(skyline->max.y-mesh->max.y)<.01F);
    CHECK(!use_distant(false,40000) && !use_distant(true,32400) && use_distant(true,32401));
    CHECK(floor_at(tower,tower.to_world(economy::Penthouse::bed))==-1);
    CHECK(floor_at(tower,tower.to_world(landing(17)))==-1);
    CHECK(floor_at(tower,tower.to_world({0,1.8F,-4.55F}))==-1);
    CHECK(floor_at(tower,tower.to_world({0,.25F,-2.8F}))==-1);

    for(int i=0;i<floors;++i) {
        auto p=landing(i);
        auto world=tower.to_world(p);
        CHECK(floor_at(tower,world)==i && tower.inside(world)==(i==16));
        float y=0;
        CHECK(mesh->floor_below(p.x,p.z,p.y+.35F,y) && std::abs(y-p.y)<.02F);
        for(float h:{.45F,1.F,1.65F}) {
            for(float dz:{0.F,-.5F,-1.F})
                CHECK(!mesh->sphere_blocked({p.x,p.y+h,p.z+dz},.35F));
            CHECK(mesh->sphere_blocked({p.x,p.y+h,-3.25F},.35F));
        }
        CHECK(lift.open(tower,world));
        lift.choose(i);
        CHECK(!lift.active());
        for(int j=0;j<floors;++j) {
            if(i==j) continue;
            CHECK(lift.open(tower,world));
            lift.choose(j);
            lift.choose(i); // A second tap cannot redirect a ride.
            int events=0;
            for(int tick=0;tick<240 && lift.active();++tick) {
                const int arrival=lift.advance(1.F/60);
                if(arrival>=0) {CHECK(arrival==j); ++events;}
            }
            CHECK(!lift.active() && events==1);
        }
    }
    CHECK(lift.open(tower,tower.to_world(landing(16))));
    lift.choose(0);
    lift.close();
    CHECK(!lift.active() && lift.advance(5)==-1);
    std::cout<<"Stela Turo: all 17 landings and 272 trips passed\n";
}
