#pragma once
#include <raylib.h>
#include <algorithm>
#include <cmath>
namespace outland::characters {
// Fit the posed vertices (including hair and shoes) in the vehicle's local
// frame. Translate first where possible, reducing scale uniformly only if needed.
inline void fit_seated_model(const Model& model, Vector2 limits, float& origin, float& scale) {
    if (!(limits.y > limits.x)) return;
    float low=1e9F, high=-1e9F;
    const auto& m=model.transform;
    for(int i=0;i<model.meshCount;++i) {
        const auto& mesh=model.meshes[i];
        const float* p=mesh.animVertices ? mesh.animVertices : mesh.vertices;
        if(!p) continue;
        for(int j=0;j<mesh.vertexCount;++j,p+=3) {
            const float y=m.m1*p[0]+m.m5*p[1]+m.m9*p[2]+m.m13;
            low=std::min(low,y);
            high=std::max(high,y);
        }
    }
    if(!(high>low) || !std::isfinite(high-low)) return;
    scale=std::min(scale,(limits.y-limits.x)/(high-low));
    const float bottom=limits.x-low*scale;
    origin=std::clamp(origin,bottom,std::max(bottom,limits.y-high*scale));
}
}
