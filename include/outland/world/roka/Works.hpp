#pragma once
#include "outland/world/VerdaRegion.hpp"
#include <span>
#include <string_view>

// Roka's industrial landmarks (assets/roka, tools/roka_models.py), added to the shipped map when it
// loads: the ironworks west of the grid, the goods yards east of it, and the workers' square.
namespace outland::world::roka {
inline constexpr float centre_x = -1750, centre_z = 450;

// One placed model. x, z from Roka's centre; `up` from the level pad; size is the GLB's own bounds
// (the unit test holds them to it).
struct Piece {
    std::string_view model;
    float x, z, up, yaw;
    Vector3 size;
};
std::span<const Piece> pieces();

// The three working buildings. The marker stands just inside the door and faces out of it.
struct Workplace {
    std::string_view id, title, note;   // the title and note go on the sign over the door
    float x, z, up, yaw;
};
std::span<const Workplace> workplaces();

// Where the air shows it: chimney mouths and the furnace's glow, from Roka's centre and pad.
struct Vent {
    float x, up, z, width;
};
std::span<const Vent> chimneys();
std::span<const Vent> glows();

// The gate's board over the works road.
inline constexpr float gate_x = -130.5F, gate_board = 6.25F;

float pad();   // the height of Roka's level ground

// Adds everything once. False, changing nothing, when this is not the shipped Roka, when the pieces
// are already there (a map saved from the builder), or when an edit stands where one would go.
bool install(VerdaRegion& region);
bool installed(const VerdaRegion& region);
}
