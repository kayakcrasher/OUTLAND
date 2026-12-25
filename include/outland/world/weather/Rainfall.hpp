#pragma once
#include "outland/world/sky/DayNight.hpp"
#include <raylib.h>
#include <array>
#include <functional>

// The rain itself, drawn round the camera (docs/weather.md): streaks that stop at whatever is overhead or
// underfoot, and their splashes on the ground. No memory is taken once it is built.
namespace outland::world::weather {

class Rainfall {
public:
    // The highest thing at (x, z) that rain lands on: a roof, a deck, the land, the sea.
    using Top = std::function<float(float x, float z)>;
    // Once a frame. Asks `top` for at most `asks` places, and for none while it is dry.
    void update(float dt, float rain, Vector3 camera, const Top& top, int asks = 10);
    // Inside BeginMode3D, after the time of day's multiply. `few`: FAST graphics. `clear`: nothing nearer
    // than this (a cab's roof and windows are round the camera).
    void draw(const Camera3D& camera, const sky::SkyState& sky, bool few, float clear) const;
    // 0 out in it .. 1 under a roof.
    [[nodiscard]] float sheltered() const { return sheltered_; }
    // The lowest rain gets at (x, z): false where nobody has looked yet.
    [[nodiscard]] bool floor_at(float x, float z, float& floor) const;
    [[nodiscard]] int splashes() const;
    void clear();

    static constexpr int side = 16;             // places asked about, each way, `apart` metres apart
    static constexpr float apart = 2, box = 20, tall = 10;   // the rain's box round the camera
    static constexpr int most = 900, fewest = 400;
private:
    struct Place { int x{0}, z{0}; float top{0}; bool known{false}; };
    struct Splash { Vector3 at{}; float age{1}; };
    static constexpr float splash_life = .28F;
    [[nodiscard]] const Place& place(int x, int z) const { return places_[static_cast<std::size_t>((x & (side - 1)) * side + (z & (side - 1)))]; }
    std::array<Place, side * side> places_{};
    std::array<Splash, 40> splashes_{};
    float time_{0}, rain_{0}, sheltered_{0}, owed_{0};
    int next_{0};
    unsigned roll_{1};
};
}
