#pragma once
// OUTLAND's own fences in place of the downloaded ones (docs/fences-handoff.md, docs/asset-replacement.md):
// the chain-link fence of the shacks pack and the urban pack's metal, picket and low wooden fences. Each is
// one primitive on one 256 px atlas (tools/verda_fences.py), at exactly the size of the model it replaces,
// so the map, footprints and collision flags stay as they are: only the model drawn and collided changes.
#include <array>
#include <string>
#include <string_view>
#include <utility>

namespace outland::world::fences {

inline const std::array<std::pair<std::string_view, std::string>, 7>& swaps() {
    static const std::array<std::pair<std::string_view, std::string>, 7> table{{
        {"assets/verda/industrial/shacks/Chainlink Fence.glb", "assets/fences/chainlink.glb"},
        {"assets/verda/urban/Fences/metal_fence/metalfence_one_side_topbar.glb", "assets/fences/railing.glb"},
        {"assets/verda/urban/Walls & Fences/white_picket_fence/white_picket_fence_closed_left.glb", "assets/fences/picket_left.glb"},
        {"assets/verda/urban/Walls & Fences/white_picket_fence/white_picket_fence_closed_right.glb", "assets/fences/picket_right.glb"},
        {"assets/verda/urban/Fences/low_wooden_fence/wooden_fence_closed.glb", "assets/fences/wooden_closed.glb"},
        {"assets/verda/urban/Fences/low_wooden_fence/wooden_fence_open.glb", "assets/fences/wooden_open.glb"},
        {"assets/verda/urban/Fences/low_wooden_fence/wooden_fence_broken.glb", "assets/fences/wooden_broken.glb"},
    }};
    return table;
}

// Our fence for a downloaded fence's model path, or nullptr.
inline const std::string* model(std::string_view path) {
    for (const auto& [from, to] : swaps())
        if (path == from) return &to;
    return nullptr;
}

}  // namespace outland::world::fences
