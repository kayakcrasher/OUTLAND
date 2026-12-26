#pragma once
#include <raylib.h>

// The first thing on the screen: a black gnome on white, "A product of" above him, GNOMEdata below
// (docs/title.md). It goes up before the island is loaded and stays while it loads, then goes down
// through black to the menu. The timing needs no window.
namespace outland::game::title {

class Splash {
public:
    static constexpr float fade_in = .5F, least = 2.4F, fade_out = .45F, reveal = .7F;
    static constexpr float patience = 9;   // seconds after loading at most, whatever still isn't ready

    // Shows it and fades it in, over real frames (then loading may block: the picture stays up).
    void open(const Font& font);
    void close();                      // frees the picture
    void skip() { stage_ = Stage::Off; }

    void start() { *this = Splash(picture_); stage_ = Stage::In; }
    // One frame. `ready`: the menu behind it is ready to be seen.
    void advance(float dt, bool ready);
    [[nodiscard]] bool active() const { return stage_ != Stage::Off; }
    [[nodiscard]] bool covers() const { return active() && stage_ != Stage::Reveal; }   // nothing of the menu shows, or takes a click
    [[nodiscard]] float white() const;    // how bright the page is: 0 black .. 1
    [[nodiscard]] float ink() const;      // how black the gnome and the words are
    [[nodiscard]] float black() const;    // over the menu, as it comes up
    void draw(int width, int height, const Font& font) const;

    Splash() = default;
private:
    explicit Splash(Texture2D picture) : picture_(picture) {}
    enum class Stage { Off, In, Hold, Out, Reveal };
    Stage stage_{Stage::Off};
    float time_{0}, held_{0};
    Texture2D picture_{};
};

// The big letters of the start-up screen and the menu's title.
Font load_big_font();

}
