#pragma once
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <string>
#include <vector>

namespace outland::world::housewright {
struct Building {
    std::string original, model, far;
};

// Keep the source paths in maps. Only the installed world uses the new meshes,
// so Creator catalogue entries and user-placed versions keep their own plans.
inline const auto buildings = [] {
    const std::string asset = "assets/housewright/";
    const std::string industrial = "assets/verda/industrial/shacks/";
    std::vector<Building> list{
        {"assets/verda/urban/Buildings Prebuild/Hangar1.glb", asset+"hangar.glb", {}},
        {industrial+"Shack A.glb", asset+"shack.glb", {}},
        {industrial+"Leanto A.glb", asset+"short.glb", {}},
        {industrial+"Leanto B.glb", asset+"long.glb", {}},
        {industrial+"Stairs.glb", asset+"stairs.glb", {}},
        {"assets/verda/survival/runtime/Shelter_tent.glb", asset+"tent.glb", {}}
    };
    for (const std::string colour : {"white","blue","cream","sage","suda"}) {
        const std::string file = "house_"+colour+".glb";
        list.push_back({"assets/verda/residential/houses/"+file, asset+file, asset+"far_"+colour+".glb"});
    }
    // KitBake and the two-sided wall pass both identify the /Building Parts/ directory.
    for (const std::string style : {"brick","fancy_brick","stuco"}) {
        const auto old = "assets/verda/urban/Building Parts/"+style+"_wall";
        const auto next = asset+"Building Parts/"+style+"_";
        list.push_back({old+".glb", next+"solid.glb", {}});
        list.push_back({old+"_corner.glb", next+"corner.glb", {}});
        list.push_back({old+"_door_frame.glb", next+"door.glb", {}});
        list.push_back({old+"_window_1.glb", next+"window1.glb", {}});
        list.push_back({old+"_window_2.glb", next+"window2.glb", {}});
    }
    return list;
}();

inline const Building* installed(const std::string& path) {
    if (path.starts_with("assets/housewright/"))
        for (const auto& b : buildings) if (path == b.model) return &b;
    return nullptr;
}

inline const std::string& saved_path(const std::string& path) {
    if (const auto* b = installed(path)) return b->original;
    return path;
}

inline const std::string* exterior(const std::string& path) {
    const auto* b = installed(path);
    return b && !b->far.empty() ? &b->far : nullptr;
}

inline int install(VerdaRegion& region) {
    int changed = 0;
    for (auto& town : region.runtime_settlements()) {
        for (auto& a : town.assets) {
            if (!(a.id.starts_with("creator_") && a.id.find("_kit") != std::string::npos) &&
                !a.id.starts_with("highlands_")) continue;
            // These filenames are also used by the independent 72-lot garden pass.
            if (a.id.starts_with("creator_house_") && a.id!="creator_house_white_kit23" &&
                a.id!="creator_house_blue_kit21" && a.id!="creator_house_sage_kit15" &&
                a.id!="creator_house_cream_kit17" && a.id!="creator_house_suda_kit1") continue;
            for (const auto& b : buildings) {
                if (a.model_path != b.original) continue;
                a.model_path = b.model;
                ++changed;
                break;
            }
        }
    }
    if (changed) physics::WorldCollision::invalidate_index();
    return changed;
}
}
