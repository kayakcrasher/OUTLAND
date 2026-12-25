#include "outland/game/nets/NetsDraw.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace outland::game::nets {
namespace {
constexpr float surface = world::layout::sea_level + .05F;
// A number 0..1 that is this shoal's and this thing's own.
float own(unsigned id, int k) {
    const float v = std::sin(static_cast<float>(id % 977) * 12.9898F + static_cast<float>(k) * 78.233F) * 43758.547F;
    return v - std::floor(v);
}
void both(Vector3 a, Vector3 b, Vector3 c, Color colour) { DrawTriangle3D(a, b, c, colour); DrawTriangle3D(a, c, b, colour); }
void disc(Vector3 at, float r, int sides, Color colour) {
    for (int k = 0; k < sides; ++k) {
        const float a = 2 * PI * static_cast<float>(k) / static_cast<float>(sides), b = 2 * PI * static_cast<float>(k + 1) / static_cast<float>(sides);
        DrawTriangle3D(at, {at.x + r * std::sin(a), at.y, at.z + r * std::cos(a)}, {at.x + r * std::sin(b), at.y, at.z + r * std::cos(b)}, colour);
    }
}
// A gull: a slim body and two bent wings, white over grey with dark tips.
void gull(Vector3 at, float heading, float bank, float flap, float s) {
    const Vector3 f{std::sin(heading), 0, std::cos(heading)}, r{std::cos(heading), 0, -std::sin(heading)};
    const auto p = [&](float side, float up, float fore) {
        const float y = up + side * bank;
        return Vector3{at.x + s * (r.x * side + f.x * fore), at.y + s * y, at.z + s * (r.z * side + f.z * fore)};
    };
    const Vector3 beak = p(0, 0, .34F), tail = p(0, .02F, -.32F), back = p(0, .07F, .02F), belly = p(0, -.07F, .04F);
    for (const float side : {-1.0F, 1.0F}) {
        const Vector3 flank = p(side * .08F, 0, .04F);
        both(beak, flank, back, {246, 247, 244, 255});
        both(back, flank, tail, {214, 220, 222, 255});
        both(beak, belly, flank, {226, 229, 226, 255});
        both(flank, belly, tail, {226, 229, 226, 255});
        const float lift = .34F * flap;
        const Vector3 elbow = p(side * .42F, .05F + lift, .10F), elbow_back = p(side * .42F, .05F + lift, -.10F), tip = p(side * .92F, .05F + lift * .35F, -.10F);
        both(p(side * .05F, .04F, .15F), elbow, elbow_back, {228, 232, 233, 255});
        both(p(side * .05F, .04F, .15F), elbow_back, p(side * .05F, .04F, -.12F), {206, 213, 217, 255});
        both(elbow, tip, elbow_back, {120, 130, 138, 255});
    }
}
}

void draw_shoal(const Shoal& shoal, Vector3 camera, float time) {
    const float there = shoal.strength();
    if (there <= 0) return;
    const float away = std::hypot(shoal.at.x - camera.x, shoal.at.z - camera.z);
    if (away > birds_seen) return;
    // The birds: wheeling over it, now and then one stoops to the water. (A little larger with
    // distance, so they can be steered by.)
    const float s = 1.25F + .9F * std::min(1.0F, away / 260);
    const int birds = 3 + static_cast<int>(there * 5);
    for (int k = 0; k < birds; ++k) {
        const float round = own(shoal.id, k) * 2 * PI, turn = own(shoal.id, k + 20) < .5F ? 1.0F : -1.0F;
        const float r = 4 + 7 * own(shoal.id, k + 40), speed = turn * (.42F + .3F * own(shoal.id, k + 60));
        const float a = round + time * speed;
        const float cycle = std::fmod(time * .11F + own(shoal.id, k + 80), 1.0F);                 // (a stoop every nine seconds)
        const float stoop = cycle < .16F ? std::sin(cycle / .16F * PI) : 0;
        const float height = (5.5F + 6 * own(shoal.id, k + 100) + .6F * std::sin(time * .9F + round)) * (1 - .93F * stoop) + (1 - there) * 14;
        const Vector3 at{shoal.at.x + r * std::sin(a), surface + height, shoal.at.z + r * std::cos(a)};
        gull(at, a + turn * PI / 2, -turn * .28F, stoop > .2F ? .9F : std::sin(time * (6 + 2 * own(shoal.id, k + 120)) + round), s);
    }
    if (away > 240) return;
    // The dark of the fish under the surface, and bubbles breaking over it.
    const float cx = shoal.at.x + 1.6F * std::sin(time * .21F), cz = shoal.at.z + 1.6F * std::cos(time * .17F);
    disc({cx, surface, cz}, 8.5F + .5F * std::sin(time * .7F), 18, Fade({12, 48, 66, 255}, .26F * there));
    disc({cx + 1, surface + .02F, cz - .8F}, 5.2F, 14, Fade({10, 40, 58, 255}, .24F * there));
    for (int k = 0; k < 22; ++k) {
        const float beat = time * (.55F + .4F * own(shoal.id, k + 140)) + own(shoal.id, k + 160);
        const float life = beat - std::floor(beat);
        const int where = k + 200 + 31 * static_cast<int>(std::floor(beat));
        const float a = own(shoal.id, where) * 2 * PI, r = 7.5F * std::sqrt(own(shoal.id, where + 7));
        disc({cx + r * std::sin(a), surface + .04F, cz + r * std::cos(a)}, .12F + .5F * life, 7, Fade({232, 246, 246, 255}, .75F * (1 - life) * there));
    }
    if (away > 110) return;
    // Fish leaping clear of it.
    for (int k = 0; k < 7; ++k) {
        const float beat = time * (.3F + .12F * own(shoal.id, k + 400)) + own(shoal.id, k + 420);
        const float t = (beat - std::floor(beat)) / .22F;
        if (t > 1) continue;
        const int where = k + 500 + 17 * static_cast<int>(std::floor(beat));
        const float a = own(shoal.id, where) * 2 * PI, r = 6 * own(shoal.id, where + 3), way = own(shoal.id, where + 5) * 2 * PI;
        const auto point = [&](float u) { return Vector3{cx + r * std::sin(a) + 1.5F * u * std::sin(way), surface + 3.6F * u * (1 - u), cz + r * std::cos(a) + 1.5F * u * std::cos(way)}; };
        DrawCylinderEx(point(t - .09F), point(t), .02F, .1F, 5, {60, 112, 132, 255});
        DrawCylinderEx(point(t), point(t + .09F), .1F, .02F, 5, {178, 204, 208, 255});
    }
}

void draw_net(Vector3 rail, Vector3 out, const Netting& net, float time, const Model* bag, const Model* buoy) {
    if (!net.active()) return;
    const Vector3 side{out.z, 0, -out.x};
    // It is shot wide, then drawn in toward the boat until the bag comes over the rail.
    const float phase = net.phase();
    const float spread = phase < .16F ? phase / .16F : 1 - .72F * (phase - .16F) / .84F;
    const float r = 1.2F + 5.2F * spread, far = 2.4F + r + 2.6F * spread;
    const auto cork = [&](float t) {      // 0..1 round the net, from one rope's end to the other's
        const float a = (.12F + .76F * t) * 2 * PI;
        const float u = far - r * std::cos(a), v = r * std::sin(a);
        return Vector3{rail.x + out.x * u + side.x * v, surface + .05F * std::sin(time * 2.1F + t * 19), rail.z + out.z * u + side.z * v};
    };
    constexpr int corks = 22;
    for (int k = 0; k < corks; ++k) {
        const Vector3 a = cork(static_cast<float>(k) / corks), b = cork(static_cast<float>(k + 1) / corks);
        DrawCylinderEx(a, b, .03F, .03F, 4, {185, 155, 98, 255});
        DrawSphereEx(a, .13F, 4, 6, {238, 122, 44, 255});
        // The mesh going down under them.
        both(a, b, {b.x, surface + .01F, b.z}, {63, 110, 98, 255});
    }
    DrawSphereEx(cork(1), .13F, 4, 6, {238, 122, 44, 255});
    for (const float end : {0.0F, 1.0F}) DrawCylinderEx(rail, cork(end), .018F, .018F, 4, {185, 155, 98, 255});
    if (buoy) DrawModelEx(*buoy, {cork(.5F).x, surface - .7F + .06F * std::sin(time * 1.9F), cork(.5F).z}, {out.x, 0, out.z}, 7 * std::sin(time * 1.3F), {1, 1, 1}, WHITE);
    // The water boiling as it closes.
    const Vector3 mid{rail.x + out.x * far, surface + .03F, rail.z + out.z * far};
    for (int k = 0; k < 12; ++k) {
        const float beat = time * 1.7F + own(net.shoal(), k + 700), life = beat - std::floor(beat);
        const int where = k + 720 + 13 * static_cast<int>(std::floor(beat));
        const float a = own(net.shoal(), where) * 2 * PI, d = r * .75F * own(net.shoal(), where + 5);
        disc({mid.x + d * std::sin(a), mid.y, mid.z + d * std::cos(a)}, .1F + .35F * life, 6, Fade({236, 248, 248, 255}, phase * .8F * (1 - life)));
    }
    // The bag, swung in with the catch.
    const float t = net.since_catch() / 1.5F;
    if (bag && t < 1) {
        const float up = std::min(1.0F, t * 1.8F), in = std::clamp((t - .45F) / .4F, 0.0F, 1.0F);
        const float s = net.last().count > 1 ? 1.25F : 1.0F;
        const Vector3 at{rail.x + out.x * (1.1F - 1.5F * in), Lerp(surface - .9F, rail.y + .1F, up) - .4F * std::max(0.0F, t - .8F) * 5, rail.z + out.z * (1.1F - 1.5F * in)};
        DrawModelEx(*bag, at, side, 9 * std::sin(time * 5) * (1 - t), {s, s, s}, WHITE);
        if (up < 1) DrawCylinderEx({at.x, at.y + 1.2F * s, at.z}, {rail.x, rail.y + 1.1F, rail.z}, .02F, .02F, 4, {185, 155, 98, 255});
        else if (in < 1) for (int k = 0; k < 6; ++k) {     // water running out of it
            const float fall = std::fmod(time * 2 + own(7, k), 1.0F);
            const Vector3 drop{at.x + .3F * (own(8, k) - .5F), at.y - fall * (at.y - surface), at.z + .3F * (own(9, k) - .5F)};
            DrawCylinderEx(drop, {drop.x, drop.y + .14F, drop.z}, .012F, .012F, 3, {205, 232, 240, 220});
        }
    }
}
}
