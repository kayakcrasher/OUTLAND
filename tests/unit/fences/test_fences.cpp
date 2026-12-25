// OUTLAND's own fences (docs/fences-handoff.md): each replaces a downloaded fence at exactly its size, in one
// primitive, with the same outline along its length, and the game draws and collides ours in its place.
#include "outland/world/fences/Fences.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
using namespace outland::world;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
// The highest solid point over each of `n` stretches along the fence's length (x).
std::array<float, 6> outline(const physics::CollisionMesh& m) {
    std::array<float, 6> top{};
    const float x0 = m.min.x, w = m.max.x - m.min.x;
    for (const auto& t : m.triangles)
        for (float u = 0; u <= 1.001F; u += .1F)
            for (float v = 0; u + v <= 1.001F; v += .1F) {
                const float x = t.a.x + (t.b.x - t.a.x) * u + (t.c.x - t.a.x) * v, y = t.a.y + (t.b.y - t.a.y) * u + (t.c.y - t.a.y) * v;
                const int i = std::clamp(static_cast<int>((x - x0) / w * 6), 0, 5);
                top[static_cast<std::size_t>(i)] = std::max(top[static_cast<std::size_t>(i)], y);
            }
    return top;
}
}
int main() {
    physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    for (const auto& [from, to] : fences::swaps()) {
        const std::string name(from.substr(from.rfind('/') + 1));
        physics::CollisionMesh old;
        std::string error;
        check(physics::load_collision_mesh(std::string(OUTLAND_SOURCE_DIR) + "/" + std::string(from), old, error), name + ": the downloaded fence loads (" + error + ")");
        const auto* ours = physics::MeshCollisionLibrary::get(to);
        check(ours != nullptr, name + ": ours loads, " + to);
        if (!ours) continue;
        // The game collides ours in its place.
        check(physics::MeshCollisionLibrary::get(std::string(from)) == ours, name + ": collision uses ours");
        // The same size, so it stands where the old one did (the model cache centres a model on its footprint).
        for (int axis = 0; axis < 3; ++axis) {
            const float a = (&old.max.x)[axis] - (&old.min.x)[axis], b = (&ours->max.x)[axis] - (&ours->min.x)[axis];
            check(std::abs(a - b) < .01F, name + ": size on axis " + std::to_string(axis) + " " + std::to_string(b) + " m, was " + std::to_string(a));
        }
        // One primitive (one draw), and cheap.
        check(ours->mesh_knocked_out.size() == 1, name + ": one primitive, not " + std::to_string(ours->mesh_knocked_out.size()));
        check(ours->triangles.size() <= 400, name + ": at most 400 triangles (" + std::to_string(ours->triangles.size()) + ")");
        // The same outline along its length: a gap stays a gap, a post where a post was.
        const auto a = outline(old), b = outline(*ours);
        for (std::size_t i = 0; i < a.size(); ++i)
            check(std::abs(a[i] - b[i]) < .35F, name + ": outline over stretch " + std::to_string(i) + ": " + std::to_string(b[i]) + " m, was " + std::to_string(a[i]));
    }
    // The broken fence can still be stepped over at its fallen end (its lowest stretch under knee height).
    if (const auto* broken = physics::MeshCollisionLibrary::get(std::string("assets/fences/wooden_broken.glb"))) {
        const auto top = outline(*broken);
        check(*std::min_element(top.begin(), top.end()) < .5F, "the broken fence's fallen end is low: " + std::to_string(*std::min_element(top.begin(), top.end())));
    }
    if (failures) return 1;
    std::printf("%zu fences: ours at the old sizes, one draw each\n", fences::swaps().size());
    return 0;
}
