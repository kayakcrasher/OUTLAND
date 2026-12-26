#pragma once
#include <array>
#include <string>
#include <string_view>
#include <utility>

namespace outland::world::flats {
// The downloaded blocks of flats are drawn, and collided with, as OUTLAND's own (docs/flats.md, BUG-055):
// the same footprint, origin and front. The old paths stay in the map, saves and the Creator.
inline const std::array<std::pair<std::string_view, std::string>, 5>& all() {
    static const std::array<std::pair<std::string_view, std::string>, 5> list{{
        {"flat_square_brick.glb", "assets/flats/koralo.glb"},
        {"flat_square_brick_alt.glb", "assets/flats/rozo.glb"},
        {"flat_square_concrete.glb", "assets/flats/okro.glb"},
        {"flat_square_concrete_alt.glb", "assets/flats/maro.glb"},
        {"flat_Lshape_brick.glb", "assets/flats/kremo.glb"},
    }};
    return list;
}
inline const std::string* model(std::string_view path) {
    constexpr std::string_view folder = "assets/verda/urban/Buildings Prebuild/";
    if (!path.starts_with(folder)) return nullptr;
    path.remove_prefix(folder.size());
    for (const auto& [old, ours] : all()) if (path == old) return &ours;
    return nullptr;
}
}
