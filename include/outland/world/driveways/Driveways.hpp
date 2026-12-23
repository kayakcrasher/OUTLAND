#pragma once
// The ways in to Verda Transporto's lots (docs/driveways.md): the four towns' freight yards, off
// their highways (layout::freight_yards), and the depot's truck park, off its yard road. Each is a
// cut through the lot's kerb and an apron from the lot's asphalt out to the road's edge.
// Header only: the land's shape (TerrainHeight) is built into targets that link nothing else.
#include "outland/world/Highways.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <raylib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace outland::world::driveways {

// The lot model (city kit ground/parking_lot_68.glb): its half size, the asphalt inside its
// pavement, and how far it stands over its ground.
inline constexpr float lot_half = 34, lot_asphalt = 30, lot_top = .15F;
// The land comes up to just under the lot's top at the cut, so there is no kerb to climb, and back
// down to the lot's ground under it.
inline constexpr float lip = .13F, lip_fall = 3.5F;
// Beside a yard's driveway, and round its lot, the land is made up over this much.
inline constexpr float shoulder = 1, bank = 6, lot_bank = 5;

struct Cut {
    Vector2 inner;            // the middle of its inner end, on the lot's asphalt
    Vector2 out;              // toward the road
    float half, road_half;    // half its width there, and at the road
    float length;             // to the road's edge
    [[nodiscard]] float half_at(float along) const { return half + (road_half - half) * std::clamp(along / length, 0.0F, 1.0F); }
    [[nodiscard]] Vector2 local(float x, float z) const {   // along (from the inner end), across
        const float dx = x - inner.x, dz = z - inner.y;
        return {dx * out.x + dz * out.y, dz * out.x - dx * out.y};
    }
    [[nodiscard]] Vector3 at(float along, float across) const {
        return {inner.x + out.x * along - out.y * across, 0, inner.y + out.y * along + out.x * across};
    }
};

inline constexpr float kerb = lot_half - lot_asphalt;             // from the inner end to the lot's edge
// A yard's loop is centred this far from its highway's centre line (dev::freight_yards).
inline constexpr float yard_reach = highways::paved_half + 28 + 24;
inline constexpr std::size_t yard_count = std::size(layout::freight_yards);

inline Cut yard_cut(const layout::FreightYard& yard) {
    return {{yard.centre.x - yard.out.x * lot_asphalt, yard.centre.z - yard.out.z * lot_asphalt},
            {-yard.out.x, -yard.out.z}, 8, 13, yard_reach - lot_asphalt - highways::paved_half};
}

// The depot's truck park (its lots' front edge on z = -92, the yard road's on -91): a cut in front
// of each group of rigs, lapped a metre onto the road, whose lamps stand on the pavement between.
inline constexpr float depot_foot = kerb + 1;
inline constexpr std::array<Cut, 4> depot_cuts{{
    {{-525.5F, -96}, {0, 1}, 19.5F, 19.5F, kerb + 2},
    {{-553.75F, -96}, {0, 1}, 4.25F, 4.25F, kerb + 2},
    {{-579.75F, -96}, {0, 1}, 5.25F, 5.25F, kerb + 2},
    {{-601.5F, -96}, {0, 1}, 12.5F, 12.5F, kerb + 2},
}};

// La Ringo's truck parks, each behind its roadhouse's car park, 2 m of grass and a kerb between
// them: two links across, one toward each end, for the rigs to come in by one and leave by the
// other. (All on one level: only paved.)
inline std::array<Cut, 2> rest_cuts(const highways::RestArea& rest) {
    const float dx = rest.truck_park.x - rest.lot.x, dz = rest.truck_park.z - rest.lot.z, l = std::hypot(dx, dz);
    const Vector2 out{dx / l, dz / l};
    const auto link = [&](float across) {
        return Cut{{rest.lot.x + out.x * lot_asphalt - out.y * across, rest.lot.z + out.y * lot_asphalt + out.x * across}, out, 7, 7, l - lot_asphalt - 15};
    };
    return {link(-20), link(20)};
}

// Whether a road is a yard's way in, off the highway: the apron and the lot are drawn for it.
inline bool stem(Vector3 start, Vector3 end) {
    for (const auto& yard : layout::freight_yards) {
        const auto near = [&](Vector3 p, float back) {
            return std::hypot(p.x - yard.centre.x + yard.out.x * back, p.z - yard.centre.z + yard.out.z * back) < 1;
        };
        if (near(start, yard_reach) && near(end, 24)) return true;
    }
    return false;
}

inline float ease(float t) { t = std::clamp(t, 0.0F, 1.0F); return t * t * (3 - 2 * t); }

// `before`: the land at any point before this. A yard's lot stands level, clear of the hill round
// it, and its driveway climbs or drops evenly from the highway's roadbed to it.
template <class Before>
float graded(float x, float z, Before&& before) {
    for (const auto& cut : depot_cuts) {
        const auto p = cut.local(x, z);
        if (p.x < kerb - lip_fall || p.x > depot_foot || std::abs(p.y) > cut.half + .5F) continue;
        const float up = p.x < kerb ? (p.x - kerb + lip_fall) / lip_fall : (depot_foot - p.x) / (depot_foot - kerb);
        return before(x, z) + lip * up * std::clamp((cut.half + .5F - std::abs(p.y)) / .5F, 0.0F, 1.0F);
    }
    for (const auto& yard : layout::freight_yards) {
        const float dx = x - yard.centre.x, dz = z - yard.centre.z;
        if (dx * dx + dz * dz > 4000) continue;
        const float land = before(x, z);
        const float level = yard.level > -50 ? yard.level : before(yard.centre.x, yard.centre.z);
        const auto cut = yard_cut(yard);
        const auto p = cut.local(x, z);
        const float outside = std::hypot(std::max(std::abs(p.x + lot_asphalt) - lot_half, 0.0F), std::max(std::abs(p.y) - lot_half, 0.0F));
        const float foot = yard_reach - lot_asphalt - highways::grade_flat;   // where the roadbed ends
        if (p.x >= foot) return land;
        float h = level + (land - level) * ease(outside / lot_bank);
        const float beside = (std::abs(p.y) - cut.half_at(p.x) - shoulder) / bank;
        if (beside >= 1 || p.x <= kerb - lip_fall) return h;
        float way = level + lip * (p.x - kerb + lip_fall) / lip_fall;
        if (p.x > kerb) {
            const auto edge = cut.at(foot, p.y);
            const float road = before(edge.x, edge.z);
            way = level + lip + (road - level - lip) * ease((p.x - kerb) / (foot - kerb));
        } else if (std::abs(p.y) > cut.half + shoulder) return h;   // (the lip stays under the lot)
        return way + (h - way) * ease(beside);
    }
    return before(x, z);
}

}
