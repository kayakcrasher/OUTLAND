#include "outland/world/roads/Joins.hpp"
#include "outland/world/Settlement.hpp"
#include <algorithm>
#include <functional>
#include <numeric>

namespace outland::world::roads {
namespace {
bool plain(RoadType type) { return type == RoadType::Dirt || type == RoadType::Gravel || type == RoadType::Asphalt; }
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
bool on(const Road& road, Vector3 p) {
    const float dx = road.end.x - road.start.x, dz = road.end.z - road.start.z, length = std::hypot(dx, dz);
    const float along = ((p.x - road.start.x) * dx + (p.z - road.start.z) * dz) / length, across = ((p.x - road.start.x) * dz - (p.z - road.start.z) * dx) / length;
    return along > -.1F && along < length + .1F && std::abs(across) < road.width * .5F;
}
std::array<Vector3, 16> corners(const Road& road) {
    const float length = flat(road.start, road.end), x = (road.end.z - road.start.z) / length * road.width * .5F, z = -(road.end.x - road.start.x) / length * road.width * .5F;
    return {Vector3{road.start.x + x, 0, road.start.z + z}, Vector3{road.start.x - x, 0, road.start.z - z}, Vector3{road.end.x - x, 0, road.end.z - z}, Vector3{road.end.x + x, 0, road.end.z + z}};
}
float area(const std::array<Vector3, 16>& p, int count) {
    float sum = 0;
    for (int i = 0; i < count; ++i) {
        const auto& a = p[static_cast<std::size_t>(i)]; const auto& b = p[static_cast<std::size_t>((i + 1) % count)];
        sum += a.x * b.z - b.x * a.z;
    }
    return std::abs(sum) * .5F;
}
bool overlap(const Road& a, const Road& b) {
    float left = 0;
    outside({b}, corners(a), 4, [&](const auto& p, int count) { left += area(p, count); });
    return left < flat(a.start, a.end) * a.width - .05F;
}
}

std::map<RoadId, std::vector<Road>> give_way(const std::vector<Settlement>& towns) {
    struct Piece { const Road* road; RoadId id; bool free_start{true}, free_end{true}; };
    std::vector<Piece> pieces;
    for (std::size_t t = 0; t < towns.size(); ++t)
        for (std::size_t r = 0; r < towns[t].roads.size(); ++r) {
            const auto& road = towns[t].roads[r];
            if (plain(road.type) && road.width > 0 && flat(road.start, road.end) >= .01F) pieces.push_back({&road, {t, r}});
        }
    // Which pieces are near each other: a coarse grid of the cells each one crosses.
    constexpr float cell = 32;
    std::map<std::pair<int, int>, std::vector<std::size_t>> grid;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        const auto& road = *pieces[i].road;
        const float w = road.width * .5F + 1;
        for (int x = static_cast<int>(std::floor((std::min(road.start.x, road.end.x) - w) / cell)); x <= static_cast<int>(std::floor((std::max(road.start.x, road.end.x) + w) / cell)); ++x)
            for (int z = static_cast<int>(std::floor((std::min(road.start.z, road.end.z) - w) / cell)); z <= static_cast<int>(std::floor((std::max(road.start.z, road.end.z) + w) / cell)); ++z)
                grid[{x, z}].push_back(i);
    }
    std::vector<std::pair<std::size_t, std::size_t>> meets;   // roads of two kinds over each other
    std::vector<std::size_t> chain(pieces.size());            // pieces of one kind, end to end, are one road
    std::iota(chain.begin(), chain.end(), std::size_t{0});
    const std::function<std::size_t(std::size_t)> root = [&](std::size_t i) { return chain[i] == i ? i : chain[i] = root(chain[i]); };
    std::vector<std::pair<std::size_t, std::size_t>> near;
    for (const auto& [at, inside] : grid)
        for (std::size_t i = 0; i < inside.size(); ++i) for (std::size_t k = 0; k < i; ++k) near.emplace_back(inside[k], inside[i]);
    std::sort(near.begin(), near.end());
    near.erase(std::unique(near.begin(), near.end()), near.end());
    for (const auto& [i, k] : near) {
        auto& a = pieces[i]; auto& b = pieces[k];
        if (a.road->type != b.road->type) {if (overlap(*a.road, *b.road)) meets.emplace_back(i, k); continue;}
        for (const bool a_end : {false, true}) for (const bool b_end : {false, true})
            if (flat(a_end ? a.road->end : a.road->start, b_end ? b.road->end : b.road->start) < .75F) {
                (a_end ? a.free_end : a.free_start) = false; (b_end ? b.free_end : b.free_start) = false;
                chain[root(i)] = root(k);
            }
    }
    // Does a road end on the other? (Either road's any piece: a lane often runs a piece or two along the road it leaves.)
    std::map<std::pair<std::size_t, std::size_t>, bool> ends;
    for (const auto& [i, k] : meets)
        for (const auto& [a, b] : {std::pair{i, k}, std::pair{k, i}}) {
            const auto& p = pieces[a];
            if ((p.free_start && on(*pieces[b].road, p.road->start)) || (p.free_end && on(*pieces[b].road, p.road->end))) ends[{root(a), root(b)}] = true;
        }
    std::map<RoadId, std::vector<Road>> result;
    for (const auto& [i, k] : meets) {
        const bool a = ends.contains({root(i), root(k)}), b = ends.contains({root(k), root(i)});
        const bool first = a != b ? a : static_cast<int>(pieces[i].road->type) < static_cast<int>(pieces[k].road->type);
        result[pieces[first ? i : k].id].push_back(*pieces[first ? k : i].road);
    }
    return result;
}
}
