// The town pavements and the street lamps of the whole map, as the game loads it (docs/pavements.md).
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/driveways/Lamps.hpp"
#include "outland/world/grade/Street.hpp"
#include "outland/world/pavements/Pavements.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/quay/Approach.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/sidewalks/Paving.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <chrono>
#include <cassert>
#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include <vector>

using namespace outland::world;

namespace {
float length_of(const WorldAsset& a) {
    const auto& m = a.model_path;
    return m.ends_with("/sidewalk_strip_8.glb") ? 8.0F : m.ends_with("/sidewalk_strip_4.glb") ? 4.0F : m == "assets/sidewalks/three.glb" ? 3.0F :
           m == "assets/sidewalks/short.glb" ? 1.5F : m == "assets/sidewalks/one.glb" ? 1.0F : 0.0F;
}
bool lamp(const WorldAsset& a) { return a.model_path.find("Traffic lights/street_light") != std::string::npos; }
// How far off the nearest street (negative: on it).
float off_street(const VerdaRegion& region, float x, float z, bool highways = true) {
    float best = 1e9F;
    for (const auto& town : region.settlements()) for (const auto& r : town.roads) {
        if (!highways && r.type == RoadType::Highway) continue;
        const float dx = r.end.x - r.start.x, dz = r.end.z - r.start.z, l = std::hypot(dx, dz);
        if (l < .1F) continue;
        const float px = x - r.start.x, pz = z - r.start.z, t = (px * dx + pz * dz) / l, side = std::abs(pz * dx - px * dz) / l - r.width * .5F, past = std::max(-t, t - l);
        best = std::min(best, side > 0 && past > 0 ? std::hypot(side, past) : std::max(side, past));
    }
    return best;
}
struct Sums { int across{0}, over_street{0}, by_street{0}, off_ground{0}; };
Sums look_at_lamps(const VerdaRegion& region, bool ground) {
    Sums s;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        if (!lamp(a)) continue;
        const float yaw = a.rotation_y * DEG2RAD, c = std::cos(yaw), n = -std::sin(yaw);
        const float foot_x = a.position.x - c * .677F, foot_z = a.position.z - n * .677F, foot = off_street(region, foot_x, foot_z);
        if (foot < 0 || foot > 2.5F) continue;   // (a median's pair; a yard's own lamp)
        ++s.by_street;
        const float tip = off_street(region, a.position.x + c * 1.03F, a.position.z + n * 1.03F);
        if (tip < foot - .5F) ++s.over_street;
        else ++s.across;
        if (!ground) continue;
        const float land = terrain::TerrainHeight::sample(foot_x, foot_z);
        if (std::abs(physics::WorldCollision::ground_height({foot_x, land + .5F, foot_z}, land + .5F, region) - a.position.y) > .08F) {
            ++s.off_ground;
            std::cout << "  lamp off its ground at " << foot_x << ", " << foot_z << '\n';
        }
    }
    return s;
}
}

int main() {
    std::cout << std::unitbuf;
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    if (!outland::creator::CreatorMapIO::load(region, "maps/verda_world.map")) return 1;
    sidewalks::install(region);
    grade::install(region);
    quay::install(region);
    driveways::install(region);
    const auto before = look_at_lamps(region, false);

    const auto started = std::chrono::steady_clock::now();
    const auto report = pavements::install(region);
    std::cout << "install: " << std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count() << " s, filled " << report.filled << " tiles\n";
    std::cout << "laid " << report.laid << ", lifted " << report.lifted << ", fences " << report.fences << ", lamps turned " << report.turned
              << ", moved " << report.moved << ", stood " << report.stood << '\n';
    assert(report.laid > 0 && report.fences > 0 && report.turned > 0);

    // The lamps: every one by a street reaches out over it, and stands on the ground.
    const auto after = look_at_lamps(region, true);
    std::cout << "lamps by a street " << after.by_street << ", over it " << before.over_street << " -> " << after.over_street << '\n';
    assert(before.across > 300);
    assert(after.by_street > 800 && after.across == 0 && after.off_ground == 0);

    // The pavements: on the land, off the streets, off the driveways, no two pieces in one place.
    const auto& network = highways::network(region);
    std::vector<const WorldAsset*> strips;
    std::set<std::string> ids;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) if (length_of(a) > 0) strips.push_back(&a);
    for (const auto* a : strips) {
        const float yaw = a->rotation_y * DEG2RAD, c = std::cos(yaw), s = std::sin(yaw), half = length_of(*a) * .5F, top = a->position.y + .65F;
        const bool fresh = a->id.starts_with("pavement_");
        if (fresh) assert(ids.insert(a->id).second);
        for (const float u : {-.9F, 0.0F, .9F}) for (const float v : {-1.0F, 0.0F, 1.0F}) {
            const float x = a->position.x + u * half * c + v * s, z = a->position.z - u * half * s + v * c;
            const float land = terrain::TerrainHeight::sample(x, z);
            if (land > top - .02F || land < top - .43F || off_street(region, x, z, false) < -.31F || network.on_apron(x, z)) {
                std::cout << a->id << " at " << x << ", " << z << ": top " << top << ", land " << land << ", street " << off_street(region, x, z, false) << '\n';
                assert(false && "a piece of pavement out of place");
            }
            if (!fresh) continue;
            for (const auto* b : strips) {
                if (b == a || std::hypot(b->position.x - x, b->position.z - z) > 6) continue;
                const float w = b->rotation_y * DEG2RAD, dx = x - b->position.x, dz = z - b->position.z;
                assert(std::abs(dx * std::cos(w) - dz * std::sin(w)) > length_of(*b) * .5F - .05F || std::abs(dx * std::sin(w) + dz * std::cos(w)) > 1.2F);
            }
        }
    }

    // Verda City's western streets: whole pavements, but for the ways in. (They were full of holes,
    // where the garden fences stood on them.)
    int holes = 0;
    for (const float z : {-168.0F, -84.0F, 84.0F, 168.0F}) for (const float side : {-1.0F, 1.0F}) for (float x = -470; x < -190; x += 1) {
        const float at = z + side * 5.25F;
        if (off_street(region, x, at) < 1.3F && off_street(region, x, at) < .9F) continue;
        if (network.on_apron(x, at) || std::abs(x + 325) < 9) continue;   // (a driveway; the railway)
        holes += std::none_of(strips.begin(), strips.end(), [&](const WorldAsset* a) { return std::hypot(a->position.x - x, a->position.z - at) < length_of(*a) * .5F + .6F; });
    }
    std::cout << "bare metres along the western streets " << holes << '\n';
    assert(holes < 45);

    // The fills (BUG-051, BUG-053, BUG-056): paving out to the edge, never over other paving.
    {
        struct Box { float x, z, c, s, hx, hz; const WorldAsset* a; };
        const auto box_of = [](const WorldAsset& a) {
            const float yaw = a.rotation_y * DEG2RAD;
            return Box{a.position.x, a.position.z, std::cos(yaw), std::sin(yaw), a.size.x * .5F, a.size.z * .5F, &a};
        };
        const auto inside = [](const Box& b, float x, float z, float margin = 0) {
            const float dx = x - b.x, dz = z - b.z;
            return std::abs(dx * b.c - dz * b.s) <= b.hx + margin && std::abs(dx * b.s + dz * b.c) <= b.hz + margin;
        };
        const auto paving_model = [&](const WorldAsset& a) {
            const std::string_view m = a.model_path;
            return length_of(a) > 0 || m.find("/ground/") != m.npos || m.starts_with("assets/sidewalks/") || m.starts_with("assets/paving-fill/") ||
                   m.starts_with("assets/grade/") || m.starts_with("assets/quay/") || m.find("_apron.glb") != m.npos || m.find("courtyard.glb") != m.npos;
        };
        std::vector<Box> paved, fills;
        for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
            if (!paving_model(a)) continue;
            paved.push_back(box_of(a));
            if (a.model_path.starts_with("assets/paving-fill/")) fills.push_back(box_of(a));
        }
        const auto covered = [&](float x, float z) {
            if (network.on_apron(x, z)) return true;
            return std::any_of(paved.begin(), paved.end(), [&](const Box& b) { return std::abs(b.x - x) < 70 && std::abs(b.z - z) < 70 && inside(b, x, z); });
        };
        std::cout << "fill tiles " << fills.size() << '\n';
        assert(fills.size() > 1500);

        // No fill tile lies over other paving (coplanar surfaces flicker) or on a street.
        int overlaps = 0, on_street = 0;
        for (const auto& f : fills) {
            for (const float u : {-.8F, 0.0F, .8F}) for (const float v : {-.8F, 0.0F, .8F}) {
                const float x = f.x + u * f.hx * f.c + v * f.hz * f.s, z = f.z - u * f.hx * f.s + v * f.hz * f.c;
                for (const auto& b : paved) if (b.a != f.a && std::abs(b.x - x) < 70 && std::abs(b.z - z) < 70 && inside(b, x, z, -.03F)) {++overlaps; break;}
                // (An edge's quarter-metre trim may lie up to 10 cm over a street's edge - it is a kerb there - and
                // no tile's middle on a street.)
                const bool trim = f.hx < .2F;
                if (off_street(region, x, z) < (u == 0 && v == 0 ? 0.0F : trim ? -.1F : -.05F)) ++on_street;
            }
        }
        std::cout << "fill points over other paving " << overlaps << ", on a street " << on_street << '\n';
        assert(overlaps == 0 && on_street == 0);

        // BUG-053, Verda Transporto's yard: round the diesel lane, in front of the hall, along the truck park.
        int bare = 0, looked = 0;
        const auto look = [&](float x, float z) { ++looked; if (!covered(x, z)) {++bare; std::cout << "  bare at " << x << ", " << z << '\n';} };
        for (float x = -617; x <= -607; x += 2) {look(x, -75.2F); look(x, -68.8F);}     // the diesel island's two sides
        for (float x = -575; x <= -545; x += 5) look(x, -73.3F);                          // between the pavement and the hall
        for (float x = -620; x <= -500; x += 10) look(x, -91.5F);                         // the truck park's verge (or a driveway)
        for (float x = -640; x <= -500; x += 20) look(x, -170);                           // behind the lots
        // BUG-056, La Levita: under every station, round its entrances, between the viaduct's legs.
        for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
            if (!a.model_path.ends_with("l_station.glb")) continue;
            const Box st = box_of(a);
            for (const float u : {-9.0F, 9.0F}) for (const float v : {-21.0F, -12.0F, 4.0F, 21.0F}) {
                const float x = st.x + u * st.c + v * st.s, z = st.z - u * st.s + v * st.c;
                if (off_street(region, x, z) >= 0) look(x, z);
            }
        }
        // The two stops out in the fields have a path to the nearest pavement (north, to z = 262).
        for (const float x : {-150.0F, 150.0F}) for (float z = 264; z <= 289; z += 2.5F) look(x, z);
        // (Roka's ironworks street, BUG-051, needs Roka's own pass: tests/unit/pavements/test_fills_installed.cpp.)
        std::cout << "fill spots looked at " << looked << ", bare " << bare << '\n';
        assert(bare == 0);

        // Front gardens keep their lawns: the houses along Okcidento's z = 98 street have grass before them.
        int lawn = 0;
        for (const float x : {-310.0F, -348.0F, -372.0F}) for (const float z : {103.0F, 104.0F}) lawn += !covered(x, z);
        assert(lawn == 6);
        // No fill inside a church: only its front, by the porch (the back three quarters of its box stay clear).
        for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
            if (a.model_path.find("/civic/church_") == std::string::npos) continue;
            const Box ch = box_of(a);
            for (const auto& f : fills) {
                const float dx = f.x - ch.x, dz = f.z - ch.z, along = dx * ch.s + dz * ch.c;
                if (std::abs(dx * ch.c - dz * ch.s) < ch.hx - 1 && along > -ch.hz * .5F && along < ch.hz - 1) {
                    std::cout << "  fill inside " << a.model_path << " at " << f.x << ", " << f.z << '\n';
                    assert(false);
                }
            }
        }
    }

    std::set<std::string> fill_ids;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) if (a.model_path.starts_with("assets/paving-fill/")) fill_ids.insert(a.id);
    const auto again = pavements::install(region);
    for (const auto& town : region.settlements()) for (const auto& a : town.assets)
        if (a.model_path.starts_with("assets/paving-fill/") && !fill_ids.contains(a.id)) std::cout << "  again laid " << a.model_path << " at " << a.position.x << ", " << a.position.z << '\n';
    std::cout << "again: laid " << again.laid << ", lifted " << again.lifted << ", fences " << again.fences << ", turned " << again.turned
              << ", moved " << again.moved << ", stood " << again.stood << ", filled " << again.filled << '\n';
    assert(again.laid == 0 && again.lifted == 0 && again.fences == 0 && again.turned == 0 && again.moved == 0 && again.stood == 0 && again.filled == 0);
    std::cout << "pavements tests passed\n";
}
