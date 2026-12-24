#include "outland/game/skyline/Kristala.hpp"
#include "outland/game/skyline/Panels.hpp"
#include <algorithm>

namespace outland::game::skyline::kristala {
namespace {
namespace t = world::tower;
// The curtain wall's picture (tools/generate_city_kit.py, curtain_wall()), in its 64ths: two panes
// between mullions, the spandrel below them.
constexpr float px = 1.0F / 64, pane_top = 1.5F * px, pane_bottom = 54.5F * px;
constexpr float bay = 3;

struct Window { std::array<Vector3, 4> at; Vector3 out; Color top, bottom; std::uint32_t order; };

// Plain light on an upright or level piece of the building, seen from the side `out` points to.
void light(Shine& s, std::array<Vector3, 4> at, Vector3 out, Color bottom, Color top) {
    Panel p{};
    p.out = out;
    quad(s, p, at, {}, bottom, top);
}
// A piece of wall facing along z (`dir` -1 or 1) or along x, and a floor or ceiling.
void wall_z(Shine& s, float x0, float x1, float y0, float y1, float z, float dir, Color b, Color c) {
    if (dir < 0) std::swap(x0, x1);
    light(s, {{{x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}}}, {0, 0, dir}, b, c);
}
void wall_x(Shine& s, float z0, float z1, float y0, float y1, float x, float dir, Color b, Color c) {
    if (dir > 0) std::swap(z0, z1);
    light(s, {{{x, y0, z0}, {x, y0, z1}, {x, y1, z1}, {x, y1, z0}}}, {dir, 0, 0}, b, c);
}
void level(Shine& s, float x0, float x1, float z0, float z1, float y, float dir, Color c) {
    if (dir < 0) std::swap(z0, z1);
    light(s, {{{x0, y, z0}, {x0, y, z1}, {x1, y, z1}, {x1, y, z0}}}, {0, dir, 0}, c, c);
}
// The panes of a glass wall on the bays' grid between a0 and a1.
template <typename Wall> void panes(float a0, float a1, Wall&& wall) {
    const float half_bay = bay / 2, frame = 1.5F * px * bay;
    for (float a = std::floor(a0 / half_bay) * half_bay; a < a1; a += half_bay) {
        const float from = std::max(a + frame, a0), to = std::min(a + half_bay - frame, a1);
        if (to - from > .2F) wall(from, to);
    }
}
}

Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    out.plain = true;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;

    // The lobby: its glass on three sides and round the way in, and what shows through that.
    constexpr Color glass_low{112, 84, 48, 255}, glass_high{176, 136, 82, 255}, stone{122, 110, 92, 255}, core{62, 55, 46, 255}, white{140, 126, 104, 255};
    const float sill = t::lobby_height * 9.5F * px, head = t::lobby_height * (1 - pane_top), in = t::half - .25F;
    panes(-t::half, -2.5F, [&](float a, float b) { wall_z(out, a, b, sill, head, -t::half, -1, glass_low, glass_high); });
    panes(2.5F, t::half, [&](float a, float b) { wall_z(out, a, b, sill, head, -t::half, -1, glass_low, glass_high); });
    panes(-2.5F, 2.5F, [&](float a, float b) { wall_z(out, a, b, 3.65F, head, -t::half, -1, glass_low, glass_high); });
    for (const float side : {-1.0F, 1.0F})
        panes(-in, in, [&](float a, float b) { wall_x(out, a, b, sill, head, side * t::half, side, glass_low, glass_high); });
    level(out, -in, in, -in, in, t::lobby_floor, 1, stone);
    level(out, -t::half, t::half, -t::half, t::half, t::lobby_height, -1, white);
    wall_z(out, -4, 4, t::lobby_floor, t::lobby_height, 4, -1, core, core);
    // The penthouse: its glass, the ceiling and the elevator's core behind the open front, the terrace, the pool.
    const float fl = t::penthouse_floor, roof = fl + t::penthouse_height;
    constexpr Color home_low{120, 90, 54, 255}, home_high{196, 150, 92, 255};
    const float top = roof - t::lobby_height * pane_top;
    panes(-t::suite_x, -6, [&](float a, float b) { wall_z(out, a, b, fl, top, t::suite_z0, -1, home_low, home_high); });
    panes(6, t::suite_x, [&](float a, float b) { wall_z(out, a, b, fl, top, t::suite_z0, -1, home_low, home_high); });
    panes(-6, 6, [&](float a, float b) { wall_z(out, a, b, fl + 2.6F, top, t::suite_z0, -1, home_low, home_high); });
    panes(-t::suite_x, t::suite_x, [&](float a, float b) { wall_z(out, a, b, fl, top, t::suite_z1, 1, home_low, home_high); });
    for (const float side : {-1.0F, 1.0F})
        panes(t::suite_z0 + .2F, t::suite_z1 - .2F, [&](float a, float b) { wall_x(out, a, b, fl, top, side * t::suite_x, side, home_low, home_high); });
    level(out, -t::suite_x, t::suite_x, t::suite_z0, t::suite_z1, roof, -1, white);
    wall_z(out, -3, 3, fl, roof, 5, -1, core, core);
    level(out, -t::terrace, t::terrace, -t::terrace, t::terrace, fl, 1, {58, 40, 22, 255});
    level(out, -6.8F, 2.8F, -10.8F, -8.2F, fl + .31F, 1, {40, 150, 190, 255});
    // The gold cap under the spire, lit from below.
    constexpr float cap = 4.4F;
    constexpr Color gold{255, 206, 104, 255};
    const float low = roof + .3F + 7;
    for (const float side : {-1.0F, 1.0F}) {
        wall_z(out, -cap, cap, low, low + .4F, side * cap, side, gold, gold);
        wall_x(out, -cap, cap, low, low + .4F, side * cap, side, gold, gold);
    }
    level(out, -cap, cap, -cap, cap, low, -1, scaled(gold, .8F));
    out.always = static_cast<int>(out.at.size() / 3);

    // The offices: one to a bay, both its panes lit together.
    std::vector<Window> windows;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        if (!panel(corners, uvs, normals, k, p)) continue;
        const float u0 = std::min(p.uv[0].x, p.uv[1].x) / sheet, u1 = std::max(p.uv[0].x, p.uv[1].x) / sheet;
        const float v0 = std::min(p.uv[0].y, p.uv[3].y) / sheet, v1 = std::max(p.uv[0].y, p.uv[3].y) / sheet;
        for (int row = static_cast<int>(std::floor(v0 + .01F)); static_cast<float>(row) + .5F < v1; ++row)
            for (int half = static_cast<int>(std::floor(u0 * 2)); static_cast<float>(half) < u1 * 2; ++half) {
                const float a = static_cast<float>(half) * .5F, y = static_cast<float>(row);
                const float x0 = std::max(a + 1.5F * px, u0), x1 = std::min(a + .5F - 1.5F * px, u1);
                if (x1 - x0 < .08F) continue;
                const auto office = static_cast<std::uint32_t>(static_cast<int>(std::floor(a)) + 64);
                const auto seed = mixed(static_cast<std::uint32_t>(k) * 7919U + static_cast<std::uint32_t>(row + 64) * 131U + office + 1U);
                const Color c = scaled(lamplight(seed), .85F);
                windows.push_back({part(p, {x0 * sheet, (y + pane_top) * sheet, x1 * sheet, (y + pane_bottom) * sheet}), p.out, c, scaled(c, .55F), seed});
            }
    }
    std::stable_sort(windows.begin(), windows.end(), [](const Window& a, const Window& b) { return a.order < b.order; });
    for (const auto& w : windows) light(out, w.at, w.out, w.bottom, w.top);
    out.windows = static_cast<int>(windows.size());
    return out;
}

float lit(const t::Site& site, Vector3 eye) {
    const auto p = site.to_local(eye);
    if (std::abs(p.x) < t::half && std::abs(p.z) < t::half && p.y > 0 && p.y < t::lobby_height) return .8F * std::clamp((p.z + t::half) / 4, 0.0F, 1.0F);
    if (std::abs(p.x) < t::suite_x && p.z > t::suite_z0 && p.z < t::suite_z1 && p.y > t::penthouse_floor && p.y < t::penthouse_floor + t::penthouse_height)
        return .8F * std::clamp((p.z - t::suite_z0) / 3, 0.0F, 1.0F);
    return 0;
}
}
