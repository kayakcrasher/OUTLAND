#pragma once
#include "outland/game/levita/Coach.hpp"
#include "outland/engine/render/ViewFrustum.hpp"

namespace outland::game::levita_coach {
// Visual footboard only. Boarding, fares and disembarking stay with transit::levita::Ride.
inline void draw_plates(Vector3 at, float yaw, int side, float slide) {
    if (slide <= .001F) return;
    const float tip = plate_tip(slide);
    const float lip = tip - (tip-sill_x)*.12F;
    for (float z : {-door_center,door_center}) {
        const auto point = [&](float x,float offset) {
            const float height = 1.F - (1.F-platform_y-.016F)*(x-sill_x)/(platform_x-sill_x);
            return local(at,yaw,side*x,height,z+side*offset);
        };
        const auto strip = [&](float a,float b,Color color) {
            const auto p=point(a,-.71F), q=point(a,.71F), r=point(b,.71F), s=point(b,-.71F);
            DrawTriangle3D(p,q,r,color);
            DrawTriangle3D(p,r,s,color);
        };
        strip(sill_x,lip,{99,114,111,255});
        strip(lip,tip,{247,188,65,255});
    }
}

// Each leaf mesh contains the matching panel at both doorways on one side.
// Its origin, after the game's ground centring, is at the bottom between the two.
inline void draw_doors(const Model& panel, Vector3 p, float yaw, int platform, float open) {
    draw_plates(p,yaw,platform,open);
    for (int side : {-1,1}) {
        const float slide = side == platform ? open : 0;
        for (int half : {-1,1})
            DrawModelEx(panel,local(p,yaw,side*1.42F,1,leaf_z(half,slide)),{0,1,0},
                        yaw+(side<0 ? 180.F : 0.F),{1,1,1},WHITE);
    }
}

// Shared budget with the world model cache. No model pointers survive the frame.
template<class Load>
void draw(const engine::ViewFrustum& view, Vector3 eye, float street, double now, Load load) {
    bool primed = false;
    for (int k=0;k<north::train_count;++k) {
        const auto train = north::train(k,now);
        float slide = -1;
        for (int which=0;which<2;++which) {
            const auto car = north::car(train,which);
            const Vector3 at{car.at.x,street+car.at.y,car.at.z};
            if (!view.sphere({at.x,at.y+2,at.z},9)) continue;
            // The cache can admit just one new model per frame. Load the complete
            // exterior first so both cars are visible while the cabin and doors stream in.
            if (!primed) { load(far_path); primed=true; }
            const float yaw = cab_yaw(car.yaw,which);
            const float dx=at.x-eye.x, dy=at.y-eye.y, dz=at.z-eye.z;
            if (dx*dx+dy*dy+dz*dz < near_range*near_range) {
                if (Model* doors=load(doors_path)) {
                    if (Model* body=load(full_path)) {
                        DrawModelEx(*body,at,{0,1,0},yaw,{1,1,1},WHITE);
                        if (slide<0) slide = train.standing ? opening(k,now) : 0;
                        draw_doors(*doors,at,yaw,platform_side(train.track,which),slide);
                        continue;
                    }
                }
            }
            Model* body=load(far_path);
            if (!body) body=load(legacy_path);
            if (body) DrawModelEx(*body,at,{0,1,0},yaw,{1,1,1},WHITE);
        }
    }
}
}
