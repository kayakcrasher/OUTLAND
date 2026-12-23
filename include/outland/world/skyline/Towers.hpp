#pragma once
#include <string>
#include <string_view>

namespace outland::world::skyline {
// The blue glass office tower is drawn, and collided with, as the Verdan one. Its old path stays in
// maps, saves and the Creator: the offices' population and the rooftop flags go by it.
inline const std::string* model(std::string_view path) {
    static const std::string tower = "assets/skyline/glass_blue_tower.glb";
    return path == "assets/verda/city/towers/glass_blue_tower.glb" ? &tower : nullptr;
}
}
