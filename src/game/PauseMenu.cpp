#include "outland/input/NativeTouch.hpp"
#include "outland/game/PauseMenu.hpp"
#include "outland/input/Gamepad.hpp"
#include "outland/input/PointerEvents.hpp"
#include <algorithm>
#include <cmath>
#include "outland/ui/HudText.hpp"   // (last: HUD text in the X-system where the font lacks ĉ ĝ ĥ ĵ ŝ ŭ)

namespace outland::game {
namespace {
const Color veil{6, 10, 8, 170}, panel_colour{14, 20, 16, 240}, ink{236, 240, 226, 255}, dim{168, 178, 160, 255},
    accent{185, 202, 139, 255}, idle{46, 58, 48, 255}, hot{230, 170, 60, 255};
float scale_of(int width, int height) { return std::clamp(std::min(width / 1280.0F, height / 720.0F), .5F, 1.6F); }
void text(const Font* font, const char* value, Vector2 at, float size, Color color) {
    if (font && font->texture.id) DrawTextEx(*font, value, at, size, 1, color);
    else DrawText(value, static_cast<int>(at.x), static_cast<int>(at.y), static_cast<int>(size), color);
}
float measure(const Font* font, const char* value, float size) {
    return font && font->texture.id ? MeasureTextEx(*font, value, size, 1).x : static_cast<float>(MeasureText(value, static_cast<int>(size)));
}
void centred(const Font* font, const char* value, Vector2 at, float size, Color color) {
    text(font, value, {at.x - measure(font, value, size) / 2, at.y - size / 2}, size, color);
}
void button(Rectangle r, const char* label, bool active, const Font* font, float s, float size = 17) {
    DrawRectangleRounded(r, .25F, 6, active ? accent : idle);
    // Long names shrink to fit their button.
    float fit = size * s;
    while (fit > 9 && measure(font, label, fit) > r.width - 10 * s) fit -= 1;
    centred(font, label, {r.x + r.width / 2, r.y + r.height / 2}, fit, active ? Color{20, 28, 20, 255} : ink);
}
// The menus' words.
struct Words {
    const char* main[7];
    const char* restart_again;
    const char* titles[3];
    const char* resumes;
    const char* back, *reset_settings, *reset_keys;
    const char* rows[PauseMenu::row_count][2];   // label, hint (or nullptr)
    const char* on, *off, *toggle, *hold;
    const char* touch_modes[3], *graphics_modes[3], *news_modes[3], *display_modes[2];
    const char* unlimited;
    const char* edit;
    const char* press_key, *capture_note, *note;
};
constexpr Words english{
    {"RESUME", "SETTINGS", "CONTROLS", "SAVE GAME", "RESTART", "QUIT TO MENU", "QUIT GAME"},
    "TAP AGAIN TO RESTART",
    {"PAUSED", "SETTINGS", "CONTROLS"},
    "ESC resumes",
    "BACK", "RESET CONTROLS", "RESET KEYS",
    {{"Mouse sensitivity", "PC: how far the view turns per mouse movement"},
     {"Touch look sensitivity", "phones: swipe on the right of the screen to look"},
     {"Controller look", "how fast the right stick turns the view"},
     {"Aiming sensitivity", "extra slow-down while aiming down sights"},
     {"Invert look up/down", nullptr},
     {"Aim (right mouse)", nullptr},
     {"Space bar", "FIRE: Space shoots on foot (laptops, touchpads); Left Alt jumps; the handbrake stays"},
     {"Aim assist", "touch and controller: slows and nudges the view onto enemies"},
     {"On-screen controls", "AUTO: on phones and touch screens"},
     {"Touch button size", nullptr},
     {"Touch layout", "move and resize each on-screen button"},
     {"Vibration", "phones: shots, hits, crashes and blasts"},
     {"Volume", nullptr},
     {"Car radio", "music at the wheel; O or RADIO changes the station"},
     {"Footsteps", "the sound of your own feet"},
     {"Sound", nullptr},
     {"Graphics", "AUTO adapts resolution to keep play smooth"},
     {"Messages", "AUTO: your business, island news once you've played a while"},
     {"Field of view", "how wide you see, on foot and at the wheel"},
     {"Frame rate", "PC: the most frames a second"},
     {"Display", "PC: F11 switches too"},
     {"FPS counter", "frames a second, top right"},
     {"Position", "where you are, top right: put it in a screenshot of a bug"}},
    "ON", "OFF", "TOGGLE", "HOLD",
    {"AUTO", "ON", "OFF"}, {"AUTO", "FAST", "SHARP"}, {"AUTO", "ONLY MINE", "OFF"}, {"WINDOWED", "FULLSCREEN"},
    "UNLIMITED",
    "EDIT",
    "PRESS A KEY",
    "Press a key or mouse button.  ESC cancels, BACKSPACE clears the slot.",
    "Click a slot to change it.  The mouse looks around; ESC opens this menu.",
};
bool toggle_row(PauseMenu::Row row) {
    using R = PauseMenu::Row;
    return row == R::TouchLayout || row == R::InvertY || row == R::AimToggle || row == R::SpaceFires || row == R::AimAssist || row == R::TouchControls || row == R::Vibration ||
           row == R::Footsteps || row == R::Sound || row == R::Graphics || row == R::News || row == R::Display || row == R::ShowFps || row == R::ShowPosition;
}
int rows_per_column() { return static_cast<int>((input::action_count + 1) / 2); }
} // namespace

void PauseMenu::open() {
    open_ = true;
    warm_ = true;
    standalone_ = false;
    focus_ = -1;
    page_ = Page::Main;
    capturing_ = -1;
    restart_armed_ = 0;
    leave_armed_ = 0;
}

Rectangle PauseMenu::menu_button(int width, int) {
    return {static_cast<float>(width - 174), 44.0F, 162.0F, 34.0F};
}

bool PauseMenu::tapped_menu_button(int width, int height, bool focused) {
    bool hit = false;
    for (const auto& p : clicks(focused)) hit |= CheckCollisionPointRec(p, menu_button(width, height));
    return hit;
}

Rectangle PauseMenu::panel(int width, int height, Page page) {
    const float s = scale_of(width, height), w = static_cast<float>(width), h = static_cast<float>(height);
    float pw = 420 * s, ph = 590 * s;
    if (page == Page::Settings) { pw = 1120 * s; ph = (150 + settings_per_column * 40) * s; }
    if (page == Page::Controls) { pw = 1120 * s; ph = (175 + rows_per_column() * 36) * s; }
    pw = std::min(pw, w - 16);
    ph = std::min(ph, h - 16);
    return {(w - pw) / 2, (h - ph) / 2, pw, ph};
}

Rectangle PauseMenu::main_button(int index, int width, int height) {
    const float s = scale_of(width, height);
    const auto p = panel(width, height, Page::Main);
    return {p.x + 40 * s, p.y + 82 * s + static_cast<float>(index) * 60 * s, p.width - 80 * s, 48 * s};
}

Rectangle PauseMenu::extra_button(int which, bool both, int width, int height, bool can_quit_game) {
    auto r = main_button(can_quit_game ? 7 : 6, width, height);
    if (both) {
        const float gap = 8 * scale_of(width, height);
        r.width = (r.width - gap) / 2;
        if (which == 1) r.x += r.width + gap;
    }
    return r;
}

Rectangle PauseMenu::row_button(Row row, int side, int width, int height) {
    const float s = scale_of(width, height);
    const auto p = panel(width, height, Page::Settings);
    const int index = static_cast<int>(row), column = index / settings_per_column, line = index % settings_per_column;
    const float column_width = (p.width - 72 * s) / 2;
    // (On a short screen the rows close up to fit above the footer's buttons.)
    const float pitch = std::min(40 * s, (p.height - 66 * s - 66 * s) / static_cast<float>(settings_per_column)), tall = std::min(34 * s, pitch - 2 * s);
    const float y = p.y + 66 * s + static_cast<float>(line) * pitch;
    const float right = p.x + 24 * s + static_cast<float>(column) * (column_width + 24 * s) + column_width;
    const float wide = std::min(170 * s, column_width * .42F), narrow = std::min(46 * s, wide * .3F);
    if (toggle_row(row)) return {right - wide, y, wide, tall};
    return side == 0 ? Rectangle{right - wide, y, narrow, tall} : Rectangle{right - narrow, y, narrow, tall};
}

Rectangle PauseMenu::slot(int action, int slot_index, int width, int height) {
    const float s = scale_of(width, height);
    const auto p = panel(width, height, Page::Controls);
    const int per = rows_per_column(), column = action / per, row = action % per;
    const float column_width = (p.width - 72 * s) / 2;
    const float x = p.x + 24 * s + static_cast<float>(column) * (column_width + 24 * s);
    const float label = column_width * .44F, slot_width = (column_width - label - 8 * s) / 2;
    return {x + label + static_cast<float>(slot_index) * (slot_width + 8 * s), p.y + 66 * s + static_cast<float>(row) * 36 * s,
            slot_width, 30 * s};
}

Rectangle PauseMenu::footer_button(int index, Page page, int width, int height) {
    const float s = scale_of(width, height);
    const auto p = panel(width, height, page);
    const float y = p.y + p.height - 58 * s;
    return index == 0 ? Rectangle{p.x + 24 * s, y, 170 * s, 42 * s} : Rectangle{p.x + p.width - 24 * s - 240 * s, y, 240 * s, 42 * s};
}

std::vector<Vector2> PauseMenu::clicks(bool focused) {
    std::vector<Vector2> out;
    std::unordered_set<int> current;
    const auto buffered = input::PointerEvents::presses();
    if (focused && !warm_) for (const auto& p : buffered) out.push_back(p);
    const int count = std::max(0, outland::input::touch_count());
    for (int i = 0; i < count; ++i) {
        const int id = outland::input::touch_id(i);
        if (id < 0 || !current.insert(id).second) continue;
        if (focused && !warm_ && buffered.empty() && !previous_.contains(id)) out.push_back(outland::input::touch_position(i));
    }
    if (focused && !warm_ && buffered.empty() && count == 0 && previous_.empty() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        out.push_back(GetMousePosition());
    previous_ = std::move(current);
    warm_ = false;
    return out;
}

PauseMenu::Result PauseMenu::update(GameSettings& settings, int width, int height, bool focused, float dt, bool can_quit_game) {
    status_time_ = std::max(0.0F, status_time_ - dt);
    restart_armed_ = std::max(0.0F, restart_armed_ - dt);
    leave_armed_ = std::max(0.0F, leave_armed_ - dt);
    if (!open_) return Result::None;
    // Rebinding: the next key or mouse button (not the click that chose the slot) takes the slot.
    if (capturing_ >= 0) {
        clicks(focused); // swallow taps while waiting
        if (capture_wait_ > 0) { --capture_wait_; return Result::None; }
        if (!focused) return Result::None;
        if (IsKeyPressed(KEY_ESCAPE)) { capturing_ = -1; return Result::None; }
        const int code = input::Bindings::captured();
        if (code == 0) return Result::None;
        const auto action = static_cast<input::Action>(capturing_);
        settings.bindings.bind(action, capture_slot_, code == KEY_BACKSPACE || code == KEY_DELETE ? 0 : code);
        capturing_ = -1;
        return Result::SettingsChanged;
    }
    Result result = Result::None;
    const auto back = [&] {
        if (page_ == Page::Main || standalone_) result = Result::Resume;
        else { page_ = Page::Main; focus_ = -1; }
    };
    if (focused && (IsKeyPressed(KEY_ESCAPE) || input::gamepad::back_pressed()) && !warm_) back();
    const auto changed = [&] { if (result == Result::None) result = Result::SettingsChanged; };
    const auto step = [&](float& value, float by, float lo, float hi) {
        const float next = std::clamp(std::round((value + by) * 100) / 100, lo, hi);
        if (next != value) { value = next; changed(); }
    };
    auto pressed_at = clicks(focused);
    if (focused && !warm_) pad_clicks(pressed_at, width, height, can_quit_game);
    for (const auto& p : pressed_at) {
        if (page_ == Page::Main) {
            for (int i = 0; i < (can_quit_game ? 7 : 6); ++i) {
                if (!CheckCollisionPointRec(p, main_button(i, width, height))) continue;
                switch (i) {
                case 0: result = Result::Resume; break;
                case 1: page_ = Page::Settings; focus_ = focus_ >= 0 ? 0 : -1; break;
                case 2: page_ = Page::Controls; focus_ = -1; break;
                case 3: result = Result::Save; break;
                case 4:
                    // Twice, so a stray tap never throws a match away.
                    if (restart_armed_ > 0) result = Result::Restart;
                    else restart_armed_ = 3;
                    break;
                case 5: result = Result::QuitHome; break;
                default: result = Result::QuitGame; break;
                }
            }
            const bool both = !leave_.empty() && !call_.empty();
            if (!call_.empty() && CheckCollisionPointRec(p, extra_button(1, both, width, height, can_quit_game))) result = Result::Call;
            if (!leave_.empty() && CheckCollisionPointRec(p, extra_button(0, both, width, height, can_quit_game))) {
                // Twice, so nobody leaves by accident.
                if (leave_armed_ > 0) { result = Result::Leave; leave_armed_ = 0; }
                else leave_armed_ = 3;
            }
            continue;
        }
        if (CheckCollisionPointRec(p, footer_button(0, page_, width, height))) { back(); continue; }
        if (CheckCollisionPointRec(p, footer_button(1, page_, width, height))) {
            if (page_ == Page::Settings) settings.reset_controls();
            else settings.bindings = input::Bindings::defaults();
            changed();
            continue;
        }
        if (page_ == Page::Controls) {
            for (int a = 0; a < static_cast<int>(input::action_count); ++a)
                for (int k = 0; k < 2; ++k)
                    if (CheckCollisionPointRec(p, slot(a, k, width, height))) { capturing_ = a; capture_slot_ = k; capture_wait_ = 1; }
            continue;
        }
        for (int r = 0; r < row_count; ++r) {
            const auto row = static_cast<Row>(r);
            const int sides = toggle_row(row) ? 1 : 2;
            for (int side = 2 - sides; side < 2; ++side) {
                if (!CheckCollisionPointRec(p, row_button(row, side, width, height))) continue;
                const float sign = side == 0 ? -1.0F : 1.0F;
                switch (row) {
                case Row::Mouse: step(settings.mouse_sensitivity, .1F * sign, GameSettings::min_mouse, GameSettings::max_mouse); break;
                case Row::PadLook: step(settings.pad_sensitivity, .1F * sign, GameSettings::min_pad, GameSettings::max_pad); break;
                case Row::Touch: step(settings.look_sensitivity, .1F * sign, GameSettings::min_sensitivity, GameSettings::max_sensitivity); break;
                case Row::AimSensitivity: step(settings.aim_sensitivity, .05F * sign, GameSettings::min_aim, GameSettings::max_aim); break;
                case Row::ButtonSize: step(settings.button_size, .1F * sign, GameSettings::min_buttons, GameSettings::max_buttons); break;
                case Row::Volume: step(settings.volume, .1F * sign, 0, 1); break;
                case Row::RadioVolume: step(settings.radio_volume, .1F * sign, 0, 1); break;
                case Row::InvertY: settings.invert_y = !settings.invert_y; changed(); break;
                case Row::AimToggle: settings.aim_toggle = !settings.aim_toggle; changed(); break;
                case Row::SpaceFires: settings.space_fires = !settings.space_fires; changed(); break;
                case Row::AimAssist: settings.aim_assist = !settings.aim_assist; changed(); break;
                case Row::Vibration: settings.vibration = !settings.vibration; changed(); break;
                case Row::Footsteps: settings.footsteps = !settings.footsteps; changed(); break;
                case Row::Sound: settings.muted = !settings.muted; changed(); break;
                case Row::TouchLayout: result = Result::EditTouchLayout; break;
                case Row::TouchControls:
                    settings.touch_controls = static_cast<GameSettings::TouchControls>((static_cast<int>(settings.touch_controls) + 1) % 3);
                    changed();
                    break;
                case Row::Graphics:
                    settings.graphics = static_cast<GameSettings::Graphics>((static_cast<int>(settings.graphics) + 1) % 3);
                    changed();
                    break;
                case Row::News:
                    settings.news = static_cast<GameSettings::News>((static_cast<int>(settings.news) + 1) % 3);
                    changed();
                    break;
                case Row::FieldOfView: step(settings.field_of_view, 5 * sign, GameSettings::min_fov, GameSettings::max_fov); break;
                case Row::FrameRate:
                    if (const int next = GameSettings::next_frame_rate(settings.frame_rate, side == 0 ? -1 : 1); next != settings.frame_rate) {
                        settings.frame_rate = next;
                        changed();
                    }
                    break;
                case Row::Display:
                    settings.display = settings.display == GameSettings::Display::Windowed ? GameSettings::Display::Fullscreen
                                                                                          : GameSettings::Display::Windowed;
                    changed();
                    break;
                case Row::ShowFps: settings.show_fps = !settings.show_fps; changed(); break;
                case Row::ShowPosition: settings.show_position = !settings.show_position; changed(); break;
                case Row::Count: break;
                }
            }
        }
    }
    if (result == Result::Restart) restart_armed_ = 0;
    if (result == Result::Resume || result == Result::Restart || result == Result::Leave || result == Result::Call || result == Result::QuitHome || result == Result::QuitGame) close();
    return result;
}

void PauseMenu::pad_clicks(std::vector<Vector2>& out, int width, int height, bool can_quit_game) {
    namespace pad = input::gamepad;
    const auto centre = [](Rectangle r) { return Vector2{r.x + r.width / 2, r.y + r.height / 2}; };
    const int vertical = pad::menu_vertical(), horizontal = pad::menu_horizontal();
    const bool accept = pad::menu_accept();
    if (page_ == Page::Controls) return;   // (rebinding is for keys; B / MENU go back)
    if (page_ == Page::Main) {
        const int mains = can_quit_game ? 7 : 6;
        const int count = mains + (leave_.empty() ? 0 : 1) + (call_.empty() ? 0 : 1);
        if (vertical != 0) focus_ = pad::move_focus(focus_, vertical, count);
        if (accept) {
            if (focus_ < 0) focus_ = 0;
            else if (focus_ < mains) out.push_back(centre(main_button(focus_, width, height)));
            else out.push_back(centre(focused_extra(width, height, can_quit_game)));
        }
        return;
    }
    // SETTINGS: the rows top to bottom (left column, then right), then BACK and RESET.
    const int count = row_count + 2;
    if (vertical != 0) focus_ = pad::move_focus(focus_, vertical, count);
    if (focus_ < 0) { if (accept || horizontal != 0) focus_ = 0; return; }
    if (focus_ >= row_count) {
        if (accept) out.push_back(centre(footer_button(focus_ - row_count, page_, width, height)));
        return;
    }
    const auto row = static_cast<Row>(focus_);
    if (toggle_row(row)) {
        if (accept || horizontal != 0) out.push_back(centre(row_button(row, 1, width, height)));
    } else if (horizontal != 0 || accept) {
        out.push_back(centre(row_button(row, horizontal < 0 ? 0 : 1, width, height)));
    }
}

void PauseMenu::draw(const GameSettings& settings, int width, int height, const Font* font, bool can_quit_game) const {
    const float s = scale_of(width, height);
    if (status_time_ > 0 && !status_.empty()) {
        const float size = 20 * s, tw = measure(font, status_.c_str(), size);
        const float alpha = std::min(1.0F, status_time_ * 2);
        DrawRectangleRounded({width / 2 - tw / 2 - 16 * s, 96 * s, tw + 32 * s, size + 16 * s}, .3F, 6, Fade(BLACK, .7F * alpha));
        text(font, status_.c_str(), {width / 2 - tw / 2, 104 * s}, size, Fade(accent, alpha));
    }
    if (!open_) return;
    DrawRectangle(0, 0, width, height, veil);
    const auto p = panel(width, height, page_);
    DrawRectangleRounded(p, .04F, 8, panel_colour);
    DrawRectangleRoundedLinesEx(p, .04F, 8, 2, Fade(accent, .5F));
    const auto& w = english;
    centred(font, w.titles[static_cast<int>(page_)], {p.x + p.width / 2, p.y + 34 * s}, 30 * s, accent);
    if (page_ == Page::Main) {
        for (int i = 0; i < (can_quit_game ? 7 : 6); ++i)
            button(main_button(i, width, height), i == 4 && restart_armed_ > 0 ? w.restart_again : w.main[i], i == 0 || (i == 4 && restart_armed_ > 0),
                   font, s, 20);
        const bool both = !leave_.empty() && !call_.empty();
        if (!call_.empty()) button(extra_button(1, both, width, height, can_quit_game), call_.c_str(), false, font, s, both ? 16 : 20);
        if (!leave_.empty()) {
            const auto r = extra_button(0, both, width, height, can_quit_game);
            DrawRectangleRounded(r, .25F, 6, leave_armed_ > 0 ? hot : Color{92, 40, 36, 255});
            const std::string label = leave_armed_ > 0 ? "TAP AGAIN TO " + leave_ : leave_;
            float fit = 20 * s;
            while (fit > 9 && measure(font, label.c_str(), fit) > r.width - 10 * s) fit -= 1;
            centred(font, label.c_str(), {r.x + r.width / 2, r.y + r.height / 2}, fit, ink);
        }
        centred(font, w.resumes, {p.x + p.width / 2, p.y + p.height - 22 * s}, 14 * s, dim);
        if (focus_ >= 0)
            DrawRectangleRoundedLinesEx(focus_ < (can_quit_game ? 7 : 6) ? main_button(focus_, width, height) : focused_extra(width, height, can_quit_game), .25F, 6,
                                        3 * s, hot);
        return;
    }
    button(footer_button(0, page_, width, height), w.back, false, font, s);
    button(footer_button(1, page_, width, height), page_ == Page::Settings ? w.reset_settings : w.reset_keys, false, font, s);
    if (page_ == Page::Settings) {
        struct Line { Row row; const char* label; const char* hint; };
        std::vector<Line> lines;
        for (int r = 0; r < row_count; ++r) lines.push_back({static_cast<Row>(r), w.rows[r][0], w.rows[r][1]});
        const auto& touch_modes = w.touch_modes;
        const auto& graphics_modes = w.graphics_modes;
        for (const auto& line : lines) {
            const auto r = row_button(line.row, 1, width, height);
            const int column = static_cast<int>(line.row) / settings_per_column;
            const float left = p.x + 24 * s + static_cast<float>(column) * ((p.width - 72 * s) / 2 + 24 * s);
            const float room = row_button(line.row, 0, width, height).x - left - 8 * s;
            float size = 17 * s;
            while (size > 9 && measure(font, line.label, size) > room) size -= 1;
            text(font, line.label, {left, r.y + 2 * s}, size, ink);
            if (line.hint && r.height >= 30 * s && measure(font, line.hint, 11 * s) <= room) text(font, line.hint, {left, r.y + 20 * s}, 11 * s, dim);
            const char* value = nullptr;
            bool on = false;
            switch (line.row) {
            case Row::Mouse: value = TextFormat("%.1f", settings.mouse_sensitivity); break;
            case Row::Touch: value = TextFormat("%.1f", settings.look_sensitivity); break;
            case Row::PadLook: value = TextFormat("%.1f", settings.pad_sensitivity); break;
            case Row::AimSensitivity: value = TextFormat("%.2f", settings.aim_sensitivity); break;
            case Row::ButtonSize: value = TextFormat("%d%%", static_cast<int>(std::round(settings.button_size * 100))); break;
            case Row::Volume: value = TextFormat("%d%%", static_cast<int>(std::round(settings.volume * 100))); break;
            case Row::RadioVolume: value = TextFormat("%d%%", static_cast<int>(std::round(settings.radio_volume * 100))); break;
            case Row::InvertY: on = settings.invert_y; button(r, on ? w.on : w.off, on, font, s); break;
            case Row::AimToggle: on = settings.aim_toggle; button(r, on ? w.toggle : w.hold, on, font, s); break;
            case Row::SpaceFires: on = settings.space_fires; button(r, on ? "FIRE" : "JUMP", on, font, s); break;
            case Row::AimAssist: on = settings.aim_assist; button(r, on ? w.on : w.off, on, font, s); break;
            case Row::Vibration: on = settings.vibration; button(r, on ? w.on : w.off, on, font, s); break;
            case Row::Footsteps: on = settings.footsteps; button(r, on ? w.on : w.off, on, font, s); break;
            case Row::Sound: on = !settings.muted; button(r, on ? w.on : w.off, on, font, s); break;
            case Row::TouchLayout: button(r, w.edit, !settings.touch_layout.empty(), font, s); break;
            case Row::TouchControls:
                button(r, touch_modes[static_cast<int>(settings.touch_controls)], settings.touch_controls != GameSettings::TouchControls::Off, font, s);
                break;
            case Row::Graphics: button(r, graphics_modes[static_cast<int>(settings.graphics)], true, font, s); break;
            case Row::News: button(r, w.news_modes[static_cast<int>(settings.news)], settings.news != GameSettings::News::Off, font, s); break;
            case Row::FieldOfView: value = TextFormat("%d", static_cast<int>(std::round(settings.field_of_view))); break;
            case Row::FrameRate: value = settings.frame_rate > 0 ? TextFormat("%d", settings.frame_rate) : w.unlimited; break;
            case Row::Display: {
                const bool full = settings.display == GameSettings::Display::Fullscreen;
                button(r, w.display_modes[full ? 1 : 0], full, font, s);
                break;
            }
            case Row::ShowFps: on = settings.show_fps; button(r, on ? w.on : w.off, on, font, s); break;
            case Row::ShowPosition: on = settings.show_position; button(r, on ? w.on : w.off, on, font, s); break;
            case Row::Count: break;
            }
            if (value) {
                const auto minus = row_button(line.row, 0, width, height);
                button(minus, "-", false, font, s, 22);
                button(r, "+", false, font, s, 22);
                centred(font, value, {(minus.x + minus.width + r.x) / 2, r.y + r.height / 2}, 18 * s, accent);
            }
        }
        // A controller's highlight: the whole row's controls (or BACK / RESET).
        if (focus_ >= row_count) DrawRectangleRoundedLinesEx(footer_button(focus_ - row_count, page_, width, height), .25F, 6, 3 * s, hot);
        else if (focus_ >= 0) {
            const auto row = static_cast<Row>(focus_);
            const auto a = row_button(row, toggle_row(row) ? 1 : 0, width, height), b = row_button(row, 1, width, height);
            DrawRectangleRoundedLinesEx({a.x - 4 * s, a.y - 2 * s, b.x + b.width - a.x + 8 * s, a.height + 4 * s}, .25F, 6, 2 * s, hot);
        }
        return;
    }
    // CONTROLS: every action with its two bindings.
    for (int a = 0; a < static_cast<int>(input::action_count); ++a) {
        const auto action = static_cast<input::Action>(a);
        const auto first = slot(a, 0, width, height);
        const float column_left = first.x - (first.width * 2 + 8 * s) * .44F / .56F;
        float size = 15 * s;
        const char* label = input::Bindings::label(action);
        while (size > 9 && measure(font, label, size) > first.x - column_left - 8 * s) size -= 1;
        text(font, label, {column_left, first.y + first.height / 2 - size / 2}, size, ink);
        for (int k = 0; k < 2; ++k) {
            const auto r = slot(a, k, width, height);
            if (capturing_ == a && capture_slot_ == k) {
                DrawRectangleRounded(r, .25F, 6, hot);
                centred(font, w.press_key, {r.x + r.width / 2, r.y + r.height / 2}, 13 * s, Color{30, 20, 10, 255});
            } else {
                button(r, input::Bindings::name(settings.bindings[action][static_cast<std::size_t>(k)]).c_str(), false, font, s, 14);
            }
        }
    }
    const char* note = capturing_ >= 0 ? w.capture_note : w.note;
    centred(font, note, {p.x + p.width / 2, p.y + p.height - 82 * s}, 14 * s, dim);
}

} // namespace outland::game
