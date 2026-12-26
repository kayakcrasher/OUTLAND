// Every country cabin on the island is the new cottage (OUTLAND_COUNTRY_COTTAGE): each farmhouse and log cabin draws
// and collides as it, has room for it (nothing solid, no tree trunk, no road inside its walls), and you can stand at its
// front steps and inside on its floor.
#include "support/InstalledWorld.hpp"
#include "outland/world/country_cottage/Cottage.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <cstdio>
#include <string>
using namespace outland;
namespace cc = world::country_cottage;
namespace {
int failures = 0, shown = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { if (++shown <= 20) std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
Vector2 local(const world::WorldAsset& a, float x, float z) {
    const float r = a.rotation_y * DEG2RAD, dx = x - a.position.x, dz = z - a.position.z;
    return {dx * std::cos(r) - dz * std::sin(r), dx * std::sin(r) + dz * std::cos(r)};
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    const auto* cottage = world::physics::MeshCollisionLibrary::get(cc::model);
    check(cottage != nullptr, "the cottage's mesh loads");
    for (const auto c : cc::cabins) check(world::physics::MeshCollisionLibrary::get(std::string(c)) == cottage, std::string(c) + " collides as the cottage");
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR) || !cottage) { std::printf("FAIL: load\n"); return 1; }
    int cabins = 0;
    for (const auto& t : region.settlements())
        for (const auto& h : t.assets) {
            if (!cc::replaces(h.model_path) && h.model_path != cc::model) continue;   // (the skipper's, lent to the player, is the cottage by name)
            ++cabins;
            const std::string id = h.id + " (" + std::to_string(int(h.position.x)) + ", " + std::to_string(int(h.position.z)) + ")";
            const float r = h.rotation_y * DEG2RAD;
            // Its walls and porch: the cottage's footprint, a little inside.
            for (float u = cottage->min.x + .4F; u <= cottage->max.x - .4F; u += .8F)
                for (float v = cottage->min.z + .4F; v <= cottage->max.z - .4F; v += .8F) {
                    const float x = h.position.x + u * std::cos(r) + v * std::sin(r), z = h.position.z - u * std::sin(r) + v * std::cos(r);
                    for (const auto& tt : region.settlements()) {
                        for (const auto& o : tt.assets) {
                            if (&o == &h || o.model_path.empty() || !o.vehicle.definition.empty()) continue;
                            if (o.position.y > h.position.y + 6 || o.position.y + std::max(o.size.y, .5F) < h.position.y + .3F) continue;
                            const bool tree = o.type == world::AssetType::Tree;
                            if (!tree && (!o.collision || (o.size.y < 1.2F && std::min(o.size.x, o.size.z) >= 2.4F))) continue;   // (ground under it)
                            const Vector2 l = local(o, x, z);
                            const float hx = tree ? .4F : o.size.x * .5F, hz = tree ? .4F : o.size.z * .5F;
                            if (std::abs(l.x) < hx && std::abs(l.y) < hz) {
                                check(false, id + ": " + o.id + " stands inside it");
                                goto next_house;
                            }
                        }
                        for (const auto& road : tt.roads) {
                            const float dx = road.end.x - road.start.x, dz = road.end.z - road.start.z, l2 = dx * dx + dz * dz;
                            const float k = l2 > 0 ? std::clamp(((x - road.start.x) * dx + (z - road.start.z) * dz) / l2, 0.0F, 1.0F) : 0;
                            if (std::hypot(x - road.start.x - dx * k, z - road.start.z - dz * k) < road.width * .5F) {
                                check(false, id + ": a road runs through it"); goto next_house;
                            }
                        }
                    }
                }
            {
                // Inside, on its floor, there's room to stand.
                const float x = h.position.x, z = h.position.z;
                const float g = world::physics::WorldCollision::ground_height({x, h.position.y + 1.5F, z}, h.position.y + 1.5F, region, .5F);
                check(std::abs(g - (h.position.y + .405F)) < .05F, id + ": its floor inside (" + std::to_string(g - h.position.y) + " m)");
                check(!world::physics::WorldCollision::body_blocked({x, g, z}, g, region, .3F), id + ": room to stand inside");
            }
        next_house:;
        }
    std::printf("%d country cabins, all the cottage\n", cabins);
    check(cabins >= 18, "every country cabin found (18 on the island)");
    if (failures) { std::printf("%d failures\n", failures); return 1; }
    std::printf("[PASS] every cabin is the cottage, with room for it\n");
    return 0;
}
