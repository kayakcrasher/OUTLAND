#pragma once
#include "outland/game/skyline/Glow.hpp"

// The blocks of flats after dark (docs/flats.md): the windows of those at home, the shopfronts, the
// halls and the lamps over the doors, found in the models by their texture sheet
// (tools/verda_flats.py). Drawn by game::skyline::TowerGlow.
namespace outland::game::flats {
skyline::Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);
// How many of the windows are lit at this hour, 0 .. 1: most in the evening, a few all night.
float homes_lit(float hour);
}
