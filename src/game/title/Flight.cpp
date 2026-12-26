#include "outland/game/title/Flight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::title {
namespace {
float smooth(float t) { t = std::clamp(t, 0.0F, 1.0F); return t * t * (3 - 2 * t); }
}

const std::vector<Flight::Shot>& Flight::shots() {
    // (The menu stands left and the Battle Royale card top right: each place is a little low, between them.)
    static const std::vector<Shot> list{
        // Verda City at dusk, its lamps coming on.
        {{-300, 92, 300}, {-120, 78, 330}, {-70, 72, 0}, {-20, 72, 10}, 24, 18.7F, false},
        // Marŝtono and its high bridge, late in the day.
        {{-1640, 84, 1720}, {-1790, 70, 1830}, {-2040, 78, 2160}, {-2090, 66, 2190}, 22, 17.4F, true},
        // Sovaĝa Monto and the trail up it.
        {{-1730, 246, -690}, {-1610, 262, -715}, {-1480, 260, -1250}, {-1460, 260, -1250}, 20, 17.7F, false},
    };
    return list;
}

void Flight::advance(float dt, bool ready) {
    dt = std::clamp(std::isfinite(dt) ? dt : 0.0F, 0.0F, .1F);
    if (waiting_) {
        waited_ += dt;
        if (waited_ > .15F && (ready || waited_ > patience)) {waiting_ = false; time_ = 0;}
        return;
    }
    time_ += dt;
    if (time_ < shot().seconds) return;
    shot_ = (shot_ + 1) % static_cast<int>(shots().size());
    rewind();
}

float Flight::cover() const {
    if (waiting_) return 1;
    return 1 - smooth(std::min(time_, shot().seconds - time_) / fade);
}

void Flight::aim(Camera3D& camera) const {
    const auto& s = shot();
    const float t = std::clamp(time_ / s.seconds, 0.0F, 1.0F);
    camera.position = Vector3Lerp(s.eye_from, s.eye_to, t);
    camera.target = Vector3Lerp(s.look_from, s.look_to, t);
    camera.up = {0, 1, 0};
    camera.fovy = fov;
    camera.projection = CAMERA_PERSPECTIVE;
}

void Flight::seek(int shot, float seconds) {
    shot_ = std::clamp(shot, 0, static_cast<int>(shots().size()) - 1);
    waiting_ = false;
    time_ = std::clamp(seconds, 0.0F, shots()[static_cast<std::size_t>(shot_)].seconds);
}

}
