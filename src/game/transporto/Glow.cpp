#include "outland/game/transporto/Glow.hpp"
#include "outland/game/skyline/Panels.hpp"
#include <algorithm>

namespace outland::game::transporto {
using namespace skyline;
namespace {
// The hall (tools/transporto_build.py, hall()): a bay either side of the office, open front and back.
constexpr float half = 17.86F, front = -11, back = 11, office = 6, office_front = -16.21F, roof = 8.01F;
// Its sheet: the name, the wheel, the numbers over the bays, the lamps' swatch.
constexpr Area name{4, 17, 508, 69}, wheel{4, 73, 204, 273}, numbers{209, 73, 384, 136}, lamp{218, 1, 231, 15};
constexpr Color warm{255, 220, 168, 255};

bool in_rooms(Vector3 p) {
    if (p.y < .09F || p.y > roof) return false;
    return (std::abs(p.x) < half && p.z > front && p.z < back + .01F) || (std::abs(p.x) < office && p.z > office_front && p.z < back);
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
        const auto shows = [&](const Area& a) { return a.holds(p.middle.x, p.middle.y); };
        Color c;
        if (shows(lamp) || (at.z < front && (shows(name) || shows(wheel) || shows(numbers)))) c = WHITE;
        // The room's own surfaces: the walls' outer faces lie just past it, facing away.
        else if (in_rooms(at) && !(p.out.z < -.5F && at.z < front + .3F && std::abs(at.x) > office)) {
            c = scaled(warm, p.out.y > .5F ? .56F : p.out.y < -.5F ? .44F : std::abs(p.out.z) > .5F ? .52F : .46F);
        } else if (p.out.y < -.5F && at.z < office_front && at.y > 3 && at.y < 3.5F) c = scaled(warm, .5F);   // under the canopy
        else continue;
        p.out = {0, 0, 0};   // (on the surface itself: paint and signs lie millimetres apart)
        quad(out, p, p.at, p.uv, c, c);
    }
    out.always = static_cast<int>(out.at.size() / 3);
    out.nearer = .0003F;
    return out;
}

float lit(const world::motor::Site& depot, Vector3 eye) {
    const Vector3 p = depot.to_local(eye);
    if (!in_rooms(p)) return 0;
    const float in = std::min(p.z - (std::abs(p.x) < office ? office_front : front), back - p.z);
    return .8F * std::clamp(in / 4, 0.0F, 1.0F);
}
}
