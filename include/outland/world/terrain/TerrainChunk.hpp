#pragma once

#include <raylib.h>
#include <cstdint>
#include <vector>

namespace outland::world { class VerdaRegion; }

namespace outland::world::terrain {

class TerrainChunk {
public:
    TerrainChunk(
        int chunk_x,
        int chunk_z,
        float size = 128.0F,
        int resolution = 24
    );

    ~TerrainChunk();

    TerrainChunk(
        const TerrainChunk&
    ) = delete;

    TerrainChunk& operator=(
        const TerrainChunk&
    ) = delete;

    TerrainChunk(
        TerrainChunk&&
    ) = delete;

    TerrainChunk& operator=(
        TerrainChunk&&
    ) = delete;

    void draw() const;

    [[nodiscard]]
    int chunk_x() const;

    [[nodiscard]]
    int chunk_z() const;

    [[nodiscard]]
    float size() const;
    int resolution() const { return resolution_; }
    // Whether the chunk's mesh reached the GPU (a failed upload is built again), and the lowest
    // and highest land it draws (for culling it against the view).
    [[nodiscard]] bool loaded() const { return loaded_; }
    [[nodiscard]] float min_height() const { return min_y_; }
    [[nodiscard]] float max_height() const { return max_y_; }

    // The land as the chunk (chunk_x, chunk_z), `size` metres a side at `cells` a side, draws it
    // over (x, z) - between its grid points, its triangles.
    static float drawn_height(int chunk_x, int chunk_z, float size, int cells, float x, float z);
    // How much lower than the land the grid point at (x, z) is drawn.
    static float sink(float x, float z);
    // The road ribbons laid over the land (a centre line, level, and half the width): under them,
    // and a little way round them, the land is drawn a little lower. Bumps paving_revision().
    struct Paved { Vector2 a, b; float half; };
    static void pave(std::vector<Paved> strips);
    // The region's road ribbons, once its map is loaded. The highways, their slip roads and
    // roundabouts draw their own verges and are left out.
    static void pave(const VerdaRegion& region);
    static std::uint64_t paving_revision();
    static constexpr float paving_sink = .2F, paving_fade = 2.0F;

private:
    int chunk_x_{0};
    int chunk_z_{0};

    float size_{128.0F};
    int resolution_{24};

    Model model_{};
    bool loaded_{false};
    float min_y_{0}, max_y_{0};

    void build();
};

} // namespace outland::world::terrain
