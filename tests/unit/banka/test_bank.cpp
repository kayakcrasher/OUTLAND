#include "outland/game/banka/Bank.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <iostream>
#include <map>

using namespace outland;
using namespace outland::game::banka;
using namespace outland::world::physics;

#define CHECK(c) do { if(!(c)) { std::cerr<<__LINE__<<" failed "<<#c<<"\n"; return 1; } } while(false)

int main() {
    world::VerdaRegion region;
    Bank site;
    CHECK(site.prompt({},Role::Visitor).empty());
    CHECK(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    site.locate(region);
    CHECK(site.found());
    std::map<std::string,int> offices;
    int unchanged=0;
    for(const auto& town:region.settlements()) for(const auto& a:town.assets) {
        if(a.model_path!=office) continue;
        if(auto skin=office_model(a.id)) {
            CHECK(std::abs(a.position.x)<200);
            ++offices[skin];
            auto mesh=MeshCollisionLibrary::get(skin);
            CHECK(mesh && mesh->triangles.size()<=400);
        } else {
            CHECK(std::abs(a.position.x)>200);
            ++unchanged;
        }
    }
    CHECK(offices.size()==4 && unchanged==1);
    for(auto& item:offices) CHECK(item.second==2);
    CHECK(!office_model("creator_city_concrete_office_kit10"));
    CHECK(model(48*48)==full && model(49*49)==street && model(156*156)==distant);
    auto* mesh=MeshCollisionLibrary::get(bank);
    CHECK(mesh && mesh==MeshCollisionLibrary::get(full));
    CHECK(mesh->triangles.size()<5000 && std::abs(mesh->min.y+5)<.001F);
    CHECK(MeshCollisionLibrary::get(street) && MeshCollisionLibrary::get(street)->triangles.size()<2500);
    CHECK(MeshCollisionLibrary::get(distant) && MeshCollisionLibrary::get(distant)->triangles.size()<300);
    auto clear=[&](Vector3 feet) {
        auto pos=feet;
        pos.y+=1;
        float ground=WorldCollision::ground_height(pos,feet.y,region);
        bool wall=WorldCollision::body_blocked(pos,feet.y,region,.45F);
        if(wall || std::abs(ground-feet.y)>.03F) {
            std::cerr<<feet.x<<" "<<feet.y<<" "<<feet.z<<" ground "<<ground<<" wall "<<wall<<"\n";
            return false;
        }
        return true;
    };
    for(int i=-46;i<=10;++i) CHECK(clear(site.world_point({0,.2F,i*.25F})));
    for(int i=0;i<4;++i) for(int j=0;j<4;++j) {
        if(i==j) continue;
        float x=((j>i ? j-1 : j)-1)*3.9F;
        auto feet=site.world_point({x,floors[i],4.6F});
        CHECK(clear(feet));
        CHECK(!site.prompt(feet,Role::Visitor).empty());
        site.use(feet,Role::Visitor);
        CHECK(site.riding() && site.prompt(feet,Role::Visitor).empty());
        int arrivals=0;
        Vector3 p{};
        for(int frame=0;frame<150 && site.riding();++frame) {
            if(!site.tick(1.F/60,p)) continue;
            CHECK(std::abs(p.y-site.world_point({0,floors[j],0}).y)<.001F);
            CHECK(clear(p) && site.prompt(p,Role::Visitor).empty());
            ++arrivals;
        }
        CHECK(arrivals==1 && !site.riding());
    }
    Vector3 counter=site.world_point({6,.2F,-1.4F}),file=site.world_point({0,66.2F,-2.3F});
    Vector3 box=site.world_point({0,-4.8F,-6.7F}),roof=site.world_point({0,71.2F,-3.7F});
    CHECK(clear(counter) && clear(file) && clear(box) && clear(roof));
    for(auto role:{Role::Police,Role::Gang}) {
        site.locate(region);
        CHECK(site.use(counter,Role::Visitor).reward==0);
        CHECK(site.use(box,role).message.empty());
        auto step=[&](Vector3 point){
            if(site.prompt(point,role).empty()) return -1;
            auto result=site.use(point,role);
            return result.message.empty() ? -1 : result.reward;
        };
        CHECK(step(counter)==0);
        CHECK(step(role==Role::Gang ? box : file)==0);
        CHECK(step(role==Role::Gang ? file : box)==0);
        CHECK(step(role==Role::Gang ? roof : counter)==(role==Role::Gang ? 180 : 150));
        CHECK(site.use(roof,role).reward==0 && step(counter)==0);
        CHECK(site.prompt(box,role).empty());
    }
    site.use(site.world_point({0,.2F,4}),Role::Visitor);
    CHECK(site.riding());
    site.interrupt();
    CHECK(!site.riding());
    std::cout<<"Banko de Verda: eight offices, four floors, twelve rides, two cases passed\n";
}
