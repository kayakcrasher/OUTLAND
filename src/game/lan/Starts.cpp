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

// splitmix64: a well-mixed number from the seed (the same on every machine).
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

// Open public ground: on the land, off every road, clear of everything solid, fairly level, off the ranches,
// and not near a start already taken. Returns the feet, or NaN when it isn't.
Vector3 open_ground(const world::VerdaRegion& region, Vector3 at, const std::vector<Start>& taken) {
    const Vector3 none{NAN, NAN, NAN};
    const float land = TerrainHeight::sample(at.x, at.z);
    if (land < world::layout::sea_level + .5F || WorldCollision::at_sea({at.x, land, at.z}, region)) return none;
    for (const auto& s : region.settlements()) {
        if (s.id.starts_with("ranch_") && std::hypot(at.x - s.center.x, at.z - s.center.z) < 130) return none;
        for (const auto& r : s.roads) {
            const float dx = r.end.x - r.start.x, dz = r.end.z - r.start.z, l2 = dx * dx + dz * dz;
            const float t = l2 > 0 ? std::clamp(((at.x - r.start.x) * dx + (at.z - r.start.z) * dz) / l2, 0.0F, 1.0F) : 0;
            if (std::hypot(at.x - r.start.x - dx * t, at.z - r.start.z - dz * t) < r.width * .5F + 1.5F) return none;
        }
    }
    for (const float dx : {-1.5F, 1.5F})
        for (const float dz : {-1.5F, 1.5F})
            if (std::abs(TerrainHeight::sample(at.x + dx, at.z + dz) - land) > .6F) return none;
    // The walking surface there (a square, a quay, a pavement over the land), and room to stand among the real
    // shapes (a square or a paved block is one wide, flat model: its box is not in the way, its lamps are).
    const float feet = WorldCollision::ground_height({at.x, land + 2.5F, at.z}, land + 2.5F, region, 3.0F);
    const Vector3 p{at.x, feet, at.z};
    if (WorldCollision::body_blocked(p, feet, region, 1.2F)) return none;
    // Not inside a building (a shop's open floor has room to stand, but it's no place to start), nor under one.
    for (const auto& s : region.settlements())
        for (const auto& a : s.assets) {
            if (a.model_path.empty() || !a.collision || a.type == world::AssetType::Tree || a.size.y < 2.2F || !a.vehicle.definition.empty()) continue;
            const float dx = p.x - a.position.x, dz = p.z - a.position.z;
            if (std::abs(dx) > a.size.x + a.size.z || std::abs(dz) > a.size.x + a.size.z) continue;
            const float r = a.rotation_y * DEG2RAD, lx = dx * std::cos(r) - dz * std::sin(r), lz = dx * std::sin(r) + dz * std::cos(r);
            if (std::abs(lx) < a.size.x * .5F + 1 && std::abs(lz) < a.size.z * .5F + 1 && p.y < a.position.y + a.size.y) return none;
        }
    for (const auto& t : taken)
        if (Vector3Distance(t.feet, p) < 8) return none;
    return p;
}

Start place(const world::VerdaRegion& region, const world::Settlement& town, std::uint64_t seed, std::uint8_t slot,
            const std::vector<Start>& taken) {
    Start s;
    s.town = town.id;
    s.name = town.name;
    // Rings out from the middle, starting at an angle of the seed's and the slot's own.
    const float turn = static_cast<float>(mix(seed ^ (0x51A7ULL * (slot + 1))) % 360) * DEG2RAD;
    for (float r = 6; r <= 200; r += 4)
        for (int k = 0; k < 24; ++k) {
            const float a = turn + static_cast<float>(k) * (2 * PI / 24);
            const Vector3 at{town.center.x + std::sin(a) * r, 0, town.center.z + std::cos(a) * r};
            const Vector3 feet = open_ground(region, at, taken);
            if (std::isnan(feet.x)) continue;
            s.feet = feet;
            s.yaw = std::atan2(town.center.x - feet.x, town.center.z - feet.z) * RAD2DEG;
            return s;
        }
    // (Nowhere open within 200 m: the middle itself, on whatever is there.)
    const float land = TerrainHeight::sample(town.center.x, town.center.z);
    s.feet = {town.center.x, WorldCollision::ground_height({town.center.x, land + 2.5F, town.center.z}, land + 2.5F, region, 3.0F), town.center.z};
    return s;
}

}  // namespace

Start start_for(const world::VerdaRegion& region, std::uint64_t seed, std::uint8_t slot) {
    const auto mains = shuffled(main_towns, mix(seed));
    const auto others = shuffled(other_places, mix(seed ^ 0xA11CEULL));
    // Every slot up to this one, in order, so the starts before it are known (and kept apart from).
    std::vector<const world::Settlement*> order;
    for (const char* id : mains) if (const auto* s = find(region, id)) order.push_back(s);
    for (const char* id : others) if (const auto* s = find(region, id)) order.push_back(s);
    const std::size_t mains_found = std::count_if(std::begin(mains), std::end(mains), [&](const char* id) { return find(region, id) != nullptr; });
    std::vector<Start> taken;
    for (std::uint8_t k = 0; k <= slot; ++k) {
        if (order.empty()) return {};
        // Every place once; past that, round the main towns again, each start 8 m or more from the others.
        const world::Settlement* town = k < order.size() ? order[k] : order[(k - order.size()) % std::max<std::size_t>(1, mains_found)];
        taken.push_back(place(region, *town, seed, k, taken));
    }
    return taken.back();
}

}  // namespace outland::game::lan
