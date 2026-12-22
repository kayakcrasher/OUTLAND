#include "outland/game/roka/Air.hpp"
#include "outland/world/roka/Park.hpp"
#include "outland/world/roka/Works.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace outland::game::roka {
namespace {
namespace works = world::roka;

float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
Vector3 place(float ground, float x, float up, float z) { return {works::centre_x + x, ground + up, works::centre_z + z}; }
Color dim(Color c, float k) {
    k = std::clamp(k, 0.0F, 1.0F);
    return {static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k), static_cast<unsigned char>(c.b * k), 255};
}
Color blend(Color a, Color b, float t) {
    const auto one = [t](unsigned char p, unsigned char q) { return static_cast<unsigned char>(p + (q - p) * t); };
    return {one(a.r, b.r), one(a.g, b.g), one(a.b, b.b), 255};
}

// A round sprite, `inner` at the middle and `outer` at the rim.
void sprite(Vector3 at, Vector3 across, Vector3 up, Color inner, Color outer) {
    constexpr int sides = 14;
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < sides; ++i) {
        const float a0 = 2 * PI * i / sides, a1 = 2 * PI * (i + 1) / sides;
        const auto rim = [&](float a) { return Vector3Add(at, Vector3Add(Vector3Scale(across, std::cos(a)), Vector3Scale(up, std::sin(a)))); };
        const auto p0 = rim(a0), p1 = rim(a1);
        rlColor4ub(inner.r, inner.g, inner.b, inner.a); rlVertex3f(at.x, at.y, at.z);
        rlColor4ub(outer.r, outer.g, outer.b, outer.a); rlVertex3f(p0.x, p0.y, p0.z); rlVertex3f(p1.x, p1.y, p1.z);
    }
    rlEnd();
}
void facing_sprite(Vector3 at, float radius, Vector3 camera, Color inner, Color outer) {
    const Vector3 view = Vector3Subtract(at, camera);
    if (Vector3LengthSqr(view) < 1e-4F) return;
    Vector3 across = Vector3CrossProduct(Vector3Normalize(view), {0, 1, 0});
    across = Vector3LengthSqr(across) < 1e-4F ? Vector3{1, 0, 0} : Vector3Normalize(across);
    sprite(at, Vector3Scale(across, radius), Vector3Scale(Vector3CrossProduct(across, Vector3Normalize(view)), radius), inner, outer);
}
// (The batch is flushed either side: depth writes and culling are not part of a batch's own state.)
void soft_begin() { rlDrawRenderBatchActive(); rlDisableDepthMask(); rlDisableBackfaceCulling(); }
void soft_end() { rlDrawRenderBatchActive(); rlEnableBackfaceCulling(); rlEnableDepthMask(); }

// The works beyond their models' range: a few plain solids in the haze's colours.
void outline(const works::Piece& p, Vector3 at, const world::sky::SkyState& sky, float haze) {
    const auto in_haze = [&](Color c) { return blend(c, world::sky::before_multiply(sky.horizon, sky.ambient), haze); };
    const Color brick = in_haze({104, 60, 48, 255}), iron = in_haze({78, 74, 72, 255});
    if (p.model == "smokestack") {
        DrawCylinderEx(at, {at.x, at.y + 33, at.z}, 2.1F, 1.45F, 6, brick);
        DrawCylinderEx({at.x, at.y + 33, at.z}, {at.x, at.y + 42, at.z}, 1.45F, 1.5F, 6, in_haze({176, 84, 74, 255}));
    } else if (p.model == "blast_furnace") {
        DrawCylinderEx(at, {at.x, at.y + 27, at.z}, 5.6F, 3.4F, 6, iron);
        DrawCube({at.x - 1, at.y + 24.9F, at.z + 1}, 12, .5F, 12, iron);
        DrawCylinderEx({at.x - 1, at.y + 27, at.z + 1}, {at.x - 1, at.y + 32, at.z + 1}, 1.6F, .5F, 5, iron);
        DrawCube({at.x + 8, at.y + 9.5F, at.z + 1.6F}, 5, 19, 19, iron);
    } else if (p.model == "water_tower") {
        DrawCylinderEx(at, {at.x, at.y + 18, at.z}, 1.6F, 1.6F, 5, iron);
        DrawCylinderEx({at.x, at.y + 17.5F, at.z}, {at.x, at.y + 25, at.z}, 3.6F, 2.6F, 8, in_haze({40, 92, 64, 255}));
    } else if (p.model == "steelworks" || p.model == "machine_works" || p.model == "warehouse") {
        const float body = p.model == "steelworks" ? 13 : p.size.y * .8F;
        DrawCube({at.x, at.y + body * .5F, at.z}, p.size.x - 3, body, p.size.z - 4, brick);
        DrawCube({at.x, at.y + (body + p.size.y) * .5F, at.z}, p.size.x - 5, p.size.y - body, p.size.z * .4F, iron);
    }
}
}

Puff puff(Vector3 mouth, float width, int k, float time) {
    // Each stack keeps its own beat.
    const float beat = mouth.x * .137F + mouth.z * .071F;
    float u = std::fmod(time * .045F + beat + static_cast<float>(k) / puffs, 1.0F);
    if (u < 0) u += 1;
    const float rise = 15 * std::sqrt(u), drift = 34 * u * std::sqrt(u), sway = std::sin(beat * 7 + k * 2.4F) * 2.2F * u;
    return {{mouth.x + .8F * drift - .6F * sway, mouth.y + rise + .4F * width, mouth.z + .6F * drift + .8F * sway},
            width * (.9F + 4.2F * u), std::min(1.0F, u * 12) * .62F * (1 - u) * (1 - u * .4F)};
}

double near_plane(float x, float z, bool close_view, double elsewhere) {
    const auto& park = world::ballpark::parks[4].centre;
    const double edge = std::min(std::max(std::abs(x - works::centre_x), std::abs(z - works::centre_z)) - 240.0,
                                 std::max(std::abs(x - park.x), std::abs(z - park.z)) - 90.0);
    const double city = close_view ? .15 : .30;
    if (edge >= 150 || city <= elsewhere) return elsewhere;
    return elsewhere + (city - elsewhere) * std::clamp(1 - edge / 150, 0.0, 1.0);
}

void draw_air(Vector3 camera, const world::sky::SkyState& sky, float time, float reach) {
    const float ground = works::pad();
    const float far = flat(camera, place(ground, -150, 0, 0));
    if (far > skyline_range + 150) return;
    const float models = model_range * std::clamp(reach, 1.0F, 3.0F);
    if (far > models - 280) {
        rlDrawRenderBatchActive();
        for (const auto& p : works::pieces()) {
            const Vector3 at = place(ground, p.x, p.up, p.z);
            const float d = Vector3Distance(camera, at);
            if (d <= models || d > skyline_range) continue;
            // The world's own haze (from 90 m, .72 at 700 m), and gone by the end of the range.
            const float haze = std::clamp((d - 90) / 610, 0.0F, 1.0F) * .72F;
            const float going = std::clamp((d - 700) / (skyline_range - 700), 0.0F, 1.0F);
            outline(p, at, sky, haze + (1 - haze) * going);
        }
        rlDrawRenderBatchActive();
    }
    const float visible = 1 - std::clamp((far - 600) / (skyline_range - 600), 0.0F, 1.0F);
    if (visible <= 0) return;
    soft_begin();
    // Coal smoke: brown-grey low down, paling into the sky as it thins.
    const Color pale = blend({190, 184, 178, 255}, world::sky::before_multiply(sky.horizon, sky.ambient), .35F);
    for (const auto& c : works::chimneys())
        for (int k = 0; k < puffs; ++k) {
            const auto p = puff(place(ground, c.x, c.up, c.z), c.width, k, time);
            Color tone = blend({96, 88, 82, 255}, pale, std::clamp((p.radius / c.width - .9F) / 3, 0.0F, 1.0F));
            tone.a = static_cast<unsigned char>(255 * p.alpha * visible);
            facing_sprite(p.at, p.radius, camera, tone, {tone.r, tone.g, tone.b, 0});
        }
    soft_end();
}

void draw_glow(Vector3 camera, const world::sky::SkyState& sky, float time) {
    const float ground = works::pad();
    const float far = flat(camera, place(ground, -150, 0, 0));
    if (far > skyline_range) return;
    const float night = 1 - sky.daylight, visible = std::clamp((skyline_range - far) / 250, 0.0F, 1.0F);
    const Color black{0, 0, 0, 255};
    soft_begin();
    BeginBlendMode(BLEND_ADDITIVE);
    int n = 0;
    for (const auto& g : works::glows()) {
        const float breath = .84F + .1F * std::sin(time * 1.7F + n * 2) + .06F * std::sin(time * 5.3F + n);
        // Up in the open air it only shows once the sky is dark; a fire at ground level always does.
        const float strength = breath * (g.up > 10 ? .75F * night * night : .15F + .7F * night) * visible;
        ++n;
        const Vector3 fire = place(ground, g.x, g.up, g.z);
        facing_sprite(fire, g.width * 1.3F, camera, dim({255, 140, 56, 255}, strength * .7F), black);
        facing_sprite(fire, g.width * 3.4F, camera, dim({255, 116, 40, 255}, strength * .45F), black);
        if (g.up < 3) {
            const Vector3 pool = place(ground, g.x, .28F, g.z);
            sprite(pool, {g.width * 4.5F, 0, 0}, {0, 0, g.width * 4.5F}, dim({255, 112, 36, 255}, strength * .6F), black);
        }
    }
    // Red lamps on the chimney heads, slow and together.
    if (sky.lamps > .02F) {
        const float on = std::clamp(std::sin(time * 1.9F) * 3 + 1, .12F, 1.0F) * sky.lamps * visible;
        const float size = 1.1F + far * .004F;
        for (const auto& c : works::chimneys())
            facing_sprite(place(ground, c.x, c.up + .5F, c.z), size, camera, dim({255, 44, 30, 255}, on), black);
    }
    EndBlendMode();
    soft_end();
}

Puff steam(Vector3 mouth, int k, float since) {
    const float u = (since - static_cast<float>(k) * .42F) / 7.5F;
    if (u <= 0 || u >= 1) return {mouth, 0, 0};
    const float rise = 26 * std::sqrt(u), drift = 20 * u * u, sway = std::sin(k * 2.4F + mouth.x) * 1.8F * u;
    return {{mouth.x + .8F * drift - .6F * sway, mouth.y + rise, mouth.z + .6F * drift + .8F * sway},
            1.0F + 6.5F * u, std::min(1.0F, u * 14) * .85F * (1 - u)};
}

float floodlights(const world::sky::SkyState& sky) {
    return sky.lamps * (sky.hour > 5.5F && sky.hour < 22 ? 1.0F : .22F);
}

void draw_steam(const world::ballpark::Site& park, Vector3 camera, const world::sky::SkyState& sky, float since, bool lit) {
    if (park.team < 0 || lit != (floodlights(sky) > .3F) || since < 0 || since > steam_time || flat(camera, park.origin) > skyline_range) return;
    const Color white = lit ? Color{168, 174, 188, 255} : blend({244, 244, 240, 255}, world::sky::before_multiply(sky.horizon, sky.ambient), .15F);
    soft_begin();
    for (const auto& mouth : works::park_stacks)
        for (int k = 0; k < steam_puffs; ++k) {
            const auto p = steam(park.to_world(mouth), k, since);
            if (p.radius <= 0) continue;
            facing_sprite(p.at, p.radius, camera, {white.r, white.g, white.b, static_cast<unsigned char>(255 * p.alpha)}, {white.r, white.g, white.b, 0});
        }
    soft_end();
}

void draw_park_glow(const world::ballpark::Site& park, Vector3 camera, const world::sky::SkyState& sky, float since) {
    if (park.team < 0) return;
    const float far = flat(camera, park.origin), visible = std::clamp((skyline_range - far) / 250, 0.0F, 1.0F);
    const float on = floodlights(sky) * visible;
    const float fire = since >= 0 && since < 7 ? (1 - since / 7) * (.25F + .75F * (1 - sky.daylight)) * visible : 0;
    if (on < .01F && fire < .01F) return;
    const Color black{0, 0, 0, 255};
    soft_begin();
    BeginBlendMode(BLEND_ADDITIVE);
    if (on >= .01F)
        for (const auto& mast : works::park_masts) {
            // The lamps shine on the field: from behind the head there is only the haze round it.
            const Vector3 head = park.to_world({mast.x, mast.y + .6F, mast.z});
            const Vector3 in = Vector3Normalize(Vector3Subtract(park.origin, head)), eye = Vector3Normalize(Vector3Subtract(camera, head));
            const float face = std::clamp(.35F + .65F * (in.x * eye.x + in.z * eye.z), .15F, 1.0F) * on;
            const float size = 1.5F + Vector3Distance(camera, head) * .006F;
            facing_sprite(head, size, camera, dim({255, 252, 236, 255}, face), black);
            facing_sprite(head, size * 3.6F, camera, dim({190, 206, 235, 255}, face * .38F), black);
        }
    if (fire >= .01F)
        for (const auto& mouth : works::park_stacks) {
            facing_sprite(park.to_world({mouth.x, mouth.y + 1, mouth.z}), 3.2F, camera, dim({255, 140, 56, 255}, fire * .8F), black);
            facing_sprite(park.to_world({mouth.x, mouth.y + 3, mouth.z}), 9, camera, dim({255, 96, 40, 255}, fire * .4F), black);
        }
    EndBlendMode();
    soft_end();
}
}
