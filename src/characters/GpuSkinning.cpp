#include "outland/characters/GpuSkinning.hpp"
#include "GpuSkinningState.hpp"
#include <raymath.h>
#include <cstdlib>

// The CPU side of GPU skinning: which models are attached, and posing (bone matrices only for an
// attached model, raylib's UpdateModelAnimation for the rest). No GL here: the shader and the
// buffers are GpuSkinningGL.cpp's, which install() registers once a window is open, so tools and
// headless tests link this alone and stay on CPU skinning.
namespace outland::characters::gpu_skinning {
namespace detail {
std::unordered_map<const Mesh*, Entry>& entries() { static std::unordered_map<const Mesh*, Entry> e; return e; }
Backend& backend() { static Backend b; return b; }
}
namespace {
using detail::entries;
Matrix transform_matrix(const Transform& t) {
    return MatrixMultiply(MatrixMultiply(MatrixScale(t.scale.x, t.scale.y, t.scale.z), QuaternionToMatrix(t.rotation)),
                          MatrixTranslate(t.translation.x, t.translation.y, t.translation.z));
}
} // namespace

bool wanted() {
    static const bool on = [] {
        if (const char* v = std::getenv("OUTLAND_GPU_SKINNING"); v && *v) return *v == '1';
#ifdef OUTLAND_GPU_SKINNING
        return true;
#else
        return false;
#endif
    }();
    return on;
}

bool attached(const Model& model) {
    if (!model.meshes) return false;
    const auto found = entries().find(model.meshes);
    return found != entries().end() && found->second.ok;
}

bool attach(Model& model) {
    const auto& b = detail::backend();
    return b.attach && b.attach(model);
}

void detach(Model& model) {
    if (!model.meshes) return;
    const auto found = entries().find(model.meshes);
    if (found == entries().end()) return;
    if (const auto& b = detail::backend(); b.release) b.release(model, found->second);
    entries().erase(found);
}

int max_bones() {
    const auto& b = detail::backend();
    return b.max_bones ? b.max_bones() : 0;
}

void pose_bones(Model& model, const ModelAnimation& anim, float frame) {
    // raylib 6's UpdateModelAnimation, step for step, without UpdateModelAnimationVertexBuffers.
    if (model.boneMatrices == nullptr) return;
    if (anim.keyframeCount <= 0 || model.skeleton.bones == nullptr || anim.keyframePoses == nullptr) return;
    int current = static_cast<int>(frame);
    int next = current + 1;
    const float blend = Clamp(frame - static_cast<float>(current), 0.0F, 1.0F);
    if (current >= anim.keyframeCount) current = current % anim.keyframeCount;
    if (next >= anim.keyframeCount) next = next % anim.keyframeCount;
    for (int bone = 0; bone < model.skeleton.boneCount; ++bone) {
        model.currentPose[bone].translation = Vector3Lerp(anim.keyframePoses[current][bone].translation, anim.keyframePoses[next][bone].translation, blend);
        model.currentPose[bone].rotation = QuaternionSlerp(anim.keyframePoses[current][bone].rotation, anim.keyframePoses[next][bone].rotation, blend);
        model.currentPose[bone].scale = Vector3Lerp(anim.keyframePoses[current][bone].scale, anim.keyframePoses[next][bone].scale, blend);
        model.boneMatrices[bone] = MatrixMultiply(MatrixInvert(transform_matrix(model.skeleton.bindPose[bone])), transform_matrix(model.currentPose[bone]));
    }
}

void pose_model(Model& model, const ModelAnimation& animation, float frame) {
    if (attached(model)) pose_bones(model, animation, frame);
    else UpdateModelAnimation(model, animation, frame);
}

void skin_on_cpu(Model& model) {
    if (!model.boneMatrices) return;
    for (int m = 0; m < model.meshCount; ++m) {
        Mesh& mesh = model.meshes[m];
        if (!mesh.boneWeights || !mesh.boneIndices || !mesh.animVertices || !mesh.vertices) continue;
        for (int v = 0; v < mesh.vertexCount; ++v) {
            float* out = mesh.animVertices + v * 3;
            out[0] = out[1] = out[2] = 0;
            const Vector3 bind{mesh.vertices[v * 3], mesh.vertices[v * 3 + 1], mesh.vertices[v * 3 + 2]};
            for (int j = 0; j < 4; ++j) {
                const float weight = mesh.boneWeights[v * 4 + j];
                if (weight == 0.0F) continue;
                const Vector3 p = Vector3Transform(bind, model.boneMatrices[mesh.boneIndices[v * 4 + j]]);
                out[0] += p.x * weight; out[1] += p.y * weight; out[2] += p.z * weight;
            }
        }
    }
}

}
