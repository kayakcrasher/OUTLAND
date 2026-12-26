#pragma once
#include "outland/world/night/Lights.hpp"
#include <raylib.h>
#include <array>
#include <vector>

// Light after dark (docs/day-night-lighting.md). The world is drawn once, as by day, and then darkened by one pass
// over the picture. That pass reads the depth buffer, so it knows where in the world each pixel is and leaves it as
// bright as the lamps and headlights there make it: walls, cars and people catch the light like the ground does.
namespace outland::engine::render {
class NightLight {
public:
    ~NightLight();
    // A scene target whose depth can be read (24 bits, or it isn't used). An empty one if this driver won't: then
    // use an ordinary target, and the old pools of light.
    RenderTexture2D load_target(int width, int height);
    // Can `target` be lit this way?
    [[nodiscard]] bool usable(const RenderTexture2D& target) const { return shader_.id != 0 && target.id != 0 && target.id == target_; }

    // Once the map (or its lamps) changed.
    void set_lights(const world::VerdaRegion& region, const std::vector<world::sky::LightSource>& lights);
    // Every frame: the cars with their lamps on, nearest first matters not; the player's own shines with two beams.
    void begin_cars() { cars_.clear(); own_ = -1; }
    void add_car(const world::night::CarLamps& lamps, bool own);

    // Inside BeginTextureMode(target), outside BeginMode3D: darkens and lights the picture in one go.
    void apply(const RenderTexture2D& target, const Camera3D& camera, double near, double far, const world::sky::SkyState& sky,
               const std::vector<world::sky::LightSource>& lights, float time);
    // Inside BeginMode3D, after apply: towns in the distance, and the cars' own lamps.
    void draw_far(const Camera3D& camera, const world::sky::SkyState& sky, int height);
    void draw_cars(const Camera3D& camera, const world::sky::SkyState& sky) const;

private:
    static constexpr int most_beams = 12, most_fires = 4;
    bool load_shaders();
    unsigned target_{0};
    bool tried_{false};
    Shader shader_{}, far_shader_{};
    Texture2D grid_texture_{};
    world::night::LampGrid grid_;
    Mesh far_mesh_{};
    Material far_material_{};
    std::vector<world::night::CarLamps> cars_;
    int own_{-1};
    std::array<int, 18> at_{};
    std::array<int, 3> far_at_{};
};
}
