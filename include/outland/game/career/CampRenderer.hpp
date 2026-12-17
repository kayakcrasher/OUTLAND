#pragma once
#include "outland/game/career/TrainingCamp.hpp"
#include <raylib.h>
#include <functional>

namespace outland::game::career {
// The range's pop-up target (inside BeginMode3D): a silhouette card on its frame, hinged at its
// foot. The range itself - booths, lanes, baffles, the backstop - is the headquarters' basement
// (police_hq.glb). (`time` and `ground` are kept for the call; unused.)
void draw_camp(const TrainingCamp& camp, Vector3 camera, float time, const std::function<float(float, float)>& ground);
}
