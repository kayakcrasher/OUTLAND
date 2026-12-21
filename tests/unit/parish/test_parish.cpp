#include "outland/game/parish/Parish.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include <cassert>
#include <cmath>
using namespace outland;
using namespace game::parish;
int main(){
    world::VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    game::life::LifeSimulation life;
    life.build(region,nullptr);
    auto map=game::culture::build_signage(region,life.island());
    auto churches=game::culture::find_churches(region);
    assert(churches.size()==8);
    for(const auto& c:churches){
        bool b=c.denomination==game::culture::Denomination::Baptist;
        auto board=plaque(c);
        auto distance=[](Vector3 p,Vector3 q){return std::hypot(p.x-q.x,p.z-q.z);};
        int found=0;
        for(auto& s:map.signs) if(distance(s.position,board.position)<.01F) {
            assert(s.front.size()==3 && s.front.back().text.find(c.saint)!=std::string::npos);
            ++found;
        }
        assert(found==1);
        const float depth=b?9:8;
        float x=distance(board.position,at(c,0,0,-depth-.09F));
        assert(x-board.max_width/2>2 && x+board.max_width/2<(b?5:4));
        assert(nearby(c,at(c,3,1.2F,-depth-1))==Visit::Notice);
        assert(nearby(c,at(c,0,1.2F,-depth))==Visit::None);
        assert(nearby(c,at(c,3,1.2F,-depth+1))==Visit::None);
        assert(nearby(c,b?at(c,0,1.2F,4):at(c,-2,1.2F,-4))==(b?Visit::Bible:Visit::Candle));
        for(int i=0;i<(b?14:16);++i){
            auto p=guest(c,i);
            const float z=(p.x-c.centre.x)*std::sin(c.yaw*DEG2RAD)+(p.z-c.centre.z)*std::cos(c.yaw*DEG2RAD);
            assert(z<-(depth-(b?.925F:1.15F)) && -z<distance(c.centre,c.door));
            for(int j=0;j<i;++j) assert(distance(p,guest(c,j))>1.F);
        }
    }
}
