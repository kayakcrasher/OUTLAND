#pragma once
#include <algorithm>
#include "outland/world/Highways.hpp"
#include <array>
#include <cmath>

namespace outland::engine::junctions {
using world::highways::Interchange;
constexpr int sides=180;
constexpr float step=2*PI/sides;
constexpr float outer=world::highways::roundabout_radius+world::highways::roundabout_width*.5F;
using Face=std::array<Vector3,4>;
bool entrance(const Interchange& j, Vector3 p);
void sector(const Interchange& j,float from,float to,unsigned texture,Color tint);
bool approach(const Face& face,float lift);

// Split a narrow road strip against the nearby sides of the same polygon
// that owns the circulating lane. Emit each outside fragment exactly once.
template<class Emit>
void outside(Vector3 centre,const Face& face,Emit emit) {
    std::array<Vector3,32> polygon{},rest{},out{};
    std::copy(face.begin(),face.end(),polygon.begin());
    int count=4;
    const float bearing=std::atan2(face[0].z-centre.z,face[0].x-centre.x);
    const int base=static_cast<int>(std::floor(bearing/step));
    // Longest band is one lane pair (7 m) on the 44 m boundary.
    for (int k=base-8;k<=base+8 && count>=3;++k) {
        const float a=(k+.5F)*step, nx=std::cos(a), nz=std::sin(a);
        auto distance=[&](Vector3 p){return (p.x-centre.x)*nx+(p.z-centre.z)*nz-outer*std::cos(step/2);};
        int n=0,m=0;
        Vector3 p=polygon[count-1];
        float d=distance(p);
        for (int i=0;i<count;++i) {
            const auto q=polygon[i];
            const float e=distance(q);
            if ((d>0)!=(e>0)) {
                const float t=d/(d-e);
                const Vector3 hit{p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),p.z+t*(q.z-p.z)};
                out[m++]=rest[n++]=hit;
            }
            if (e>0) out[m++]=q;
            else rest[n++]=q;
            p=q;
            d=e;
        }
        for (int i=2;i<m;++i) emit(out[0],out[i-1],out[i]);
        polygon=rest;
        count=n;
    }
}
}
