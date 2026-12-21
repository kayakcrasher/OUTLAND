#include "outland/engine/junctions/Bank.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace outland::engine::junctions {
namespace hw=world::highways;
namespace {
constexpr float nearEdge=hw::paved_half+hw::verge;
constexpr float farEdge=hw::slip_offset-hw::slip_width/2-.2F;
constexpr float spacing=.5F;
constexpr float start=hw::roundabout_pad+.6F;
using world::terrain::TerrainHeight;
struct Curve {
    float radius,angle,sense;
    explicit Curve(const hw::Interchange& x):
        radius(std::hypot(x.at.x,x.at.z)),angle(std::atan2(x.at.z,x.at.x)),
        sense(x.at.x*x.ring_forward.z-x.at.z*x.ring_forward.x>0 ? 1.F : -1.F) {}
    Vector3 at(float along,float offset) const {
        const float a=angle+sense*along/radius;
        return {(radius+offset)*std::cos(a),0,(radius+offset)*std::sin(a)};
    }
};
// Linear interpolation on the actual 2 m terrain grid. Bound both choices
// of diagonal without promoting an entire cell to its highest corner.
float drawn(Vector3 p) {
    const float x=2*std::floor(p.x/2),z=2*std::floor(p.z/2);
    const float u=(p.x-x)/2,v=(p.z-z)/2;
    auto sample=TerrainHeight::sample;
    const float a=sample(x,z),b=sample(x+2,z),c=sample(x,z+2),d=sample(x+2,z+2);
    const float delta=d+a-b-c;
    return a+(b-a)*u+(c-a)*v+std::max(delta*std::min(u,v),delta*std::max(0.F,u+v-1));
}
void face(Vector3 a,Vector3 b,Vector3 c,Vector3 d,int shade) {
    rlColor4ub(shade,shade-3,shade-10,255);
    for (const auto& p:{a,b,c,a,c,d,a,c,b,a,d,c}) rlVertex3f(p.x,p.y,p.z);
}
}
Bank profile(const hw::Interchange& junction,float side,float lateral) {
    Curve curve(junction);
    Bank bank;
    for (float t=start;t<hw::slip_reach-10;t+=spacing) {
        Section row;
        const auto point=[&](float s){return curve.at(side*t,lateral*s);};
        const auto top=point(nearEdge),foot=point(farEdge);
        const float high=TerrainHeight::sample(top.x,top.z);
        row.base=TerrainHeight::sample(foot.x,foot.z);
        if (high-row.base<.4F) {
            if (!bank.empty()) break;
            continue;
        }
        for (int j=0;j<=12;++j) {
            const float u=j/12.F;
            auto p=point(nearEdge+u*(farEdge-nearEdge));
            const float grade=high+(row.base-high)*u;
            p.y=std::max(drawn(p),grade)+.135F+.19F*(1-u);
            row.surface[j]=p;
        }
        bank.push_back(row);
    }
    // Smooth the profile from above to keep the facing clear of the bank.
    const Bank raw=bank;
    for (std::size_t i=1;i+1<bank.size();++i)
        for (int j=0;j<=12;++j) {
            auto& y=bank[i].surface[j].y;
            y=std::max(y,(raw[i-1].surface[j].y+2*y+raw[i+1].surface[j].y)*.25F);
        }
    return bank;
}

void retaining(const hw::Interchange& junction,float side,float lateral,float ground,float ceiling) {
    const auto bank=profile(junction,side,lateral);
    if (bank.empty()) return;
    const Curve curve(junction);
    rlSetTexture(rlGetTextureIdDefault());
    rlBegin(RL_TRIANGLES);
    const auto cap=[&](std::size_t i,float edge,float dy) {
        auto p=curve.at(side*(start+spacing*i),lateral*(nearEdge+edge));
        p.y=bank[i].surface.front().y+dy;
        return p;
    };
    for (std::size_t i=0;i+1<bank.size();++i) {
        const auto& a=bank[i].surface;
        const auto& b=bank[i+1].surface;
        for (int j=0;j<12;++j) face(a[j],b[j],b[j+1],a[j+1],196-2*j);
        auto p=a.back(),q=b.back();
        p.y=bank[i].base-.35F;
        q.y=bank[i+1].base-.35F;
        face(a.back(),b.back(),q,p,156);
        // Continuous coping follows the same stations as the upper edge.
        for (float e:{-.24F,.24F})
            face(cap(i,e,-.24F),cap(i+1,e,-.24F),cap(i+1,e,.17F),cap(i,e,.17F),178);
        face(cap(i,-.24F,.17F),cap(i+1,-.24F,.17F),cap(i+1,.24F,.17F),cap(i,.24F,.17F),218);
    }
    for (std::size_t i:{std::size_t{0},bank.size()-1})
        face(cap(i,-.24F,-.24F),cap(i,.24F,-.24F),cap(i,.24F,.17F),cap(i,-.24F,.17F),175);
    // A single sloping wing at the abutment instead of metre-wide boxes.
    const auto wing=[&](int j,float back) {
        float u=j/12.F;
        auto p=curve.at(side*(start+back),lateral*(nearEdge+u*(farEdge-nearEdge)));
        p.y=std::min(ceiling,bank.front().surface[j].y+.12F);
        return p;
    };
    for(int j=0;j<12;++j) {
        auto a=wing(j,-.6F),b=wing(j+1,-.6F),c=a,d=b;
        c.y=d.y=ground-.5F;
        face(a,b,d,c,175);
        face(a,b,wing(j+1,0),wing(j,0),213);
    }
    rlEnd();
}
}
