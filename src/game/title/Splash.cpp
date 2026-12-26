#include "outland/game/title/Splash.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace outland::game::title {
namespace {
float smooth(float t) { t = std::clamp(t, 0.0F, 1.0F); return t * t * (3 - 2 * t); }
std::string asset(const char* relative) {
    const std::string packaged = std::string(GetApplicationDirectory()) + relative;
    return FileExists(packaged.c_str()) ? packaged : relative;
}
}

Font load_big_font() {
    Font font = LoadFontEx(asset("assets/fonts/DejaVuSans-Bold.ttf").c_str(), 128, nullptr, 0);
    if (font.texture.id) {GenTextureMipmaps(&font.texture); SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);}
    return font;
}

void Splash::open(const Font& font) {
    picture_ = LoadTexture(asset("assets/title/gnome.png").c_str());
    if (picture_.id) {GenTextureMipmaps(&picture_); SetTextureFilter(picture_, TEXTURE_FILTER_TRILINEAR);}
    start();
    for (int frame = 0; frame < 90 && stage_ == Stage::In && !WindowShouldClose(); ++frame) {
        advance(GetFrameTime(), false);
        BeginDrawing();
        draw(GetScreenWidth(), GetScreenHeight(), font);
        EndDrawing();
    }
}

void Splash::close() {
    if (picture_.id) UnloadTexture(picture_);
    picture_ = {};
    stage_ = Stage::Off;
}

void Splash::advance(float dt, bool ready) {
    // (The frame after loading is seconds long: they were seen, so they count toward `least`.)
    dt = std::isfinite(dt) ? std::max(dt, 0.0F) : 0.0F;
    if (stage_ == Stage::Hold) held_ += std::min(dt, least); else dt = std::min(dt, .1F);
    time_ += dt;
    const auto next = [&](Stage stage) { stage_ = stage; time_ = 0; };
    switch (stage_) {
    case Stage::Off: break;
    case Stage::In: if (time_ >= fade_in) next(Stage::Hold); break;
    case Stage::Hold: if (held_ >= least && (ready || held_ >= patience)) next(Stage::Out); break;
    case Stage::Out: if (time_ >= fade_out) next(Stage::Reveal); break;
    case Stage::Reveal: if (time_ >= reveal) next(Stage::Off); break;
    }
}

float Splash::white() const {
    if (stage_ == Stage::In || stage_ == Stage::Hold) return 1;
    return stage_ == Stage::Out ? 1 - smooth(time_ / fade_out) : 0;
}
float Splash::ink() const { return stage_ == Stage::In ? smooth(time_ / fade_in) : stage_ == Stage::Off || stage_ == Stage::Reveal ? 0.0F : 1.0F; }
float Splash::black() const { return stage_ == Stage::Reveal ? 1 - smooth(time_ / reveal) : 0; }

void Splash::draw(int width, int height, const Font& font) const {
    if (!active()) return;
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    if (stage_ == Stage::Reveal) {DrawRectangle(0, 0, width, height, Fade(BLACK, black())); return;}
    const auto level = static_cast<unsigned char>(std::lround(255 * white()));
    ClearBackground({level, level, level, 255});
    const Color black_ink = Fade(BLACK, ink());
    // Three rows: a sixth of the height for the words above, a quarter for the name below.
    const auto words = [&](const char* text, float size, float y, float spacing) {
        float wide = MeasureTextEx(font, text, size, size * spacing).x;
        if (wide > w * .88F) {size *= w * .88F / wide; wide = w * .88F;}
        DrawTextEx(font, text, {(w - wide) / 2, y - size / 2}, size, size * spacing, black_ink);
    };
    words("A product of", h * .058F, h * .105F, .04F);
    words("GNOMEdata", h * .15F, h * .87F, .02F);
    if (picture_.id) {
        float tall = h * .58F, wide = tall * static_cast<float>(picture_.width) / static_cast<float>(picture_.height);
        if (wide > w * .8F) {tall *= w * .8F / wide; wide = w * .8F;}
        DrawTexturePro(picture_, {0, 0, static_cast<float>(picture_.width), static_cast<float>(picture_.height)},
                       {(w - wide) / 2, h * .465F - tall / 2, wide, tall}, {0, 0}, 0, black_ink);
    }
}

}
