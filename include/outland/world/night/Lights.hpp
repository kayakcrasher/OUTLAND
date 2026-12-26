#pragma once
#include "outland/world/sky/DayNight.hpp"
#include <raylib.h>
#include <array>
#include <cstdint>
#include <vector>

// The island's lights after dark, as data: which lamps light which ground, the far-off points of light a town is
// seen by, and where a car's lamps sit. Drawn by engine::render::NightLight. No window needed here.
namespace outland::world::night {
// Which street lamps reach a spot, looked up from above: a square of cells round the camera, each naming its three
// nearest lamps (as bytes, for a texture). So a pixel costs the same in a dark field and in the middle of town.
struct LampGrid {
    static constexpr int cells = 256, layers = 3;
    static constexpr float cell = 2, reach = 15.75F;   // metres; how far off (on the map) a lamp can still be named
    static constexpr float half = cells * cell * .5F;
    float x0{0}, z0{0};                                 // its north-west corner
    bool built{false};
    std::vector<std::uint8_t> bytes;                    // RGBA, `cells` wide, `cells * layers` high
    // The camera has gone far enough from the middle to build it anew.
    [[nodiscard]] bool stale(Vector3 camera) const;
    void build(const std::vector<sky::LightSource>& lights, Vector3 camera);
    // The lamp a cell names (as the shader reads it); false if it names none.
    [[nodiscard]] bool lamp(int cx, int cz, int layer, Vector3& at) const;
};
// How much a street lamp at `lamp` lights a surface at `p` facing `normal` (0..1): the shader's sum, for the tests.
float lamp_light(Vector3 lamp, Vector3 p, Vector3 normal);

// A town from far off: every street lamp and lit window at its true place.
struct FarLight {
    Vector3 at{};
    Color colour{};
    float size{.3F};      // metres across
    float from{170};      // seen from this far on (nearer, the lamp or window itself is)
    float above{-1};      // shown while the share of lit windows is above this (-1: all night)
};
std::vector<FarLight> far_lights(const VerdaRegion& region, const std::vector<sky::LightSource>& lights);
// The share of windows with a light on at an hour: most in the evening, few in the small hours.
float windows_lit(float hour);

// A car's four lamps, by its size (metres; z forward), and its beams.
struct CarShape { float length{}, width{}, height{}; bool single{false}; };   // single: a motorcycle
struct CarLamps { std::array<Vector3, 2> head{}, tail{}; Vector3 forward{}; bool braking{false}; };
CarLamps car_lamps(const CarShape& shape, Vector3 position, float yaw_degrees, float pitch_degrees, bool braking);
}
