#include "outland/world/insulo/Insulo.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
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
    for (const auto& [d, y] : {bed(off, x, z), bed(on, x, z), bed(aisle, x, z), bed(approach, x, z)}) if (d < bed_half + 5) return true;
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

    // The roads: off the ring and back on, out to the bridge, over it, down round the headland, the main street.
    lay(village, off, road_width, RoadType::Ramp, report);
    lay(village, on, road_width, RoadType::Ramp, report);
    lay(village, aisle, road_width, RoadType::Asphalt, report);
    lay(village, approach, road_width, RoadType::Asphalt, report);
    const Vector2 out = outward();
    const Vector3 from{out.x * bridge_from, deck, out.y * bridge_from}, to{out.x * bridge_to, deck, out.y * bridge_to};
    village.roads.push_back({approach.back(), from, road_width, RoadType::Asphalt});
    village.roads.push_back({from, to, road_width, RoadType::Asphalt});
    village.roads.push_back({to, curve(0), road_width, RoadType::Asphalt});
    report.roads += 3;
    for (int i = 0; i < 5; ++i) {village.roads.push_back({curve(i / 5.0F), curve((i + 1) / 5.0F), road_width, RoadType::Asphalt}); ++report.roads;}
    for (int i = 0; i < 24; ++i) {village.roads.push_back({descent(i / 24.0F), descent((i + 1) / 24.0F), road_width, RoadType::Asphalt}); ++report.roads;}
    for (int i = 0; i + 1 < street_points; ++i) {village.roads.push_back({street(i), street(i + 1), 8, RoadType::Asphalt}); ++report.roads;}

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

    // The town along the main street: island houses either side, their fronts to it; the general store
    // by the square in the middle; the pub and the fish market by the harbour; lamps along it.
    const Vector3 foot = street(0), harbour = street(2);
    const Vector2 d = [&] { const float l = std::hypot(harbour.x - foot.x, harbour.z - foot.z); return Vector2{(harbour.x - foot.x) / l, (harbour.z - foot.z) / l}; }();
    const Vector2 n{-d.y, d.x};
    static constexpr const char* colours[]{"ochre", "rose", "sky", "white", "rose", "ochre", "white", "sky"};
    int house = 0;
    const auto beside = [&](float s, float side, float off_street) {
        return Vector2{foot.x + d.x * s + n.x * side * off_street, foot.z + d.y * s + n.y * side * off_street};
    };
    const auto facing = [&](float side) { return yaw_to({n.x * side, n.y * side}); };   // (its back to the street's side it stands on: front to the street)
    for (const float s : {44.0F, 78.0F, 112.0F, 146.0F, 300.0F, 334.0F})
        for (const float side : {-1.0F, 1.0F}) {
            const Vector2 p = beside(s, side, 17);
            if (b.put(verdan + "insula_domo_" + colours[house++ % 8] + ".glb", p.x, p.y, facing(side), town, AssetType::House))
                b.use(BuildingPurpose::Home, p.x, p.y, facing(side), town, {0, .75F, -4.6F});
        }
    // The cross street through the square in the middle, houses along it either side.
    {
        const Vector2 mid{centre.x, centre.y};
        const auto cross = [&](float along, float side, float off_street) {
            return Vector2{mid.x + n.x * along + d.x * side * off_street, mid.y + n.y * along + d.y * side * off_street};
        };
        village.roads.push_back({{cross(-150, 0, 0).x, town, cross(-150, 0, 0).y}, {cross(150, 0, 0).x, town, cross(150, 0, 0).y}, 7, RoadType::Asphalt});
        ++report.roads;
        for (const float along : {-140.0F, -106.0F, -72.0F, 72.0F, 106.0F, 140.0F})
            for (const float side : {-1.0F, 1.0F}) {
                const Vector2 p = cross(along, side, 16);
                const float yaw = yaw_to({d.x * side, d.y * side});
                if (b.put(verdan + "insula_domo_" + colours[house++ % 8] + ".glb", p.x, p.y, yaw, town, AssetType::House))
                    b.use(BuildingPurpose::Home, p.x, p.y, yaw, town, {0, .75F, -4.6F});
            }
        for (const float along : {-120.0F, -40.0F, 40.0F, 120.0F}) {
            const Vector2 p = cross(along, 1, 5.2F);
            b.lamp(p.x, p.y, 0, town);
        }
    }
    {
        const Vector2 p = beside(222, -1, 19);
        if (b.put(country + "general_store.glb", p.x, p.y, facing(-1), town, AssetType::House))
            b.use(BuildingPurpose::Shop, p.x, p.y, facing(-1), town, {0, .35F, -5.5F});
    }
    {
        const Vector2 p = beside(392, 1, 16);
        if (b.put(fora + "harbour_row_d.glb", p.x, p.y, facing(1), town, AssetType::House))
            b.use(BuildingPurpose::Pub, p.x, p.y, facing(1), town, {0, .35F, -3.4F});
    }
    {
        const Vector2 p = beside(392, -1, 18);
        if (b.put(suda + "fish_market.glb", p.x, p.y, facing(-1), town, AssetType::House))
            b.use(BuildingPurpose::Shop, p.x, p.y, facing(-1), town, {0, .35F, -4.0F});
    }
    for (float s = 20; s < 440; s += 40) {
        // (Not in the mouth of the cross street.)
        const float middle = (centre.x - foot.x) * d.x + (centre.y - foot.z) * d.y;
        const Vector2 p = beside(std::abs(s - middle) < 8 ? middle + 10 : s, s < 220 ? 1.0F : -1.0F, 5.6F);
        b.lamp(p.x, p.y, 0, town);
    }
    b.put(country + "mailbox.glb", beside(206, -1, 7).x, beside(206, -1, 7).y, facing(-1), town, AssetType::Wall, false);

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
    b.put(suda + "lighthouse.glb", l.x, l.y, yaw_to({std::cos(lighthouse_angle * DEG2RAD), std::sin(lighthouse_angle * DEG2RAD)}), town + 1, AssetType::House);

    towns.push_back(std::move(village));
    physics::WorldCollision::invalidate_index();
    return report;
}

}
