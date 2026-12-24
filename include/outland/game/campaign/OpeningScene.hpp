#pragma once
#include "outland/characters/AnimationController.hpp"
#include "outland/characters/SkeletalGait.hpp"
#include <raylib.h>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// The scene a new game opens on: after the character screen, before the player comes round on the quay
// (docs/opening-scene.md). The game hands it the camera, hides the HUD, holds the player still and stops the
// story's clock until it is over or skipped. With no scene, a new game opens as it always has.
namespace outland::game::campaign {

// What a scene is told when it starts.
struct SceneSetting {
    std::string name;      // whom the player said they are, in full
    std::string body;      // their character (CharacterRegistry id)
    Vector3 ashore{};      // where they come round when the scene is over (the player's body stands here)
    Vector3 skipper{};     // where the towboat's skipper stands
};

// How a scene puts things of its own in the world (in draw_world).
struct ScenePuppets {
    // `gait`: the scene's own controller, advanced with Walk or Idle in update() (null: standing still).
    std::function<void(const std::string& body, Vector3 feet, float yaw_degrees, const characters::BodyPose&, const characters::AnimationController* gait)> person;
    std::function<void(const std::string& glb, Vector3 at, float yaw_degrees)> model;   // a path under assets/
};

class OpeningScene {
public:
    virtual ~OpeningScene() = default;
    virtual void start(const SceneSetting&) {}
    virtual bool update(float dt) = 0;                       // one step; false: it is over
    virtual void camera(Camera3D& camera) const = 0;         // where it is seen from (position, target, fovy)
    virtual std::optional<float> hour() const { return std::nullopt; }   // the time of day to light it by (0..24)
    virtual void draw_world(const ScenePuppets&) const {}    // in the world, inside BeginMode3D
    virtual void draw_screen(int, int, const Font&) const {} // over the picture: captions, a fade
};

// One camera move: from `eye` looking at `look`, to `eye_to` looking at `look_to`.
struct Shot {
    Vector3 eye{}, look{}, eye_to{}, look_to{};
    float seconds{5};
    std::string caption;
    float fovy{45};
};

// A scene made of shots: smooth moves, black bars, a caption for each, a fade in and out. Use it as it
// is, or derive from it and add the people and the boat in draw_world.
class ShotScene : public OpeningScene {
public:
    explicit ShotScene(std::vector<Shot> shots, std::optional<float> hour = std::nullopt) : shots_(std::move(shots)), hour_(hour) {}
    bool update(float dt) override;
    void camera(Camera3D& camera) const override;
    std::optional<float> hour() const override { return hour_; }
    void draw_screen(int width, int height, const Font& font) const override;

    [[nodiscard]] int shot() const { return shot_; }
    [[nodiscard]] float progress() const;                    // through the shot, 0..1
    [[nodiscard]] float black() const;                       // how dark the screen is, 0..1
    static constexpr float fade = 1.2F;                      // seconds, at the start and at the end

private:
    std::vector<Shot> shots_;
    std::optional<float> hour_;
    int shot_{0};
    float t_{0};
};

// The scene this build has (null: none). OUTLAND_INTRO_SCENE gives it make_intro_scene().
std::unique_ptr<OpeningScene> opening_scene();
#ifdef OUTLAND_INTRO_SCENE
std::unique_ptr<OpeningScene> make_intro_scene();
#endif
// Three plain shots of Fora Haveno, to try the works with (dev builds: OUTLAND_DEV_SCENE=1).
std::unique_ptr<OpeningScene> trial_scene(const SceneSetting& setting);

} // namespace outland::game::campaign
