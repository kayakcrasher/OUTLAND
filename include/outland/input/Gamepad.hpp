#pragma once
#include <raylib.h>

// A game controller (Xbox, PlayStation or any pad SDL/GLFW knows), as in other PC shooters:
//
//   left stick   move (at the wheel: steer)          right stick  look
//   LT           aim down sights (at the wheel: brake / reverse)
//   RT           fire (at the wheel: gas)
//   A            jump (at the wheel: handbrake)       B   crouch (hold)
//   X            reload                               Y   use / get in / get out
//   LB           heal                                 RB  grenade (at the wheel with a gun: fire)
//   L3           sprint (click; held until you stop)  R3  first / third person (the cab view)
//   D-pad up     next weapon (at the wheel: police lights)
//   D-pad down   bag (at the wheel: next radio station; D-pad right opens the bag there)
//   D-pad left   change sight (at the wheel: drop / hitch the trailer)
//   D-pad right  fire mode (a gang member: spray the tag; an officer: call backup)
//   VIEW/BACK    map                                  MENU/START  pause; in menus, back
//
// The first pad connected (0) plays. Nothing here touches raylib's state: the shaping functions
// are pure, so they are tested without a pad.
namespace outland::input::gamepad {

inline constexpr int pad = 0;
inline constexpr float stick_dead = .18F;     // a resting stick drifts this far
inline constexpr float trigger_on = .6F;      // a trigger counts as pulled past this (and only once seen at rest)
inline constexpr float look_rate = 3.4F;      // radians a second, the right stick held over, at sensitivity 1.0

// A stick's (x, y) with a round dead zone, rescaled so the edge of the zone is 0 and the rim 1.
Vector2 shape_stick(Vector2 raw, float dead = stick_dead);
// The right stick's turn this frame (radians): a curve (fine near the middle, fast at the rim)
// times the rate, the sensitivity and the frame's time.
Vector2 look_turn(Vector2 raw, float sensitivity, float dt);
// A trigger's pull 0..1 from raylib's -1 (rest) .. +1 (full) axis.
float trigger(float axis);

// Live state (raylib): is a pad there, and its buttons and axes.
bool available();
bool down(GamepadButton button);
bool pressed(GamepadButton button);
Vector2 left_stick();
Vector2 right_stick();
float left_trigger();
float right_trigger();
// The pad's "back out" press this frame (MENU/START, or B in a menu): menus treat it as ESC.
bool menu_pressed();
bool back_pressed();

// Menus: the D-pad, or a flick of the left stick, moves a highlight (-1 up / left, +1 down /
// right, 0 none this frame); A chooses what it is on. Call each at most once a frame.
int menu_vertical();
int menu_horizontal();
bool menu_accept();
// One step of a flicked stick axis: fires once as it crosses out of the middle, again only
// after it comes back (`armed` carries that between frames).
int flick(float axis, bool& armed);
// Moves a menu highlight `focus` (-1: none yet) by `step` over `count` items, wrapping round.
int move_focus(int focus, int step, int count);

} // namespace outland::input::gamepad
