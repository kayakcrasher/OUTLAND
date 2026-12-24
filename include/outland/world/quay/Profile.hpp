#pragma once
#include <algorithm>
#include <cmath>

namespace outland::world::quay {
// Like TerrainHeight's coastal flag, this follows the single loaded region.
inline bool aligned=false;
constexpr float avenue=260, start=1950, finish=2092, ease=12;
inline float descent(float z) {
    const float d=std::clamp(z-start,0.F,finish-start);
    const float end=finish-start-d;
    const float run=finish-start-ease;
    if (d<ease) return d*d/(2*ease*run);
    if (end<ease) return 1-end*end/(2*ease*run);
    return (d-ease/2)/run;
}

inline float bed(float x,float z,float land,float town,float quay) {
    if (z<1926 || z>=finish) return land;
    const float t=std::clamp((std::abs(x-avenue)-11)/22,0.F,1.F);
    if (t>=1) return land;
    const float road=town+(quay-town)*descent(z);
    return road+(land-road)*t*t*(3-2*t);
}
}
