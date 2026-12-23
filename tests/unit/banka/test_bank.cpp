#include "outland/game/banka/Bank.hpp"
#include "outland/game/banka/Glow.hpp"
#include "outland/game/combat/CombatWorld.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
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
    // Nothing of the city's stands before the name on the portico.
    CHECK(clear_front(region)==2 && clear_front(region)==0);
    // Down in the vault a line of sight (the camera's, a shot's) is clear of the ground above it, and
    // stops at the vault's floor; outside, the street is as solid as ever.
    {
        game::combat::CombatWorld sight(region);
        const Vector3 a=site.world_point({0,-3.3F,2}),b=site.world_point({0,-3.3F,-3});
        CHECK(in_vault(a.x,a.z) && !sight.trace_segment(a,b,false,false,false).hit());
        const Vector3 below=site.world_point({0,-6.3F,2});
        CHECK(sight.trace_segment(a,below,false,false,false).hit());
        const Vector3 street=site.world_point({0,1,-16}),under=site.world_point({0,-2,-16});
        CHECK(!in_vault(street.x,street.z) && sight.trace_segment(street,under,false,false,false).hit());
    }
    // Every floor's walls hold a walker in, the vault's too (all of it is under the bank's foot).
    for(const int level:{0,2,3}) for(int way=0;way<8;++way) {
        const float turn=static_cast<float>(way)*PI/4,across=std::sin(turn),along=std::cos(turn);
        Vector3 local{0,floors[level],0},p=site.world_point(local);
        for(int stride=0;stride<120;++stride) {
            const Vector3 to=site.world_point({local.x+across*.15F,0,local.z+along*.15F});
            p=WorldCollision::resolve_player_body({p.x,p.y+1,p.z},{to.x,p.y+1,to.z},p.y,region,.45F);
            p.y=WorldCollision::ground_height(p,p.y-1,region);
            const Vector3 origin=site.world_point({0,0,0}),right=site.world_point({1,0,0}),ahead=site.world_point({0,0,1});
            local={(p.x-origin.x)*(right.x-origin.x)+(p.z-origin.z)*(right.z-origin.z),0,(p.x-origin.x)*(ahead.x-origin.x)+(p.z-origin.z)*(ahead.z-origin.z)};
        }
        CHECK(std::abs(local.x)<8.9F && std::abs(local.z)<8.9F && std::abs(p.y-site.world_point({0,floors[level],0}).y)<.1F);
    }
    // The rooms' own light: in every room, not on the roof or in the street, and none at the doorway.
    CHECK(site.lit(site.world_point({0,-3,0}))>.8F && site.lit(site.world_point({0,68,0}))>.8F);
    CHECK(site.lit(site.world_point({0,2,0}))>.5F && site.lit(site.world_point({0,2,0}))<.7F);
    CHECK(site.lit(site.world_point({0,2,-11.3F}))==0 && site.lit(site.world_point({0,2,-20}))==0 && site.lit(site.world_point({0,73,0}))==0);
    // After dark: rows of windows on every front, on the wall or just before it, fewer by night.
    const auto glow=[](const char* path,game::skyline::Shine (*find)(std::span<const float>,std::span<const float>,std::span<const float>)) {
        std::ifstream file(path,std::ios::binary);
        const std::string data((std::istreambuf_iterator<char>(file)),{});
        std::uint32_t json=0;
        std::memcpy(&json,data.data()+12,4);
        // (One mesh of positions, normals and texture places, four corners to a panel: tools/banka_build.py.)
        const std::string head=data.substr(20,json);
        const auto number=[&](std::size_t from,const char* key) {
            const auto at=head.find(std::string("\"")+key+"\":",from);
            return at==std::string::npos ? 0UL : std::strtoul(head.c_str()+at+std::strlen(key)+3,nullptr,10);
        };
        const auto accessors=head.find("\"accessors\""),views=head.find("\"bufferViews\""),attributes=head.find("\"attributes\"");
        const auto entry=[&](std::size_t list,std::size_t index) {
            std::size_t at=head.find('[',list)+1;
            int depth=0;
            for(std::size_t k=at,n=0;k<head.size();++k) {
                if(head[k]=='{' && depth++==0) {if(n==index) return k;++n;}
                if(head[k]=='}') --depth;
            }
            return std::string::npos;
        };
        const auto floats=[&](const char* name,int each) {
            const auto a=entry(accessors,number(attributes,name)),v=entry(views,number(a,"bufferView"));
            std::vector<float> out(number(a,"count")*static_cast<std::size_t>(each));
            std::memcpy(out.data(),data.data()+20+json+8+number(v,"byteOffset"),out.size()*4);
            return out;
        };
        const auto p=floats("POSITION",3),n=floats("NORMAL",3),t=floats("TEXCOORD_0",2);
        return find(p,t,n);
    };
    for(const char* k:{"1","2","3","4"}) {
        const auto s=glow(office_model(std::string("creator_city_concrete_office_kit")+k),office_shine);
        std::cout<<"office "<<k<<": "<<s.windows<<" windows, "<<s.always<<" corners all night\n";
        CHECK(s.windows==2*8*10+2*8*7 && s.each==12 && s.always>100);
        CHECK(s.at.size()==static_cast<std::size_t>(s.always+s.windows*s.each)*3 && s.uv.size()*3==s.at.size()*2 && s.colour.size()*3==s.at.size()*4);
        for(std::size_t c=0;c+2<s.at.size();c+=3) CHECK(std::abs(s.at[c])<15.1F && s.at[c+1]>0 && s.at[c+1]<33.4F && std::abs(s.at[c+2])<11.1F);
    }
    const auto night=glow(street,bank_shine);
    std::cout<<"bank: "<<night.windows<<" windows, "<<night.always<<" corners all night\n";
    CHECK(night.windows==4*(12*13+9*6) && night.always>30);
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
