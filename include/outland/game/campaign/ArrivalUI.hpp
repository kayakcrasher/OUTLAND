#pragma once
#include <raylib.h>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

// Who are you? The screen a new game opens on. The sea has taken everything the player knew about
// themselves, so it is theirs to say: a name (stepped through, or typed) and how they look. Mouse,
// touch, keys or a controller. The game draws the figure into figure_box().
namespace outland::game::campaign {

struct Newcomer { std::string name, look; };
// The name people call them by ("Klara" of "Klara Novak").
std::string given_name(const std::string& name);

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
    bool typing_{false};
    bool open_{false}, warm_{false};
    int focus_{-1};
    std::uint32_t seed_{1};
    std::unordered_set<int> previous_;
};

} // namespace outland::game::campaign
