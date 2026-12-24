#pragma once
// Modular kit buildings baked into a few meshes (OUTLAND_KIT_BAKE, docs/kit-bake.md).
//
// The Building Parts walls and the kit's floor and roof slabs are placed one by one: 1,864 pieces in
// the map, each its own draw call (Roka alone has 696). They use three textures between them, so the
// pieces in one 64 m square merge into about three meshes, drawn once each, in the same place, with
// the same shader, texture and back faces as before.
#include "outland/assets/ModelCache.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <raylib.h>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace outland::engine { class ViewFrustum; }

namespace outland::engine::kit_bake {

// The models merged: the kit's slabs and the Building Parts pack.
[[nodiscard]] bool bakes(std::string_view model_path);

// --- The CPU half (no window needed; tests/unit/kit_bake) ---
// One source mesh's arrays as raylib keeps them (indices optional).
struct Source {
    const float* vertices{nullptr};
    const float* normals{nullptr};
    const float* texcoords{nullptr};
    const unsigned char* colors{nullptr};
    const unsigned short* indices{nullptr};
    int vertex_count{0}, triangle_count{0};
    static Source of(const Mesh& mesh) {
        return {mesh.vertices, mesh.normals, mesh.texcoords, mesh.colors, mesh.indices, mesh.vertexCount, mesh.triangleCount};
    }
};
// Triangles kept relative to `origin` (a square's middle), so far from the island's centre the rounding
// of world positions does not open seams between pieces.
struct Batch {
    Vector3 origin{};
    std::vector<float> vertices, normals, texcoords;
    std::vector<unsigned char> colors;
    Vector3 low{1e30F, 1e30F, 1e30F}, high{-1e30F, -1e30F, -1e30F};   // (world space)
    [[nodiscard]] int vertex_count() const { return static_cast<int>(vertices.size() / 3); }
};
// Appends a source mesh placed as DrawModelEx places it: `transform` (the model's own), turned `yaw`
// degrees about Y, at `position`. Triangles a window knock-out collapsed to a point are left out.
void append(Batch& batch, const Source& source, const Matrix& transform, Vector3 position, float yaw);

// --- The baked world ---
class KitBake {
public:
    KitBake() : models_(256) {}
    ~KitBake() { clear(); }
    KitBake(const KitBake&) = delete;
    KitBake& operator=(const KitBake&) = delete;
    // Rebuilds when a kit piece has come, gone or moved. `prepare` readies a freshly loaded model as
    // the renderer does its own (window knock-outs, back faces, shading).
    void update(const world::VerdaRegion& region, const std::function<bool(const std::string&, Model&)>& prepare);
    // Is this piece drawn by the bake (so the one-by-one drawing leaves it out)?
    [[nodiscard]] bool covers(const world::WorldAsset& asset) const;
    // Returns the number of meshes drawn.
    int draw(Vector3 camera, const ViewFrustum& view, float max_distance) const;
    [[nodiscard]] int pieces() const { return pieces_; }
    [[nodiscard]] int meshes() const { return static_cast<int>(drawn_.size()); }
    static constexpr float cell = 64;
    static constexpr int most_vertices = 60000;   // a batch is split past this
private:
    struct Drawn { Mesh mesh{}; int material{0}; Vector3 origin{}, centre{}; float radius{0}; };
    void clear();
    std::uint64_t signature_{0};
    bool built_{false};
    int pieces_{0};
    assets::ModelCache models_;                 // the source models: their textures stay loaded
    std::vector<Material> materials_;           // own copies (own maps), textures and shaders shared
    std::vector<Drawn> drawn_;
    std::unordered_set<std::string> covered_;   // models merged (one that failed to load is drawn as before)
};

}
