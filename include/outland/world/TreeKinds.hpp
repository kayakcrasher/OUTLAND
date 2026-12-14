#pragma once
#include "outland/world/WorldAsset.hpp"
#include <cmath>

namespace outland::world {

// A procedural tree (AssetType::Tree with no model file) is drawn by kind. Its kind is carried in
// its size, which is all the map keeps of it: x (and z) hold the kind's number, y its height.
//   Street       the round-crowned tree of the towns' streets and yards (size 1 x 7 x 1)
//   Pine         a tall conifer: a straight trunk and tiers of dark needles (the mountain's slopes)
//   Oak          an oak with a broad round crown
//   SpreadingOak a low, wide oak, its crown spread out in lumps
//   TallOak      a tall oak, its crown in a high oval
enum class TreeKind : unsigned char { Street = 1, Pine = 2, Oak = 3, SpreadingOak = 4, TallOak = 5 };

inline TreeKind tree_kind(const WorldAsset& asset) {
    const long code = std::lround(asset.size.x);
    return code >= 2 && code <= 5 ? static_cast<TreeKind>(code) : TreeKind::Street;
}
inline Vector3 tree_size(TreeKind kind, float height) {
    const float code = static_cast<float>(static_cast<unsigned char>(kind));
    return {code, height, code};
}

} // namespace outland::world
