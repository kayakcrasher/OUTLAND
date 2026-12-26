#include "outland/game/flats/Glow.hpp"
#include "outland/game/skyline/Panels.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::flats {
using namespace skyline;
namespace {
// The sheet, in its own pixels (tools/verda_flats.py, Sheet).
constexpr Area sash{160, 0, 224, 96}, french{224, 0, 288, 112}, display{320, 0, 480, 112}, shop_door{480, 0, 512, 112},
    floor_tiles{192, 200, 288, 296}, flat_door{288, 160, 336, 256}, boxes{336, 160, 448, 224}, name{288, 272, 480, 304},
    hall{0, 296, 160, 432}, lamp{464, 224, 496, 256};
constexpr std::array<Vector2, 4> plain{{{60, 500}, {60, 500}, {60, 500}, {60, 500}}};   // the white swatch
// The rows of panes, down from the top of the window: a sash's, and a balcony door's.
constexpr std::array<Vector2, 3> sash_rows{{{12, 26}, {30, 58}, {62, 90}}}, french_rows{{{12, 28}, {32, 56}, {60, 84}}};
struct Window { std::uint32_t order; Panel panel; bool door; };
}

Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    std::vector<Window> windows;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        const bool upright = panel(corners, uvs, normals, k, p);
        const auto shows = [&](const Area& a) { return a.holds(p.middle.x, p.middle.y); };
        const auto painted = [&](float level) { quad(out, p, p.at, p.uv, scaled({255, 226, 178, 255}, level), scaled({255, 226, 178, 255}, level)); };
        if (shows(floor_tiles)) painted(.42F);   // (the hall's: it lies flat)
        else if (shows(lamp)) quad(out, p, p.at, p.uv, WHITE, WHITE);
        else if (!upright) continue;
        else if (shows(sash) || shows(french))
            windows.push_back({mixed(static_cast<std::uint32_t>(k * 97 + 11)), p, shows(french)});
        else if (shows(display) || shows(shop_door)) painted(.62F);
        else if (shows(name)) painted(.8F);
        else if (shows(hall) || shows(flat_door) || shows(boxes)) painted(.42F);
    }
    out.always = static_cast<int>(out.at.size() / 3);
    std::sort(windows.begin(), windows.end(), [](const Window& a, const Window& b) { return a.order < b.order; });
    for (const auto& w : windows) {
        const Color top = lamplight(w.order), low = scaled(top, .6F);
        const Area& a = w.door ? french : sash;
        for (const auto& row : w.door ? french_rows : sash_rows)
            for (const float x : {a.x0 + 5.5F, a.x0 + 34.5F})
                quad(out, w.panel, part(w.panel, {x, row.x, x + 24, row.y}), plain, low, top);
    }
    out.windows = static_cast<int>(windows.size());
    out.each = 36;
    out.lit = homes_lit;
    return out;
}

float homes_lit(float hour) {
    // Up before work, out all day, home by evening.
    static constexpr std::array<Vector2, 9> day{{{0, .2F}, {2, .07F}, {4.5F, .07F}, {6.5F, .45F}, {8.5F, .25F}, {16, .2F}, {19, .68F}, {21.5F, .7F}, {24, .2F}}};
    hour = std::fmod(std::fmod(hour, 24.0F) + 24, 24.0F);
    for (std::size_t k = 1; k < day.size(); ++k)
        if (hour <= day[k].x) return Lerp(day[k - 1].y, day[k].y, (hour - day[k - 1].x) / (day[k].x - day[k - 1].x));
    return day.back().y;
}
}
