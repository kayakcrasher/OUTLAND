#pragma once
// Text in raylib's default font (the HUD, menus, prompts) spells Esperanto's six accented letters
// in the X-system (ŝ -> sx, ĉ -> cx, ĝ -> gx, ĥ -> hx, ĵ -> jx, ŭ -> ux): that font has no glyphs
// for them and drew "?" ("Fre?a"). Capitals take a capital X in an all-caps word ("FISXMERKATO")
// and a small one otherwise ("Cxe"). Text in any other font (the signs' font has the letters) is
// drawn as it is.
//
// Include this after every other header in a file that draws HUD text: it routes raylib's
// DrawText, DrawTextEx, MeasureText and MeasureTextEx through the X-system for the rest of it.
#include <raylib.h>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace outland::ui {

// The text with the accented letters spelled out; `text` itself when it has none.
inline bool needs_x_system(const char* text) {
    if (!text) return false;
    for (const char* p = text; *p; ++p)
        if ((static_cast<unsigned char>(*p) == 0xC4 || static_cast<unsigned char>(*p) == 0xC5) && p[1]) return true;
    return false;
}

inline std::string x_system(std::string_view text) {
    std::string out;
    out.reserve(text.size() + 4);
    const auto upper = [](char c) { return c >= 'A' && c <= 'Z'; };
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto c = static_cast<unsigned char>(text[i]);
        if ((c == 0xC4 || c == 0xC5) && i + 1 < text.size()) {
            const auto d = static_cast<unsigned char>(text[i + 1]);
            const int cp = ((c & 0x1F) << 6) | (d & 0x3F);
            char base = 0;
            switch (cp) {
                case 0x108: base = 'C'; break; case 0x109: base = 'c'; break;
                case 0x11C: base = 'G'; break; case 0x11D: base = 'g'; break;
                case 0x124: base = 'H'; break; case 0x125: base = 'h'; break;
                case 0x134: base = 'J'; break; case 0x135: base = 'j'; break;
                case 0x15C: base = 'S'; break; case 0x15D: base = 's'; break;
                case 0x16C: base = 'U'; break; case 0x16D: base = 'u'; break;
                default: break;
            }
            if (base) {
                out += base;
                bool caps = false;
                if (upper(base)) {
                    // An all-caps word: the letter after (or before) is a capital too.
                    const char after = i + 2 < text.size() ? text[i + 2] : 0, before = i > 0 ? text[i - 1] : 0;
                    caps = upper(after) || (!(after >= 'a' && after <= 'z') && upper(before));
                }
                out += caps ? 'X' : 'x';
                ++i;
                continue;
            }
        }
        out += static_cast<char>(c);
    }
    return out;
}

inline bool default_font(Font font) { return font.texture.id == GetFontDefault().texture.id; }

inline void hud_draw_text(const char* text, int x, int y, int size, Color colour) {
    if (needs_x_system(text)) ::DrawText(x_system(text).c_str(), x, y, size, colour);
    else ::DrawText(text, x, y, size, colour);
}
inline void hud_draw_text_ex(Font font, const char* text, Vector2 at, float size, float spacing, Color colour) {
    if (default_font(font) && needs_x_system(text)) ::DrawTextEx(font, x_system(text).c_str(), at, size, spacing, colour);
    else ::DrawTextEx(font, text, at, size, spacing, colour);
}
inline int hud_measure_text(const char* text, int size) {
    return needs_x_system(text) ? ::MeasureText(x_system(text).c_str(), size) : ::MeasureText(text, size);
}
inline Vector2 hud_measure_text_ex(Font font, const char* text, float size, float spacing) {
    return default_font(font) && needs_x_system(text) ? ::MeasureTextEx(font, x_system(text).c_str(), size, spacing)
                                                      : ::MeasureTextEx(font, text, size, spacing);
}

// The text broken at its spaces into rows no wider than `most`; `width(row)` measures one. A single
// word wider than that has a row to itself.
template <class Width>
std::vector<std::string> wrap_text(std::string_view text, float most, Width&& width) {
    std::vector<std::string> rows;
    std::string row, word;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        const char c = i < text.size() ? text[i] : ' ';
        if (c != ' ') { word += c; continue; }
        if (word.empty()) continue;
        const std::string trial = row.empty() ? word : row + " " + word;
        if (!row.empty() && width(trial) > most) { rows.push_back(std::move(row)); row = word; }
        else row = trial;
        word.clear();
    }
    if (!row.empty()) rows.push_back(std::move(row));
    return rows;
}

// A line that must fit `most`: at `size`, or smaller down to `smallest`, or else in rows of that. `width(row, size)`
// measures one (BUG-085: the shop lists' small print ran off the panel).
struct Fitted { float size{}; std::vector<std::string> rows; };
template <class Width>
Fitted fit_text(std::string_view text, float most, float size, float smallest, Width&& width) {
    const std::string line{text};
    while (size > smallest && width(line, size) > most) size = size - .5F > smallest ? size - .5F : smallest;
    if (width(line, size) <= most) return {size, {line}};
    return {size, wrap_text(line, most, [&](const std::string& row) { return width(row, size); })};
}

// A message across the middle of the screen, on a dark strip, with its last row at `y`: it grows upward,
// and never past the sides of the screen (BUG-079). Returns how much higher than one row it stands.
inline float hud_strip(Font font, const std::string& text, float size, float y, Color ink, Color back) {
    const float screen = static_cast<float>(GetScreenWidth()), step = size + 4;
    const auto width = [&](const std::string& s) { return hud_measure_text_ex(font, s.c_str(), size, 1).x; };
    float widest = width(text);
    const auto rows = widest > screen * .8F ? wrap_text(text, screen * .8F, width) : std::vector<std::string>{text};
    if (rows.size() > 1) { widest = 0; for (const auto& r : rows) widest = widest > width(r) ? widest : width(r); }
    const float lift = step * static_cast<float>(rows.empty() ? 0 : rows.size() - 1);
    ::DrawRectangleRec({screen / 2 - widest / 2 - 13, y - lift - 5, widest + 26, size + 11 + lift}, back);
    for (std::size_t i = 0; i < rows.size(); ++i)
        hud_draw_text_ex(font, rows[i].c_str(), {screen / 2 - width(rows[i]) / 2, y - lift + step * static_cast<float>(i)}, size, 1, ink);
    return lift;
}

}  // namespace outland::ui

#define DrawText ::outland::ui::hud_draw_text
#define DrawTextEx ::outland::ui::hud_draw_text_ex
#define MeasureText ::outland::ui::hud_measure_text
#define MeasureTextEx ::outland::ui::hud_measure_text_ex
