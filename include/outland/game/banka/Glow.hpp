#pragma once
#include "outland/game/skyline/Glow.hpp"

// The bank and the central offices after dark (docs/banka-handoff.md): what shines, found in the
// models by their texture sheets (tools/banka_build.py). Drawn by game::skyline::TowerGlow.
namespace outland::game::banka {
skyline::Shine office_shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);
skyline::Shine bank_shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);
}
