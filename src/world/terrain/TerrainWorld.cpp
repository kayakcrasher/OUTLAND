#ifdef OUTLAND_HIGHLANDS
#include "outland/world/highlands/Tracks.hpp"
#endif
#ifdef OUTLAND_FORA_HAVENO
#include "outland/world/fora_haveno/Town.hpp"
#endif
#include "outland/engine/render/ViewFrustum.hpp"
#include "outland/world/terrain/TerrainWorld.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include "outland/world/MountainRoad.hpp"
#include "outland/world/Backroads.hpp"
#include "outland/world/SovagejoCounty.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_set>

namespace outland::world::terrain {
TerrainWorld::TerrainWorld() { build_initial_region(); }
int TerrainWorld::resolution_for(int chunk_x, int chunk_z, int ring) {
    if (ring > kRadius) return kFarResolution;
    if (!TerrainHeight::coastal_layout()) return kResolution;
    // The chunks a highway's roadbed and its banks reach (within 45 m of its line), an
    // interchange's (its roundabout and slip roads) and La Ringo's pads.
    static const std::unordered_set<long long> roads = [] {
        std::unordered_set<long long> out;
        const auto key = [](int x, int z) { return (static_cast<long long>(x) << 32) ^ static_cast<unsigned>(z); };
        const auto mark = [&](float px, float pz, float reach) {
            for (int x = static_cast<int>(std::floor((px - reach) / kChunkSize)); x <= static_cast<int>(std::floor((px + reach) / kChunkSize)); ++x)
                for (int z = static_cast<int>(std::floor((pz - reach) / kChunkSize)); z <= static_cast<int>(std::floor((pz + reach) / kChunkSize)); ++z)
                    out.insert(key(x, z));
        };
        for (const auto& line : highways::lines())
            for (std::size_t i = 0; i < line.points.size(); ++i) {
                if (!line.loop && i + 1 == line.points.size()) {mark(line.points[i].x, line.points[i].z, 45); break;}
                const Vector3 a = line.points[i], b = line.points[(i + 1) % line.points.size()];
                const float length = std::hypot(b.x - a.x, b.z - a.z);
                for (float t = 0; t < std::max(length, .01F); t += 16) mark(a.x + (b.x - a.x) * t / length, a.z + (b.z - a.z) * t / length, 45);
            }
        for (const auto& x : highways::interchanges()) {
            for (const auto& slip : x.slips) for (const auto& p : slip.points) mark(p.x, p.z, 45);
            mark(x.at.x, x.at.z, highways::roundabout_pad + 30);
        }
        for (const auto& rest : highways::rest_areas()) mark(rest.centre.x, rest.centre.z, highways::rest_area_flat + highways::rest_area_blend);
        // Sovaĝa Monto's road, its pullouts and Supra Sovaĝejo: the cuttings and banks beside them.
        for (const auto& p : mountain::road().points) mark(p.x, p.z, mountain::bed_half + mountain::pullout_bench + 30);
        mark(mountain::hamlet().centre.x, mountain::hamlet().centre.z, mountain::hamlet_flat + mountain::hamlet_blend);
        // Altverdo's backroads and Sovaĝejo's country tracks: cut and filled to a level bed too (and their homes' pads), so
        // on the coarser grid the banks beside them reached in over the track.
        for (const auto& track : backroads::tracks())
            for (std::size_t i = 0; i < track.points.size(); i += 4) mark(track.points[i].x, track.points[i].z, backroads::bed_half + 20);
        for (const auto& track : county::tracks())
            for (std::size_t i = 0; i < track.points.size(); i += 4) mark(track.points[i].x, track.points[i].z, county::bed_half + 20);
#ifdef OUTLAND_HIGHLANDS
        for (const auto& track : highlands::tracks())
            for (std::size_t i = 0; i < track.points.size(); i += 5) mark(track.points[i].x, track.points[i].z, highlands::bed_half + 20);
        for (const auto& site : highlands::sites()) mark(site.centre.x, site.centre.z, site.flat + site.blend);
#endif
#ifdef OUTLAND_FORA_HAVENO
        for (const float x : {-75.0F, 0.0F, 75.0F}) for (const float z : {0.0F, 70.0F, 140.0F}) {const auto p = fora_haveno::at(x, z); mark(p.x, p.z, 60);}
#endif
        for (const auto& site : backroads::sites()) mark(site.centre.x, site.centre.z, site.flat + site.blend);
        for (const auto& site : county::sites()) mark(site.centre.x, site.centre.z, site.flat + site.blend);
        mark(county::village().centre.x, county::village().centre.z, county::village().flat + county::village().blend + 40);
        return out;
    }();
    return roads.contains((static_cast<long long>(chunk_x) << 32) ^ static_cast<unsigned>(chunk_z)) ? kRoadResolution : kResolution;
}
void TerrainWorld::build_initial_region() {
    chunks_.clear();
    coastal_layout_ = TerrainHeight::coastal_layout();
    paving_ = TerrainChunk::paving_revision();
    // Startup and teleports use the same bounded nearest-first streaming queue.
    update({0,0,0});
}
void TerrainWorld::update(Vector3 position) {
    if (!std::isfinite(position.x) || !std::isfinite(position.z))
        return;
    const double cx = std::floor(static_cast<double>(position.x) / kChunkSize),
                 cz = std::floor(static_cast<double>(position.z) / kChunkSize);
    constexpr double limit = static_cast<double>(std::numeric_limits<int>::max()) - far_radius - 1;
    if (std::abs(cx) > limit || std::abs(cz) > limit)
        return;
    const int x = static_cast<int>(cx), z = static_cast<int>(cz);
    const bool geography_changed = coastal_layout_ != TerrainHeight::coastal_layout() || paving_ != TerrainChunk::paving_revision();
    const std::size_t wanted = static_cast<std::size_t>((2 * radius_ + 1) * (2 * radius_ + 1));
    // A chunk the driver would not take is tried again now and then (not every frame: a driver
    // that keeps refusing must not cost a rebuild a frame).
    if (++updates_ % 90 == 0) std::erase_if(chunks_, [](const auto& c) { return !c->loaded(); });
    if (x == center_x_ && z == center_z_ && !geography_changed && complete_ && chunks_.size() == wanted)
        return;
    if (geography_changed) {
        chunks_.clear();
        coastal_layout_ = TerrainHeight::coastal_layout();
        paving_ = TerrainChunk::paving_revision();
    }
    center_x_ = x;
    center_z_ = z;
    complete_ = false;
    // Out of range. (One built coarse for a far ring that is now near is built again below, and stands
    // until its finer one is ready: taken away first, the land had holes for a few frames at every
    // chunk's edge, a flicker of whole fields - BUG-046.)
    std::erase_if(chunks_, [&](const auto &c) {
        return std::max(std::abs(static_cast<double>(c->chunk_x()) - x), std::abs(static_cast<double>(c->chunk_z()) - z)) > radius_;
    });
    int built=0;
    for(int ring=0;ring<=radius_;++ring)
        for(int dz=-ring;dz<=ring;++dz) for(int dx=-ring;dx<=ring;++dx) {
            if(std::max(std::abs(dx),std::abs(dz))!=ring) continue;
            const int ix=x+dx,iz=z+dz;
            const auto found=std::find_if(chunks_.begin(),chunks_.end(),[&](const auto& c){return c->chunk_x()==ix && c->chunk_z()==iz;});
            if(found!=chunks_.end() && (ring>kRadius || (*found)->resolution()==resolution_for(ix,iz,ring))) continue;
            auto chunk=std::make_unique<TerrainChunk>(ix,iz,kChunkSize,resolution_for(ix,iz,ring));
            if(found!=chunks_.end()) *found=std::move(chunk);
            else chunks_.push_back(std::move(chunk));
            if(++built>=build_budget) return;
        }
    complete_=true;
}
bool TerrainWorld::settled(Vector3 position) const {
    return complete_ && static_cast<int>(std::floor(position.x / kChunkSize)) == center_x_ && static_cast<int>(std::floor(position.z / kChunkSize)) == center_z_ &&
           chunks_.size() == static_cast<std::size_t>((2 * radius_ + 1) * (2 * radius_ + 1));
}
void TerrainWorld::draw(const engine::ViewFrustum* view) const {
    // Culled by the land each chunk really holds (its lowest to highest point), not a sphere at
    // sea level: a chunk up on high ground next to the camera stays in view.
    for (const auto &c : chunks_) {
        const float half = (c->max_height() - c->min_height()) * .5F;
        const Vector3 centre{(c->chunk_x() + .5F) * kChunkSize, c->min_height() + half, (c->chunk_z() + .5F) * kChunkSize};
        if (!view || view->sphere(centre, std::sqrt(2 * (kChunkSize * .5F) * (kChunkSize * .5F) + half * half) + 2)) c->draw();
    }
    if (TerrainHeight::coastal_layout()) {
        // Opaque ocean tiles only near the shore; use the same streamed footprint.
        for (const auto &c : chunks_) {
            const float x = c->chunk_x() * kChunkSize, z = c->chunk_z() * kChunkSize;
            if (std::hypot(x + kChunkSize * .5F, z + kChunkSize * .5F) > 1800)
                DrawPlane({x + kChunkSize * .5F, layout::sea_level, z + kChunkSize * .5F},
                          {kChunkSize, kChunkSize}, {45, 104, 139, 255});
        }
    }
}
void TerrainWorld::rebuild_area(float min_x, float min_z, float max_x, float max_z) {
    // A chunk's shading reads one grid step past its edge: a margin catches the neighbours.
    min_x -= 4; min_z -= 4; max_x += 4; max_z += 4;
    for (auto& c : chunks_) {
        const float x0 = c->chunk_x() * c->size(), z0 = c->chunk_z() * c->size();
        if (x0 > max_x || z0 > max_z || x0 + c->size() < min_x || z0 + c->size() < min_z) continue;
        c = std::make_unique<TerrainChunk>(c->chunk_x(), c->chunk_z(), c->size(), c->resolution());
    }
}
float TerrainWorld::height_at(float x, float z) const { return TerrainHeight::sample(x, z); }
int TerrainWorld::chunk_count() const { return static_cast<int>(chunks_.size()); }
} // namespace outland::world::terrain
