#pragma once
#include "outland/world/NorthQuarter.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace outland::game::levita_coach {
namespace north = world::north;
inline const std::string full_path = "assets/levita/coach.glb";
inline const std::string doors_path = "assets/levita/doors.glb";
inline const std::string far_path = "assets/levita/distant.glb";
inline const std::string legacy_path = "assets/verda/city/north/l_car.glb";
inline constexpr float near_range = 110.F; // also the onboard crowd cutoff
inline constexpr float duration = .85F;
inline constexpr float leaf_width = .74F;
inline constexpr float door_center = 3.75F;
inline constexpr float sill_x = 1.40F;
// Station edge: 3.9 m from centre, coach centre: 1.8 m. Meet the raised yellow strip.
inline constexpr float platform_x = 3.9F - north::l_tracks[1];
inline constexpr float platform_y = north::l_platform - north::l_deck - north::l_rail;
inline float plate_tip(float slide) {
    return sill_x + (platform_x + .035F - sill_x) * std::min(1.F, slide * 1.8F);
}

// north::car faces along increasing s, even for counterclockwise services.
// Put the cabs on the two outer ends and mirror the platform side accordingly.
inline float cab_yaw(float yaw, int which) { return yaw + (which == 0 ? 180.F : 0.F); }
inline int platform_side(int track, int which) {
    return (track == 0 ? 1 : -1) * (which == 0 ? -1 : 1);
}
inline Vector3 local(Vector3 p, float yaw, float x, float y, float z) {
    const float a = yaw * DEG2RAD;
    return {p.x + x*std::cos(a) + z*std::sin(a), p.y + y, p.z - x*std::sin(a) + z*std::cos(a)};
}

// Time within the existing stop. Nothing is advanced here, even on a slow frame.
inline float opening(int k, double now) {
    const auto t = north::train(k,now);
    if (!t.standing) return 0;
    const auto standing = [&](double at) { return north::train(k,at).standing; };
    const int edge = !standing(now-duration) ? -1 : !standing(now+duration) ? 1 : 0;
    if (!edge) return 1;
    float lo=0, hi=1;
    for (int i=0;i<10;++i) {
        const float mid = (lo+hi)*.5F;
        if (standing(now+edge*mid*duration)) lo=mid;
        else hi=mid;
    }
    return lo*lo*(3-2*lo);
}

inline float leaf_z(int half, float open) {
    return half * leaf_width * (.5F+open);
}
}
