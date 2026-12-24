#pragma once
#include <algorithm>
#include <cmath>
#include <raylib.h>

namespace outland::game::waterfront {
struct Stroke { float reach, dip; };
inline Stroke stroke(float speed, float time) {
    const float effort=std::min(1.F,std::abs(speed)/1.6F);
    const float phase=time*4.F;
    return {effort*std::sin(phase)*(speed<0 ? -1.F : 1.F), effort*std::cos(phase)};
}
// Boat-local metres along a fixed-length shaft from its rowlock.
inline Vector3 shaft(Stroke phase,float side,float distance,float edge=0.F) {
    const float dz=-.37F*phase.reach, dy=-.28F-.15F*phase.dip;
    const float dx=side*std::sqrt(1-dz*dz-dy*dy);
    return {side*.8F+distance*dx-edge*dz,.59F+distance*dy,.10F+distance*dz+edge*dx};
}
}
