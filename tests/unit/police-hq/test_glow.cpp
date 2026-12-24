// The police headquarters after dark: its rooms, name and lamps shine, and the light is its own inside.
#include "../../support/GlbPanels.hpp"
#include "outland/game/police-hq/Glow.hpp"
#include "outland/world/Policio.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland;

int main() {
    const auto model = test::glb_panels("assets/police-hq/cefejo.glb");
    assert(model.at.size() == 15000U * 3);
    const auto s = game::police_hq::shine(model.at, model.uv, model.normal);
    assert(s.windows == 0 && s.always > 0 && s.at.size() == static_cast<std::size_t>(s.always) * 3);
    assert(s.uv.size() * 3 == s.at.size() * 2 && s.colour.size() * 3 == s.at.size() * 4);
    int rooms = 0, outside = 0, high = 0, floor[4]{};
    for (std::size_t c = 0; c < s.at.size(); c += 18) {   // (a panel's six corners)
        const float x = (s.at[c] + s.at[c + 6]) / 2, y = (s.at[c + 1] + s.at[c + 7]) / 2, z = (s.at[c + 2] + s.at[c + 8]) / 2;
        const bool in = std::abs(x) < 12.73F && std::abs(z) < 9.73F && y < 12;
        ++(in ? rooms : outside);
        if (in) ++floor[std::clamp(static_cast<int>(std::floor((y + 3.76F) / 4)), 0, 3)];
        // Outside: the name, the clock, the blue lamps, the lanterns and the crown's; never the walls.
        if (!in) { assert(z < -6 && z > -17); high += y > 18; }
    }
    std::printf("%d panels lit in the rooms (%d %d %d %d by floor), %d outside\n", rooms, floor[0], floor[1], floor[2], floor[3], outside);
    for (const int n : floor) assert(n > 100);
    assert(outside >= 20 && outside < 80 && high >= 4);

    // The rooms' light at the eye: on every floor, none in the street, on the roof or at the threshold.
    using world::policio::hq_point;
    for (int n = -1; n < 3; ++n) assert(game::police_hq::lit(hq_point(0, world::policio::level(n) + 1.6F, 0)) > .75F);
    assert(game::police_hq::lit(hq_point(0, 1.8F, -12)) == 0 && game::police_hq::lit(hq_point(0, 14, 0)) == 0);
    assert(game::police_hq::lit(hq_point(0, 1.8F, -9.6F)) < .05F);
    const float step = game::police_hq::lit(hq_point(0, 1.8F, -8));
    assert(step > .2F && step < .6F);
    std::printf("Police HQ glow tests passed\n");
}
