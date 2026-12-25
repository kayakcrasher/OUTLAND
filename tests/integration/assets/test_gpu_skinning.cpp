// GPU skinning (characters::gpu_skinning) against raylib's CPU skinning, on the game's own bodies.
// Each character is loaded twice: one copy posed by the procedural gait on the CPU path, the other
// attached and posed by the same gait for the GPU. The bone matrices, the CPU-read vertices (seat
// fit) and the pictures drawn must agree. Needs a window: skipped (77) where none can be opened.
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/characters/CharacterRenderer.hpp"
#include "outland/characters/GpuSkinning.hpp"
#include "outland/characters/SkeletalGait.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <tuple>
#include <chrono>
#include <vector>
#include <string>

using namespace outland::characters;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", what.c_str()); ++failures; }
}

// The body drawn from the front or the side; the pixels read back from the window's own buffer
// (not a render texture: software drivers such as llvmpipe may refuse one, as the game knows).
Image picture(const Model& model, float yaw) {
    Camera3D camera{};
    camera.position = {std::sin(yaw * DEG2RAD) * 3.2F, 1.1F, std::cos(yaw * DEG2RAD) * 3.2F};
    camera.target = {0, .9F, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 45;
    camera.projection = CAMERA_PERSPECTIVE;
    BeginDrawing();
    ClearBackground({20, 30, 40, 255});
    BeginMode3D(camera);
    DrawModelEx(model, {0, 0, 0}, {0, 1, 0}, 0, {1, 1, 1}, WHITE);
    EndMode3D();
    rlDrawRenderBatchActive();
    Image image = LoadImageFromScreen();
    EndDrawing();
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return image;
}

struct Compare { int body{0}, differ{0}; };
Compare compare(const Image& a, const Image& b) {
    Compare out;
    const auto* p = static_cast<const unsigned char*>(a.data);
    const auto* q = static_cast<const unsigned char*>(b.data);
    for (int i = 0; i < a.width * a.height; ++i) {
        const bool body_a = p[i * 4] != 20 || p[i * 4 + 1] != 30 || p[i * 4 + 2] != 40;
        const bool body_b = q[i * 4] != 20 || q[i * 4 + 1] != 30 || q[i * 4 + 2] != 40;
        out.body += body_a;
        int d = 0;
        for (int c = 0; c < 3; ++c) d = std::max(d, std::abs(p[i * 4 + c] - q[i * 4 + c]));
        out.differ += (body_a != body_b) || d > 24;
    }
    return out;
}

// As CharacterRenderer::draw poses a body: the glTF mesh node's transform when the skeleton needs
// it (the same test as its skeleton_needs_skin_space), and the model's metre.
bool needs_skin_space(const Model& model, const Matrix& skin) {
    Vector3 lo{1e30F, 1e30F, 1e30F}, hi{-1e30F, -1e30F, -1e30F};
    bool any = false;
    for (int m = 0; m < model.meshCount; ++m)
        for (int v = 0; model.meshes[m].vertices && v < model.meshes[m].vertexCount; ++v) {
            const float* p = model.meshes[m].vertices + v * 3;
            lo = Vector3Min(lo, {p[0], p[1], p[2]}); hi = Vector3Max(hi, {p[0], p[1], p[2]}); any = true;
        }
    if (!any) return true;
    const float body = Vector3Distance(lo, hi);
    const auto mismatch = [&](bool transformed) {
        Vector3 a{1e30F, 1e30F, 1e30F}, b{-1e30F, -1e30F, -1e30F};
        for (int i = 0; i < model.skeleton.boneCount; ++i) {
            auto p = model.skeleton.bindPose[i].translation;
            if (transformed) p = Vector3Transform(p, skin);
            a = Vector3Min(a, p); b = Vector3Max(b, p);
        }
        const float size = Vector3Distance(a, b);
        return size > 0 && body > 0 ? std::abs(std::log(size / body)) : 1e9F;
    };
    return mismatch(true) < mismatch(false);
}

float matrices_gap(const Model& a, const Model& b) {
    float gap = 0;
    for (int i = 0; i < a.skeleton.boneCount; ++i) {
        const float* x = &a.boneMatrices[i].m0;
        const float* y = &b.boneMatrices[i].m0;
        for (int k = 0; k < 16; ++k) gap = std::max(gap, std::abs(x[k] - y[k]));
    }
    return gap;
}

float vertices_gap(const Model& cpu, const Model& gpu) {
    float gap = 0;
    for (int m = 0; m < cpu.meshCount; ++m) {
        const Mesh& a = cpu.meshes[m];
        const Mesh& b = gpu.meshes[m];
        if (!a.animVertices || !b.animVertices || !a.boneWeights) continue;
        for (int v = 0; v < a.vertexCount * 3; ++v) gap = std::max(gap, std::abs(a.animVertices[v] - b.animVertices[v]));
    }
    return gap;
}
}

int main() {
    if (!std::getenv("DISPLAY") && !std::getenv("WAYLAND_DISPLAY")) { std::puts("SKIP: no display"); return 77; }
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 320, "OUTLAND GPU skinning test");
    if (!IsWindowReady()) { std::puts("SKIP: no window"); return 77; }
    gpu_skinning::install();

    CharacterRegistry registry;
    std::string error;
    const std::string root = OUTLAND_SOURCE_DIR;
    if (!registry.load(root + "/assets/verda/characters/character_manifest.tsv", error)) { std::fprintf(stderr, "%s\n", error.c_str()); return 1; }
    int tested = 0, too_big = 0;
    for (const auto& definition : registry.assets()) {
        if (definition.pool == CharacterPool::Arms || tested >= 8) continue;
        const std::string path = root + "/" + definition.model_path;
        if (!FileExists(path.c_str())) continue;
        Model cpu = LoadModel(path.c_str()), gpu = LoadModel(path.c_str());
        const bool usable = cpu.meshCount > 0 && cpu.skeleton.boneCount > 0 && CharacterRenderer::prepare(definition, cpu) &&
                            CharacterRenderer::prepare(definition, gpu);
        if (!usable) { UnloadModel(cpu); UnloadModel(gpu); continue; }
        if (cpu.skeleton.boneCount > gpu_skinning::max_bones() - 1 && gpu_skinning::max_bones() > 0) {
            check(!gpu_skinning::attach(gpu), definition.id + ": a rig too big for the shader stays on the CPU");
            ++too_big;
            UnloadModel(cpu); UnloadModel(gpu);
            continue;
        }
        check(gpu_skinning::attach(gpu), definition.id + ": attaches");
        check(gpu_skinning::attached(gpu) && !gpu_skinning::attached(cpu), definition.id + ": attached is per model");
        check(gpu_skinning::attach(gpu), definition.id + ": attaching again answers from memory");
        Matrix skin_matrix = MatrixIdentity();
        const bool skinned_space = outland::world::physics::skinned_mesh_transform(path, skin_matrix) && needs_skin_space(cpu, skin_matrix);
        const Matrix* skin = skinned_space ? &skin_matrix : nullptr;
        const Matrix world = MatrixMultiply(MatrixMultiply(skin ? *skin : MatrixIdentity(), cpu.transform), MatrixRotateY(definition.facing_degrees * DEG2RAD));
        const float metres = Vector3Distance(Vector3Transform({1, 0, 0}, world), Vector3Transform({0, 0, 0}, world));
        SkeletalGait cpu_gait, gpu_gait;
        int frames = 0, posed_pictures = 0;
        for (const auto& [action, cycle, speed] : {std::tuple{AnimationAction::Walk, .30, 1.5F}, std::tuple{AnimationAction::Run, .72, 4.6F},
                                                    std::tuple{AnimationAction::Idle, 0.0, 0.0F}}) {
            const bool a = cpu_gait.apply(cpu, action, cycle, speed, definition.facing_degrees, skin, {}, 1.0F, metres);
            const bool b = gpu_gait.apply(gpu, action, cycle, speed, definition.facing_degrees, skin, {}, 1.0F, metres);
            check(a == b, definition.id + ": both copies pose alike");
            if (!a) continue;
            ++frames;
            check(matrices_gap(cpu, gpu) < 1e-4F, definition.id + ": the same bone matrices as raylib's");
            gpu_skinning::skin_on_cpu(gpu);
            check(vertices_gap(cpu, gpu) < 1e-3F, definition.id + ": skin_on_cpu gives raylib's vertices");
            for (const float yaw : {0.0F, 90.0F}) {
                Image x = picture(cpu, yaw), y = picture(gpu, yaw);
                if (const char* dump = std::getenv("OUTLAND_SKIN_DUMP"); dump && tested == 0 && yaw == 0) {
                    ExportImage(x, (std::string(dump) + "/cpu_" + std::to_string(frames) + ".png").c_str());
                    ExportImage(y, (std::string(dump) + "/gpu_" + std::to_string(frames) + ".png").c_str());
                }
                const auto c = compare(x, y);
                check(c.body > 500, definition.id + ": the body is in the picture");
                check(c.differ <= c.body / 50 + 8, definition.id + ": GPU and CPU pictures match (" + std::to_string(c.differ) + " of " +
                      std::to_string(c.body) + " pixels differ)");
                posed_pictures += c.body > 500;
                UnloadImage(x); UnloadImage(y);
            }
        }
        // What the main thread spends to pose and submit a body, each way (printed, not checked:
        // timings vary). The GPU's own work is not in it, as it is not on a laptop's CPU either.
        if (tested == 0) {
            const auto cost = [&](Model& model, SkeletalGait& gait) {
                BeginDrawing();
                ClearBackground({20, 30, 40, 255});
                Camera3D camera{{0, 1.1F, 3.2F}, {0, .9F, 0}, {0, 1, 0}, 45, CAMERA_PERSPECTIVE};
                BeginMode3D(camera);
                const auto start = std::chrono::steady_clock::now();
                for (int i = 0; i < 300; ++i) {
                    gait.apply(model, AnimationAction::Walk, i * .013, 1.5F, definition.facing_degrees, skin, {}, 1.0F + i * .01F, metres);
                    DrawModelEx(model, {static_cast<float>(i % 10) * .3F - 1.5F, 0, 0}, {0, 1, 0}, 0, {1, 1, 1}, WHITE);
                }
                rlDrawRenderBatchActive();
                const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
                EndMode3D();
                EndDrawing();
                return ms / 300;
            };
            int vertices = 0;
            for (int m = 0; m < cpu.meshCount; ++m) vertices += cpu.meshes[m].vertexCount;
            cost(cpu, cpu_gait); cost(gpu, gpu_gait);   // (warm)
            const double on_cpu = cost(cpu, cpu_gait), on_gpu = cost(gpu, gpu_gait);
            std::printf("  per body (%d vertices): CPU skinning %.3f ms, GPU skinning %.3f ms on the main thread (gait posing included)\n",
                        vertices, on_cpu, on_gpu);
            // The skinning alone: raylib's (vertices and upload) against the bone matrices only.
            const Transform* pose = cpu.currentPose;
            std::vector<Transform> frame(pose, pose + cpu.skeleton.boneCount);
            Transform* frames = frame.data();
            ModelAnimation still{}; still.boneCount = cpu.skeleton.boneCount; still.keyframeCount = 1; still.keyframePoses = &frames;
            const auto skinning = [&](Model& model) {
                const auto start = std::chrono::steady_clock::now();
                for (int i = 0; i < 1000; ++i) gpu_skinning::pose_model(model, still, 0);
                return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            };
            skinning(cpu); skinning(gpu);
            std::printf("  skinning alone, per body: raylib CPU %.1f us, bone matrices only %.1f us\n", skinning(cpu), skinning(gpu));
        }
        // The pose shows: walking is not the bind pose (the shader is skinning, not just drawing).
        if (frames > 0) {
            gpu_gait.apply(gpu, AnimationAction::Walk, .30, 1.5F, definition.facing_degrees, skin, {}, 1.0F, metres);
            Image walking = picture(gpu, 90);
            ModelAnimation bind{}; Transform* poses = gpu.skeleton.bindPose;
            bind.boneCount = gpu.skeleton.boneCount; bind.keyframeCount = 1; bind.keyframePoses = &poses;
            gpu_skinning::pose_model(gpu, bind, 0);
            Image rest = picture(gpu, 90);
            const auto moved = compare(walking, rest);
            std::printf("  walk vs bind: %d of %d pixels differ; bone 5 m12 %.4f\n", moved.differ, moved.body, gpu.boneMatrices[std::min(5, gpu.skeleton.boneCount - 1)].m12);
            check(moved.differ > 30, definition.id + ": a walking body differs from the bind pose");
            UnloadImage(walking); UnloadImage(rest);
        }
        gpu_skinning::detach(gpu);
        check(!gpu_skinning::attached(gpu), definition.id + ": detached");
        for (int i = 0; i < gpu.materialCount; ++i) check(gpu.materials[i].shader.id == rlGetShaderIdDefault(), definition.id + ": its shader handed back");
        std::printf("%s: %d bones, %d poses, %d pictures compared\n", definition.id.c_str(), gpu.skeleton.boneCount, frames, posed_pictures);
        tested += frames > 0;
        UnloadModel(cpu); UnloadModel(gpu);
    }
    check(tested >= 4, "at least four bodies compared");
    std::printf("GPU skinning: %d bodies compared, %d rigs too big for the shader; shader holds %d bones\n", tested, too_big, gpu_skinning::max_bones());
    gpu_skinning::shutdown();
    CloseWindow();
    if (failures) { std::fprintf(stderr, "%d failures\n", failures); return 1; }
    std::puts("gpu skinning: all checks passed");
    return 0;
}
