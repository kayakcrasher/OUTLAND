#include "outland/game/stairs/Steps.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::stairs {
using world::physics::WorldCollision;
namespace {
bool riser(float height) {
    const float h=std::abs(height);
    return h>=.145F && h<=.235F;
}
float distance(Vector3 a,Vector3 b) {return std::hypot(a.x-b.x,a.z-b.z);}
}

Vector3 walk(Vector3 start,Vector3 goal,const world::VerdaRegion& region,bool on_flight) {
    // The native walk and sprint speeds are 6 and 10 m/s. Take shorter
    // strides on flights. Keep the original collision and door policy.
    const float pace=on_flight ? .22F : 1.F;
    const float dx=(goal.x-start.x)*pace,dz=(goal.z-start.z)*pace;
    const int parts=std::clamp(static_cast<int>(std::ceil(std::hypot(dx,dz)/.20F)),1,8);
    Vector3 p=start;
    for(int i=0;i<parts;++i) {
        const Vector3 next{p.x+dx/parts,p.y,p.z+dz/parts};
        p=WorldCollision::resolve_player_body(p,next,start.y-1,region,.45F);
        // The normal terrain pass owns vertical movement. Once we've reached
        // a riser let that pass settle the body before any further stride.
        if(i+1<parts && riser(WorldCollision::ground_height(p,start.y-1,region)-(start.y-1))) break;
    }
    return p;
}

void Motion::update(Vector3 before,Vector3 now,float dt,bool walking) {
    const float travel=distance(now,before),dy=now.y-before.y;
    if(!walking || travel>.55F || std::abs(dy)>.26F || !std::isfinite(travel+dy+dt)) {
        *this={};
        return;
    }
    if(valid && (distance(before,last)>.15F || std::abs(before.y-last.y)>.15F)) *this={};
    valid=true;last=now;
    const bool step=travel>.0001F && riser(dy);
    if(step) remaining=.39F;
    else remaining=std::max(0.F,remaining-travel);
    // Dampen only the view. Feet, hitboxes and collision stay on the mesh.
    eye=std::clamp((eye-(step ? dy : 0.F))*std::exp(-16.F*std::max(0.F,dt)),-.23F,.23F);
    close+=((remaining>0 ? 1.F : 0.F)-close)*(1.F-std::exp(-10.F*dt));
    if(remaining<=0) {phase=0;pace=0;return;}
    phase=std::fmod(phase+travel/.56F,1.F);
    pace=std::clamp(travel/std::max(dt,.0001F),0.F,1.F);
}

Feet Motion::sample(Vector3 body,float yaw,const world::VerdaRegion& region) const {
    if(!valid || remaining<=0 || distance(body,last)>.15F || std::abs(body.y-last.y)>.15F) return {};
    const float angle=phase*2*PI;
    const float reach=.14F*std::sin(angle);
    const float sn=std::sin(yaw),cs=std::cos(yaw);
    const float floor=body.y-1;
    const auto contact=[&](float forward,float side) {
        const Vector3 at{body.x+sn*forward+cs*side,body.y,body.z+cs*forward-sn*side};
        const float h=WorldCollision::ground_height(at,floor,region,.24F)-floor;
        return riser(h) ? h : 0.F;
    };
    const float left=contact(reach,-.105F),right=contact(-reach,.105F);
    const float swing=std::cos(angle);
    const float clearance=.115F*pace*swing*swing;
    return {reach,left+(swing>0 ? clearance : 0),right+(swing<0 ? clearance : 0),true};
}
}
