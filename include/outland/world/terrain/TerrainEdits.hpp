#pragma once

#include <raylib.h>

#include <cstdint>
#include <unordered_map>

namespace outland::world::terrain {

// What the land is painted: Natural leaves the island's own grass.
enum class Ground : std::uint8_t { Natural, Grass, Meadow, Dirt, Sand, Rock, Gravel, Snow, Mud };
inline constexpr int ground_count = 9;

struct TerrainCell {
    float raise{0};                       // metres added to the island's own height here
    Ground ground{Ground::Natural};
    bool operator==(const TerrainCell&) const = default;
};

// The builder's edits to the land, on a 2 m grid laid over the generated island: heights raised
// or lowered (TerrainHeight::sample adds them, so collision, roads, trees and placement all
// follow) and the ground painted. Sparse: only touched grid points are kept; saved with the map.
class TerrainEdits {
public:
    static constexpr float cell = 2.0F;
    using Key = std::int64_t;
    using Cells = std::unordered_map<Key, TerrainCell>;
    [[nodiscard]] static Key key(int x, int z) { return (static_cast<Key>(x) << 32) ^ static_cast<std::uint32_t>(z); }
    [[nodiscard]] static int key_x(Key k) { return static_cast<int>(k >> 32); }
    [[nodiscard]] static int key_z(Key k) { return static_cast<int>(static_cast<std::int32_t>(k & 0xffffffff)); }

    [[nodiscard]] static const Cells& cells();
    // Load / undo: the whole layer at once (what changed is marked dirty).
    static void replace(Cells cells);
    [[nodiscard]] static bool empty();

    // Metres added at a point (bilinear between grid points; 0 where nothing was touched).
    [[nodiscard]] static float raise_at(float x, float z);
    // The painted colour here, blended between grid points; false where it's all Natural.
    [[nodiscard]] static bool colour_at(float x, float z, Color natural, Color& out);
    // Where grass may grow: not painted bare (dirt, sand, rock, gravel, snow, mud).
    [[nodiscard]] static bool grassy(float x, float z);
    [[nodiscard]] static Color ground_colour(Ground ground);
    [[nodiscard]] static const char* ground_name(Ground ground);

    // Brushes: a round brush of `radius` metres, full strength in the middle, easing to 0 at the
    // rim. `amount` is metres at the centre (negative lowers). Return true when anything changed.
    static bool raise(float x, float z, float radius, float amount);
    static bool flatten(float x, float z, float radius, float target_height, float rate);
    static bool smooth(float x, float z, float radius, float rate);
    static bool restore(float x, float z, float radius, float rate);
    static bool paint(float x, float z, float radius, Ground ground);
    // A road's bed: the land along a to b set to the straight grade between their heights, `half`
    // metres either side, easing back into the land over `shoulder` metres beyond.
    static bool grade(Vector3 a, Vector3 b, float half, float shoulder);

    // The area changed since the last call (false: nothing). For rebuilding terrain chunks.
    static bool take_dirty(float& min_x, float& min_z, float& max_x, float& max_z);
    // Counts every change (caches keyed on the land compare it).
    [[nodiscard]] static std::uint64_t revision();
};

} // namespace outland::world::terrain
