// BUG-058: every Verdan island house has a back porch. Out of the back door you step onto it at the house's floor
// level, and walk on down its steps to the garden - no drop over the plinth, no step a walker can't take.
#include "support/InstalledWorld.hpp"
#include "outland/world/verdan_porch/Porch.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
using namespace outland;
namespace vp = world::verdan_porch;
namespace {
int failures = 0, shown = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { if (++shown <= 12) std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) { std::printf("FAIL: load the world\n"); return 1; }
    std::set<std::string> porched;
    for (const auto& t : region.settlements()) for (const auto& a : t.assets) if (a.model_path == vp::model) porched.insert(a.id);
    int houses = 0;
    for (const auto& t : region.settlements())
        for (const auto& h : t.assets) {
            if (h.model_path.find("/city/verdan/insula_domo_") == std::string::npos) continue;
            ++houses;
            check(porched.contains(h.id + "_back_porch"), h.id + ": a back porch");
            // Out of the back door, along the house's +z, from just inside the wall to past the steps.
            const float r = h.rotation_y * DEG2RAD, floor = h.position.y + .65F;
            const auto at = [&](float lz) { return Vector3{h.position.x + vp::door_x * std::cos(r) + lz * std::sin(r), 0, h.position.z - vp::door_x * std::sin(r) + lz * std::cos(r)}; };
            float feet = floor;
            for (float lz = vp::back_wall + .2F; lz <= vp::back_wall + 2.6F; lz += .1F) {
                Vector3 p = at(lz);
                const float g = world::physics::WorldCollision::ground_height({p.x, feet, p.z}, feet, region, .5F);
                if (lz < vp::back_wall + 1.3F) check(std::abs(g - floor) < .03F, h.id + ": the porch at the floor's level out of the door (" + std::to_string(g - floor) + " m)");
                check(feet - g <= .5F + 1e-3F, h.id + ": no drop off the porch more than a step (" + std::to_string(feet - g) + " m)");
                p.y = g;
                check(!world::physics::WorldCollision::body_blocked(p, g, region, .3F), h.id + ": nothing in the way out the back");
                feet = g;
            }
        }
    std::printf("%d island houses, %zu back porches\n", houses, porched.size());
    check(houses > 60 && porched.size() == static_cast<std::size_t>(houses), "every island house has its porch");
    if (failures) return 1;
    std::printf("[PASS] out of every back door onto a porch and down to the garden\n");
    return 0;
}
