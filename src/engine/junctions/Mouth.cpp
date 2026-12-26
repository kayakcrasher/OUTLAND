#include "outland/engine/junctions/Mouth.hpp"
#include "outland/world/insulo/Insulo.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace outland::engine::junctions {
namespace in = world::insulo;
namespace {
// d metres out from the ring's paved edge, w to the side (the way the ring's points run): level with the
// ring's surface at its edge, with the road's at the far end.
Vector3 point(float d, float w, float over = 0) {
    static const float bearing = std::atan2(in::centre.y, in::centre.x);
    const float r = in::mouth_from + d, b = bearing + w / r;
    const float x = r * std::cos(b), z = r * std::sin(b);
    return {x, world::terrain::TerrainHeight::sample(x, z) + (d < 0 ? .085F : .1F - .04F * d / in::mouth_bend) + over, z};
}
}

void mouth(unsigned texture, Color tint, unsigned plain) {
    constexpr int rows = 10, columns = 14;
    // (Its first row laps under the ring's shoulder: the ring is drawn in straight pieces, up to half a
    // metre inside its true circle.)
    // (Rows closer together by the ring, where the sides curve away fastest.)
    const auto out = [](int i) { const float t = static_cast<float>(i) / rows; return i < 0 ? -1.2F : in::mouth_bend * t * t; };
    const auto vertex = [&](int i, int k) {
        const float d = out(i);
        const Vector3 p = point(d, in::mouth_half(d) * (2 * static_cast<float>(k) / columns - 1));
        rlTexCoord2f(p.x / 14, p.z / 7);
        rlVertex3f(p.x, p.y, p.z);
    };
    rlSetTexture(texture ? texture : plain);
    rlBegin(RL_TRIANGLES);
    rlNormal3f(0, 1, 0);
    rlColor4ub(tint.r, tint.g, tint.b, 255);
    for (int i = -1; i < rows; ++i)
        for (int k = 0; k < columns; ++k) {
            vertex(i, k); vertex(i, k + 1); vertex(i + 1, k + 1);
            vertex(i, k); vertex(i + 1, k + 1); vertex(i + 1, k);
        }
    rlEnd();
    // Give way: dashes across the right-hand lane, as it comes up to the ring.
    rlSetTexture(plain);
    rlBegin(RL_TRIANGLES);
    rlNormal3f(0, 1, 0);
    rlColor4ub(232, 232, 226, 255);
    const float near = 1.9F, far = near + .45F;
    for (float w = -.4F; w - .7F > -(in::mouth_half(far) - .5F); w -= 1.2F) {
        const Vector3 a = point(near, w - .7F, .025F), b = point(near, w, .025F), c = point(far, w, .025F), d = point(far, w - .7F, .025F);
        for (const Vector3 p : {a, b, c, a, c, d}) rlVertex3f(p.x, p.y, p.z);
    }
    rlEnd();
}
}
