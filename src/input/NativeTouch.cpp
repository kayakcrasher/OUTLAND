#include "outland/input/NativeTouch.hpp"
#if defined(_WIN32)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601   // Windows 7: WM_TOUCH
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOGDI
#define NOGDI
#endif
// (raylib and windows.h both name CloseWindow, ShowCursor, DrawText...: only Win32 here, no raylib calls by those names.)
#define CloseWindow Win32CloseWindow
#define ShowCursor Win32ShowCursor
#define Rectangle Win32Rectangle
#define DrawText Win32DrawText
#define DrawTextEx Win32DrawTextEx
#define LoadImage Win32LoadImage
#define PlaySound Win32PlaySound
#include <windows.h>
#undef CloseWindow
#undef ShowCursor
#undef Rectangle
#undef DrawText
#undef DrawTextEx
#undef LoadImage
#undef PlaySound
#include <array>

namespace outland::input {
namespace {
struct Contact { DWORD id; float x, y; };
constexpr int most = 10;
std::array<Contact, most> contacts{};
int contact_count = 0;
bool installed = false;
HWND window = nullptr;
WNDPROC previous = nullptr;

void put(DWORD id, float x, float y) {
    for (int i = 0; i < contact_count; ++i) if (contacts[static_cast<std::size_t>(i)].id == id) { contacts[static_cast<std::size_t>(i)].x = x; contacts[static_cast<std::size_t>(i)].y = y; return; }
    if (contact_count < most) contacts[static_cast<std::size_t>(contact_count++)] = {id, x, y};
}
void lift(DWORD id) {
    for (int i = 0; i < contact_count; ++i)
        if (contacts[static_cast<std::size_t>(i)].id == id) { contacts[static_cast<std::size_t>(i)] = contacts[static_cast<std::size_t>(--contact_count)]; return; }
}

LRESULT CALLBACK touch_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_TOUCH) {
        const UINT n = LOWORD(wparam);
        std::array<TOUCHINPUT, 16> inputs{};
        const UINT read = n < inputs.size() ? n : static_cast<UINT>(inputs.size());
        if (GetTouchInputInfo(reinterpret_cast<HTOUCHINPUT>(lparam), read, inputs.data(), sizeof(TOUCHINPUT))) {
            // Screen pixels (in hundredths) to the window's client area, then to raylib's screen
            // units (they differ when Windows scales the display).
            RECT client{};
            GetClientRect(hwnd, &client);
            const float sx = client.right > 0 ? static_cast<float>(GetScreenWidth()) / static_cast<float>(client.right) : 1.0F;
            const float sy = client.bottom > 0 ? static_cast<float>(GetScreenHeight()) / static_cast<float>(client.bottom) : 1.0F;
            for (UINT i = 0; i < read; ++i) {
                const auto& t = inputs[i];
                POINT p{t.x / 100, t.y / 100};
                ScreenToClient(hwnd, &p);
                if (t.dwFlags & TOUCHEVENTF_UP) lift(t.dwID);
                else put(t.dwID, static_cast<float>(p.x) * sx, static_cast<float>(p.y) * sy);
            }
            CloseTouchInputHandle(reinterpret_cast<HTOUCHINPUT>(lparam));
            return 0;
        }
    }
    // Focus lost mid-touch: no finger is left down for good.
    if (message == WM_KILLFOCUS) contact_count = 0;
    return CallWindowProcW(previous, hwnd, message, wparam, lparam);
}
} // namespace

void install_native_touch() {
    if (installed) return;
    if (GetSystemMetrics(SM_MAXIMUMTOUCHES) <= 0) return;   // no touch screen: the mouse as ever
    window = static_cast<HWND>(GetWindowHandle());
    if (!window || !RegisterTouchWindow(window, 0)) return;
    previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&touch_proc)));
    installed = previous != nullptr;
}
bool native_touch_screen() { return GetSystemMetrics(SM_MAXIMUMTOUCHES) > 0; }
int touch_count() { return installed ? contact_count : GetTouchPointCount(); }
int touch_id(int index) {
    if (!installed) return GetTouchPointId(index);
    return index >= 0 && index < contact_count ? static_cast<int>(contacts[static_cast<std::size_t>(index)].id & 0x7fffffff) : -1;
}
Vector2 touch_position(int index) {
    if (!installed) return GetTouchPosition(index);
    return index >= 0 && index < contact_count ? Vector2{contacts[static_cast<std::size_t>(index)].x, contacts[static_cast<std::size_t>(index)].y} : Vector2{};
}
} // namespace outland::input
#else
namespace outland::input {
void install_native_touch() {}
bool native_touch_screen() { return false; }
int touch_count() { return GetTouchPointCount(); }
int touch_id(int index) { return GetTouchPointId(index); }
Vector2 touch_position(int index) { return GetTouchPosition(index); }
} // namespace outland::input
#endif
