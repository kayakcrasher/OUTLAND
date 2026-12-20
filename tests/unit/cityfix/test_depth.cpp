#include "outland/render/cityfix/Depth.hpp"
#include <cassert>

using namespace outland::cityfix;

int main() {
    constexpr double normal = .05;
    const double street = near_plane(-105, -21, false, false, normal);
    const double close = near_plane(0, 0, true, false, normal);
    // The north walk-up glass stands 4 cm proud of the brickwork.
    // Calculate the separation in a 24-bit perspective depth buffer.
    auto levels = [](double n, double distance) {
        return 16777215. * 4000 * n / (4000 - n) * (.04 / (distance * (distance + .04)));
    };
    assert(levels(normal, 178) > 1 && levels(normal, 178) < 2);
    assert(levels(street, 178) > 6 && levels(street, 300) > 2);
    assert(levels(close, 178) > 3 && close < .24);
    assert(near_plane(0, 0, false, true, normal) == .6);
    assert(near_plane(1750, -400, false, false, normal) == normal);
    assert(near_plane(0, -1800, true, false, normal) == normal);
    const auto approach = near_plane(-825, 0, false, false, normal);
    assert(approach > normal && approach < street);
    for (double n : {street, close, approach})
        assert(std::abs(pavement_bias(n, normal) / n - pavement_bias(normal, normal) / normal) < 1e-10);
    assert(pavement_bias(.6, normal) == pavement_bias(normal, normal));
}
