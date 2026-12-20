#pragma once
#include "outland/game/stairs/Steps.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::stairs {
inline void fit_legs(const Feet& steps,const Transform* bind,float metres,
    int left,int left_knee,int left_foot,int right,int right_knee,int right_foot,
    float& left_thigh,float& left_flex,float& right_thigh,float& right_flex) {
    // Solve a two-link leg in the sagittal plane. Leave enough flex
    // for the lower foot to reach the tread behind the pelvis.
    const float base=std::min({0.F,steps.left,steps.right})-.025F;
    auto place=[&](int hip,int knee,int foot,float reach,float lift,float& thigh,float& flex) {
        const float a=Vector3Distance(bind[hip].translation,bind[knee].translation)*metres;
        const float b=Vector3Distance(bind[knee].translation,bind[foot].translation)*metres;
        if(a<.001F || b<.001F) return;
        const float down=a+b+base-lift;
        const float d=std::clamp(std::hypot(reach,down),std::abs(a-b)+.0001F,a+b-.0001F);
        thigh=std::atan2(reach,down)+std::acos(std::clamp((a*a+d*d-b*b)/(2*a*d),-1.F,1.F));
        flex=std::acos(std::clamp((d*d-a*a-b*b)/(2*a*b),-1.F,1.F));
    };
    place(left,left_knee,left_foot,steps.reach,steps.left,left_thigh,left_flex);
    place(right,right_knee,right_foot,-steps.reach,steps.right,right_thigh,right_flex);
}

// Measure each foot relative to its own support plane before translating the rig.
inline float plant(const Feet& steps,const Transform* pose,const Transform* bind,Vector3 up,
    float unit,int left_foot,int right_foot,int left_toe,int right_toe) {
    float lowest=1e9F;
    for(const int b:{left_foot,right_foot,left_toe,right_toe}) if(b>=0) {
        const float lift=(b==left_foot || b==left_toe) ? steps.left : steps.right;
        lowest=std::min(lowest,Vector3DotProduct(Vector3Subtract(pose[b].translation,bind[b].translation),up)-lift*unit);
    }
    return lowest;
}
}
