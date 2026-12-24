#pragma once
#include <algorithm>
#include <cmath>

namespace outland::game::rescue {
inline constexpr float cut = 3.7F, aerial = 8.4F, wake = 14.8F, conversation = 18.8F;
enum class Step { Ready, Film, Safe, Name, Choose };
struct Sequence {
    Step step = Step::Ready;
    float time = 0;
    float lock = 0;
    bool running() const { return step == Step::Film || step == Step::Safe || step == Step::Name; }
    void begin() { step = Step::Film; time = 0; lock = .45F; }
    void update(float dt, bool pressed) {
        if (!running()) return;
        dt = std::clamp(dt, 0.F, .1F);
        lock = std::max(0.F, lock - dt);
        time += dt;
        const bool accept = pressed && lock <= 0;
        if (step == Step::Film) {
            if (!accept && time < conversation) return;
            step = Step::Safe;
            time = conversation;
        } else if (!accept) return;
        else step = step == Step::Safe ? Step::Name : Step::Choose;
        lock = .32F;
    }
};

inline float ease(float a, float b, float t) {
    const float q = std::clamp((t-a)/(b-a),0.F,1.F);
    return q*q*(3-2*q);
}
inline float fade(float t) {
    return std::max({1-ease(0,.7F,t), ease(aerial-.85F,aerial,t)-ease(aerial,aerial+.85F,t),
                     ease(wake-.52F,wake,t)-ease(wake,wake+.7F,t),
                     .94F*(ease(15.85F,16.03F,t)-ease(16.03F,16.31F,t))});
}
// Shot one is at the harbour mouth, shot two is a cut to the casualty farther out.
inline float boat_z(float t) {
    return t < cut ? -74-12*t : -146-10*(t-cut);
}
inline float swell(float x, float z, float t) {
    return .49F*std::sin(z*.34F+x*.18F-t*2.8F) + .31F*std::sin(.46F*x+.23F*z+3.45F*t)
           + .16F*std::sin(.67F*z-.27F*x-4.5F*t);
}
}
