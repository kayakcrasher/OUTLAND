#pragma once
#include "outland/game/skyline/Glow.hpp"

// The police headquarters after dark (docs/police-hq-handoff.md). It never closes: its rooms are lit
// and seen from the street through its open windows. Drawn by game::skyline::TowerGlow.
namespace outland::game::police_hq {
inline constexpr const char* building = "assets/verda/city/civic/police_hq.glb";
// The rooms' surfaces in their own colours, the name, the clock, the lantern and the blue lamps, found
// in the model (tools/police-hq_build.py) by where they are and what of its texture sheet they show.
skyline::Shine shine(std::span<const float> corners, std::span<const float> uvs, std::span<const float> normals);
// How much of the rooms' light there is at the eye: 0 outside, coming up from the front door inwards.
float lit(Vector3 eye);
}
