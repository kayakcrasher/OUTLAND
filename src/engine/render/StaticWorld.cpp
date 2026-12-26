#ifdef OUTLAND_DRIVEWAYS
#include "outland/world/driveways/Driveways.hpp"
#endif
#include "outland/engine/render/StaticWorld.hpp"
#include "outland/engine/render/ViewFrustum.hpp"
#include "outland/engine/render/HighwayRender.hpp"
#include "outland/engine/render/WorldShading.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/RegionGeometry.hpp"
#include "outland/world/VerdaRegion.hpp"
#ifdef OUTLAND_COAST
#include "outland/world/insulo/Insulo.hpp"
#endif
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace outland::engine {
namespace {
constexpr float tree_cell = 48;
constexpr int road_chunk = 64; // 2 m segments: 128 m of road
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
bool plain(world::RoadType type) { return type == world::RoadType::Dirt || type == world::RoadType::Gravel || type == world::RoadType::Asphalt; }
// Each end of a plain road (dirt, gravel or asphalt) that meets another plain road's end at an
// angle gets a joint disc, so bends and corners are filled instead of notched.
std::map<std::pair<std::size_t, std::size_t>, unsigned> road_joints(const std::vector<world::Settlement>& towns) {
    struct End { Vector3 at; Vector3 out; std::size_t town, road; unsigned bit; };
    std::map<std::pair<int, int>, std::vector<End>> cells;
    const auto key = [](Vector3 p) { return std::make_pair(static_cast<int>(std::floor(p.x)), static_cast<int>(std::floor(p.z))); };
    for (std::size_t t = 0; t < towns.size(); ++t)
        for (std::size_t r = 0; r < towns[t].roads.size(); ++r) {
            const auto& road = towns[t].roads[r];
            const float length = flat(road.start, road.end);
            if (!plain(road.type) || length < .01F || road.width <= 0) continue;
            const Vector3 along{(road.end.x - road.start.x) / length, 0, (road.end.z - road.start.z) / length};
            cells[key(road.start)].push_back({road.start, Vector3Negate(along), t, r, world::geometry::road_joint_start});
            cells[key(road.end)].push_back({road.end, along, t, r, world::geometry::road_joint_end});
        }
    std::map<std::pair<std::size_t, std::size_t>, unsigned> joints;
    for (const auto& [cell, ends] : cells)
        for (const auto& end : ends)
            for (int dx = -1; dx <= 1; ++dx)
                for (int dz = -1; dz <= 1; ++dz) {
                    const auto found = cells.find({cell.first + dx, cell.second + dz});
                    if (found == cells.end()) continue;
                    for (const auto& other : found->second) {
                        if ((other.town == end.town && other.road == end.road) || flat(other.at, end.at) > .75F) continue;
                        // Running straight on (the other road leaves exactly opposite) leaves no gap.
                        // (Only exactly: a bend of a degree or two still opens a hairline of grass
                        // across a 5 m track, and the county's tracks are full of those.)
                        if (Vector3DotProduct(end.out, other.out) < -.99999F) continue;
                        joints[{end.town, end.road}] |= end.bit;
                    }
                }
    return joints;
}
}

void StaticWorld::invalidate() {
    buildings_.clear(); trees_.clear(); roads_.clear(); aprons_.clear();
    indexed_ = false;
}

void StaticWorld::index(const world::VerdaRegion& region) {
    invalidate();
    const auto& towns = region.settlements();
    std::map<std::pair<int, int>, std::size_t> cells;
    const auto joints = road_joints(towns);
    over_ = world::roads::give_way(towns);
    for (std::size_t s = 0; s < towns.size(); ++s) {
        const auto& town = towns[s];
        for (std::size_t b = 0; b < town.buildings.size(); ++b) {
            const auto& value = town.buildings[b];
            const float ground = world::terrain::TerrainHeight::sample(value.position.x, value.position.z);
            buildings_.push_back({s, b, {value.position.x, ground + value.size.y * .5F, value.position.z}, Vector3Length(value.size), {}, false});
        }
        for (const auto& asset : town.assets) {
            if (asset.type != world::AssetType::Tree || !asset.model_path.empty() || !asset.vehicle.definition.empty()) continue;
            const auto key = std::make_pair(static_cast<int>(std::floor(asset.position.x / tree_cell)), static_cast<int>(std::floor(asset.position.z / tree_cell)));
            auto found = cells.find(key);
            if (found == cells.end()) {found = cells.emplace(key, trees_.size()).first; trees_.emplace_back();}
            trees_[found->second].positions.push_back({asset.position, world::tree_kind(asset), asset.size.y});
        }
        for (std::size_t r = 0; r < town.roads.size(); ++r) {
            const auto& road = town.roads[r];
#ifdef OUTLAND_DRIVEWAYS
            // (A freight yard's way in: its apron and the lot cover it.)
            const Vector3 mid = Vector3Lerp(road.start, road.end, .3F);
            if (world::driveways::stem(road.start, road.end) && world::highways::network(region).on_apron(mid.x, mid.z)) continue;
#endif
#ifdef OUTLAND_COAST
            // (Marŝtono's bridge is its own road: none on the land and the seabed under it.)
            if (const Vector3 span = Vector3Lerp(road.start, road.end, .5F); flat(road.start, road.end) > 100 && world::insulo::on_bridge(span.x, span.y, span.z)) continue;
#endif
            const int segments = world::geometry::road_segments(road);
            for (int begin = 0; begin < segments; begin += road_chunk) {
                const int end = std::min(segments, begin + road_chunk);
                const Vector3 a = Vector3Lerp(road.start, road.end, static_cast<float>(begin) / segments);
                const Vector3 b = Vector3Lerp(road.start, road.end, static_cast<float>(end) / segments);
                Vector3 centre = Vector3Lerp(a, b, .5F);
                centre.y = world::terrain::TerrainHeight::sample(centre.x, centre.z);
                const auto joint = joints.find({s, r});
                roads_.push_back({s, r, begin, end, centre, flat(a, b) * .5F + road.width + 4, nullptr, false,
                                  joint == joints.end() ? 0U : joint->second});
            }
        }
    }
    for (auto& cell : trees_) {
        Vector3 sum{};
        for (const auto& t : cell.positions) sum = Vector3Add(sum, t.position);
        cell.centre = Vector3Scale(sum, 1.0F / static_cast<float>(cell.positions.size()));
        cell.centre.y = world::terrain::TerrainHeight::sample(cell.centre.x, cell.centre.z) + 5;
    }
    indexed_ = true;
}

void StaticWorld::draw(const world::VerdaRegion& region, Vector3 camera, const ViewFrustum* view, float reach, float road_lift) {
    reach = std::clamp(reach, 1.0F, 3.0F);
    if (!indexed_) index(region);
    draws_ = 0;
    // A few new recordings a frame, so arriving somewhere new never stalls; the rest are drawn
    // directly until their turn.
    int budget = 6;
    const auto& towns = region.settlements();
    const auto visible = [&](Vector3 centre, float radius) { return !view || view->sphere(centre, radius); };
    // Roads: the same 340 m reach as before.
    const bool lifted = road_lift > 0;
    if (lifted) { rlDrawRenderBatchActive(); rlPushMatrix(); rlTranslatef(0, road_lift, 0); }
    const auto& highways = world::highways::network(region);
    rlDrawRenderBatchActive();
    render::shading_surface_begin();
    for (auto& chunk : roads_) {
        if (chunk.settlement >= towns.size() || chunk.index >= towns[chunk.settlement].roads.size()) continue;
        if (flat(chunk.centre, camera) > 340 * reach + chunk.radius || !visible(chunk.centre, chunk.radius)) continue;
        const auto& road = towns[chunk.settlement].roads[chunk.index];
        const auto* highway = highways.info(chunk.settlement, chunk.index);
        const auto draw_road = [&] {
            if (highway) highway::draw(road, *highway, chunk.begin, chunk.end);
            else if (road.type == world::RoadType::Ramp || road.type == world::RoadType::Roundabout) highway::draw_link(road, chunk.begin, chunk.end, highways.rails(chunk.settlement, chunk.index));
#ifdef OUTLAND_COAST
            else if (world::insulo::is_mouth(road.start, road.end)) highway::draw_mouth(road, chunk.begin, chunk.end);
#endif
            else {
                const auto over = over_.find({chunk.settlement, chunk.index});
                world::geometry::road(road, chunk.begin, chunk.end, chunk.joints, over == over_.end() ? nullptr : &over->second);
            }
        };
        // Never record while lifted: rlgl bakes the current transform into the vertices, and the
        // lift would stay in the road mesh for good (roads floating metres up after the drop).
        if (chunk.failed || (!chunk.mesh && (budget <= 0 || lifted))) {draw_road(); continue;}
        if (!chunk.mesh) {
            --budget;
            chunk.mesh = std::make_unique<RecordedGeometry>();
            chunk.failed = !recorder_.record(draw_road, *chunk.mesh);
            continue; // recording drew it this frame
        }
        chunk.mesh->draw(true); ++draws_;
    }
    // The aprons, each recorded like a stretch of road (they lie on the land: many samples of it).
    if (aprons_.size() != highways.aprons().size()) {aprons_.clear(); aprons_.resize(highways.aprons().size());}
    for (std::size_t i = 0; i < aprons_.size(); ++i) {
        const auto& apron = highways.aprons()[i];
        auto& chunk = aprons_[i];
        Vector3 centre = Vector3Lerp(apron.lot_left, apron.road_right, .5F);
        centre.y = apron.lot_y;
        const float radius = flat(apron.lot_left, apron.road_right) * .5F + apron.lot_depth + 4;
        if (flat(centre, camera) > 340 * reach || !visible(centre, radius)) continue;
        const auto draw_apron = [&] { highway::draw_apron(apron); };
        if (chunk.failed || (!chunk.mesh && (budget <= 0 || lifted))) {draw_apron(); continue;}
        if (!chunk.mesh) {
            --budget;
            chunk.mesh = std::make_unique<RecordedGeometry>();
            chunk.failed = !recorder_.record(draw_apron, *chunk.mesh);
            continue;
        }
        chunk.mesh->draw(true); ++draws_;
    }
    rlDrawRenderBatchActive();
    render::shading_surface_end();
    if (lifted) { rlDrawRenderBatchActive(); rlPopMatrix(); }
    // Houses within 320 m; full detail within 90 m.
    for (auto& house : buildings_) {
        if (house.settlement >= towns.size() || house.index >= towns[house.settlement].buildings.size()) continue;
        const float distance = flat(house.centre, camera);
        if (distance > 320 * reach || !visible(house.centre, house.radius)) continue;
        const auto& value = towns[house.settlement].buildings[house.index];
        const bool detailed = distance < 90;
        if (detailed) world::geometry::building_door(value);   // live: doors swing
        auto& lod = house.lods[detailed ? 0 : 1];
        if (house.failed || (!lod && budget <= 0)) {world::geometry::building(value, detailed); continue;}
        if (!lod) {
            --budget;
            lod = std::make_unique<RecordedGeometry>();
            house.failed = !recorder_.record([&] {world::geometry::building(value, detailed);}, *lod);
            continue;
        }
        lod->draw(); ++draws_;
    }
    // Street trees by 48 m patch: within 260 m, three levels of detail by the patch's distance.
    for (auto& cell : trees_) {
        const float distance = flat(cell.centre, camera);
        if (distance > 260 * reach + tree_cell || !visible(cell.centre, tree_cell)) continue;
        const int lod = distance < 65 ? 0 : distance < 140 ? 1 : 2;
        auto& mesh = cell.lods[static_cast<std::size_t>(lod)];
        if (cell.failed || (!mesh && budget <= 0)) {for (const auto& t : cell.positions) world::geometry::tree(t.position, lod, t.kind, t.height); continue;}
        if (!mesh) {
            --budget;
            mesh = std::make_unique<RecordedGeometry>();
            cell.failed = !recorder_.record([&] {for (const auto& t : cell.positions) world::geometry::tree(t.position, lod, t.kind, t.height);}, *mesh);
            continue;
        }
        mesh->draw(); ++draws_;
    }
}
}
