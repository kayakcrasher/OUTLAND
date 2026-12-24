#include "outland/game/campaign/OpeningScene.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace outland::game::campaign {

bool ShotScene::update(float dt) {
    if (dt > 0) t_ += std::min(dt, .1F);   // (the frame after a load can take seconds)
    while (shot_ < static_cast<int>(shots_.size()) && t_ >= shots_[static_cast<std::size_t>(shot_)].seconds) {
        t_ -= std::max(0.0F, shots_[static_cast<std::size_t>(shot_)].seconds);
        ++shot_;
    }
    return shot_ < static_cast<int>(shots_.size());
}

float ShotScene::progress() const {
    if (shot_ >= static_cast<int>(shots_.size())) return 1;
    const float seconds = shots_[static_cast<std::size_t>(shot_)].seconds;
    return seconds > 0 ? std::clamp(t_ / seconds, 0.0F, 1.0F) : 1;
}

float ShotScene::black() const {
    if (shot_ >= static_cast<int>(shots_.size())) return 1;
    float dark = shot_ == 0 ? 1 - t_ / fade : 0;
    if (shot_ + 1 == static_cast<int>(shots_.size())) dark = std::max(dark, 1 - (shots_.back().seconds - t_) / fade);
    return std::clamp(dark, 0.0F, 1.0F);
}

void ShotScene::camera(Camera3D& camera) const {
    if (shots_.empty()) return;
    const auto& s = shots_[static_cast<std::size_t>(std::min(shot_, static_cast<int>(shots_.size()) - 1))];
    const float p = progress(), k = p * p * (3 - 2 * p);   // eases off and to a stop
    camera.position = Vector3Lerp(s.eye, s.eye_to, k);
    camera.target = Vector3Lerp(s.look, s.look_to, k);
    camera.up = {0, 1, 0};
    camera.fovy = s.fovy;
}

void ShotScene::draw_screen(int width, int height, const Font& font) const {
    const int bar = height / 9;
    DrawRectangle(0, 0, width, bar, BLACK);
    DrawRectangle(0, height - bar, width, bar, BLACK);
    DrawRectangle(0, 0, width, height, Fade(BLACK, black()));
    if (shot_ >= static_cast<int>(shots_.size())) return;
    const auto& caption = shots_[static_cast<std::size_t>(shot_)].caption;
    if (caption.empty()) return;
    const float p = progress(), shown = std::clamp(std::min(p, 1 - p) * 8, 0.0F, 1.0F);
    float size = std::clamp(static_cast<float>(height) / 27, 16.0F, 40.0F);
    const float w = MeasureTextEx(font, caption.c_str(), size, 1).x, most = static_cast<float>(width) * .92F;
    if (w > most) size *= most / w;
    const Vector2 box = MeasureTextEx(font, caption.c_str(), size, 1);
    DrawTextEx(font, caption.c_str(), {(static_cast<float>(width) - box.x) / 2, static_cast<float>(height) - (static_cast<float>(bar) + box.y) / 2}, size, 1,
               Fade(Color{236, 240, 226, 255}, shown));
}

std::unique_ptr<OpeningScene> opening_scene() {
#ifdef OUTLAND_INTRO_SCENE
    return make_intro_scene();
#else
    return nullptr;
#endif
}

std::unique_ptr<OpeningScene> trial_scene(const SceneSetting& setting) {
    const Vector3 a = setting.ashore;
    const auto by = [&](float x, float y, float z) { return Vector3{a.x + x, a.y + y, a.z + z}; };
    return std::make_unique<ShotScene>(std::vector<Shot>{
        {by(-150, 14, -170), by(-30, 6, -60), by(-120, 10, -140), by(-20, 5, -40), 6, "A trial scene: the harbour mouth", 45},
        {by(-60, 22, -60), a, by(-34, 9, -30), a, 6, "A trial scene: in to the quay", 45},
        {by(-7, 2.4F, -4), by(0, 1.3F, 0), by(-4, 1.8F, -3), by(0, 1.5F, 0), 5, "", 40},
    }, 21.0F);
}

} // namespace outland::game::campaign
