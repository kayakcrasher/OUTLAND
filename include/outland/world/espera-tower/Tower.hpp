#pragma once

#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <string>

namespace outland::world::espera_tower {
inline constexpr char id[] = "espera_strando_east_tower";
inline const std::string model = "assets/espera-tower/turo.glb";
inline const std::string distant = "assets/espera-tower/skyline.glb";
inline constexpr Vector3 site{182, -21.85F, -2459};
inline constexpr Vector3 size{16, 51.6F, 18};
inline constexpr float lobby = .16F, pitch = 3.6F, terrace = lobby + pitch * 11;

inline bool touches(Vector3 p, Vector3 bounds, float yaw) {
    const float c = std::abs(std::cos(yaw * DEG2RAD)), s = std::abs(std::sin(yaw * DEG2RAD));
    return std::abs(p.x-site.x) < (size.x + bounds.x*c + bounds.z*s)*.5F &&
           std::abs(p.z-site.z) < (size.z + bounds.z*c + bounds.x*s)*.5F;
}

// The sidewalk block and the hotel identify this lot even on maps which store
// their models in a different settlement. Leave edited or occupied lots alone.
inline bool install(VerdaRegion& region) {
    Settlement* owner = nullptr;
    bool hotel = false;
    for (auto& town : region.runtime_settlements()) {
        for (const auto& b : town.buildings)
            if (touches(b.position,b.size,b.rotation_y)) return false;
        for (const auto& a : town.assets) {
            if (a.id == id) return false;
            if (a.model_path.ends_with("/brick_midrise.glb") &&
                std::abs(a.position.x-160)<.1F && std::abs(a.position.z+2460)<.1F) hotel = true;
            if (!touches(a.position,a.size,a.rotation_y)) continue;
            if (a.model_path.ends_with("/sidewalk_block_68.glb") &&
                std::abs(a.position.x-160)<.1F && std::abs(a.position.z+2438)<.1F &&
                std::abs(a.position.y+a.size.y-site.y)<.02F && std::abs(a.rotation_y)<.01F)
                owner = &town;
            else return false;
        }
    }
    if (!owner || !hotel) return false;
    WorldAsset tower;
    tower.id = id;
    tower.model_path = model;
    tower.position = site;
    tower.size = size;
    owner->assets.push_back(std::move(tower));
    physics::WorldCollision::invalidate_index();
    return true;
}

inline bool use_distant(bool skyline, float horizontal_sq) {
    return skyline && horizontal_sq > 155.F*155.F;
}

// Only the lobby and the open observation floor have lift doors.
// Check the instance near the two calls, so an empty lot has no interaction.
enum class Trip { None, Up, Down };
inline Trip call(const VerdaRegion& region, Vector3 feet) {
    if (std::abs(feet.x-site.x-4.5F)>1.06F || feet.z-site.z<.15F || feet.z-site.z>1.96F)
        return Trip::None;
    const float y = feet.y-site.y;
    const Trip trip = std::abs(y-lobby)<.28F ? Trip::Up :
                      std::abs(y-terrace)<.28F ? Trip::Down : Trip::None;
    if (trip != Trip::None)
        for (const auto& town : region.settlements())
            for (const auto& a : town.assets)
                if (a.id==id && a.model_path==model && a.position.x==site.x &&
                    a.position.y==site.y && a.position.z==site.z && a.rotation_y==0)
                    return trip;
    return Trip::None;
}

inline Vector3 landing(Trip trip) {
    return {site.x+4.5F, site.y+(trip==Trip::Up ? terrace : lobby), site.z+1.F};
}
}
