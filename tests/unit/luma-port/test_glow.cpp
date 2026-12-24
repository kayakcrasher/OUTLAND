// Porto Luma's cranes after dark: names, badge, cab and the red lamps on top, and floodlights that hang
// under the frame, clear of the hoist, over the lane the trucks load in.
#include "../../support/GlbPanels.hpp"
#include "outland/game/luma-port/Glow.hpp"
#include "outland/game/luma-port/Terminal.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland;

int main() {
    const auto model = test::glb_panels(game::luma::crane_model);
    assert(model.at.size() == 3344U * 3);
    const auto s = game::luma::shine(model.at, model.uv, model.normal);
    assert(s.windows == 0 && s.at.size() == static_cast<std::size_t>(s.always) * 3);
    int top = 0, cab = 0, signs = 0;
    for (std::size_t c = 0; c < s.at.size(); c += 18) {
        const float y = (s.at[c + 1] + s.at[c + 7]) / 2;
        ++(y > 41.7F ? top : y > 20 && y < 23 ? cab : signs);
        assert(y > 6);   // nothing down among the wheels
    }
    std::printf("%d panels of red lamps, %d of the cab, %d signs\n", top, cab, signs);
    assert(top >= 8 && cab >= 4 && signs >= 8);

    const Vector3 base{2240.5F, -28, -492};
    for (const auto& f : game::luma::floodlights(base, 0)) {
        assert(f.ground.y == base.y && f.bulb.y > base.y + 20 && f.bulb.y < base.y + 24.1F);
        assert(std::abs(std::abs(f.bulb.z - base.z) - 6) < .01F);
        assert(std::abs(f.ground.x - 2214) < f.radius + 7 && f.radius > 8);
        for (const bool ship : {false, true}) for (int i = 0; i <= 100; ++i)
            for (const auto& part : game::luma::parts(game::luma::sample(static_cast<float>(i) / 100, ship), base))
                assert(std::hypot(part.at.x - f.bulb.x, part.at.z - f.bulb.z) > 4);
    }
    std::printf("Luma port glow tests passed\n");
}
