#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <raylib.h>
#include <string_view>

namespace outland::world::layout {
struct Site {
    std::string_view id, name, identity;
    Vector3 center;
};
// Stable IDs are also map, marker and NPC persistence identities.
inline constexpr std::array<Site, 5> sites{
    {{"capital_verda", "Verda", "central capital", {0, 0, 0}},
     {"village_espera", "Espera", "northern rural town", {0, 0, -1800}},
     {"port_luma", "Porto Luma", "eastern trading port", {1750, 0, -400}},
     {"south_haven", "Suda Haveno", "southern residential haven", {300, 0, 1800}},
     {"west_roka", "Roka", "western industrial town", {-1750, 0, 450}}}};
// Hamlets: small places the world kit builds off the highways, each on its own level pad. They
// are not sites (no highway of their own); the ring road passes them.
inline constexpr std::array<Site, 4> hamlets{
    {{"hamlet_ruldomaro", "Ruldomaro", "trailer-park hamlet on the eastern ring road", {997, 0, -997}},
     {"hamlet_vojrando", "Vojrando", "highway stop on the Porto Luma road", {1312, 0, -239}},
     {"hamlet_pinejo", "Pinejo", "pine-wood trailer stop on the north-west ring road", {-965, 0, -1017}},
     {"hamlet_sablovalo", "Sablovalo", "sandy-valley trailer stop on the south-west ring road", {-909, 0, 1077}}}};
// Roka is an industrial city: a street grid with works to the west, on a wide pad like Porto Luma's.
inline constexpr float roka_flat_radius = 220;
// Sovaĝejo, the backcountry settlement, sits north of Roka at the end of a dirt road, on its own pad.
inline constexpr Vector3 sovagejo_center{-1790, 0, 90};
inline constexpr float sovagejo_flat_radius = 95;
inline constexpr float hamlet_flat_radius = 72;
inline constexpr Vector3 legacy_espera{0, 0, -70};
inline constexpr float sea_level = -32;
// Downtown Verda City's street grid (the world kit's downtown()): its outer street edges. The
// north-south highway runs straight through it down x = 0 as a planted boulevard.
inline constexpr float downtown_half_x = 179, downtown_half_z = 176;
inline constexpr float downtown_south_edge = 268;   // the row of blocks south of the grid ends here
inline constexpr float downtown_north_edge = 344;   // ...and Norda Kvartalo's two rows north of it here
// How far (x, z) is outside the level rectangle downtown stands on (0 inside).
inline float downtown_outside(float x, float z) {
    const float dx = std::max(std::abs(x) - downtown_half_x - 6, 0.0F);
    const float dz = std::max({z - downtown_south_edge, -z - downtown_north_edge, 0.0F});
    return std::hypot(dx, dz);
}
// Ĝardenkvartalo, the garden quarter (the world kit's garden_quarter()): the two pockets inside La
// Levita's curves, west and east of Norda Kvartalo and north of the suburbs, levelled for it.
inline constexpr float garden_near = 150, garden_far = 338, garden_north = 300, garden_south = 150;
// How far (x, z) is outside the garden quarter's level ground (0 inside).
inline float garden_outside(float x, float z) {
    const float dx = std::max({garden_near - std::abs(x), std::abs(x) - garden_far, 0.0F});
    const float dz = std::max({z + garden_south, -garden_north - z, 0.0F});
    return std::hypot(dx, dz);
}
// Kvartalo Verdana, the Verdan quarter (the world kit's verdan_quarter()): the two pockets inside
// La Levita's south curves, between the suburbs' south row and the line, levelled for it.
inline constexpr float verdan_near = 172, verdan_far = 326, verdan_north = 196, verdan_south = 296;
// How far (x, z) is outside the Verdan quarter's level ground (0 inside).
inline float verdan_outside(float x, float z) {
    const float dx = std::max({verdan_near - std::abs(x), std::abs(x) - verdan_far, 0.0F});
    const float dz = std::max({verdan_north - z, z - verdan_south, 0.0F});
    return std::hypot(dx, dz);
}
// The Chicago blocks east of La Levita (the world kit's east_blocks()): from the L's corridor to the
// east suburbs' edge street, from behind the suburbs' north row north to their far street.
inline constexpr float east_blocks_x0 = 338, east_blocks_x1 = 484, east_blocks_z0 = -376, east_blocks_z1 = -150;
// How far (x, z) is outside their level ground (0 inside).
inline float east_blocks_outside(float x, float z) {
    const float dx = std::max({east_blocks_x0 - x, x - east_blocks_x1, 0.0F});
    const float dz = std::max({east_blocks_z0 - z, z - east_blocks_z1, 0.0F});
    return std::hypot(dx, dz);
}
inline constexpr bool in_downtown(float x, float z) { return x > -downtown_half_x && x < downtown_half_x && z > -downtown_half_z - 90 && z < downtown_half_z + 90; }
// Ŝtata Malliberejo, Verda's only state prison: alone on a level pad outside the ring road to the
// south-east, a kilometre from the nearest town; its gate faces the ring (yaw 45: the model's
// front, -Z, toward the island's centre), and an access road runs out to it from the ring.
// Verda Transporto's freight yards beside the highway outside the four county towns (the world
// kit's freight_yards()): the loop's centre and the way out from the highway to it. Each stands on
// its own level pad (TerrainHeight), paved over, so the loop and the yard read as a real yard.
// `level`: the pad's height, the highway's where the yard's road joins it, so the way in is level
// (no bank to climb or drop off between the highway and the yard); below -50, the land's own.
struct FreightYard { const char* town; Vector3 centre; Vector3 out; float level{-100}; };
inline constexpr FreightYard freight_yards[]{
    {"village_espera", {-61.4F, 0, -1430}, {-1, 0, 0}},
    {"port_luma", {1368.23F, 0, -410.74F}, {-.3473F, 0, -.9377F}, 3.0F},
    {"south_haven", {301.66F, 0, 1383.58F}, {.9795F, 0, -.2016F}, -.5F},
    {"west_roka", {-1366.57F, 0, 410.68F}, {.2359F, 0, .9718F}, 10.8F},
};
inline constexpr float freight_yard_flat_radius = 48, freight_yard_blend = 40;
inline constexpr Vector3 prison_center{1290, 0, 1290};
inline constexpr float prison_yaw = 45;
inline constexpr float prison_flat_radius = 64;
// Inside its cell block (tools/generate_city_kit.py PRISON_*), in the prison's frame (x across, z
// from the gate to the back): twelve cells along the back wall, a barred front at z 20, and the
// SHU's two solitary cells (steel doors at z 17) east of the last one.
inline constexpr float prison_cell_x0 = -29.6F, prison_cell_w = 4, prison_cell_front = 20, prison_cell_back = 25.6F;
inline constexpr int prison_cells = 12;
inline constexpr float prison_shu_x0 = prison_cell_x0 + prison_cells * prison_cell_w, prison_shu_front = 17;
inline constexpr float prison_shu_mid = (prison_shu_x0 + 29.6F) * .5F;
inline constexpr float capital_flat_radius = 180;
// Verda City's industrial quarter (Industria Kvartalo), west of the west suburbs and south of the
// Roka highway: level ground (the suburbs' level) for Verda Transporto's freight depot.
inline constexpr float freight_x0 = -652, freight_x1 = -490, freight_z0 = -178, freight_z1 = -34;
inline float freight_outside(float x, float z) {
    return std::hypot(std::max({freight_x0 - x, x - freight_x1, 0.0F}), std::max({freight_z0 - z, z - freight_z1, 0.0F}));
}
// Porto Luma's cargo terminal (Kargohaveno de Porto Luma). The town stands 38 m over the sea, so a
// ramp runs from the quay road (x 1950) straight out east down to a quay at the shore: a level
// apron 4 m over the water with deep water dredged along its face, where the cargo ship berths.
inline constexpr float cargo_z = -470;                        // the ramp's centre line
inline constexpr float cargo_ramp_x0 = 1950, cargo_ramp_x1 = 2178, cargo_ramp_half = 8;
inline constexpr float cargo_quay_x1 = 2238, cargo_quay_half = 56;    // the apron: x ramp_x1..quay_x1, z cargo_z +- half
inline constexpr float cargo_quay_height = sea_level + 4;
inline constexpr float cargo_berth_depth = sea_level - 12;   // the dredged berth along the quay face
inline constexpr Vector3 cargo_loading{2214, 0, -481};      // on the quay lane, under the cranes: where rigs load
// The fishers' quay (Fiŝista Kajo): the same quay runs on south from the cargo apron to the street
// at z = fish_z, where a second ramp climbs back to the quay road - down one ramp, along the quay
// lane and up the other, a rig never has to turn round. The fishers' jetty stands off the quay face
// there (the locals' boats; the cargo terminal's end is for the ship that supplies the island).
inline constexpr float fish_z = -360;                         // the second ramp's centre line (Porto Luma's z + 40 street)
inline constexpr float quay_z0 = cargo_z - cargo_quay_half, quay_z1 = fish_z + 18;   // the whole quay, end to end
inline constexpr float quay_lane_x = 2214;                    // the lane along the quay, under the cranes
inline constexpr Vector3 fishers_jetty{cargo_quay_x1, 0, fish_z};   // the jetty's land end, at the quay face
// On the quay's concrete (the cargo apron and the fishers' quay, end to end): no grass grows there.
inline constexpr bool on_quay(float x, float z) { return x > cargo_ramp_x1 - 1 && x < cargo_quay_x1 + 1 && z > quay_z0 - 1 && z < quay_z1 + 1; }
// Marnafto's diesel lanes for the big rigs (city kit civic/diesel_island.glb, 4 x 12 m; the game
// finds them by model), each 2.5 m clear of the road a rig pulls up on: one beside the quay lane
// on the fishers' quay, one in Verda Transporto's yard, and one inside each freight yard's loop
// (placed there by the kit).
inline constexpr Vector3 quay_diesel{quay_lane_x + 11.5F, 0, fish_z - 40};   // 2.5 m clear of the lane
// Suda Haveno's fishing harbour (Haveno de Suda; the town is named for it). The town stands on its
// pad 35 m over the sea, so a ramp road runs down the slope from the south street, south-west, to a
// stone quay at the shore 3 m over the water, with the boats' berth dredged along its face. A row
// of shops and flats along the back of the quay faces the sea over the quay lane; the fish market
// stands on the quay's front; the breakwater runs out from its west end, the lighthouse at its tip.
inline constexpr float suda_quay_x0 = 60, suda_quay_x1 = 300, suda_quay_z0 = 2092, suda_quay_z1 = 2138;
inline constexpr float suda_quay_height = sea_level + 3;
inline constexpr float suda_berth_depth = sea_level - 7;
inline constexpr Vector3 suda_ramp_top{220, 0, 1920}, suda_ramp_foot{70, 0, 2110};   // (the top: on the south street)
inline constexpr float suda_ramp_half = 6;
inline constexpr float suda_lane_z = 2110;                     // the lane along the quay, ramp foot to the east end
// The boatyard's desk on the quay's edge (docs/boats.md), and its berths off the quay face where a
// bought boat is delivered (nearest the desk first, in USE reach of it) (the free stretch between the trawlers, before the fish market).
inline constexpr Vector3 suda_boatyard{164, suda_quay_height, suda_quay_z1 - 1.8F};
inline constexpr std::array<Vector3, 6> suda_berths{{
    {168, sea_level, suda_quay_z1 + 1.9F}, {158, sea_level, suda_quay_z1 + 1.9F}, {188, sea_level, suda_quay_z1 + 3.0F},
    {160, sea_level, suda_quay_z1 + 8}, {176, sea_level, suda_quay_z1 + 9}, {192, sea_level, suda_quay_z1 + 10}}};
inline constexpr bool on_suda_quay(float x, float z) { return x > suda_quay_x0 - 1 && x < suda_quay_x1 + 1 && z > suda_quay_z0 - 1 && z < suda_quay_z1 + 1; }
inline constexpr Vector3 freight_depot_gate{-560, 0, -84};   // Verda Transporto's front, on the yard road
inline constexpr Vector3 freight_boss{-556.5F, 0, -71.5F};     // the boss, out front of the office door (facing the road)
inline constexpr Vector3 depot_diesel{-612, 0, -72};          // the company's diesel lane, north side of the yard road
// Verda's suburbs, west (Okcidenta Verda) and east (Orienta Verda): level ground either side of
// downtown, |x| in [suburb_near, suburb_far], |z| <= suburb_half.
inline constexpr float suburb_near = 150, suburb_far = 485, suburb_half = 190;
// Porto Luma is a city now: its building pad is wider than the other towns'.
inline constexpr float town_flat_radius = 205, port_flat_radius = 205;  // Espera and Suda Haveno are cities now too
inline constexpr float shoreline_band = 160;
// The north coast (Altverdo's shore): the island reaches further north here, and comes down to the
// sea over a long, gentle slope to a wide sandy beach (TerrainHeight). north_weight is 1 along the
// whole north side and fades out round to the north-east and north-west.
inline constexpr float north_reach = 320;           // how much further north the shore runs
inline constexpr float beach_width = 120;           // dry sand, from the back of the beach to the waterline
inline constexpr float beach_top = sea_level + 3;   // the back of the beach
inline float north_weight(float x, float z) {
    const float off = std::abs(std::atan2(x, -z));   // radians from due north
    const float t = std::clamp((off - .85F) / .45F, 0.0F, 1.0F);
    return 1 - t * t * (3 - 2 * t);
}
inline float shore_radius(float x, float z) {
    const float angle = std::atan2(z, x);
    return 2200 + 120 * std::sin(3 * angle) + 80 * std::cos(5 * angle) + north_reach * north_weight(x, z);
}
// The coastal plain behind the north beach: the land at (x, z) is never higher than this, `inland`
// metres behind the back of the beach. Below Espera it is one even 7% slope from the town's edge to
// the sand; out to the sides it steepens further in, so Altverdo's hills stand as they were.
inline float coastal_plain(float inland, float x, float z) {
    const float d = std::max(inland, 0.0F);
    const float t = std::clamp((std::abs(std::atan2(x, -z)) - .25F) / .25F, 0.0F, 1.0F);
    return beach_top + .07F * d + .0004F * t * t * (3 - 2 * t) * d * d;
}
// Espera Strando (Espera Beach): the beach town below Espera, on a level terrace behind the north
// beach. Its promenade runs along the terrace's seaward edge; Strandvojo comes down to it from
// Espera's north edge street. Settlement id "beach_espera_strando" (built by the world kit).
inline constexpr Vector3 strando_center{0, 0, -2438};               // the middle of its row of blocks
inline constexpr float strando_half_x = 214, strando_half_z = 54;    // the terrace
inline constexpr float strando_level = sea_level + 10;                // its height
inline constexpr float strando_blend = 40;
// How far (x, z) is outside the terrace (0 on it).
inline float strando_outside(float x, float z) {
    return std::hypot(std::max(std::abs(x - strando_center.x) - strando_half_x, 0.0F),
                      std::max(std::abs(z - strando_center.z) - strando_half_z, 0.0F));
}
inline const Site *find(std::string_view id) {
    for (const auto &site : sites)
        if (site.id == id)
            return &site;
    return nullptr;
}
} // namespace outland::world::layout
