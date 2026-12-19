#include "outland/game/boats/Boat.hpp"
#include <algorithm>
#include <cmath>
#include <raymath.h>

namespace outland::game::boats {

float swell(float x, float z, float time) {
    // Three long waves, none lined up with the grid, so it never reads as stripes.
    return .16F * std::sin(.11F * x + .07F * z + .85F * time) +
           .09F * std::sin(.05F * x - .13F * z + 1.21F * time + 1.3F) +
           .04F * std::sin(.31F * x + .23F * z + 2.03F * time + 4.1F);
}

Vector3 hull_point(const Boat& boat, float along, float across) {
    const float a = boat.yaw * DEG2RAD, s = std::sin(a), c = std::cos(a);
    return {boat.position.x + across * c + along * s, boat.position.y, boat.position.z - across * s + along * c};
}

Step step(Boat& boat, const Hull& hull, float throttle, float steer, float dt, float sea, float time, const Probe& probe, bool sea_anchor) {
    Step out;
    if (!std::isfinite(dt) || dt <= 0) return out;
    dt = std::min(dt, .1F);
    throttle = std::isfinite(throttle) ? std::clamp(throttle, -1.0F, 1.0F) : 0;
    steer = std::isfinite(steer) ? std::clamp(steer, -1.0F, 1.0F) : 0;
    const float top = std::max(.5F, hull.top_speed);

    // Hold to slow for docking or fishing, including when moving astern.
    if (sea_anchor) {
        throttle = steer = 0;
        const float drag = std::exp(-2.2F * dt);
        boat.speed *= drag;
        boat.slip *= drag;
        boat.turn_rate *= drag;
        if (std::hypot(boat.speed, boat.slip) < .08F) boat.speed = boat.slip = 0;
    }
    // The push and the water's drag: linear drag that balances full thrust at top speed, and a
    // little more that brings her to rest in the end. The bottom grinds her to a stop.
    const float push = throttle >= 0 ? throttle * hull.thrust : throttle * hull.reverse;
    float accel = push - boat.speed * hull.thrust / top;
    boat.speed += accel * dt;
    // (The bottom holds her hard going on, much less backing off the way she came.)
    const float rest = (.04F + boat.grinding * (boat.speed > 0 ? 5.0F : .6F)) * dt;
    boat.speed = std::copysign(std::max(0.0F, std::abs(boat.speed) - rest), boat.speed);
    boat.speed = std::clamp(boat.speed, -top * .5F, top * 1.05F);

    // The rudder bites with water past it; the turn comes on and goes off over a moment.
    const float flow = std::clamp(std::abs(boat.speed) / (.4F * top), 0.0F, 1.0F);
    const float bite = std::max(hull.steerage, flow);
    const float way = std::abs(boat.speed) > .15F ? (boat.speed > 0 ? 1.0F : -1.0F) : (throttle < -.1F ? -1.0F : 1.0F);
    const float target = steer * hull.turn * bite * way * (1 - .7F * boat.grinding);
    boat.turn_rate += (target - boat.turn_rate) * std::min(1.0F, dt * 2.2F);
    const float yaw_delta = boat.turn_rate * dt;
    // Turning leaves her way behind her as a skid; the hull's grip on the water takes it off.
    boat.slip -= boat.speed * std::sin(yaw_delta * DEG2RAD);
    boat.slip *= std::exp(-1.6F * dt);
    const float new_yaw = std::remainder(boat.yaw + yaw_delta, 360.0F);

    // Where she'd be; the water there.
    Boat next = boat;
    next.yaw = new_yaw;
    {
        const float a = new_yaw * DEG2RAD, s = std::sin(a), c = std::cos(a);
        next.position.x += (s * boat.speed + c * boat.slip) * dt;
        next.position.z += (c * boat.speed - s * boat.slip) * dt;
    }
    const float half = hull.length * .5F, side = hull.beam * .5F;
    const struct { float along, across; } points[]{{half, 0}, {-half, 0}, {0, side}, {0, -side}, {0, 0},
                                                   {-half * .6F, side * .8F}, {-half * .6F, -side * .8F},
                                                   {half * .6F, side * .8F}, {half * .6F, -side * .8F}};
    float shallowest = 1e9F;
    bool struck = false;
    if (probe)
        for (const auto& p : points) {
            const Vector3 at = hull_point(next, p.along, p.across);
            const Water w = probe(at.x, at.z);
            if (w.solid || w.depth < 0) struck = true;
            shallowest = std::min(shallowest, w.depth);
        }
    if (struck) {
        // Land or a wall: stopped dead (a knock back), the turn too.
        out.hit = Hit::Struck;
        out.impact = std::sqrt(boat.speed * boat.speed + boat.slip * boat.slip);
        boat.speed = -boat.speed * .15F;
        boat.slip = 0;
        boat.turn_rate = 0;
    } else {
        boat.position.x = next.position.x;
        boat.position.z = next.position.z;
        boat.yaw = new_yaw;
        // In the shallows: the keel on the bottom.
        const float was = boat.grinding;
        boat.grinding = std::clamp((hull.draft - shallowest) / std::max(.05F, hull.draft * .6F), 0.0F, 1.0F);
        if (was <= 0 && boat.grinding > 0 && std::abs(boat.speed) > .8F) {
            out.hit = Hit::Grounded;
            out.impact = std::abs(boat.speed);
        }
    }

    // On the swell: the waterline at the waves under her; pitch and roll from bow against stern
    // and side against side. A long hull spans the waves and bobs less.
    const float bow = swell(hull_point(boat, half, 0).x, hull_point(boat, half, 0).z, time);
    const float stern = swell(hull_point(boat, -half, 0).x, hull_point(boat, -half, 0).z, time);
    const float port = swell(hull_point(boat, 0, -side).x, hull_point(boat, 0, -side).z, time);
    const float starboard = swell(hull_point(boat, 0, side).x, hull_point(boat, 0, side).z, time);
    const float middle = swell(boat.position.x, boat.position.z, time);
    const float calm = 1 - boat.grinding * .8F;   // on the bottom she barely moves
    boat.heave = (bow + stern + port + starboard + middle) * .2F * calm - boat.grinding * hull.draft * .3F;
    const float pace = std::clamp(boat.speed / top, -1.0F, 1.0F);
    boat.pitch = (std::atan2(bow - stern, std::max(1.0F, hull.length)) * RAD2DEG) * calm + hull.squat * std::max(0.0F, pace);
    // Rolling: the swell across her, and a lean out of a hard turn.
    boat.roll = (std::atan2(starboard - port, std::max(.8F, hull.beam)) * RAD2DEG) * calm -
                boat.turn_rate * std::abs(pace) * .12F + boat.grinding * 4.0F;
    boat.position.y = sea + boat.heave;
    boat.wake = std::clamp(std::abs(boat.speed) / top, 0.0F, 1.0F) * (1 - boat.grinding);
    return out;
}

}  // namespace outland::game::boats
