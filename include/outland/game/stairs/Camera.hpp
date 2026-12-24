#pragma once
#include <raylib.h>
#include <initializer_list>
#include <raymath.h>

namespace outland::game::stairs {
// A centre ray can end just beside a rail or inside a thin post. Probe
// the lens diameter and back away towards the player in short increments.
template<class Blocked>
Vector3 clear_view(Vector3 eye,Vector3 view,Blocked blocked) {
    const Vector3 delta=Vector3Subtract(view,eye);
    const float length=Vector3Length(delta);
    if(length<.1F) return eye;
    const auto stride=Vector3Scale(delta,.16F/length);
    for(int i=0;i<5 && i*.16F<length;++i) {
        bool clear=true;
        for(Vector3 axis:{Vector3{.08F,0,0},Vector3{0,.08F,0},Vector3{0,0,.08F}}) {
            if(blocked(Vector3Subtract(view,axis),Vector3Add(view,axis))) {
                clear=false;
                break;
            }
        }
        if(clear) return view;
        view=Vector3Subtract(view,stride);
    }
    return eye;
}
}
