#include "outland/game/waterfront/Harbour.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <cmath>
namespace outland::game::waterfront {
std::string display_model(const std::string& source) {
    constexpr std::string_view prefix="assets/verda/city/suda/";
    if (source.starts_with(prefix)) {
        const auto file=source.substr(prefix.size());
        if (file=="fishing_quay.glb" || file=="rowing_boats.glb" || file=="trawler_blue.glb" ||
            file=="trawler_yellow.glb" || file=="trawler_green.glb") return "assets/waterfront/"+file;
    }
    return source;
}
Vector3 mooring(const std::string& path, Vector3 at, float time) {
    if (!path.starts_with("assets/waterfront/") || path.ends_with("fishing_quay.glb")) return at;
    const float phase=time*1.4F+.27F*at.x+.1F*at.z;
    at.y=world::layout::sea_level-(path.ends_with("rowing_boats.glb") ? .3F : 1.5F)
        +.055F*std::sin(phase)+.025F*std::sin(phase*1.73F);
    return at;
}

void activity(Vector3 camera, float time, characters::CharacterRenderer& actors,
              const characters::AnimationController& idle) {
    using namespace world::layout;
    constexpr float surface=sea_level+.035F;
    if (std::abs(camera.z-suda_quay_z1)>80 || camera.x<suda_quay_x0-45 || camera.x>suda_quay_x1+45) return;
    const auto nearby=[camera](float x,float z,float range) {
        const float dx=camera.x-x, dz=camera.z-z, dy=camera.y-surface;
        return dx*dx+dy*dy+dz*dz<range*range;
    };
    // Broken foam streaks wash along the stone face. Limit the span to
    // nearby water and let the colour fall away before the distance cutoff.
    for (float x=suda_quay_x0+1; x<suda_quay_x1-1; x+=1.6F) {
        if (!nearby(x,suda_quay_z1,34)) continue;
        const float phase=x*.7F+time*1.6F;
        const float wave=.5F+.5F*std::sin(phase);
        const float z=suda_quay_z1+.14F+.19F*wave;
        const float fade=1-std::abs(camera.x-x)/34;
        const Color foam=Fade(Color{196,238,230,255},fade*(.2F+.52F*wave));
        DrawTriangle3D({x,surface,z},{x+.4F,surface,z+.11F},{x+.4F+wave,surface,z+.04F},foam);
    }
    // The line follows the animated grip, even as the angler lifts the rod.
    const auto angler=[&](float x,const std::string& id) {
        if (!nearby(x,suda_quay_z1,48)) return;
        characters::BodyPose pose;
        pose.hold=characters::BodyHold::Rod;
        pose.aim_pitch=.27F+.08F*std::sin(time*1.2F+x);
        characters::HeldGun hand;
        actors.draw(id,{x,suda_quay_height,suda_quay_z1-.65F},0,1,&idle,pose,&hand);
        if (!hand.held) return;
        Vector3 tip{hand.grip.x+2.7F*hand.aim.x,hand.grip.y+2.7F*hand.aim.y,hand.grip.z+2.7F*hand.aim.z};
        Vector3 bob{x+.45F,surface+.04F*std::sin(time*3+x),suda_quay_z1+6};
        DrawCylinderEx(hand.grip,tip,.032F,.012F,5,{79,56,35,255});
        DrawLine3D(tip,bob,{230,244,248,165});
        DrawSphereEx(bob,.075F,4,6,ORANGE);
    };
    static const std::string west="character_02",east="character_07";
    angler(159,west);
    angler(194,east);

    // A school tracks an ellipse. Only the backs break the water between jumps.
    for (float centre:{159.F,194.F,225.F}) {
        const float offshore=suda_quay_z1+11;
        if (!nearby(centre,offshore,42)) continue;
        for (int i=0;i<6;++i) {
            const float phase=time*.43F+centre-.18F*i;
            const float x=centre+4*std::cos(phase),z=offshore+2*std::sin(phase)+.5F*(i%3);
            const float cycle=std::fmod(time+centre+1.8F*i,12.F);
            const float t=std::min(cycle/.63F,1.F);
            const float y=sea_level-.046F+3.2F*t*(1-t)+.022F*std::sin(7*phase);
            const float dx=-.22F*std::sin(phase), dz=.11F*std::cos(phase);
            const float dy=t<1 ? .15F*(1-2*t) : 0;
            Vector3 tail{x-dx,y-dy,z-dz}, head{x+dx,y+dy,z+dz};
            DrawCylinderEx(tail,{x,y,z},.018F,.096F,5,{35,92,101,255});
            DrawCylinderEx({x,y,z},head,.096F,.022F,5,{116,169,174,255});
            if (cycle>.63F && cycle<1.6F) {
                const float age=cycle-.63F, impact=phase-.43F*age;
                DrawCircle3D({centre+4*std::cos(impact),surface,offshore+2*std::sin(impact)+.5F*(i%3)},
                    .12F+.64F*age,{1,0,0},90,Fade(WHITE,.7F*(1-age)));
            }
        }
    }
}

void oars(float scale, Stroke phase) {
    for (float side:{-1.F,1.F}) {
        // Fixed rowlock and a rigid shaft. The blade dips on the power stroke.
        const auto point=[&](float distance,float edge=0.F) -> Vector3 {
            const auto p=shaft(phase,side,distance,edge);
            return {scale*p.x,scale*p.y,scale*p.z};
        };
        DrawCylinderEx({side*.8F*scale,.43F*scale,-.05F*scale},point(0),.036F,.036F,6,GRAY);
        constexpr Color oak{155,94,48,255}, blade{201,139,68,255};
        DrawCylinderEx(point(-.67F),point(1.64F),.027F*scale,.033F*scale,6,oak);
        const auto a=point(1.6F,-.065F),b=point(1.6F,.065F),c=point(2.08F,.12F),d=point(2.08F,-.12F);
        DrawTriangle3D(a,b,c,blade);
        DrawTriangle3D(c,d,a,blade);
        DrawTriangle3D(c,b,a,blade);
        DrawTriangle3D(a,d,c,blade);
    }
}
}
