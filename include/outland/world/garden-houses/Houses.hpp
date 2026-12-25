#pragma once
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <array>
#include <cmath>
#include <string>
#include <string_view>

namespace outland::world::garden_houses {
struct Style {
    std::string original, furnished, exterior;
    explicit Style(const std::string& color)
        : original("assets/verda/residential/houses/house_" + color + ".glb"),
          furnished("assets/garden-houses/house_" + color + ".glb"),
          exterior("assets/garden-houses/far_" + color + ".glb") {}
};
inline const std::array styles{Style("white"), Style("blue"), Style("cream"), Style("sage")};

inline const Style* installed(std::string_view path) {
    if (path.starts_with("assets/garden-houses/house_"))
        for (const auto& style : styles)
            if (path == style.furnished) return &style;
    return nullptr;
}

// Keep Creator maps portable and let paving and driveways recognise the lots on reload.
inline const std::string& saved_path(const std::string& path) {
    if (const auto* style = installed(path)) return style->original;
    return path;
}

// Same four rows of streets as the pavement pass. Outside the capital the county
// gang houses use the very same filenames. Player-built houses keep their models.
inline bool on_east_lot(const WorldAsset& asset) {
    if (asset.type != AssetType::House || !asset.id.starts_with("creator_house_") ||
        asset.id.find("_kit") == std::string::npos) return false;
    const auto [x,y,z] = asset.position;
    if (x < 190 || x > 442 || std::abs(y) > .02F ||
        (asset.rotation_y != 0 && asset.rotation_y != 180)) return false;
    const float street = z + (asset.rotation_y == 180 ? 21.F : -21.F);
    return std::abs(std::abs(street)-84) < .01F || std::abs(std::abs(street)-168) < .01F;
}

// Apply after the lot and pavement passes, before collision preload and draw cache creation.
inline int install(VerdaRegion& region) {
    int count = 0;
    for (auto& town : region.runtime_settlements())
        for (auto& asset : town.assets) {
            if (!on_east_lot(asset)) continue;
            for (const auto& style : styles)
                if (asset.model_path == style.original) {
                    asset.model_path = style.furnished;
                    ++count;
                    break;
                }
        }
    if (count) physics::WorldCollision::invalidate_index();
    return count;
}

// The far mesh never supplies physics. Preserve interior sight lines while aiming.
inline bool use_exterior(bool wide_explore, float distance_squared) {
    return wide_explore && distance_squared >= 110.F * 110.F;
}
}
