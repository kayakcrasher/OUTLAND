#include "outland/game/lan/Starts.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace outland::game::lan {
namespace {
using world::physics::WorldCollision;
using world::terrain::TerrainHeight;

// splitmix64: a well-mixed number from the seed (the same on every machine: integers only).
std::uint64_t mix(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

template <std::size_t N> std::array<const char*, N> shuffled(const char* const (&ids)[N], std::uint64_t seed) {
    std::array<const char*, N> out{};
    std::copy(std::begin(ids), std::end(ids), out.begin());
    for (std::size_t i = N - 1; i > 0; --i) std::swap(out[i], out[mix(seed + i) % (i + 1)]);
    return out;
}

const world::Settlement* find(const world::VerdaRegion& region, const char* id) {
    for (const auto& s : region.settlements())
        if (s.id == id) return &s;
    return nullptr;
}

// The 24 directions of a search ring and the 8 a player may face, as a table, not sin/cos at run time: the
// same numbers on every machine (desktop, Android, the web), whatever its maths library rounds to.
struct Dir { float x, z; };
constexpr std::array<Dir, 24> ring{{{0.0F, 1.0F}, {0.258819F, 0.965926F}, {0.5F, 0.866025F}, {0.707107F, 0.707107F},
    {0.866025F, 0.5F}, {0.965926F, 0.258819F}, {1.0F, 0.0F}, {0.965926F, -0.258819F}, {0.866025F, -0.5F},
    {0.707107F, -0.707107F}, {0.5F, -0.866025F}, {0.258819F, -0.965926F}, {0.0F, -1.0F}, {-0.258819F, -0.965926F},
    {-0.5F, -0.866025F}, {-0.707107F, -0.707107F}, {-0.866025F, -0.5F}, {-0.965926F, -0.258819F}, {-1.0F, 0.0F},
    {-0.965926F, 0.258819F}, {-0.866025F, 0.5F}, {-0.707107F, 0.707107F}, {-0.5F, 0.866025F}, {-0.258819F, 0.965926F}}};

// What a search checks against, gathered once per call: the roads, the ranches, and everything tall and solid
// enough to be a building.
struct World {
    const world::VerdaRegion& region;
    std::vector<const world::Road*> roads;
    std::vector<Vector3> ranches;
    std::vector<const world::WorldAsset*> buildings;
    explicit World(const world::VerdaRegion& r) : region(r) {
        for (const auto& s : r.settlements()) {
            if (s.id.starts_with("ranch_")) ranches.push_back(s.center);
            for (const auto& road : s.roads) roads.push_back(&road);
            for (const auto& a : s.assets)
                if (!a.model_path.empty() && a.collision && a.type != world::AssetType::Tree && a.size.y >= 2.2F && a.vehicle.definition.empty())
                    buildings.push_back(&a);
        }
    }
};

bool in_building(const World& w, Vector3 p) {
    for (const auto* a : w.buildings) {
        const float dx = p.x - a->position.x, dz = p.z - a->position.z;
        if (std::abs(dx) > a->size.x + a->size.z || std::abs(dz) > a->size.x + a->size.z) continue;
        const float r = a->rotation_y * DEG2RAD, lx = dx * std::cos(r) - dz * std::sin(r), lz = dx * std::sin(r) + dz * std::cos(r);
        if (std::abs(lx) < a->size.x * .5F + 1 && std::abs(lz) < a->size.z * .5F + 1 && p.y < a->position.y + a->size.y) return true;
    }
    return false;
}

// Open public ground: on the land, off every road, room to stand among the real shapes, not in or under a
// building, off the ranches, and not near a start already taken. Returns the feet, or NaN when it isn't.
Vector3 open_ground(const World& w, Vector3 at, const std::vector<Start>& taken) {
    const Vector3 none{NAN, NAN, NAN};
    const float land = TerrainHeight::sample(at.x, at.z);
    if (land < world::layout::sea_level + .5F || WorldCollision::at_sea({at.x, land, at.z}, w.region)) return none;
    for (const Vector3 c : w.ranches)
        if (std::hypot(at.x - c.x, at.z - c.z) < 130) return none;
    for (const auto* r : w.roads) {
        const float dx = r->end.x - r->start.x, dz = r->end.z - r->start.z, l2 = dx * dx + dz * dz;
        const float t = l2 > 0 ? std::clamp(((at.x - r->start.x) * dx + (at.z - r->start.z) * dz) / l2, 0.0F, 1.0F) : 0;
        if (std::hypot(at.x - r->start.x - dx * t, at.z - r->start.z - dz * t) < r->width * .5F + 1.5F) return none;
    }
    for (const float dx : {-1.5F, 1.5F})
        for (const float dz : {-1.5F, 1.5F})
            if (std::abs(TerrainHeight::sample(at.x + dx, at.z + dz) - land) > .6F) return none;
    // The walking surface there (a square, a quay, a pavement over the land), and room to stand among the real
    // shapes (a square or a paved block is one wide, flat model: its box is not in the way, its lamps are).
    const float feet = WorldCollision::ground_height({at.x, land + 2.5F, at.z}, land + 2.5F, w.region, 3.0F);
    const Vector3 p{at.x, feet, at.z};
    if (WorldCollision::body_blocked(p, feet, w.region, 1.2F) || in_building(w, p)) return none;
    for (const auto& t : taken)
        if (Vector3Distance(t.feet, p) < 8) return none;
    return p;
}

// Room for the chase camera: 4.5 m straight back from the player, clear at head and camera height (1.6 m up),
// with the land not rising into it (funny-wozniak's playtest: a wall just behind put the camera in the head).
bool camera_room(const World& w, Vector3 feet, Dir facing) {
    for (float d = 0.75F; d <= 4.5F; d += 0.75F) {
        const Vector3 q{feet.x - facing.x * d, feet.y, feet.z - facing.z * d};
        if (TerrainHeight::sample(q.x, q.z) > feet.y + 1.2F) return false;
        // (A body standing there from 0.8 m up: the band the camera and the head pass through.)
        if (WorldCollision::body_blocked({q.x, feet.y + .8F, q.z}, feet.y + .8F, w.region, .35F) || in_building(w, {q.x, feet.y + 1.6F, q.z}))
            return false;
    }
    return true;
}

Start place(const World& w, const world::Settlement& town, std::uint64_t seed, std::uint8_t slot, const std::vector<Start>& taken) {
    Start s;
    s.town = town.id;
    s.name = town.name;
    // Rings out from the middle, starting at a direction of the seed's and the slot's own.
    const auto first = static_cast<std::size_t>(mix(seed ^ (0x51A7ULL * (slot + 1))) % ring.size());
    for (float r = 6; r <= 200; r += 4)
        for (std::size_t k = 0; k < ring.size(); ++k) {
            const Dir d = ring[(first + k) % ring.size()];
            const Vector3 feet = open_ground(w, {town.center.x + d.x * r, 0, town.center.z + d.z * r}, taken);
            if (std::isnan(feet.x)) continue;
            // Face the middle of the town (the way in from this ring direction), or the nearest of the eight
            // directions to it with room behind for the camera; none: the next spot.
            const std::size_t inward = (((first + k) % ring.size()) + ring.size() / 2) % ring.size();
            for (const std::size_t turn : {0, 3, 21, 6, 18, 9, 15, 12}) {
                const Dir f = ring[(inward + turn) % ring.size()];
                if (!camera_room(w, feet, f)) continue;
                s.feet = feet;
                s.yaw = std::atan2(f.x, f.z) * RAD2DEG;
                return s;
            }
        }
    // (Nowhere open within 200 m: the middle itself, on whatever is there.)
    const float land = TerrainHeight::sample(town.center.x, town.center.z);
    s.feet = {town.center.x, WorldCollision::ground_height({town.center.x, land + 2.5F, town.center.z}, land + 2.5F, w.region, 3.0F), town.center.z};
    return s;
}

}  // namespace

std::vector<Start> starts_for(const world::VerdaRegion& region, std::uint64_t seed, std::size_t count) {
    const auto mains = shuffled(main_towns, mix(seed));
    const auto others = shuffled(other_places, mix(seed ^ 0xA11CEULL));
    std::vector<const world::Settlement*> order;
    for (const char* id : mains) if (const auto* s = find(region, id)) order.push_back(s);
    const std::size_t mains_found = order.size();
    for (const char* id : others) if (const auto* s = find(region, id)) order.push_back(s);
    std::vector<Start> taken;
    if (order.empty()) return taken;
    const World w(region);
    for (std::size_t k = 0; k < count; ++k) {
        // Every place once; past that, round the main towns again, each start 8 m or more from the others.
        const world::Settlement* town = k < order.size() ? order[k] : order[(k - order.size()) % std::max<std::size_t>(1, mains_found)];
        taken.push_back(place(w, *town, seed, static_cast<std::uint8_t>(k), taken));
    }
    return taken;
}

Start start_for(const world::VerdaRegion& region, std::uint64_t seed, std::uint8_t slot) {
    auto all = starts_for(region, seed, static_cast<std::size_t>(slot) + 1);
    return all.empty() ? Start{} : all.back();
}

}  // namespace outland::game::lan
