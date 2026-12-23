#pragma once
#include "outland/game/skyline/Glow.hpp"
#include <array>
#include <cmath>
#include <cstdint>

// What finds the shining parts of a building in its model: flat panels, and the piece of its texture
// sheet each one shows (game::skyline and game::banka; both sheets are 512 pixels across).
namespace outland::game::skyline {
inline constexpr float sheet = 512;
struct Area { float x0, y0, x1, y1; bool holds(float x, float y) const { return x > x0 && x < x1 && y > y0 && y < y1; } };

inline std::uint32_t mixed(std::uint32_t h) {
    h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU; h ^= h >> 16;
    return h;
}
struct Panel {
    std::array<Vector3, 4> at;
    std::array<Vector2, 4> uv;   // in the sheet's pixels
    Vector3 out;
    Vector2 middle;
    // The point of the panel that shows this point of the sheet. (Corners run 0-1 across and 1-2 up.)
    [[nodiscard]] Vector3 shows(float x, float y) const {
        const float s = (x - uv[0].x) / (uv[1].x - uv[0].x), t = (y - uv[0].y) / (uv[3].y - uv[0].y);
        return {at[0].x + (at[1].x - at[0].x) * s + (at[3].x - at[0].x) * t, at[0].y + (at[1].y - at[0].y) * s + (at[3].y - at[0].y) * t,
                at[0].z + (at[1].z - at[0].z) * s + (at[3].z - at[0].z) * t};
    }
    [[nodiscard]] bool mirrored() const { return uv[1].x < uv[0].x; }
};
// The model's panel `k` (four corners each); false for one that is not upright, or shows a single colour.
inline bool panel(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals, std::size_t k, Panel& p) {
    p.middle = {};
    for (std::size_t c = 0; c < 4; ++c) {
        const std::size_t v = k * 4 + c;
        p.at[c] = {corners[v * 3], corners[v * 3 + 1], corners[v * 3 + 2]};
        p.uv[c] = {uvs[v * 2] * sheet, uvs[v * 2 + 1] * sheet};
        p.middle = {p.middle.x + p.uv[c].x / 4, p.middle.y + p.uv[c].y / 4};
    }
    p.out = {normals[k * 12], normals[k * 12 + 1], normals[k * 12 + 2]};
    return std::abs(p.out.y) <= .5F && std::abs(p.uv[1].x - p.uv[0].x) >= 1 && std::abs(p.uv[3].y - p.uv[0].y) >= 1;
}

inline Color scaled(Color c, float k) { return {static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k), static_cast<unsigned char>(c.b * k), 255}; }
// Four corners as the panel's own (two below, two above), a little in front of it.
inline void quad(Shine& out, const Panel& p, std::array<Vector3, 4> at, const std::array<Vector2, 4>& uv, Color bottom, Color top) {
    for (const std::size_t k : {0U, 1U, 2U, 0U, 2U, 3U}) {
        const Color c = k < 2 ? bottom : top;
        out.at.insert(out.at.end(), {at[k].x + p.out.x * .02F, at[k].y + p.out.y * .02F, at[k].z + p.out.z * .02F});
        out.uv.insert(out.uv.end(), {uv[k].x / sheet, uv[k].y / sheet});
        out.colour.insert(out.colour.end(), {c.r, c.g, c.b, 255});
    }
}
// The part of a panel that shows an area of the sheet.
inline std::array<Vector3, 4> part(const Panel& p, Area a) {
    // (Some stacks are mirrored: keep the corners' turn, or the light would face inwards.)
    if (p.mirrored()) std::swap(a.x0, a.x1);
    return {p.shows(a.x0, a.y1), p.shows(a.x1, a.y1), p.shows(a.x1, a.y0), p.shows(a.x0, a.y0)};
}
// A lit office's colour: mostly lamplight, some whiter, a few by a screen.
inline Color lamplight(std::uint32_t seed) {
    const auto hue = mixed(seed + 5) % 100;
    const Color c = hue < 62 ? Color{255, 190, 104, 255} : hue < 88 ? Color{255, 220, 160, 255} : Color{188, 212, 226, 255};
    return scaled(c, .62F + .38F * static_cast<float>(mixed(seed + 9) % 100) / 100);
}
}
