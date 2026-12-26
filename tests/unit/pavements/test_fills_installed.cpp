// The pavements' fills on the whole island as the game loads it (every world pass: Roka's works, the coast,
// the quays...), BUG-051/053/056: no fill tile over any other paving or on a street, and Roka's ironworks
// street paved from its pavement to the works' apron.
#include "support/InstalledWorld.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string_view>
#include <vector>

using namespace outland::world;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) { if (!ok) {++failures; std::cerr << "FAIL: " << what << '\n';} }
struct Box { float x, z, c, s, hx, hz; const WorldAsset* a; };
Box box_of(const WorldAsset& a) {
    const float yaw = a.rotation_y * DEG2RAD;
    return {a.position.x, a.position.z, std::cos(yaw), std::sin(yaw), a.size.x * .5F, a.size.z * .5F, &a};
}
bool inside(const Box& b, float x, float z, float margin = 0) {
    const float dx = x - b.x, dz = z - b.z;
    return std::abs(dx * b.c - dz * b.s) <= b.hx + margin && std::abs(dx * b.s + dz * b.c) <= b.hz + margin;
}
bool paving_model(const WorldAsset& a) {
    const std::string_view m = a.model_path;
    return m.find("/ground/") != m.npos || m.starts_with("assets/sidewalks/") || m.starts_with("assets/paving-fill/") || m.starts_with("assets/grade/") ||
           m.starts_with("assets/quay/") || m.find("_apron.glb") != m.npos || m.find("courtyard.glb") != m.npos;
}
float off_street(const VerdaRegion& region, float x, float z) {
    float best = 1e9F;
    for (const auto& town : region.settlements()) for (const auto& r : town.roads) {
        const float dx = r.end.x - r.start.x, dz = r.end.z - r.start.z, l = std::hypot(dx, dz);
        if (l < .1F) continue;
        const float px = x - r.start.x, pz = z - r.start.z, t = (px * dx + pz * dz) / l, side = std::abs(pz * dx - px * dz) / l - r.width * .5F, past = std::max(-t, t - l);
        best = std::min(best, side > 0 && past > 0 ? std::hypot(side, past) : std::max(side, past));
    }
    return best;
}
}

int main() {
    physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    VerdaRegion region(true);
    check(outland::test::load_installed_world(region, OUTLAND_SOURCE_DIR), "the installed world loads");
    std::vector<Box> paved, fills;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        if (!paving_model(a)) continue;
        paved.push_back(box_of(a));
        if (a.model_path.starts_with("assets/paving-fill/")) fills.push_back(box_of(a));
    }
    std::cout << "fill tiles on the installed island: " << fills.size() << '\n';
    check(fills.size() > 2000, "the fills are laid");
    int overlaps = 0, on_street = 0;
    for (const auto& f : fills)
        for (const float u : {-.8F, 0.0F, .8F}) for (const float v : {-.8F, 0.0F, .8F}) {
            const float x = f.x + u * f.hx * f.c + v * f.hz * f.s, z = f.z - u * f.hx * f.s + v * f.hz * f.c;
            for (const auto& b : paved)
                if (b.a != f.a && std::abs(b.x - x) < 70 && std::abs(b.z - z) < 70 && inside(b, x, z, -.03F)) {
                    if (++overlaps <= 5) std::cerr << "  over " << b.a->model_path << " at " << x << ", " << z << '\n';
                    break;
                }
            // (An edge's quarter-metre trim may lie up to 10 cm over a street's edge - it is a kerb there - and
                // no tile's middle on a street.)
                const bool trim = f.hx < .2F;
                if (off_street(region, x, z) < (u == 0 && v == 0 ? 0.0F : trim ? -.1F : -.05F)) ++on_street;
        }
    std::cout << "fill points over other paving " << overlaps << ", on a street " << on_street << '\n';
    check(overlaps == 0, "no fill tile over other paving (coplanar paving flickers)");
    check(on_street == 0, "no fill tile on a street");

    // BUG-051: Roka's ironworks street (x = -1870, west side): from the pavement to the works' apron, to the gate.
    const auto& network = highways::network(region);
    int bare = 0;
    for (float z = 380; z <= 440; z += 5) {
        const bool ok = network.on_apron(-1879.5F, z) ||
                        std::any_of(paved.begin(), paved.end(), [&](const Box& b) { return std::abs(b.x + 1879.5F) < 70 && inside(b, -1879.5F, z); });
        if (!ok) {++bare; std::cerr << "  bare at -1879.5, " << z << '\n';}
    }
    check(bare == 0, "Roka's ironworks street is paved to the works' apron");
    if (failures) return 1;
    std::cout << "paving fills on the installed island: all checks passed\n";
    return 0;
}
