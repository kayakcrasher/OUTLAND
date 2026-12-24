#pragma once
#include "outland/game/economy/Penthouse.hpp"
#include <unordered_set>

namespace outland::game::stela {
inline constexpr char detail[] = "assets/stela-distance/stela_turo.glb";
inline constexpr char distant[] = "assets/stela-distance/stela_far.glb";
constexpr bool use_distant(bool eligible, float horizontal_sq) {
    return eligible && horizontal_sq > 180.F * 180.F;
}
inline constexpr int floors = 17;
constexpr Vector3 landing(int floor) {
    return {.15F, .25F + floor * 3.6F, -4.55F};
}
int floor_at(const economy::Penthouse& tower, Vector3 feet);

class Lift {
public:
    bool active() const { return origin_ >= 0; }
    void close() { *this = Lift{}; }
    bool open(const economy::Penthouse& tower, Vector3 feet);
    void choose(int floor);
    void input(int width, int height);
    // One arrival event under the fully closed doors. -1 on all other frames.
    int advance(float dt);
    void draw(int width, int height) const;
private:
    int origin_ = -1, destination_ = -1, focus_ = 0;
    float elapsed_ = 0, duration_ = 0;
    bool arrived_ = false, warm_ = true;
    std::unordered_set<int> touches_;
};
}
