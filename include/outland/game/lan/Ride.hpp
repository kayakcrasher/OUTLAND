#pragma once
#include "outland/game/vehicles/VehicleRegistry.hpp"
#include <array>
#include <cstdint>
#include <raylib.h>

// Riding in a friend's car over LAN (docs/lan-play.md, OUTLAND_LAN_RIDE): the seats each vehicle has
// beside its driver's, and who gets which.
namespace outland::game::lan {

struct Seat {
    Vector3 at{};        // the hips, in the vehicle's frame (metres, +x its left, +z forward), as VehicleDefinition::seat
    bool open{false};    // out in the open (a pickup's bed, a boat, a pillion): no roof to fit under
};
struct Seats {
    std::array<Seat, 6> at{};
    int count{0};
};
// Beside the driver first, then behind.
[[nodiscard]] Seats passenger_seats(const vehicles::VehicleDefinition& type);

// The first of `count` seats not in `taken` (a bit each), or -1: full.
[[nodiscard]] int free_seat(int count, std::uint32_t taken);
// Two people took the same seat in the same moment: the lower slot keeps it. `senior`: the seats of
// those with a lower slot than ours, `taken` everyone's but ours. Our seat now, or -1: no room.
[[nodiscard]] int keep_seat(int mine, int count, std::uint32_t senior, std::uint32_t taken);

// Metres from `feet` to a vehicle's body (its box seen from above), standing at `at` facing `yaw` degrees.
[[nodiscard]] float gap(const vehicles::VehicleDefinition& type, float scale, Vector3 at, float yaw, Vector3 feet);

// A round through the glass at `hit`: whose seat is nearest to it (-1: the driver's; else one of `taken`).
[[nodiscard]] int struck_seat(const vehicles::VehicleDefinition& type, float scale, Vector3 at, float yaw, Vector3 hit, std::uint32_t taken);

}
