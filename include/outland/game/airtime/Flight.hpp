#pragma once
#include <algorithm>
#include <cmath>
// A car in the air (docs/airtime-handoff.md): the numbers behind the player's jumps, apart from
// the world they happen in. VehicleSystem::update does the moving.
namespace outland::game::airtime {
// About the earth's, a touch more (the maintainer, 2026-12-30: "turn the gravity down just a little bit";
// it was 11), so a jump is long but not a float.
inline constexpr float gravity = 10.5F;
// How far the springs let the wheels follow the road down before they leave it: at 65 km/h and
// over, a hand's breadth; slower, enough to soak up any ordinary crest.
inline float springs(float speed) { return .12F + .28F * std::clamp((18 - speed) / 7, 0.0F, 1.0F); }
// A small bump doesn't throw the car: it leaves the road only rising off it faster than this
// (m/s, a crest taken fast), or where the ground drops away by more than `drop` (a cliff, a bank).
inline constexpr float min_lift = 2.5F;
inline constexpr float drop = 1.0F;
inline bool lifts(float climb, float gap) { return climb > min_lift || gap > drop; }
// How much of its steering a car has in the air: enough to straighten up for the landing.
inline constexpr float air_steer = .3F;
// What the air takes off its speed (m/s per second).
inline float drag(float speed) { return speed * speed * .0004F; }
// The ground's rise (m/s) under a car crossing `run` metres of it, `rise` metres up, at `speed`.
inline float slope_rate(float rise, float run, float speed) {
    const float rate = run > 0 ? rise / run * speed : 0;
    return std::isfinite(rate) ? std::clamp(rate, -25.0F, 25.0F) : 0.0F;
}
// How hard it lands, falling at -climb: less where the ground falls away the same way (`under`,
// from slope_rate). Rising ground makes it no worse.
inline float impact(float climb, float under) { return std::max(0.0F, std::min(0.0F, under) - climb); }
}
