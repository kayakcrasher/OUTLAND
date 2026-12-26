#pragma once
// Every country cabin on the island is the new cottage (the maintainer, 2026-12-26: "we need ALL the cabins switched out
// with this model"): the weatherboard farmhouses (cream, blue, grey) and the log cabins (light, dark) draw and collide
// as Codex's Fora Haveno cottage (tools/fora_cottage_model.py). Swapped by path where models load (ModelCache,
// MeshCollision), so the map, the towns, the lots and every house's id stay as they are. One model in place of five:
// one 512 px texture and one material in place of seven or eight each.
#include <array>
#include <string>
#include <string_view>

namespace outland::world::country_cottage {

inline const std::string model = "assets/fora-haveno/city/fora-cottage/farmhouse_cream.glb";

inline constexpr std::array<std::string_view, 5> cabins{
    "assets/verda/city/country/farmhouse_cream.glb", "assets/verda/city/country/farmhouse_blue.glb",
    "assets/verda/city/country/farmhouse_grey.glb", "assets/verda/city/country/log_cabin.glb",
    "assets/verda/city/country/log_cabin_dark.glb"};

inline bool replaces(std::string_view path) {
    for (const auto c : cabins) if (path == c) return true;
    return false;
}

}  // namespace outland::world::country_cottage
