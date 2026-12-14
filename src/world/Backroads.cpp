#include "outland/world/Backroads.hpp"
#include "outland/world/MountainRoad.hpp"
#include "outland/world/SovagejoCounty.hpp"
#include "outland/world/VerdaLayout.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace outland::world::backroads {
namespace {
float smooth(float v) { v = std::clamp(v, 0.0F, 1.0F); return v * v * (3 - 2 * v); }
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
Vector3 unit(float x, float z) { const float l = std::max(1e-4F, std::hypot(x, z)); return {x / l, 0, z / l}; }
float distance_to_segment(Vector3 p, Vector3 a, Vector3 b, float& t) {
    const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
    t = l2 > 1e-8F ? std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l2, 0.0F, 1.0F) : 0;
    return std::hypot(p.x - a.x - dx * t, p.z - a.z - dz * t);
}
// The land before the backroads shape it: the island's, cut and filled to the mountain road and
// Sovaĝejo's county.
float base(float x, float z) {
    return county::graded(x, z, mountain::graded(x, z, terrain::TerrainHeight::ungraded(x, z)));
}

struct SiteDef { Spot kind; const char* name; Vector2 centre, faces; float flat; };
constexpr std::array<SiteDef, 12> site_defs{{
    {Spot::CliffHouse, "MARTEL", {-1110, -1890}, {-1104, -1850}, 13},
    {Spot::Fishing, "FIŜLOKO", {-712, -2276}, {-712, -2400}, 13},
    {Spot::Overlook, "BELVIDEJO", {-1002, -1768}, {-990, -1900}, 13},
    {Spot::CoastCabin, "LUND", {-1347, -1694}, {-1290, -1730}, 12},
    {Spot::DuneHouse, "OKAFOR", {-428, -2240}, {-470, -2200}, 12},
    {Spot::WoodsCabin, "HOLM", {-586, -1690}, {-640, -1712}, 11},
    // Along Borda vojo, each facing the road 15 m off it: bungalows seaward, trailers mostly on the hill side.
    {Spot::RoadBungalow, "AALTO", {-1374, -1632}, {-1369, -1617}, 10},
    {Spot::RoadTrailer, "BRENNAN", {-1536, -1555}, {-1543, -1569}, 10},
    {Spot::RoadBungalow, "DUBOIS", {-1729, -1415}, {-1716, -1408}, 10},
    {Spot::RoadTrailer, "IVANOV", {-1774, -1239}, {-1788, -1243}, 10},
    {Spot::RoadTrailer, "QUINN", {-1851, -1074}, {-1836, -1070}, 10},
    {Spot::RoadBungalow, "SATO", {-1880, -956}, {-1865, -953}, 10},
}};

// Where each track starts (Espera's street, or a point on its parent), its bends, and where it ends.
constexpr int end_free = -1, end_mountain = -2, end_hamlet = -3;
struct TrackDef { const char* name; int parent; bool woods; std::array<Vector2, 9> bends; int bend_count; int end; };
constexpr std::array<TrackDef, 9> track_defs{{
    {"Marborda vojo", -1, false, {{{-126, -1840}, {-260, -1872}, {-420, -1902}, {-560, -1930}, {-700, -1928}, {-830, -1902}, {-950, -1876}, {-1000, -1866}}}, 8, end_free},
    {"Fiŝista vojeto", 0, false, {{{-560, -1930}, {-570, -2000}, {-610, -2080}, {-650, -2160}, {-690, -2236}, {-710, -2264}}}, 6, 1},
    {"Arbara vojo", 0, true, {{{-700, -1928}, {-690, -1860}, {-672, -1790}, {-660, -1720}, {-650, -1640}, {-680, -1580}, {-730, -1540}, {-770, -1530}}}, 8, end_mountain},
    {"Belvidejo vojo", 2, true, {{{-672, -1790}, {-790, -1830}, {-880, -1822}, {-950, -1798}, {-985, -1778}}}, 5, 2},
    {"Okcidenta vojeto", 0, false, {{{-1000, -1866}, {-1100, -1846}, {-1200, -1790}, {-1290, -1730}, {-1335, -1700}}}, 5, 3},
    {"Klifa vojeto", 4, false, {{{-1200, -1790}, {-1172, -1838}, {-1135, -1874}, {-1118, -1884}}}, 4, 0},
    {"Duna vojeto", 1, false, {{{-610, -2080}, {-540, -2140}, {-470, -2200}, {-440, -2228}}}, 4, 4},
    {"Ĉasista vojeto", 2, true, {{{-660, -1720}, {-640, -1712}, {-610, -1700}, {-598, -1695}}}, 4, 5},
    // Down the west coast from Lund's, on the shelf under Sovaĝa Monto, to Supra Sovaĝejo's lane.
    {"Borda vojo", 4, false, {{{-1240, -1762}, {-1330, -1636}, {-1440, -1600}, {-1560, -1560}, {-1680, -1460}, {-1760, -1320}, {-1820, -1130},
                               {-1880, -880}, {-1895, -720}}}, 9, end_hamlet},
}};

struct Plan {
    std::vector<Track> tracks;
    std::vector<std::vector<float>> band;   // per track, per sample: the banks' width
    std::vector<Site> sites;
    float x0{0}, z0{0};
    int cols{0}, rows{0};
    static constexpr float cell = 16, reach = bed_half + 18;
    std::vector<std::vector<std::pair<int, int>>> cells;
};

float pad_level(Vector3 c, float radius) {
    float sum = 0;
    int n = 0;
    for (float r : {0.0F, radius * .5F, radius})
        for (int a = 0; a < 12; ++a) {
            const float angle = static_cast<float>(a) * 6.2831853F / 12;
            sum += base(c.x + r * std::cos(angle), c.z + r * std::sin(angle));
            ++n;
        }
    return sum / static_cast<float>(n);
}

const Plan& plan() {
    static const Plan built = [] {
        Plan P;
        for (const auto& d : site_defs) {
            Site site;
            site.kind = d.kind;
            site.name = d.name;
            site.centre = {d.centre.x, 0, d.centre.y};
            site.front = unit(d.faces.x - d.centre.x, d.faces.y - d.centre.y);
            site.flat = d.flat;
            site.centre.y = pad_level(site.centre, d.flat);
            // The fishing spot sits at the back of the beach, just clear of the waterline.
            if (d.kind == Spot::Fishing) site.centre.y = std::max(site.centre.y, layout::sea_level + 2.5F);
            P.sites.push_back(site);
        }
        const float rise = max_grade * step;
        for (const auto& d : track_defs) {
            Track track;
            track.name = d.name;
            track.parent = d.parent;
            track.woods = d.woods;
            std::vector<Vector2> bends(d.bends.begin(), d.bends.begin() + d.bend_count);
            float start_y = base(bends[0].x, bends[0].y);
            if (d.parent >= 0) {
                const auto& parent = P.tracks[static_cast<std::size_t>(d.parent)];
                float best = 1e9F;
                const Vector2 want = bends[0];
                for (const auto& q : parent.points) {
                    const float dd = std::hypot(q.x - want.x, q.z - want.y);
                    if (dd < best) {best = dd; start_y = q.y; bends[0] = {q.x, q.z};}
                }
            }
            float end_y = 0;
            bool pinned_end = true;
            if (d.end == end_mountain) {
                // Onto the mountain road's centre line, at its bed's height.
                const auto& road = mountain::road();
                const Vector2 want = bends.back();
                float best = 1e9F;
                Vector3 join{};
                for (const auto& q : road.points) {
                    const float dd = std::hypot(q.x - want.x, q.z - want.y);
                    if (dd < best) {best = dd; join = q;}
                }
                bends.push_back({join.x, join.z});
                end_y = join.y;
            } else if (d.end == end_hamlet) {
                // Onto Supra Sovaĝejo's lane, inside its pad, at the pad's level.
                const auto& up = mountain::hamlet();
                // Square onto it between the last trailer on the north side and the lamp by the fire pit.
                const Vector3 approach = up.at(18, 26), join = up.at(18, 0);
                bends.push_back({approach.x, approach.z});
                bends.push_back({join.x, join.z});
                end_y = up.centre.y;
            } else if (d.end >= 0) {
                end_y = P.sites[static_cast<std::size_t>(d.end)].centre.y;
            } else {
                pinned_end = false;
            }
            const auto pts = county::spline(bends, step);
            const std::size_t n = pts.size();
            std::vector<float> s(n, 0), nat(n, 0), h(n, 0);
            for (std::size_t i = 0; i < n; ++i) {
                if (i) s[i] = s[i - 1] + std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
                nat[i] = base(pts[i].x, pts[i].y);
            }
            constexpr int k = 8;
            for (std::size_t i = 0; i < n; ++i) {
                float sum = 0;
                for (int dd = -k; dd <= k; ++dd) sum += nat[static_cast<std::size_t>(std::clamp(static_cast<long>(i) + dd, 0L, static_cast<long>(n - 1)))];
                h[i] = sum / (2 * k + 1);
            }
            // Pinned: the first metres level with what it leaves; anything on a pad at the pad's
            // level; the end at its spot's (or the mountain road's) level.
            std::vector<bool> fixed(n, false);
            const float level_run = d.parent >= 0 ? 4.0F : 10.0F;
            for (std::size_t i = 0; i < n && s[i] <= level_run; ++i) {h[i] = start_y; fixed[i] = true;}
            for (std::size_t i = 0; i < n; ++i) {
                const Vector3 q{pts[i].x, 0, pts[i].y};
                for (const auto& site : P.sites) if (flat(q, site.centre) < site.flat) {h[i] = site.centre.y; fixed[i] = true;}
            }
            if (pinned_end)
                for (std::size_t i = n; i-- > 0 && s.back() - s[i] <= 6;) {h[i] = end_y; fixed[i] = true;}
            for (int pass = 0; pass < 4; ++pass) {
                for (std::size_t i = 1; i < n; ++i) if (!fixed[i]) h[i] = std::clamp(h[i], h[i - 1] - rise, h[i - 1] + rise);
                for (std::size_t i = n - 1; i-- > 0;) if (!fixed[i]) h[i] = std::clamp(h[i], h[i + 1] - rise, h[i + 1] + rise);
            }
            track.s = s;
            for (std::size_t i = 0; i < n; ++i) track.points.push_back({pts[i].x, h[i], pts[i].y});
            std::vector<float> band(n, 6);
            for (std::size_t i = 0; i < n; ++i) band[i] = std::clamp(6 + 1.5F * std::abs(h[i] - nat[i]), 6.0F, 16.0F);
            P.band.push_back(band);
            P.tracks.push_back(std::move(track));
        }
        // The roadside lots: level with the road where it passes, a step up from it.
        for (auto& site : P.sites) {
            if (site.kind != Spot::RoadBungalow && site.kind != Spot::RoadTrailer) continue;
            float best = 1e9F;
            for (const auto& t : P.tracks) for (const auto& q : t.points)
                if (const float d = flat(q, site.centre); d < best) {best = d; site.centre.y = q.y + .3F;}
        }
        float x0 = 1e9F, z0 = 1e9F, x1 = -1e9F, z1 = -1e9F;
        const auto grow = [&](Vector3 p, float r) {x0 = std::min(x0, p.x - r); z0 = std::min(z0, p.z - r); x1 = std::max(x1, p.x + r); z1 = std::max(z1, p.z + r);};
        for (const auto& t : P.tracks) for (const auto& p : t.points) grow(p, Plan::reach + Plan::cell);
        for (const auto& site : P.sites) grow(site.centre, site.flat + site.blend + Plan::cell);
        P.x0 = x0; P.z0 = z0;
        P.cols = static_cast<int>(std::ceil((x1 - x0) / Plan::cell)) + 1;
        P.rows = static_cast<int>(std::ceil((z1 - z0) / Plan::cell)) + 1;
        P.cells.assign(static_cast<std::size_t>(P.cols * P.rows), {});
        for (std::size_t t = 0; t < P.tracks.size(); ++t) {
            const auto& pts = P.tracks[t].points;
            for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
                const Vector3 a = pts[i], b = pts[i + 1];
                const float r = Plan::reach;
                const int cx0 = static_cast<int>(std::floor((std::min(a.x, b.x) - r - x0) / Plan::cell));
                const int cx1 = static_cast<int>(std::floor((std::max(a.x, b.x) + r - x0) / Plan::cell));
                const int cz0 = static_cast<int>(std::floor((std::min(a.z, b.z) - r - z0) / Plan::cell));
                const int cz1 = static_cast<int>(std::floor((std::max(a.z, b.z) + r - z0) / Plan::cell));
                for (int cz = std::max(0, cz0); cz <= std::min(P.rows - 1, cz1); ++cz)
                    for (int cx = std::max(0, cx0); cx <= std::min(P.cols - 1, cx1); ++cx)
                        P.cells[static_cast<std::size_t>(cz * P.cols + cx)].push_back({static_cast<int>(t), static_cast<int>(i)});
            }
        }
        return P;
    }();
    return built;
}
} // namespace

Vector3 Track::at(float metres) const {
    if (points.empty()) return {};
    if (metres <= 0) return points.front();
    if (metres >= s.back()) return points.back();
    const std::size_t i = std::min(static_cast<std::size_t>(std::upper_bound(s.begin(), s.end(), metres) - s.begin()) - 1, s.size() - 2);
    const float t = (metres - s[i]) / std::max(1e-4F, s[i + 1] - s[i]);
    return {points[i].x + (points[i + 1].x - points[i].x) * t, points[i].y + (points[i + 1].y - points[i].y) * t,
            points[i].z + (points[i + 1].z - points[i].z) * t};
}
Vector3 Track::heading(float metres) const {
    const Vector3 a = at(metres - step), b = at(metres + step);
    return unit(b.x - a.x, b.z - a.z);
}
Vector3 Site::at(float right, float forward) const {
    const Vector3 r{-front.z, 0, front.x};
    return {centre.x + r.x * right + front.x * forward, centre.y, centre.z + r.z * right + front.z * forward};
}

const std::vector<Track>& tracks() { return plan().tracks; }
const std::vector<Site>& sites() { return plan().sites; }

float graded(float x, float z, float height) {
    const Plan& P = plan();
    const int cx = static_cast<int>(std::floor((x - P.x0) / Plan::cell)), cz = static_cast<int>(std::floor((z - P.z0) / Plan::cell));
    if (cx < 0 || cz < 0 || cx >= P.cols || cz >= P.rows) return height;
    const Vector3 p{x, 0, z};
    float num = height, den = 1;
    const auto add = [&](float w, float y) {
        if (w <= 0) return;
        const float omega = w / (1 - w + 1e-5F);
        num += omega * y; den += omega;
    };
    const auto weight = [](float d, float bed, float band) { return d <= bed ? 1.0F : 1 - smooth((d - bed) / band); };
    constexpr std::size_t most = track_defs.size();
    std::array<float, most> best_d;
    std::array<int, most> best_i;
    std::array<float, most> best_t{};
    best_d.fill(1e9F); best_i.fill(-1);
    for (const auto& [t, i] : P.cells[static_cast<std::size_t>(cz * P.cols + cx)]) {
        const auto& pts = P.tracks[static_cast<std::size_t>(t)].points;
        float u = 0;
        const float d = distance_to_segment(p, pts[static_cast<std::size_t>(i)], pts[static_cast<std::size_t>(i) + 1], u);
        if (d < best_d[static_cast<std::size_t>(t)]) {best_d[static_cast<std::size_t>(t)] = d; best_i[static_cast<std::size_t>(t)] = i; best_t[static_cast<std::size_t>(t)] = u;}
    }
    for (std::size_t t = 0; t < P.tracks.size() && t < most; ++t) {
        if (best_i[t] < 0) continue;
        const auto& pts = P.tracks[t].points;
        const auto i = static_cast<std::size_t>(best_i[t]);
        const float y = pts[i].y + (pts[i + 1].y - pts[i].y) * best_t[t];
        add(weight(best_d[t], bed_half, P.band[t][i]), y);
    }
    for (const auto& site : P.sites)
        if (const float d = flat(p, site.centre); d < site.flat + site.blend) add(weight(d, site.flat, site.blend), site.centre.y);
    if (den <= 1) return height;
    // The mountain road's own bed is its own: the shaping fades out toward it.
    const float clear = smooth((mountain::distance(x, z) - mountain::bed_half - .5F) / 7);
    return height + (num / den - height) * clear;
}

bool near(float x, float z, float margin) {
    const Plan& P = plan();
    if (x < P.x0 - margin || z < P.z0 - margin || x > P.x0 + static_cast<float>(P.cols) * Plan::cell + margin ||
        z > P.z0 + static_cast<float>(P.rows) * Plan::cell + margin) return false;
    const Vector3 p{x, 0, z};
    for (const auto& site : P.sites) if (flat(p, site.centre) < site.flat + margin) return true;
    float t = 0;
    for (const auto& track : P.tracks)
        for (std::size_t i = 0; i + 1 < track.points.size(); ++i)
            if (distance_to_segment(p, track.points[i], track.points[i + 1], t) < bed_half + margin) return true;
    return false;
}

} // namespace outland::world::backroads
