#pragma once
// A cab's interior (BUG-013): the vehicle bodies are shells with two dark seat blocks inside, so a
// dashboard, a steering wheel, shaped front seats, door cards, a centre console and carpet are fitted
// into each cab from its own measurements. Codex's bodies are untouched: the kit is drawn inside them.
//
// Everything here is plain CPU work (no window, no GPU): the walls are found by casting rays at the
// body's collision mesh from the driver's seat, and the parts come out as coloured boxes in the
// vehicle's frame (metres, +z forward, the frame `VehicleDefinition::seat` and `Cabin` use).
// VehicleRenderer turns one vehicle type's boxes into one mesh, so a car costs one draw call.
#include "outland/game/vehicles/Cabin.hpp"
#include "outland/game/vehicles/VehicleRegistry.hpp"
#include <raylib.h>
#include <functional>
#include <vector>

namespace outland::game::vehicles::interior {

// How far from `origin` along the unit `direction` the body's inside wall is (metres), or a
// negative number when the ray finds nothing within reach.
using Probe = std::function<float(Vector3 origin, Vector3 direction)>;

// What the parts are fitted to (vehicle frame, metres).
struct Fit {
    float cushion{};       // top of the seat cushions
    float half_width{};    // the doors' inner faces, either side of the middle
    float dash_front{};    // where the dashboard meets the windscreen and bulkhead (z)
    float dash_back{};     // the dashboard's face towards the driver (z)
    float dash_top{};
    bool passenger{};      // a second front seat across from the driver
    bool doors{};          // the cab has sides to line (a side-by-side is open)
};

// One box of the kit: a unit cube taken by `transform` to its place, in its colour.
struct Part {
    Matrix transform;
    Color colour;
};

// Which vehicles get one: cars, vans, lorries and the bus; not boats or two-wheelers.
[[nodiscard]] bool fitted(const VehicleDefinition& type);

// The cab's measurements, from rays at its body (`probe` in the vehicle frame).
[[nodiscard]] Fit measure(const VehicleDefinition& type, const Cabin& cab, const Probe& probe);

// The kit's boxes for a cab so measured.
[[nodiscard]] std::vector<Part> parts(const VehicleDefinition& type, const Cabin& cab, const Fit& fit);

// A probe on the body's collision mesh, as VehicleRenderer draws it (scaled to the type's length,
// raised by its body_offset). An empty probe when the body has no collision mesh.
[[nodiscard]] Probe body_probe(const VehicleDefinition& type);

}  // namespace outland::game::vehicles::interior
