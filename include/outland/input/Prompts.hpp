#pragma once
#include <string>
#include <string_view>

// "USE" in on-screen prompts means the interact button: it should name the button the player
// presses. The renderer sets the label every frame (the bound key on keyboard, "[E]"; the
// gamepad's "[Y]"; on a touch screen the on-screen button, which reads USE) and every line of HUD
// text it draws or measures goes through with_keys(), so no prompt needs to know the device.
namespace outland::input::prompts {

// What "USE" becomes this frame: "[E]", "[Y]", or "USE" (unchanged, for touch).
void set_use_label(std::string label);
const std::string& use_label();

// The text with the interact button named: "E / USE" and a standalone "USE" become the label,
// and a leading "E - " (prompts written for the keyboard's default key) does too. Words that
// only contain USE ("USED", "BUSES") are left alone.
std::string with_keys(std::string_view text, std::string_view label);
// The same with this frame's label; returns `text` itself when there is nothing to change
// (the result is valid until the next call).
const char* with_keys(const char* text);

} // namespace outland::input::prompts
