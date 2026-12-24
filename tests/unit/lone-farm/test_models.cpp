// Standalone geometry regression, see docs/lone-farm-handoff.md for the build command.
#include "outland/world/physics/MeshCollision.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

using namespace outland::world::physics;

namespace {
void check(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

void walk(const CollisionMesh& mesh, float x, float z, float floor) {
    float ground = 0;
    check(mesh.floor_below(x, z, floor + .1F, ground) && std::abs(ground - floor) < .005F,
          "Missing floor at " + std::to_string(x) + ", " + std::to_string(z));
    for (float h : {.55F, .85F, 1.3F, 1.7F}) {
        check(!mesh.sphere_blocked({x, floor + h, z}, .33F),
              "Blocked route at " + std::to_string(x) + ", " + std::to_string(z));
    }
}

const CollisionMesh& load(const std::string& path) {
    const auto* mesh = MeshCollisionLibrary::get(path);
    check(mesh && !mesh->triangles.empty() && !mesh->knocked_out && mesh->mesh_knocked_out.size() == 1,
          "Unexpected collision geometry in " + path);
    check(mesh->min.y == 0 && std::abs(mesh->min.x + mesh->max.x) < .001F &&
          std::abs(mesh->min.z + mesh->max.z) < .001F, "Pivot moved in " + path);
    return *mesh;
}
}

int main() {
    MeshCollisionLibrary::add_root(".");
    int count = 0;
    for (const auto& entry : std::filesystem::directory_iterator("assets/lone-farm")) {
        if (entry.path().extension() != ".glb") continue;
        load(entry.path().string());
        ++count;
    }
    check(count == 11, "Expected 11 farm models");
    const auto& house = load("assets/lone-farm/farmhouse.glb");
    const auto& cottage = load("assets/lone-farm/cottage.glb");
    for (const auto* mesh : {&house, &cottage}) {
        const float x = mesh == &house ? 3.34F : 0.F;
        for (int j = -53; j <= 53; ++j) {
            const float h = std::abs(j) > 50 ? .16F : std::abs(j) > 46 ? .32F : .48F;
            for (float dx : {-.42F, 0.F, .42F}) walk(*mesh, x + dx, j * .1F + .065F, h);
        }
        for (int j = -36; j <= 36; ++j) walk(*mesh, x + j * .1F, 2.12F, .48F);
        check(mesh->sphere_blocked({x + 2, 1.7F, -4.44F}, .33F), "Missing porch panel");
    }
    // Check two straight approaches from outside the slab, including the diagonal braces.
    for (float cx : {-9.2F, -6.06F}) {
        for (int ix = -5; ix <= 5; ++ix) {
            for (int iz = -60; iz < 30; ++iz) {
                const float x = cx + ix * .22F, z = iz * .1F;
                for (float y : {.38F, .74F, 1.1F, 1.46F, 1.82F, 2.18F, 2.34F}) {
                    check(!house.sphere_blocked({x, y, z}, .18F), "Blocked carport lane");
                }
                if (iz < -40) continue;
                float ground = 0;
                check(house.floor_below(x, z, .25F, ground) && std::abs(ground - .07F) < .002F,
                      "Missing carport slab");
            }
        }
    }
    const auto& stable = load("assets/lone-farm/stable.glb");
    for (int j = -54; j < 88; ++j) {
        for (float x : {-1.45F, 0.F, 1.45F}) walk(stable, x, j * .1F, .08F);
    }
    for (int k = 0; k < 3; ++k) {
        for (int j = 0; j < 47; ++j) walk(stable, -j * .1F, -1.73F + 4.54F * k, .08F);
    }
    for (int j = 0; j < 43; ++j) walk(stable, j * .1F, 5.88F, .08F);
    std::cout << "Lone Farm passed. Checked 11 meshes, houses, carport, stable and tack room.\n";
}
