#pragma once
#include "outland/world/Ballparks.hpp"
#include "outland/world/sky/DayNight.hpp"
#include <raylib.h>

// What hangs in the air over Roka's works: smoke from the chimneys, the glow of the furnace, and
// the outline of the works from further off than their models are drawn.
namespace outland::game::roka {
inline constexpr float model_range = 320;    // the world stops drawing a building's model here
inline constexpr float skyline_range = 950;  // and the works' plain outlines stop here

struct Puff { Vector3 at; float radius, alpha; };
inline constexpr int puffs = 14;
// Puff k of a chimney at `time`: out of the mouth, up and downwind, wider and thinner until it is
// gone. Pure and periodic; the wind is the one the flags fly in.
Puff puff(Vector3 mouth, float width, int k, float time);

// The lens in Roka. This far from the origin single precision blurs the depth buffer, and with the
// usual 5 cm near plane lettering 20 m off broke up against its board. The capital's own lens
// (cityfix::near_plane: 30 cm, 15 cm in first person) is used over the city and its ballpark, easing
// off outside them.
double near_plane(float x, float z, bool close_view, double elsewhere);

// Inside BeginMode3D, after everything solid and before the night's darkening. `reach` is how far
// the world's own draw distance is stretched this frame (the drop).
void draw_air(Vector3 camera, const world::sky::SkyState& sky, float time, float reach = 1);
// Inside BeginMode3D, after the darkening, with the lamps.
void draw_glow(Vector3 camera, const world::sky::SkyState& sky, float time);

// Roka's ballpark (world::roka::park; nothing if its team is -1). When Roka score at home the two
// chimneys by the scoreboard blow off steam for `steam_time` seconds: `since` is how long ago.
inline constexpr int steam_puffs = 12;
inline constexpr float steam_time = 13;
Puff steam(Vector3 mouth, int k, float since);   // radius 0 before it comes out and after it is gone
// (`lit`: after the darkening, in the floodlights' beams; otherwise before it, with the smoke.)
void draw_steam(const world::ballpark::Site& park, Vector3 camera, const world::sky::SkyState& sky, float since, bool lit);
// The floodlights' heads, seen from across the city, and the fire under the steam.
void draw_park_glow(const world::ballpark::Site& park, Vector3 camera, const world::sky::SkyState& sky, float since);
// The floodlights: how bright, 0 .. 1. On from dusk to ten, one in five left on after.
float floodlights(const world::sky::SkyState& sky);
}
