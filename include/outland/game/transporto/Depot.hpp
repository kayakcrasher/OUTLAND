#pragma once
#include "outland/world/MotorTrade.hpp"
#include <cmath>
#include <string_view>

namespace outland::game::transporto {
inline constexpr char building[] = "assets/transporto/depoto.glb";

// The world marker and motor-trade logic still identify the original depot.
// The two 68 m slabs are shared elsewhere, so select them by location.
inline const char* display(std::string_view model, Vector3 centre) {
    if (model == world::motor::depot_model) return building;
    if (model != "assets/verda/city/ground/parking_lot_68.glb" ||
        std::abs(centre.z + 126) > .05F) return nullptr;
    if (std::abs(centre.x + 524) < .05F) return "assets/transporto/dungado.glb";
    if (std::abs(centre.x + 592) < .05F) return "assets/transporto/floto.glb";
    return nullptr;
}
}
