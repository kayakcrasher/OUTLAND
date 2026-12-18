// CombatWorld's segment index must give exactly the full scan's answer: the same hit kind,
// fraction, point and normal for every line, on the real island - short sight lines between
// people, long shots, vertical lines, lines off the map - and it must follow edits made in place.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/engine/render/FrameBench.hpp"
#include "outland/game/combat/CombatWorld.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>

using namespace outland;
using game::combat::BulletHit;
using game::combat::CombatWorld;

namespace {
void check(bool condition, const std::string& message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}
bool same(const BulletHit& a, const BulletHit& b) {
    return a.kind == b.kind && a.fraction == b.fraction && a.target == b.target &&
           a.position.x == b.position.x && a.position.y == b.position.y && a.position.z == b.position.z &&
           a.normal.x == b.normal.x && a.normal.y == b.normal.y && a.normal.z == b.normal.z;
}
}

int main() {
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    world::physics::MeshCollisionLibrary::preload(region);

    CombatWorld indexed(region), full(region);
    indexed.set_training_range(false); full.set_training_range(false);
    full.set_exhaustive(true);
    check(indexed.indexed_entries() > 1000, "the island's buildings and assets are indexed");

    // Lines near things: start beside a random building or asset, at body heights.
    std::vector<Vector3> anchors;
    for (const auto& town : region.settlements()) {
        for (const auto& b : town.buildings) anchors.push_back(b.position);
        for (const auto& a : town.assets) if (a.collision) anchors.push_back(a.position);
    }
    check(anchors.size() > 500, "anchors");
    std::mt19937 rng(1946);
    std::uniform_real_distribution<float> unit(-1, 1), height(.2F, 6), angle(0, 6.2831853F);
    int lines = 0, hits = 0;
    double indexed_ms = 0, full_ms = 0;
    const auto compare = [&](Vector3 a, Vector3 b, const char* what) {
        const auto t0 = std::chrono::steady_clock::now();
        const auto x = indexed.trace_segment(a, b, false, false, false);
        const auto t1 = std::chrono::steady_clock::now();
        const auto y = full.trace_segment(a, b, false, false, false);
        const auto t2 = std::chrono::steady_clock::now();
        indexed_ms += std::chrono::duration<double, std::milli>(t1 - t0).count();
        full_ms += std::chrono::duration<double, std::milli>(t2 - t1).count();
        ++lines; hits += x.hit() && x.kind != game::combat::HitKind::Ground;
        if (!same(x, y)) {
            std::cerr << what << " from " << a.x << ',' << a.y << ',' << a.z << " to " << b.x << ',' << b.y << ',' << b.z
                      << ": indexed kind " << static_cast<int>(x.kind) << " f " << x.fraction
                      << ", full kind " << static_cast<int>(y.kind) << " f " << y.fraction << '\n';
            check(false, "indexed trace matches the full scan");
        }
    };
    for (int i = 0; i < 4000; ++i) {
        const Vector3 anchor = anchors[rng() % anchors.size()];
        const float ground = world::terrain::TerrainHeight::sample(anchor.x, anchor.z);
        const Vector3 a{anchor.x + unit(rng) * 25, ground + height(rng), anchor.z + unit(rng) * 25};
        const float heading = angle(rng);
        const float reach = i % 10 == 0 ? 500.0F : i % 3 == 0 ? 80.0F : 25.0F;   // shots, sight, talk
        const Vector3 b{a.x + std::cos(heading) * reach, a.y + unit(rng) * 4, a.z + std::sin(heading) * reach};
        compare(a, b, "line");
    }
    // Straight down and straight up through roofs; axis-aligned lines along cell edges.
    for (int i = 0; i < 300; ++i) {
        const Vector3 anchor = anchors[rng() % anchors.size()];
        const float ground = world::terrain::TerrainHeight::sample(anchor.x, anchor.z);
        compare({anchor.x + unit(rng), ground + 30, anchor.z + unit(rng)}, {anchor.x + unit(rng) * .01F, ground - 1, anchor.z}, "down");
        compare({anchor.x, ground + 1.5F, anchor.z}, {anchor.x, ground + 40, anchor.z}, "up");
        const float edge = std::round(anchor.x / 16) * 16;
        compare({edge, ground + 1.2F, anchor.z - 60}, {edge, ground + 1.2F, anchor.z + 60}, "edge");
    }
    // Far off the island and a zero-length line.
    compare({-20000, 5, -20000}, {-19000, 5, -19500}, "off map");
    compare(anchors[0], anchors[0], "zero length");
    std::cout << lines << " lines, " << hits << " hit buildings/assets; indexed " << indexed_ms << " ms, full scan " << full_ms << " ms\n";
    check(hits > 300, "the sample lines do meet buildings and assets");
    check(indexed_ms < full_ms, "the index is quicker than the full scan");

    // Moved in place (no vector change, no invalidate_index): within eight frames' update() it is noticed.
    {
        auto& towns = region.runtime_settlements();
        world::WorldAsset* moved = nullptr;
        for (auto& town : towns) for (auto& a : town.assets)
            if (!moved && a.collision && a.vehicle.definition.empty() && a.size.x > 1 && a.size.z > 1 && !a.model_path.empty()) moved = &a;
        check(moved != nullptr, "an asset to move");
        const Vector3 was = moved->position;
        moved->position = {was.x + 300, was.y, was.z + 300};
        // (Checked a slice a frame: within eight frames, and one trace a frame to run the check.)
        for (int frame = 0; frame < 9; ++frame) {indexed.update(1.0F / 60, false); (void)indexed.trace_segment(was, was, false, false, false);}
        const float ground = world::terrain::TerrainHeight::sample(moved->position.x, moved->position.z);
        for (float dz = -2; dz <= 2; dz += .25F) {
            const Vector3 a{moved->position.x - 30, ground + 1, moved->position.z + dz}, b{moved->position.x + 30, ground + 1, moved->position.z + dz};
            compare(a, b, "moved asset");
        }
        moved->position = was;
        for (int frame = 0; frame < 9; ++frame) {indexed.update(1.0F / 60, false); (void)indexed.trace_segment(was, was, false, false, false);}
        compare({was.x - 30, was.y + 1, was.z}, {was.x + 30, was.y + 1, was.z}, "moved back");
    }
    // A building added (the vector grows): rebuilt at once.
    {
        auto& town = region.runtime_settlements().front();
        world::Building b = town.buildings.empty() ? world::Building{} : town.buildings.front();
        b.position = {3000, 0, 3000}; b.size = {10, 6, 8}; b.rotation_y = 0; b.id = "trace_index_test";
        town.buildings.push_back(b);
        const float ground = world::terrain::TerrainHeight::sample(3000, 3000);
        compare({2980, ground + 2, 3000}, {3020, ground + 2, 3000}, "added building");
        check(indexed.trace_segment({2980, ground + 2, 3000}, {3020, ground + 2, 3000}, false, false, false).kind == game::combat::HitKind::Building,
              "the added building stops the line");
    }

    // FrameBench's percentile report.
    {
        auto bench = engine::FrameBench::for_test(1, 2);
        check(!bench.recording(), "not recording before start");
        bench.start();
        std::array<double, engine::FrameBench::stage_count> stages{1, 2, 3, 4, 5, 6};
        for (int i = 0; i < 60; ++i) bench.frame(1.0 / 60, stages);   // warm-up second
        check(bench.samples() == 0 && bench.recording(), "warm-up not recorded");
        for (int i = 0; i < 200 && !bench.finished(); ++i) bench.frame(i == 50 ? .1 : 1.0 / 60, stages);
        check(bench.finished(), "finishes after its seconds");
        const auto f = bench.frame_stats();
        check(f.max > 99 && f.p50 > 16 && f.p50 < 17.5, "frame percentiles");
        check(bench.stage_stats(3).mean == 4, "stage mean");
        check(bench.report("test").find("1% low fps") != std::string::npos, "report");
    }
    std::cout << "trace index: all checks passed\n";
    return 0;
}
