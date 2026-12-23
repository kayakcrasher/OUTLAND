#include "outland/engine/render/GeometryRecorder.hpp"
#include "outland/engine/render/WorldShading.hpp"
#include <raymath.h>
#include <cmath>
#include <cstring>
#include <map>

namespace outland::engine {

RecordedGeometry& RecordedGeometry::operator=(RecordedGeometry&& other) noexcept {
    if (this != &other) {unload(); pieces_ = std::move(other.pieces_); other.pieces_.clear();}
    return *this;
}

void RecordedGeometry::unload() {
    for (auto& piece : pieces_) UnloadMesh(piece.mesh);
    pieces_.clear();
}

int RecordedGeometry::triangles() const {
    int n = 0;
    for (const auto& piece : pieces_) n += piece.mesh.triangleCount;
    return n;
}

void RecordedGeometry::draw(bool surface) const {
    static Material material = LoadMaterialDefault();
    static const unsigned int white = rlGetTextureIdDefault();
    material.shader.id = rlGetShaderIdDefault();
    if (surface) render::shade_surface(material);
    else render::shade_flat(material);   // recorded shapes have no normals: hazed, not lit
    for (const auto& piece : pieces_) {
        material.maps[MATERIAL_MAP_DIFFUSE].texture.id = piece.texture ? piece.texture : white;
        DrawMesh(piece.mesh, material, MatrixTranslate(piece.origin.x, piece.origin.y, piece.origin.z));
    }
    material.maps[MATERIAL_MAP_DIFFUSE].texture.id = white;
}

GeometryRecorder::~GeometryRecorder() {
    if (loaded_) rlUnloadRenderBatch(batch_);
}

bool GeometryRecorder::whole(const rlRenderBatch& batch, int vertices) {
    int total = 0;
    for (int d = 0; d < batch.drawCounter; ++d) total += batch.draws[d].vertexCount;
    const float* uv = batch.vertexBuffer[0].texcoords;
    return total >= marker_vertices && total < vertices - 64 && batch.drawCounter < RL_DEFAULT_BATCH_DRAWCALLS - 2 &&
        uv[0] == marker_u && uv[1] == marker_v;
}

bool GeometryRecorder::record(const std::function<void()>& draw, RecordedGeometry& out) {
    if (!loaded_) {batch_ = rlLoadRenderBatch(1, capacity / 4); loaded_ = true;}
    if (record(batch_, capacity, draw, out)) return true;
    // Too much for one batch (a highway bridge with its banks): a bigger one, for this drawing only.
    for (int vertices = capacity * 2; vertices <= most; vertices *= 2) {
        rlRenderBatch larger = rlLoadRenderBatch(1, vertices / 4);
        const bool recorded = record(larger, vertices, draw, out);
        rlUnloadRenderBatch(larger);
        if (recorded) return true;
    }
    TraceLog(LOG_WARNING, "RENDER: a drawing is too big to record - drawn directly each frame");
    return false;
}

bool GeometryRecorder::record(rlRenderBatch& batch, int vertices, const std::function<void()>& draw, RecordedGeometry& out) {
    out.unload();
    rlSetRenderBatchActive(&batch);
    rlBegin(RL_TRIANGLES);   // the marker: a triangle of no size
    rlTexCoord2f(marker_u, marker_v);
    for (int k = 0; k < marker_vertices; ++k) rlVertex3f(0, 0, 0);
    rlTexCoord2f(0, 0);
    rlEnd();
    draw();
    // Read the batch back: each draw call holds vertices in order, padded to an alignment.
    struct Data { std::vector<float> positions, uvs; std::vector<unsigned char> colors; };
    std::map<unsigned int, Data> by_texture;
    const auto& buffer = batch.vertexBuffer[0];
    const unsigned int white = rlGetTextureIdDefault();
    int offset = 0;
    for (int d = 0; d < batch.drawCounter; ++d) {
        const auto& call = batch.draws[d];
        const auto add = [&](int v) {
            if (v < marker_vertices) return;
            auto& data = by_texture[call.textureId == white ? 0 : call.textureId];
            data.positions.insert(data.positions.end(), buffer.vertices + v * 3, buffer.vertices + v * 3 + 3);
            data.uvs.insert(data.uvs.end(), buffer.texcoords + v * 2, buffer.texcoords + v * 2 + 2);
            data.colors.insert(data.colors.end(), buffer.colors + v * 4, buffer.colors + v * 4 + 4);
        };
        if (call.mode == RL_TRIANGLES) for (int v = 0; v + 2 < call.vertexCount; v += 3) {add(offset + v); add(offset + v + 1); add(offset + v + 2);}
        else if (call.mode == RL_QUADS) for (int v = 0; v + 3 < call.vertexCount; v += 4) {
            for (const int k : {0, 1, 2, 0, 2, 3}) add(offset + v + k);
        }
        offset += call.vertexCount + call.vertexAlignment;
    }
    // A drawing that filled the batch or its draw-call list was flushed part way: incomplete.
    const bool complete = whole(batch, vertices);
    rlSetRenderBatchActive(nullptr); // draws this frame's copy and returns to raylib's batch
    if (!complete) return false;
    for (auto& [texture, data] : by_texture) {
        if (data.positions.empty()) continue;
        RecordedGeometry::Piece piece;
        piece.texture = texture;
        piece.origin = {std::round(data.positions[0]), std::round(data.positions[1]), std::round(data.positions[2])};
        for (std::size_t v = 0; v + 2 < data.positions.size(); v += 3) {
            data.positions[v] -= piece.origin.x;
            data.positions[v + 1] -= piece.origin.y;
            data.positions[v + 2] -= piece.origin.z;
        }
        auto& mesh = piece.mesh;
        mesh.vertexCount = static_cast<int>(data.positions.size() / 3);
        mesh.triangleCount = mesh.vertexCount / 3;
        mesh.vertices = static_cast<float*>(MemAlloc(static_cast<unsigned int>(data.positions.size() * sizeof(float))));
        mesh.texcoords = static_cast<float*>(MemAlloc(static_cast<unsigned int>(data.uvs.size() * sizeof(float))));
        mesh.colors = static_cast<unsigned char*>(MemAlloc(static_cast<unsigned int>(data.colors.size())));
        std::memcpy(mesh.vertices, data.positions.data(), data.positions.size() * sizeof(float));
        std::memcpy(mesh.texcoords, data.uvs.data(), data.uvs.size() * sizeof(float));
        std::memcpy(mesh.colors, data.colors.data(), data.colors.size());
        UploadMesh(&mesh, false);
        out.pieces().push_back(piece);
    }
    return true;
}
}
