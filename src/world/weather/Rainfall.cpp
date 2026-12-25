#include "outland/world/weather/Rainfall.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace outland::world::weather {
namespace {
constexpr float falls = 11, lean = .13F, streak = .7F;   // m/s; metres downwind for each metre down; metres long
std::uint32_t mix(std::uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
float unit(std::uint32_t x) { return static_cast<float>(mix(x) & 0xFFFFFF) / static_cast<float>(0x1000000); }
// `v` moved by whole boxes to within half a box of `middle`.
float about(float v, float middle, float size) { return v - size * std::round((v - middle) / size); }
}

void Rainfall::clear() { *this = {}; }

int Rainfall::splashes() const {
    return static_cast<int>(std::count_if(splashes_.begin(), splashes_.end(), [](const Splash& s) { return s.age < splash_life; }));
}

bool Rainfall::floor_at(float x, float z, float& floor) const {
    // The highest of the four places round it: a roof's edge shelters a little beyond itself, never less.
    const int ix = static_cast<int>(std::floor(x / apart)), iz = static_cast<int>(std::floor(z / apart));
    floor = -1e9F;
    for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) {
        const Place& p = place(ix + a, iz + b);
        if (!p.known || p.x != ix + a || p.z != iz + b) return false;
        floor = std::max(floor, p.top);
    }
    return true;
}

void Rainfall::update(float dt, float rain, Vector3 camera, const Top& top, int asks) {
    if (!std::isfinite(dt) || dt <= 0) return;
    rain_ = std::clamp(rain, 0.0F, 1.0F);
    // (Kept small: a float's steps grow with the time.)
    time_ = std::fmod(time_ + dt, 4096.0F);
    for (auto& s : splashes_) s.age += dt;
    if (rain_ <= 0 || !std::isfinite(camera.x) || !std::isfinite(camera.y) || !std::isfinite(camera.z)) return;
    const int cx = static_cast<int>(std::floor(camera.x / apart)) - side / 2 + 1, cz = static_cast<int>(std::floor(camera.z / apart)) - side / 2 + 1;
    const auto look = [&](int x, int z) {
        auto& p = places_[static_cast<std::size_t>((x & (side - 1)) * side + (z & (side - 1)))];
        if (p.known && p.x == x && p.z == z) return false;
        p = {x, z, top(static_cast<float>(x) * apart, static_cast<float>(z) * apart), true};
        return true;
    };
    // Where the camera is first, then the rest in turn.
    const int hx = static_cast<int>(std::floor(camera.x / apart)), hz = static_cast<int>(std::floor(camera.z / apart));
    for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) asks -= look(hx + a, hz + b);
    for (int i = 0; i < side * side && asks > 0; ++i, next_ = (next_ + 1) % (side * side)) asks -= look(cx + next_ / side, cz + next_ % side);
    float over = 0;
    const bool roof = floor_at(camera.x, camera.z, over) && over > camera.y + .2F;
    sheltered_ += std::clamp((roof ? 1.0F : 0.0F) - sheltered_, -3 * dt, 3 * dt);
    // Splashes near by; each asks where it lands.
    owed_ = std::min(owed_ + dt * rain_ * 90, 3.0F);
    while (owed_ >= 1 && asks > -2) {
        owed_ -= 1; --asks;
        const float angle = unit(++roll_) * 2 * PI, away = 1.5F + 9 * std::sqrt(unit(++roll_));
        const float x = camera.x + std::cos(angle) * away, z = camera.z + std::sin(angle) * away;
        const float y = top(x, z);
        if (!std::isfinite(y) || y > camera.y + 1) continue;
        auto& oldest = *std::max_element(splashes_.begin(), splashes_.end(), [](const Splash& a, const Splash& b) { return a.age < b.age; });
        oldest = {{x, y + .03F, z}, 0};
    }
}

void Rainfall::draw(const Camera3D& camera, const sky::SkyState& sky, bool few, float clear) const {
    if (rain_ <= .01F && splashes() == 0) return;
    const Vector3 eye = camera.position, ahead = Vector3Normalize(Vector3Subtract(camera.target, eye));
    const Vector3 down{lean, -1, 0};
    // Lit by the sky: pale against a dark street, never brighter than the cloud.
    const float light = std::clamp(.35F + .65F * sky.daylight, 0.0F, 1.0F);
    const auto shade = [&](float k) { return static_cast<unsigned char>(k * light); };
    const unsigned char r = shade(196), g = shade(208), b = shade(222);
    rlDrawRenderBatchActive(); rlDisableDepthMask(); rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES);
    const int drops = static_cast<int>(static_cast<float>(few ? fewest : most) * std::sqrt(rain_));
    for (int i = 0; i < drops; ++i) {
        const auto n = static_cast<std::uint32_t>(i) * 4U;
        const float speed = falls * (.85F + .3F * unit(n + 1));
        // Each keeps to its own column of air, over and over, and a new column every time round.
        const float fallen = unit(n + 2) * tall + time_ * speed;
        const auto turn = static_cast<std::uint32_t>(fallen / tall);
        const float x = about(unit(n + 3 + turn * 7919U) * box, eye.x, box), z = about(unit(n + 4 + turn * 104729U) * box, eye.z, box);
        const float y = eye.y + tall * .55F - std::fmod(fallen, tall);
        const Vector3 head{x + lean * (eye.y - y), y, z}, to = Vector3Subtract(head, eye);
        const float away = Vector3Length(to);
        if (away < std::max(clear, .8F) || away > box * .5F || Vector3DotProduct(to, ahead) < 0) continue;
        float floor = 0;
        if (!floor_at(head.x, head.z, floor) || head.y - streak < floor) continue;
        const Vector3 tail = Vector3Add(head, Vector3Scale(down, streak));
        Vector3 across = Vector3CrossProduct(to, down);
        const float width = Vector3Length(across);
        if (width < 1e-3F) continue;
        across = Vector3Scale(across, (.003F + .001F * away) / width);
        // Fades with distance, and at its tail.
        const float edge = 1 - away / (box * .5F);
        const auto alpha = static_cast<unsigned char>(165 * std::min(1.0F, edge * 2.5F) * (.6F + .4F * rain_));
        rlColor4ub(r, g, b, 0); rlVertex3f(tail.x, tail.y, tail.z);
        rlColor4ub(r, g, b, alpha);
        rlVertex3f(head.x - across.x, head.y - across.y, head.z - across.z);
        rlVertex3f(head.x + across.x, head.y + across.y, head.z + across.z);
    }
    for (const auto& s : splashes_) {
        if (s.age >= splash_life) continue;
        const float t = s.age / splash_life, inner = .02F + .10F * t, outer = inner + .025F;
        const auto alpha = static_cast<unsigned char>(130 * (1 - t));
        rlColor4ub(r, g, b, alpha);
        for (int k = 0; k < 8; ++k) {
            const float a0 = static_cast<float>(k) * PI / 4, a1 = a0 + PI / 4;
            const auto corner = [&](float a, float radius) { rlVertex3f(s.at.x + std::cos(a) * radius, s.at.y, s.at.z + std::sin(a) * radius); };
            corner(a0, inner); corner(a1, outer); corner(a0, outer);
            corner(a0, inner); corner(a1, inner); corner(a1, outer);
        }
    }
    rlEnd();
    rlDrawRenderBatchActive(); rlEnableBackfaceCulling(); rlEnableDepthMask();
}
}
