#include "outland/world/terrain/OpenSea.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <algorithm>
#include <cmath>

namespace outland::world::terrain {

void draw_open_sea(Vector3 camera, float land) {
    // Out to the horizon, in squares (the haze is worked out at their corners), just under the
    // sea that comes with the land.
    constexpr float cell = 256, out = 3700;
    const auto first = [&](float v) { return std::floor((v - out) / cell) * cell; };
    for (float x = first(camera.x); x < camera.x + out; x += cell)
        for (float z = first(camera.z); z < camera.z + out; z += cell) {
            const float dx = std::max(std::abs(x - camera.x), std::abs(x + cell - camera.x)), dz = std::max(std::abs(z - camera.z), std::abs(z + cell - camera.z));
            if (std::max(dx, dz) < land || std::hypot(x + cell * .5F - camera.x, z + cell * .5F - camera.z) > out) continue;
            float away = std::clamp((std::hypot(x + cell * .5F - camera.x, z + cell * .5F - camera.z) - land) / 900, 0.0F, 1.0F);
            away = away * away * (3 - 2 * away);
            DrawPlane({x + cell * .5F, layout::sea_level - .6F, z + cell * .5F}, {cell, cell}, ColorLerp({45, 104, 139, 255}, {0, 62, 128, 255}, away));
        }
}

}
