// BUG-054: a graphics card just short of full resolution made the world swing between two resolutions every
// few seconds for as long as you played (119 changes in five minutes). It must settle, and still find its way
// back up once there is less to draw.
#include "outland/engine/render/RenderScale.hpp"
#include <cassert>
#include <cstdio>
int main() {
    outland::engine::RenderScale scale;
    scale.set_mode(0);
    int changes = 0, late = 0;
    float last = scale.scale();
    // 60 frames a second up to `able`, 45 above it.
    const auto play = [&](double seconds, float able) {
        for (double t = 0; t < seconds;) {
            const float frame = scale.scale() > able + .02F ? 1 / 45.0F : 1 / 60.0F;
            scale.update(frame, frame * .2F);
            t += frame;
            if (scale.scale() != last) {++changes; late += t > 120; last = scale.scale();}
        }
    };
    play(300, .8F);
    std::printf("%d changes in five minutes, %d of them after the second\n", changes, late);
    assert(changes <= 20 && late <= 6);
    assert(last > .74F && last < .86F);
    // Out of the city, with power to spare: sharp again within a few minutes.
    play(420, 1.0F);
    assert(scale.scale() > .99F);
    std::puts("[PASS] the picture's resolution settles");
}
