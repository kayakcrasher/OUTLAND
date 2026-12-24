// The truck depot after dark: its office and both bays shine, its outer walls don't, and the light is
// its own inside.
#include "../../support/GlbPanels.hpp"
#include "outland/game/transporto/Depot.hpp"
#include "outland/game/transporto/Glow.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland;

int main() {
    const auto model = test::glb_panels(game::transporto::building);
    assert(model.at.size() == 7440U * 3);
    const auto s = game::transporto::shine(model.at, model.uv, model.normal);
    assert(s.windows == 0 && s.at.size() == static_cast<std::size_t>(s.always) * 3);
    assert(s.uv.size() * 3 == s.at.size() * 2 && s.colour.size() * 3 == s.at.size() * 4);
    int office = 0, bays[2]{}, outside = 0;
    for (std::size_t c = 0; c < s.at.size(); c += 18) {   // (a panel's six corners)
        const float x = (s.at[c] + s.at[c + 6]) / 2, y = (s.at[c + 1] + s.at[c + 7]) / 2, z = (s.at[c + 2] + s.at[c + 8]) / 2;
        if (std::abs(x) < 6 && z > -16.3F) ++office;
        else if (std::abs(x) < 17.87F && z > -11.01F) ++bays[x > 0];
        else { ++outside; assert(z < -11 && y > 2); }   // the signs, the lamps by the bays, the canopy
    }
    std::printf("%d panels lit in the office, %d and %d in the bays, %d outside\n", office, bays[0], bays[1], outside);
    assert(office > 100 && bays[0] > 60 && bays[1] > 60 && outside >= 8 && outside < 60);

    world::motor::Site depot{world::motor::Kind::Depot, "depot", {-560, 0, -52}, 90};
    const auto lit = [&](float x, float y, float z) { return game::transporto::lit(depot, depot.to_world({x, y, z})); };
    assert(lit(0, 1.7F, -6) > .75F && lit(12, 2, 0) > .75F && lit(-12, 2, 0) > .75F);
    assert(lit(0, 1.7F, -18) == 0 && lit(12, 2, -13) == 0 && lit(12, 2, 13) == 0 && lit(0, 9, 0) == 0 && lit(20, 2, 0) == 0);
    assert(lit(12, 2, -10.9F) < .05F && lit(12, 2, -9) > .2F && lit(12, 2, -9) < .6F);
    std::printf("Transporto glow tests passed\n");
}
