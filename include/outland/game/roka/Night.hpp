#pragma once
#include "outland/world/sky/DayNight.hpp"
#include <raylib.h>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace outland::engine { class ViewFrustum; }
namespace outland::world { class VerdaRegion; }

// Light on Roka's bigger buildings after dark. Once the night has darkened the scene, each big
// building near the eye is drawn once more, additively, by a shader that works out every lamp's
// light pixel by pixel: how near it is, which way the wall faces, what the wall is made of. Street
// lamps wash the fronts they stand by, the works have wall lamps, floodlights and fires, shops and
// offices are lit inside and show through their openings, and the flats' windows go on and off with
// the hour.
namespace outland::game::roka {
inline constexpr int lamps_each = 8;           // most lamps on one building in one frame
inline constexpr float lit_range = 170;        // lamps on walls
inline constexpr float window_range = 320;     // the flats' windows, as far as the flats are drawn

// When a lamp burns: dusk to dawn; while the shops are open; while whoever lives there is up;
// or always (a fire, seen by day too).
enum class Hours : unsigned char { Night, Shop, Home, Fire };

struct Lamp {
    Vector3 at{};
    Vector3 aim{};            // unit; zero for a bare bulb
    float range{10}, cone{0}; // cone: the cosine of a spot's half angle
    Vector3 colour{};         // how bright, 1 = a white wall at a metre or two shown white
    Hours hours{Hours::Night};
    int indoors{-1};          // the building it is in (it lights nothing else), or -1
    bool street{false};       // a street lamp: its pool on the ground is drawn already
    float seed{0};            // 0 .. 1, whose lamp it is
};
struct Lit {
    std::string model;
    Vector3 at{};
    float yaw{0};
    Vector3 size{};
    bool flats{false}, ground{false};
    float seed{0};
};
struct NightPlan {
    std::vector<Lit> buildings;
    std::vector<Lamp> lamps;
};
// Which of the city's models are big enough, and every lamp on, in and by them.
NightPlan plan_night(const world::VerdaRegion& region);

// The share of homes with a light on at this hour.
float homes_lit(float hour);
// How bright a lamp is now: 0 .. 1.
float burning(const Lamp& lamp, const world::sky::SkyState& sky, float time);
// The lamps that matter most to a building seen from `eye`, brightest there first; returns how many.
int choose_lamps(const NightPlan& plan, int building, Vector3 eye, const world::sky::SkyState& sky, float time, std::span<int, lamps_each> chosen);

class NightLights {
public:
    NightLights() = default;
    ~NightLights();
    NightLights(const NightLights&) = delete;
    NightLights& operator=(const NightLights&) = delete;
    void rebuild(const world::VerdaRegion& region) { plan_ = plan_night(region); }
    const NightPlan& plan() const { return plan_; }
    using Models = std::function<Model*(const std::string&)>;
    // The lamps' housings (inside the world pass) and, after the darkening, the light.
    void draw_fittings(Vector3 camera) const;
    void draw(Vector3 camera, const engine::ViewFrustum& view, const world::sky::SkyState& sky, float time, bool fast, const Models& models);
private:
    bool ready();
    NightPlan plan_;
    Shader shader_{};
    bool tried_{false};
    int lamp_at_{-1}, lamp_colour_{-1}, lamp_aim_{-1}, offset_{-1}, windows_{-1};
};
}
