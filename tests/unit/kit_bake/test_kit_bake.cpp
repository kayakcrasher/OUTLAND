// The kit bake's CPU half: pieces merged where DrawModelEx would have drawn them (no window needed).
#include "outland/engine/render/KitBake.hpp"
#include <raymath.h>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland::engine::kit_bake;

static bool near(float a, float b) { return std::abs(a - b) < 1e-3F; }

int main() {
    assert(bakes("assets/verda/kit/floor_slab_3x3.glb"));
    assert(bakes("assets/verda/urban/Building Parts/brick_wall.glb"));
    assert(!bakes("assets/verda/urban/Traffic lights/street_light.glb"));
    assert(!bakes("assets/verda/city/towers/stela_turo.glb"));

    // One triangle, indexed, with a second one knocked out (collapsed to a point).
    const float vertices[] = {1, 0, 0,  0, 2, 0,  0, 0, 3,  5, 5, 5};
    const float normals[] = {1, 0, 0,  1, 0, 0,  1, 0, 0,  0, 1, 0};
    const float uvs[] = {0, 0,  1, 0,  0, 1,  1, 1};
    const unsigned short indices[] = {0, 1, 2,  3, 3, 3};
    Source source{vertices, normals, uvs, nullptr, indices, 4, 2};

    Batch batch;
    batch.origin = {100, 10, -200};
    const Vector3 at{103, 12, -190};
    const float yaw = 90;
    append(batch, source, MatrixIdentity(), at, yaw);
    assert(batch.vertex_count() == 3);   // the knocked-out triangle is gone
    assert(batch.normals.size() == 9 && batch.texcoords.size() == 6 && batch.colors.size() == 12);

    // Each corner where DrawModelEx puts it: turned, moved, then kept relative to the origin.
    const Matrix model = MatrixMultiply(MatrixRotateY(yaw * DEG2RAD), MatrixTranslate(at.x, at.y, at.z));
    for (int k = 0; k < 3; ++k) {
        const Vector3 world = Vector3Transform({vertices[k * 3], vertices[k * 3 + 1], vertices[k * 3 + 2]}, model);
        assert(near(batch.vertices[k * 3] + batch.origin.x, world.x));
        assert(near(batch.vertices[k * 3 + 1] + batch.origin.y, world.y));
        assert(near(batch.vertices[k * 3 + 2] + batch.origin.z, world.z));
    }
    // The normal turns with it and stays a unit vector; no colours means white.
    const Vector3 n = Vector3Transform({1, 0, 0}, MatrixRotateY(yaw * DEG2RAD));
    assert(near(batch.normals[0], n.x) && near(batch.normals[2], n.z));
    assert(near(Vector3Length({batch.normals[0], batch.normals[1], batch.normals[2]}), 1));
    assert(batch.colors[0] == 255 && batch.colors[3] == 255);
    // Its bounds are in world space.
    assert(batch.low.x <= at.x + .01F && batch.high.y >= at.y + 2 - .01F);

    // Not indexed: every three vertices a triangle. Appending again adds to the same batch.
    Source plain{vertices, nullptr, nullptr, nullptr, nullptr, 3, 1};
    append(batch, plain, MatrixIdentity(), batch.origin, 0);
    assert(batch.vertex_count() == 6);
    assert(near(batch.vertices[9], 1) && near(batch.vertices[13], 2) && near(batch.normals[10], 1));
    std::puts("kit bake: ok");
    return 0;
}
