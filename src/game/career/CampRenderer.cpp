#include "outland/game/career/CampRenderer.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>

namespace outland::game::career {
namespace {
const Color paint{236, 236, 228, 255}, navy{22, 36, 84, 255}, wood{150, 118, 74, 255}, card{214, 196, 150, 255},
            red{200, 40, 36, 255};
}

void draw_camp(const TrainingCamp& camp, Vector3 camera, float, const std::function<float(float, float)>&) {
    if (!camp.placed()) return;
    if (Vector3Distance(camp.line(), camera) > 60) return;
    // The target: a silhouette card on a frame, hinged at its foot (it lies flat until it pops up).
    const auto& t = camp.target();
    if (camp.phase() == CampPhase::Running && (t.up || t.raise > 0)) {
        rlPushMatrix();
        rlTranslatef(t.base.x, t.base.y, t.base.z);
        rlRotatef(camp.yaw(), 0, 1, 0);
        DrawCube({0, .08F, -.15F}, .9F, .16F, .5F, wood);              // the base box
        rlRotatef((1 - t.raise) * 90, 1, 0, 0);                         // falls back, away from the line
        const float w = TrainingCamp::target_width, h = TrainingCamp::target_height;
        DrawCube({0, h * .5F + .1F, 0}, w + .08F, h, .04F, card);
        DrawCube({0, .95F, -.025F}, w * .78F, 1.0F, .02F, t.hit ? red : navy);            // torso
        DrawCube({0, 1.58F, -.025F}, w * .42F, .3F, .02F, t.hit && t.headshot ? red : navy); // head
        DrawCube({0, 1.0F, -.03F}, .14F, .14F, .02F, paint);                             // the ring
        rlPopMatrix();
    }
}

} // namespace outland::game::career
