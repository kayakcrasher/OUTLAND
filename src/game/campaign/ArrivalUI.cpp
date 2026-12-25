#include "outland/game/campaign/ArrivalUI.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/input/NativeTouch.hpp"
#include "outland/input/PointerEvents.hpp"
#include <algorithm>
#include <cmath>
#include "outland/ui/HudText.hpp"

namespace outland::game::campaign {
namespace {
// The home screen's 900 x 720 design space.
float scale(int w, int h) { return std::max(.1F, std::min(w / 900.0F, h / 720.0F)); }
Rectangle box(float x, float y, float bw, float bh, int w, int h) {
    const float s = scale(w, h);
    return {(w - 900 * s) / 2 + x * s, (h - 720 * s) / 2 + y * s, bw * s, bh * s};
}
constexpr Color gold{255, 214, 120, 255}, ink{236, 240, 226, 255}, soft{185, 202, 139, 255}, field{38, 45, 38, 235};

// One letter fewer (UTF-8).
void chop(std::string& text) {
    while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) text.pop_back();
    if (!text.empty()) text.pop_back();
}
int letters(const std::string& text) {
    return static_cast<int>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
}
}

std::string given_name(const std::string& name) { return name.substr(0, name.find(' ')); }

void ArrivalUI::open(std::vector<std::string> given, std::vector<std::string> family, std::vector<std::string> looks, std::uint32_t seed) {
    given_ = std::move(given);
    family_ = std::move(family);
    looks_ = std::move(looks);
    seed_ = seed | 1U;
    surprise();
    at_[static_cast<int>(Row::Look)] = 0;
    focus_ = -1;
    open_ = warm_ = true;
}

std::uint32_t ArrivalUI::random(std::uint32_t below) {
    seed_ ^= seed_ << 13;
    seed_ ^= seed_ >> 17;
    seed_ ^= seed_ << 5;
    return below ? seed_ % below : 0;
}

void ArrivalUI::surprise() {
    const std::size_t sizes[]{given_.size(), family_.size(), looks_.size()};
    for (int i = 0; i < row_count; ++i) at_[i] = static_cast<int>(random(static_cast<std::uint32_t>(sizes[i])));
    typing_ = false;
    typed_.clear();
}

std::string ArrivalUI::value(Row row) const {
    const auto i = static_cast<std::size_t>(at_[static_cast<int>(row)]);
    switch (row) {
    case Row::Given: return i < given_.size() ? given_[i] : "";
    case Row::Family: return i < family_.size() ? family_[i] : "";
    default: return i < looks_.size() ? looks_[i] : "";
    }
}

void ArrivalUI::suggest(const Newcomer& who) {
    if (!who.name.empty()) {typed_ = who.name; typing_ = true;}
    const auto look = std::find(looks_.begin(), looks_.end(), who.look);
    if (look != looks_.end()) at_[static_cast<int>(Row::Look)] = static_cast<int>(look - looks_.begin());
}

Newcomer ArrivalUI::newcomer() const {
    std::string name = typed_;
    while (!name.empty() && name.back() == ' ') name.pop_back();
    if (!typing_ || name.empty()) name = value(Row::Given) + " " + value(Row::Family);
    return {name, value(Row::Look)};
}

void ArrivalUI::step(Row row, int by) {
    const std::size_t sizes[]{given_.size(), family_.size(), looks_.size()};
    const int k = static_cast<int>(row), n = static_cast<int>(sizes[k]);
    if (n > 0) at_[k] = ((at_[k] + by) % n + n) % n;
    if (row == Row::Given || row == Row::Family) typing_ = false;   // a name off the list again
}

void ArrivalUI::type(int codepoint) {
    // Letters (Verdan ones too), a space, a hyphen, an apostrophe: what a name is made of.
    const bool letter = (codepoint >= 'A' && codepoint <= 'Z') || (codepoint >= 'a' && codepoint <= 'z') ||
                        (codepoint >= 0xC0 && codepoint < 0x180 && codepoint != 0xD7 && codepoint != 0xF7);
    if (!letter && codepoint != ' ' && codepoint != '-' && codepoint != '\'') return;
    if (!typing_) { typing_ = true; typed_.clear(); }
    if (letters(typed_) >= longest_name || (codepoint == ' ' && (typed_.empty() || typed_.back() == ' '))) return;
    int bytes = 0;
    const char* utf8 = CodepointToUTF8(codepoint, &bytes);
    typed_.append(utf8, static_cast<std::size_t>(bytes));
}

void ArrivalUI::erase() {
    if (!typing_) { typed_ = newcomer().name; typing_ = true; }
    chop(typed_);
}

Rectangle ArrivalUI::figure_box(int w, int h) { return box(30, 112, 350, 500, w, h); }
Rectangle ArrivalUI::arrow(Row row, bool right, int w, int h) {
    return box(right ? 810.0F : 410.0F, 240 + 104.0F * static_cast<float>(row), 60, 54, w, h);
}
Rectangle ArrivalUI::button(Button b, int w, int h) {
    switch (b) {
    case Button::Back: return box(30, 636, 180, 54, w, h);
    case Button::Surprise: return box(410, 636, 200, 54, w, h);
    default: return box(630, 636, 240, 54, w, h);
    }
}

ArrivalUI::Result ArrivalUI::update(int w, int h, bool focused) {
    std::vector<Vector2> points;
    const auto buffered = input::PointerEvents::presses();
    points.assign(buffered.begin(), buffered.end());
    std::unordered_set<int> current;
    const int count = std::max(0, input::touch_count());
    for (int i = 0; i < count; ++i) {
        const int id = input::touch_id(i);
        if (id >= 0 && current.insert(id).second && buffered.empty() && !previous_.contains(id)) points.push_back(input::touch_position(i));
    }
    if (buffered.empty() && count == 0 && previous_.empty() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) points.push_back(GetMousePosition());
    previous_ = std::move(current);
    if (warm_ || !focused) {   // the press that opened it is not one of its own
        warm_ = false;
        gate_.shut(GetTime());   // (from the first look at the screen: it is opened before the film)
        while (GetCharPressed() != 0) {}
        return Result::None;
    }
    Result result = Result::None;
    const auto press = [&](Button b) {
        if (b == Button::Back) result = Result::Back;
        if (b == Button::Surprise) surprise();
        if (b == Button::Go) result = Result::Go;
    };
    constexpr Button buttons[]{Button::Back, Button::Surprise, Button::Go};
    for (const auto p : points) {
        for (int r = 0; r < row_count; ++r)
            for (const bool right : {false, true})
                if (CheckCollisionPointRec(p, arrow(static_cast<Row>(r), right, w, h))) step(static_cast<Row>(r), right ? 1 : -1);
        for (const auto b : buttons) if (CheckCollisionPointRec(p, button(b, w, h))) press(b);
    }
    // Keys and the controller: up and down through the rows and buttons, left and right to change.
    const auto key = [](int k) { return IsKeyPressed(k) || IsKeyPressedRepeat(k); };
    const int down = key(KEY_DOWN) || key(KEY_TAB) ? 1 : key(KEY_UP) ? -1 : input::gamepad::menu_vertical();
    const int across = key(KEY_RIGHT) ? 1 : key(KEY_LEFT) ? -1 : input::gamepad::menu_horizontal();
    constexpr int stops = row_count + 3;
    if (down != 0) focus_ = focus_ < 0 ? 0 : (focus_ + down + stops) % stops;
    if (across != 0) {
        if (focus_ < 0) focus_ = 0;
        if (focus_ < row_count) step(static_cast<Row>(focus_), across);
        else focus_ = row_count + (focus_ - row_count + across + 3) % 3;
    }
    if (key(KEY_BACKSPACE)) erase();
    const bool letters = gate_.open(GetTime(), IsKeyDown(KEY_E) || IsKeyDown(KEY_F));
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        if (letters) type(c);
        else gate_.tapped(c, GetTime());
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || input::gamepad::menu_accept()) {
        if (focus_ >= row_count) press(buttons[focus_ - row_count]);
        else if (focus_ < 0 && !IsKeyPressed(KEY_ENTER) && !IsKeyPressed(KEY_KP_ENTER)) focus_ = 0;
        else focus_ = stops - 1;   // on to WAKE UP; again to go
    }
    if (IsKeyPressed(KEY_ESCAPE) || input::gamepad::back_pressed()) result = Result::Back;
    return result;
}

void ArrivalUI::draw(int w, int h, const Font& font) const {
    const float s = scale(w, h);
    const auto measure = [&](const std::string& t, float size) { return MeasureTextEx(font, t.c_str(), size, 1).x; };
    const auto write = [&](const std::string& t, float x, float y, float size, Color c) {
        const Rectangle r = box(x, y, 0, size, w, h);
        DrawTextEx(font, t.c_str(), {r.x, r.y}, r.height, 1, c);
    };
    // Text centred in a box, smaller when it would not fit.
    const auto centre = [&](const std::string& t, Rectangle r, float size, Color c) {
        size *= s;
        if (const float wide = measure(t, size); wide > r.width - 8 * s) size *= (r.width - 8 * s) / wide;
        DrawTextEx(font, t.c_str(), {r.x + (r.width - measure(t, size)) / 2, r.y + (r.height - size) / 2}, size, 1, c);
    };
    ClearBackground(Color{24, 31, 25, 255});
    DrawRectangleGradientV(0, 0, w, h, Color{52, 73, 56, 255}, Color{17, 20, 17, 255});
    write(words_.title, 30, 24, 40, RAYWHITE);
    write(words_.line, 30, 72, 21, soft);

    const Rectangle frame = figure_box(w, h);
    DrawRectangleGradientV(static_cast<int>(frame.x), static_cast<int>(frame.y), static_cast<int>(frame.width), static_cast<int>(frame.height), Color{84, 108, 96, 255}, Color{30, 38, 32, 255});
    DrawRectangleLinesEx(frame, 2, Color{150, 160, 140, 255});

    const auto who = newcomer();
    const Rectangle plate = box(410, 112, 460, 58, w, h);
    DrawRectangleRounded(plate, .12F, 8, Color{16, 20, 16, 235});
    DrawRectangleRoundedLinesEx(plate, .12F, 8, typing_ ? 2 : 1, typing_ ? gold : Color{150, 160, 140, 255});
    const bool caret = typing_ && std::fmod(GetTime(), 1.0) < .5;
    centre((typing_ ? typed_ : who.name) + (caret ? "|" : typing_ ? " " : ""), plate, 30, ink);
    if (!input::PointerEvents::touch_screen()) write("Type a name of your own, or pick one below", 414, 174, 16, GRAY);

    const char* names[]{"FIRST NAME", "FAMILY NAME", "LOOK"};
    for (int r = 0; r < row_count; ++r) {
        const auto row = static_cast<Row>(r);
        const Rectangle left = arrow(row, false, w, h), right = arrow(row, true, w, h);
        write(names[r], 410, 216 + 104.0F * static_cast<float>(r), 16, soft);
        const Rectangle middle{left.x + left.width + 6 * s, left.y, right.x - left.x - left.width - 12 * s, left.height};
        DrawRectangleRec(middle, field);
        centre(row == Row::Look ? std::to_string(at_[r] + 1) + " / " + std::to_string(std::max<std::size_t>(1, looks_.size())) : value(row), middle, 25,
               typing_ && r < 2 ? GRAY : ink);
        for (const Rectangle a : {left, right}) {
            const bool hover = CheckCollisionPointRec(GetMousePosition(), a);
            DrawRectangleRec(a, hover ? Color{80, 100, 72, 240} : Color{52, 62, 50, 240});
            centre(a.x == left.x ? "<" : ">", a, 28, RAYWHITE);
        }
        if (focus_ == r) DrawRectangleLinesEx({left.x - 3, left.y - 3, right.x + right.width - left.x + 6, left.height + 6}, 3, Color{230, 170, 60, 255});
    }
    write(words_.note, 410, 560, 17, LIGHTGRAY);
    const char* labels[]{"BACK", "SURPRISE ME", words_.go.c_str()};
    for (int i = 0; i < 3; ++i) {
        const Rectangle r = button(static_cast<Button>(i), w, h);
        const bool hover = CheckCollisionPointRec(GetMousePosition(), r);
        DrawRectangleRounded(r, .15F, 8, i == 2 ? (hover ? Color{0, 140, 78, 255} : Color{0, 110, 60, 255}) : hover ? Color{80, 100, 72, 240} : field);
        DrawRectangleRoundedLinesEx(r, .15F, 8, focus_ == row_count + i ? 3.0F : 1.0F, focus_ == row_count + i ? Color{230, 170, 60, 255} : WHITE);
        centre(labels[i], r, 22, RAYWHITE);
    }
}

} // namespace outland::game::campaign
