#pragma once
#include <raylib.h>
#include <vector>

// What is behind the main menu: a drone drifting over the live island, one place after another, for
// as long as the menu is open (docs/title.md). Only the camera, the hour and the cuts are here.
namespace outland::game::title {

class Flight {
public:
    struct Shot { Vector3 eye_from, eye_to, look_from, look_to; float seconds, hour; bool sea; };
    static const std::vector<Shot>& shots();
    static constexpr float fade = 1.1F, fov = 50, patience = 8;

    // One frame. `ready`: the land and the models round the camera are there.
    void advance(float dt, bool ready);
    [[nodiscard]] float cover() const;      // 0..1: how dark, at a cut or while a place loads
    [[nodiscard]] bool waiting() const { return waiting_; }
    [[nodiscard]] const Shot& shot() const { return shots()[static_cast<std::size_t>(shot_)]; }
    [[nodiscard]] int index() const { return shot_; }
    [[nodiscard]] float time() const { return time_; }
    void aim(Camera3D& camera) const;
    void rewind() { waiting_ = true; time_ = waited_ = 0; }     // back from a game: the place loads again
    void seek(int shot, float seconds);

private:
    int shot_{0};
    float time_{0}, waited_{0};
    bool waiting_{true};
};

}
