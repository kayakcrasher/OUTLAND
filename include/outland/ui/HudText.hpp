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

}  // namespace outland::ui

#define DrawText ::outland::ui::hud_draw_text
#define DrawTextEx ::outland::ui::hud_draw_text_ex
#define MeasureText ::outland::ui::hud_measure_text
#define MeasureTextEx ::outland::ui::hud_measure_text_ex
