#include "outland/game/towboat/Towboat.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace outland::game::towboat {
void draw(const Towboat& boat, const Model& hull, Vector3 keel, float time) {
    const Vector3 at = boat.position();
    rlPushMatrix();
    rlTranslatef(at.x, at.y, at.z);
    rlRotatef(boat.yaw(), 0, 1, 0);
    rlRotatef(-boat.pitch(), 1, 0, 0);
    rlRotatef(boat.roll(), 0, 0, 1);
    DrawModel(hull, keel, 1, WHITE);
    rlPopMatrix();
    if (const Vector3 to = Vector3Subtract(boat.tow(), at); boat.towing_boat() && to.x * std::sin(boat.yaw() * DEG2RAD) + to.z * std::cos(boat.yaw() * DEG2RAD) < -half_length) {
        // The line, once the other is astern of her: from her hook to its bow, sagging between.
        const float a = boat.tow_yaw() * DEG2RAD;
        const Vector3 hook = boat.point({0, 1.75F, -2.7F});
        const Vector3 bow{boat.tow().x + std::sin(a) * boat.tow_half(), world::layout::sea_level + .7F, boat.tow().z + std::cos(a) * boat.tow_half()};
        const float slack = std::clamp(1.4F - Vector3Distance(hook, bow) * .06F, .25F, 1.2F);
        Vector3 last = hook;
        for (int k = 1; k <= 8; ++k) {
            const float t = static_cast<float>(k) / 8;
            Vector3 p = Vector3Lerp(hook, bow, t);
            p.y -= slack * 4 * t * (1 - t);
            DrawCylinderEx(last, p, .035F, .035F, 5, Color{196, 172, 124, 255});
            last = p;
        }
    }
    // Her wake: two arms of foam and the churn behind the screw, fading.
    const auto& foam = boat.wake();
    const float sea = world::layout::sea_level + .06F;
    for (std::size_t i = 1; i < foam.size(); ++i) {
        const auto &f = foam[i - 1], &g = foam[i];
        if (Vector3Distance(f.at, g.at) > 6) continue;
        const float age = (time - f.born) / 6, next = (time - g.born) / 6;
        const auto across = [](float yaw) { return Vector3{std::cos(yaw * DEG2RAD), 0, -std::sin(yaw * DEG2RAD)}; };
        const Vector3 s = across(f.yaw), t = across(g.yaw);
        const auto on = [&](const Towboat::Foam& at_foam, Vector3 side, float x) { return Vector3{at_foam.at.x + side.x * x, sea, at_foam.at.z + side.z * x}; };
        const float w = 2 + age * 5, v = 2 + next * 5;
        const Color arm{240, 244, 246, static_cast<unsigned char>(110 * f.strength * std::clamp(1 - age, 0.0F, 1.0F))};
        const Color churn{226, 236, 240, static_cast<unsigned char>(arm.a / 2)};
        const auto strip = [&](float a0, float b0, float a1, float b1, Color c) {
            const Vector3 p = on(f, s, a0), q = on(f, s, b0), r = on(g, t, a1), u = on(g, t, b1);
            DrawTriangle3D(p, r, u, c); DrawTriangle3D(p, u, q, c);
            DrawTriangle3D(p, u, r, c); DrawTriangle3D(p, q, u, c);
        };
        strip(w, w - .6F, v, v - .6F, arm);
        strip(-w, -w + .6F, -v, -v + .6F, arm);
        strip(-1.1F, 1.1F, -1.1F, 1.1F, churn);
    }
}
} // namespace outland::game::towboat
