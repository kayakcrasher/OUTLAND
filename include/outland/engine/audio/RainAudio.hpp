#pragma once
#include <raylib.h>
#include <string>

// The sound of the rain: one loop, louder the harder it falls, dull under a roof.
namespace outland::engine::audio {
class RainAudio {
public:
    explicit RainAudio(const std::string& asset_directory);
    ~RainAudio();
    RainAudio(const RainAudio&) = delete;
    RainAudio& operator=(const RainAudio&) = delete;
    // Every frame. `rain` 0..1, `sheltered` 0..1, `volume` the player's (0: muted). Dry or paused, it stops.
    void update(float dt, float rain, float sheltered, float volume);
private:
    Music rain_{};
    float level_{0};
    bool ready_{false};
};
}
