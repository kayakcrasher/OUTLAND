#pragma once
#include <raylib.h>
#include <array>

// The film a LAN game opens on: a drone over Verda City, the Sovaĝa mountains and the islands, then
// OUTLAND LAN over the sea. It is the game's own camera over the live island (docs/lan-scene.md); a
// tap or a key skips it. The rules here need no window; draw() is the lettering and the black.
namespace outland::game::lan {

class Opening {
public:
    struct Shot { Vector3 eye_from, eye_to, look_from, look_to; float seconds; };
    static const std::array<Shot, 5>& shots();
    static constexpr float fade = .7F;            // seconds to and from black at a cut
    static constexpr float lettering = 2.0F;      // into the last shot: the letters begin
    static constexpr float patience = 6;          // seconds of black at most while the land comes in
    static constexpr float fov = 52;
    static constexpr float hour = 17.55F;          // the light it is filmed in, whatever the island's clock says

    void start(int from_shot = 0);
    void stop() { *this = {}; }
    void skip();                                  // to black, and out
    // One frame. `ready`: the land round the camera is there (it is, at each cut, only after a while).
    void advance(float dt, bool ready);

    [[nodiscard]] bool active() const { return stage_ != Stage::Off; }
    [[nodiscard]] bool filming() const { return stage_ == Stage::Waiting || stage_ == Stage::Rolling; }   // the camera is the film's
    [[nodiscard]] bool begun() const { return filming() && !leaving_ && (shot_ > 0 || time_ > 0); }   // there was something to see
    [[nodiscard]] bool skippable() const { return filming() && !leaving_; }
    [[nodiscard]] int shot() const { return shot_; }
    [[nodiscard]] bool last_shot() const { return filming() && shot_ + 1 == static_cast<int>(shots().size()); }
    [[nodiscard]] float time() const { return time_; }          // into this shot
    [[nodiscard]] float cover() const;                          // 0..1: how black the picture is
    [[nodiscard]] float letters() const;                        // seconds since the lettering began (negative: not yet)
    void aim(Camera3D& camera) const;
    [[nodiscard]] bool at_sea() const { return filming() && shot_ >= 3; }
    static void draw_open_sea(Vector3 camera, float land);      // beyond the `land` metres streamed round the camera
    void seek(float seconds);                                   // (dev builds: a still of any moment)
    static float length();                                      // of all the shots, in seconds

    // Over the finished picture: the bars, the letters rising out of the sea, how to skip, the black.
    void draw(const Camera3D& camera, int width, int height, const Font& font, const char* how_to_skip) const;

private:
    enum class Stage { Off, Waiting, Rolling, Landing, Clearing };   // Landing: back at the player, in black
    Stage stage_{Stage::Off};
    int shot_{0};
    float time_{0}, waited_{0}, out_{0};
    bool leaving_{false};
};

}
