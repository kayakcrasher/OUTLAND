#pragma once
#include "outland/world/sky/DayNight.hpp"
#include <raylib.h>

// The lighthouse at the far harbour: its lamp and turning beams after dark, and the outline of the
// tower and mole from further off than their models are drawn.
namespace outland::world::fora_haveno {
inline constexpr float model_range = 320;    // the world stops drawing a model here
inline constexpr float outline_range = 1100, light_range = 3200;
inline constexpr float turn_seconds = 16;    // two beams: a flash every eight seconds

// A point of the lighthouse keepers' yard: x along the mole toward its head, z out from its middle.
Vector3 yard(float x, float z, float y);
Vector3 lamp();                              // the middle of the lantern
float bearing(float time);                   // where the first beam points, radians
// How squarely a beam points at someone standing at `at`: 0 .. 1.
float flash(Vector3 at, float time);

// Inside BeginMode3D: with the solid world, and after the night's darkening, with the lamps.
void draw_outline(Vector3 camera, const sky::SkyState& sky, float reach);
void draw_light(Vector3 camera, const sky::SkyState& sky, float time);
}
