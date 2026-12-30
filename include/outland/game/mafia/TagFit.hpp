#pragma once
#include <raylib.h>
#include <raymath.h>

// A tag is 1.9 m wide: sprayed beside a corner or under the eaves it hung in the air past the wall (BUG-091).
// It slides along the wall, away from the edge, until both its ends have wall behind them.
namespace outland::game::mafia {

// `wall(point)`: is there wall at this point of the wall's plane? A wall too narrow for it leaves the tag where it is.
template <class Wall>
Vector3 fit_tag(Vector3 at, Vector3 normal, float width, float height, Wall&& wall) {
    const Vector3 right = Vector3CrossProduct({0, 1, 0}, normal);
    if (Vector3Length(right) < .1F) return at;
    const auto slide = [&](Vector3 axis, float half) {
        const auto backed = [&](Vector3 p, float side) { return wall(Vector3Add(p, Vector3Scale(axis, side * half))); };
        const bool up = backed(at, 1), down = backed(at, -1);
        if (up == down) return;
        const float side = up ? 1.0F : -1.0F;
        for (float by = .1F; by <= half + .05F; by += .1F) {
            const Vector3 p = Vector3Add(at, Vector3Scale(axis, side * by));
            if (!backed(p, side)) return;
            if (backed(p, -side)) { at = p; return; }
        }
    };
    slide(Vector3Normalize(right), width * .5F);
    slide({0, 1, 0}, height * .5F);
    return at;
}

}  // namespace outland::game::mafia
