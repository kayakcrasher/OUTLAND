#ifdef NDEBUG
#undef NDEBUG
#endif
#include "outland/game/workshop/Shop.hpp"
#include "outland/game/vehicles/EngineSynth.hpp"
#include "outland/world/MotorTrade.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <cassert>
#include <cstdio>
using namespace outland;
using namespace game::workshop;
namespace autos=game::autos;
int main(){
    std::array<bool,13> seen{};
    for(auto index:performance) seen.at(index)=true;
    for(auto index:styling) seen.at(index)=true;
    for(auto v:seen) assert(v);
    for(bool rig:{false,true}) for(int i=0;i<5;++i){
        autos::Mods m;
        m.paint=4;m.rims=2;m.bumper=1;m.horn=1;m.tank=rig?2:0;
        auto q=quote(m,rig,i);
        assert(autos::valid(q.mods));
        assert(q.mods.paint==4 && q.mods.rims==2 && q.mods.bumper==1 && q.mods.horn==1 && q.mods.tank==m.tank);
        assert(!q.mods.engine || autos::engines[q.mods.engine].diesel==rig);
        assert(q.changes.size()<=6);
        auto repeat=quote(q.mods,rig,i);
        assert(repeat.price==0 && repeat.changes.empty());
        assert(quote(q.mods,rig,4).mods==m);
        autos::Mods loaded;
        assert(autos::parse(autos::serialise(q.mods),loaded) && loaded==q.mods);
        autos::OwnedCar saved, restored;
        saved.definition=rig?"semi":"sedan"; saved.mods=q.mods;
        assert(autos::parse(autos::serialise(saved),restored) && restored.mods==q.mods);
        Car c;
        autos::apply(q.mods,c);
        assert(autos::mods_of(c)==q.mods);
        if(i==1) assert(c.slope>=14 && c.ride>0);
        if(i==3) assert(c.brakes>1.4F && c.power>2);
        if(i!=4) assert(q.price>0);
    }
    auto m=autos::Mods{};
    auto street=quote(m,false,0);m.engine=1;
    assert(quote(m,false,0).price==street.price-autos::engines[1].price);
    assert(game::vehicles::engine_profile("sedan",10).turbo>.9F);
    assert(game::vehicles::engine_profile("semi",11).diesel);
    Car c;c.health=80;c.engine=55;c.tires[0]=0;
    assert(cost(c,0)==540 && cost(c,1)==120 && cost(c,2)==270 && cost(c,3)==150);
    repair(c,2);assert(c.engine==100 && c.health==80 && c.tires[0]==0);
    repair(c,3);assert(c.tires[0]==100 && c.health==80);
    repair(c,0);assert(cost(c,0)==0);
    world::physics::MeshCollisionLibrary::add_root(".");
    auto mesh=world::physics::MeshCollisionLibrary::get(world::motor::mechanic_model);
    assert(mesh && mesh==world::physics::MeshCollisionLibrary::get(model));
    for(float x:world::motor::mechanic_bays) for(int j=0;j<42;++j)
        assert(!mesh->sphere_blocked({x,1.45F,-7+j*.25F},1.25F));
    assert(!mesh->sphere_blocked({6.35F,1,-1},.35F));
    puts("Workshop: packages, parts, audio profiles, saves, service and bay clearance passed");
}
