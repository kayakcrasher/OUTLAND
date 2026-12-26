#include "outland/game/lan/Opening.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::lan {
namespace {
constexpr float sea = world::layout::sea_level;
float smooth(float t) { t = std::clamp(t, 0.0F, 1.0F); return t * t * (3 - 2 * t); }
constexpr const char* words = "OUTLAND LAN";
}

const std::array<Opening::Shot, 5>& Opening::shots() {
    static const std::array<Shot, 5> list{{
        // Verda City: in from the south-west, among its towers.
        {{-330, 112, 335}, {-150, 80, 205}, {20, 52, -10}, {60, 58, -60}, 8.0F},
        // The Sovaĝa mountains: round the north side of the summit, the sun behind.
        {{-1130, 285, -1850}, {-1270, 305, -1740}, {-1570, 225, -1420}, {-1600, 225, -1460}, 6.0F},
        // Up over its top, and the highlands stand behind it.
        {{-1215, 262, -1075}, {-1350, 352, -1210}, {-1780, 262, -1640}, {-1950, 175, -1810}, 6.5F},
        // The islands: out beside the high bridge to Marŝtono.
        {{-1590, 108, 1655}, {-1895, 62, 1995}, {-2060, 34, 1930}, {-2260, 14, 2095}, 8.5F},
        // Low over the water past the island's shore, into the sun.
        {{-2050, 26, 2470}, {-2215, 19, 2530}, {-2614, 30, 2668}, {-2779, 25, 2728}, 9.0F},
    }};
    return list;
}

float Opening::length() {
    float sum = 0;
    for (const auto& s : shots()) sum += s.seconds;
    return sum;
}

void Opening::start(int from_shot) {
    *this = {};
    shot_ = std::clamp(from_shot, 0, static_cast<int>(shots().size()) - 1);
    stage_ = Stage::Waiting;
}

void Opening::skip() {
    if (!skippable()) return;
    out_ = 1 - cover();   // from however black it is
    leaving_ = true;
}

void Opening::advance(float dt, bool ready) {
    dt = std::clamp(std::isfinite(dt) ? dt : 0.0F, 0.0F, .1F);   // (the frame after a load can take seconds)
    if (stage_ == Stage::Off) return;
    if (leaving_) {
        out_ -= dt / (fade * .6F);
        if (out_ > 0) return;
        leaving_ = false;
        stage_ = Stage::Landing;
        waited_ = 0;
        return;
    }
    switch (stage_) {
    case Stage::Waiting:
        waited_ += dt;
        if (waited_ > .15F && (ready || waited_ > patience)) {stage_ = Stage::Rolling; time_ = 0;}
        break;
    case Stage::Rolling:
        time_ += dt;
        if (time_ < shots()[static_cast<std::size_t>(shot_)].seconds) break;
        waited_ = time_ = 0;
        if (shot_ + 1 < static_cast<int>(shots().size())) {++shot_; stage_ = Stage::Waiting;}
        else stage_ = Stage::Landing;
        break;
    case Stage::Landing:
        waited_ += dt;
        if (waited_ > .15F && (ready || waited_ > patience)) {stage_ = Stage::Clearing; time_ = 0;}
        break;
    case Stage::Clearing:
        time_ += dt;
        if (time_ >= fade) stop();
        break;
    case Stage::Off: break;
    }
}

float Opening::cover() const {
    if (leaving_) return std::clamp(1 - out_, 0.0F, 1.0F);
    switch (stage_) {
    case Stage::Off: return 0;
    case Stage::Waiting: case Stage::Landing: return 1;
    case Stage::Clearing: return 1 - smooth(time_ / fade);
    case Stage::Rolling: break;
    }
    const float left = shots()[static_cast<std::size_t>(shot_)].seconds - time_;
    return 1 - smooth(std::min(time_, left) / fade);
}

float Opening::letters() const {
    if (!filming() || shot_ + 1 < static_cast<int>(shots().size())) return -1;
    return stage_ == Stage::Rolling ? time_ - lettering : -1;
}

void Opening::aim(Camera3D& camera) const {
    const auto& s = shots()[static_cast<std::size_t>(shot_)];
    // Nearly even, a little softer at both ends: a drone, not a crane.
    const float t = std::clamp(time_ / s.seconds, 0.0F, 1.0F), k = t * .7F + smooth(t) * .3F;
    camera.position = Vector3Lerp(s.eye_from, s.eye_to, k);
    camera.target = Vector3Lerp(s.look_from, s.look_to, k);
    camera.up = {0, 1, 0};
    camera.fovy = fov;
}

void Opening::draw_open_sea(Vector3 camera, float land) {
    // Out to the horizon, in squares (the haze is worked out at their corners), just under the
    // sea that comes with the land.
    constexpr float cell = 256, out = 3700;
    const auto first = [&](float v) { return std::floor((v - out) / cell) * cell; };
    for (float x = first(camera.x); x < camera.x + out; x += cell)
        for (float z = first(camera.z); z < camera.z + out; z += cell) {
            const float dx = std::max(std::abs(x - camera.x), std::abs(x + cell - camera.x)), dz = std::max(std::abs(z - camera.z), std::abs(z + cell - camera.z));
            if (std::max(dx, dz) < land || std::hypot(x + cell * .5F - camera.x, z + cell * .5F - camera.z) > out) continue;
            const float away = smooth((std::hypot(x + cell * .5F - camera.x, z + cell * .5F - camera.z) - land) / 900);
            DrawPlane({x + cell * .5F, sea - .6F, z + cell * .5F}, {cell, cell}, ColorLerp({45, 104, 139, 255}, {0, 62, 128, 255}, away));
        }
}

void Opening::seek(float seconds) {
    start();
    stage_ = Stage::Rolling;
    for (shot_ = 0; shot_ + 1 < static_cast<int>(shots().size()) && seconds >= shots()[static_cast<std::size_t>(shot_)].seconds; ++shot_)
        seconds -= shots()[static_cast<std::size_t>(shot_)].seconds;
    time_ = std::clamp(seconds, 0.0F, shots()[static_cast<std::size_t>(shot_)].seconds);
}

void Opening::draw(const Camera3D& camera, int width, int height, const Font& font, const char* how_to_skip) const {
    if (!active()) return;
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    if (const float t = letters(); t > 0) {
        // Where the sea meets the sky: the letters come up out of it, and lie in the water below.
        const Vector3 ahead = Vector3Normalize({camera.target.x - camera.position.x, 0, camera.target.z - camera.position.z});
        const Vector2 far = GetWorldToScreenEx({camera.position.x + ahead.x * 4000, sea, camera.position.z + ahead.z * 4000}, camera, width, height);
        const float line = std::clamp(far.y, h * .3F, h * .8F);
        const float spacing_of = .16F;
        float size = h * .2F;
        const auto wide = [&](float s) { return MeasureTextEx(font, words, s, s * spacing_of).x; };
        if (wide(size) > w * .84F) size *= w * .84F / wide(size);
        float x = w * .5F - wide(size) * .5F;
        for (int i = 0; words[i]; ++i) {
            const char letter[2]{words[i], 0};
            const float up = smooth((t - static_cast<float>(i) * .16F) / 1.1F);
            const Vector2 box = MeasureTextEx(font, letter, size, 0);
            if (up > 0 && words[i] != ' ') {
                const float rise = size * .82F * up;   // (the letters' feet: a font's box goes on below them)
                BeginScissorMode(0, 0, width, static_cast<int>(line));
                DrawTextEx(font, letter, {x + size * .03F, line - rise + size * .03F}, size, 0, Fade(Color{20, 34, 44, 255}, .5F * up));
                DrawTextEx(font, letter, {x, line - rise}, size, 0, Fade(Color{250, 246, 232, 255}, up));
                EndScissorMode();
                // Its light on the water: short strokes, broken by the swell.
                for (int k = 0; k < 7; ++k) {
                    const float depth = static_cast<float>(k) / 7, y = line + size * (.05F + .5F * depth);
                    const float sway = std::sin(t * 1.7F + static_cast<float>(k) * 1.9F + static_cast<float>(i)) * size * .035F;
                    const float part = box.x * (.8F - .35F * depth);
                    DrawRectangleRec({x + (box.x - part) * .5F + sway, y, part, std::max(1.0F, size * .018F)}, Fade(Color{250, 240, 214, 255}, .34F * up * (1 - depth)));
                }
            }
            x += box.x + size * spacing_of;
        }
    }
    if (filming() || leaving_) {
        const int bar = static_cast<int>(h * .085F);
        DrawRectangle(0, 0, width, bar, BLACK);
        DrawRectangle(0, height - bar, width, bar, BLACK);
    }
    if (const float black = cover(); black > 0) DrawRectangle(0, 0, width, height, Fade(BLACK, black));
    // How to skip: said at the start, then out of the picture.
    const float said = shot_ == 0 ? std::clamp(5 - time_, 0.0F, 1.0F) : 0;
    if (skippable() && how_to_skip && said > 0) {
        const float size = std::max(12.0F, h * .026F);
        const Vector2 box = MeasureTextEx(font, how_to_skip, size, 1);
        DrawTextEx(font, how_to_skip, {w - box.x - h * .04F, h - h * .0425F - box.y * .5F}, size, 1, Fade(Color{220, 226, 214, 255}, .7F * said));
    }
}

}
