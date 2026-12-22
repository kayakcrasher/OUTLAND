#include "Ground.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/HighwayNetwork.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>

namespace outland::world::pavements {
namespace {
// street_light.glb is centred on its bounds: the post stands this far behind its position, the arm
// reaching out along its local +x.
constexpr float post = .677F;
constexpr float kerb = .5F;       // where a post stands, off the kerb
constexpr float reach = 3.5F;     // the furthest off a street a lamp lights it from
bool lamp(const WorldAsset& a) { return a.model_path.find("Traffic lights/street_light") != std::string::npos; }
}

void stand_lamps(VerdaRegion& region, const std::vector<Street>& streets, int& turned, int& moved, int& stood) {
    const auto& network = highways::network(region);
    auto& towns = region.runtime_settlements();
    // The paving alone: what the lamps stand on. (Asked of the whole region, the ground's height
    // would have every building near a lamp load its collision mesh, seconds of it.)
    VerdaRegion ground_only(true);
    {
        Settlement slabs;
        for (const auto& town : towns) for (const auto& a : town.assets) if (paving(a)) slabs.assets.push_back(a);
        ground_only.runtime_settlements().clear();
        ground_only.runtime_settlements().push_back(std::move(slabs));
    }
    // Whatever stands at the kerb already: a lamp is never moved into it.
    std::vector<Vector2> posts;
    for (const auto& town : towns)
        for (const auto& a : town.assets)
            if (a.vehicle.definition.empty() && !lamp(a) && (a.type == AssetType::Tree || (a.size.y > .5F && a.size.x * a.size.z < 12))) posts.push_back({a.position.x, a.position.z});
    for (auto& town : towns)
        for (auto& a : town.assets) {
            if (!lamp(a)) continue;
            const float yaw = a.rotation_y * DEG2RAD;
            const Vector2 arm{std::cos(yaw), -std::sin(yaw)}, foot{a.position.x - arm.x * post, a.position.z - arm.y * post};
            // The street it stands by, and the way to it.
            const Street* street = nullptr;
            float best = reach, along = 0, across = 0;
            for (const auto& s : streets) {
                const float x = foot.x - s.a.x, z = foot.y - s.a.y, t = x * s.along.x + z * s.along.y, c = z * s.along.x - x * s.along.y;
                if (t < 0 || t > s.length || std::abs(c) - s.half >= best) continue;
                // (Down the middle of a highway: a pair on the median, one lamp for each side.)
                best = std::abs(c) - s.half; street = &s; along = t; across = c;
            }
            // At a bend's corner, past the ends of both streets: the arm to the bend.
            Vector2 bend{};
            const bool corner = !street;
            if (corner) for (const auto& s : streets) {
                const float d = off(s, foot);
                if (d >= best) continue;
                const float t = std::clamp((foot.x - s.a.x) * s.along.x + (foot.y - s.a.y) * s.along.y, 0.0F, s.length);
                best = d; street = &s; bend = {s.a.x + s.along.x * t - foot.x, s.a.y + s.along.y * t - foot.y};
            }
            if (!street) continue;
            const Vector2 normal{-street->along.y, street->along.x};
            const bool median = !corner && best < -1;
            Vector2 way;
            if (corner) {
                const float l = std::max(.01F, std::hypot(bend.x, bend.y));
                way = {bend.x / l, bend.y / l};
            } else if (median) {
                if (std::abs(across) > 1) continue;
                const bool first = arm.x + arm.y > 0;
                way = {normal.x * (first ? 1.0F : -1.0F), normal.y * (first ? 1.0F : -1.0F)};
                if (std::abs(arm.x * normal.x + arm.y * normal.y) > .9F) way = arm;
            } else way = {normal.x * (across > 0 ? -1.0F : 1.0F), normal.y * (across > 0 ? -1.0F : 1.0F)};
            Vector2 stand = foot;
            if (!median && !corner && street->type == RoadType::Asphalt && (best < .3F || best > .75F)) {
                for (const float slide : {0.0F, 1.0F, -1.0F, 2.0F, -2.0F, 3.0F, -3.0F, 4.0F, -4.0F}) {
                    const float t = along + slide, out = std::copysign(street->half + kerb, across);
                    const Vector2 p{street->a.x + street->along.x * t + normal.x * out, street->a.y + street->along.y * t + normal.y * out};
                    if (t < 0 || t > street->length || network.on_apron(p.x, p.y)) continue;
                    if (std::any_of(streets.begin(), streets.end(), [&](const Street& s) { return &s != street && off(s, p) < .3F; })) continue;
                    if (std::any_of(posts.begin(), posts.end(), [&](Vector2 q) { return std::hypot(q.x - p.x, q.y - p.y) < 1.1F; })) continue;
                    stand = p;
                    break;
                }
            }
            if (median) stand = {a.position.x, a.position.z};   // (the pair back to back about one spot)
            const Vector3 before = a.position;
            const bool turn = arm.x * way.x + arm.y * way.y < .98F;
            if (turn) {a.rotation_y = std::atan2(-way.y, way.x) * RAD2DEG; a.vehicle.home_yaw = a.rotation_y; ++turned;}
            if (median) continue;
            if (std::hypot(stand.x - foot.x, stand.y - foot.y) > .05F) ++moved;
            a.position.x = stand.x + way.x * post;
            a.position.z = stand.y + way.y * post;
            const float land = terrain::TerrainHeight::sample(stand.x, stand.y);
            const float y = physics::WorldCollision::ground_height({stand.x, land + .5F, stand.y}, land + .5F, ground_only);
            if (std::abs(before.y - y) > .05F) ++stood;
            a.position.y = y;
            a.vehicle.home = a.position;
        }
}

}
