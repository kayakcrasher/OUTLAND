#include "outland/input/Gamepad.hpp"
#include <algorithm>
#include <cmath>

namespace outland::input::gamepad {

Vector2 shape_stick(Vector2 raw, float dead) {
    if (!std::isfinite(raw.x) || !std::isfinite(raw.y)) return {};
    const float length = std::hypot(raw.x, raw.y);
    if (length <= dead) return {};
    const float scaled = std::min(1.0F, (length - dead) / (1 - dead));
    return {raw.x / length * scaled, raw.y / length * scaled};
}

Vector2 look_turn(Vector2 raw, float sensitivity, float dt) {
    const Vector2 s = shape_stick(raw);
    const float length = std::hypot(s.x, s.y);
    if (length <= 0) return {};
    // Squared response: a light push nudges the sights, the rim swings the view round.
    const float curved = length * length;
    const float k = curved / length * look_rate * sensitivity * dt;
    return {s.x * k, s.y * k};
}

float trigger(float axis) {
    if (!std::isfinite(axis)) return 0;
    return std::clamp((axis + 1) * .5F, 0.0F, 1.0F);
}

// Some drivers report a trigger at rest as 0 (read as .5) until it is first pulled, then -1: a
// trigger counts only once it has been seen at rest, so the gas never sticks half open. A pad
// plugged in afresh starts unproven again.
namespace {
bool left_rested = false, right_rested = false;
}
bool available() {
    const bool there = IsGamepadAvailable(pad);
    if (!there) left_rested = right_rested = false;
    return there;
}
bool down(GamepadButton button) { return available() && IsGamepadButtonDown(pad, button); }
bool pressed(GamepadButton button) { return available() && IsGamepadButtonPressed(pad, button); }
Vector2 left_stick() {
    if (!available()) return {};
    return {GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X), GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_Y)};
}
Vector2 right_stick() {
    if (!available()) return {};
    return {GetGamepadAxisMovement(pad, GAMEPAD_AXIS_RIGHT_X), GetGamepadAxisMovement(pad, GAMEPAD_AXIS_RIGHT_Y)};
}
namespace {
float live_trigger(int axis, bool& rested) {
    if (!available()) { rested = false; return 0; }
    const float pull = trigger(GetGamepadAxisMovement(pad, axis));
    if (pull < .2F) rested = true;
    return rested ? pull : 0;
}
}
float left_trigger() { return live_trigger(GAMEPAD_AXIS_LEFT_TRIGGER, left_rested); }
float right_trigger() { return live_trigger(GAMEPAD_AXIS_RIGHT_TRIGGER, right_rested); }
bool menu_pressed() { return pressed(GAMEPAD_BUTTON_MIDDLE_RIGHT); }
bool back_pressed() { return pressed(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT) || menu_pressed(); }

int flick(float axis, bool& armed) {
    if (!std::isfinite(axis)) return 0;
    if (std::abs(axis) < .35F) { armed = true; return 0; }
    if (armed && std::abs(axis) > .65F) { armed = false; return axis > 0 ? 1 : -1; }
    return 0;
}
namespace {
bool vertical_armed = true, horizontal_armed = true;
}
int menu_vertical() {
    if (!available()) return 0;
    if (pressed(GAMEPAD_BUTTON_LEFT_FACE_UP)) return -1;
    if (pressed(GAMEPAD_BUTTON_LEFT_FACE_DOWN)) return 1;
    return flick(GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_Y), vertical_armed);
}
int menu_horizontal() {
    if (!available()) return 0;
    if (pressed(GAMEPAD_BUTTON_LEFT_FACE_LEFT)) return -1;
    if (pressed(GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) return 1;
    return flick(GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X), horizontal_armed);
}
bool menu_accept() { return pressed(GAMEPAD_BUTTON_RIGHT_FACE_DOWN); }
int move_focus(int focus, int step, int count) {
    if (count <= 0) return -1;
    if (focus < 0 || focus >= count) return step < 0 ? count - 1 : 0;
    return ((focus + step) % count + count) % count;
}

} // namespace outland::input::gamepad
