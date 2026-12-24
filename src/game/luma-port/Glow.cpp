#include "outland/game/luma-port/Glow.hpp"
#include "outland/game/skyline/Panels.hpp"

namespace outland::game::luma {
using namespace skyline;
namespace {
// The gantry's sheet (tools/luma-port_build.py).
constexpr Area port{4, 58, 506, 110}, name{4, 116, 194, 182}, limit{202, 116, 336, 182}, badge{255, 256, 503, 504},
    red{153, 1, 167, 15}, glass{168, 1, 182, 15};
constexpr float lamps_up = 41.7F;   // the red lamps on the top beam
}

Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        (void)panel(corners, uvs, normals, k, p);
        const auto shows = [&](const Area& a) { return a.holds(p.middle.x, p.middle.y); };
        const float up = (p.at[0].y + p.at[2].y) / 2;
        if (shows(port) || shows(name) || shows(limit) || shows(badge)) quad(out, p, p.at, p.uv, {225, 225, 215, 255}, {225, 225, 215, 255});
        else if (shows(red) && up > lamps_up) quad(out, p, p.at, p.uv, WHITE, WHITE);
        else if (shows(glass)) quad(out, p, p.at, p.uv, {255, 236, 190, 255}, {255, 236, 190, 255});
    }
    out.always = static_cast<int>(out.at.size() / 3);
    return out;
}

std::array<Flood, 2> floodlights(Vector3 base, float yaw) {
    const float a = yaw * DEG2RAD;
    const auto at = [&](float x, float y, float z) {
        return Vector3{base.x + x * std::cos(a) + z * std::sin(a), base.y + y, base.z - x * std::sin(a) + z * std::cos(a)};
    };
    // Under the badge of each side frame.
    return {{{at(-11, 23.8F, -6), at(-11, 0, -7), 14}, {at(-11, 23.8F, 6), at(-11, 0, 7), 14}}};
}
}
