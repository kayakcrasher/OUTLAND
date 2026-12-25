// LAN stage 1: where each player starts (game::lan::start_for, include/outland/game/lan/Starts.hpp), on the
// island as the game builds it, for the cap of 12 players (the maintainer, 2026-12-25): the same answer every
// time for a seed and slot; the six main towns for the first six slots; every player in a town of their own
// (there are 14 places); never within 8 m of another start;
// and every start on open public ground - land, off the roads, nothing solid there, not on a ranch.
#include "support/InstalledWorld.hpp"
#include "outland/game/lan/Starts.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>
using namespace outland;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) { std::printf("FAIL: load the world\n"); return 1; }
    const std::set<std::string> mains(std::begin(game::lan::main_towns), std::end(game::lan::main_towns));
    std::set<std::string> first_towns;
    constexpr int seeds = 6, slots = 12;   // the LAN cap (net::max_players)
    for (int s = 0; s < seeds; ++s) {
        const std::uint64_t seed = 0x5EEDULL * static_cast<std::uint64_t>(s + 1) + static_cast<std::uint64_t>(s) * 977;
        const auto starts = game::lan::starts_for(region, seed, slots);
        const std::string tag = "seed " + std::to_string(s) + ": ";
        first_towns.insert(starts[0].town);
        // The same answer again (every game works it out for itself).
        const auto again = game::lan::start_for(region, seed, 7);
        check(again.town == starts[7].town && Vector3Distance(again.feet, starts[7].feet) < 1e-4F, tag + "the same start for the same seed and slot");
        // The six main towns first, each once; then a different place for every slot while places last.
        std::set<std::string> first_six, all;
        for (int k = 0; k < 6; ++k) first_six.insert(starts[static_cast<std::size_t>(k)].town);
        check(first_six == mains, tag + "the first six slots are the six main towns");
        for (int k = 0; k < slots; ++k) all.insert(starts[static_cast<std::size_t>(k)].town);
        check(all.size() == static_cast<std::size_t>(slots), tag + "every player in a town of their own (" + std::to_string(all.size()) + " towns)");
        for (int k = 0; k < slots; ++k) {
            const auto& a = starts[static_cast<std::size_t>(k)];
            const std::string who = tag + "slot " + std::to_string(k) + " (" + a.town + " at " + std::to_string(a.feet.x) + ", " + std::to_string(a.feet.z) + ")";
            check(!a.name.empty(), who + ": has its town's name");
            // Room behind for the chase camera: 4.5 m back from the way they face, clear from 0.8 m up.
            const float yr = a.yaw * DEG2RAD;
            for (float d = .75F; d <= 4.5F; d += .75F) {
                const Vector3 q{a.feet.x - std::sin(yr) * d, a.feet.y + .8F, a.feet.z - std::cos(yr) * d};
                check(!world::physics::WorldCollision::body_blocked(q, q.y, region, .3F), who + ": room for the camera " + std::to_string(d) + " m behind");
            }
            for (int j = 0; j < k; ++j)
                check(Vector3Distance(a.feet, starts[static_cast<std::size_t>(j)].feet) >= 8, who + ": 8 m or more from slot " + std::to_string(j));
            // Open public ground.
            const float land = world::terrain::TerrainHeight::sample(a.feet.x, a.feet.z);
            check(land > world::layout::sea_level && !world::physics::WorldCollision::at_sea(a.feet, region), who + ": on the land");
            check(!world::physics::WorldCollision::body_blocked(a.feet, a.feet.y, region, .45F), who + ": room to stand");
            check(std::abs(world::physics::WorldCollision::ground_height({a.feet.x, a.feet.y + .3F, a.feet.z}, a.feet.y + .3F, region) - a.feet.y) < .3F,
                  who + ": feet on the ground");
            bool road = false, ranch = false;
            for (const auto& town : region.settlements()) {
                if (town.id.starts_with("ranch_") && std::hypot(a.feet.x - town.center.x, a.feet.z - town.center.z) < 120) ranch = true;
                for (const auto& r : town.roads) {
                    const float dx = r.end.x - r.start.x, dz = r.end.z - r.start.z, l2 = dx * dx + dz * dz;
                    const float t = l2 > 0 ? std::clamp(((a.feet.x - r.start.x) * dx + (a.feet.z - r.start.z) * dz) / l2, 0.0F, 1.0F) : 0;
                    road |= std::hypot(a.feet.x - r.start.x - dx * t, a.feet.z - r.start.z - dz * t) < r.width * .5F;
                }
            }
            check(!road, who + ": off the roads");
            check(!ranch, who + ": not on a ranch");
            // In its town: a main town's start in the town proper (its streets reach 126 m from the middle), any
            // other within 200 m of its middle.
            for (const auto& town : region.settlements())
                if (town.id == a.town) {
                    const float from = std::hypot(a.feet.x - town.center.x, a.feet.z - town.center.z);
                    check(from <= (mains.contains(a.town) ? 100.0F : 205.0F), who + ": in its town (" + std::to_string(from) + " m from the middle)");
                }
            // Not inside or under a building.
            for (const auto& town : region.settlements())
                for (const auto& b : town.assets) {
                    if (b.model_path.empty() || !b.collision || b.type == world::AssetType::Tree || b.size.y < 2.2F || !b.vehicle.definition.empty()) continue;
                    const float dx = a.feet.x - b.position.x, dz = a.feet.z - b.position.z, r = b.rotation_y * DEG2RAD;
                    const float lx = dx * std::cos(r) - dz * std::sin(r), lz = dx * std::sin(r) + dz * std::cos(r);
                    check(!(std::abs(lx) < b.size.x * .5F && std::abs(lz) < b.size.z * .5F && a.feet.y < b.position.y + b.size.y),
                          who + ": not in " + b.id);
                }
        }
    }
    check(first_towns.size() > 1, "the seed shuffles which town slot 0 gets");
    if (failures) return 1;
    std::printf("%d seeds x %d players: every one in a town of their own, on open ground\n", seeds, slots);
    return 0;
}
