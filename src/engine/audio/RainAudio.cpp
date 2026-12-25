#include "outland/engine/audio/RainAudio.hpp"
#include <algorithm>
#include <cmath>

namespace outland::engine::audio {
RainAudio::RainAudio(const std::string& directory) {
    const std::string path = directory + "/verda_rain.wav";
    if (!IsAudioDeviceReady() || !FileExists(path.c_str())) return;
    rain_ = LoadMusicStream(path.c_str());
    ready_ = IsMusicValid(rain_);
    if (!ready_) return;
    rain_.looping = true;
    SetMusicVolume(rain_, 0);
}

RainAudio::~RainAudio() { if (ready_) UnloadMusicStream(rain_); }

void RainAudio::update(float dt, float rain, float sheltered, float volume) {
    if (!ready_ || !IsAudioDeviceReady()) return;
    const float wanted = std::sqrt(std::clamp(rain, 0.0F, 1.0F)) * (1 - .62F * std::clamp(sheltered, 0.0F, 1.0F)) * std::clamp(volume, 0.0F, 1.0F);
    level_ += (wanted - level_) * std::min(1.0F, std::max(0.0F, dt) * 3);
    if (level_ < .004F) {
        if (IsMusicStreamPlaying(rain_)) PauseMusicStream(rain_);
        return;
    }
    if (!IsMusicStreamPlaying(rain_)) PlayMusicStream(rain_);
    SetMusicVolume(rain_, level_ * .55F);
    SetMusicPitch(rain_, 1 - .14F * std::clamp(sheltered, 0.0F, 1.0F));
    UpdateMusicStream(rain_);
}
}
