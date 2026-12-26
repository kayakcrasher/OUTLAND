#include "outland/world/kabo/Kabo.hpp"
#include "outland/world/coast/Builder.hpp"
#include "outland/world/BuildingPurpose.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <map>
#include <string>

namespace outland::world::kabo {
namespace {

using coast::Builder;
using coast::verdan; using coast::suda; using coast::country; using coast::fora; using coast::civic;

template <std::size_t N> void lay(Settlement& town, const std::array<Vector3, N>& line, float width, RoadType type, Report& report) {
    for (std::size_t i = 0; i + 1 < N; ++i) {town.roads.push_back({line[i], line[i + 1], width, type}); ++report.roads;}
}

// Is (x, z) on the village's ground, its road or its track (trees there are cleared)?
bool built_over(float x, float z) {
    if (!in_box(x, z)) return false;
    if (outside(quay_box, x, z) < 4 || bed(street, x, z).first < street_half + 6) return true;
    if (x > 1425 && x < 1660 && z > 1780 && z < 1880) return true;   // (the plots)
    if (std::hypot(x - lighthouse.x, z - lighthouse.z) < lighthouse_flat + 4) return true;
    if (bed(cove, x, z).first < cove_half + cove_bank * .5F) return true;
    return bed(road, x, z).first < bed_half + 4 || bed(track, x, z).first < bed_half + 4;
}

}

Report install(VerdaRegion& region) {
    Report report;
    if (!terrain::TerrainHeight::coastal_layout()) return report;
    auto& towns = region.runtime_settlements();
    if (towns.empty() || std::any_of(towns.begin(), towns.end(), [](const Settlement& s) { return s.id == id; })) return report;
    // Trees off the new ground.
    for (auto& t : towns) {
        const auto before = t.assets.size();
        std::erase_if(t.assets, [](const WorldAsset& a) { return a.type == AssetType::Tree && built_over(a.position.x, a.position.z); });
        report.cleared += static_cast<int>(before - t.assets.size());
    }
    Settlement town;
    town.id = id;
    town.name = name;
    town.state = SettlementState::Peaceful;
    town.center = {1560, top, street[2].z};
    // Kaba vojo in from Suda Haveno, the street down through the village, the track up to the light.
    lay(town, road, road_width, RoadType::Dirt, report);
    lay(town, street, street_width, RoadType::Gravel, report);
    lay(town, track, road_width, RoadType::Dirt, report);

    Builder b(town, report, "lumkabo_");
    // The houses, stepping down the hill: the top row above the street's top, a lower row on its
    // lower leg, every front door onto the street (and the sea beyond); the general store among the
    // top row. Lamps along the street, a mailbox by the store.
    static constexpr const char* colours[]{"ochre", "rose", "sky", "white", "ochre", "rose", "sky", "white", "ochre", "rose"};
    int house = 0;
    const auto home = [&](const Lot& l) {
        if (b.put(verdan + "insula_domo_" + colours[house++ % 10] + ".glb", l.x, l.z, l.yaw, l.y, AssetType::House))
            b.use(BuildingPurpose::Home, l.x, l.z, l.yaw, l.y, {0, .75F, -4.6F});
    };
    for (const float x : top_row) {
        const Lot l = lot_top(x);
        if (x == 1574) {
            if (b.put(country + "general_store.glb", l.x, l.z + 1, 180, l.y, AssetType::House))
                b.use(BuildingPurpose::Shop, l.x, l.z + 1, 180, l.y, {0, .35F, -5.5F});
        } else home(l);
    }
    for (const float x : lower_row) home(lot_lower(x));
    {
        const Lot l = lot_church();
        if (b.put(civic + "church_orthodox.glb", l.x, l.z, l.yaw, l.y, AssetType::House))
            b.use(BuildingPurpose::Church, l.x, l.z, l.yaw, l.y, {0, .3F, -7.5F});
    }
    for (std::size_t i = 0; i + 1 < street.size(); i += 2) {
        const Vector3 p = street[i], q = street[i + 1];
        const float l = std::max(.01F, std::hypot(q.x - p.x, q.z - p.z));
        Vector2 out{-(q.z - p.z) / l, (q.x - p.x) / l};   // across the street
        if (out.y < 0) out = {-out.x, -out.y};             // (to its sea side)
        // At the bends that spot can be on the next stretch of the street, or on the track: then
        // across the street, or halfway along this stretch.
        for (const auto& [along, side] : {std::pair{0.0F, 1.0F}, {0.0F, -1.0F}, {.5F, 1.0F}, {.5F, -1.0F}}) {
            const float off = (street_half + 1.2F) * side;
            const float x = p.x + (q.x - p.x) * along + out.x * off, z = p.z + (q.z - p.z) * along + out.y * off;
            if (bed(street, x, z).first < street_half + 1.1F || bed(track, x, z).first < bed_half + 1.1F) continue;
            b.lamp(x, z, 0, p.y + (q.y - p.y) * along);
            break;
        }
    }
    // (On the ground where they stand: the street slopes past the store; the woodpiles behind two houses,
    // on the back of their level pads - the houses reach 5.45 m back of a lot's middle, the pads 8.5 m.)
    {
        const float mail_z = street[2].z - 5;
        b.put(country + "mailbox.glb", 1590, mail_z, 180, terrain::TerrainHeight::sample(1590, mail_z), AssetType::Wall, false);
    }
    for (const float x : {1480.0F, 1612.0F}) {
        const Lot l = lot_top(x);
        b.put(country + "woodpile.glb", x + 3, l.z - 7, 0, l.y);   // (east of the back door's porch: BUG-058)
    }

    // The quay: the fish market, the pub and a row of fishers' homes along its back, the boat shed at
    // its east end; the jetty off its middle, the boats along the wall, lamps along the edge.
    // (The apron: a stone quay 196 m long, its sea wall on the berth's edge: 10.04 m from the model's
    // middle, whose landing stage reaches out past the wall.)
    b.put(fora + "harbour_apron.glb", 1571, quay_box.z1 - 10.04F, 180, quay);
    const float back = quay_box.z0 + 9;
    if (b.put(suda + "fish_market.glb", 1493, back, 180, quay, AssetType::House))
        b.use(BuildingPurpose::Shop, 1493, back, 180, quay, {0, .35F, -4.0F});
    if (b.put(fora + "harbour_row_d.glb", 1522, back, 180, quay, AssetType::House))
        b.use(BuildingPurpose::Pub, 1522, back, 180, quay, {0, .35F, -3.4F});
    if (b.put(suda + "harbour_row_a.glb", 1550 + 12.3F, back, 180, quay, AssetType::House))
        b.use(BuildingPurpose::Home, 1550 + 12.3F, back, 180, quay, {0, .35F, -3.4F});
    b.put(fora + "boat_shed.glb", 1652, back + 2, 180, quay, AssetType::House);
    b.put(civic + "fishers_jetty.glb", 1604, quay_box.z1 + 28.3F, 0, quay - 10, AssetType::Wall, false);   // (solid: walk out on it)
    report.boats += b.put(suda + "rowing_boats.glb", 1478, quay_box.z1 + 4, 90, layout::sea_level, AssetType::Wall, false);
    report.boats += b.put(suda + "rowing_boats.glb", 1540, quay_box.z1 + 4, 90, layout::sea_level, AssetType::Wall, false);
    report.boats += b.put(suda + "trawler_green.glb", 1672, quay_box.z1 + 9, 90, layout::sea_level, AssetType::Wall, false);
    for (float x = quay_box.x0 + 18; x < quay_box.x1 - 6; x += 44) if (std::abs(x - 1604) > 10) b.lamp(x, quay_box.z1 - 2.5F, 180, quay);

    // The lighthouse on the point, its lamp toward the sea.
    b.put(fora + "fora_lighthouse.glb", lighthouse.x, lighthouse.z, 225, lighthouse.y, AssetType::House);

    towns.push_back(std::move(town));
    physics::WorldCollision::invalidate_index();
    return report;
}

}
