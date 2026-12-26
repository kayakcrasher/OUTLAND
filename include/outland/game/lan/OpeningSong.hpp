#pragma once
#include "outland/game/lan/Opening.hpp"
#include <raylib.h>

// The song under the film a LAN game opens on: one of the radio's own, joined so that its
// biggest part begins as the lettering rises (docs/lan-scene.md).
namespace outland::game::lan {

class OpeningSong {
public:
    static constexpr const char* file = "assets/audio/radio/popolko_4.ogg";   // Verda Popolko's "Blua Floro" (the maintainer's choice)
    static constexpr float big_part = 73.2F;   // seconds into it: the bridge
    static constexpr float fade_in = 1.5F, fade_out = 2.5F;
    static constexpr float slack = .4F;            // further off than this, it is put right at the last cut
    // Where to join it, so that the big part comes with the lettering.
    static float join_at();
    // Where it should be this far into the last shot (a slow phone holds each cut longer than planned).
    static float in_last_shot(float seconds);

    OpeningSong() = default;
    ~OpeningSong() { stop(); }
    OpeningSong(const OpeningSong&) = delete;
    OpeningSong& operator=(const OpeningSong&) = delete;

    // Every frame. It begins with the film's first picture, and dies away over the first steps of the
    // game. `volume`: the player's (0: muted). Nothing is loaded when nothing plays.
    void update(const Opening& film, float dt, float volume);
    void stop();

private:
    Music music_{};
    float level_{0};
    bool behind_{false};  // being put right, in the black before the last shot
    bool tried_{false};   // (a missing file is looked for once a film, not every frame)
};

}
