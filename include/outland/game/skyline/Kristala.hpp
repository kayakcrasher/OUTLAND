#pragma once
#include "outland/game/skyline/Glow.hpp"
#include "outland/world/SkyTower.hpp"

// Kristala Turo after dark (docs/kristala-turo.md): offices lit bay by bay behind its glass, the lobby,
// the penthouse and its pool, and the gold cap under the spire. Drawn by TowerGlow.
namespace outland::game::skyline::kristala {
// From the curtain wall's panels (the model's first mesh, its picture one bay by one storey) and, for
// the rest, the tower's own numbers (world::tower).
Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);
// How much of its rooms' light there is at the eye: 0 outside, coming up from the way in.
float lit(const world::tower::Site& site, Vector3 eye);
}
