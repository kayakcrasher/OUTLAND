#pragma once
#include <raylib.h>
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::streetscape {
inline float ease(float t) {
    t=std::clamp(t,0.F,1.F);
    return t*t*(3-2*t);
}
struct Entry { Vector3 feet; float turn, sit, phase; };
inline Entry board(Vector3 seat,float width,float seconds) {
    const float phase=std::clamp(seconds/.72F,0.F,1.F);
    const float side=seat.x<0 ? -1.F : 1.F;
    const float sit=ease((phase-.18F)/.69F);
    const float in=ease((phase-.30F)/.70F);
    Vector3 start{side*(width*.5F+.32F),0,seat.z-.22F};
    auto p=Vector3Lerp(start,seat,in);
    p.y=seat.y*sit+.07F*std::sin(phase*PI);
    return {p,-side*(1-in)*1.33F,sit,phase};
}
struct Motion {
    Vector3 from{}, to{};
    float climb{}, duration{}, reach{}, support{}, crouch{};
    bool near_door{},previous_door{};
    void tick(float dt) {
        climb=std::max(0.F,climb-dt);
        reach=std::max(0.F,reach-dt);
        previous_door=near_door;near_door=false;
    }
    void door(Vector3 player,float yaw,Vector3 at,float open) {
        const float dx=at.x-player.x,dz=at.z-player.z;
        if(open<.98F && dx*std::sin(yaw)+dz*std::cos(yaw)>.45F &&
           std::abs(dx*std::cos(yaw)-dz*std::sin(yaw))<.85F) near_door=true;
    }
    void start_climb(Vector3 start,Vector3 end) {
        from=start;to=end;
        duration=climb=std::clamp(.48F+.12F*std::abs(end.y-start.y),.48F,.93F);
    }
    Vector3 climb_position(Vector3 feet) const {
        if(climb<=0 || duration<=0) return feet;
        const float t=1-climb/duration;
        auto p=Vector3Lerp(from,to,ease((t-.12F)/.88F));
        p.y=from.y+(to.y-from.y)*ease(t/.75F)+.32F*std::sin(PI*t);
        return Vector3Add(p,Vector3Scale(Vector3Subtract(feet,to),ease(t)));
    }
    void stance(float dt,bool low,bool steady) {
        const float weight=1-std::exp(-16.F*dt);
        crouch+=((low ? 1.F : 0.F)-crouch)*weight;
        support=steady ? std::min(1.F,support+dt*5) : 0;
    }
};
inline bool supported(bool crouched,bool aimed,bool grounded,float movement,bool low_hit,bool eye_hit) {
    return crouched && aimed && grounded && movement<.12F && low_hit && !eye_hit;
}
inline float cover_bonus(bool under_fire,int loaded,float reload) {
    if(!loaded || reload>0) return .85F;
    return under_fire && loaded<=3 ? .44F : 0.F;
}
void parcel(Vector3 centre,Vector3 aim,bool pizza);
}
