#include "outland/engine/render/KitBake.hpp"
#include "outland/engine/render/ViewFrustum.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>

#ifndef MAX_MATERIAL_MAPS
#define MAX_MATERIAL_MAPS 12   // (raylib's config.h, not in its public header: the maps a material allocates)
#endif

namespace outland::engine::kit_bake {

bool bakes(std::string_view path) {
    return path.find("assets/verda/kit/") != std::string_view::npos || path.find("/Building Parts/") != std::string_view::npos ||
           path.starts_with("assets/paving-fill/");   // (the pavements' fill tiles: thousands of small squares)
}

void append(Batch& batch, const Source& source, const Matrix& transform, Vector3 position, float yaw) {
    if (!source.vertices || source.vertex_count <= 0) return;
    // DrawModelEx: the model's transform, then the turn, then the move.
    const Matrix turn = MatrixMultiply(transform, MatrixRotateY(yaw * DEG2RAD));
    const Matrix place = MatrixMultiply(turn, MatrixTranslate(position.x - batch.origin.x, position.y - batch.origin.y, position.z - batch.origin.z));
    Matrix normal = turn; normal.m12 = normal.m13 = normal.m14 = 0;
    const int triangles = source.indices ? source.triangle_count : source.vertex_count / 3;
    for (int t = 0; t < triangles; ++t) {
        int corner[3];
        for (int k = 0; k < 3; ++k) corner[k] = source.indices ? source.indices[t * 3 + k] : t * 3 + k;
        if (corner[0] >= source.vertex_count || corner[1] >= source.vertex_count || corner[2] >= source.vertex_count) continue;
        const auto at = [&](int i) { return Vector3{source.vertices[i * 3], source.vertices[i * 3 + 1], source.vertices[i * 3 + 2]}; };
        // (A knocked-out window: its triangles collapsed to one point.)
        if (Vector3Equals(at(corner[0]), at(corner[1])) && Vector3Equals(at(corner[0]), at(corner[2]))) continue;
        for (const int i : corner) {
            const Vector3 p = Vector3Transform(at(i), place);
            batch.vertices.insert(batch.vertices.end(), {p.x, p.y, p.z});
            const Vector3 w = Vector3Add(p, batch.origin);
            batch.low = Vector3Min(batch.low, w); batch.high = Vector3Max(batch.high, w);
            Vector3 n{0, 1, 0};
            if (source.normals) n = Vector3Normalize(Vector3Transform({source.normals[i * 3], source.normals[i * 3 + 1], source.normals[i * 3 + 2]}, normal));
            batch.normals.insert(batch.normals.end(), {n.x, n.y, n.z});
            if (source.texcoords) batch.texcoords.insert(batch.texcoords.end(), {source.texcoords[i * 2], source.texcoords[i * 2 + 1]});
            else batch.texcoords.insert(batch.texcoords.end(), {0.0F, 0.0F});
            if (source.colors) batch.colors.insert(batch.colors.end(), source.colors + i * 4, source.colors + i * 4 + 4);
            else batch.colors.insert(batch.colors.end(), {255, 255, 255, 255});
        }
    }
}

namespace {
template <class T> T* copy_out(const std::vector<T>& from) {
    auto* out = static_cast<T*>(RL_MALLOC(from.size() * sizeof(T)));
    std::memcpy(out, from.data(), from.size() * sizeof(T));
    return out;
}
std::int64_t cell_of(float v) { return static_cast<std::int64_t>(std::floor(v / KitBake::cell)); }
}

void KitBake::clear() {
    for (auto& d : drawn_) UnloadMesh(d.mesh);
    drawn_.clear();
    for (auto& m : materials_) RL_FREE(m.maps);   // (the textures are the source models')
    materials_.clear();
    covered_.clear();
    pieces_ = 0;
    built_ = false;
}

bool KitBake::covers(const world::WorldAsset& asset) const {
    return built_ && asset.vehicle.definition.empty() && covered_.contains(asset.model_path);
}

void KitBake::update(const world::VerdaRegion& region, const std::function<bool(const std::string&, Model&)>& prepare) {
    // Which pieces, and where: rebuilt only when that changes (the Creator moving a wall).
    std::uint64_t signature = 1469598103934665603ULL;
    const auto mix = [&](const void* data, std::size_t size) {
        const auto* bytes = static_cast<const unsigned char*>(data);
        for (std::size_t i = 0; i < size; ++i) signature = (signature ^ bytes[i]) * 1099511628211ULL;
    };
    for (const auto& town : region.settlements())
        for (const auto& asset : town.assets) {
            if (!asset.vehicle.definition.empty() || !bakes(asset.model_path)) continue;
            mix(asset.model_path.data(), asset.model_path.size());
            mix(&asset.position, sizeof asset.position);
            mix(&asset.rotation_y, sizeof asset.rotation_y);
        }
    if (built_ && signature == signature_) return;
    clear();
    signature_ = signature;
    built_ = true;

    // One batch per (square, material), split when it grows past most_vertices.
    std::map<std::tuple<std::int64_t, std::int64_t, int>, std::vector<Batch>> batches;
    std::map<std::tuple<unsigned int, unsigned int, std::uint32_t>, int> material_index;
    std::unordered_set<std::string> failed;
    for (const auto& town : region.settlements())
        for (const auto& asset : town.assets) {
            if (!asset.vehicle.definition.empty() || !bakes(asset.model_path) || failed.contains(asset.model_path)) continue;
            Model* model = models_.load(asset.model_path, [&](Model& loaded) { return prepare(asset.model_path, loaded); });
            if (!model || model->meshCount <= 0) {failed.insert(asset.model_path); continue;}
            covered_.insert(asset.model_path);
            ++pieces_;
            const std::int64_t cx = cell_of(asset.position.x), cz = cell_of(asset.position.z);
            for (int i = 0; i < model->meshCount; ++i) {
                const Material& source = model->materials[model->meshMaterial ? model->meshMaterial[i] : 0];
                const Color tint = source.maps ? source.maps[MATERIAL_MAP_DIFFUSE].color : WHITE;
                const unsigned int texture = source.maps ? source.maps[MATERIAL_MAP_DIFFUSE].texture.id : 0;
                std::uint32_t packed; std::memcpy(&packed, &tint, sizeof packed);
                const auto key = std::make_tuple(source.shader.id, texture, packed);
                auto [found, added] = material_index.emplace(key, static_cast<int>(materials_.size()));
                if (added) {
                    Material own = source;
                    own.maps = static_cast<MaterialMap*>(RL_CALLOC(MAX_MATERIAL_MAPS, sizeof(MaterialMap)));
                    if (source.maps) std::memcpy(own.maps, source.maps, MAX_MATERIAL_MAPS * sizeof(MaterialMap));
                    materials_.push_back(own);
                }
                auto& list = batches[{cx, cz, found->second}];
                if (list.empty() || list.back().vertex_count() + model->meshes[i].triangleCount * 3 > most_vertices) {
                    list.emplace_back();
                    list.back().origin = {(static_cast<float>(cx) + .5F) * cell, std::floor(asset.position.y), (static_cast<float>(cz) + .5F) * cell};
                }
                append(list.back(), Source::of(model->meshes[i]), model->transform, asset.position, asset.rotation_y);
            }
        }
    for (auto& [key, list] : batches)
        for (auto& batch : list) {
            if (batch.vertices.empty()) continue;
            Drawn d;
            d.material = std::get<2>(key);
            d.origin = batch.origin;
            d.mesh.vertexCount = batch.vertex_count();
            d.mesh.triangleCount = d.mesh.vertexCount / 3;
            d.mesh.vertices = copy_out(batch.vertices);
            d.mesh.normals = copy_out(batch.normals);
            d.mesh.texcoords = copy_out(batch.texcoords);
            d.mesh.colors = copy_out(batch.colors);
            UploadMesh(&d.mesh, false);
            d.centre = Vector3Scale(Vector3Add(batch.low, batch.high), .5F);
            d.radius = Vector3Distance(batch.low, batch.high) * .5F;
            drawn_.push_back(d);
        }
    TraceLog(LOG_INFO, "Kit bake: %d pieces in %d meshes (%zu models, %zu failed)", pieces_, meshes(), covered_.size(), failed.size());
}

int KitBake::draw(Vector3 camera, const ViewFrustum& view, float max_distance) const {
    int drawn = 0;
    for (const auto& d : drawn_) {
        if (Vector3Distance(camera, d.centre) - d.radius > max_distance) continue;
        if (!view.sphere(d.centre, d.radius)) continue;
        DrawMesh(d.mesh, materials_[static_cast<std::size_t>(d.material)], MatrixTranslate(d.origin.x, d.origin.y, d.origin.z));
        ++drawn;
    }
    return drawn;
}

}
