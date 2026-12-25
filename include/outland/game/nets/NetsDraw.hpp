#pragma once
#include "outland/game/nets/Nets.hpp"
// Drawing for net fishing (docs/nets.md): the birds and the broken water over a shoal, and the net out
// over a boat's side. Inside BeginMode3D; nothing is allocated.
namespace outland::game::nets {
inline constexpr float birds_seen = 520;    // metres
void draw_shoal(const Shoal& shoal, Vector3 camera, float time);
// `rail`: where the hands take the ropes. `out`: the way the net lies, level, one metre long.
// Either model may be missing.
void draw_net(Vector3 rail, Vector3 out, const Netting& net, float time, const Model* bag, const Model* buoy);
}
