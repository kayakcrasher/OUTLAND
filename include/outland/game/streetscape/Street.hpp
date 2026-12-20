#pragma once
#include <raylib.h>
#include <cmath>
#include <algorithm>
#include <string_view>
namespace outland::game::streetscape {
enum class District { None, West, East, North };
inline District district(std::string_view path,Vector3 at) {
    if(std::abs(at.x)>550 || std::abs(at.z)>450) return District::None;
    if(path.starts_with("assets/verda/city/main_street/main_street_"))
        return at.x<0 ? District::West : District::East;
    if(path.starts_with("assets/verda/city/north/walkup_")) return District::North;
    return District::None;
}
// Only the surveyed flat west-side pavement, between trees and lamp bases.
inline bool seating(std::string_view path, Vector3 at, float yaw) {
    if (district(path,at)!=District::West || std::abs(at.y-.15F)>.05F) return false;
    if (std::abs(at.z+21.2F)<.06F && std::abs(yaw-180)<.1F)
        return std::abs(at.x+105)<.06F || std::abs(at.x+117)<.06F || std::abs(at.x+132)<.06F;
    return std::abs(yaw)<.1F && std::abs(at.z-21.2F)<.06F &&
        (std::abs(at.x+153)<.06F || std::abs(at.x+141)<.06F);
}
inline constexpr float bench_x=3.35F;
inline constexpr float bench_z=-12.18F;
inline bool touches_seat(float x,float z,float radius) {
    const float dx=std::max(0.F,std::abs(x-bench_x)-1.48F);
    const float dz=std::max(0.F,std::abs(z-bench_z)-.32F);
    return dx*dx+dz*dz<radius*radius;
}
void decorate(std::string_view path,Vector3 at,float yaw,float height,Vector3 camera);
}
