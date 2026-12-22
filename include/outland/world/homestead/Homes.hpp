#pragma once
#include <array>
#include <string>
#include <string_view>

namespace outland::world::homestead {
// Keep the IDs in old maps and saves. The lot, flag and home systems use them.
inline const std::string* model(std::string_view path) {
    constexpr std::string_view prefix = "assets/verda/residential/trailers/trailer_0";
    if (!path.starts_with(prefix)) return nullptr;
    path.remove_prefix(prefix.size());
    if (path.size()!=5 || path.substr(1)!=".glb" || path[0]<'1' || path[0]>'6') return nullptr;
    static const std::array<std::string,6> homes{
        "assets/homestead/trailer_01.glb", "assets/homestead/trailer_02.glb",
        "assets/homestead/trailer_03.glb", "assets/homestead/trailer_04.glb",
        "assets/homestead/trailer_05.glb", "assets/homestead/trailer_06.glb"};
    return &homes[path[0]-'1'];
}
}
