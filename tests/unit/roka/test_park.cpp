// Roka's ballpark (world::roka::Park): what is added round it, and that the game it is built for -
// the field, the seats, the gate, the buses - is left as it was.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/culture/Signage.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/roka/Air.hpp"
#include "outland/game/roka/Night.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roka/Park.hpp"
#include "outland/world/roka/Works.hpp"
#include <raymath.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace outland;
using namespace world;
using physics::WorldCollision;
namespace bp = world::ballpark;

namespace {
void walk(const VerdaRegion& region, const char* what, const std::vector<Vector3>& points) {
    constexpr float stride = .08F, radius = .32F;
    Vector3 body = points.front();
    float feet = WorldCollision::ground_height(body, body.y + .3F, region);
    for (std::size_t i = 1; i < points.size(); ++i) {
        for (int steps = 0; std::hypot(points[i].x - body.x, points[i].z - body.z) > .12F; ++steps) {
            const float dx = points[i].x - body.x, dz = points[i].z - body.z, d = std::hypot(dx, dz), k = std::min(stride, d) / d;
            body = WorldCollision::resolve_body_movement({body.x, feet, body.z}, {body.x + dx * k, feet, body.z + dz * k}, feet, region, radius);
            feet = WorldCollision::ground_height(body, feet, region);
            if (steps > 3000) { std::fprintf(stderr, "%s: stuck before point %zu\n", what, i); assert(false); }
        }
        if (std::abs(feet - points[i].y) > .3F) { std::fprintf(stderr, "%s: point %zu is %.2f off\n", what, i, feet - points[i].y); assert(false); }
    }
}
}

int main() {
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(creator::CreatorMapIO::load(region, "maps/verda_world.map"));
    const auto before = bp::find(region)[4];
    assert(!roka::install_park(region) && roka::park(region).team == -1);   // it goes with the works
    assert(roka::install(region));
    {   // A builder's own piece where one would go: their park is left alone.
        VerdaRegion edited = region;
        WorldAsset shed;
        shed.id = "creator_my_shed";
        shed.position = before.to_world({20, 0, -59.4F});
        shed.size = {4, 3, 4};
        edited.runtime_settlements().front().assets.push_back(shed);
        assert(!roka::install_park(edited) && !roka::park_installed(edited));
    }
    assert(roka::install_park(region) && !roka::install_park(region));
    const auto park = roka::park(region);
    assert(park.team == 4 && Vector3Distance(park.origin, before.origin) < .001F && park.yaw == before.yaw);

    // The models: as big as the table says, inside the park's own ground, level, and off the field.
    int placed = 0;
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            if (!a.id.starts_with("roka_park_")) continue;
            const auto& p = roka::park_pieces()[static_cast<std::size_t>(placed++)];
            const auto mesh = physics::MeshCollisionLibrary::get(a.model_path);
            assert(mesh);
            const Vector3 size{mesh->max.x - mesh->min.x, mesh->max.y - mesh->min.y, mesh->max.z - mesh->min.z};
            if (Vector3Distance(size, p.size) > .05F) { std::fprintf(stderr, "%s is %.2f %.2f %.2f\n", a.model_path.c_str(), size.x, size.y, size.z); assert(false); }
            for (const float sx : {-.5F, .5F}) for (const float sz : {-.5F, .5F}) {
                const float t = p.yaw * DEG2RAD, x = sx * p.size.x, z = sz * p.size.z;
                const Vector3 c{p.x + x * std::cos(t) + z * std::sin(t), 0, p.z - x * std::sin(t) + z * std::cos(t)};
                const bool inside = c.x > bp::model_min.x && c.x < bp::model_max.x && c.z > bp::model_min.z && c.z < bp::model_max.z;
                const float from_plate = std::hypot(c.x, c.z - bp::plate.z), foul = std::abs(c.x) - (c.z - bp::plate.z);
                if (!inside || (from_plate < bp::fence_radius + .3F && foul < 12)) {
                    std::fprintf(stderr, "%s: a corner at %.1f, %.1f\n", a.id.c_str(), c.x, c.z);
                    assert(false);
                }
            }
        }
    assert(placed == static_cast<int>(roka::park_pieces().size()));

    // Nothing stands where the game puts people: the fielders, coaches, benches, every seat.
    const auto open = [&](const char* what, Vector3 at) {
        for (const auto& p : roka::park_pieces()) {
            const auto local = park.to_local(at);
            const float t = p.yaw * DEG2RAD, dx = local.x - p.x, dz = local.z - p.z;
            const float x = dx * std::cos(t) - dz * std::sin(t), z = dx * std::sin(t) + dz * std::cos(t);
            if (std::abs(x) < p.size.x * .5F + .3F && std::abs(z) < p.size.z * .5F + .3F) { std::fprintf(stderr, "%s stands in %s\n", what, p.model.data()); assert(false); }
        }
    };
    for (const auto& f : bp::fielders) open("a fielder", park.to_world(f));
    for (const auto& c : {bp::first_coach, bp::third_coach, bp::home_on_deck, bp::away_on_deck, bp::umpire}) open("a coach", park.to_world(c));
    for (const bool home : {true, false}) {
        for (int k = 0; k < 9; ++k) open("the bench", park.bench(home, k));
        for (int row = 0; row < bp::rows; ++row) for (int place = 0; place < bp::seats_per_row; ++place) open("a seat", park.seat(home, row, place));
    }

    // In from the road, through the front and round the grandstand to the terraces; up every step.
    const auto at = [&](float x, float z, float up = 0) { return park.to_world({x, up, z}); };
    walk(region, "the way in", {at(0, -74), at(0, -57.6F)});
    walk(region, "the locker room's door", {at(-37, -74), at(-37, -64)});
    for (const bool home : {true, false}) {
        const float s = home ? -1.0F : 1.0F;
        const auto on = [&](float t, float d, float up) { return park.to_world(bp::along(home, t, d, up)); };
        walk(region, home ? "the home terrace" : "the visitors' terrace",
            {at(s * 28.6F, -70), at(s * 28.6F, -46), on(30.5F, 14, 0), on(30.8F, 9.9F, 0), on(roka::terrace_t - 4.25F, 10.2F, 0),
             on(roka::terrace_t - 4.25F, roka::terrace_d - 2.65F + 6.4F * roka::terrace_depth, 7 * roka::terrace_rise)});
    }
    // The crowd stands on the steps, each in his own place, facing the diamond.
    for (const bool home : {true, false}) {
        std::set<std::pair<int, int>> taken;
        for (int k = 0; k < 70; ++k) {
            const auto who = roka::terrace_place(park, home, k);
            const float floor = WorldCollision::ground_height({who.at.x, who.at.y + .2F, who.at.z}, who.at.y + .2F, region);
            if (std::abs(floor - who.at.y) > .06F) { std::fprintf(stderr, "terrace place %d: the step is %.2f off\n", k, floor - who.at.y); assert(false); }
            assert(taken.insert({static_cast<int>(std::lround(who.at.x * 5)), static_cast<int>(std::lround(who.at.z * 5))}).second);
            const Vector3 look{std::sin(who.yaw * DEG2RAD), 0, std::cos(who.yaw * DEG2RAD)}, way = Vector3Subtract(park.to_world(bp::mound), who.at);
            assert(Vector3DotProduct(look, Vector3Normalize({way.x, 0, way.z})) > .6F);
        }
    }

    // The team buses still come and go: the bays, and the way to them from the road.
    const auto stands = [&](float x, float z, float turn) {
        for (const auto& piece : roka::park_pieces()) {
            const float dx = std::abs(piece.x - x), dz = std::abs(piece.z - z);
            const bool along_x = std::abs(turn) > 45;
            if (dx < (piece.size.x + (along_x ? 12.0F : 3.0F)) * .5F && dz < (piece.size.z + (along_x ? 3.0F : 12.0F)) * .5F) {
                std::fprintf(stderr, "a bus at %.1f, %.1f is in %s\n", x, z, piece.model.data());
                return false;
            }
        }
        return true;
    };
    assert(stands(bp::home_bus.x, bp::home_bus.z, 0) && stands(bp::away_bus.x, bp::away_bus.z, 0));
    for (float z = -76; z < -68; ++z) assert(stands(0, z, 0));

    // The words.
    const auto island = game::life::build_island(region, nullptr);
    const auto signage = game::culture::build_signage(region, island);
    for (const std::string line : {"BASBALEJO DE ROKA", "ROKA", "GASTOJ", "ŜTALEJO", "MAŜINFABRIKO", "MAGAZENO", "PICOLANDO"})
        assert(std::count_if(signage.signs.begin(), signage.signs.end(), [&](const auto& s) { return s.place.starts_with("roka_park_") && s.front[0].text == line; }) == 1);
    for (const auto& s : signage.signs) {
        if (!s.place.starts_with("roka_park_")) continue;
        // Every board but the name faces the field.
        const Vector3 look{std::sin(s.yaw * DEG2RAD), 0, std::cos(s.yaw * DEG2RAD)}, way = Vector3Subtract(park.to_world({0, 0, -10}), s.position);
        assert((Vector3DotProduct(look, way) > 0) == (s.place != "roka_park_name"));
    }

    // The lights: all eight floods on the field in the evening, a fifth of that after ten, none by day.
    {
        using namespace game::roka;
        const auto plan = plan_night(region);
        const auto field = std::find_if(plan.buildings.begin(), plan.buildings.end(), [](const auto& b) { return b.model.ends_with("/ballpark_4.glb"); });
        assert(field != plan.buildings.end());
        const int index = static_cast<int>(field - plan.buildings.begin());
        std::array<int, lamps_each> chosen{};
        const auto evening = sky::sky_at(20.5F), late = sky::sky_at(23), noon = sky::sky_at(12);
        const auto eye = park.to_world({0, 4, -52});
        assert(choose_lamps(plan, index, eye, evening, 0, chosen) == lamps_each);
        for (const int k : chosen) {
            const auto& l = plan.lamps[static_cast<std::size_t>(k)];
            assert(l.range > 100 && l.cone > 0 && l.aim.y < 0);
            const auto head = park.to_local(l.at);
            assert(std::any_of(std::begin(roka::park_masts), std::end(roka::park_masts), [&](Vector3 m) { return std::hypot(m.x - head.x, m.z - head.z) < .5F && std::abs(m.y - head.y) < 1; }));
            assert(std::abs(burning(l, evening, 0) - floodlights(evening)) < .001F);
        }
        assert(choose_lamps(plan, index, eye, noon, 0, chosen) == 0);
        assert(floodlights(evening) > .95F && floodlights(late) > .1F && floodlights(late) < .3F && floodlights(noon) == 0);
        assert(near_plane(park.origin.x + 60, park.origin.z + 50, false, .05) == .30 && near_plane(park.origin.x, park.origin.z + 260, false, .05) == .05);
        // Steam: nothing before a run or long after, and up and out of the way between.
        for (int k = 0; k < steam_puffs; ++k) {
            assert(steam({0, 24, 0}, k, -1).radius == 0 && steam({0, 24, 0}, k, steam_time).radius == 0);
            for (float t = 0; t < steam_time; t += .25F) {
                const auto p = steam({0, 24, 0}, k, t);
                assert(p.at.y >= 24 && p.at.y < 51 && p.alpha >= 0 && p.alpha <= .85F && p.radius < 8);
            }
        }
    }
    std::fprintf(stderr, "Roka's ballpark: %d pieces, %zu signs in all\n", placed, signage.signs.size());
}
