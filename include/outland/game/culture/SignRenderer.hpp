#pragma once
#include "outland/engine/render/GeometryRecorder.hpp"
#include "outland/game/culture/Signage.hpp"
#include <raylib.h>
#include <string>
#include <vector>

namespace outland::game::culture {

// Draws Signage inside BeginMode3D. Needs a GL context: load() after the window opens.
// Boards and posts go out untextured, then all lettering in one batch with the font atlas, then
// the flags with their cloth texture, so a street full of signs costs a few draw calls.
class SignRenderer {
public:
    ~SignRenderer();
    // `application_dir` is searched first for assets/fonts/DejaVuSans-Bold.ttf, then the working
    // directory. Without the font the signs draw with raylib's default font (no ĉ ĝ ĥ ĵ ŝ ŭ).
    void load(const std::string& application_dir);
    void unload();
    void set(Signage signage);
    const Signage& signage() const { return signage_; }
    // Flags that come and go (the gangs' banners over the turf they hold), drawn with the rest.
    void set_banners(std::vector<FlagPole> banners) { banners_ = std::move(banners); }
    const std::vector<FlagPole>& banners() const { return banners_; }
    // La Verda Mano's banner as a texture (the mural and the car's livery use it too).
    const Texture2D& verda_mano_texture() const { return verda_mano_; }
    const Font& font() const { return font_; } // also for HUD text with Esperanto letters
    bool from_the_air{false};   // staffs drawn thick enough to see from a drone
    void draw(Vector3 camera, Vector3 camera_target, float time_seconds) const;
    // The boards lit from within (Sign::lit), over the night's darkening; `lamps` 0 .. 1.
    void draw_lit(Vector3 camera, float lamps) const;

    static constexpr float sign_range = 120;   // boards drawn within this
    static constexpr float text_range = 75;    // lettering drawn within this
    static constexpr float flag_range = 500;
    static constexpr float lit_range = 320;    // lit boards (as far as the buildings they are on)

private:
    struct Measured { float width{0}, height{0}; std::vector<float> scale; std::vector<float> back_scale; };
    float measure(const std::string& text, float height) const;
    void layout();
    void text_line(const std::string& text, float height, float scale, float y_top, Color ink) const;

    Signage signage_;
    std::vector<Measured> measured_;
    Font font_{};
    bool own_font_{false};
    std::vector<FlagPole> banners_;
    Texture2D flag_{}, apelacio_{}, verda_mano_{};
    bool loaded_{false};
    mutable engine::GeometryRecorder recorder_;
    // In chunks of signs near one another, each well inside one recording (a recording that
    // overflows loses what was drawn before the overflow without knowing it): the boards and the
    // lettering apart, so each is drawn only within its range of the camera (beyond it the depth
    // buffer can no longer tell lettering from board, and distant signs shimmer).
    struct Baked { engine::RecordedGeometry boards, letters; Vector3 centre{}; float radius{0}; };
    mutable std::vector<Baked> baked_;
    mutable bool baked_ready_{false}, bake_failed_{false};
};
}
