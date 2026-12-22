#pragma once
#include "outland/world/Ballparks.hpp"
#include <raylib.h>
#include <span>
#include <string_view>

// What makes Roka's ballpark Roka's (assets/roka/park_*, tools/roka_park_models.py), added round the
// city kit's own park when the shipped map loads: a foundry's front on the car park, standing
// terraces under a works roof along both lines, a boiler house and two chimneys at the scoreboard,
// braced steel light towers, and an ironworker at bat by the way in. The field, the grandstand, the
// seats, the gate and the bus bays are the game's (world::ballpark) and stay as they are.
namespace outland::world::roka {
// One placed model: the middle of its base in the park's own frame (world::ballpark), its turn from
// the park's, and the GLB's own size (the unit test holds them to it).
struct ParkPiece {
    std::string_view model;
    float x, z, yaw;
    Vector3 size;
};
std::span<const ParkPiece> park_pieces();

// The four light masts' heads and the two chimneys' mouths, in the park's frame.
inline constexpr Vector3 park_masts[4]{{-50, 18.2F, -50}, {50, 18.2F, -50}, {-62, 18.2F, 36}, {62, 18.2F, 36}};
inline constexpr Vector3 park_stacks[2]{{-14.6F, 24.2F, 61.6F}, {14.6F, 24.2F, 61.6F}};
// Boards for the painted words (game::culture), in the park's frame.
inline constexpr Vector3 park_name{0, 6.65F, -59.72F}, park_saying{0, 11.55F, 60.41F};

// The terraces: home on the first-base side, seven steps, standing room.
inline constexpr float terrace_t = 50, terrace_d = 14.45F, terrace_half = 17, terrace_rise = .36F, terrace_depth = .85F;
inline constexpr int terrace_steps = 7, terrace_places = 38;   // places along a step
struct Standing { Vector3 at; float yaw; };   // on the map: his feet and the way he faces
Standing terrace_place(const ballpark::Site& park, bool home, int k);

// Adds everything once, after the works (Works.hpp). False, changing nothing, without them, without
// the park, or when an edit stands where a piece would go.
bool install_park(VerdaRegion& region);
bool park_installed(const VerdaRegion& region);
// Roka's park if it has all this; team -1 if not.
ballpark::Site park(const VerdaRegion& region);
}
