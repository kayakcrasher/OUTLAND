#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <vector>

using namespace outland::world;
using namespace outland::world::physics;

namespace {
int flights = 0;
int failures = 0;

// Isolate each shipped mesh above terrain. Walk the complete route, including
// the turns at the landings, then retrace it from the top without teleporting.
void traverse(const std::string& file, float x, float z, float base, float stride,
              const std::vector<int>& counts, float yaw) {
    VerdaRegion region(true);
    auto& site = region.runtime_settlements().emplace_back();
    auto& building = site.assets.emplace_back();
    building.id = file;
    building.model_path = "assets/verda/city/" + file;
    building.collision = true;
    building.size = {40, 90, 40};
    building.position = {0, 100, 0};
    building.rotation_y = yaw;
    WorldCollision::invalidate_index();
    auto world = [yaw](float u, float y, float v) {
        const float a = yaw * DEG2RAD;
        return Vector3{u * std::cos(a) + v * std::sin(a), 100 + y, v * std::cos(a) - u * std::sin(a)};
    };
    // The loader centers each GLB including its awning or porch.
    const auto* mesh = MeshCollisionLibrary::get(building.model_path);
    if (!mesh) { ++failures; return; }
    x -= (mesh->source_min.x + mesh->source_max.x) / 2;
    z -= (mesh->source_min.z + mesh->source_max.z) / 2;
    const auto blocked = [&](Vector3 pos, float dx, float dz) {
        const auto delta = world(dx, 0, dz);
        const Vector3 next{pos.x + delta.x, pos.y, pos.z + delta.z};
        const auto resolved = WorldCollision::resolve_body_movement(pos, next, pos.y, region, .45F);
        if (std::hypot(resolved.x - next.x, resolved.z - next.z) < .01F) {
            std::cerr << file << " unguarded edge at height " << pos.y - 100 << '\n';
            ++failures;
        }
    };
    const float far = z + .28F * *std::max_element(counts.begin(), counts.end()) + .63F;
    const float near_end = z - .63F;
    std::vector<Vector3> route;
    for (std::size_t f = 0; f < counts.size(); ++f) {
        const int n = counts[f];
        const float lane = x + (f % 2 ? stride : 0);
        route.push_back(world(lane, base, f % 2 ? far : near_end));
        for (int k = 0; k < n; ++k)
            route.push_back(world(lane, base + (k + 1) * .2F, z + (f % 2 ? n - k - .5F : k + .5F) * .28F));
        // Step into the sloping handrail at mid-flight, then into the guard
        // across the low end of the hole from the floor above.
        blocked(route[route.size() - n / 2], -.43F, 0);
        base += n * .2F;
        const float edge = f % 2 ? z + n * .28F : z;
        const float sign = f % 2 ? -1.F : 1.F;
        blocked(world(lane, base, edge - sign * .4F), 0, sign * .2F);
        route.push_back(world(lane, base, f % 2 ? near_end : far));
        ++flights;
    }
    Vector3 p = route.front();
    for (int pass = 0; pass < 2; ++pass) {
        for (auto goal : route) {
            const int steps = std::max(1, int(std::ceil(std::hypot(goal.x - p.x, goal.z - p.z) / .065F)));
            const auto start = p;
            for (int k = 1; k <= steps; ++k) {
                const float fraction = float(k) / steps;
                const Vector3 next{std::lerp(start.x, goal.x, fraction), p.y, std::lerp(start.z, goal.z, fraction)};
                p = WorldCollision::resolve_body_movement(p, next, p.y, region, .45F);
                const float floor = WorldCollision::ground_height(p, p.y, region);
                if (std::abs(floor - p.y) > .205F || std::hypot(p.x - next.x, p.z - next.z) > .01F ||
                    (k == steps && std::abs(floor - goal.y) > .025F)) {
                    std::cerr << file << (pass ? " down" : " up") << " expected " << goal.x << ","
                              << goal.y-100 << "," << goal.z << " got " << p.x << "," << floor-100 << "," << p.z << '\n';
                    ++failures;
                    return;
                }
                p.y = floor;
            }
        }
        std::reverse(route.begin(), route.end());
    }
}
}

int main() {
    MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    const auto city = std::filesystem::path(OUTLAND_SOURCE_DIR) / "assets/verda/city";
    for (const std::string folder : {"main_street", "north"}) {
        for (const auto& entry : std::filesystem::directory_iterator(city / folder)) {
            const auto name = entry.path().filename().string();
            const auto path = folder + "/" + name;
            if (name.starts_with("main_street_"))
                traverse(path, name.find("18m") == std::string::npos ? 5.05F : 8.05F,
                         -7.5F, .2F, -1.3F,
                         std::vector<int>(name.find("3st") == std::string::npos ? 1 : 2, 18), 0);
            if (name.starts_with("three_flat")) traverse(path, 2.9F, -6.5F, 1.4F, -1.3F, {17,17}, 90);
            if (name.starts_with("corner_tavern")) traverse(path, 5.1F, -5.5F, .2F, -1.3F, {20}, 180);
            if (name.starts_with("walkup")) traverse(path, 7.1F, -6.5F, .2F, -1.3F,
                {name.find("shop") == std::string::npos ? 17 : 19, 17, 17}, 270);
        }
    }
    traverse("civic/parking_garage.glb", -4.15F, 9.F, 9.70F, -1.5F, {16,16}, 0);
    traverse("towers/stela_turo.glb", -9.5F, -6.5F, .25F, 1.3F, std::vector<int>(16,18), 0);
    traverse("towers/stela_turo.glb", 9.5F, -6.5F, .25F, -1.3F, std::vector<int>(17,18), 0);
    std::cout << flights << " flights, " << failures << " failed routes\n";
    return failures || flights < 90 ? EXIT_FAILURE : EXIT_SUCCESS;
}
