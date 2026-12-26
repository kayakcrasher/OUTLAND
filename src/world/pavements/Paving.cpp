#include "outland/world/pavements/Pavements.hpp"
#include "Ground.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/NorthQuarter.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <numeric>
#include <string>
#include <memory>
#include <unordered_map>
#include <unordered_set>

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
           m.starts_with("assets/paving-fill/") ||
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
            // Built up: a house, or a works building - a hall, a shed, a gate, a mill (BUG-051: Roka's ironworks
            // had no pavement in front of it, only houses counted). Not a fence or a prop.
            const bool fence = a.model_path.find("Fences") != std::string::npos || a.model_path.find("fence") != std::string::npos;
            if (house || (!fence && a.size.y >= 2.5F && a.size.x * a.size.z >= 20)) buildings.add(r);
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

// ---- Fills: paving to the edge (BUG-051, BUG-053, BUG-056) ----
// Square tiles (tools/paving_fill_pieces.py: the strip's own pavers, 15 cm top, buried skirt) on a
// half-metre grid, never over other paving, a street, a building or the water:
//  - yards: the whole of Verda Transporto's yard (layout::freight_*), round the diesel lane too;
//  - stations: a plaza under each La Levita stop, 20 x 44 m, and a path to the nearest paving;
//  - gaps: beside a street's pavement, out to a lot, an apron or a works building within 6 m.
//    Not out to a house: front gardens keep their lawns.
namespace {
struct Tile { int cells; const char* model; };
constexpr Tile tiles[]{{16, "assets/paving-fill/tile_8.glb"}, {8, "assets/paving-fill/tile_4.glb"}, {4, "assets/paving-fill/tile_2.glb"},
                       {2, "assets/paving-fill/tile_1.glb"}, {1, "assets/paving-fill/tile_0_5.glb"}};
constexpr const char* edge_tile = "assets/paving-fill/tile_0_25.glb";   // (the edges' quarter-metre trims)
constexpr float gap_reach = 6, plaza_half_x = 10, plaza_half_z = 22, path_width = 3, path_reach = 40;

enum class Ground { Open, Paved, Works, Blocked };

// Where a model meets the ground: its solid triangles with a corner within 0.4 m of its foot, drawn
// into a quarter-metre mask in its own frame (a floor or a kerb as its area, a wall as its two faces).
// A canopy's roof, an awning, the top of a low wall or a roof's overhang keep no paving off, and nor
// does the space between a gate's pillars. Without a collision mesh: none (the whole footprint counts).
// Whether a convex square (four corners) and a triangle (three points; edge-on, a segment) overlap:
// separating axes, the square's two and the triangle's edges' normals.
bool square_meets_triangle(const Vector2 (&q)[4], const Vector2* t) {
    const auto apart = [&](Vector2 n) {
        if (n.x * n.x + n.y * n.y < 1e-12F) return false;
        float a0 = 1e30F, a1 = -1e30F, b0 = 1e30F, b1 = -1e30F;
        for (const auto& p : q) {const float d = p.x * n.x + p.y * n.y; a0 = std::min(a0, d); a1 = std::max(a1, d);}
        for (int k = 0; k < 3; ++k) {const float d = t[k].x * n.x + t[k].y * n.y; b0 = std::min(b0, d); b1 = std::max(b1, d);}
        const float scale = std::sqrt(n.x * n.x + n.y * n.y) * .005F;   // (5 mm: touching is not meeting)
        return a1 < b0 + scale || b1 < a0 + scale;
    };
    for (int e = 0; e < 2; ++e) if (apart({q[e + 1].y - q[e].y, q[e].x - q[e + 1].x})) return false;
    for (int e = 0; e < 3; ++e) if (apart({t[(e + 1) % 3].y - t[e].y, t[e].x - t[(e + 1) % 3].x})) return false;
    return true;
}

struct Mask {
    static constexpr float res = .25F;
    float x0{0}, z0{0};
    int nx{0}, nz{0};
    std::vector<char> on, inner;                    // touched by a triangle or inside; inside (closed off)
    std::vector<Vector2> tri;                       // the low triangles, three points each, in the model's frame
    std::vector<float> flat;                        // per triangle: its height over the model's foot if level, else -1
    std::vector<std::vector<std::uint32_t>> near;   // per cell: the triangles that touch it
    // Whether a square (its corners, in the model's frame) meets where the model stands: exactly, against
    // the triangles themselves (the quarter-metre cells only say where to look).
    [[nodiscard]] bool touches(const Vector2 (&q)[4]) const {
        float lx = 1e30F, hx = -1e30F, lz = 1e30F, hz = -1e30F;
        for (const auto& p : q) {lx = std::min(lx, p.x); hx = std::max(hx, p.x); lz = std::min(lz, p.y); hz = std::max(hz, p.y);}
        const int i0 = std::max(0, static_cast<int>(std::floor((lx - x0) / res))), i1 = std::min(nx - 1, static_cast<int>(std::floor((hx - x0) / res)));
        const int j0 = std::max(0, static_cast<int>(std::floor((lz - z0) / res))), j1 = std::min(nz - 1, static_cast<int>(std::floor((hz - z0) / res)));
        for (int i = i0; i <= i1; ++i)
            for (int j = j0; j <= j1; ++j) {
                const auto c = static_cast<std::size_t>(i * nz + j);
                if (!on[c]) continue;
                if (inner[c]) return true;
                for (const auto t : near[c]) if (square_meets_triangle(q, &tri[t * 3])) return true;
            }
        return false;
    }
    // Whether a square (corners in the model's frame) lies over one of its level surfaces within `margin`
    // of `height` (over its foot): a tile's top there would fight it for the same depth and flicker.
    [[nodiscard]] bool level_near(const Vector2 (&q)[4], float height, float margin) const {
        float lx = 1e30F, hx = -1e30F, lz = 1e30F, hz = -1e30F;
        for (const auto& p : q) {lx = std::min(lx, p.x); hx = std::max(hx, p.x); lz = std::min(lz, p.y); hz = std::max(hz, p.y);}
        const int i0 = std::max(0, static_cast<int>(std::floor((lx - x0) / res))), i1 = std::min(nx - 1, static_cast<int>(std::floor((hx - x0) / res)));
        const int j0 = std::max(0, static_cast<int>(std::floor((lz - z0) / res))), j1 = std::min(nz - 1, static_cast<int>(std::floor((hz - z0) / res)));
        for (int i = i0; i <= i1; ++i)
            for (int j = j0; j <= j1; ++j)
                for (const auto t : near[static_cast<std::size_t>(i * nz + j)])
                    if (flat[t] >= 0 && std::abs(flat[t] - height) < margin && square_meets_triangle(q, &tri[t * 3])) return true;
        return false;
    }
};
const Mask* mask_of(const std::string& path) {
    static std::unordered_map<std::string, std::unique_ptr<Mask>> masks;
    if (const auto found = masks.find(path); found != masks.end()) return found->second.get();
    std::unique_ptr<Mask> mask;
    if (const auto* mesh = physics::MeshCollisionLibrary::get(path)) {
        std::vector<const physics::MeshTriangle*> low;
        float x0 = 1e9F, x1 = -1e9F, z0 = 1e9F, z1 = -1e9F;
        for (const auto& t : mesh->triangles) {
            if (std::min({t.a.y, t.b.y, t.c.y}) > mesh->min.y + .4F) continue;
            low.push_back(&t);
            for (const Vector3& v : {t.a, t.b, t.c}) {x0 = std::min(x0, v.x); x1 = std::max(x1, v.x); z0 = std::min(z0, v.z); z1 = std::max(z1, v.z);}
        }
        if (!low.empty()) {
            mask = std::make_unique<Mask>();
            mask->x0 = x0 - Mask::res; mask->z0 = z0 - Mask::res;
            mask->nx = static_cast<int>((x1 - x0) / Mask::res) + 3; mask->nz = static_cast<int>((z1 - z0) / Mask::res) + 3;
            mask->on.assign(static_cast<std::size_t>(mask->nx * mask->nz), 0);
            mask->inner.assign(mask->on.size(), 0);
            mask->near.assign(mask->on.size(), {});
            std::uint32_t id = 0;
            bool tall = false;                                     // (the triangle being drawn rises half a metre or more)
            std::vector<char> wall(mask->on.size(), 0);           // cells a tall triangle touches: what can enclose
            const auto mark = [&](float x, float z) {
                const int i = static_cast<int>(std::floor((x - mask->x0) / Mask::res)), j = static_cast<int>(std::floor((z - mask->z0) / Mask::res));
                if (i < 0 || j < 0 || i >= mask->nx || j >= mask->nz) return;
                const auto c = static_cast<std::size_t>(i * mask->nz + j);
                mask->on[c] = 1;
                if (tall) wall[c] = 1;
                if (mask->near[c].empty() || mask->near[c].back() != id) mask->near[c].push_back(id);
            };
            for (const auto* t : low) {
                const Vector2 p[3]{{t->a.x, t->a.z}, {t->b.x, t->b.z}, {t->c.x, t->c.z}};
                id = static_cast<std::uint32_t>(mask->tri.size() / 3);
                tall = std::max({t->a.y, t->b.y, t->c.y}) - std::min({t->a.y, t->b.y, t->c.y}) >= .5F;
                mask->tri.insert(mask->tri.end(), {p[0], p[1], p[2]});
                const bool level = std::abs(t->a.y - t->b.y) < .005F && std::abs(t->a.y - t->c.y) < .005F;
                mask->flat.push_back(level ? t->a.y - mesh->min.y : -1.0F);
                // Its edges (a wall stands edge-on), then its area (a floor, a kerb).
                for (int e = 0; e < 3; ++e) {
                    const Vector2 a = p[e], b = p[(e + 1) % 3];
                    const int steps = static_cast<int>(std::hypot(b.x - a.x, b.y - a.y) / (Mask::res * .5F)) + 1;
                    for (int k = 0; k <= steps; ++k) {const float f = static_cast<float>(k) / static_cast<float>(steps); mark(a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f);}
                }
                const float area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[2].x - p[0].x) * (p[1].y - p[0].y);
                if (std::abs(area) < 1e-4F) continue;
                const float lx = std::min({p[0].x, p[1].x, p[2].x}), hx = std::max({p[0].x, p[1].x, p[2].x});
                const float lz = std::min({p[0].y, p[1].y, p[2].y}), hz = std::max({p[0].y, p[1].y, p[2].y});
                for (float x = std::floor((lx - mask->x0) / Mask::res) * Mask::res + mask->x0 + Mask::res * .5F; x <= hx; x += Mask::res)
                    for (float z = std::floor((lz - mask->z0) / Mask::res) * Mask::res + mask->z0 + Mask::res * .5F; z <= hz; z += Mask::res) {
                        const float w0 = ((p[1].x - x) * (p[2].y - z) - (p[2].x - x) * (p[1].y - z)) / area;
                        const float w1 = ((p[2].x - x) * (p[0].y - z) - (p[0].x - x) * (p[2].y - z)) / area;
                        if (w0 >= -.01F && w1 >= -.01F && 1 - w0 - w1 >= -.01F) mark(x, z);
                    }
            }
            // Inside counts as standing too: a hall's or a church's floor space, reached from outside only
            // through a door, is not open ground (a fill walking in at the door would pave the nave). The
            // walls are thickened by 1.25 m to close the doors (up to 2.5 m), what the outside reaches is
            // found, then thinned back; what it never reached is inside. Only walls enclose - what rises
            // half a metre or more - not a forecourt's 6 cm edge or a kerb.
            const int nx = mask->nx, nz = mask->nz, grow = 5;
            const auto index = [&](int i, int j) { return static_cast<std::size_t>(i * nz + j); };
            std::vector<int> near(static_cast<std::size_t>(nx * nz), 1 << 20);   // steps to the nearest wall
            std::vector<std::pair<int, int>> queue;
            for (int i = 0; i < nx; ++i) for (int j = 0; j < nz; ++j) if (wall[index(i, j)]) {near[index(i, j)] = 0; queue.push_back({i, j});}
            for (std::size_t q = 0; q < queue.size(); ++q) {
                const auto [i, j] = queue[q];
                if (near[index(i, j)] >= grow) continue;
                for (const auto [di, dj] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
                    const int a = i + di, b = j + dj;
                    if (a < 0 || b < 0 || a >= nx || b >= nz || near[index(a, b)] <= near[index(i, j)] + 1) continue;
                    near[index(a, b)] = near[index(i, j)] + 1; queue.push_back({a, b});
                }
            }
            // The outside, among the cells clear of the thickened walls, from the mask's edge (the mask is a
            // cell wider than the model all round, so its edge is outside)...
            std::vector<int> out(static_cast<std::size_t>(nx * nz), -1);
            queue.clear();
            for (int i = 0; i < nx; ++i) for (int j = 0; j < nz; ++j)
                if ((i == 0 || j == 0 || i == nx - 1 || j == nz - 1) && near[index(i, j)] > grow) {out[index(i, j)] = 0; queue.push_back({i, j});}
            // ...then grown back over the thickening (not through a wall itself), as far as it was thickened.
            for (std::size_t q = 0; q < queue.size(); ++q) {
                const auto [i, j] = queue[q];
                for (const auto [di, dj] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
                    const int a = i + di, b = j + dj;
                    if (a < 0 || b < 0 || a >= nx || b >= nz || out[index(a, b)] >= 0 || wall[index(a, b)]) continue;
                    const int depth = near[index(a, b)] > grow ? 0 : out[index(i, j)] + 1;
                    if (depth > grow) continue;
                    out[index(a, b)] = depth; queue.push_back({a, b});
                }
            }
            for (int i = 0; i < nx; ++i) for (int j = 0; j < nz; ++j) if (out[index(i, j)] < 0 && !mask->on[index(i, j)]) mask->on[index(i, j)] = mask->inner[index(i, j)] = 1;
        }
    }
    return masks.emplace(path, std::move(mask)).first->second.get();
}

// Something standing on the ground: its box (for the broad look), and where it really touches.
struct Standing { Rect box; const Mask* mask; Vector2 at; float cos, sin; bool works; float foot{0}; };

class Filler {
public:
    Filler(const VerdaRegion& region, const std::vector<Street>& streets) : streets_(streets), network_(highways::network(region)) {
        // The highway network's aprons (driveway cuts through a lot's kerb), by 32 m square.
        const auto& aprons = network_.aprons();
        for (std::size_t n = 0; n < aprons.size(); ++n) {
            const auto& a = aprons[n];
            float lx = 1e30F, hx = -1e30F, lz = 1e30F, hz = -1e30F;
            for (const Vector3& p : {a.lot_left, a.lot_right, a.road_left, a.road_right}) {lx = std::min(lx, p.x); hx = std::max(hx, p.x); lz = std::min(lz, p.z); hz = std::max(hz, p.z);}
            for (int x = square(lx - 1); x <= square(hx + 1); ++x) for (int z = square(lz - 1); z <= square(hz + 1); ++z) aprons_near_[key(x, z)].push_back(n);
        }
        // Each street in the 32 m squares its edge (and a highway's verge) reaches.
        for (std::size_t n = 0; n < streets.size(); ++n) {
            const auto& st = streets[n];
            const float margin = st.half + highway_verge + 1;
            const Vector2 b{st.a.x + st.along.x * st.length, st.a.y + st.along.y * st.length};
            for (int x = square(std::min(st.a.x, b.x) - margin); x <= square(std::max(st.a.x, b.x) + margin); ++x)
                for (int z = square(std::min(st.a.y, b.y) - margin); z <= square(std::max(st.a.y, b.y) + margin); ++z)
                    near_[key(x, z)].push_back(n);
        }
        for (const auto& town : region.settlements()) {
            for (const auto& a : town.assets) {
                if (a.type == AssetType::Tree || !a.vehicle.definition.empty()) continue;
                const Rect r(a.position, a.rotation_y, a.size.x * .5F, a.size.z * .5F);
                if (paving(a)) {paved_.add(r); continue;}
                // (The map types some civic buildings as houses - the filling station, the depot: not homes with gardens.)
                const bool house = a.type == AssetType::House && a.model_path.find("/civic/") == std::string::npos;
                const bool fence = a.model_path.find("Fences") != std::string::npos || a.model_path.find("fence") != std::string::npos;
                if (!house && !fence && a.size.x * a.size.z < 2) continue;      // (lamps, bins, posts: paved round)
                if (a.size.y < .3F) continue;                                    // (paint on the road)
                if (a.position.y > TerrainHeight::sample(a.position.x, a.position.z) + 3) continue;   // (overhead: the viaduct's deck)
                if (a.model_path.ends_with("l_station.glb")) continue;          // (a station stands over its own plaza)
                // A works building: a hall, a shed, a depot, a factory. Not a house, a fence or a prop. A house
                // and a fence keep their whole box (a front garden's lawn is not filled); the rest only
                // where they meet the ground.
                const float yaw = a.rotation_y * DEG2RAD;
                stand(Standing{r, house || fence || a.model_path.empty() ? nullptr : mask_of(a.model_path), {a.position.x, a.position.z},
                               std::cos(yaw), std::sin(yaw), !house && !fence && a.size.y >= 2.5F && a.size.x * a.size.z >= 20, a.position.y});
            }
            for (const auto& b : town.buildings)
                stand(Standing{Rect(b.position, b.rotation_y, b.size.x * .5F, b.size.z * .5F), nullptr, {b.position.x, b.position.z}, 1, 0, false});
        }
    }
    // What is on the ground at a cell (a 0.5 m square at c, turned by yaw).
    // `streets`: false to look past the streets and the aprons (an edge's trim may lie over their edge).
    // `top`: an edge's trim, its top at this height: it may lie over the edge of what stands there, except
    // over a level surface of it at the trim's own height (callers check its middle is clear).
    // `exact`: an apron as it is drawn (for the trims), not with Network::on_apron's margins.
    Ground ground(Vector2 c, float yaw, float half = cell * .5F, bool streets = true, float top = -1e9F, bool exact = false) const {
        const Rect r({c.x, 0, c.y}, yaw, half, half);
        const auto hit = [&](const Rect& b) { return overlap(r, b); };
        if (const auto found = near_.find(key(square(c.x), square(c.y))); streets && found != near_.end())
            for (const float u : {-r.hx, r.hx}) for (const float v : {-r.hz, r.hz}) {
                const Vector2 p = r.point(u, v);
                for (const auto n : found->second) {
                    const auto& s = streets_[n];
                    // (Further off than any margin along or across it can't be in reach: no square root.)
                    const float x = p.x - s.a.x, z = p.y - s.a.y, t = x * s.along.x + z * s.along.y;
                    if (std::abs(z * s.along.x - x * s.along.y) - s.half > highway_verge + .05F || std::max(-t, t - s.length) > highway_verge + .05F) continue;
                    if (off(s, p) < (s.type == RoadType::Highway && !layout::in_downtown(p.x, p.y) ? highway_verge : -.03F)) return Ground::Paved;
                }
            }
        if (paved_.any(c, 1.5F, hit)) return Ground::Paved;
        bool blocked = false, works = false;
        for (int x = square(c.x - 1.5F); x <= square(c.x + 1.5F); ++x)
            for (int z = square(c.y - 1.5F); z <= square(c.y + 1.5F); ++z) {
                const auto found = standing_.find(key(x, z));
                if (found == standing_.end()) continue;
                for (const auto n : found->second) {
                    const auto& st = all_[n];
                    if (!overlap(r, st.box)) continue;
                    bool touches = !st.mask;
                    if (st.mask) {
                        Vector2 q[4];   // the cell's corners in the model's frame (round the square, in order)
                        int k = 0;
                        for (const auto [u, v] : {std::pair{-r.hx, -r.hz}, {r.hx, -r.hz}, {r.hx, r.hz}, {-r.hx, r.hz}}) {
                            const Vector2 p = r.point(u, v);
                            const float dx = p.x - st.at.x, dz = p.y - st.at.y;
                            q[k++] = {dx * st.cos - dz * st.sin, dx * st.sin + dz * st.cos};
                        }
                        touches = top > -1e8F ? st.mask->level_near(q, top - st.foot, .025F) : st.mask->touches(q);
                    }
                    if (touches) {blocked = true; works |= st.works;}
                }
            }
        if (blocked) return works ? Ground::Works : Ground::Blocked;
        if (streets && (exact ? on_apron(c) : aprons_near_.contains(key(square(c.x), square(c.y))) && network_.on_apron(c.x, c.y))) return Ground::Paved;
        return Ground::Open;   // (the water is kept off where the tiles are laid: lay() samples the land anyway)
    }
    // Tiles over the wanted cells of a grid: centre(i, j) is cell (i, j)'s middle (fractions allowed).
    template <class Centre> void lay(int nu, int nv, std::vector<char>& want, float yaw, Centre&& centre) {
        const auto wanted = [&](int i, int j) { return i >= 0 && j >= 0 && i < nu && j < nv && want[static_cast<std::size_t>(i * nv + j)]; };
        // Biggest first, at any cell (not only at multiples of the size): far fewer small leftovers. A
        // summed table per size says in one look whether a block was all wanted before this size began;
        // only then are its cells looked at one by one (a tile laid since may have taken some).
        std::vector<int> sum(static_cast<std::size_t>((nu + 1) * (nv + 1)));
        const auto at = [&](int i, int j) -> int& { return sum[static_cast<std::size_t>(i * (nv + 1) + j)]; };
        for (const auto& t : tiles) {
            for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) at(i + 1, j + 1) = at(i, j + 1) + at(i + 1, j) - at(i, j) + (wanted(i, j) ? 1 : 0);
            const int whole = t.cells * t.cells;
            for (int i = 0; i + t.cells <= nu; ++i)
                for (int j = 0; j + t.cells <= nv; ++j) {
                    if (!wanted(i, j) || at(i + t.cells, j + t.cells) - at(i, j + t.cells) - at(i + t.cells, j) + at(i, j) != whole) continue;
                    bool all = true;
                    for (int a = 0; a < t.cells && all; ++a) for (int b = 0; b < t.cells && all; ++b) all = wanted(i + a, j + b);
                    if (!all) continue;
                    // Level enough for a tile this big (the skirt hides a little under a small one).
                    // The block's corners, edge middles and middle (in cell coordinates: -0.5 is a cell's edge).
                    const float i0 = static_cast<float>(i) - .5F, j0 = static_cast<float>(j) - .5F, n = static_cast<float>(t.cells);
                    float low = 1e9F, high = -1e9F;
                    for (const float a : {0.0F, .5F, 1.0F}) for (const float b : {0.0F, .5F, 1.0F}) {
                        const Vector2 p = centre(i0 + a * n, j0 + b * n);
                        const float land = TerrainHeight::sample(p.x, p.y);
                        low = std::min(low, land); high = std::max(high, land);
                    }
                    if (high - low > (t.cells == 1 ? .3F : .1F) || low < layout::sea_level + .4F) continue;   // (level, and dry)
                    const Vector2 c = centre(i0 + n * .5F, j0 + n * .5F);
                    WorldAsset a;
                    a.id = std::string(ids) + "fill_" + std::to_string(std::lround(c.x * 100)) + "_" + std::to_string(std::lround(c.y * 100));
                    a.type = AssetType::Wall;
                    a.model_path = t.model;
                    a.position = {c.x, high - skirt, c.y};
                    const float side = static_cast<float>(t.cells) * cell;
                    a.size = {side, thick, side};
                    a.rotation_y = yaw;
                    a.vehicle.home = a.position;
                    a.vehicle.home_yaw = yaw;
                    paved_.add(Rect(a.position, yaw, side * .5F, side * .5F));
                    fresh_.push_back(std::move(a));
                    for (int u = 0; u < t.cells; ++u) for (int v = 0; v < t.cells; ++v) want[static_cast<std::size_t>((i + u) * nv + j + v)] = 0;
                }
        }
    }
    // The cells along a fill's edge: not open themselves, beside one that is. trim() paves what of them is open.
    template <class Centre> void edges_of(int nu, int nv, const std::vector<char>& want, float yaw, Centre&& centre) {
        const auto open = [&](int i, int j) { return i >= 0 && j >= 0 && i < nu && j < nv && want[static_cast<std::size_t>(i * nv + j)]; };
        for (int i = 0; i < nu; ++i)
            for (int j = 0; j < nv; ++j)
                if (!open(i, j) && (open(i - 1, j) || open(i + 1, j) || open(i, j - 1) || open(i, j + 1)))
                    edges_.push_back({centre(static_cast<float>(i), static_cast<float>(j)), yaw});
    }
    // Each edge cell in quarters: those clear of the street, the paving and what stands there get a
    // quarter-metre tile, so a fill runs up to the forecourt, the lot or the road, not half a metre short.
    void trim() {
        std::unordered_set<std::int64_t> seen;
        for (const auto& [c, yaw] : edges_) {
            if (!seen.insert((static_cast<std::int64_t>(std::lround(c.x * 8)) << 32) ^ static_cast<std::uint32_t>(std::lround(c.y * 8))).second) continue;
            const Rect cellr({c.x, 0, c.y}, yaw, cell * .5F, cell * .5F);
            for (const float u : {-.125F, .125F}) for (const float v : {-.125F, .125F}) {
                const Vector2 q = cellr.point(u, v);
                const Rect r({q.x, 0, q.y}, yaw, .125F, .125F);
                float low = 1e9F, high = -1e9F;
                for (const float a : {-.125F, 0.0F, .125F}) for (const float b : {-.125F, 0.0F, .125F}) {
                    const Vector2 p = r.point(a, b);
                    const float land = TerrainHeight::sample(p.x, p.y);
                    low = std::min(low, land); high = std::max(high, land);
                }
                if (high - low > .3F || low < layout::sea_level + .4F) continue;
                // Its middle clear of everything. Its edge may lie over a street's or an apron's edge, or the
                // edge of what stands there (a forecourt, a kerb, a wall's foot): lower or higher than it, it
                // is a kerb, not a flicker - never over other paving, or a level surface at its own height.
                if (ground(q, yaw, .05F, true, -1e9F, true) != Ground::Open) continue;
                // At its own height a level surface of what stands there (a 15 cm plinth): laid 4 cm lower, it
                // slips under that surface's edge instead of fighting it.
                float sink = 0;
                if (ground(q, yaw, .125F, false, high + thick) != Ground::Open) {
                    sink = .04F;
                    if (ground(q, yaw, .125F, false, high + thick - sink) != Ground::Open) continue;
                }
                WorldAsset a;
                a.id = std::string(ids) + "fill_" + std::to_string(std::lround(q.x * 100)) + "_" + std::to_string(std::lround(q.y * 100));
                a.type = AssetType::Wall;
                a.model_path = edge_tile;
                a.position = {q.x, high - skirt - sink, q.y};
                a.size = {.25F, thick, .25F};
                a.rotation_y = yaw;
                a.vehicle.home = a.position;
                a.vehicle.home_yaw = yaw;
                paved_.add(r);
                fresh_.push_back(std::move(a));
            }
        }
        edges_.clear();
    }
    // Every open cell of a rectangle (centre, yaw, half sizes) paved.
    void area(Vector2 at, float yaw, float half_u, float half_v) {
        const Rect frame({at.x, 0, at.y}, yaw, half_u, half_v);
        const int nu = static_cast<int>(half_u * 2 / cell), nv = static_cast<int>(half_v * 2 / cell);
        const auto centre = [&](float i, float j) { return frame.point(-half_u + (i + .5F) * cell, -half_v + (j + .5F) * cell); };
        std::vector<char> want(static_cast<std::size_t>(nu * nv), 0);
        for (int i = 0; i < nu; ++i) for (int j = 0; j < nv; ++j) {
            const Vector2 c = centre(static_cast<float>(i), static_cast<float>(j));
            const Ground g = ground(c, yaw);
            want[static_cast<std::size_t>(i * nv + j)] = g == Ground::Open;
            // (A cell in an apron's margin - beside a driveway - is an edge too.)
            if (g == Ground::Paved && apron_margin(c)) edges_.push_back({c, yaw});
        }
        edges_of(nu, nv, want, yaw, centre);
        lay(nu, nv, want, yaw, centre);
    }
    // From the middle of each side of a plaza, a path out to the nearest paving or street: the shortest.
    void path_from(Vector2 at, float yaw, float half_u, float half_v) {
        const Rect frame({at.x, 0, at.y}, yaw, half_u, half_v);
        const int across = static_cast<int>(path_width / cell), reach = static_cast<int>(path_reach / cell);
        int best = reach + 1, best_side = -1;
        for (int side = 0; side < 4; ++side) {
            const auto centre = [&](float i, float j) {   // i along the path (out from the side), j across it
                const float out = (i + .5F) * cell, w = -path_width * .5F + (j + .5F) * cell;
                switch (side) {
                    case 0: return frame.point(half_u + out, w);
                    case 1: return frame.point(-half_u - out, w);
                    case 2: return frame.point(w, half_v + out);
                    default: return frame.point(w, -half_v - out);
                }
            };
            for (int i = 0; i < reach && i < best; ++i) {
                bool paved = false, blocked = false;
                for (int j = 0; j < across; ++j) {
                    const auto g = ground(centre(static_cast<float>(i), static_cast<float>(j)), yaw);
                    paved |= g == Ground::Paved;
                    blocked |= g == Ground::Blocked || g == Ground::Works;
                }
                if (paved) {best = i; best_side = side; break;}
                if (blocked) break;
            }
        }
        if (best_side < 0 || best == 0) return;
        const int side = best_side;
        const auto centre = [&](float i, float j) {
            const float out = (i + .5F) * cell, w = -path_width * .5F + (j + .5F) * cell;
            switch (side) {
                case 0: return frame.point(half_u + out, w);
                case 1: return frame.point(-half_u - out, w);
                case 2: return frame.point(w, half_v + out);
                default: return frame.point(w, -half_v - out);
            }
        };
        std::vector<char> want(static_cast<std::size_t>((best + 1) * across), 0);
        for (int i = 0; i < best; ++i) for (int j = 0; j < across; ++j)
            want[static_cast<std::size_t>(i * across + j)] = ground(centre(static_cast<float>(i), static_cast<float>(j)), yaw) == Ground::Open;
        edges_of(best + 1, across, want, yaw, centre);   // (and the row where it meets the paving)
        lay(best, across, want, yaw, centre);
    }
    // Beside each street's pavement, out to the lot, apron or works building it stops short of.
    // (Again for the streets near what the last round laid - a gap paved on one street can close the next
    // one's - until a round lays nothing.)
    // The edges are trimmed after each round too: a trim can be what the next street's gap runs up to.
    void gaps() {
        std::vector<char> look(streets_.size(), 1);
        for (int round = 0; round < 8; ++round) {
            const std::size_t before = fresh_.size();
            gaps(look);
            trim();
            if (fresh_.size() == before) break;
            std::fill(look.begin(), look.end(), 0);
            std::unordered_set<std::int64_t> touched;
            for (std::size_t t = before; t < fresh_.size(); ++t) touched.insert(key(square(fresh_[t].position.x), square(fresh_[t].position.z)));
            for (const auto k : touched) if (const auto found = near_.find(k); found != near_.end()) for (const auto n : found->second) look[n] = 1;
        }
    }
    void gaps(const std::vector<char>& look) {
        for (std::size_t n = 0; n < streets_.size(); ++n) {
            const auto& s = streets_[n];
            if (!look[n] || s.type != RoadType::Asphalt || s.half < 3 || s.length < 8) continue;
            const float yaw = std::atan2(-s.along.y, s.along.x) * RAD2DEG;
            for (const float side : {-1.0F, 1.0F}) {
                const Vector2 out{-s.along.y * side, s.along.x * side};
                // (Room for the pavement itself, up to 4 m, and then the gap's 6 m beyond it.)
                const int nu = static_cast<int>(s.length / cell), nv = static_cast<int>((gap_reach + 4) / cell), most = static_cast<int>(gap_reach / cell);
                std::vector<char> want(static_cast<std::size_t>(nu * nv), 0);
                // The grid starts at the street's edge; a column's pavement is skipped, then its gap measured.
                const auto centre = [&](float i, float j) {
                    const float along = (i + .5F) * cell, across = s.half + (j + .5F) * cell;
                    return Vector2{s.a.x + s.along.x * along + out.x * across, s.a.y + s.along.y * along + out.y * across};
                };
                for (int i = 0; i < nu; ++i) {
                    int j = 0;
                    while (j < nv && ground(centre(static_cast<float>(i), static_cast<float>(j)), yaw) == Ground::Paved) {
                        // (The pavement's own band: where a strip stops short of a driveway, trimmed to its edge.)
                        const Vector2 c = centre(static_cast<float>(i), static_cast<float>(j));
                        if (apron_margin(c)) edges_.push_back({c, yaw});
                        ++j;
                    }
                    if (j == 0 || j >= nv) continue;                     // (no pavement here, or nothing but paving)
                    const int from = j;
                    Ground g = Ground::Open;
                    while (j < nv && (g = ground(centre(static_cast<float>(i), static_cast<float>(j)), yaw)) == Ground::Open) ++j;
                    if (j >= nv || j == from || j - from > most || (g != Ground::Paved && g != Ground::Works)) continue;   // (a lawn, a house, nothing near)
                    for (int k = from; k < j; ++k) want[static_cast<std::size_t>(i * nv + k)] = 1;
                    // (Where the gap meets the pavement and what it ran up to: trimmed to the edge.)
                    edges_.push_back({centre(static_cast<float>(i), static_cast<float>(from - 1)), yaw});
                    edges_.push_back({centre(static_cast<float>(i), static_cast<float>(j)), yaw});
                }
                lay(nu, nv, want, yaw, centre);
            }
        }
    }
    std::vector<WorldAsset>& fresh() { return fresh_; }
private:
    static int square(float v) { return static_cast<int>(std::floor(v / 32)); }
    static std::int64_t key(int x, int z) { return (static_cast<std::int64_t>(x) << 32) ^ static_cast<std::uint32_t>(z); }
    const std::vector<Street>& streets_;
    std::unordered_map<std::int64_t, std::vector<std::size_t>> near_;   // streets by 32 m square
    std::unordered_map<std::int64_t, std::vector<std::size_t>> aprons_near_;   // aprons by 32 m square
    // On an apron as it is drawn: Network::on_apron's own shape (from the lot's front edge out to the road's,
    // wider there if it flares) without its margins - 2% of a lot's width either side, half a metre at a
    // filling station, would leave that much grass beside a driveway.
    [[nodiscard]] bool on_apron(Vector2 c) const {
        const auto found = aprons_near_.find(key(square(c.x), square(c.y)));
        if (found == aprons_near_.end()) return false;
        for (const auto n : found->second) {
            const auto& a = network_.aprons()[n];
            const Vector2 o{(a.lot_left.x + a.lot_right.x) * .5F, (a.lot_left.z + a.lot_right.z) * .5F};
            const Vector2 e1{a.lot_right.x - a.lot_left.x, a.lot_right.z - a.lot_left.z}, road{a.road_right.x - a.road_left.x, a.road_right.z - a.road_left.z};
            const Vector2 e2{(a.road_left.x + a.road_right.x) * .5F - o.x, (a.road_left.z + a.road_right.z) * .5F - o.y}, q{c.x - o.x, c.y - o.y};
            const float e2e2 = e2.x * e2.x + e2.y * e2.y, lot = std::hypot(e1.x, e1.y);
            if (e2e2 < 1e-6F || lot < 1e-3F) continue;
            const float v = (q.x * e2.x + q.y * e2.y) / e2e2;
            const float u = (q.x * e1.x + q.y * e1.y) / (lot * (lot + (std::hypot(road.x, road.y) - lot) * std::clamp(v, 0.0F, 1.0F))) + .5F;
            if (u >= 0 && u <= 1 && v >= 0 && v <= 1) return true;
        }
        return false;
    }
    // In an apron's margin: Network::on_apron says apron, the apron as drawn does not (beside a driveway,
    // where a pavement strip stops short of it): a cell to trim to the drawn edge.
    [[nodiscard]] bool apron_margin(Vector2 c) const {
        return aprons_near_.contains(key(square(c.x), square(c.y))) && network_.on_apron(c.x, c.y) && !on_apron(c);
    }
    const highways::Network& network_;
    void stand(const Standing& st) {
        const std::size_t n = all_.size();
        all_.push_back(st);
        const float reach = st.box.reach();
        for (int x = square(st.box.at.x - reach); x <= square(st.box.at.x + reach); ++x)
            for (int z = square(st.box.at.y - reach); z <= square(st.box.at.y + reach); ++z) standing_[key(x, z)].push_back(n);
    }
    Index paved_;
    std::vector<Standing> all_;                                              // what stands on the ground
    std::unordered_map<std::int64_t, std::vector<std::size_t>> standing_;   // ... by 32 m square
    std::vector<WorldAsset> fresh_;
    std::vector<std::pair<Vector2, float>> edges_;   // cells along the fills' edges, and their grid's turn
};
}

int fill(VerdaRegion& region, const std::vector<Street>& streets) {
#ifdef OUTLAND_DEV_TOOLS
    // OUTLAND_DEV_FILL=0: no fills, as before (to compare).
    if (const char* v = std::getenv("OUTLAND_DEV_FILL"); v && *v == '0') return 0;
#endif
    Filler filler(region, streets);
    // Verda Transporto's yard, all of it (BUG-053): the truck park, the hall's front, the diesel lane, and
    // on its east side out to the road through the gantry (x = -476, 14 m wide: its edge 7 m past the yard).
    constexpr float yard_x1 = layout::freight_x1 + 7;
    filler.area({(layout::freight_x0 + yard_x1) * .5F, (layout::freight_z0 + layout::freight_z1) * .5F}, 0,
                (yard_x1 - layout::freight_x0) * .5F, (layout::freight_z1 - layout::freight_z0) * .5F);
    // Each La Levita stop (BUG-056): a plaza under the station, and a path to the nearest paving.
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            if (!a.model_path.ends_with("l_station.glb")) continue;
            const Vector2 at{a.position.x, a.position.z};
            filler.area(at, a.rotation_y, plaza_half_x, plaza_half_z);
            filler.path_from(at, a.rotation_y, plaza_half_x, plaza_half_z);
        }
    // Beside the pavements, out to what they stop short of (BUG-051).
    // (Each round of them trims its edges to the quarter metre, and the yards' and stations' edges with the first.)
    filler.gaps();
    auto& fresh = filler.fresh();
    const int laid = static_cast<int>(fresh.size());
    auto& towns = region.runtime_settlements();
    towns.front().assets.insert(towns.front().assets.end(), std::make_move_iterator(fresh.begin()), std::make_move_iterator(fresh.end()));
    return laid;
}

Report install(VerdaRegion& region) {
    Report report;
    if (!region.coastal_layout()) return report;
    const auto streets = streets_of(region);
    report.fences = set_back_fences(region, streets);
    // (Again while there is anything to do: a scrap taken up leaves room for a proper piece.)
    // The fills go round with it: a filled gap can join a short run of pavement on, and a new run can
    // open the next gap.
    for (int pass = 0; pass < 6; ++pass) {
        int lifted = 0, laid = 0;
        pave(region, streets, lifted, laid);
        // (The fills settle by themselves: again only when the pavement changed under them.)
        const int filled = pass == 0 || lifted + laid > 0 ? fill(region, streets) : 0;
        report.lifted += lifted;
        report.laid += laid;
        report.filled += filled;
        if (lifted + laid + filled == 0) break;
    }
    physics::WorldCollision::invalidate_index();
    stand_lamps(region, streets, report.turned, report.moved, report.stood);
    physics::WorldCollision::invalidate_index();
    return report;
}

}
