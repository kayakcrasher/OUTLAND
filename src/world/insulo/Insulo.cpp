#include "outland/world/insulo/Insulo.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>
#include <string>

namespace outland::world::insulo {
namespace {

using coast::Builder;
using coast::verdan; using coast::suda; using coast::country; using coast::fora; using coast::civic; using coast::own;

// A yaw that turns a model's +z to (x, z).
float yaw_to(Vector2 d) { return std::atan2(d.x, d.y) * RAD2DEG; }

template <std::size_t N> void lay(Settlement& town, const std::array<Vector3, N>& line, float width, RoadType type, Report& report) {
    for (std::size_t i = 0; i + 1 < N; ++i) {town.roads.push_back({line[i], line[i + 1], width, type}); ++report.roads;}
}

bool built_over(float x, float z) {
    if (!in_box(x, z)) return false;
    if (bed(approach, x, z).first < bed_half + 5) return true;
    if (const Vector2 p = beside_road(x, z); p.x > ring && p.x < mouth_to && std::abs(p.y) < mouth_half(p.x - mouth_from) + 5) return true;
    return std::hypot(x - centre.x, z - centre.y) < coast::town_islet.radius + 20;
}

}

Report install(VerdaRegion& region) {
    Report report;
    if (!terrain::TerrainHeight::coastal_layout()) return report;
    auto& towns = region.runtime_settlements();
    if (towns.empty() || std::any_of(towns.begin(), towns.end(), [](const Settlement& s) { return s.id == id; })) return report;
    for (auto& t : towns) {
        const auto before = t.assets.size();
        std::erase_if(t.assets, [](const WorldAsset& a) { return a.type == AssetType::Tree && built_over(a.position.x, a.position.z); });
        report.cleared += static_cast<int>(before - t.assets.size());
    }
    Settlement village;
    village.id = id;
    village.name = name;
    village.state = SettlementState::Peaceful;
    village.center = {centre.x, town, centre.y};

    // The roads: from the ring out to the bridge, over it, straight on down the first street to the
    // square and beyond it, and the main street across.
    lay(village, approach, road_width, RoadType::Asphalt, report);
    const Vector2 out = outward();
    const Vector3 from{out.x * bridge_from, deck, out.y * bridge_from}, to{out.x * bridge_to, deck, out.y * bridge_to};
    const auto run = [&](Vector3 p, Vector3 q, float width) {village.roads.push_back({p, q, width, RoadType::Asphalt}); ++report.roads;};
    run(approach.back(), from, road_width);
    run(from, to, road_width);
    run(to, first(landing), road_width);
    constexpr int down_hill = 19, to_quay = 10;
    for (int i = 0; i < down_hill; ++i) run(first(landing * (1 - static_cast<float>(i) / down_hill)), first(landing * (1 - static_cast<float>(i + 1) / down_hill)), road_width);
    run(first(0), first(first_end), road_width);
    run(main_street(-west_end), main_street(0), 8);
    run(main_street(0), main_street(harbour_from), 8);
    const auto step = [&](int i) { return harbour_from + (harbour_foot - harbour_from) * static_cast<float>(i) / to_quay; };
    for (int i = 0; i < to_quay; ++i) run(main_street(step(i)), main_street(step(i + 1)), 8);

    Builder b(village, report, "marstono_");
    // The bridge: an abutment on each side, nine spans, a pier under every join.
    const float along = yaw_to(out);
    b.put(own + "bridge_abutment.glb", from.x - out.x * 5, from.z - out.y * 5, along, deck + .03F);   // (clear of the land it lies level with)
    b.put(own + "bridge_abutment.glb", to.x + out.x * 5, to.z + out.y * 5, along + 180, deck + .03F);
    // (Every span but the first has the pier under its start built in: drawn as far off as the deck.)
    for (int i = 0; i < spans; ++i) {
        const float start = bridge_from + span * static_cast<float>(i);
        if (i == 0) b.put(own + "bridge_span.glb", out.x * (start + span * .5F), out.y * (start + span * .5F), along, deck);
        else {
            // (Its footprint's middle: the span's 60 m and the pier's 1.6 m before its start.)
            const float mid = start + (span - 1.6F) * .5F;
            b.put(own + "bridge_span_pier.glb", out.x * mid, out.y * mid, along, deck);
        }
    }

    // The town. Along the main street: island houses either side from its west end, their fronts
    // to it; the general store by the square in the middle; then terraced rows on both sides down to
    // the harbour, with the pub and the fish market at the end. Along the first street, up the hill to
    // the bridge and beyond the square: more houses. Lamps along both; trees in the back gardens, along the streets, round the
    // square, and in groves over the rest of the islet.
    // (Distances along the main street, `s`, are from `foot`, 262 m west of the square.)
    const Vector2 d = harbour_out(), n{-d.y, d.x}, start = at(foot_angle + 180, -foot);
    static constexpr const char* colours[]{"ochre", "rose", "sky", "white", "rose", "ochre", "white", "sky"};
    static constexpr const char* rows[]{"harbour_row_a", "harbour_row_b", "harbour_row_c"};
    static constexpr TreeKind garden[]{TreeKind::Oak, TreeKind::SpreadingOak, TreeKind::Street, TreeKind::TallOak};
    int house = 0, row = 0, planted = 0;
    const auto beside = [&](float s, float side, float off_street) {
        return Vector2{start.x + d.x * s + n.x * side * off_street, start.y + d.y * s + n.y * side * off_street};
    };
    const auto facing = [&](float side) { return yaw_to({n.x * side, n.y * side}); };   // (its front to the street)
    const auto home = [&](Vector2 p, float yaw, Vector2 back, float level = town) {
        if (b.put(verdan + "insula_domo_" + colours[house++ % 8] + ".glb", p.x, p.y, yaw, level, AssetType::House))
            b.use(BuildingPurpose::Home, p.x, p.y, yaw, level, {0, .75F, -4.6F});
        // (A tree in the back garden.)
        const TreeKind kind = garden[planted % 4];
        const float height = 7.5F + static_cast<float>(++planted % 3);
        b.tree(p.x + back.x * 14, p.y + back.y * 14, kind, height);
    };
    for (float s = 30; s <= 162; s += 22)
        for (const float side : {-1.0F, 1.0F}) home(beside(s, side, 15), facing(side), {n.x * side, n.y * side});
    // The terraced rows, shoulder to shoulder down to the harbour.
    for (const float s : {290.0F, 316.0F, 342.0F, 368.0F})   // (26 m apart: each row is 24.6 m wide)
        for (const float side : {-1.0F, 1.0F}) {
            const Vector2 p = beside(s, side, 13);
            if (b.put(suda + rows[row++ % 3] + ".glb", p.x, p.y, facing(side), town, AssetType::House))
                b.use(BuildingPurpose::Home, p.x, p.y, facing(side), town, {0, .35F, -3.4F});
        }
    // The first street, through the square in the middle: up the hill to the bridge (each house on its
    // own plot, level with the street at its door), and on beyond the square.
    const Vector2 mid{centre.x, centre.y}, up = toward_bridge(), aside{-up.y, up.x};
    const auto first_street = [&](float along, float side, float off_street) {
        return Vector2{mid.x + up.x * along + aside.x * side * off_street, mid.y + up.y * along + aside.y * side * off_street};
    };
    for (const float arm : {-1.0F, 1.0F})
        for (float along = plot_first; along <= plot_last; along += plot_every)
            for (const float side : {-1.0F, 1.0F})
                home(first_street(arm * along, side, 15), yaw_to({aside.x * side, aside.y * side}), {aside.x * side, aside.y * side}, arm > 0 ? first_level(along) : town);
    for (const float along : {-147.0F, -81.0F, 81.0F, 147.0F, 200.0F, 240.0F}) {   // (between two houses' plots)
        const Vector2 p = first_street(along, 1, 5.2F);
        b.lamp(p.x, p.y, 0, terrain::TerrainHeight::sample(p.x, p.y));
    }
    {
        const Vector2 p = beside(222, -1, 19);
        if (b.put(country + "general_store.glb", p.x, p.y, facing(-1), town, AssetType::House))
            b.use(BuildingPurpose::Shop, p.x, p.y, facing(-1), town, {0, .35F, -5.5F});
    }
    // The chapel on the square, across the street from the store: the west of the island is Baptist
    // (the world kit's churches, game::culture::Faith).
    {
        const Vector2 p = beside(222, 1, 16.5F);
        if (b.put(civic + "church_baptist.glb", p.x, p.y, facing(1), town, AssetType::House))
            b.use(BuildingPurpose::Church, p.x, p.y, facing(1), town, {0, .3F, -6.5F});
    }
    {
        const Vector2 p = beside(394, 1, 15);
        if (b.put(fora + "harbour_row_d.glb", p.x, p.y, facing(1), town, AssetType::House))
            b.use(BuildingPurpose::Pub, p.x, p.y, facing(1), town, {0, .35F, -3.4F});
    }
    {
        const Vector2 p = beside(394, -1, 16);
        if (b.put(suda + "fish_market.glb", p.x, p.y, facing(-1), town, AssetType::House))
            b.use(BuildingPurpose::Shop, p.x, p.y, facing(-1), town, {0, .35F, -4.0F});
    }
    for (float s = 20; s < 440; s += 40) {
        // (Not in the mouth of the first street.)
        const Vector2 p = beside(std::abs(s - foot) < 12 ? foot + 14 : s, s < 220 ? 1.0F : -1.0F, 5.6F);
        b.lamp(p.x, p.y, 0, s - foot > harbour_from ? terrain::TerrainHeight::sample(p.x, p.y) : town);
    }
    b.put(country + "mailbox.glb", beside(206, -1, 7).x, beside(206, -1, 7).y, facing(-1), town, AssetType::Wall, false);
    // Street trees between the houses' fronts, and a ring of them round the square.
    for (float s = 41; s < 162; s += 44)
        for (const float side : {-1.0F, 1.0F}) {const Vector2 p = beside(s, side, 6.5F); b.tree(p.x, p.y, TreeKind::Street, 6.5F);}
    // (Midway between the two streets, in the square's four corners: clear of both roadways, and within
    // 17 m of the middle, short of the terraced rows past the square.)
    for (int k = 0; k < 8; ++k) {
        const float acute = harbour_angle - landing_angle, corner = harbour_angle + (k / 2 % 2 ? (180 - acute) * .5F : -acute * .5F) + (k / 4 ? 180.0F : 0.0F);
        const Vector2 p = at(corner, k % 2 ? 16.5F : 12.0F);
        b.tree(p.x, p.y, k % 2 ? TreeKind::SpreadingOak : TreeKind::Oak, 9);
    }

    // The harbour: the stone quay, the jetty off it, boats along the wall.
    const Vector2 o = harbour_out(), t{-o.y, o.x};
    const float away = yaw_to({-o.x, -o.y});   // (the quay's sea is its -z)
    const Vector2 q = at(harbour_angle, quay_face - 10.6F);
    b.put(own + "islet_quay.glb", q.x, q.y, away, quay);
    const Vector2 j = at(harbour_angle, quay_face + 28.3F);
    b.put(civic + "fishers_jetty.glb", j.x, j.y, yaw_to(o), quay - 10, AssetType::Wall, false);
    const Vector2 face = at(harbour_angle, quay_face);
    report.boats += b.put(suda + "rowing_boats.glb", face.x + t.x * 16 + o.x * 4, face.y + t.y * 16 + o.y * 4, yaw_to(t), layout::sea_level, AssetType::Wall, false);
    report.boats += b.put(suda + "trawler_yellow.glb", face.x - t.x * 20 + o.x * 9, face.y - t.y * 20 + o.y * 9, yaw_to(t), layout::sea_level, AssetType::Wall, false);
    for (const float k : {-24.0F, 24.0F}) b.lamp(face.x + t.x * k - o.x * 3, face.y + t.y * k - o.y * 3, 0, quay);

    // The lighthouse on the islet's south-west point.
    const Vector2 l = at(lighthouse_angle, lighthouse_r);
    b.put(suda + "lighthouse.glb", l.x, l.y, yaw_to({std::cos(lighthouse_angle * DEG2RAD), std::sin(lighthouse_angle * DEG2RAD)}), lighthouse_ground, AssetType::House);

    // Groves over the rest of the islet and up the hill: clear of the buildings, the roads, the quay
    // and the lighthouse (a fixed scatter, the same every time).
    {
        std::uint32_t seed = 2087;
        const auto next = [&] { seed = seed * 1664525U + 1013904223U; return static_cast<float>(seed >> 8) / 16777216.0F; };
        const auto clear = [&](Vector2 p) {
            for (const auto& a : village.assets) {
                if (a.type == AssetType::Tree) continue;
                const float reach = std::max(a.size.x, a.size.z) * .5F + 6;
                // (A model's position is its footprint's middle: the world centres it there.)
                if (std::hypot(p.x - a.position.x, p.y - a.position.z) < reach) return false;
            }
            for (const auto& r : village.roads) {
                const auto [dist, t] = to_segment({r.start.x, r.start.z}, {r.end.x, r.end.z}, p.x, p.y);
                if (dist < r.width * .5F + 5) return false;
            }
            const Vector2 face = at(harbour_angle, quay_face);
            if (std::hypot(p.x - face.x, p.y - face.y) < 60) return false;
            const Vector2 light = at(lighthouse_angle, lighthouse_r);
            return std::hypot(p.x - light.x, p.y - light.y) > 22;
        };
        int groves = 0;
        for (int tries = 0; tries < 900 && groves < 14; ++tries) {
            const float a = next() * 2 * PI, r = 60 + next() * 215;
            const Vector2 g = at(a * RAD2DEG, r);
            if (!clear(g)) continue;
            ++groves;
            const int count = 4 + static_cast<int>(next() * 5);
            for (int k = 0; k < count; ++k) {
                const Vector2 p{g.x + (next() - .5F) * 34, g.y + (next() - .5F) * 34};
                if (std::hypot(p.x - centre.x, p.y - centre.y) > coast::town_islet.radius - 25 || !clear(p)) continue;
                const float pick = next();
                b.tree(p.x, p.y, pick < .35F ? TreeKind::Pine : pick < .7F ? TreeKind::Oak : TreeKind::SpreadingOak, 7 + next() * 5);
            }
        }
    }
    towns.push_back(std::move(village));
    physics::WorldCollision::invalidate_index();
    return report;
}

}
