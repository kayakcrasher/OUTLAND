#pragma once
// Boats (docs/boats.md): how a hull moves on the sea. The rules only - no drawing, no world
// queries: the caller says what the water is like under a point (a Probe) and gets back where the
// boat is, how it sits on the swell and what it hit.
//
// A boat floats at the sea's surface and rides the swell (heave, pitch and roll from the waves
// under its bow, stern and sides; a long hull bobs less). Throttle pushes it, the water drags
// it back (it carries its way when the throttle comes off), the rudder only bites with water
// running past it (oars and an outboard turn a little standing still), and it skids through a
// turn. Water shallower than its draft grinds it to a stop (it can back off again); land or a
// quay wall above the water stops it dead.
#include <functional>
#include <raylib.h>

namespace outland::game::boats {

struct Hull {
    float length{4}, beam{1.6F};
    float draft{.4F};        // how deep the hull goes under the surface (m)
    float thrust{1.5F};      // m/s^2 at full throttle from rest
    float reverse{.8F};      // m/s^2 astern
    float top_speed{5};      // m/s at full throttle on flat water
    float turn{30};          // degrees a second, full rudder at speed
    float steerage{.3F};     // how much of `turn` it has standing still (oars, an outboard)
    float squat{3};          // degrees the bow lifts at top speed
};

// What is under a point: the depth of water there (sea level to the bottom: < 0 is land above
// the water) and whether something solid stands in the water there (a quay wall, a jetty's piles,
// another boat).
struct Water {
    float depth{100};
    bool solid{false};
};
using Probe = std::function<Water(float x, float z)>;

// The swell's height at (x, z) at `time` seconds (metres about sea level): a few long waves
// from the south-west, about half a metre from trough to crest.
float swell(float x, float z, float time);

struct Boat {
    Vector3 position{};      // x, z on the water; y the waterline (sea level plus heave)
    float yaw{0};            // degrees, the bow toward (sin yaw, cos yaw)
    float speed{0};          // m/s along the bow (+ ahead, - astern)
    float slip{0};           // m/s sideways (the skid through a turn)
    float turn_rate{0};      // degrees a second
    float heave{0}, pitch{0}, roll{0};   // metres, degrees (bow up +), degrees (to starboard +)
    float grinding{0};       // 0..1: how hard the hull is on the bottom
    float wake{0};           // 0..1: how much wake it leaves (the speed)
};

enum class Hit { None, Grounded, Struck };
struct Step {
    Hit hit{Hit::None};
    float impact{0};         // m/s it hit at
};

// One step. `sea` is sea level, `time` the clock for the swell.
Step step(Boat& boat, const Hull& hull, float throttle, float steer, float dt, float sea, float time, const Probe& probe, bool sea_anchor = false);

// The points round a hull the probe is asked about (bow, stern, either side, the middle).
Vector3 hull_point(const Boat& boat, float along, float across);

}  // namespace outland::game::boats
