#include "outland/engine/junctions/Surface.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <rlgl.h>

namespace outland::engine::junctions {
namespace hw=world::highways;
namespace {
void vertex(Vector3 p) {
    // World-space asphalt continues through every mouth without restarting
    // the texture at each short spoke segment.
    rlTexCoord2f(p.x/14,p.z/7);
    rlVertex3f(p.x,p.y,p.z);
}
float radius(Vector3 p,Vector3 c) {return std::hypot(p.x-c.x,p.z-c.z);}
}

bool entrance(const Interchange& j,Vector3 p) {
    const float dx=p.x-j.at.x,dz=p.z-j.at.z;
    if (std::abs(dx*j.outward.z-dz*j.outward.x)<9.5F) return true;
    for (const auto& slip:j.slips) {
        const auto& line=slip.points;
        if (line.size()<2) continue;
        const auto a=slip.off ? line.back() : line.front();
        const auto b=slip.off ? line[line.size()-2] : line[1];
        const float x=b.x-a.x,z=b.z-a.z;
        if (radius(p,a)<15 && std::abs((p.x-a.x)*z-(p.z-a.z)*x)<(hw::slip_width/2+1)*std::hypot(x,z)) return true;
    }
    return false;
}

bool approach(const Face& face,float lift) {
    for (const auto& j:hw::interchanges()) {
        if (std::abs(face[0].x-j.at.x)>58 || std::abs(face[0].z-j.at.z)>58) continue;
        const float r=radius(face[0],j.at);
        if (r<30 || r>49) continue;
        const float level=world::terrain::TerrainHeight::sample(j.at.x,j.at.z);
        if (face[0].y>level+3) continue; // bridge overhead
        Face surface=face;
        for (auto& p:surface) {
            const float d=radius(p,j.at);
            if (d<=hw::roundabout_pad && lift>=.089F)
                p.y=level+(lift<.099F ? .1F : lift);
        }
        outside(j.at,surface,[](Vector3 a,Vector3 b,Vector3 c){vertex(a);vertex(b);vertex(c);});
        return true;
    }
    return false;
}

void sector(const Interchange& j,float from,float to,unsigned texture,Color tint) {
    const int begin=std::lround(std::min(from,to)/step),end=std::lround(std::max(from,to)/step);
    const float level=world::terrain::TerrainHeight::sample(j.at.x,j.at.z);
    auto point=[&](int i,float r,float dy) {
        const float a=((i%sides+sides)%sides)*step;
        return Vector3{j.at.x+r*std::cos(a),level+dy,j.at.z+r*std::sin(a)};
    };
    auto band=[&](int i,float inner,float edge,float dy) {
        const auto a=point(i,inner,dy),b=point(i,edge,dy),c=point(i+1,edge,dy),d=point(i+1,inner,dy);
        vertex(a);vertex(c);vertex(b);
        vertex(a);vertex(d);vertex(c);
    };
    rlSetTexture(texture ? texture : rlGetTextureIdDefault());
    rlBegin(RL_TRIANGLES);
    rlNormal3f(0,1,0);
    rlColor4ub(tint.r,tint.g,tint.b,255);
    constexpr float inside=outer-hw::roundabout_width;
    for (int i=begin;i<end;++i) band(i,inside,outer,.1F);
    rlEnd();
    rlSetTexture(rlGetTextureIdDefault());
    rlBegin(RL_TRIANGLES);
    rlColor4ub(232,232,226,255);
    for (int i=begin;i<end;++i) {
        band(i,inside+.3F,inside+.45F,.125F);
        if (!entrance(j,point(i,outer,0)) && !entrance(j,point(i+1,outer,0)))
            band(i,outer-.45F,outer-.3F,.125F);
    }
    rlEnd();
}
}
