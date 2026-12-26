// BUG-057: an invisible wall in the field south-west of Verda City was a cliff in the land - La Levita's corridor
// levelling (north::corridor_outside) stopped dead at its boxes' edges (1e9 outside), and where the line ran near an
// edge the land jumped 1.4 to 3.8 m in a step, too steep for any car. Now the distance keeps growing past the edges:
// no jump anywhere along them, and a car can cross every edge.
#include "outland/world/NorthQuarter.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdio>
#include <string>
using namespace outland;
namespace {
int failures = 0, shown = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { if (++shown <= 10) std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
}
int main() {
    world::VerdaRegion region(true);   // (the coastal island's terrain)
    using world::terrain::TerrainHeight;
    // The corridor's distance never jumps: it grows at most twice as fast as the step (from the line and from the
    // box together), so one step of 0.5 m changes it by at most 1 m - it used to jump to 1e9.
    for (float x = -500; x <= 500; x += .5F)
        for (const float z : {-360.0F, -150.0F, 170.0F, 360.0F})
            for (float dz = -2; dz <= 2; dz += .5F) {
                const float a = world::north::corridor_outside(x, z + dz), b = world::north::corridor_outside(x, z + dz + .5F);
                check(std::abs(a - b) <= 1.05F, "the corridor's distance jumps at x " + std::to_string(x) + ", z " + std::to_string(z + dz));
            }
    for (float z = -460; z <= 460; z += .5F)
        for (const float x : {-400.0F, -150.0F, 150.0F, 400.0F}) {
            const float a = world::north::corridor_outside(x, z), b = world::north::corridor_outside(x + .5F, z);
            check(std::abs(a - b) <= 1.05F, "the corridor's distance jumps at x " + std::to_string(x) + ", z " + std::to_string(z));
        }
    // A car can cross every edge: over a car's length (4.5 m), never steeper than a car climbs (28 degrees).
    int steep = 0;
    const auto across = [&](float x0, float z0, float x1, float z1) {
        const float h0 = TerrainHeight::sample(x0, z0), h1 = TerrainHeight::sample(x1, z1);
        const float deg = std::atan(std::abs(h1 - h0) / std::hypot(x1 - x0, z1 - z0)) * 57.29578F;
        if (deg > 28) {
            ++steep;
            check(false, "too steep for a car at " + std::to_string(x0) + ", " + std::to_string(z0) + ": " + std::to_string(deg) + " degrees");
        }
    };
    for (float x = -480; x <= 480; x += 2)
        for (const float z : {-360.0F, 360.0F})
            for (float dz = -8; dz <= 8; dz += 2) across(x, z + dz - 2.25F, x, z + dz + 2.25F);
    for (float z = -440; z <= 440; z += 2)
        for (const float x : {-400.0F, 400.0F})
            for (float dx = -8; dx <= 8; dx += 2) across(x + dx - 2.25F, z, x + dx + 2.25F, z);
    if (failures) return 1;
    std::printf("[PASS] La Levita's corridor fades into the land: no cliff at its edges\n");
    return 0;
}
