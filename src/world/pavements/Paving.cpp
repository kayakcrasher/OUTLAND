#include "outland/world/pavements/Pavements.hpp"
#include "Ground.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <string>
#include <unordered_map>

namespace outland::world::pavements {
namespace {
using terrain::TerrainHeight;
constexpr float strip = 2.5F, cell = .5F, thick = .15F, skirt = .5F, highway_verge = 1.85F;
constexpr std::string_view ids = "pavement_";

struct Piece { float length; const char* model; };
constexpr Piece pieces[]{{8, "assets/verda/city/ground/sidewalk_strip_8.glb"}, {4, "assets/verda/city/ground/sidewalk_strip_4.glb"},
                         {3, "assets/sidewalks/three.glb"}, {1.5F, "assets/sidewalks/short.glb"}, {1, "assets/sidewalks/one.glb"}};
float piece_length(const WorldAsset& a) {
    for (const auto& p : pieces) if (a.model_path == p.model) return p.length;
    return 0;
}
}

// Every kind of paved ground that is not one of the strips.
static bool other_paving(const WorldAsset& a) {
    const std::string_view m = a.model_path;
    return m.find("/ground/") != m.npos || m.starts_with("assets/sidewalks/") || m.starts_with("assets/quay/") || m.starts_with("assets/grade/") ||
           m.find("_apron.glb") != m.npos || m.find("courtyard.glb") != m.npos;
}
bool paving(const WorldAsset& a) { return piece_length(a) > 0 || other_paving(a); }

namespace {
// Rectangles by 32 m squares of the map.
class Index {
public:
    void add(const Rect& r) {
        const std::size_t n = rects_.size();
        rects_.push_back(r);
        const float reach = r.reach();
        for (int x = at(r.at.x - reach); x <= at(r.at.x + reach); ++x)
            for (int z = at(r.at.y - reach); z <= at(r.at.y + reach); ++z) cells_[key(x, z)].push_back(n);
    }
    // Whether `test` holds for a rectangle near p (one within `range` metres is always seen, for range <= 32).
    template <class F> bool any(Vector2 p, float range, F&& test) const {
        for (int x = at(p.x - range); x <= at(p.x + range); ++x)
            for (int z = at(p.y - range); z <= at(p.y + range); ++z)
                if (const auto found = cells_.find(key(x, z)); found != cells_.end())
                    for (const auto i : found->second) if (test(rects_[i])) return true;
        return false;
    }
private:
    static int at(float v) { return static_cast<int>(std::floor(v / 32)); }
    static std::int64_t key(int x, int z) { return (static_cast<std::int64_t>(x) << 32) ^ static_cast<std::uint32_t>(z); }
    std::vector<Rect> rects_;
    std::unordered_map<std::int64_t, std::vector<std::size_t>> cells_;
};
}

std::vector<Street> streets_of(const VerdaRegion& region) {
    std::vector<Street> out;
    for (const auto& town : region.settlements())
        for (const auto& r : town.roads) {
            const float dx = r.end.x - r.start.x, dz = r.end.z - r.start.z, l = std::hypot(dx, dz);
            if (l > .1F && r.width > 0) out.push_back({{r.start.x, r.start.z}, {dx / l, dz / l}, l, r.width * .5F, r.type});
        }
    return out;
}

bool overlap(const Rect& a, const Rect& b) {
    const auto apart = [](const Rect& p, const Rect& q) {   // along p's axes
        const float x = q.at.x - p.at.x, z = q.at.y - p.at.y;
        const float c = std::abs(p.cos * q.cos + p.sin * q.sin), s = std::abs(p.sin * q.cos - p.cos * q.sin);
        return std::abs(x * p.cos - z * p.sin) > p.hx + q.hx * c + q.hz * s - .02F || std::abs(x * p.sin + z * p.cos) > p.hz + q.hx * s + q.hz * c - .02F;
    };
    return !apart(a, b) && !apart(b, a);
}

// Garden fences along a street, where its pavement goes: back to the lawn's edge behind it.
int set_back_fences(VerdaRegion& region, const std::vector<Street>& streets) {
    constexpr float lawn = strip + .45F;
    int moved = 0;
    for (auto& town : region.runtime_settlements())
        for (auto& a : town.assets) {
            if (a.model_path.find("picket_fence") == std::string::npos) continue;
            const Vector2 p{a.position.x, a.position.z};
            const float yaw = a.rotation_y * DEG2RAD;
            const bool lengthwise = a.size.x >= a.size.z;
            const Vector2 along = lengthwise ? Vector2{std::cos(yaw), -std::sin(yaw)} : Vector2{std::sin(yaw), std::cos(yaw)};
            for (const auto& s : streets) {
                if (s.type != RoadType::Asphalt || std::abs(along.x * s.along.x + along.y * s.along.y) < .99F) continue;
                const float x = p.x - s.a.x, z = p.y - s.a.y, t = x * s.along.x + z * s.along.y, across = z * s.along.x - x * s.along.y;
                const float out = std::abs(across) - s.half;
                if (t < 0 || t > s.length || out < 0 || out > lawn - .1F) continue;
                const float push = std::copysign(lawn - out, across);
                a.position.x += -s.along.y * push;
                a.position.z += s.along.x * push;
                a.vehicle.home = a.position;
                ++moved;
                break;
            }
        }
    return moved;
}

void pave(VerdaRegion& region, const std::vector<Street>& streets, int& lifted, int& laid) {
    auto& towns = region.runtime_settlements();
    const auto& network = highways::network(region);
    const auto rect_of = [](const WorldAsset& a) {
        return Rect(a.position, a.rotation_y, piece_length(a) * .5F, strip * .5F, a.position.y + skirt + thick);
    };
    // Up with the pieces that lie across a street's mouth, or stand in the slope they were laid on
    // in long steps: the ground is laid again below, in shorter ones.
    const auto bad = [&](const WorldAsset& a) {
        const Rect r = rect_of(a);
        std::vector<const Street*> near;
        for (const auto& s : streets) if (off(s, r.at) < r.hx) near.push_back(&s);
        for (const float u : {-.9F, -.45F, 0.0F, .45F, .9F})
            for (const float v : {-.8F, .8F}) {
                const Vector2 p = r.point(u * r.hx, v * r.hz);
                if (network.on_apron(p.x, p.y)) return true;
                if (std::any_of(near.begin(), near.end(), [&](const Street* s) { return off(*s, p) < (s->type == RoadType::Highway ? -1.5F : -.3F); })) return true;
            }
        for (const float u : {-.9F, 0.0F, .9F}) {
            const Vector2 p = r.point(u * r.hx, 0);
            const float land = TerrainHeight::sample(p.x, p.y);
            if (land > r.top - .03F || land < r.top - thick - .13F) return true;
            for (const float v : {-.8F, .8F}) {
                const Vector2 q = r.point(u * r.hx, v * r.hz);
                const float edge = TerrainHeight::sample(q.x, q.y);
                if (edge > r.top - .025F || edge < r.top - thick - .27F) return true;   // (grass over it; a kerb to trip on)
            }
        }
        return false;
    };
    for (auto& town : towns)
        lifted += static_cast<int>(std::erase_if(town.assets, [&](const WorldAsset& a) { return piece_length(a) > 0 && bad(a); }));

    // What is paved already, and what keeps a pavement off (as the world kit's own pass has it).
    Index paved, blocked, buildings;
    for (const auto& town : towns) {
        for (const auto& a : town.assets) {
            if (a.type == AssetType::Tree || !a.vehicle.definition.empty()) continue;
            if (piece_length(a) > 0) {paved.add(rect_of(a)); continue;}
            Rect r(a.position, a.rotation_y, a.size.x * .5F, a.size.z * .5F);
            if (other_paving(a)) {paved.add(r); continue;}
            const bool house = a.type == AssetType::House;
            if (!house && a.size.x * a.size.z < 2 && a.model_path.find("Fences") == std::string::npos) continue;
            if (a.size.y < .3F) continue;                                    // (paint on the road)
            if (a.position.y > TerrainHeight::sample(a.position.x, a.position.z) + 3) continue;   // (overhead)
            if (house) buildings.add(r);
            if (a.model_path.find("garage") != std::string::npos) blocked.add(Rect(a.position, a.rotation_y, r.hx + 4, r.hz + 4));
            if (house) {r.hx = std::max(.1F, r.hx - .6F); r.hz = std::max(.1F, r.hz - .6F);}   // (its lowest step)
            blocked.add(r);
        }
        for (const auto& b : town.buildings) {
            const Rect r(b.position, b.rotation_y, b.size.x * .5F, b.size.z * .5F);
            buildings.add(r);
            blocked.add(r);
        }
    }

    // (Again until nothing more joins on: a piece laid from one street may open the next one's corner.)
    std::vector<WorldAsset> fresh;
    for (int pass = 0; pass < 4; ++pass) {
        const std::size_t before = fresh.size();
        for (const auto& s : streets) {
            if (s.type != RoadType::Asphalt || s.half < 3 || s.length < 8) continue;
            const float yaw = std::atan2(-s.along.y, s.along.x) * RAD2DEG;
            std::vector<const Street*> near;
            const Vector2 middle{s.a.x + s.along.x * s.length * .5F, s.a.y + s.along.y * s.length * .5F};
            for (const auto& o : streets) if (&o != &s && off(o, middle) < s.length * .5F + s.half + strip + 2) near.push_back(&o);
            for (const float side : {-1.0F, 1.0F}) {
                const float out = s.half + strip * .5F;
                const auto at = [&](float along, float across) {
                    return Vector2{s.a.x + s.along.x * along - s.along.y * side * across, s.a.y + s.along.y * along + s.along.x * side * across};
                };
                const auto covered = [&](Vector2 p) { return paved.any(p, 0, [&](const Rect& r) { return r.has(p); }); };
                const auto built_up = [&](Vector2 c) {
                    return buildings.any(c, 30, [&](const Rect& b) { return std::hypot(b.at.x - c.x, b.at.y - c.y) < 30 + std::max(b.hx, b.hz); });
                };
                const int count = static_cast<int>(s.length / cell);
                struct Lie { float inner{-1e9F}, outer{-1e9F}; };   // the land across each open cell
                std::vector<Lie> lie(static_cast<std::size_t>(count));
                const auto open = [&](int i) {
                    const float from = i * cell;
                    const Vector2 c = at(from + cell * .5F, out);
                    if (covered(c) || !built_up(c)) return false;   // (the cheap tests first: most cells end here)
                    const Rect r({c.x, 0, c.y}, yaw, cell * .5F, strip * .5F);
                    const auto hit = [&](const Rect& b) { return overlap(r, b); };
                    if (paved.any(c, 1.5F, hit) || blocked.any(c, 1.5F, hit) || network.on_apron(c.x, c.y)) return false;
                    for (const float u : {-r.hx, r.hx}) for (const float v : {-r.hz + .02F, 0.0F, r.hz}) {
                        const Vector2 p = r.point(u, v);
                        for (const auto* o : near) if (off(*o, p) < (o->type == RoadType::Highway && !layout::in_downtown(p.x, p.y) ? highway_verge : -.03F)) return false;
                    }
                    // Dry, and not so steep that the pieces would make a stair of it.
                    const auto inner = at(from + cell * .5F, out - 1.1F), outer = at(from + cell * .5F, out + 1.1F);
                    Lie here{TerrainHeight::sample(inner.x, inner.y), TerrainHeight::sample(outer.x, outer.y)};
                    const Lie before = i > 0 ? lie[static_cast<std::size_t>(i - 1)] : Lie{};
                    if (std::min(here.inner, here.outer) < layout::sea_level + .4F || std::abs(here.inner - here.outer) > .12F ||
                        (before.inner > -1e8F && std::abs(here.inner - before.inner) > .045F)) return false;
                    lie[static_cast<std::size_t>(i)] = here;
                    return true;
                };
                for (int i = 0; i < count;) {
                    if (!open(i)) {++i; continue;}
                    int j = i + 1;
                    while (j < count && open(j)) ++j;
                    const float from = i * cell, to = j * cell;
                    i = j;
                    // Joined to pavement at an end, any length; on its own, a real stretch by houses.
                    const bool joined = covered(at(from - .3F, out)) || covered(at(to + .3F, out)) ||
                                        covered(at(from + .3F, out + strip * .5F + .3F)) || covered(at(to - .3F, out + strip * .5F + .3F));
                    if (to - from < 1 || (!joined && to - from < 16)) continue;
                    for (float x = from; to - x > .9F;) {
                        const Piece* use = nullptr;
                        float y = 0;
                        for (const auto& p : pieces) {
                            if (p.length > to - x + .01F || (to - x - p.length > .01F && to - x - p.length < .9F && p.length != 1)) continue;
                            float low = 1e9F;
                            y = -1e9F;
                            for (int k = static_cast<int>(std::lround(x / cell)); k < static_cast<int>(std::lround((x + p.length) / cell)); ++k) {
                                const Lie& l = lie[static_cast<std::size_t>(k)];
                                low = std::min({low, l.inner, l.outer}); y = std::max({y, l.inner, l.outer});
                            }
                            use = &p;
                            if (y - low < .08F) break;   // (level enough for a piece this long)
                        }
                        if (!use) break;
                        const auto c = at(x + use->length * .5F, out);
                        WorldAsset a;
                        a.id = std::string(ids) + std::to_string(std::lround(c.x * 100)) + "_" + std::to_string(std::lround(c.y * 100));
                        a.type = AssetType::Wall;
                        a.model_path = use->model;
                        a.position = {c.x, y - skirt, c.y};
                        a.size = {use->length, thick, strip};
                        a.rotation_y = yaw;
                        a.vehicle.home = a.position;
                        a.vehicle.home_yaw = yaw;
                        paved.add(rect_of(a));
                        fresh.push_back(std::move(a));
                        x += use->length;
                    }
                }
            }
        }
        if (fresh.size() == before) break;
    }
    laid = static_cast<int>(fresh.size());
    towns.front().assets.insert(towns.front().assets.end(), fresh.begin(), fresh.end());

    // Scraps: pieces that touch no other paving and make up less than two long ones together (round
    // the plazas' rings, where each side of the ring had its own).
    std::vector<Rect> strips;
    for (const auto& town : towns) for (const auto& a : town.assets) if (piece_length(a) > 0) strips.push_back(rect_of(a));
    std::vector<int> group(strips.size());
    std::iota(group.begin(), group.end(), 0);
    const auto root = [&](int i) { while (group[static_cast<std::size_t>(i)] != i) i = group[static_cast<std::size_t>(i)]; return i; };
    std::unordered_map<std::int64_t, std::vector<int>> buckets;
    const auto bucket = [](float x, float z, int dx, int dz) {
        return (static_cast<std::int64_t>(static_cast<int>(std::floor(x / 12)) + dx) << 32) ^ static_cast<std::uint32_t>(static_cast<int>(std::floor(z / 12)) + dz);
    };
    for (std::size_t i = 0; i < strips.size(); ++i) {
        Rect wide = strips[i];
        wide.hx += .4F; wide.hz += .4F;
        for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz)
            if (const auto found = buckets.find(bucket(wide.at.x, wide.at.y, dx, dz)); found != buckets.end())
                for (const int j : found->second) if (overlap(wide, strips[static_cast<std::size_t>(j)])) group[static_cast<std::size_t>(root(static_cast<int>(i)))] = root(j);
        buckets[bucket(wide.at.x, wide.at.y, 0, 0)].push_back(static_cast<int>(i));
    }
    Index rest;
    for (const auto& town : towns) for (const auto& a : town.assets)
        if (piece_length(a) <= 0 && a.type != AssetType::Tree && other_paving(a)) rest.add(Rect(a.position, a.rotation_y, a.size.x * .5F, a.size.z * .5F));
    std::unordered_map<int, float> length;
    std::unordered_map<int, bool> kept;
    for (std::size_t i = 0; i < strips.size(); ++i) {
        const int g = root(static_cast<int>(i));
        length[g] += strips[i].hx * 2;
        Rect wide = strips[i];
        wide.hx += .6F; wide.hz += .6F;
        if (rest.any(wide.at, 6, [&](const Rect& r) { return overlap(wide, r); })) kept[g] = true;
    }
    std::size_t i = 0;
    for (auto& town : towns)
        lifted += static_cast<int>(std::erase_if(town.assets, [&](const WorldAsset& a) {
            if (piece_length(a) <= 0) return false;
            const int g = root(static_cast<int>(i++));
            return length[g] < 15.9F && !kept.contains(g);
        }));
}

Report install(VerdaRegion& region) {
    Report report;
    if (!region.coastal_layout()) return report;
    const auto streets = streets_of(region);
    report.fences = set_back_fences(region, streets);
    // (Again while there is anything to do: a scrap taken up leaves room for a proper piece.)
    for (int pass = 0; pass < 4; ++pass) {
        int lifted = 0, laid = 0;
        pave(region, streets, lifted, laid);
        report.lifted += lifted;
        report.laid += laid;
        if (lifted + laid == 0) break;
    }
    physics::WorldCollision::invalidate_index();
    stand_lamps(region, streets, report.turned, report.moved, report.stood);
    physics::WorldCollision::invalidate_index();
    return report;
}

}
