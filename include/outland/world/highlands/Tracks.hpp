#pragma once
#include "outland/world/Backroads.hpp"
#include "outland/world/MountainRoad.hpp"
#include "outland/world/SovagejoCounty.hpp"
#include "outland/world/highlands/Land.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <vector>

// The highlands' dirt roads, and the level ground at the places they lead to. Like Altverdo's
// backroads (world/Backroads.hpp): each road's profile follows the land, evened out, never steeper
// than max_grade, and the land is cut and filled to it. The coast roads' own beds are left alone.
namespace outland::world::highlands {

inline constexpr float track_width = 5.5F, bed_half = 3.8F, max_grade = .125F, step = 3;

// The end of a road: free, on a place's pad, on one of these roads, or on Altverdo's backroads.
enum class Join : unsigned char { Free, Pad, Own, Backroad };
struct Course { const char* name; bool forest; Join from, to; std::array<Vector2, 42> bends; int count; };
struct Track {
    const char* name{""};
    bool forest{false};
    std::vector<Vector3> points;   // y: the bed's height
    std::vector<float> s, band;    // metres along; how wide the banks are
    [[nodiscard]] Vector3 at(float metres) const {
        const auto i = static_cast<std::size_t>(std::clamp(metres / step, 0.0F, static_cast<float>(points.size() - 1)));
        return points[i];
    }
    [[nodiscard]] Vector3 heading(float metres) const {
        const Vector3 a = at(metres - step), b = at(metres + step);
        const float l = std::max(.01F, std::hypot(b.x - a.x, b.z - a.z));
        return {(b.x - a.x) / l, 0, (b.z - a.z) / l};
    }
    [[nodiscard]] float length() const { return s.back(); }
};

enum class Place : unsigned char { Beach, Camp, Lookout, Summit, Cabin, Trailer };
struct SiteDef { Place kind; Vector2 centre, faces; float flat; };
struct Site {
    Place kind{};
    Vector3 centre{}, front{};     // y: the pad's level; the way it faces
    float flat{12}, blend{16};
    [[nodiscard]] Vector3 at(float right, float forward) const {
        return {centre.x - front.z * right + front.x * forward, centre.y, centre.z + front.x * right + front.z * forward};
    }
};

// Kabovojo goes right round the outside, from Borda vojo above Supra Sovaĝejo to Marborda vojo on the
// north coast. Plaĝa vojeto drops from it to the beach; Vala vojo runs up the valley behind the range,
// and Monta vojo climbs from there over the pass between the two highest tops.
#ifdef OUTLAND_FORA_HAVENO
inline constexpr std::size_t course_count = 7;   // (and Haveno vojo, to the far harbour)
#else
inline constexpr std::size_t course_count = 6;
#endif
inline constexpr std::array<Course, course_count> courses{{
#include "outland/world/highlands/Courses.inc"
}};
inline constexpr std::array<SiteDef, 7> site_defs{{
#include "outland/world/highlands/Places.inc"
}};

// The land before these roads.
inline float before(float x, float z) {
    return backroads::graded(x, z, county::graded(x, z, mountain::graded(x, z, terrain::TerrainHeight::ungraded(x, z))));
}

struct Plan {
    std::vector<Track> tracks;
    std::vector<Site> sites;
    float x0{1e9F}, z0{1e9F};
    int cols{0}, rows{0};
    static constexpr float cell = 24, widest = 24, far = bed_half + widest;
    std::vector<std::vector<std::pair<int, int>>> cells;
};
inline float apart(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
inline float off_segment(float x, float z, Vector3 a, Vector3 b, float& t) {
    const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
    t = l2 > 1e-8F ? std::clamp(((x - a.x) * dx + (z - a.z) * dz) / l2, 0.0F, 1.0F) : 0;
    return std::hypot(x - a.x - dx * t, z - a.z - dz * t);
}

inline const Plan& plan() {
    static const Plan built = [] {
        Plan P;
        for (const auto& d : site_defs) {
            Site site;
            site.kind = d.kind;
            site.flat = d.flat;
            const float dx = d.faces.x - d.centre.x, dz = d.faces.y - d.centre.y, l = std::hypot(dx, dz);
            site.front = {dx / l, 0, dz / l};
            float sum = 0;
            for (int a = 0; a < 12; ++a) for (const float r : {.5F, 1.0F})
                sum += before(d.centre.x + r * d.flat * std::cos(a * .5236F), d.centre.y + r * d.flat * std::sin(a * .5236F));
            site.centre = {d.centre.x, sum / 24, d.centre.y};
            P.sites.push_back(site);
        }
        const auto lay_tracks = [&] {
            P.tracks.clear();
            for (const auto& course : courses) {
                std::vector<Vector2> bends(course.bends.begin(), course.bends.begin() + course.count);
                // Its ends, on what they join.
                const auto join = [&](Vector2& end, Join to, float& level) {
                    float best = 1e9F;
                    const Vector2 want = end;
                    const auto look = [&](const auto& tracks) {
                        for (const auto& t : tracks) for (const auto& p : t.points)
                            if (const float d = std::hypot(p.x - want.x, p.z - want.y); d < best) {best = d; end = {p.x, p.z}; level = p.y;}
                    };
                    if (to == Join::Own) look(P.tracks);
                    if (to == Join::Backroad) look(backroads::tracks());
                    if (to == Join::Free) level = before(end.x, end.y);
                    if (to == Join::Pad) for (const auto& site : P.sites)
                        if (const float d = std::hypot(site.centre.x - want.x, site.centre.z - want.y); d < best) {best = d; level = site.centre.y;}
                };
                float first = 0, last = 0;
                join(bends.front(), course.from, first);
                join(bends.back(), course.to, last);
                const auto line = county::spline(bends, step);
                const std::size_t n = line.size();
                Track t;
                t.name = course.name;
                t.forest = course.forest;
                std::vector<float> land(n), h(n);
                for (std::size_t i = 0; i < n; ++i) {
                    t.s.push_back(i ? t.s.back() + std::hypot(line[i].x - line[i - 1].x, line[i].y - line[i - 1].y) : 0.0F);
                    land[i] = before(line[i].x, line[i].y);
                }
                constexpr long k = 7;
                for (std::size_t i = 0; i < n; ++i) {
                    float sum = 0;
                    for (long d = -k; d <= k; ++d) sum += land[static_cast<std::size_t>(std::clamp(static_cast<long>(i) + d, 0L, static_cast<long>(n) - 1))];
                    h[i] = sum / (2 * k + 1);
                }
                std::vector<bool> fixed(n, false);
                for (std::size_t i = 0; i < n; ++i) {
                    if (t.s[i] <= 7) {h[i] = first; fixed[i] = true;}
                    if (t.s.back() - t.s[i] <= 7) {h[i] = last; fixed[i] = true;}
                    for (const auto& site : P.sites) if (std::hypot(line[i].x - site.centre.x, line[i].y - site.centre.z) < site.flat + 1) {h[i] = site.centre.y; fixed[i] = true;}
                }
                // The gentlest cuts and fills that keep the grade: between the highest profile under the
                // land and the lowest over it.
                const float rise = max_grade * step;
                std::vector<float> low = h, high = h;
                for (int pass = 0; pass < 3; ++pass) {
                    for (std::size_t i = 1; i < n; ++i) if (!fixed[i]) {low[i] = std::min(low[i], low[i - 1] + rise); high[i] = std::max(high[i], high[i - 1] - rise);}
                    for (std::size_t i = n - 1; i-- > 0;) if (!fixed[i]) {low[i] = std::min(low[i], low[i + 1] + rise); high[i] = std::max(high[i], high[i + 1] - rise);}
                }
                for (std::size_t i = 0; i < n; ++i) if (!fixed[i]) h[i] = (low[i] + high[i]) * .5F;
                for (int pass = 0; pass < 6; ++pass) {   // (what is pinned wins)
                    for (std::size_t i = 1; i < n; ++i) if (!fixed[i]) h[i] = std::clamp(h[i], h[i - 1] - rise, h[i - 1] + rise);
                    for (std::size_t i = n - 1; i-- > 0;) if (!fixed[i]) h[i] = std::clamp(h[i], h[i + 1] - rise, h[i + 1] + rise);
                }
                for (std::size_t i = 0; i < n; ++i) {
                    t.points.push_back({line[i].x, h[i], line[i].y});
                    t.band.push_back(std::clamp(7 + 1.7F * std::abs(h[i] - land[i]), 7.0F, Plan::widest));
                }
                P.tracks.push_back(std::move(t));
            }
        };
        lay_tracks();
        // A site with a track passing close by stands level with it (BUG-048): the average of the slope round it
        // put the west-coast trailer's yard 13 m below the track 14 m away, down a bank no car could climb. (A track
        // that ends on the site already meets it level.) Then the tracks again, so those ending on a site moved meet it.
        bool moved = false;
        for (auto& site : P.sites) {
            float best = 1e9F, level = site.centre.y;
            for (const auto& t : P.tracks)
                for (const auto& q : t.points)
                    if (const float d = std::hypot(q.x - site.centre.x, q.z - site.centre.z); d < best) {best = d; level = q.y;}
            if (best < site.flat + 6 && std::abs(level - site.centre.y) > 1) {site.centre.y = level; moved = true;}
        }
        if (moved) lay_tracks();
        float x1 = -1e9F, z1 = -1e9F;
        const auto grow = [&](Vector3 p, float r) {P.x0 = std::min(P.x0, p.x - r); P.z0 = std::min(P.z0, p.z - r); x1 = std::max(x1, p.x + r); z1 = std::max(z1, p.z + r);};
        for (const auto& t : P.tracks) for (const auto& p : t.points) grow(p, Plan::far + Plan::cell);
        for (const auto& site : P.sites) grow(site.centre, site.flat + site.blend);
        P.cols = static_cast<int>((x1 - P.x0) / Plan::cell) + 1;
        P.rows = static_cast<int>((z1 - P.z0) / Plan::cell) + 1;
        P.cells.resize(static_cast<std::size_t>(P.cols * P.rows));
        for (std::size_t t = 0; t < P.tracks.size(); ++t)
            for (std::size_t i = 0; i + 1 < P.tracks[t].points.size(); ++i) {
                const Vector3 a = P.tracks[t].points[i], b = P.tracks[t].points[i + 1];
                const int cx0 = std::max(0, static_cast<int>((std::min(a.x, b.x) - Plan::far - P.x0) / Plan::cell)), cx1 = std::min(P.cols - 1, static_cast<int>((std::max(a.x, b.x) + Plan::far - P.x0) / Plan::cell));
                const int cz0 = std::max(0, static_cast<int>((std::min(a.z, b.z) - Plan::far - P.z0) / Plan::cell)), cz1 = std::min(P.rows - 1, static_cast<int>((std::max(a.z, b.z) + Plan::far - P.z0) / Plan::cell));
                for (int cz = cz0; cz <= cz1; ++cz) for (int cx = cx0; cx <= cx1; ++cx)
                    P.cells[static_cast<std::size_t>(cz * P.cols + cx)].push_back({static_cast<int>(t), static_cast<int>(i)});
            }
        return P;
    }();
    return built;
}
inline const std::vector<Track>& tracks() { return plan().tracks; }
inline const std::vector<Site>& sites() { return plan().sites; }

// The land at (x, z) cut and filled to the roads and the pads, given its height there before.
inline float graded(float x, float z, float height) {
    if (!in_box(x, z)) return height;
    const Plan& P = plan();
    if (x < P.x0 || z < P.z0) return height;
    const int cx = static_cast<int>((x - P.x0) / Plan::cell), cz = static_cast<int>((z - P.z0) / Plan::cell);
    if (cx >= P.cols || cz >= P.rows) return height;
    float num = height, den = 1;
    const auto add = [&](float d, float bed, float band, float y) {
        const float w = d <= bed ? 1.0F : 1 - ease((d - bed) / band);
        if (w <= 0) return;
        const float omega = w / (1 - w + 1e-5F);
        num += omega * y; den += omega;
    };
    // Each road's nearest stretch, and the nearest of its other legs (a hairpin's other side).
    struct Near { float d{1e9F}, y{0}, band{0}; int i{-1}; };
    const auto& list = P.cells[static_cast<std::size_t>(cz * P.cols + cx)];
    constexpr int legs = static_cast<int>(36 / step);
    for (std::size_t from = 0; from < list.size();) {
        const int t = list[from].first;
        const auto& track = P.tracks[static_cast<std::size_t>(t)];
        std::size_t to = from;
        while (to < list.size() && list[to].first == t) ++to;
        const auto nearest = [&](int skip_lo, int skip_hi, int side) {
            Near best;
            for (std::size_t k = from; k < to; ++k) {
                const int i = list[k].second;
                if (i >= skip_lo && i <= skip_hi) continue;
                if ((side < 0 && i > skip_hi) || (side > 0 && i < skip_lo)) continue;
                const auto n = static_cast<std::size_t>(i);
                float u = 0;
                if (const float d = off_segment(x, z, track.points[n], track.points[n + 1], u); d < best.d)
                    best = {d, track.points[n].y + (track.points[n + 1].y - track.points[n].y) * u, track.band[n], i};
            }
            return best;
        };
        const Near a = nearest(1, 0, 0);
        if (a.i >= 0) {
            add(a.d, bed_half, a.band, a.y);
            for (const int side : {-1, 1}) if (const Near b = nearest(a.i - legs, a.i + legs, side); b.i >= 0) add(b.d, bed_half, b.band, b.y);
        }
        from = to;
    }
    for (const auto& site : P.sites) if (const float d = std::hypot(x - site.centre.x, z - site.centre.z); d < site.flat + site.blend) add(d, site.flat, site.blend, site.centre.y);
    if (den <= 1) return height;
    // (The older coast roads keep their own beds.)
    float clear = 1, u = 0;
    if (x > -1960 && backroads::near(x, z, 7)) {
        float d = 1e9F;
        for (const auto& t : backroads::tracks()) for (std::size_t i = 0; i + 1 < t.points.size(); ++i)
            if (std::abs(t.points[i].x - x) < 14 && std::abs(t.points[i].z - z) < 14) d = std::min(d, off_segment(x, z, t.points[i], t.points[i + 1], u));
        clear = ease((d - backroads::bed_half - .3F) / 5);
    }
    return height + (num / den - height) * clear;
}

// Within `margin` of a road or a pad.
inline bool near(float x, float z, float margin) {
    if (!in_box(x, z)) return false;
    const Plan& P = plan();
    for (const auto& site : P.sites) if (std::hypot(x - site.centre.x, z - site.centre.z) < site.flat + margin) return true;
    const float r = bed_half + margin + step;
    float u = 0;
    for (const auto& t : P.tracks) for (std::size_t i = 0; i + 1 < t.points.size(); ++i)
        if (std::abs(t.points[i].x - x) < r && std::abs(t.points[i].z - z) < r && off_segment(x, z, t.points[i], t.points[i + 1], u) < bed_half + margin) return true;
    return false;
}

} // namespace outland::world::highlands
