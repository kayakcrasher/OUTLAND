#pragma once
#include "outland/world/Road.hpp"
#include <array>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

// Where a gravel lane leaves a dirt road (or either meets asphalt), both ribbons lie on the land in one plane
// and flicker through each other. One of them gives way: it is drawn only outside the other. The road that
// ends on the other is the side road, and gives way; if neither or both do, the rougher one does. Roads of one
// kind have one colour, so nothing shows where they overlap.
namespace outland::world {
struct Settlement;
namespace roads {
using RoadId = std::pair<std::size_t, std::size_t>;   // settlement, road
// The roads each road gives way to (those that give way to none aren't in it).
std::map<RoadId, std::vector<Road>> give_way(const std::vector<Settlement>& towns);

// The corners a track makes with the roads it gives way to, rounded off (BUG-049): each a piece of ground between
// the two edges, from their meeting point `at` to `along_main` and `along_side`, its open side curving between them.
struct Corner { Vector3 at{}, along_main{}, along_side{}; };
std::vector<Corner> rounded_corners(const Road& road, const std::vector<Road>& over);
// The curve, from along_main (t = 0) to along_side (1).
inline Vector3 on_curve(const Corner& c, float t) {
    const float a = (1 - t) * (1 - t), b = 2 * t * (1 - t), d = t * t;
    return {c.along_main.x * a + c.at.x * b + c.along_side.x * d, 0, c.along_main.z * a + c.at.z * b + c.along_side.z * d};
}

// The parts of a convex piece of road surface (up to 4 corners) outside every road in `over`, as convex
// polygons, each part once: emit(points, count).
template <class Emit>
void outside(const std::vector<Road>& over, std::array<Vector3, 16> piece, int count, Emit&& emit, std::size_t from = 0) {
    for (std::size_t r = from; r < over.size(); ++r) {
        const Road& road = over[r];
        const float dx = road.end.x - road.start.x, dz = road.end.z - road.start.z, length = std::hypot(dx, dz);
        if (length < .01F) continue;
        const float ux = dx / length, uz = dz / length, half = road.width * .5F;
        // The four sides, as distances outside them.
        const auto beyond = [&](int side, Vector3 p) {
            const float along = (p.x - road.start.x) * ux + (p.z - road.start.z) * uz, across = (p.x - road.start.x) * uz - (p.z - road.start.z) * ux;
            return side == 0 ? -along : side == 1 ? along - length : side == 2 ? -across - half : across - half;
        };
        bool clear = false;
        for (int side = 0; side < 4 && !clear; ++side) {
            clear = true;
            for (int i = 0; i < count; ++i) clear = clear && beyond(side, piece[static_cast<std::size_t>(i)]) >= -.001F;
        }
        if (clear) continue;
        // Cut off what lies outside each side in turn; what is left at the end is under the other road.
        for (int side = 0; side < 4 && count >= 3; ++side) {
            std::array<Vector3, 16> out{}, in{};
            int outs = 0, ins = 0;
            for (int i = 0; i < count; ++i) {
                const Vector3 p = piece[static_cast<std::size_t>(i)], q = piece[static_cast<std::size_t>((i + 1) % count)];
                const float d = beyond(side, p), e = beyond(side, q);
                if (d >= 0) out[static_cast<std::size_t>(outs++)] = p;
                if (d <= 0) in[static_cast<std::size_t>(ins++)] = p;
                if ((d > 0 && e < 0) || (d < 0 && e > 0)) {
                    const float t = d / (d - e);
                    const Vector3 cut{p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t, p.z + (q.z - p.z) * t};
                    out[static_cast<std::size_t>(outs++)] = in[static_cast<std::size_t>(ins++)] = cut;
                }
            }
            if (outs >= 3 && outs <= 12) outside(over, out, outs, emit, r + 1);
            piece = in; count = ins > 12 ? 0 : ins;
        }
        return;
    }
    if (count >= 3) emit(piece, count);
}
}
}
