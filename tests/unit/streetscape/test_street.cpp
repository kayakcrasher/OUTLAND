#include "outland/game/streetscape/Motion.hpp"
#include "outland/game/streetscape/Street.hpp"
#include "outland/game/combat/WeaponSystem.hpp"
#include <cassert>

using namespace outland::game::streetscape;
int main() {
    for(float side:{-1.F,1.F}) {
        Vector3 seat{.35F*side,.22F,.12F};
        assert(board(seat,2,0).feet.x*side>1);
        assert(board(seat,2,.4F).sit>0);
        const auto last=board(seat,2,.72F);
        assert(Vector3Distance(last.feet,seat)<.001F && last.turn==0 && last.sit==1);
    }
    Motion m;
    Vector3 end{2,1,0};
    assert(m.climb_position(end).x==2);
    m.start_climb({},end);
    assert(Vector3Length(m.climb_position(end))<.001F);
    m.tick(m.duration*.75F);
    assert(m.climb_position(end).y>1);
    m.tick(1);
    assert(Vector3Distance(m.climb_position(end),end)<.001F);
    m.door({},0,{0,0,-1},0);
    m.door({},0,{1,0,1},0);
    m.door({},0,{0,0,1},1);
    assert(!m.near_door);
    m.door({},0,{0,0,1},0);
    assert(m.near_door);
    m.tick(.01F);
    assert(m.previous_door && !m.near_door);
    Motion fast;
    m.stance(.2F,true,true);
    for(int i=0;i<20;++i) fast.stance(.01F,true,true);
    assert(std::abs(m.crouch-fast.crouch)<.0001F && m.support==1);
    m.stance(.01F,true,false);
    assert(m.support==0);
    assert(supported(true,true,true,0,true,false));
    assert(!supported(true,true,true,0,true,true));
    assert(!supported(true,true,true,.2F,true,false));
    assert(!supported(true,true,true,0,false,false));
    assert(cover_bonus(true,2,0)>cover_bonus(true,12,0));
    assert(cover_bonus(false,8,1)>cover_bonus(false,2,0));
    using namespace outland::game::combat;
    outland::world::VerdaRegion region;
    CombatWorld world(region);
    auto kick=[&](bool brace,bool grounded,float move) {
        WeaponSystem gun;
        WeaponInput input;
        input.fire=input.aim=input.crouched=true;
        input.grounded=grounded;input.braced=brace;input.movement=move;
        gun.update(.01F,input,{{70,100,70},{0,0,1}},world);
        assert(gun.events().shots==1);
        return gun.events().pitch_kick;
    };
    assert(kick(false,true,0)>0);
    assert(std::abs(kick(true,true,0)-.68F*kick(false,true,0))<.00001F);
    assert(kick(true,false,0)==kick(false,false,0));
    assert(kick(true,true,.5F)==kick(false,true,.5F));
    constexpr auto shop="assets/verda/city/main_street/main_street_red_12m_3st.glb";
    assert(district(shop,{5,0,0})==District::East);
    assert(district(shop,{655,0,0})==District::None);
    assert(seating(shop,{-105,.15F,-21.2F},180));
    assert(!seating(shop,{-105,.15F,-21.2F},0));
    assert(touches_seat(bench_x+1.25F,bench_z,.25F));
    assert(!touches_seat(0,bench_z,.25F));
    assert(!touches_seat(bench_x,bench_z+1.3F,.25F));
}
