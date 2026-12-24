#pragma once
#include <raylib.h>
#include <cmath>
#include <initializer_list>

// Rectangles on the ground, turned any way: what would stand in what.
namespace outland::world::roka {
struct Box { float x, z, hx, hz, c, s; };
inline Box footprint(float x, float z, Vector3 size, float yaw) {
    return {x, z, size.x * .5F, size.z * .5F, std::cos(yaw * DEG2RAD), std::sin(yaw * DEG2RAD)};
}
inline bool overlap(const Box& a, const Box& b) {
    const float dx = b.x - a.x, dz = b.z - a.z;
    for (const Box* q : {&a, &b})
        for (const Vector2 axis : {Vector2{q->c, -q->s}, Vector2{q->s, q->c}}) {
            const auto reach = [&](const Box& k) {
                return k.hx * std::abs(k.c * axis.x - k.s * axis.y) + k.hz * std::abs(k.s * axis.x + k.c * axis.y);
            };
            if (std::abs(dx * axis.x + dz * axis.y) >= reach(a) + reach(b) - .01F) return false;
        }
    return true;
}
}
