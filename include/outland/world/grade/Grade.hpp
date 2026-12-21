#pragma once
#include <algorithm>
#include <cmath>

namespace outland::world::grade {
// First Verda highway post. Local u points down the carport, v toward the road.
constexpr float x0=509.797F,z0=-36.408F,level=1.72F;
constexpr float c=-.88025F,s=-.47451F;

inline float finish(float x,float z,float ground) {
    const float dx=x-x0,dz=z-z0;
    if (std::abs(dx)>40 || std::abs(dz)>40) return ground;
    const float u=c*dx-s*dz,v=-s*dx-c*dz;
    // Leave the paved shoulder untouched. Allow a wider cut behind the building.
    const float t=std::max({0.F, (std::abs(u-3)-10)/15,(-6-v)/15,(v-6)/3.7F});
    if (t>=1) return ground;
    return level+(ground-level)*t*t*(3-2*t);
}
}
