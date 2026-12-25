#pragma once
#include <vector>
#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include "outland/assets/ModelCache.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
namespace outland::game::vehicles {
class VehicleRenderer {
  public:
    void draw(const VehicleSystem &system, const world::VerdaRegion &region, Vector3 camera);
    void camera(Camera3D &camera, const VehicleSystem &system, const world::VerdaRegion &region,
                float dt, float orbit, float pitch, const combat::CombatWorld &collision,
                std::string_view follow = {});   // `follow`: a car the player rides in (not drives)
    void reset_camera() { following_ = false; }
    // A trailer hitched behind the followed vehicle reaches this far behind its centre (metres; 0:
    // none): the camera rides higher and further back, over the trailer, so the road ahead shows.
    void set_trailer(float reach) { trailer_ = reach > 0 ? reach : 0; }
    // The cab view: from the driver's seat, looking down the road (the look controls still turn
    // the head). Only while driving; a ride as a passenger keeps the chase camera.
    void set_cab(bool on) { cab_ = on; following_ = false; }
    [[nodiscard]] bool cab() const { return cab_; }
    // The player's field of view (SETTINGS, degrees): the chase camera starts there and widens
    // with speed; the cab view sees a little wider still.
    void set_field_of_view(float degrees) { fov_ = degrees; }

  private:
    assets::ModelCache models_{128};
    // Repainted bodies (game::autos paints): one cache per paint, each body recoloured once.
    std::array<std::unique_ptr<assets::ModelCache>, 32> painted_{};   // one per paint (game::autos::paints)
  public:
    // A body's shape for its livery (game::autos::liveries), found once per body by casting rays
    // at the model: the height of its top along five lines nose to tail, and how far out its
    // sides are at waist height, slice by slice (model metres; NaN where a ray finds no surface
    // facing it), and its factory colour (what a livery is inked against when unpainted).
    struct Profile {
        static constexpr int slices = 36;
        static constexpr std::array<float, 5> columns{-.15F, -.08F, 0, .08F, .15F};   // shares of the width
        std::array<float, slices> z{};
        std::array<std::array<float, slices>, 5> top{};
        std::array<float, slices> side{};     // +x of the right side at `waist`
        float waist{0}, height{0}, width{0}, cx{0};
        Color factory{200, 200, 200, 255};
    };
    [[nodiscard]] static Profile profile(const Model &body);
  private:
    std::unordered_map<std::string, Profile> profiles_;
    // Each vehicle type's cab interior (game::vehicles::interior, BUG-013): one mesh, built once.
    struct Interiors {
        std::unordered_map<std::string, Model> models;
        ~Interiors();
    } interiors_;
    const Model* interior(const VehicleDefinition& type);
    // A boat's wake: the foam she leaves astern (where her stern was, when, how fast she went).
    struct Foam { Vector3 at; float yaw, born, strength, beam; };
    std::unordered_map<std::string, std::vector<Foam>> wakes_;
    void draw_wakes(const VehicleSystem &system, const world::VerdaRegion &region, Vector3 camera);
    bool following_{false}, cab_{false};
    float trailer_{0}, fov_{70};
    Vector3 follow_position_{}, follow_target_{};
};
} // namespace outland::game::vehicles
