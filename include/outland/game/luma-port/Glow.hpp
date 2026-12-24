#pragma once
#include "outland/game/skyline/Glow.hpp"
#include <array>

// Porto Luma's cranes after dark (docs/luma-port-handoff.md): their names, badge and cab, the red
// lamps on top (drawn by game::skyline::TowerGlow), and the floodlights over the quay.
namespace outland::game::luma {
skyline::Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);
struct Flood { Vector3 bulb, ground; float radius; };
std::array<Flood, 2> floodlights(Vector3 base, float yaw);
}
