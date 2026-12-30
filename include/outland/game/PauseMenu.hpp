#pragma once
#include "outland/game/Settings.hpp"
#include <raylib.h>
#include <string>
#include <unordered_set>
#include <vector>

// The pause menu, as in other games: ESC (or the MENU button) stops play and offers RESUME,
// SETTINGS (look sensitivity, aiming, touch controls, sound, graphics), CONTROLS (every key and
// mouse button, rebindable), SAVE GAME, RESTART (tap twice: saves, then starts the mode afresh),
// QUIT TO MENU and, on a PC, QUIT GAME. In Explore, a member of a gang, the Policio or the
// truckers' brotherhood also gets a LEAVE button (tap twice, like RESTART).
namespace outland::game {

class PauseMenu {
public:
    enum class Page { Main, Settings, Controls };
    enum class Result { None, Resume, SettingsChanged, Save, Restart, QuitHome, QuitGame, EditTouchLayout, Leave, Call };
    // The settings rows, top to bottom.
    enum class Row {
        Mouse, Touch, PadLook, AimSensitivity, InvertY, AimToggle, SpaceFires, AimAssist, TouchControls, ButtonSize, TouchLayout, Vibration,
        Volume, RadioVolume, Footsteps, Sound, Graphics, News, FieldOfView, FrameRate, Display, ShowFps, ShowPosition,
        Count
    };
    static constexpr int row_count = static_cast<int>(Row::Count);
    // The settings page is two columns: controls on the left, sound and the screen on the right.
    static constexpr int settings_per_column = (row_count + 1) / 2;

    [[nodiscard]] bool is_open() const { return open_; }
    void open();
    // The home screen's SETTINGS: the settings page alone; BACK (or ESC) closes it.
    void open_settings() { open(); page_ = Page::Settings; standalone_ = true; }
    // A controller's highlight on this page (-1: none).
    [[nodiscard]] int focus() const { return focus_; }
    void close() { open_ = false; capturing_ = -1; }
    [[nodiscard]] Page page() const { return page_; }
    [[nodiscard]] bool capturing() const { return capturing_ >= 0; }
    void set_status(std::string status, float seconds = 2.5F) { status_ = std::move(status); status_time_ = seconds; }
    // The LEAVE button's words ("LEAVE THE GANG", ...); empty hides it.
    void set_leave(std::string label) { leave_ = std::move(label); }
    // The CALL button's words ("CALL MY CAR": the valet brings a stored car); empty hides it. It
    // shares the row under the main buttons with LEAVE (each half of it when both show).
    void set_call(std::string label) { call_ = std::move(label); }

    // The top bar's MENU button (where AUDIO was), for touch screens and mice alike.
    static Rectangle menu_button(int width, int height);
    bool tapped_menu_button(int width, int height, bool focused);
    // While open: clicks and taps on its buttons, ESC goes back a page (or resumes), and on the
    // CONTROLS page the next key or mouse button after a click on a slot is bound to it.
    Result update(GameSettings& settings, int width, int height, bool focused, float dt, bool can_quit_game);
    void draw(const GameSettings& settings, int width, int height, const Font* font, bool can_quit_game) const;

    // Layout (screen space), shared by drawing, hit testing and tests.
    static Rectangle panel(int width, int height, Page page);
    static Rectangle main_button(int index, int width, int height);   // 0 resume .. 4 restart .. 6 quit game, then leave
    // The row under them: LEAVE (which 0) and CALL (which 1); `both`: each takes half of it.
    static Rectangle extra_button(int which, bool both, int width, int height, bool can_quit_game);
    static Rectangle row_button(Row row, int side, int width, int height); // side 0 "-", 1 "+" (or the toggle as 1)
    static Rectangle slot(int action, int slot, int width, int height);
    static Rectangle footer_button(int index, Page page, int width, int height); // 0 back, 1 reset

private:
    std::vector<Vector2> clicks(bool focused);
    bool open_{false}, warm_{true}, standalone_{false};
    int focus_{-1};
    // A controller: the D-pad / stick moves the highlight over this page's buttons, A presses it,
    // and on a setting left and right press its - and +. Adds the presses to `out`.
    void pad_clicks(std::vector<Vector2>& out, int width, int height, bool can_quit_game);
    // The extra row's button under a controller's highlight (focus past the main buttons: LEAVE, then CALL).
    [[nodiscard]] Rectangle focused_extra(int width, int height, bool can_quit_game) const {
        const bool both = !leave_.empty() && !call_.empty();
        const int past = focus_ - (can_quit_game ? 7 : 6);
        return extra_button(leave_.empty() || past > 0 ? 1 : 0, both, width, height, can_quit_game);
    }
    Page page_{Page::Main};
    int capturing_{-1}, capture_slot_{0}, capture_wait_{0};
    std::string status_;
    float status_time_{0};
    float restart_armed_{0};   // RESTART was tapped once; a second tap within this time restarts
    float leave_armed_{0};     // the same for LEAVE
    std::string leave_, call_;
    std::unordered_set<int> previous_;
};

} // namespace outland::game
