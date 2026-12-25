#pragma once
#include <raylib.h>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

// Who are you? The screen a new game opens on. The sea has taken everything the player knew about
// themselves, so it is theirs to say: a name (stepped through, or typed) and how they look. Mouse,
// touch, keys or a controller. The game draws the figure into figure_box().
namespace outland::game::campaign {

struct Newcomer { std::string name, look; };
// The name people call them by ("Klara" of "Klara Novak").
std::string given_name(const std::string& name);

// The keys that led to the screen (E, through the skipper's words) are not letters of a name: nothing
// is typed until they have been let go, and a moment has passed for one tap too many.
class TypingGate {
public:
    static constexpr double moment = 1.5;
    void shut(double now) { from_ = now + moment; }
    void tapped(int letter, double now) { if (letter == 'e' || letter == 'E' || letter == 'f' || letter == 'F') shut(now); }   // still at it
    bool open(double now, bool use_held) {
        if (from_ > 0 && !use_held && now >= from_) from_ = 0;
        return from_ <= 0;
    }
private:
    double from_{0};
};

class ArrivalUI {
public:
    enum class Row { Given, Family, Look };
    static constexpr int row_count = 3;
    static constexpr int longest_name = 24;   // letters
    enum class Result { None, Back, Go };

    // The names to step through and the looks to choose from (game::wardrobe ids; the first is the
    // game's own). Opens on somebody at random, in the first look.
    void open(std::vector<std::string> given, std::vector<std::string> family, std::vector<std::string> looks, std::uint32_t seed);
    void close() { open_ = false; }
    void suggest(const Newcomer& who);   // open on somebody known, rather than at random
    // What the screen says (a new campaign's words unless told otherwise).
    struct Words {
        std::string title{"KIU VI ESTAS?"}, line{"A ship lost off Verda, one survivor, and no memory of a name. Who are you?"},
            note{"What you do with it is up to you."}, go{"WAKE UP"};
    };
    void set_words(Words words) { words_ = std::move(words); }
    [[nodiscard]] bool is_open() const { return open_; }
    [[nodiscard]] Newcomer newcomer() const;

    // The rules (update calls them; no window needed).
    void step(Row row, int by);
    void type(int codepoint);
    void erase();                 // the last letter
    void surprise();              // somebody else altogether

    Result update(int width, int height, bool focused);
    void draw(int width, int height, const Font& font) const;

    static Rectangle figure_box(int width, int height);
    static Rectangle arrow(Row row, bool right, int width, int height);
    enum class Button { Back, Surprise, Go };
    static Rectangle button(Button button, int width, int height);
private:
    [[nodiscard]] std::string value(Row row) const;
    [[nodiscard]] std::uint32_t random(std::uint32_t below);
    std::vector<std::string> given_, family_, looks_;
    int at_[row_count]{};
    std::string typed_;
    Words words_;
    bool typing_{false};
    bool open_{false}, warm_{false};
    int focus_{-1};
    std::uint32_t seed_{1};
    std::unordered_set<int> previous_;
    TypingGate gate_;
};

} // namespace outland::game::campaign
