#pragma once
// Shared between GpuSkinning.cpp (registry, posing) and GpuSkinningGL.cpp (shader, buffers).
#include <raylib.h>
#include <unordered_map>
#include <vector>
namespace outland::characters::gpu_skinning::detail {
struct Entry { bool ok{false}; std::vector<unsigned int> buffers; };
// Keyed by the model's mesh array (unique while the model is loaded; dropped in detach).
std::unordered_map<const Mesh*, Entry>& entries();
// What the GL side does; empty until install().
struct Backend {
    bool (*attach)(Model&){nullptr};
    void (*release)(Model&, Entry&){nullptr};
    int (*max_bones)(){nullptr};
};
Backend& backend();
}
