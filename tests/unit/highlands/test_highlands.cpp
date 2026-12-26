// The highlands on the island's north-west: the old land untouched, roads a car can drive all the
// way round and back, a beach, and nothing standing in the way.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/culture/Signage.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/world/highlands/Highlands.hpp"
#include "outland/world/highlands/Tracks.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include <cassert>
#include <cstdio>
#include <set>

using namespace outland::world;
namespace high = highlands;

namespace {
float land(float x, float z) { return terrain::TerrainHeight::sample(x, z); }
// Is the land here as it was before the highlands?
bool as_it_was(float x, float z) {
    for (const float h : {-60.0F, -25.0F}) if (high::raised(x, z, h) != h) return false;
    return high::graded(x, z, 5) == 5;
}
const Settlement& sovagejo(const VerdaRegion& region) {
    for (const auto& s : region.settlements()) if (s.id == "ferarbaro_sovagejo") return s;
    assert(false);
    return region.settlements().front();
}
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(outland::creator::CreatorMapIO::load(region, "maps/verda_world.map"));

    // Everything the map already had stands on the land it was built on (trees are set back on it).
    int things = 0, trees = 0, moved = 0;
    for (const auto& town : region.settlements()) {
        for (const auto& a : town.assets) {
            if (a.type == AssetType::Tree && a.model_path.empty()) {trees += !as_it_was(a.position.x, a.position.z); continue;}
            ++things;
            if (as_it_was(a.position.x, a.position.z)) continue;
            // (By the old shore: the new land may start here only where the old was higher.)
            const float baked = a.position.y - land(a.position.x, a.position.z);
            if (std::abs(baked) < (a.model_path.find("boulder_") != std::string::npos ? 1.5F : .6F)) continue;   // (boulders are bedded deep)
            std::printf("moved: %s %.0f %.0f by %.2f\n", a.id.c_str(), a.position.x, a.position.z, -baked);
            ++moved;
        }
        for (const auto& b : town.buildings) assert(as_it_was(b.position.x, b.position.z));
        for (const auto& m : town.gameplay_markers) assert(as_it_was(m.position.x, m.position.z) || std::abs(m.position.y - land(m.position.x, m.position.z)) < .2F);
        for (const auto& r : town.roads) for (const float t : {0.0F, .25F, .5F, .75F, 1.0F}) {
            const float x = r.start.x + (r.end.x - r.start.x) * t, z = r.start.z + (r.end.z - r.start.z) * t;
            assert(std::abs(high::graded(x, z, 5) - 5) < .01F && high::raised(x, z, land(x, z)) == land(x, z));
        }
    }
    std::printf("%d things, %d trees on changed ground, %d moved\n", things, trees, moved);
    assert(moved == 0 && things > 8000 && trees < 120);

    // The land: high, but Sovaĝa Monto is still the island's highest; one piece, joined to the island.
    float top = -100, monto = -100;
    int dry = 0;
    for (float z = high::box_z0; z < high::box_z1; z += 20) for (float x = high::box_x0; x < high::box_x1; x += 20) {
        const float h = land(x, z);
        const bool fresh = std::hypot(x, z) > layout::shore_radius(x, z);
        (fresh ? top : monto) = std::max(fresh ? top : monto, h);
        dry += fresh && h > layout::sea_level;
    }
    std::printf("highlands: top %.0f m (Sovaĝa Monto %.0f m), %.2f km2 of new land, %d trees to reseat\n", top, monto, dry * 400e-6, trees);
    assert(top > 150 && top < monto - 60 && dry * 400e-6 > .9);
    // Nothing changes outside the box.
    assert(high::raised(-600, -2600, 1) == 1 && high::raised(1000, 1000, 1) == 1);

    // The roads: never steep, dry, and the land really is level across them.
    assert(high::tracks().size() == high::courses.size());
    for (const auto& t : high::tracks()) {
        for (std::size_t i = 0; i < t.points.size(); ++i) {
            const auto p = t.points[i];
            assert(p.y > layout::sea_level + 1);
            if (i) assert(std::abs(p.y - t.points[i - 1].y) / (t.s[i] - t.s[i - 1]) < high::max_grade + .01F);
            // (Within a road's width of a junction, the other road's bed has its say.)
            const bool junction = t.s[i] < 25 || t.length() - t.s[i] < 25;
            bool other = false;
            for (const auto& o : high::tracks()) if (&o != &t) for (const auto& end : {o.points.front(), o.points.back()}) other |= high::apart(end, p) < 25;
            const float off = std::abs(land(p.x, p.z) - p.y);
            if (off > (junction || other ? 1.2F : .3F)) std::printf("%s at %.0f m: ground %.2f off\n", t.name, t.s[i], off);
            assert(off <= (junction || other ? 1.2F : .3F));
            const Vector3 h = t.heading(t.s[i]);
            if (!junction && !other) assert(std::abs(land(p.x - h.z * 2.6F, p.z + h.x * 2.6F) - land(p.x + h.z * 2.6F, p.z - h.x * 2.6F)) < .5F);
        }
    }

    // The beach: sand down to the water, open to the sea, with the mountains close behind.
    const auto b = high::beach;
    int sand = 0;
    for (float dx = -110; dx <= 110; dx += 5) for (float dz = -90; dz <= 60; dz += 5) {
        const float h = land(b.x + dx, b.y + dz) - layout::sea_level;
        sand += h > 0 && h < 6;
    }
    assert(sand * 25 > 6000 && land(b.x, b.y - 200) < layout::sea_level - 1);
    assert(land(b.x - 50, b.y + 330) > layout::sea_level + 90);

    const auto report = high::install(region);
    std::printf("%d roads, %d trees, %d rocks, %d homes, %d props, %d cars, %d reseated\n", report.roads, report.trees, report.rocks, report.homes, report.props, report.cars, report.reseated);
    assert(report.roads > 300 && report.trees > 800 && report.trees < 3500 && report.rocks > 60 && report.homes == 3 && report.props > 30 && report.cars == 7);
    const auto again = high::install(region);
    assert(again.roads == 0 && again.trees == 0 && again.homes == 0);
    std::set<std::string> ids;
    for (const auto& s : region.settlements()) for (const auto& a : s.assets) assert(ids.insert(a.id).second);
    const auto& town = sovagejo(region);
    for (const auto& r : town.roads) assert(r.type == RoadType::Dirt || r.type == RoadType::Gravel);
    // Every tree stands on its ground, and nothing at all stands in a road.
    for (const auto& s : region.settlements()) for (const auto& a : s.assets) {
        if (!high::in_box(a.position.x, a.position.z) || a.type == AssetType::Road) continue;
        const bool tree = a.type == AssetType::Tree && a.model_path.empty(), ours = a.id.starts_with("highlands_");
        if (tree && (ours || !as_it_was(a.position.x, a.position.z))) assert(std::abs(a.position.y - land(a.position.x, a.position.z)) < .1F);
        const float reach = tree ? .5F : ours ? std::min(a.size.x, a.size.z) * .5F + .7F : 0;
        for (const auto& t : high::tracks()) for (const auto& p : t.points) {
            if (std::hypot(p.x - a.position.x, p.z - a.position.z) > reach + high::track_width * .5F) continue;
            std::printf("in %s: %s %s at %.0f %.0f\n", t.name, a.id.c_str(), a.model_path.c_str(), a.position.x, a.position.z);
            assert(false);
        }
    }
    // A car gets everywhere, from Sovaĝejo and from the north coast, and right round.
    const roads::RoadGraph graph(region);
    for (const auto& site : high::sites()) for (const Vector3 from : {town.center, Vector3{-900, 0, -1885}}) {
        const auto route = graph.route(from, site.centre);
        assert(route.complete && route.length < 12000);
    }
    const auto& ring = high::tracks().front();
    const auto round = graph.route(ring.at(ring.length() * .45F), ring.at(ring.length() * .55F));
    assert(round.complete && round.length < ring.length() * .15F);
    // The homes have floors to stand on.
    for (const auto& m : town.gameplay_markers) {
        if (!m.id.starts_with("highlands_home_")) continue;
        const float floor = physics::WorldCollision::ground_height({m.position.x, m.position.y + .5F, m.position.z}, m.position.y + .5F, region);
        assert(std::abs(floor - m.position.y) < .6F && floor > land(m.position.x, m.position.z) + .1F);
    }
    // The trailers have their porches (their -x side) to the road, and a person walks in from there.
    int trailers = 0;
    for (const auto& a : town.assets) {
        if (!a.id.starts_with("highlands_") || a.model_path.find("/residential/trailers/") == std::string::npos) continue;
        ++trailers;
        const float r = a.rotation_y * DEG2RAD;
        const auto local = [&](float x, float z) { return Vector3{a.position.x + x * std::cos(r) + z * std::sin(r), a.position.y, a.position.z - x * std::sin(r) + z * std::cos(r)}; };
        const auto road = [&](Vector3 p) {
            float best = 1e9F;
            for (const auto& t : high::tracks()) for (const auto& q : t.points) best = std::min(best, high::apart(p, q));
            return best;
        };
        assert(road(local(-4, 0)) + 3 < road(local(4, 0)));   // (the road may pass at an angle)
        // (Up the porch steps from +z, in at the door: the way in of the pack's first four.)
        Vector3 p = local(-1.5F, 8);
        p.y = physics::WorldCollision::ground_height(p, p.y + .5F, region);
        for (const Vector3 to : {local(-1.5F, .56F), local(.25F, .56F)}) for (int step = 0; step < 300; ++step) {
            const float dx = to.x - p.x, dz = to.z - p.z, l = std::hypot(dx, dz);
            if (l < .05F) break;
            p = physics::WorldCollision::resolve_body_movement(p, {p.x + .05F * dx / l, p.y, p.z + .05F * dz / l}, p.y, region, .35F);
            p.y = physics::WorldCollision::ground_height(p, p.y, region);
        }
        const Vector3 in = local(.25F, .56F);
        std::printf("trailer at %.0f %.0f: %.2f m from its living room, floor %.2f\n", a.position.x, a.position.z, std::hypot(p.x - in.x, p.z - in.z), p.y - a.position.y);
        assert(std::hypot(p.x - in.x, p.z - in.z) < .1F && std::abs(p.y - a.position.y - .85F) < .1F);
    }
    assert(trailers == 2);
    // The boards at the turnings.
    const auto island = outland::game::life::build_island(region, nullptr);
    const auto signage = outland::game::culture::build_signage(region, island);
    int boards = 0;
    for (const auto& sign : signage.signs) if (sign.place.starts_with("altaĵo:")) {
        ++boards;
        assert(!high::near(sign.position.x, sign.position.z, -.4F));
    }
    std::printf("%d boards\n", boards);
    assert(boards == (high::courses.size() > 6 ? 10 : 9));   // (and Fora Haveno's, when it is there)
    // BUG-048: a site with a track passing close by is level with it (the west-coast trailer's yard was 13 m below the
    // track 14 m away, down a bank no car could climb).
    for (const auto& site : high::plan().sites) {
        float best = 1e9F, level = site.centre.y;
        for (const auto& t : high::plan().tracks)
            for (const auto& q : t.points)
                if (const float d = std::hypot(q.x - site.centre.x, q.z - site.centre.z); d < best) {best = d; level = q.y;}
        if (best < site.flat + 6) {
            if (std::abs(level - site.centre.y) > 1)
                std::printf("site at %.0f, %.0f: %.1f m from its track, %.1f m below it\n", site.centre.x, site.centre.z, best, level - site.centre.y);
            assert(std::abs(level - site.centre.y) <= 1);
        }
    }
    std::puts("highlands tests passed");
}
