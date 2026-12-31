#include "outland/game/counters/Staff.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace outland;

int main() {
    world::VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region,"maps/verda_world.map"));
    game::life::LifeSimulation life;
    life.build(region,nullptr);
    game::economy::Economy economy;
    economy.build(life.places());
    auto staff=game::counters::assign(economy,life.places(),region);
    assert(staff.size()==economy.shops().size() && staff.size()>=74);   // (79 before Kajstrato's terraces kept five as flats, BUG-018)
    int mapped=0,existing=0,bars=0;
    for(std::size_t i=0;i<staff.size();++i) {
        const auto& w=staff[i];
        const auto& shop=economy.shops()[i];
        mapped+=w.mapped;
        existing+=w.existing;
        auto at=w.feet;
        assert(game::counters::serve(economy,staff,at,{})==&shop);
        assert(!game::counters::serve(economy,staff,at,[](Vector3){return false;}));
        if(shop.kind!="pub" || !w.mapped || w.existing) continue;
        if(std::hypot(at.x-shop.inside.x,at.z-shop.inside.z)<2.F) continue; // quay window
        ++bars;
        at.x+=2.8F*std::sin(w.yaw*DEG2RAD);
        at.z+=2.8F*std::cos(w.yaw*DEG2RAD);
        assert(std::hypot(at.x-shop.inside.x,at.z-shop.inside.z)>3.4F);
        assert(game::counters::serve(economy,staff,at,[&](Vector3 head){
            return head.y>at.y+1.1F;
        })==&shop);
        at.y+=3;
        assert(game::counters::serve(economy,staff,at,{})!=&shop);
        assert(game::counters::serve(economy,staff,shop.door,{})!=&shop);
    }
    printf("%zu locations, %d mapped, %d existing, %d taverns\n",staff.size(),mapped,existing,bars);
    // Every shop has a place of its own to serve from; fourteen taverns: ten on corners, three on Main Streets,
    // one put together from the kit's walls.
    assert(bars==14 && existing==14 && mapped==static_cast<int>(staff.size()));
    // A robber finds the till where the cashier is (BUG-103: it was the middle of the room).
    const auto tills=game::counters::tills(economy,staff,life.places());
    assert(tills.size()==life.places().size());
    int away=0;
    for(std::size_t i=0;i<tills.size();++i) {
        const auto& p=life.places()[i];
        std::size_t shop=0;
        while(shop<economy.shops().size() && economy.shops()[shop].id!=p.id) ++shop;
        const Vector3 at=shop<staff.size() ? staff[shop].feet : p.interior;
        assert(tills[i].x==at.x && tills[i].z==at.z);
        away+=std::hypot(tills[i].x-p.interior.x,tills[i].z-p.interior.z)>4.5F;
    }
    printf("%d tills were out of reach of the counter\n",away);
    assert(away>0);
    const auto desks=game::counters::desks(staff);
    assert(desks.size()==13);   // ten kit rooms, three country sheds (the boat shed's is laid on with Fora Haveno)
}
