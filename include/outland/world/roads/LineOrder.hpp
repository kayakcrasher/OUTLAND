#pragma once
#include <raylib.h>
#include <cmath>

// The order Linio 1 calls at its stops (game::transit::BusLine), shared with the map kit, which puts
// each shelter on the kerb the bus pulls into: the capital's stop first, then the rest clockwise
// from the north by bearing. Bearings a little west of north count as just before north, so Espera
// (its stop on either side of the north road) comes straight before Espera Strando, the beach town
// below it, and the line runs Verda, Espera, Espera Strando and on round the island.
namespace outland::world::roads {

inline float line_order(Vector3 p) {
    if (std::hypot(p.x, p.z) < 600) return -10;   // the capital
    float bearing = std::fmod(std::atan2(p.x, -p.z) + 2 * PI, 2 * PI);
    if (bearing > 2 * PI - .15F) bearing -= 2 * PI;
    return bearing;
}

}
