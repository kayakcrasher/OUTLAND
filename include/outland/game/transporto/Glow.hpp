#pragma once
#include "outland/game/skyline/Glow.hpp"
#include "outland/world/MotorTrade.hpp"

// Verda Transporto after dark (docs/transporto-handoff.md): the dispatch office and both service bays
// lit, seen through their open doors, with the name, the wheel, the bay numbers and the lamps.
// Dispatch never closes. Drawn by game::skyline::TowerGlow.
namespace outland::game::transporto {
skyline::Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);
// How much of the rooms' light there is at the eye: 0 outside, coming up from the doors inwards.
float lit(const world::motor::Site& depot, Vector3 eye);
}
