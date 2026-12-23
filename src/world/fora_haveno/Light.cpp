#include "outland/world/fora_haveno/Light.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace outland::world::fora_haveno {
namespace {
Color scaled(Color c, float k) {
    k = std::clamp(k, 0.0F, 1.0F);
    return {static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k), static_cast<unsigned char>(c.b * k), 255};
}
void sprite(Vector3 at, float radius, Vector3 camera, Color colour) {
    const Vector3 view = Vector3Normalize(Vector3Subtract(at, camera));
    Vector3 right = Vector3CrossProduct(view, {0, 1, 0});
    right = Vector3LengthSqr(right) < 1e-4F ? Vector3{1, 0, 0} : Vector3Normalize(right);
    const Vector3 up = Vector3CrossProduct(right, view);
    rlBegin(RL_TRIANGLES);
    constexpr int sides = 14;
    for (int i = 0; i < sides; ++i) {
        rlColor4ub(colour.r, colour.g, colour.b, 255);
        rlVertex3f(at.x, at.y, at.z);
        for (const int k : {i, i + 1}) {
            const float a = 2 * PI * static_cast<float>(k) / sides, c = std::cos(a) * radius, s = std::sin(a) * radius;
            rlColor4ub(0, 0, 0, 255);
            rlVertex3f(at.x + right.x * c + up.x * s, at.y + right.y * c + up.y * s, at.z + right.z * c + up.z * s);
        }
    }
    rlEnd();
}
}

Vector3 lamp() { return at(mole_head.x, mole_head.y, low + quay_top + lamp_height); }
float bearing(float time) { return std::fmod(time, turn_seconds) / turn_seconds * 2 * PI; }
float flash(Vector3 p, float time) {
    const Vector3 l = lamp();
    // (Two beams, opposite: only how far off the line matters.)
    const float off = std::abs(std::sin(std::atan2(p.z - l.z, p.x - l.x) - bearing(time)));
    return std::clamp(1 - off / .16F, 0.0F, 1.0F);
}

void draw_outline(Vector3 camera, const sky::SkyState& sky, float reach) {
    const Vector3 foot = at(mole_head.x, mole_head.y, low);
    const float far = Vector3Distance(camera, foot);
    if (far > outline_range || far <= model_range * std::clamp(reach, 1.0F, 3.0F)) return;
    // The world's own haze (from 90 m, .72 at 700 m), and gone by the end of the range.
    const float haze = std::clamp((far - 90) / 610, 0.0F, 1.0F) * .72F, going = std::clamp((far - 800) / (outline_range - 800), 0.0F, 1.0F);
    const Color air = sky::before_multiply(sky.horizon, sky.ambient);
    const auto in_haze = [&](Color c) { return ColorLerp(c, air, haze + (1 - haze) * going); };
    const Color white = in_haze({232, 230, 224, 255}), green = in_haze({34, 104, 66, 255}), stone = in_haze({128, 126, 118, 255});
    const auto up = [&](float y) { return Vector3{foot.x, foot.y + y, foot.z}; };
    for (int k = 0; k < 5; ++k) {
        const float y0 = .4F + 3.88F * static_cast<float>(k), r0 = 3.55F - .14F * static_cast<float>(k);
        DrawCylinderEx(up(y0), up(y0 + 3.88F), r0, r0 - .14F, 8, k % 2 ? green : white);
    }
    DrawCylinderEx(up(19.5F), up(19.9F), 4, 4, 8, stone);
    DrawCylinderEx(up(19.9F), up(22.6F), 2.6F, 2.6F, 8, white);
    DrawCylinderEx(up(22.6F), up(25.4F), 1.8F, 1.8F, 8, in_haze({226, 206, 140, 255}));
    DrawCylinderEx(up(25.4F), up(27.3F), 2.2F, .3F, 8, green);
    // (The mole's own model may still be drawn: this lies just inside it.)
    const auto wall = [&](Vector2 a, Vector2 b, float half_width) {
        const Vector3 p = at(a.x, a.y, low - .1F), q = at(b.x, b.y, low - .1F);
        const Vector3 way = Vector3Normalize(Vector3Subtract(q, p)), side{-way.z * half_width, 0, way.x * half_width};
        const Vector3 p0 = Vector3Add(p, side), p1 = Vector3Subtract(p, side), q0 = Vector3Add(q, side), q1 = Vector3Subtract(q, side), drop{0, -4, 0};
        const auto quad = [&](Vector3 i, Vector3 j, Vector3 k, Vector3 l) { DrawTriangle3D(i, j, k, stone); DrawTriangle3D(i, k, l, stone); };
        rlDrawRenderBatchActive();
        rlDisableBackfaceCulling();
        quad(p0, q0, q1, p1);
        quad(p0, q0, Vector3Add(q0, drop), Vector3Add(p0, drop));
        quad(p1, q1, Vector3Add(q1, drop), Vector3Add(p1, drop));
        rlDrawRenderBatchActive();
        rlEnableBackfaceCulling();
    };
    wall({mole_elbow.x, 0}, mole_elbow, mole_half - .2F);
    wall(mole_elbow, mole_head, mole_half - .2F);
}

void draw_light(Vector3 camera, const sky::SkyState& sky, float time) {
    if (sky.lamps < .02F) return;
    const Vector3 l = lamp();
    const float far = Vector3Distance(camera, l);
    if (far > light_range) return;
    const float seen = sky.lamps * std::clamp((light_range - far) / 600, 0.0F, 1.0F);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    BeginBlendMode(BLEND_ADDITIVE);
    // The beams: two crossed sheets of light each, widening and thinning out over the sea.
    constexpr int parts = 6;
    constexpr float length = 240;
    for (const float half_turn : {0.0F, PI}) {
        const float a = bearing(time) + half_turn;
        const Vector3 way{std::cos(a), -.012F, std::sin(a)}, across{-way.z, 0, way.x};
        for (const bool upright : {false, true}) {
            const Vector3 side = upright ? Vector3{0, 1, 0} : across;
            for (int k = 0; k < parts; ++k) {
                const float t0 = static_cast<float>(k) / parts, t1 = static_cast<float>(k + 1) / parts;
                const auto point = [&](float t, float s) {
                    const float d = 2 + length * t, w = (1.1F + 11 * t) * s;
                    return Vector3{l.x + way.x * d + side.x * w, l.y + way.y * d + side.y * w, l.z + way.z * d + side.z * w};
                };
                const Color c0 = scaled({255, 240, 200, 255}, .34F * seen * (1 - t0) * (1 - t0)), c1 = scaled({255, 240, 200, 255}, .34F * seen * (1 - t1) * (1 - t1));
                rlBegin(RL_TRIANGLES);
                for (const float s : {-1.0F, 1.0F}) {
                    const Vector3 p0 = point(t0, 0), p1 = point(t1, 0), e0 = point(t0, s), e1 = point(t1, s);
                    rlColor4ub(c0.r, c0.g, c0.b, 255); rlVertex3f(p0.x, p0.y, p0.z);
                    rlColor4ub(c1.r, c1.g, c1.b, 255); rlVertex3f(p1.x, p1.y, p1.z);
                    rlColor4ub(0, 0, 0, 255); rlVertex3f(e1.x, e1.y, e1.z);
                    rlColor4ub(c0.r, c0.g, c0.b, 255); rlVertex3f(p0.x, p0.y, p0.z);
                    rlColor4ub(0, 0, 0, 255); rlVertex3f(e1.x, e1.y, e1.z);
                    rlVertex3f(e0.x, e0.y, e0.z);
                }
                rlEnd();
            }
        }
    }
    // The lamp itself, and its flash as a beam comes past the eye: bigger with distance, so it reads.
    // (Set toward the eye, out of the lantern's glass.)
    const Vector3 eye = Vector3Add(l, Vector3Scale(Vector3Normalize(Vector3Subtract(camera, l)), std::min(2.6F, far * .5F)));
    const float spread = 1 + far * .006F, burst = flash(camera, time);
    sprite(eye, 1.9F * spread, camera, scaled({255, 236, 180, 255}, .75F * seen));
    sprite(eye, 4.6F * spread, camera, scaled({255, 206, 130, 255}, .28F * seen));
    if (burst > 0) sprite(eye, 9 * spread, camera, scaled({255, 244, 214, 255}, .8F * burst * seen));
    EndBlendMode();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

} // namespace outland::world::fora_haveno
