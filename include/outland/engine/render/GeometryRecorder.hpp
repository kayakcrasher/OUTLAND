#pragma once
#include <raylib.h>
#include <rlgl.h>
#include <functional>
#include <vector>

namespace outland::engine {

// Geometry recorded once and drawn as static meshes: one draw call per texture instead of
// rebuilding thousands of vertices on the CPU every frame (which on phones, and on GPU bridges such
// as Termux's virgl, costs more than drawing them).
class RecordedGeometry {
public:
    // (Its vertices are kept from `origin`, near them: thousands of metres out from the world's middle,
    // the rounding of world positions was more than what parts a sign's letters from its board.)
    struct Piece { Mesh mesh{}; unsigned int texture{0}; Vector3 origin{}; };
    RecordedGeometry() = default;
    RecordedGeometry(const RecordedGeometry&) = delete;
    RecordedGeometry& operator=(const RecordedGeometry&) = delete;
    RecordedGeometry(RecordedGeometry&& other) noexcept : pieces_(std::move(other.pieces_)) { other.pieces_.clear(); }
    RecordedGeometry& operator=(RecordedGeometry&& other) noexcept;
    ~RecordedGeometry() { unload(); }
    void draw(bool surface = false) const;   // surface: a road batch (render::shade_surface)
    void unload();
    bool empty() const { return pieces_.empty(); }
    int triangles() const;
    std::vector<Piece>& pieces() { return pieces_; }
private:
    std::vector<Piece> pieces_;
};

// Records raylib's immediate-mode drawing (DrawCube, DrawSphere, rlBegin...) into RecordedGeometry.
// Must be called inside BeginMode3D (the recorded geometry is also drawn once, as usual). Vertices
// are kept where they lie in the world, so transforms pushed while drawing are baked in. Line drawing is dropped.
class GeometryRecorder {
public:
    static constexpr int capacity = 65536;     // vertices in the usual recording
    static constexpr int most = capacity * 4;  // a drawing that overflows it is recorded again with up to this many
    GeometryRecorder() = default;
    GeometryRecorder(const GeometryRecorder&) = delete;
    GeometryRecorder& operator=(const GeometryRecorder&) = delete;
    ~GeometryRecorder();
    // False when the drawing did not fit one recording (the caller should draw it directly).
    bool record(const std::function<void()>& draw, RecordedGeometry& out);
    // rlgl empties a full batch and starts it again from the beginning, leaving no sign in its counts.
    // So the first three vertices of a recording are a marker: is it still there, and was there room
    // to spare in a batch of `vertices`?
    static bool whole(const rlRenderBatch& batch, int vertices);
    static constexpr int marker_vertices = 3;
    static constexpr float marker_u = -31337, marker_v = 73313;
private:
    bool record(rlRenderBatch& batch, int vertices, const std::function<void()>& draw, RecordedGeometry& out);
    rlRenderBatch batch_{};
    bool loaded_{false};
};
}
