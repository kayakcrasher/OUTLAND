// The fishing company's yards on the island as the game builds it (docs/fish-yards.md): everything put
// up on free ground, the boss under a roof with a way to them on foot, and the quay, the jetty and the
// lane still open.
#include "../../support/InstalledWorld.hpp"
#include "outland/game/fishing_company/Yards.hpp"
#include "outland/world/fish_yards/FishYards.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdio>
using namespace outland;
using Collision = world::physics::WorldCollision;
namespace yards = world::fish_yards;
namespace {
int failed = 0;
void check(bool ok, const std::string& what, float a = 0, float b = 0) { if (!ok) {++failed; std::printf("FAIL: %s (%.2f %.2f)\n", what.c_str(), a, b);} }
}
int main() {
    SetTraceLogLevel(LOG_WARNING);
    world::physics::MeshCollisionLibrary::add_root(".");
    world::VerdaRegion region(true);
    check(test::load_installed_world(region, "."), "the map");
#ifndef OUTLAND_FISH_YARDS
    const auto up = yards::install(region);
    check(up.models == 7 && up.missing == 0, "seven pieces, on free ground", static_cast<float>(up.models), static_cast<float>(up.missing));
#endif
    check(yards::install(region).models == 0, "put up once");
    int pieces = 0;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        if (!a.id.starts_with("fish_yard_")) continue;
        ++pieces;
        const auto* mesh = world::physics::MeshCollisionLibrary::get(a.model_path);
        check(mesh != nullptr, a.model_path);
        if (mesh) check(std::abs(mesh->max.x - mesh->min.x - a.size.x) < .03F && std::abs(mesh->max.y - mesh->min.y - a.size.y) < .03F && std::abs(mesh->max.z - mesh->min.z - a.size.z) < .03F,
                        a.model_path + ": its size", mesh->max.x - mesh->min.x, mesh->max.z - mesh->min.z);
    }
    check(pieces == 7, "all seven stand", static_cast<float>(pieces));

    const auto floor_at = [&](Vector3 p) {
        p.y = std::max(p.y, world::terrain::TerrainHeight::sample(p.x, p.z)) + 1.5F;
        p.y = Collision::ground_height(p, p.y, region);
        return p;
    };
    const auto walk = [&](std::vector<Vector2> way, const std::string& what) {
        Vector3 p = floor_at({way[0].x, world::layout::sea_level + 3, way[0].y});
        for (const Vector2 to : way) {
            int step = 0;
            for (; step < 2500 && std::hypot(to.x - p.x, to.y - p.z) > .1F; ++step) {
                const float d = std::hypot(to.x - p.x, to.y - p.z);
                p = Collision::resolve_body_movement(p, {p.x + (to.x - p.x) / d * .05F, p.y, p.z + (to.y - p.z) / d * .05F}, p.y, region, .35F);
                p.y = Collision::ground_height(p, p.y, region);
            }
            if (step >= 2500) {check(false, what + ": stopped on the way to", to.x, to.y); return;}
        }
    };
    for (const auto& yard : game::fishing_company::yards) {
        const std::string town(yard.town);
        const auto boss = floor_at(yard.boss), drop = floor_at(yard.drop);
        const float roof = Collision::ground_height({boss.x, boss.y + 12, boss.z}, boss.y + 12, region);
        check(roof > boss.y + 3, town + ": the boss is under a roof", roof - boss.y);
        for (const float dx : {-.8F, .8F}) check(!Collision::body_blocked({boss.x + dx, boss.y, boss.z}, boss.y, region, .4F), town + ": room to talk to them");
        check(drop.y > world::layout::sea_level + 2, town + ": the load comes ashore on something", drop.y);
    }
    // Suda Haveno: from the lane, round the hall, to the boss; along the quay's edge; out on the jetty.
    walk({{277, 2110}, {273, 2118}, {273, 2131}, {288, 2131}, {290.1F, 2127.6F}, {290.1F, 2126.9F}}, "from the lane to the boss at Suda Haveno");
    walk({{290.1F, 2126.9F}, {291.6F, 2123.5F}, {286.6F, 2121}}, "about the hall at Suda Haveno");
    walk({{244, 2136.6F}, {278.6F, 2136.6F}, {279, 2134.5F}, {283, 2134.5F}, {289, 2137.4F}, {289, 2141.5F}, {287, 2142.5F}, {287, 2150}}, "along the quay and out on its jetty");
    walk({{300.6F, 2112}, {300.6F, 2132}, {290, 2132}}, "round the hall's far end");
    // Porto Luma: from the lot over the quay to the boss; out on the fishers' jetty past the crane.
    walk({{2214, -360}, {2217, -347}, {2228.4F, -344.4F}, {2228.4F, -341.4F}}, "from the lot to the boss at Porto Luma");
    walk({{2228.4F, -341.4F}, {2230, -338.5F}, {2234.5F, -338}}, "about the hall at Porto Luma");
    walk({{2234, -354}, {2237, -355.9F}, {2242.6F, -355.9F}, {2242.6F, -359.6F}, {2264, -359.5F}, {2274, -360.5F}, {2281, -360.5F}}, "past the stall and out along the fishers' jetty");
    if (failed) {std::printf("%d failed\n", failed); return 1;}
    std::puts("fish yard tests passed");
}
