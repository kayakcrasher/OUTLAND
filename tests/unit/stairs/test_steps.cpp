#include "outland/game/stairs/Camera.hpp"
#include "outland/game/stairs/Steps.hpp"
#include "outland/characters/SkeletalGait.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <raymath.h>
#include <cassert>
#include <cstring>
#include <cmath>
#include <iostream>

using namespace outland::world;
using namespace outland::world::physics;
using namespace outland::characters;
using namespace outland::game::stairs;

static void pose_test() {
    BoneInfo bones[7]{};const char* names[]{"Hips","LeftUpLeg","LeftLeg","LeftFoot","RightUpLeg","RightLeg","RightFoot"};
    const int parents[]{-1,0,1,2,0,4,5};
    Transform bind[7]{};for(int i=0;i<7;++i){std::strcpy(bones[i].name,names[i]);bones[i].parent=parents[i];bind[i].rotation=QuaternionIdentity();bind[i].scale={1,1,1};}
    bind[0].translation={0,1,0};bind[1].translation={-.2F,1,0};bind[2].translation={-.2F,.5F,0};bind[3].translation={-.2F,0,0};
    bind[4].translation={.2F,1,0};bind[5].translation={.2F,.5F,0};bind[6].translation={.2F,0,0};
    Model model{};model.transform=MatrixIdentity();model.skeleton.boneCount=7;model.skeleton.bones=bones;model.skeleton.bindPose=bind;
    SkeletalGait gait;
    for(float rise:{-.2F,0.F,.2F}) {
        BodyPose body;
        body.steps={.14F,rise,0,true};
        assert(gait.sample(model,AnimationAction::Walk,.25,1.3F,0,body,0,1));
        const auto& p=gait.pose();
        assert(std::abs(p[3].translation.y-rise)<.001F);
        assert(std::abs(p[6].translation.y)<.001F);
        for(int i=1;i<7;++i)
            assert(std::abs(Vector3Distance(p[i].translation,p[parents[i]].translation)-
                Vector3Distance(bind[i].translation,bind[parents[i]].translation))<.0001F);
    }
}

static void round_trip(float speed,float dt,bool prototype) {
    VerdaRegion region(true);
    auto& b=region.runtime_settlements().emplace_back().assets.emplace_back();
    b.id="stairs";
    b.model_path=prototype ? "assets/stairs/switchback.glb" : "assets/verda/city/main_street/main_street_brown_12m_3st.glb";
    b.collision=true;
    b.size={40,90,40};
    b.position={0,100,0};
    WorldCollision::invalidate_index();
    const auto* mesh=MeshCollisionLibrary::get(b.model_path);
    assert(mesh);
    const float lane=prototype ? 1.8F : 1.3F;
    const float x=(prototype ? .9F : 5.05F)-(mesh->source_min.x+mesh->source_max.x)/2;
    const float z=(prototype ? 0.F : -7.5F)-(mesh->source_min.z+mesh->source_max.z)/2;
    const float near=z-.63F,far=z+.28F*18+.63F;
    if(prototype) {
        // The mid-landing must allow a turn while the upper landing
        // must prevent walking across its unoccupied lane into the void.
        const Vector3 edge{x,107.4F,z-.55F};
        const auto stop=WorldCollision::resolve_body_movement(edge,{x,edge.y,z-.25F},edge.y,region);
        assert(stop.z<z-.26F);
    }
    // At 20 FPS the normal sprint can reach the second tread in one frame.
    const Vector3 start{x,101.2F,z-.03F},goal{x,101.2F,z+.47F};
    const auto limited=walk(start,goal,region,false);
    assert(std::abs(WorldCollision::ground_height(limited,100.2F,region)-100.4F)<.01F);
    Motion m;
    Vector3 p{x,101.2F,near};
    int count=0,contacts=0;
    auto to=[&](float tx,float tz,float height) {
        for(int frame=0;frame<1000;++frame) {
            const float d=std::hypot(tx-p.x,tz-p.z);
            if(d<.005F) break;
            const float t=std::min(1.F,speed*dt/d);
            const auto old=p;
            p=walk(p,{p.x+t*(tx-p.x),p.y,p.z+t*(tz-p.z)},region,m.remaining>0);
            p.y=WorldCollision::ground_height(p,p.y-1,region)+1;
            m.update(old,p,dt,true);
            assert(std::abs(p.y-old.y)<.205F);
            if(std::abs(p.y-old.y)>.14F) {
                ++count;
                assert(m.remaining>0 && m.eye*(p.y-old.y)<0);
            }
            if(prototype) {
                const Vector3 eye{p.x,p.y-100+.75F+m.eye,p.z};
                assert(!mesh->sphere_blocked(eye,.08F));
                const float direction=tz>old.z ? 1.F : -1.F;
                const Vector3 camera{eye.x-direction*.2F,eye.y+.7F,eye.z-direction*2.2F};
                float fraction=1;
                Vector3 normal{};
                const bool hit=mesh->segment(eye,camera,fraction,normal);
                const auto clipped=Vector3Lerp(eye,camera,hit ? std::max(0.F,fraction-.08F) : 1.F);
                const auto view=clear_view(eye,clipped,[&](Vector3 a,Vector3 b) {
                    float f=1;
                    return mesh->segment(a,b,f,normal);
                });
                assert(!mesh->sphere_blocked(view,.04F));
            }
            const auto feet=m.sample(p,std::atan2(tx-old.x,tz-old.z),region);
            if(feet.active && std::abs(feet.left-feet.right)>.14F) ++contacts;
        }
        assert(std::hypot(tx-p.x,tz-p.z)<.005F && std::abs(height-p.y)<.025F);
    };
    to(x,far,104.8F);
    to(x-lane,far,104.8F);
    to(x-lane,near,108.4F);
    to(x-lane,far,104.8F);
    to(x,far,104.8F);
    to(x,near,101.2F);
    assert(count==72 && contacts>0);
    assert(!m.sample(p,0,region).active);
}
int main() {
    MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    pose_test();
    for(float fps:{20.F,30.F,60.F}) for(float speed:{6.F,10.F}) for(bool prototype:{false,true})
        round_trip(speed,1.F/fps,prototype);
    Motion m;
    m.update({},{0,.2F,.1F},.05F,true);
    assert(m.eye<0 && m.close>0);
    m.update({0,.2F,.1F},{0,.2F,.1F},.05F,false);
    assert(!m.valid && m.eye==0 && m.close==0);
    m.update({},{0,-.2F,.1F},.05F,true);
    assert(m.eye>0);
    m.update({0,-.2F,.1F},{0,-.2F,5.F},.05F,true);
    assert(!m.valid && !m.remaining && !m.eye);
    std::cout<<"12 round trips, 864 steps, pose and camera checks passed\n";
}
