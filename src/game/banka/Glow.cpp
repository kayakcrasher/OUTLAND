#include "outland/game/banka/Glow.hpp"
#include "outland/game/skyline/Panels.hpp"
#include <algorithm>

namespace outland::game::banka {
using namespace skyline;
namespace {
// Plain light: the middle of the sheet's white swatch.
constexpr std::array<Vector2, 4> plain{{{289, 501}, {289, 501}, {289, 501}, {289, 501}}};
// A front in the sheet (Atlas.facade): where it starts, its grid of windows and the glass in each.
struct Front { float x, y; int columns, rows; float w, h, gap; Area area() const { return {x, y, x + columns * w, y + rows * h}; } };
constexpr std::array<Front, 4> offices{{{4, 4, 10, 8, 24, 25, 4}, {256, 4, 10, 8, 24, 25, 1}, {4, 218, 10, 8, 24, 25, 5}, {256, 218, 10, 8, 24, 25, 2}}};
constexpr std::array<Front, 2> banking{{{4, 4, 12, 13, 16, 19, 1}, {202, 4, 9, 6, 16, 19, 1}}};
constexpr Front shop{4, 434, 10, 1, 24, 50, 2}, hall{202, 126, 9, 1, 16, 80, 2};
constexpr Area doors{258, 434, 330, 484}, name{4, 258, 344, 306}, crest{354, 5, 506, 157};
constexpr Color warm{255, 200, 124, 255};

struct Pane { Panel panel; std::array<Vector3, 4> at; Color top, bottom; };
struct Window { std::uint32_t order; std::array<Pane, 2> panes; };

// Two panes to a window, either side of its mullion.
void windows_of(const Panel& p, const Front& f, bool arched, float sill, std::uint32_t seed, std::vector<Window>& out) {
    const float x0 = std::min(p.uv[0].x, p.uv[1].x) - 1, x1 = std::max(p.uv[0].x, p.uv[1].x) + 1;
    for (int i = 0; i < f.columns; ++i) for (int j = 0; j < f.rows; ++j) {
        const float u = f.x + f.w * static_cast<float>(i), v = f.y + f.h * static_cast<float>(j), mid = u + std::floor(f.w / 2);
        if (u < x0 || u + f.w > x1) continue;   // (the short sides show only some of the columns)
        const auto one = mixed(seed + static_cast<std::uint32_t>(j * 31 + i + 1));
        const Color top = lamplight(one), bottom = scaled(top, .6F);
        const float left = u + f.gap + .5F, right = u + f.w - f.gap, base = v + f.h - sill, head = v + 3;
        Window w{one, {{{p, part(p, {left, head, mid - .5F, base}), top, bottom}, {p, part(p, {mid + 1.5F, head, right, base}), top, bottom}}}};
        if (arched) {
            // (Under a round arch: the outer top corners come in and down to it.)
            for (std::size_t k = 0; k < 2; ++k) {
                const float edge = k == 0 ? left : right;
                for (auto& corner : w.panes[k].at) {
                    const Vector3 square = p.shows(edge, head);
                    if (std::abs(corner.x - square.x) + std::abs(corner.y - square.y) + std::abs(corner.z - square.z) < .01F) corner = p.shows(edge, v + 9);
                }
            }
        }
        out.push_back(w);
    }
}
// Frontage at the street, seen through its glass: dim enough to keep the frames in sight.
void frontage(Shine& out, const Panel& p, const Front& f, float glow) {
    const float x0 = std::min(p.uv[0].x, p.uv[1].x) - 1, x1 = std::max(p.uv[0].x, p.uv[1].x) + 1;
    for (int i = 0; i < f.columns; ++i) {
        const float u = f.x + f.w * static_cast<float>(i);
        if (u < x0 || u + f.w > x1) continue;
        quad(out, p, part(p, {u + f.gap + .5F, f.y + 3, u + f.w - f.gap, f.y + f.h - 6}), plain, scaled(warm, glow), scaled(warm, glow * .7F));
    }
}
void finish(Shine& out, std::vector<Window>& windows) {
    out.always = static_cast<int>(out.at.size() / 3);
    std::sort(windows.begin(), windows.end(), [](const Window& a, const Window& b) { return a.order < b.order; });
    for (const auto& w : windows) for (const auto& pane : w.panes) quad(out, pane.panel, pane.at, plain, pane.bottom, pane.top);
    out.windows = static_cast<int>(windows.size());
    out.each = 12;
}
}

Shine office_shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    std::vector<Window> windows;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        if (!panel(corners, uvs, normals, k, p)) continue;
        for (std::size_t style = 0; style < offices.size(); ++style)
            if (offices[style].area().holds(p.middle.x, p.middle.y)) windows_of(p, offices[style], style == 2, style == 0 || style == 1 ? 5.0F : 6.0F, static_cast<std::uint32_t>(k * 977 + style * 7919), windows);
        if (shop.area().holds(p.middle.x, p.middle.y)) frontage(out, p, shop, .4F);
        if (doors.holds(p.middle.x, p.middle.y)) for (const float x : {266.0F, 296.0F}) quad(out, p, part(p, {x + 1, 442, x + 24, 478}), plain, scaled(warm, .5F), scaled(warm, .4F));
    }
    finish(out, windows);
    return out;
}

Shine bank_shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    std::vector<Window> windows;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        if (!panel(corners, uvs, normals, k, p)) continue;
        for (std::size_t part_of = 0; part_of < banking.size(); ++part_of)
            if (banking[part_of].area().holds(p.middle.x, p.middle.y)) windows_of(p, banking[part_of], false, 5, static_cast<std::uint32_t>(k * 977 + part_of * 7919), windows);
        // (Not the hall's inner faces: from inside, its glass looks out on the night.)
        const Vector3 at = p.shows(p.middle.x, p.middle.y);
        if (hall.area().holds(p.middle.x, p.middle.y) && at.x * p.out.x + at.z * p.out.z > 0) frontage(out, p, hall, .34F);
        // Its name and its stars, as they are painted.
        if (name.holds(p.middle.x, p.middle.y)) quad(out, p, p.at, p.uv, WHITE, WHITE);
        if (crest.holds(p.middle.x, p.middle.y)) quad(out, p, p.at, p.uv, {225, 225, 215, 255}, {225, 225, 215, 255});
    }
    finish(out, windows);
    return out;
}
}
