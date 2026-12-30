#pragma once
#include "outland/input/Bindings.hpp"
#include "outland/input/TouchCustom.hpp"
#include <string>

namespace outland::game {

// Player settings, kept beside the saves (profiles/settings.cfg) and changed from the pause
// menu (SETTINGS and CONTROLS) or the map's side panel.
struct GameSettings {
    enum class Graphics : int { Auto, Fast, Sharp };
    // Touch buttons and swipe-to-look: AUTO shows them on phones and tablets, and once a touch
    // screen is used; OFF plays with keyboard and mouse.
    enum class TouchControls : int { Auto, On, Off };
    // The news line on the screen (what's going on round Verda). AUTO: what is your business
    // (your race, your load, your turf; your gang's, the badge's or the brotherhood's news once
    // you belong), and the island's goings-on only once you've played a while (news_after_hours);
    // MINE: only your business; OFF: none - it all goes round as gossip instead.
    enum class News : int { Auto, Mine, Off };
    // PC: the window, or the whole screen without a border (F11 switches too).
    enum class Display : int { Windowed, Fullscreen };
    static constexpr double news_after_hours = 3;

    float look_sensitivity{1.0F};   // touch: swipe across half the screen's height turns 90 degrees at 1.0
    float mouse_sensitivity{1.0F};  // mouse: .0008 radians per pixel at 1.0 (InputSystem)
    float aim_sensitivity{.8F};     // extra factor while aiming down sights (on top of the zoom)
    float pad_sensitivity{1.0F};    // controller: the right stick's turn rate (input::gamepad)
    bool invert_y{false};
    bool space_fires{false};        // laptops: Space shoots on foot (Left Alt jumps); at the wheel it is still the handbrake
    bool aim_toggle{false};         // mouse: a click on AIM toggles the sights instead of holding
    bool aim_assist{true};          // touch only: the look slows and drifts onto enemies
    bool vibration{true};           // phones: shots, hits, crashes, blasts
    bool footsteps{true};           // your own footsteps
    TouchControls touch_controls{TouchControls::Auto};
    float button_size{1.0F};        // touch buttons
    float volume{.8F};
    bool muted{false};
    float radio_volume{.7F};        // the car radio, on top of the volume
    int radio_station{0};           // the car radio's station (-1 off), kept for the next drive
    Graphics graphics{Graphics::Auto};
    News news{News::Auto};
    // PC: how wide the view is (degrees, up and down, on foot; the car's camera keeps its own
    // margin over it), frames a second (0: no cap; browsers and phones pace themselves),
    // windowed or fullscreen, and a frames-a-second counter in the corner.
    float field_of_view{70.0F};
    int frame_rate{60};
    Display display{Display::Windowed};
    bool show_fps{false};
    bool show_position{false};   // where you are, under the FPS counter: for bug reports (always on in Dev)
    input::TouchOverrides touch_layout;   // buttons the player moved or resized (SETTINGS > Touch layout)
    input::Bindings bindings{input::Bindings::defaults()};
    bool mouse_look{false};         // at run time: the player looks with the mouse (not saved)

    static constexpr float min_sensitivity = .2F, max_sensitivity = 3.0F;
    static constexpr float min_mouse = .1F, max_mouse = 4.0F;
    static constexpr float min_aim = .3F, max_aim = 1.5F;
    static constexpr float min_pad = .3F, max_pad = 3.0F;
    static constexpr float min_buttons = .7F, max_buttons = 1.4F;
    static constexpr float min_fov = 60.0F, max_fov = 100.0F;
    // The frame-rate choices, in the order SETTINGS steps through them (0: unlimited).
    static constexpr int frame_rates[] = {30, 60, 75, 120, 144, 165, 240, 0};
    // The next (or with `step` -1 the previous) frame rate after `rate`; an odd saved rate snaps to the list.
    static int next_frame_rate(int rate, int step);
    static std::string path_for(const std::string& map_path);
    bool load(const std::string& path);
    bool save(const std::string& path) const;
    // Everything but the volume, the radio, graphics and the display back to the defaults.
    void reset_controls();
};

} // namespace outland::game
