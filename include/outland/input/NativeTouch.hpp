#pragma once
#include <raylib.h>

// Every finger on the screen, wherever the game runs. raylib reports real touch points on phones
// and in browsers, but its Windows desktop backend has none: a touch screen PC's finger arrives as
// a mouse click, one at a time, so the on-screen stick, look and fire can't be used together.
// On Windows the game window is registered for touch (WM_TOUCH) and every contact is tracked here;
// elsewhere these are raylib's own GetTouchPointCount / GetTouchPointId / GetTouchPosition.
namespace outland::input {
void install_native_touch();   // after InitWindow; a no-op off Windows (or with no touch screen)
[[nodiscard]] bool native_touch_screen();   // Windows: the machine has a touch screen
[[nodiscard]] int touch_count();
[[nodiscard]] int touch_id(int index);
[[nodiscard]] Vector2 touch_position(int index);
} // namespace outland::input
