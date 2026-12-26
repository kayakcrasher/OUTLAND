#ifdef OUTLAND_JUNCTIONS
#include "outland/engine/junctions/Surface.hpp"
#include "outland/engine/junctions/Bank.hpp"
#include "outland/engine/junctions/Mouth.hpp"
#endif
#ifdef OUTLAND_COAST
#include "outland/world/insulo/Insulo.hpp"
#endif
#include "outland/engine/render/HighwayRender.hpp"
#include "outland/engine/render/WorldShading.hpp"
#include "outland/world/Highways.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/RegionGeometry.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <raymath.h>
#include <array>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <utility>
#include <cstdlib>
#include <functional>
#include <tuple>
#include <string>
#include <vector>

namespace outland::engine::highway {
namespace {
namespace hw = world::highways;
constexpr float lift = .1F;              // above the land (other roads ride .06 up, so a highway covers their ends)
constexpr float texture_across = 7.0F;   // road4.png spans the two lanes of a carriageway
constexpr float texture_along = 14.0F;   // its 2:1 image: a dash every 7 m
const Color asphalt_tint{214, 214, 210, 255};
const Color gravel{148, 140, 118, 255};

struct Resources {
    bool tried{false};
    Texture2D lanes{}, plain{};
    Model barrier{};
    bool barrier_loaded{false};
};
std::string resolve(const char* path) {
    const std::string packaged = std::string(GetApplicationDirectory()) + path;
    return FileExists(packaged.c_str()) ? packaged : std::string(path);
}
Texture2D texture(const char* path) {
    Texture2D t = LoadTexture(resolve(path).c_str());
    if (t.id == 0) return t;
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return t;
}
Resources& resources() {
    static Resources r;
    if (r.tried) return r;
    r.tried = true;
    r.lanes = texture("assets/verda/urban/textures/road4.png");
    r.plain = texture("assets/verda/urban/textures/road3.png");
    const std::string barrier = resolve("assets/verda/urban/Cones & Barriers/Concrete Barriers/Jersey_barrier.glb");
    if (FileExists(barrier.c_str())) {
        r.barrier = LoadModel(barrier.c_str());
        r.barrier_loaded = r.barrier.meshCount > 0;
        if (r.barrier_loaded) engine::render::shade_model(r.barrier);
    }
    return r;
}

struct Frame {
    Vector3 centre, cross;   // cross: to the right, scaled for the mitre
    Vector3 heading;         // unit, along the road
};

// The roadway's height at (x, z) for a road heading `heading`: the ring's bridge deck where it
// crosses over a spoke, the graded land everywhere else.
float roadway(float x, float z, Vector3 heading) {
    float y = 0;
    if (hw::deck(x, z, y, &heading)) return y;
    return world::terrain::TerrainHeight::sample(x, z);
}

// One strip of the cross-section (offsets in metres, + to the right) between two frames; the
// offsets at b may differ from a's (a strip trimmed where it runs onto another road).
void strip(const Frame& a, const Frame& b, float sa, float sb, float o0, float o1, float v0, float v1, float above,
           float o0b, float o1b) {
    const auto at = [&](const Frame& f, float o) {
        const float x = f.centre.x + f.cross.x * o, z = f.centre.z + f.cross.z * o;
        return Vector3{x, roadway(x, z, f.heading) + above, z};
    };
    const Vector3 p00 = at(a, o0), p01 = at(a, o1), p10 = at(b, o0b), p11 = at(b, o1b);
    const float u0 = sa / texture_along, u1 = sb / texture_along;
#ifdef OUTLAND_JUNCTIONS
    if (junctions::approach({p00,p01,p11,p10},above)) return;
#endif
    // Counter-clockwise seen from above (the cross vector points to the road's right).
    rlTexCoord2f(u0, v0); rlVertex3f(p00.x, p00.y, p00.z);
    rlTexCoord2f(u1, v1); rlVertex3f(p11.x, p11.y, p11.z);
    rlTexCoord2f(u1, v0); rlVertex3f(p10.x, p10.y, p10.z);
    rlTexCoord2f(u0, v0); rlVertex3f(p00.x, p00.y, p00.z);
    rlTexCoord2f(u0, v1); rlVertex3f(p01.x, p01.y, p01.z);
    rlTexCoord2f(u1, v1); rlVertex3f(p11.x, p11.y, p11.z);
}
void strip(const Frame& a, const Frame& b, float sa, float sb, float o0, float o1, float v0, float v1, float above) {
    strip(a, b, sa, sb, o0, o1, v0, v1, above, o0, o1);
}

// Where a slip road runs onto the ring (the merge, the diverge), how far from its centre line it
// may draw toward the ring before it would lie on the ring's own surface: to the ring's paved edge
// (`paved`) and to its verge's outer edge (`verge`), in metres toward the ring's `side` (+1: the
// slip road's right) - negative once that edge is past the centre line. With no overlap both are
// a long way off.
struct RingEdge { float side, paved, verge; };
RingEdge ring_edge(const Frame& f, float half) {
    float side = 0, deck_y = 0;
    const float gap = hw::gore_at(f.centre, f.heading, half, side);
    if (gap >= 0 || hw::deck(f.centre.x, f.centre.z, deck_y)) return {side, 1e4F, 1e4F};
    return {side, half + gap + hw::verge, half + gap};
}
// [o0, o1] trimmed to stop `reach` metres toward `side` (an empty strip when nothing is left).
std::pair<float, float> trim(float o0, float o1, float side, float reach) {
    if (side > 0) o1 = std::min(o1, reach); else o0 = std::max(o0, -reach);
    return {o0, std::max(o0, o1)};
}

// How much of the ring's gravel verge the mouth of Marŝtono's road takes up here (world/insulo).
float verge_cut([[maybe_unused]] const Frame& f, [[maybe_unused]] float side) {
#if defined(OUTLAND_COAST) && defined(OUTLAND_JUNCTIONS)
    const float o = side * hw::paved_half;
    const auto p = world::insulo::beside_road(f.centre.x + f.cross.x * o, f.centre.z + f.cross.z * o);
    if (p.x > world::insulo::ring && p.x < world::insulo::mouth_to) return std::min(hw::verge, world::insulo::mouth_depth(p.y));
#endif
    return 0;
}

bool inside(const std::vector<hw::Span>& spans, float s) {
    return std::any_of(spans.begin(), spans.end(), [&](const hw::Span& span) { return s >= span.from && s <= span.to; });
}

// A box with its bottom at y0 and top at y1, `length` along `along` and `width` across it (both
// horizontal units), lit from above-ish.
// raylib's rlSetTexture(0) does not go back to plain white: it keeps whatever texture was last set
// (here the asphalt), so concrete, kerbs and white lines came out dark and brown. 0 means plain.
void plain_or(unsigned int texture) { rlSetTexture(texture ? texture : rlGetTextureIdDefault()); }

// The land as drawn near the highways: 2 m cells (TerrainWorld::kRoadResolution in a 128 m chunk),
// each split in two triangles. Its height anywhere is at most the highest of the cell's corners, which
// at the foot of a steep bank stands well above the land's true height there - so anything laid
// over the land to hide it goes by this, not by TerrainHeight::sample alone.
float drawn_land_top(float x, float z) {
    constexpr float cell = 2;
    const float x0 = std::floor(x / cell) * cell, z0 = std::floor(z / cell) * cell;
    float top = -1e9F;
    for (const float cx : {x0, x0 + cell}) for (const float cz : {z0, z0 + cell}) top = std::max(top, world::terrain::TerrainHeight::sample(cx, cz));
    return top;
}

void box(Vector3 centre, Vector3 along, float length, float width, float y0, float y1, Color colour) {
    const Vector3 side{-along.z, 0, along.x};
    const auto corner = [&](float a, float s, float y) {
        return Vector3{centre.x + along.x * a * length * .5F + side.x * s * width * .5F, y, centre.z + along.z * a * length * .5F + side.z * s * width * .5F};
    };
    const auto face = [&](Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3, float light) {
        const auto c = [&](unsigned char v) { return static_cast<unsigned char>(std::clamp(v * light, 0.0F, 255.0F)); };
        rlColor4ub(c(colour.r), c(colour.g), c(colour.b), colour.a);
        rlVertex3f(p0.x, p0.y, p0.z); rlVertex3f(p1.x, p1.y, p1.z); rlVertex3f(p2.x, p2.y, p2.z);
        rlVertex3f(p0.x, p0.y, p0.z); rlVertex3f(p2.x, p2.y, p2.z); rlVertex3f(p3.x, p3.y, p3.z);
    };
    plain_or(0);
    rlBegin(RL_TRIANGLES);
    // (Both windings, so every face shows whichever way round it is seen.)
    for (const bool flip : {false, true}) {
        const auto f = [&](Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3, float light) { if (flip) face(p3, p2, p1, p0, light); else face(p0, p1, p2, p3, light); };
        f(corner(-1, -1, y1), corner(-1, 1, y1), corner(1, 1, y1), corner(1, -1, y1), 1.0F);      // top
        f(corner(-1, -1, y0), corner(1, -1, y0), corner(1, 1, y0), corner(-1, 1, y0), .72F);      // underside
        f(corner(-1, -1, y0), corner(-1, -1, y1), corner(1, -1, y1), corner(1, -1, y0), .8F);
        f(corner(-1, 1, y0), corner(1, 1, y0), corner(1, 1, y1), corner(-1, 1, y1), .8F);
        f(corner(-1, -1, y0), corner(-1, 1, y0), corner(-1, 1, y1), corner(-1, -1, y1), .7F);
        f(corner(1, -1, y0), corner(1, -1, y1), corner(1, 1, y1), corner(1, 1, y0), .7F);
    }
    rlEnd();
}

// Guardrails over segments [begin, end) of a road (2 m each): a steel beam on wooden posts, every
// post on the land at its foot, the beam following the roadway's grade.
void guardrails(const std::vector<hw::Rail>& rails, float length, int segments, int begin, int end, const std::function<Frame(float)>& frame) {
    if (rails.empty() || segments <= 0) return;
    const float from = length * begin / segments, to = length * end / segments;
    const Color steel{188, 192, 196, 255}, shade{150, 154, 160, 255}, post{122, 98, 72, 255};
    for (const auto& rail : rails) {
        const float s0 = std::max(from, rail.from), s1 = std::min(to, rail.to);
        if (s1 <= s0) continue;
        const auto point = [&](float s) {
            const Frame f = frame(s);
            const float x = f.centre.x + f.cross.x * rail.offset, z = f.centre.z + f.cross.z * rail.offset;
            return Vector3{x, roadway(x, z, f.heading), z};
        };
        // Posts every 2 m from the rail's start (so chunks agree where they fall).
        for (float s = rail.from + std::ceil((s0 - rail.from) / 2) * 2; s < s1; s += 2) {
            const Frame f = frame(s);
            const Vector3 p = point(s);
            box(p, f.heading, .16F, .2F, p.y - .5F, p.y + .72F, post);
        }
#ifdef OUTLAND_JUNCTIONS
        const float tail = std::fmod(rail.to - rail.from, 2.F);
        if (s1 == rail.to && (tail == 0 || tail > .6F)) {
            const auto p=point(s1);
            box(p,frame(s1).heading,.16F,.2F,p.y-.5F,p.y+.72F,post);
        }
#endif
        // The beam: a W-section (a lighter upper face, a shaded lower one), both sides showing.
        plain_or(0);
        rlBegin(RL_TRIANGLES);
        const int count = std::max(1, static_cast<int>(std::ceil((s1 - s0) / 2)));
        for (int k = 0; k < count; ++k) {
            const float a = s0 + (s1 - s0) * k / count, b = s0 + (s1 - s0) * (k + 1) / count;
            const Vector3 p = point(a), q = point(b);
            for (const auto& [lo, hi, colour] : {std::tuple{.42F, .58F, shade}, std::tuple{.58F, .74F, steel}}) {
                rlColor4ub(colour.r, colour.g, colour.b, colour.a);
                const Vector3 p0{p.x, p.y + lo, p.z}, p1{p.x, p.y + hi, p.z}, q0{q.x, q.y + lo, q.z}, q1{q.x, q.y + hi, q.z};
                for (const bool flip : {false, true}) {
                    const auto v = [](Vector3 w) { rlVertex3f(w.x, w.y, w.z); };
                    if (!flip) {v(p0); v(q0); v(q1); v(p0); v(q1); v(p1);}
                    else {v(p0); v(q1); v(q0); v(p0); v(p1); v(q1);}
                }
            }
        }
        rlEnd();
    }
}


// A ring bridge over an interchange's roundabout: the deck slab under the ring's roadway, a parapet
// along each edge, an abutment at each end holding back the embankment, two piers on the island,
// and the island itself (a kerb and a lawn); retaining walls between the climbing ring and the slip
// roads beside it.
void bridge(const hw::Interchange& x) {
    const Color concrete{208, 204, 194, 255}, dark{186, 182, 172, 255}, kerb{218, 214, 204, 255};
    const Vector3 along = x.ring_forward, outward = Vector3Normalize({x.at.x, 0, x.at.z});
    float deck = 0;
    if (!hw::deck(x.at.x, x.at.z, deck, &along)) return;
    const float under = world::terrain::TerrainHeight::sample(x.at.x, x.at.z);
    const float span = 2 * hw::deck_half, width = 2 * (hw::paved_half + hw::verge);
    // (The ring curves gently over the 100 m: the slab in four pieces.)
    const float radius = std::hypot(x.at.x, x.at.z), bearing = std::atan2(x.at.z, x.at.x);
    const float sense = along.x * -std::sin(bearing) + along.z * std::cos(bearing) > 0 ? 1.0F : -1.0F;
    const auto ring_point = [&](float s, float lateral) {
        const float b = bearing + sense * s / radius, r = radius + lateral;
        return Vector3{r * std::cos(b), 0, r * std::sin(b)};
    };
    const auto ring_along = [&](float s) { const float b = bearing + sense * s / radius; return Vector3{-std::sin(b) * sense, 0, std::cos(b) * sense}; };
    for (int k = 0; k < 4; ++k) {
        const float s = -hw::deck_half + span * (static_cast<float>(k) + .5F) / 4;
        const Vector3 c = ring_point(s, 0), d = ring_along(s);
        float y = deck;
        hw::deck(c.x, c.z, y, &d);
#ifdef OUTLAND_JUNCTIONS
        box(c,d,span/4+.2F,width,y-1.1F,y-.08F,concrete);
#else
        box(c, d, span / 4 + .2F, width, y - 1.1F, y + lift - .02F, concrete);                     // the slab
#endif
        for (const float side : {-1.0F, 1.0F})
            box(ring_point(s, side * hw::parapet), d, span / 4 + .2F, .5F, y, y + 1.05F, concrete);   // parapets
    }
    for (const float side : {-1.0F, 1.0F}) {
        const float s = side * (hw::roundabout_pad + .6F);
        const Vector3 c = ring_point(s, 0), d = ring_along(s);
        float y = deck;
        hw::deck(c.x, c.z, y, &d);
        box(c, d, 1.2F, 2 * hw::grade_flat + 2, under - .5F, y - 1.0F, dark);                      // abutments
        // Slope paving under the bridge's end: wherever the embankment's end runs out under the deck
        // in front of the abutment, it is paved in concrete (no cones of grass under the bridge).
        {
            constexpr float cell = 1.0F;
            const float reach_in = 16;   // from the abutment toward the island
            const auto paved_at = [&](float t, float l) {
                const Vector3 q = ring_point(side * t, l), way = ring_along(side * t);
                float top = drawn_land_top(q.x, q.z) + .08F, over = 0;
                if (hw::deck(q.x, q.z, over, &way)) top = std::min(top, over - .3F);   // inside the slab, not up through the road
                return Vector3{q.x, top, q.z};
            };
            plain_or(0);
            rlBegin(RL_TRIANGLES);
            for (float t = hw::roundabout_pad + .6F - reach_in; t < hw::roundabout_pad + .6F; t += cell)
                for (float l = -(hw::slip_offset - hw::slip_width * .5F); l < hw::slip_offset - hw::slip_width * .5F; l += cell) {
                    const Vector3 a0 = paved_at(t, l), a1 = paved_at(t, l + cell), b0 = paved_at(t + cell, l), b1 = paved_at(t + cell, l + cell);
                    if (std::max({a0.y, a1.y, b0.y, b1.y}) - .08F < under + .15F) continue;   // level: the pad
                    const Color c = (static_cast<int>(t) + static_cast<int>(l + 40)) % 2 ? concrete : kerb;
                    rlColor4ub(c.r, c.g, c.b, 255);
                    for (const bool flip : {false, true}) {
                        if (!flip) {rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b0.x, b0.y, b0.z); rlVertex3f(b1.x, b1.y, b1.z);
                                    rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b1.x, b1.y, b1.z); rlVertex3f(a1.x, a1.y, a1.z);}
                        else       {rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b1.x, b1.y, b1.z); rlVertex3f(b0.x, b0.y, b0.z);
                                    rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(a1.x, a1.y, a1.z); rlVertex3f(b1.x, b1.y, b1.z);}
                    }
                }
            rlEnd();
        }
        // Wing walls: the abutment's face carried on out to the slip roads, square to the ring,
        // holding back the end of the embankment (no green cone of land beside the abutment). Each
        // metre as high as the land just behind it.
#ifdef OUTLAND_JUNCTIONS
        for (float lateral:{-1.F,1.F}) junctions::retaining(x,side,lateral,under,y-1.F);
#else
        for (const float lateral : {-1.0F, 1.0F})
            for (float l = hw::grade_flat + 1; l < hw::slip_offset - hw::slip_width * .5F; l += 1) {
                float top = under;
                for (const float back : {.6F, 2.0F, 4.0F}) {
                    const Vector3 q = ring_point(s + side * back, lateral * (l + .5F));
                    top = std::max(top, drawn_land_top(q.x, q.z));
                }
                if (top - under < .3F) break;
                box(ring_point(s, lateral * (l + .5F)), d, 1.2F, 1.05F, under - .5F, std::min(top + .25F, y - 1.0F), dark);
            }
#endif
        box(ring_point(side * hw::pier_along, 0), ring_along(side * hw::pier_along), 2.4F, 5, under, deck - 1.1F, dark);   // piers
        // Retaining walls: the ring's embankment beside each slip road while it climbs, faced in
        // concrete over the whole bank, from where it leaves the ring's verge to where it meets the
        // slip road's shoulder (following the land, so no grass shows through it), with a coping
        // along its top.
#ifndef OUTLAND_JUNCTIONS
        for (const float lateral : {-1.0F, 1.0F}) {
            constexpr int across = 12;
            struct Post { std::array<Vector3, across + 1> p; Vector3 top; float high, low; };
            std::vector<Post> run;
            const auto flush = [&] {
                if (run.size() >= 2) {
                    plain_or(0);
                    rlBegin(RL_TRIANGLES);
                    for (std::size_t k = 0; k + 1 < run.size(); ++k) {
                        const Color c = (k / 2) % 2 ? concrete : dark;   // cast in 4 m panels
                        rlColor4ub(c.r, c.g, c.b, 255);
                        for (int j = 0; j < across; ++j) {
                            const Vector3 a0 = run[k].p[j], a1 = run[k].p[j + 1], b0 = run[k + 1].p[j], b1 = run[k + 1].p[j + 1];
                            rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b0.x, b0.y, b0.z); rlVertex3f(b1.x, b1.y, b1.z);
                            rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b1.x, b1.y, b1.z); rlVertex3f(a1.x, a1.y, a1.z);
                            rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b1.x, b1.y, b1.z); rlVertex3f(b0.x, b0.y, b0.z);
                            rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(a1.x, a1.y, a1.z); rlVertex3f(b1.x, b1.y, b1.z);
                        }
                    }
                    // A skirt from its foot down into the slip road's shoulder (the foot rides the
                    // land's drawn triangles, a little above the shoulder itself).
                    rlColor4ub(dark.r, dark.g, dark.b, 255);
                    for (std::size_t k = 0; k + 1 < run.size(); ++k) {
                        const Vector3 a1 = run[k].p[across], b1 = run[k + 1].p[across];
                        const Vector3 a0{a1.x, run[k].low - .3F, a1.z}, b0{b1.x, run[k + 1].low - .3F, b1.z};
                        rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b0.x, b0.y, b0.z); rlVertex3f(b1.x, b1.y, b1.z);
                        rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b1.x, b1.y, b1.z); rlVertex3f(a1.x, a1.y, a1.z);
                        rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(b1.x, b1.y, b1.z); rlVertex3f(b0.x, b0.y, b0.z);
                        rlVertex3f(a0.x, a0.y, a0.z); rlVertex3f(a1.x, a1.y, a1.z); rlVertex3f(b1.x, b1.y, b1.z);
                    }
                    rlEnd();
                    for (std::size_t k = 0; k + 1 < run.size(); ++k) {   // the coping, square on the top
                        const Vector3 a = run[k].top, b = run[k + 1].top;
                        const float y = (run[k].high + run[k + 1].high) * .5F;
                        box(Vector3Lerp(a, b, .5F), Vector3Normalize(Vector3Subtract(b, a)), Vector3Distance(a, b) + .05F, .5F, y - .15F, y + .25F, kerb);
                    }
                }
                run.clear();
            };
            const float from_lat = hw::paved_half + hw::verge, to_lat = hw::slip_offset - hw::slip_width * .5F - .2F;
            for (float t = hw::roundabout_pad + .6F; t < hw::slip_reach - 10; t += 2) {
                const auto land = [&](float l) { const Vector3 q = ring_point(side * t, lateral * l); return Vector3{q.x, world::terrain::TerrainHeight::sample(q.x, q.z), q.z}; };
                const Vector3 top = land(from_lat), foot = land(to_lat);
                if (top.y - foot.y < .4F) {flush(); continue;}
                Post post{};
                post.top = top;
                post.high = drawn_land_top(top.x, top.z);
                post.low = foot.y;
                for (int j = 0; j <= across; ++j) {
                    Vector3 q = land(from_lat + (to_lat - from_lat) * static_cast<float>(j) / across);
                    q.y = drawn_land_top(q.x, q.z) + .08F;   // over the land's triangles as drawn
                    post.p[static_cast<std::size_t>(j)] = q;
                }
                run.push_back(post);
            }
            flush();
        }
#endif
    }
    // The island: a kerb round the land's own grass, under the bridge, inside a cobbled truck apron.
    const float island = hw::island_radius, lane_edge = hw::roundabout_radius - hw::roundabout_width * .5F;
    constexpr int pieces = 40;
    plain_or(0);
    rlBegin(RL_TRIANGLES);
    for (int k = 0; k < pieces; ++k) {
        const float a0 = 2 * PI * k / pieces, a1 = 2 * PI * (k + 1) / pieces;
        const auto at = [&](float a, float r) { return Vector3{x.at.x + std::cos(a) * r, under + .05F, x.at.z + std::sin(a) * r}; };
        const Vector3 i0 = at(a0, island), i1 = at(a1, island), o0 = at(a0, lane_edge + .5F), o1 = at(a1, lane_edge + .5F);   // under the lane's edge: no gap
        const Color setts = k % 2 ? Color{150, 140, 128, 255} : Color{138, 128, 118, 255};   // red-grey setts, banded
        rlColor4ub(setts.r, setts.g, setts.b, 255);
        rlVertex3f(i0.x, i0.y, i0.z); rlVertex3f(o1.x, o1.y, o1.z); rlVertex3f(o0.x, o0.y, o0.z);
        rlVertex3f(i0.x, i0.y, i0.z); rlVertex3f(i1.x, i1.y, i1.z); rlVertex3f(o1.x, o1.y, o1.z);
    }
    rlEnd();
    for (int k = 0; k < pieces; ++k) {
        const float a = 2 * PI * (k + .5F) / pieces;
        const Vector3 c{x.at.x + std::cos(a) * (island - .25F), 0, x.at.z + std::sin(a) * (island - .25F)};
        box(c, {-std::sin(a), 0, std::cos(a)}, 2 * PI * island / pieces + .15F, .5F, under, under + .12F, kerb);   // low: mountable
    }
}

void barrier(const Model& model, Vector3 a, Vector3 b) {
    const Vector3 along = Vector3Normalize(Vector3Subtract(b, a));
    const Vector3 up = Vector3Normalize(Vector3Subtract({0, 1, 0}, Vector3Scale(along, along.y)));
    const Vector3 side = Vector3CrossProduct(along, up);
    const Vector3 origin = Vector3Lerp(a, b, .5F);
    const Vector3 sun = Vector3Normalize({.35F, .85F, .4F});
    for (int m = 0; m < model.meshCount; ++m) {
        const Mesh& mesh = model.meshes[m];
        if (!mesh.vertices) continue;
        const int material = model.meshMaterial ? model.meshMaterial[m] : 0;
        const unsigned int texture = material < model.materialCount && model.materials[material].maps
            ? model.materials[material].maps[MATERIAL_MAP_ALBEDO].texture.id : 0;
        plain_or(texture);
        rlBegin(RL_TRIANGLES);
        const int count = mesh.indices ? mesh.triangleCount * 3 : mesh.vertexCount;
        for (int k = 0; k < count; ++k) {
            const int v = mesh.indices ? mesh.indices[k] : k;
            const float* p = mesh.vertices + v * 3;
            if (mesh.normals) {
                const float* n = mesh.normals + v * 3;
                const Vector3 world_normal = Vector3Add(Vector3Add(Vector3Scale(along, n[0]), Vector3Scale(up, n[1])), Vector3Scale(side, n[2]));
                const float light = .62F + .38F * std::max(0.0F, Vector3DotProduct(world_normal, sun));
                const auto shade = static_cast<unsigned char>(std::clamp(light * 255, 0.0F, 255.0F));
                rlColor4ub(shade, shade, shade, 255);
            } else {
                rlColor4ub(235, 235, 235, 255);
            }
            if (mesh.texcoords) rlTexCoord2f(mesh.texcoords[v * 2], mesh.texcoords[v * 2 + 1]);
            const Vector3 q = Vector3Add(origin, Vector3Add(Vector3Add(Vector3Scale(along, p[0]), Vector3Scale(up, p[1])), Vector3Scale(side, p[2])));
            rlVertex3f(q.x, q.y, q.z);
        }
        rlEnd();
    }
    plain_or(0);
}
}

void draw(const world::Road& road, const hw::RoadInfo& info, int begin, int end) {
    const int segments = world::geometry::road_segments(road);
    if (segments == 0) return;
    begin = std::max(0, begin); end = std::min(segments, end);
    if (begin >= end) return;
    const float length = std::hypot(road.end.x - road.start.x, road.end.z - road.start.z);
    const Vector3 direction{(road.end.x - road.start.x) / length, 0, (road.end.z - road.start.z) / length};
    const auto frame = [&](int i) {
        const float s = length * static_cast<float>(i) / static_cast<float>(segments);
        // Narrower where it tapers into a town: the whole cross-section scales with the paved width.
        const float t = s / length, half = info.start_half > 0 ? info.start_half + (info.end_half - info.start_half) * t : hw::paved_half;
        return Frame{{road.start.x + direction.x * s, 0, road.start.z + direction.z * s}, Vector3Scale(hw::cross_at(info, direction, s, length), half / hw::paved_half), direction};
    };
    const auto distance = [&](int i) { return length * static_cast<float>(i) / static_cast<float>(segments); };
    auto& r = resources();
    const bool boulevard = road.width < hw::min_width;   // through a city (narrower, planted median)
    // Lanes (textured, or plain on a junction apron), then the plain asphalt, then the verges.
    struct Band { float o0, o1; };
    constexpr Band lanes[2]{{-hw::lanes_outer, -hw::median_half}, {hw::median_half, hw::lanes_outer}};
    constexpr Band paved[4]{{-hw::paved_half, -hw::lanes_outer}, {-hw::median_half, 0}, {0, hw::median_half}, {hw::lanes_outer, hw::paved_half}};
    constexpr Band verges[2]{{-hw::paved_half - hw::verge, -hw::paved_half}, {hw::paved_half, hw::paved_half + hw::verge}};
    for (int pass = 0; pass < 3; ++pass) {
        const bool textured_pass = pass == 0;
        plain_or(pass == 2 ? 0 : textured_pass ? r.lanes.id : r.plain.id);
        rlBegin(RL_TRIANGLES);
        const Color tint = pass == 2 ? gravel : asphalt_tint;
        rlColor4ub(tint.r, tint.g, tint.b, tint.a);
        rlNormal3f(0, 1, 0);
        Frame a = frame(begin);
        for (int i = begin; i < end; ++i) {
            const Frame b = frame(i + 1);
            const float sa = distance(i), sb = distance(i + 1);
            const bool apron = inside(info.plain, (sa + sb) * .5F);
            if (pass == 0) {
                if (!apron) for (const auto& band : lanes) strip(a, b, sa, sb, band.o0, band.o1, 0, 1, lift);
            } else if (pass == 1) {
                for (const auto& band : paved) strip(a, b, sa, sb, band.o0, band.o1, band.o0 / texture_across, band.o1 / texture_across, lift);
                if (apron) for (const auto& band : lanes) strip(a, b, sa, sb, band.o0, band.o1, band.o0 / texture_across, band.o1 / texture_across, lift);
            } else if (!boulevard) {   // (a city boulevard has pavements, not gravel)
                for (const auto& band : verges) {
                    // (Cut back to the edge of a side road's mouth.)
                    const float side = band.o0 < 0 ? -1.0F : 1.0F;
                    const float ca = verge_cut(a, side), cb = verge_cut(b, side);
                    if (side > 0) strip(a, b, sa, sb, band.o0 + ca, band.o1, 0, 1, lift - .03F, band.o0 + cb, band.o1);
                    else strip(a, b, sa, sb, band.o0, band.o1 - ca, 0, 1, lift - .03F, band.o0, band.o1 - cb);
                }
            }
            a = b;
        }
        rlEnd();
    }
    plain_or(0);
    // Out on the open road the median is paint: a double yellow line (no Jersey barrier).
    if (!boulevard) {
        rlBegin(RL_TRIANGLES);
        rlColor4ub(240, 202, 70, 255);
        rlNormal3f(0, 1, 0);
        Frame a = frame(begin);
        for (int i = begin; i < end; ++i) {
            const Frame b = frame(i + 1);
            const float sa = distance(i), sb = distance(i + 1), middle = (sa + sb) * .5F;
            if (!inside(info.plain, middle) && !inside(info.barrier, middle))
                for (const float o : {-.32F, .14F}) strip(a, b, sa, sb, o, o + .18F, 0, 1, lift + .012F);
            a = b;
        }
        rlEnd();
    }
    guardrails(info.rails, length, segments, begin, end, [&](float s) {
        const float t = s / length, half = info.start_half > 0 ? info.start_half + (info.end_half - info.start_half) * t : hw::paved_half;
        return Frame{{road.start.x + direction.x * s, 0, road.start.z + direction.z * s}, Vector3Scale(hw::cross_at(info, direction, s, length), half / hw::paved_half), direction};
    });
    // The ring's bridges, drawn with the piece of ring that passes over each.
    for (const auto& x : hw::interchanges()) {
        const float along = (x.at.x - road.start.x) * direction.x + (x.at.z - road.start.z) * direction.z;
        const float aside = std::abs((x.at.x - road.start.x) * -direction.z + (x.at.z - road.start.z) * direction.x);
        if (aside < 1 && along >= distance(begin) && along < distance(end) && std::abs(direction.x * x.ring_forward.x + direction.z * x.ring_forward.z) > .9F) bridge(x);
    }
    if (!r.barrier_loaded) return;
    // The median barrier: whole barriers spread evenly over each run, drawn by the chunk holding
    // their middle, each laid on the road's grade.
    const float from = distance(begin), to = distance(end);
    for (const auto& span : info.barrier) {
        const int count = static_cast<int>(std::floor((span.to - span.from) / hw::barrier_length));
        if (count < 1) continue;
        const float spacing = (span.to - span.from) / static_cast<float>(count);
        for (int k = 0; k < count; ++k) {
            const float middle = span.from + spacing * (static_cast<float>(k) + .5F);
            if (middle < from || middle >= to) continue;
            const auto point = [&](float s) {
                const float x = road.start.x + direction.x * s, z = road.start.z + direction.z * s;
                return Vector3{x, roadway(x, z, direction) + lift - .02F, z};
            };
            const float half = hw::barrier_length * .5F;
            const Vector3 mid = point(middle);
            if (boulevard || world::layout::in_downtown(mid.x, mid.z)) {
                // Through Verda City the median is a planted boulevard: a stone kerb, a lawn, and
                // low clipped hedges (the barrier's collision stays the same).
                const bool along_z = std::abs(direction.z) >= std::abs(direction.x);
                const float run = spacing + .02F, w = boulevard ? road.width / hw::width : 1.0F;   // (a boulevard's median is narrower)
                const Vector3 size = along_z ? Vector3{1.9F * w, .24F, run} : Vector3{run, .24F, 1.9F * w};
                DrawCubeV({mid.x, mid.y + .12F, mid.z}, size, Color{176, 172, 162, 255});
                DrawCubeV({mid.x, mid.y + .25F, mid.z}, along_z ? Vector3{1.6F * w, .03F, run} : Vector3{run, .03F, 1.6F * w}, Color{78, 128, 62, 255});
                if (k % 3 == 1)
                    DrawCubeV({mid.x, mid.y + .55F, mid.z}, along_z ? Vector3{1.1F * w, .6F, spacing * .7F} : Vector3{spacing * .7F, .6F, 1.1F * w}, Color{46, 96, 44, 255});
                else if (k % 3 == 2)
                    for (const float f : {-.3F, .3F})
                        DrawCubeV({mid.x + (along_z ? f : 0), mid.y + .32F, mid.z + (along_z ? 0 : f)}, {.35F, .12F, .35F}, f < 0 ? Color{214, 72, 70, 255} : Color{236, 196, 60, 255});
                continue;
            }
            barrier(r.barrier, point(middle - half), point(middle + half));
        }
    }
}


void draw_apron(const hw::Apron& a) {
    auto& r = resources();
    plain_or(a.street ? 0 : r.plain.id);
    rlBegin(RL_TRIANGLES);
    const Color tint = a.street ? Color{76, 80, 77, 255} : asphalt_tint;   // (as world::geometry::road's)
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    rlNormal3f(0, 1, 0);
    const float width = std::hypot(a.lot_right.x - a.lot_left.x, a.lot_right.z - a.lot_left.z);
    const float depth = std::hypot((a.road_left.x + a.road_right.x - a.lot_left.x - a.lot_right.x) * .5F, (a.road_left.z + a.road_right.z - a.lot_left.z - a.lot_right.z) * .5F);
    const int nu = std::max(1, static_cast<int>(std::ceil(width / 2))), nv = std::max(1, static_cast<int>(std::ceil(depth - .01F)));
    // On the land, a little above it; at the lot's edge no lower than the lot's forecourt.
    const auto at = [&](int i, int j) {
        const float u = static_cast<float>(i) / nu, v = static_cast<float>(j) / nv;
        const float x = Lerp(Lerp(a.lot_left.x, a.lot_right.x, u), Lerp(a.road_left.x, a.road_right.x, u), v);
        const float z = Lerp(Lerp(a.lot_left.z, a.lot_right.z, u), Lerp(a.road_left.z, a.road_right.z, u), v);
        const float land = world::terrain::TerrainHeight::sample(x, z) + a.lift;
        const float lot = a.over <= 0 ? a.lot_y + .04F + (land - a.lot_y - .04F) * v : v * depth < a.over + .01F ? a.lot_y + .04F : land;
        rlTexCoord2f(u * width / texture_across, v * depth / texture_along);
        rlVertex3f(x, std::max(land, lot), z);
    };
    for (int i = 0; i < nu; ++i)
        for (int j = 0; j < nv; ++j)
            for (const bool flip : {false, true}) {   // (either way round)
                if (!flip) {at(i, j); at(i + 1, j + 1); at(i + 1, j); at(i, j); at(i, j + 1); at(i + 1, j + 1);}
                else {at(i, j); at(i + 1, j); at(i + 1, j + 1); at(i, j); at(i + 1, j + 1); at(i, j + 1);}
            }
    rlEnd();
    plain_or(0);
    const float dl = std::hypot(a.road_left.x - a.lot_left.x, a.road_left.z - a.lot_left.z);
    if (a.lot_depth <= 0 || dl < .01F) return;
    // The lot's concrete skirt: from its level down into the land, round its edge.
    rlBegin(RL_TRIANGLES);
    const Color skirt{176, 172, 164, 255};
    rlColor4ub(skirt.r, skirt.g, skirt.b, 255);
    const Vector3 back{-(a.road_left.x - a.lot_left.x) / dl * a.lot_depth, 0, -(a.road_left.z - a.lot_left.z) / dl * a.lot_depth};
    const Vector3 corners[4]{a.lot_left, a.lot_right, Vector3Add(a.lot_right, back), Vector3Add(a.lot_left, back)};
    for (int k = 0; k < 4; ++k) {
        const Vector3 p = corners[k], q = corners[(k + 1) % 4];
        const int n = std::max(1, static_cast<int>(std::ceil(std::hypot(q.x - p.x, q.z - p.z) / 2)));
        for (int i = 0; i < n; ++i) {
            const float t0 = static_cast<float>(i) / n, t1 = static_cast<float>(i + 1) / n;
            const Vector3 u{p.x + (q.x - p.x) * t0, 0, p.z + (q.z - p.z) * t0}, w{p.x + (q.x - p.x) * t1, 0, p.z + (q.z - p.z) * t1};
            const float top = a.lot_y + .02F;
            const float bu = world::terrain::TerrainHeight::sample(u.x, u.z) - .3F, bw = world::terrain::TerrainHeight::sample(w.x, w.z) - .3F;
            if (bu >= top && bw >= top) continue;
            for (const bool flip : {false, true}) {
                const auto v = [](float x, float y, float z) { rlVertex3f(x, y, z); };
                if (!flip) {v(u.x, bu, u.z); v(w.x, bw, w.z); v(w.x, top, w.z); v(u.x, bu, u.z); v(w.x, top, w.z); v(u.x, top, u.z);}
                else {v(u.x, bu, u.z); v(w.x, top, w.z); v(w.x, bw, w.z); v(u.x, bu, u.z); v(u.x, top, u.z); v(w.x, top, w.z);}
            }
        }
    }
    rlEnd();
}

void draw_mouth(const world::Road& road, int begin, int end) {
#ifdef OUTLAND_JUNCTIONS
    (void)road; (void)end;
    if (begin == 0) junctions::mouth(resources().plain.id, asphalt_tint, rlGetTextureIdDefault());
#else
    world::geometry::road(road, begin, end);
#endif
}

void draw_link(const world::Road& road, int begin, int end, const std::vector<hw::Rail>& rails) {
    const int segments = world::geometry::road_segments(road);
    begin = std::max(0, begin); end = std::min(segments, end);
    if (segments == 0 || begin >= end) return;
    auto& r = resources();
    const Color white{232, 232, 226, 255};
    if (road.type == world::RoadType::Roundabout) {
        // The piece of the ring it is: its interchange's centre, and the angles at its ends.
        const hw::Interchange* at = nullptr;
        for (const auto& x : hw::interchanges())
            if (std::abs(std::hypot(road.start.x - x.at.x, road.start.z - x.at.z) - hw::roundabout_radius) < 1) at = &x;
        if (!at) {world::geometry::road(road, begin, end); return;}
        float a0 = std::atan2(road.start.z - at->at.z, road.start.x - at->at.x), a1 = std::atan2(road.end.z - at->at.z, road.end.x - at->at.x);
        if (a1 - a0 > PI) a1 -= 2 * PI;
        if (a0 - a1 > PI) a1 += 2 * PI;
        const float f0 = static_cast<float>(begin) / segments, f1 = static_cast<float>(end) / segments;
        const float b0 = a0 + (a1 - a0) * f0, b1 = a0 + (a1 - a0) * f1;
#ifdef OUTLAND_JUNCTIONS
        junctions::sector(*at,b0,b1,r.plain.id,asphalt_tint);
#else
        const auto ring = [&](float a, float radius, float above) {
            const float x = at->at.x + std::cos(a) * radius, z = at->at.z + std::sin(a) * radius;
            return Vector3{x, world::terrain::TerrainHeight::sample(x, z) + above, z};
        };
        const auto band = [&](float r0, float r1, float above, unsigned texture, Color tint) {
            plain_or(texture);
            rlBegin(RL_TRIANGLES);
            rlColor4ub(tint.r, tint.g, tint.b, tint.a);
            const int steps = std::max(1, static_cast<int>(std::ceil(std::abs(b1 - b0) * hw::roundabout_radius / 2)));
            for (int k = 0; k < steps; ++k) {
                const float c0 = b0 + (b1 - b0) * k / steps, c1 = b0 + (b1 - b0) * (k + 1) / steps;
                const Vector3 p00 = ring(c0, r0, above), p01 = ring(c0, r1, above), p10 = ring(c1, r0, above), p11 = ring(c1, r1, above);
                const float u0 = c0 * hw::roundabout_radius / texture_along, u1 = c1 * hw::roundabout_radius / texture_along;
                // (Either winding: the ring runs whichever way round.)
                for (const bool flip : {false, true}) {
                    const auto v = [&](Vector3 p, float u, float w) { rlTexCoord2f(u, w); rlVertex3f(p.x, p.y, p.z); };
                    if (!flip) {v(p00, u0, 0); v(p11, u1, 1); v(p10, u1, 0); v(p00, u0, 0); v(p01, u0, 1); v(p11, u1, 1);}
                    else {v(p00, u0, 0); v(p10, u1, 0); v(p11, u1, 1); v(p00, u0, 0); v(p11, u1, 1); v(p01, u0, 1);}
                }
            }
            rlEnd();
        };
        const float half = hw::roundabout_width * .5F;
        band(hw::roundabout_radius - half, hw::roundabout_radius + half, lift, r.plain.id, asphalt_tint);
        band(hw::roundabout_radius + half - .45F, hw::roundabout_radius + half - .3F, lift + .01F, 0, white);
        band(hw::roundabout_radius - half + .3F, hw::roundabout_radius - half + .45F, lift + .01F, 0, white);
        plain_or(0);
#endif
        return;
    }
    // A slip road: asphalt between white edge lines. Each piece is mitred to the pieces before and
    // after it along its slip road (the cross-section at a joint is square to the bend), so the
    // pieces meet edge to edge round a curve - no wedge of grass between them, no overlap.
    const float length = std::hypot(road.end.x - road.start.x, road.end.z - road.start.z);
    const Vector3 direction{(road.end.x - road.start.x) / length, 0, (road.end.z - road.start.z) / length};
    const Vector3 cross{-direction.z, 0, direction.x};
    const auto mitre = [&](Vector3 joint, Vector3 neighbour, bool before) {
        const float l = std::hypot(neighbour.x - joint.x, neighbour.z - joint.z);
        if (l < .01F) return cross;
        const Vector3 d = before ? Vector3{(joint.x - neighbour.x) / l, 0, (joint.z - neighbour.z) / l} : Vector3{(neighbour.x - joint.x) / l, 0, (neighbour.z - joint.z) / l};
        Vector3 m{-(direction.z + d.z), 0, direction.x + d.x};
        const float ml = std::hypot(m.x, m.z);
        if (ml < .01F) return cross;
        m = {m.x / ml, 0, m.z / ml};
        const float c = m.x * cross.x + m.z * cross.z;   // cos of the half-angle: the mitre is longer by 1/c
        return c > .5F ? Vector3{m.x / c, 0, m.z / c} : cross;
    };
    Vector3 cross_start = cross, cross_end = cross;
    const auto near = [](Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z) < .05F; };
    const auto find_neighbours = [&](const std::vector<Vector3>& line) {
        for (std::size_t k = 0; k + 1 < line.size(); ++k)
            if (near(line[k], road.start) && near(line[k + 1], road.end)) {
                if (k > 0) cross_start = mitre(road.start, line[k - 1], true);
                if (k + 2 < line.size()) cross_end = mitre(road.end, line[k + 2], false);
                return true;
            }
        return false;
    };
    bool found = false;
    for (const auto& x : hw::interchanges())
        for (const auto& slip : x.slips) if (!found) found = find_neighbours(slip.points);
    for (const auto& rest : hw::rest_areas()) if (!found) found = find_neighbours(rest.off) || find_neighbours(rest.on);
    const auto frame_at = [&](float s) {
        const float t = std::clamp(s / length, 0.0F, 1.0F);
        const Vector3 c{cross_start.x + (cross_end.x - cross_start.x) * t, 0, cross_start.z + (cross_end.z - cross_start.z) * t};
        return Frame{{road.start.x + direction.x * s, 0, road.start.z + direction.z * s}, c, direction};
    };
    const auto frame = [&](int i) { return frame_at(length * static_cast<float>(i) / static_cast<float>(segments)); };
    const float half = road.width * .5F;
    // Asphalt, its edge lines, then a gravel shoulder each side (on the level roadbed).
    for (int pass = 0; pass < 3; ++pass) {
        plain_or(pass == 0 ? r.plain.id : 0);
        rlBegin(RL_TRIANGLES);
        const Color tint = pass == 0 ? asphalt_tint : pass == 1 ? white : gravel;
        rlColor4ub(tint.r, tint.g, tint.b, tint.a);
        rlNormal3f(0, 1, 0);
        Frame a = frame(begin);
        RingEdge ea = ring_edge(a, half);
        // A band trimmed at both ends to the ring's edge (paved or verge); nothing where none is left.
        const auto trimmed = [&](const Frame& fa, const Frame& fb, const RingEdge& ra, const RingEdge& rb, float sa, float sb,
                                 float o0, float o1, float v0, float v1, float above, bool to_verge) {
            const auto [a0, a1] = trim(o0, o1, ra.side, to_verge ? ra.verge : ra.paved);
            const auto [b0, b1] = trim(o0, o1, rb.side, to_verge ? rb.verge : rb.paved);
            if (a1 - a0 < .01F && b1 - b0 < .01F) return;
#ifdef OUTLAND_JUNCTIONS
            if (pass==1) above+=.025F;
#endif
            strip(fa, fb, sa, sb, a0, a1, v0, v1, above, b0, b1);
        };
        for (int i = begin; i < end; ++i) {
            const Frame b = frame(i + 1);
            const RingEdge eb = ring_edge(b, half);
            const float sa = length * i / segments, sb = length * (i + 1) / segments;
            if (pass == 0) {
                trimmed(a, b, ea, eb, sa, sb, -half, half, -half / texture_across, half / texture_across, lift - .01F, false);
                // The gore toward the ring, where the two run close: paved to the ring's verge.
                float side_a = 0, side_b = 0;
                const float ga = hw::gore_at(a.centre, a.heading, half, side_a), gb = hw::gore_at(b.centre, b.heading, half, side_b);
                // (On the land, never up to the ring's bridge deck: under a bridge there is no gore.)
                const auto under_deck = [&](const Frame& f) {
                    float y = 0;
                    const float o = side_a * (half + hw::gore_gap + .5F);
                    return hw::deck(f.centre.x + f.cross.x * o, f.centre.z + f.cross.z * o, y) || hw::deck(f.centre.x, f.centre.z, y);
                };
                if (side_a == side_b && ((ga >= 0 && ga <= hw::gore_gap) || (gb >= 0 && gb <= hw::gore_gap)) && !under_deck(a) && !under_deck(b)) {
                    const auto at = [&](const Frame& f, float o) {
                        const float x = f.centre.x + f.cross.x * o, z = f.centre.z + f.cross.z * o;
                        return Vector3{x, world::terrain::TerrainHeight::sample(x, z) + lift - .02F, z};
                    };
                    const float wa = std::clamp(ga, 0.0F, hw::gore_gap) + .4F, wb = std::clamp(gb, 0.0F, hw::gore_gap) + .4F;
                    const Vector3 p0 = at(a, side_a * half), p1 = at(a, side_a * (half + wa)), q0 = at(b, side_a * half), q1 = at(b, side_a * (half + wb));
                    for (const bool flip : {false, true}) {   // (either side of the slip road)
                        const auto v = [](Vector3 w, float u, float t) { rlTexCoord2f(u, t); rlVertex3f(w.x, w.y, w.z); };
                        const float u0 = sa / texture_along, u1 = sb / texture_along;
                        if (!flip) {v(p0, u0, 0); v(q1, u1, 1); v(q0, u1, 0); v(p0, u0, 0); v(p1, u0, 1); v(q1, u1, 1);}
                        else {v(p0, u0, 0); v(q0, u1, 0); v(q1, u1, 1); v(p0, u0, 0); v(q1, u1, 1); v(p1, u0, 1);}
                    }
                }
            }
            else if (pass == 1) for (const float edge : {-half + .3F, half - .45F}) trimmed(a, b, ea, eb, sa, sb, edge, edge + .15F, 0, 1, lift, false);
            else for (const float edge : {-half - 1.5F, half}) trimmed(a, b, ea, eb, sa, sb, edge, edge + 1.5F, 0, 1, lift - .03F, true);
            a = b; ea = eb;
        }
        rlEnd();
    }
    plain_or(0);
    guardrails(rails, length, segments, begin, end, frame_at);
}

}
