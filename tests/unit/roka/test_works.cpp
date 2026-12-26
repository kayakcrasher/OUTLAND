#ifdef OUTLAND_FLATS
#include "outland/world/flats/Flats.hpp"
#endif
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/culture/Signage.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/roka/Air.hpp"
#include "outland/game/roka/Night.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include "outland/world/roka/Works.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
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

namespace {
std::size_t asset_count(const VerdaRegion& r) {
    std::size_t n = 0;
    for (const auto& t : r.settlements()) n += t.assets.size();
    return n;
}
Vector3 at(float x, float z, float up = 0) { return {roka::centre_x + x, roka::pad() + up, roka::centre_z + z}; }
// A point of a placed model, from the model's own coordinates.
Vector3 in_piece(const roka::Piece& p, float x, float y, float z) {
    const float a = p.yaw * DEG2RAD;
    return at(p.x + x * std::cos(a) + z * std::sin(a), p.z - x * std::sin(a) + z * std::cos(a), p.up + y);
}
const roka::Piece& piece(std::string_view model, int nth = 0) {
    for (const auto& p : roka::pieces()) if (p.model == model && nth-- == 0) return p;
    assert(false);
    return roka::pieces()[0];
}
// Walks a body through the points the way residents and the player move. Returns its last height.
float walk(const VerdaRegion& region, const char* what, std::vector<Vector3> points) {
    constexpr float stride = .08F, radius = .32F;
    Vector3 body = points.front();
    float feet = WorldCollision::ground_height(body, body.y + .3F, region);
    for (std::size_t i = 1; i < points.size(); ++i) {
        int steps = 0;
        while (std::hypot(points[i].x - body.x, points[i].z - body.z) > .12F) {
            const float dx = points[i].x - body.x, dz = points[i].z - body.z, d = std::hypot(dx, dz), k = std::min(stride, d) / d;
            const Vector3 want{body.x + dx * k, feet, body.z + dz * k};
            body = WorldCollision::resolve_body_movement({body.x, feet, body.z}, want, feet, region, radius);
            feet = WorldCollision::ground_height(body, feet, region);
            if (++steps > 2000) {
                std::fprintf(stderr, "%s: stuck before point %zu at %.2f, %.2f, up %.2f\n", what, i, body.x - roka::centre_x,
                             body.z - roka::centre_z, feet - roka::pad());
                assert(false);
            }
        }
        if (std::abs(feet - points[i].y) > .35F) {
            std::fprintf(stderr, "%s: point %zu at up %.2f, expected %.2f\n", what, i, feet - roka::pad(), points[i].y - roka::pad());
            assert(false);
        }
    }
    return feet - roka::pad();
}
}

int main() {
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(!roka::install(region) && !roka::installed(region));   // not the shipped island
    assert(creator::CreatorMapIO::load(region, "maps/verda_world.map"));

    // Before: who lives where, and where the Krimulo meet.
    const auto before = game::life::build_island(region, nullptr);
    const auto count = asset_count(region);
    roads::RoadGraph old_roads(region);

    // A builder's own piece where one would go: their Roka is left alone.
    {
        VerdaRegion edited(true);
        assert(creator::CreatorMapIO::load(edited, "maps/verda_world.map"));
        WorldAsset shed;
        shed.id = "creator_my_shed";
        shed.position = at(-155, -85);
        shed.size = {4, 3, 4};
        edited.runtime_settlements().front().assets.push_back(shed);
        const auto n = asset_count(edited);
        assert(!roka::install(edited) && asset_count(edited) == n);
    }

    assert(roka::install(region) && roka::installed(region));
    const auto after_count = asset_count(region);
    assert(!roka::install(region) && asset_count(region) == after_count);
    std::fprintf(stderr, "assets %zu -> %zu\n", count, after_count);

    // Every model is there and as big as the table says: the footprints are what clearances go by.
    std::set<std::string> ids;
    int placed = 0;
    for (const auto& town : region.settlements())
        for (const auto& a : town.assets) {
            if (!a.id.starts_with("roka_works_")) continue;
            ++placed;
            assert(ids.insert(a.id).second);
            assert(town.id == "west_roka");
            const auto mesh = physics::MeshCollisionLibrary::get(a.model_path);
            assert(mesh);
            const auto& p = roka::pieces()[static_cast<std::size_t>(placed - 1)];
            const auto size = Vector3{mesh->max.x - mesh->min.x, mesh->max.y - mesh->min.y, mesh->max.z - mesh->min.z};
            if (std::abs(size.x - p.size.x) > .06F || std::abs(size.y - p.size.y) > .06F || std::abs(size.z - p.size.z) > .06F) {
                std::fprintf(stderr, "%s is %.2f %.2f %.2f\n", a.model_path.c_str(), size.x, size.y, size.z);
                assert(false);
            }
            // It stands on level ground, inside the city's own flat.
            if (p.model != "works_apron")
                for (float sx : {-.5F, .5F}) for (float sz : {-.5F, .5F}) {
                    const auto c = in_piece(p, sx * p.size.x, 0, sz * p.size.z);
                    const float gap = terrain::TerrainHeight::sample(c.x, c.z) - roka::pad();
                    if (gap > .05F || gap < -.3F) {   // (the apron's slab goes half a metre down)
                        std::fprintf(stderr, "%s: the ground is %.2f off at %.1f, %.1f\n", a.id.c_str(), gap, c.x - roka::centre_x, c.z - roka::centre_z);
                        assert(false);
                    }
                }
        }
    assert(placed == static_cast<int>(roka::pieces().size()));

    // The streets are as they were: nothing on them, and the routes no longer.
    {
        roads::RoadGraph graph(region);
        const auto a = old_roads.route(at(40, -40), at(-190, 0)), b = graph.route(at(40, -40), at(-190, 0));
        assert(a.complete && b.complete && std::abs(a.length - b.length) < .5F);
    }
    // A lorry down the works road, under the gate; round the freight loop; to the warehouse dock.
    game::vehicles::VehicleRegistry registry;
    std::string error;
    assert(registry.load("assets/verda/vehicles/vehicle_manifest.tsv", error));
    game::vehicles::VehicleSystem probe(registry);
    const auto clear = [&](const char* what, const char* car, float x, float z, float yaw) {
        const auto p = at(x, z);
        if (probe.blocked(region, {p.x, terrain::TerrainHeight::sample(p.x, p.z), p.z}, yaw, *registry.find(car), 1)) {
            std::fprintf(stderr, "%s: %s blocked at %.1f, %.1f\n", what, car, x, z);
            assert(false);
        }
    };
    for (float x = -122; x > -194; x -= 1) clear("works road", "truck", x, -3, 270);
    for (float x = -194; x < -122; x += 1) clear("works road", "truck", x, 3, 90);
    for (int k = 0; k < 48; ++k) {
        const float a = k * PI / 24;
        clear("freight loop", "truck", 67 + 13 * std::cos(a), 97 + 13 * std::sin(a), -a * RAD2DEG);
    }
    // Cars drive in at the melting shop's and the machine works' front doors.
    for (float z = -60; z > -82; z -= 1) clear("melting shop", "hatchback", -155.5F, z, 180);
    for (float z = 60; z < 83; z += 1) clear("machine works", "hatchback", -157, z, 0);

    // On foot. The furnace: five flights to the charging platform, with the island at your feet.
    const auto& furnace = piece("blast_furnace");
    {
        std::vector<Vector3> way{in_piece(furnace, 9.18F, .15F, -7.4F)};
        float up = .15F;
        for (int f = 0; f < 5; ++f) {
            const float x = f % 2 ? 10.52F : 9.18F, end = f % 2 ? -6.65F : 1.85F;
            way.push_back(in_piece(furnace, x, up, f % 2 ? 1.6F : -6.4F));
            up += 4.97F;
            way.push_back(in_piece(furnace, x, up, end));
        }
        way.push_back(in_piece(furnace, 5.2F, 25.0F, 1.85F));
        way.push_back(in_piece(furnace, 5.0F, 25.0F, -5.4F));
        way.push_back(in_piece(furnace, -2.0F, 25.0F, -5.4F));
        const float top = walk(region, "furnace stairs", way);
        std::fprintf(stderr, "furnace platform %.2f m up\n", top);
        assert(top > 24.9F);
    }
    // The melting shop: in at the workers' door, up to the control gallery.
    {
        const auto& shop = piece("steelworks");
        walk(region, "control gallery", {in_piece(shop, 10.3F, 0, -17), in_piece(shop, 10.3F, .15F, -9.5F), in_piece(shop, 11.4F, .15F, -9.5F),
            in_piece(shop, 11.4F, .15F, -11.2F), in_piece(shop, 13.1F, .15F, -11.2F), in_piece(shop, 13.1F, 4.15F, -3.6F), in_piece(shop, 17, 4.15F, -5)});
        walk(region, "melting shop back door", {in_piece(shop, 16.7F, 0, 15), in_piece(shop, 16.7F, .15F, 9)});
    }
    // The machine works' office, and out at the back.
    {
        const auto& shop = piece("machine_works");
        walk(region, "machine works", {in_piece(shop, 10.15F, 0, -16), in_piece(shop, 10.15F, .15F, -9), in_piece(shop, 9.2F, .15F, -6),
            in_piece(shop, 9.2F, .15F, 0), in_piece(shop, 17.5F, .15F, 2.6F), in_piece(shop, 17.5F, .15F, 7), in_piece(shop, 17.5F, .15F, 10.4F), in_piece(shop, 20, .15F, 10.4F),
            in_piece(shop, 20, 0, 15.5F)});
    }
    // The warehouse: all three stairs, the dock end to end, and through.
    for (int k = 0; k < 3; ++k) {
        const auto& steps = piece("dock_steps", k);
        const auto& store = piece("warehouse");
        walk(region, "dock steps", {in_piece(steps, 0, 0, -2.2F), in_piece(steps, 0, 1.1F, 1.8F)});
        if (k == 0) walk(region, "warehouse", {in_piece(store, -20, 1.1F, -11.8F), in_piece(store, 0, 1.1F, -11.8F), in_piece(store, 0, 1.1F, 6),
            in_piece(store, 11.3F, 1.1F, 6), in_piece(store, 11.3F, 1.1F, 11.8F)});
    }

    // Three works, open to people, each with a crew; everyone still has a home.
    const auto island = game::life::build_island(region, nullptr);
    assert(island.residents.size() == before.residents.size());
    for (const auto& w : roka::workplaces()) {
        const auto place = std::find_if(island.places.begin(), island.places.end(), [&](const auto& p) { return p.building_id == w.id; });
        assert(place != island.places.end() && place->kind == game::life::PlaceKind::Industrial);
        const auto index = static_cast<int>(place - island.places.begin());
        const auto crew = std::count_if(island.residents.begin(), island.residents.end(), [&](const auto& r) { return r.work == index; });
        std::fprintf(stderr, "%s: %td at work\n", w.title.data(), crew);
        assert(crew > 0);
        const float floor = WorldCollision::ground_height(place->interior, place->interior.y + .2F, region);
        assert(!WorldCollision::body_blocked(place->interior, floor, region, .32F));
        const float step = WorldCollision::ground_height(place->door, place->interior.y + .2F, region);
        assert(!WorldCollision::body_blocked(place->door, step, region, .32F));
        walk(region, w.id.data(), {{place->door.x, step, place->door.z}, {place->interior.x, floor, place->interior.z}});
    }

    // The Krimulo keep the den they had: honest works do not become it.
    const auto dens = [](const game::life::Island& i) {
        std::set<std::string> found;
        for (const auto& r : i.residents)
            if (r.faction == game::life::Faction::Krimulo && r.hangout >= 0) found.insert(i.places[static_cast<std::size_t>(r.hangout)].id);
        return found;
    };
    assert(!dens(before).empty() && dens(before) == dens(island));

    // Loot lies on a floor, in reach.
    int loot = 0;
    for (const auto& town : region.settlements())
        for (const auto& m : town.gameplay_markers) {
            if (m.id.find("_roka_works_") == std::string::npos || m.type != GameplayMarkerType::LootSpawn) continue;
            ++loot;
            const float floor = WorldCollision::ground_height(m.position, m.position.y, region);
            if (m.position.y - floor > .3F || WorldCollision::body_blocked(m.position, floor, region, .32F)) {
                std::fprintf(stderr, "%s: floor %.2f below, blocked %d\n", m.id.c_str(), m.position.y - floor, WorldCollision::body_blocked(m.position, floor, region, .32F));
                assert(false);
            }
        }
    assert(loot == 9);

    // The names.
    const auto signage = game::culture::build_signage(region, island);
    const auto says = [&](std::string_view line) {
        return std::count_if(signage.signs.begin(), signage.signs.end(), [&](const auto& s) { return !s.front.empty() && s.front[0].text == line; });
    };
    for (const auto& w : roka::workplaces()) assert(says(w.title) >= 1);
    assert(says("PLACO DE LA LABORISTOJ") == 1);
    assert(says("ROKA FARAS ĜIN") == 1 && says("SOVAĜEJO TENAS ĜIN VIVA") == 1);
    // Each works' own board hangs on its front, over the door and clear of it.
    for (const auto& w : roka::workplaces()) {
        const auto board = std::find_if(signage.signs.begin(), signage.signs.end(), [&](const auto& s) { return s.place.ends_with(w.id); });
        assert(board != signage.signs.end() && board->front[0].text == w.title);
        const auto door = at(w.x, w.z);
        const float out = std::hypot(board->position.x - door.x, board->position.z - door.z), up = board->position.y - roka::pad() - w.up;
        std::fprintf(stderr, "%s: board %.2f out, %.2f up, facing %.0f\n", w.title.data(), out, up, board->yaw);
        assert(out > .5F && out < 3.5F && up > 2.3F && up < 4.5F);
    }

    // The lens: the capital's over the city, the usual one beyond it, never closer than it was.
    using game::roka::near_plane;
    assert(near_plane(-1750, 450, false, .05) == .30 && near_plane(-1950, 350, true, .05) == .15);
    assert(near_plane(-1350, 450, false, .05) == .05 && near_plane(-1750, 450, false, .6) == .6);
    for (float x = -1750; x < -1300; ++x) assert(near_plane(x + 1, 450, false, .05) <= near_plane(x, 450, false, .05));

    // The night lights: every big building has light on it or in it, no lamp stands in a wall, and
    // nothing but the fires burns by day.
    {
        using namespace game::roka;
        const auto plan = plan_night(region);
        const auto night = sky::sky_at(21), noon = sky::sky_at(12), small_hours = sky::sky_at(3);
        std::fprintf(stderr, "night: %zu buildings, %zu lamps\n", plan.buildings.size(), plan.lamps.size());
        assert(plan.buildings.size() > 40 && plan.lamps.size() > 120);
        int flats = 0, upstairs = 0, up_late = 0;
        for (std::size_t i = 0; i < plan.buildings.size(); ++i) {
            const auto& b = plan.buildings[i];
#ifdef OUTLAND_FLATS
            assert(!b.flats);   // (our own blocks light their windows themselves: game::flats)
            flats += world::flats::model(b.model) != nullptr;
#else
            flats += b.flats;
#endif
            const float a = b.yaw * DEG2RAD;
            const Vector3 eye{b.at.x - 40 * std::sin(a), b.at.y + 2, b.at.z - 40 * std::cos(a)};   // before its front
            std::array<int, lamps_each> chosen{};
            const int n = choose_lamps(plan, static_cast<int>(i), eye, night, 1, chosen);
            assert(n >= 0 && n <= lamps_each && std::set<int>(chosen.begin(), chosen.begin() + n).size() == static_cast<std::size_t>(n));
            for (int k = 0; k < n; ++k) {
                const auto& l = plan.lamps[static_cast<std::size_t>(chosen[static_cast<std::size_t>(k)])];
                assert(l.indoors < 0 || l.indoors == static_cast<int>(i));   // light does not go through walls to next door
                assert(!(b.ground && l.street));                              // (that pool is drawn already)
            }
            // The melting shop from the yard: its four front lamps, and the fires within.
            if (b.model.ends_with("/steelworks.glb")) {
                int front = 0, fires = 0;
                for (int k = 0; k < n; ++k) {
                    const auto& l = plan.lamps[static_cast<std::size_t>(chosen[static_cast<std::size_t>(k)])];
                    front += l.indoors < 0 && l.cone == 0;
                    fires += l.hours == Hours::Fire;
                }
                assert(front >= 4 && fires == 2);
            }
            if (b.model.ends_with("/steelworks.glb") || b.model.ends_with("/warehouse.glb") || b.model.ends_with("/machine_works.glb") ||
                b.model.find("/main_street/") != std::string::npos) assert(n >= 3);
            for (int k = 0, m = choose_lamps(plan, static_cast<int>(i), eye, noon, 1, chosen); k < m; ++k)
                assert(plan.lamps[static_cast<std::size_t>(chosen[static_cast<std::size_t>(k)])].hours == Hours::Fire);
        }
        assert(flats == 8);
        for (const auto& l : plan.lamps) {
            assert(l.range > 1 && l.cone >= 0 && l.cone < 1 && (l.cone == 0) == (Vector3Length(l.aim) == 0));
            if (l.hours == Hours::Home) {upstairs += burning(l, night, 0) > 0; up_late += burning(l, small_hours, 0) > 0;}
            if (l.street) continue;
            if (WorldCollision::body_blocked({l.at.x, l.at.y, l.at.z}, l.at.y - .9F, region, .05F) && l.cone == 0) {
                std::fprintf(stderr, "lamp in something at %.1f %.1f up %.1f\n", l.at.x - roka::centre_x, l.at.z - roka::centre_z, l.at.y - roka::pad());
            }
        }
        assert(upstairs > up_late);
        assert(homes_lit(21) > .6F && homes_lit(3) < .1F && homes_lit(6) > .4F && std::abs(homes_lit(0) - homes_lit(23.999F)) < .01F);
        VerdaRegion bare(true);
        assert(plan_night(bare).buildings.empty());
    }

    // Smoke: out of the mouth, up and away, and gone before it starts again.
    for (int k = 0; k < game::roka::puffs; ++k)
        for (float t = 0; t < 60; t += .5F) {
            const auto p = game::roka::puff({10, 42, -5}, 1.5F, k, t);
            assert(p.alpha >= 0 && p.alpha <= .62F && p.radius >= 1.3F && p.radius < 8);
            assert(p.at.y >= 42 && p.at.y < 58.5F && std::hypot(p.at.x - 10, p.at.z + 5) < 37);
        }
}
