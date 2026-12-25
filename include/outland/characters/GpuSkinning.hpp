#pragma once
// GPU skinning for character bodies (docs/gpu-skinning-handoff.md).
//
// On the CPU path every posed body is skinned vertex by vertex in raylib's UpdateModelAnimation and
// its positions and normals are re-uploaded, every draw. Here the vertex shader does it: each
// character mesh gets two more vertex buffers (its bone indices and weights) on its VAO, its
// default-shader materials get a skinned copy of raylib's default shader, and posing only works out
// the bone matrices, which DrawModelEx uploads as a uniform. The picture is the same: the shader is
// raylib's default one (characters are not lit) with the skinning in front of it.
//
// A model stays on the CPU path when the option is off, the shader did not compile, the driver
// has no vertex array objects, the rig has more bones than the shader holds, or a material
// already has a shader of its own. Rigs are loaded by raylib built without SUPPORT_GPU_SKINNING
// (the default, and the system raylib on Linux), so nothing here relies on it.
//
// Switch: the CMake option OUTLAND_GPU_SKINNING sets the default; the environment variable
// OUTLAND_GPU_SKINNING=1 or =0 overrides it at start (for A/B on a device without rebuilding).
#include <raylib.h>

namespace outland::characters::gpu_skinning {

// Whether GPU skinning is asked for (the build's default, or OUTLAND_GPU_SKINNING in the environment).
[[nodiscard]] bool wanted();

// Once the window is open: make the GL side (GpuSkinningGL.cpp) available. Until then, and in
// tools and tests that never call it, attach() says no and every body is skinned on the CPU.
void install();

// Give a loaded model GPU skinning (once; later calls answer from memory). Needs a window.
// True: from now on pose it with pose_model, never with UpdateModelAnimation.
bool attach(Model& model);
// The model is GPU-skinned (attach succeeded and it has not been detached).
[[nodiscard]] bool attached(const Model& model);
// Before the model is unloaded: its extra buffers go (ModelCache's release hook).
void detach(Model& model);

// Pose a model at `frame` of `animation`: the same currentPose and bone matrices as raylib's
// UpdateModelAnimation, plus, on the CPU path only, raylib's vertex skinning and upload.
void pose_model(Model& model, const ModelAnimation& animation, float frame);
// The bone matrices from model.currentPose, as raylib works them out (no vertices touched).
void pose_bones(Model& model, const ModelAnimation& animation, float frame);
// raylib's CPU skinning into each mesh's animVertices, without uploading anything: for code that
// reads posed vertices on the CPU (characters::fit_seated_model) while the GPU draws the body.
void skin_on_cpu(Model& model);

// The skinned shader's bone capacity (0: not compiled yet or unavailable).
[[nodiscard]] int max_bones();
// Release the shader and forget the GL side (before the window closes).
void shutdown();

}
