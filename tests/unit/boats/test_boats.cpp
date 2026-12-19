// Boats: how a hull goes on the water (game::boats).
#include "outland/game/boats/Boat.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland::game::boats;

namespace {
constexpr float sea = -32, dt = 1.0F / 60;
Hull dinghy() { Hull h; h.length = 4.2F; h.beam = 1.7F; h.draft = .35F; h.thrust = 2.5F; h.reverse = 1.2F; h.top_speed = 9; h.turn = 45; h.steerage = .35F; return h; }
Hull trawler() { Hull h; h.length = 13; h.beam = 4.2F; h.draft = 1.6F; h.thrust = .9F; h.reverse = .5F; h.top_speed = 6; h.turn = 14; h.steerage = .1F; h.squat = 1; return h; }
const Probe open_sea = [](float, float) { return Water{30, false}; };
}  // namespace

int main() {
    // Full ahead on open water: up to speed in a few seconds, never past it; the swell keeps her
    // near sea level and the motion sane.
    {
        Boat b; b.position = {0, sea, 0};
        float max_heave = 0;
        for (int i = 0; i < 60 * 20; ++i) {
            const auto s = step(b, dinghy(), 1, 0, dt, sea, i * dt, open_sea);
            assert(s.hit == Hit::None);
            max_heave = std::max(max_heave, std::abs(b.heave));
            assert(std::abs(b.pitch) < 15 && std::abs(b.roll) < 15);
        }
        assert(b.speed > 8.5F && b.speed <= 9.5F);
        assert(b.position.z > 120 && std::abs(b.position.x) < .5F);   // yaw 0: ahead is +z
        assert(max_heave > .02F && max_heave < .4F);
        assert(std::abs(b.position.y - (sea + b.heave)) < 1e-4F);
        assert(b.wake > .9F);
        // Throttle off: she carries her way a while, then comes to rest.
        float after_two = 0;
        for (int i = 0; i < 60 * 40; ++i) {
            step(b, dinghy(), 0, 0, dt, sea, i * dt, open_sea);
            if (i == 120) after_two = b.speed;
        }
        assert(after_two > 2.5F);
        assert(b.speed < .2F);
    }
    // A held anchor stops either direction without reversing or freezing the swell.
    for (float speed : {-4.0F, 8.0F}) {
        Boat b;
        b.speed = speed;
        b.slip = 1;
        for (int i = 0; i < 180; ++i) {
            step(b, dinghy(), 1, 1, dt, sea, i * dt, open_sea, true);
            assert(b.speed * speed >= 0);
        }
        assert(b.speed == 0 && b.slip == 0 && b.yaw == 0);
        step(b, dinghy(), 1, 0, dt, sea, 4, open_sea);
        assert(b.speed > 0);
    }
    // A pier post at the stern quarter must block a reversing dinghy.
    {
        Boat b;
        b.speed = -1;
        auto post = [](float x, float z) { return Water{10, x > .6F && z < -1}; };
        assert(step(b, dinghy(), -1, 0, dt, sea, 0, post).hit == Hit::Struck);
        assert(b.position.z == 0);
    }
    // A trawler is slow to answer: a long time to get going, a wide circle.
    {
        Boat b;
        for (int i = 0; i < 60 * 5; ++i) step(b, trawler(), 1, 0, dt, sea, 0, open_sea);
        assert(b.speed > 2 && b.speed < 5);
        Boat d;
        for (int i = 0; i < 60 * 5; ++i) step(d, dinghy(), 1, 0, dt, sea, 0, open_sea);
        assert(d.speed > b.speed + 2);
        // Full rudder at speed: the dinghy turns round faster than the trawler.
        float dy = 0, ty = 0;
        for (int i = 0; i < 60 * 4; ++i) { step(d, dinghy(), 1, 1, dt, sea, 0, open_sea); step(b, trawler(), 1, 1, dt, sea, 0, open_sea); }
        dy = std::abs(std::remainder(d.yaw, 360.0F)); ty = std::abs(std::remainder(b.yaw, 360.0F));
        assert(dy > 90 && ty < 60 && ty > 10);
        // Steering standing still: an outboard swings a little, a trawler hardly at all.
        Boat s, t;
        for (int i = 0; i < 60 * 3; ++i) { step(s, dinghy(), 0, 1, dt, sea, 0, open_sea); step(t, trawler(), 0, 1, dt, sea, 0, open_sea); }
        assert(std::abs(s.yaw) > 20 && std::abs(t.yaw) < std::abs(s.yaw) * .5F);
    }
    // Running up a beach: the bottom shelves up along +z. She grinds to a halt in the shallows
    // (reported once), short of dry land, and backs off again.
    {
        const Probe beach = [](float, float z) { return Water{std::min(10.0F, (100 - z) * .05F), false}; };   // dry past z = 100
        Boat b; b.position = {0, sea, 0};
        int grounded = 0, struck = 0;
        for (int i = 0; i < 60 * 60; ++i) {
            const auto s = step(b, dinghy(), 1, 0, dt, sea, 0, beach);
            grounded += s.hit == Hit::Grounded; struck += s.hit == Hit::Struck;
        }
        assert(grounded == 1);
        assert(b.grinding > .5F);
        assert(b.position.z > 85 && b.position.z < 100);
        assert(std::abs(b.speed) < 1.5F);
        (void)struck;
        for (int i = 0; i < 60 * 15; ++i) step(b, dinghy(), -1, 0, dt, sea, 0, beach);
        assert(b.grinding == 0 && b.position.z < 88);
    }
    // A quay wall: stopped dead, never through it, at any speed.
    {
        const Probe quay = [](float, float z) { return z > 50 ? Water{-3, false} : Water{8, false}; };
        const Probe piles = [](float, float z) { return Water{8, z > 50 && z < 52}; };
        for (const Probe* p : {&quay, &piles}) {
            Boat b; b.position = {0, sea, 0};
            int struck = 0;
            for (int i = 0; i < 60 * 30; ++i) struck += step(b, dinghy(), 1, 0, dt, sea, 0, *p).hit == Hit::Struck;
            assert(struck > 0);
            assert(b.position.z < 50 - 2.1F + .5F);   // the bow (2.1 m ahead) stays this side
        }
    }
    // Bad input never makes a mess.
    {
        Boat b;
        step(b, dinghy(), NAN, INFINITY, dt, sea, 0, open_sea);
        step(b, dinghy(), 1, 0, NAN, sea, 0, open_sea);
        assert(std::isfinite(b.position.x) && std::isfinite(b.yaw) && std::isfinite(b.speed));
    }
    std::puts("boats: ok");
    return 0;
}
