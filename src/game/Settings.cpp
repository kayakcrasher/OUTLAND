#include "outland/game/Settings.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

namespace outland::game {

std::string GameSettings::path_for(const std::string& map_path) {
    return (std::filesystem::path(map_path).parent_path().parent_path() / "profiles" / "settings.cfg").string();
}

bool GameSettings::load(const std::string& path) {
    std::ifstream input(path);
    if (!input) return false;
    GameSettings read = *this;
    std::string line;
    const auto flag = [](std::istringstream& in, bool& out) { int v = 0; if (in >> v) out = v != 0; };
    while (std::getline(input, line)) {
        std::istringstream in(line);
        std::string key;
        if (!(in >> key)) continue;
        // "look_sensitivity" was the old look stick's speed; swipes and the mouse start afresh.
        if (key == "touch_sensitivity") in >> read.look_sensitivity;
        else if (key == "mouse_sensitivity") in >> read.mouse_sensitivity;
        else if (key == "aim_sensitivity") in >> read.aim_sensitivity;
        else if (key == "pad_sensitivity") in >> read.pad_sensitivity;
        else if (key == "button_size") in >> read.button_size;
        else if (key == "volume") in >> read.volume;
        else if (key == "muted") flag(in, read.muted);
        else if (key == "radio_volume") in >> read.radio_volume;
        else if (key == "radio_station") in >> read.radio_station;
        else if (key == "invert_y") flag(in, read.invert_y);
        else if (key == "aim_toggle") flag(in, read.aim_toggle);
        else if (key == "space_fires") flag(in, read.space_fires);
        else if (key == "aim_assist") flag(in, read.aim_assist);
        else if (key == "vibration") flag(in, read.vibration);
        else if (key == "footsteps") flag(in, read.footsteps);
        else if (key == "graphics") { int v = 0; in >> v; read.graphics = static_cast<Graphics>(std::clamp(v, 0, 2)); }
        else if (key == "news") { int v = 0; in >> v; read.news = static_cast<News>(std::clamp(v, 0, 2)); }
        else if (key == "field_of_view") in >> read.field_of_view;
        else if (key == "frame_rate") in >> read.frame_rate;
        else if (key == "display") { int v = 0; in >> v; read.display = static_cast<Display>(std::clamp(v, 0, 1)); }
        else if (key == "show_fps") flag(in, read.show_fps);
        else if (key == "show_position") flag(in, read.show_position);
        else if (key == "touch_controls") { int v = 0; in >> v; read.touch_controls = static_cast<TouchControls>(std::clamp(v, 0, 2)); }
        else if (key == "touch") {
            std::string name; input::TouchCustom c;
            if (in >> name >> c.x >> c.y >> c.scale && std::isfinite(c.x) && std::isfinite(c.y) && std::isfinite(c.scale))
                read.touch_layout[name] = c;
        }
        else if (key == "bind") {
            std::string name; int a = 0, b = 0;
            if (!(in >> name >> a >> b)) continue;
            for (std::size_t i = 0; i < input::action_count; ++i)
                if (name == input::Bindings::key(static_cast<input::Action>(i))) read.bindings.codes[i] = {a, b};
        }
    }
    for (float* v : {&read.look_sensitivity, &read.mouse_sensitivity, &read.aim_sensitivity, &read.button_size, &read.volume, &read.radio_volume, &read.field_of_view, &read.pad_sensitivity})
        if (!std::isfinite(*v)) return false;
    read.look_sensitivity = std::clamp(read.look_sensitivity, min_sensitivity, max_sensitivity);
    read.mouse_sensitivity = std::clamp(read.mouse_sensitivity, min_mouse, max_mouse);
    read.aim_sensitivity = std::clamp(read.aim_sensitivity, min_aim, max_aim);
    read.pad_sensitivity = std::clamp(read.pad_sensitivity, min_pad, max_pad);
    read.button_size = std::clamp(read.button_size, min_buttons, max_buttons);
    read.volume = std::clamp(read.volume, 0.0F, 1.0F);
    read.field_of_view = std::clamp(read.field_of_view, min_fov, max_fov);
    read.frame_rate = next_frame_rate(read.frame_rate, 0);
    read.radio_volume = std::clamp(read.radio_volume, 0.0F, 1.0F);
    read.radio_station = std::clamp(read.radio_station, -1, 63);   // (the radio keeps it to its stations)
    read.mouse_look = mouse_look;
    *this = read;
    return true;
}

bool GameSettings::save(const std::string& path) const {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    std::ofstream output(path, std::ios::trunc);
    output << "touch_sensitivity " << look_sensitivity << "\nmouse_sensitivity " << mouse_sensitivity
           << "\naim_sensitivity " << aim_sensitivity << "\npad_sensitivity " << pad_sensitivity << "\ninvert_y " << invert_y << "\naim_toggle " << aim_toggle << "\nspace_fires " << space_fires
           << "\naim_assist " << aim_assist << "\nvibration " << vibration << "\nfootsteps " << footsteps << "\ntouch_controls " << static_cast<int>(touch_controls)
           << "\nbutton_size " << button_size << "\nvolume " << volume << "\nmuted " << (muted ? 1 : 0)
           << "\nradio_volume " << radio_volume << "\nradio_station " << radio_station
           << "\ngraphics " << static_cast<int>(graphics) << "\nnews " << static_cast<int>(news)
           << "\nfield_of_view " << field_of_view << "\nframe_rate " << frame_rate << "\ndisplay " << static_cast<int>(display)
           << "\nshow_fps " << (show_fps ? 1 : 0) << "\nshow_position " << (show_position ? 1 : 0) << '\n';
    for (std::size_t i = 0; i < input::action_count; ++i)
        output << "bind " << input::Bindings::key(static_cast<input::Action>(i)) << ' ' << bindings.codes[i][0] << ' '
               << bindings.codes[i][1] << '\n';
    for (const auto& [name, c] : touch_layout) output << "touch " << name << ' ' << c.x << ' ' << c.y << ' ' << c.scale << '\n';
    return static_cast<bool>(output);
}

int GameSettings::next_frame_rate(int rate, int step) {
    constexpr int n = static_cast<int>(std::size(frame_rates));
    // Where `rate` sits in the list: its own place, or the nearest capped rate above it (an
    // unlimited or out-of-range rate is the last).
    int at = n - 1;
    if (rate > 0)
        for (int i = 0; i < n - 1; ++i)
            if (frame_rates[i] >= rate) { at = i; break; }
    if (rate > 0 && rate > frame_rates[n - 2]) at = n - 2;
    at = std::clamp(at + step, 0, n - 1);
    return frame_rates[at];
}

void GameSettings::reset_controls() {
    GameSettings fresh;
    fresh.volume = volume;
    fresh.muted = muted;
    fresh.radio_volume = radio_volume;
    fresh.radio_station = radio_station;
    fresh.graphics = graphics;
    fresh.news = news;
    fresh.frame_rate = frame_rate;
    fresh.display = display;
    fresh.show_fps = show_fps;
    fresh.show_position = show_position;
    fresh.mouse_look = mouse_look;
    *this = fresh;
}

} // namespace outland::game
