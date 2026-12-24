// Kristala Turo after dark: every light lies on the tower's own walls, floors and ceilings and faces
// away from them, its offices are lit on all sides and floors, and its rooms are lit inside only.
#include "../../support/GlbPanels.hpp"
#include "outland/game/skyline/Kristala.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland;
namespace tower = world::tower;

int main() {
    const auto glass = test::glb_panels(tower::model);
    assert(glass.at.size() == 32U * 3);
    const auto s = game::skyline::kristala::shine(glass.at, glass.uv, glass.normal);
    const std::size_t corners = s.at.size() / 3;
    std::printf("%d windows, %d corners always lit\n", s.windows, s.always);
    assert(s.plain && s.windows > 1200 && s.windows < 1800 && s.always > 300);
    assert(corners == static_cast<std::size_t>(s.always + s.windows * 6) && s.uv.size() == corners * 2 && s.colour.size() == corners * 4);

    world::physics::MeshCollisionLibrary::add_root(".");
    const auto* mesh = world::physics::MeshCollisionLibrary::get(tower::model);
    assert(mesh);
    int lobby = 0, home = 0, cap = 0, off = 0;
    std::array<int, 4> sides{};
    std::array<int, tower::office_floors> floors{};
    for (std::size_t t = 0; t < corners; t += 3) {
        const auto p = [&](std::size_t k) { return Vector3{s.at[(t + k) * 3], s.at[(t + k) * 3 + 1], s.at[(t + k) * 3 + 2]}; };
        const Vector3 a = p(0), b = p(1), c = p(2);
        const Vector3 u{b.x - a.x, b.y - a.y, b.z - a.z}, v{c.x - a.x, c.y - a.y, c.z - a.z};
        Vector3 n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        const float l = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        assert(l > .001F);
        n = {n.x / l, n.y / l, n.z / l};
        const Vector3 m{(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, (a.z + b.z + c.z) / 3 + 5};   // (the library centres a model)
        float f = 1;
        Vector3 wall{};
        const bool on = mesh->segment({m.x + n.x * .005F, m.y + n.y * .005F, m.z + n.z * .005F}, {m.x - n.x * .1F, m.y - n.y * .1F, m.z - n.z * .1F}, f, wall) && f * .105F < .04F;
        if (!on) { ++off; std::printf("nothing behind %.2f %.2f %.2f (%.0f %.0f %.0f)\n", m.x, m.y, m.z - 5, n.x, n.y, n.z); }
        if (t < static_cast<std::size_t>(s.always)) { ++(m.y < 6.1F ? lobby : m.y < 94 ? home : cap); continue; }
        ++sides[std::abs(n.x) > .5F ? (n.x > 0 ? 0 : 1) : (n.z > 0 ? 2 : 3)];
        const int floor = static_cast<int>((m.y - tower::lobby_height) / tower::storey);
        assert(floor >= 0 && floor < tower::office_floors);
        ++floors[static_cast<std::size_t>(floor)];
    }
    assert(off == 0 && lobby > 40 && home > 40 && cap == 10);
    for (const int n : sides) assert(n > s.windows * 2 / 5 && n < s.windows * 3 / 5);
    for (const int n : floors) assert(n > 80);

    const tower::Site site{tower::site, tower::site_yaw};
    const auto lit = [&](float x, float y, float z) { return game::skyline::kristala::lit(site, site.to_world({x, y, z})); };
    assert(lit(0, 1.8F, 0) > .75F && lit(0, tower::penthouse_floor + 1.7F, 2) > .75F);
    assert(lit(0, 1.8F, -16) == 0 && lit(0, 1.8F, -12.9F) < .05F && lit(0, 40, 0) == 0);
    assert(lit(0, tower::penthouse_floor + 1.7F, -9) == 0);   // out on the terrace
    std::printf("Kristala Turo tests passed\n");
}
