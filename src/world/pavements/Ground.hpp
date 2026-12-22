#pragma once
#include "outland/world/VerdaRegion.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace outland::world::pavements {
// What the two passes share: the roads, and rectangles on the ground.
struct Street { Vector2 a, along; float length, half; RoadType type; };
std::vector<Street> streets_of(const VerdaRegion& region);
// How far p is off the street's edge or its end (negative: on it).
inline float off(const Street& s, Vector2 p) {
    const float x = p.x - s.a.x, z = p.y - s.a.y, t = x * s.along.x + z * s.along.y;
    const float side = std::abs(z * s.along.x - x * s.along.y) - s.half, past = std::max(-t, t - s.length);
    return side > 0 && past > 0 ? std::hypot(side, past) : std::max(side, past);
}
struct Rect {
    Vector2 at; float cos, sin, hx, hz, top{0};
    Rect(Vector3 p, float yaw, float half_x, float half_z, float top_y = 0)
        : at{p.x, p.z}, cos(std::cos(yaw * DEG2RAD)), sin(std::sin(yaw * DEG2RAD)), hx(half_x), hz(half_z), top(top_y) {}
    [[nodiscard]] bool has(Vector2 p, float margin = 0) const {
        const float x = p.x - at.x, z = p.y - at.y;
        return std::abs(x * cos - z * sin) <= hx + margin && std::abs(x * sin + z * cos) <= hz + margin;
    }
    [[nodiscard]] Vector2 point(float u, float v) const { return {at.x + u * cos + v * sin, at.y - u * sin + v * cos}; }
    [[nodiscard]] float reach() const { return std::hypot(hx, hz); }
};
bool overlap(const Rect& a, const Rect& b);

// Whether a piece is paving: a strip of pavement, a block, a lot, an apron.
bool paving(const WorldAsset& a);

int set_back_fences(VerdaRegion& region, const std::vector<Street>& streets);
void pave(VerdaRegion& region, const std::vector<Street>& streets, int& lifted, int& laid);
void stand_lamps(VerdaRegion& region, const std::vector<Street>& streets, int& turned, int& moved, int& stood);
}
