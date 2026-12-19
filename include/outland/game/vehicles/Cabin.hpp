#pragma once
#include "outland/game/vehicles/VehicleRegistry.hpp"

namespace outland::game::vehicles {
// Local vertical limits in metres after body normalization. Roof is the
// underside over the front seats, excluding racks, beacons and cargo boxes.
struct Cabin { float floor, roof; };
inline Cabin cabin(const VehicleDefinition& d) {
    const auto& id = d.id;
    if (id == "truck") return {.60F, 1.90F};
    if (id == "police" || id == "highway_patrol") return {.26F, 1.23F};
    if (id == "interceptor") return {.23F, 1.13F};
    if (id == "ambulance") return {.46F, 1.71F};
    if (id == "sxs") return {.34F, 1.68F};
    if (id == "semi") return {1.68F, 3.35F};
    if (id == "green_hand_gt") return {.20F, 1.08F};
    if (id == "sedan") return {.24F, 1.28F};
    if (id == "wagon") return {.24F, 1.34F};
    if (id == "muscle") return {.20F, 1.16F};
    if (id == "van") return {.42F, 1.83F};
    if (id == "flatbed") return {.45F, 1.86F};
    if (id == "pizza") return {.24F, 1.32F};
    if (id == "bus") return {.80F, 3.12F};
    return {d.body_offset, d.height - .10F};
}
}
