#include "outland/game/police-hq/Glow.hpp"
#include "outland/game/skyline/Panels.hpp"
#include "outland/world/Policio.hpp"
#include <algorithm>

namespace outland::game::police_hq {
using namespace skyline;
namespace {
namespace hq = world::policio;
constexpr float roof = 11.99F;   // the soffit over the top floor
constexpr Area name{4, 4, 508, 58}, clock{142, 208, 276, 342}, lamp{329, 492, 350, 511};
constexpr Color warm{255, 214, 160, 255};

bool in_rooms(Vector3 p) {
    return std::abs(p.x) < hq::inner_half_x + .02F && std::abs(p.z) < hq::inner_half_z + .02F && p.y > hq::level(-1) - .01F && p.y < roof;
}
}

Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals) {
    Shine out;
    const std::size_t panels = corners.size() / 12;
    if (uvs.size() < panels * 8 || normals.size() < panels * 12) return out;
    for (std::size_t k = 0; k < panels; ++k) {
        Panel p{};
        (void)panel(corners, uvs, normals, k, p);   // (floors and plain colours count here too)
        const Vector3 at{(p.at[0].x + p.at[2].x) / 2, (p.at[0].y + p.at[2].y) / 2, (p.at[0].z + p.at[2].z) / 2};
        if (in_rooms(at)) {
            // Under the ceiling lamps: the floors brightest, and one pair of walls a shade over the other.
            const Color c = scaled(warm, p.out.y > .5F ? .6F : p.out.y < -.5F ? .46F : std::abs(p.out.z) > .5F ? .54F : .48F);
            p.out = {0, 0, 0};   // (on the surface itself: mats and signs lie millimetres apart)
            quad(out, p, p.at, p.uv, c, c);
        } else if (name.holds(p.middle.x, p.middle.y) || clock.holds(p.middle.x, p.middle.y) || lamp.holds(p.middle.x, p.middle.y)) {
            quad(out, p, p.at, p.uv, WHITE, WHITE);
        } else if (std::abs(std::abs(at.x) - 4.32F) < .3F && std::abs(at.z + 16) < .3F && at.y > 3.6F && at.y < 4.1F) {
            quad(out, p, p.at, p.uv, {255, 226, 170, 255}, {255, 226, 170, 255});   // the lanterns on the forecourt
        }
    }
    out.always = static_cast<int>(out.at.size() / 3);
    out.nearer = .0003F;
    return out;
}

float lit(Vector3 eye) {
    if (!hq::in_cellar(eye.x, eye.z)) return 0;
    const float y = eye.y - hq::hq_ground();
    if (y < hq::level(-1) || y > roof) return 0;
    const float in = hq::to_local(hq::hq_origin, hq::hq_yaw, eye.x, eye.z).y + hq::inner_half_z;
    return .8F * (y > 0 && y < 4 ? std::clamp(in / 4, 0.0F, 1.0F) : 1.0F);
}
}
