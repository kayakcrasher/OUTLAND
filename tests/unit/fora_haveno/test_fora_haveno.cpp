// Fora Haveno, the far harbour: level ground and deep water, a dirt road the only way in, streets
// with nothing standing in them, every door reached on foot, and a lighthouse to climb.
#include "outland/characters/NpcSystem.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/culture/Signage.hpp"
#include "outland/game/economy/Economy.hpp"
#include "outland/game/fora_haveno/Families.hpp"
#include "outland/game/interiors/Furnishing.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/mafia/Mafio.hpp"
#include "outland/game/vehicles/VehicleSystem.hpp"
#include "outland/world/fora_haveno/ForaHaveno.hpp"
#include "outland/world/fora_haveno/Light.hpp"
#include "outland/world/fora_haveno/Town.hpp"
#include "outland/world/highlands/Highlands.hpp"
#include "outland/world/highlands/Tracks.hpp"
#include "outland/world/pavements/Pavements.hpp"
#include "outland/world/navigation/NavGrid.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/roads/RoadGraph.hpp"
#include "outland/world/street_furniture/Furniture.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <map>
#include <set>

using namespace outland::world;
namespace fora = fora_haveno;
namespace high = highlands;
using physics::WorldCollision;

namespace {
int failures = 0;
void check(bool ok, const char* what, float a = 0, float b = 0) {
    if (ok) return;
    std::printf("FAILED: %s (%.2f, %.2f)\n", what, a, b);
    ++failures;
}
float land(Vector3 p) { return terrain::TerrainHeight::sample(p.x, p.z); }
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

// Walks in a straight line as the player does, feet following the ground; how far short it stops.
float walk(const VerdaRegion& region, Vector3& p, Vector3 to, float radius = .45F) {
    for (int k = 0; k < 6000 && flat(p, to) > .06F; ++k) {
        const float dx = to.x - p.x, dz = to.z - p.z, l = std::hypot(dx, dz);
        const Vector3 next = WorldCollision::resolve_body_movement(p, {p.x + .05F * dx / l, p.y, p.z + .05F * dz / l}, p.y, region, radius);
        if (flat(next, p) < .004F) break;
        p = next;
        p.y = WorldCollision::ground_height(p, p.y, region);
    }
    return flat(p, to);
}
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    physics::MeshCollisionLibrary::add_root(".");
    VerdaRegion region(true);
    assert(outland::creator::CreatorMapIO::load(region, "maps/verda_world.map"));

    // The map has nothing where the town goes, and the land is untouched away from it.
    for (const auto& town : region.settlements()) {
        for (const auto& a : town.assets) check(!fora::close(a.position.x, a.position.z), "map asset on the town's land", a.position.x, a.position.z);
        for (const auto& r : town.roads) check(!fora::near(r.start.x, r.start.z, 40) && !fora::near(r.end.x, r.end.z, 40), "map road", r.start.x, r.start.z);
    }
    for (const float y : {-20.0F, 40.0F}) check(fora::shaped(-2300, -2300, y) == y && fora::shaped(-2640, -2250, y) == y, "land changed away from the town");

    // The ground: the quay street 3 m over the sea, the upper town level, nothing steep between.
    for (const float x : fora::cross_streets) {
        float last = land(fora::at(x, fora::quay_street));
        for (float z = fora::quay_street; z <= fora::back_street; z += 1) {
            const float h = land(fora::at(x, z));
            check(std::abs(h - last) < .1F, "a street's slope", x, z);
            last = h;
        }
    }
    for (float x = -98; x <= 98; x += 7) {
        check(std::abs(land(fora::at(x, fora::quay_street)) - fora::low) < .05F, "quay street level", x);
        check(std::abs(land(fora::at(x, fora::middle_street)) - fora::high) < .05F && std::abs(land(fora::at(x, fora::back_street)) - fora::high) < .05F, "upper town level", x);
        for (float z = -100; z <= -3; z += 6) check(land(fora::at(x, z)) < layout::sea_level - 5, "the harbour's depth", x, z);
    }

    // Its road: dirt, no steeper than the others', and it ends on the back street.
    const auto& road = high::tracks().back();
    check(std::string_view(road.name) == "Haveno vojo" && high::tracks().size() == 7, "Haveno vojo");
    check(flat(road.points.back(), fora::at(fora::cross_streets[1], fora::back_street)) < .5F && std::abs(road.points.back().y - fora::high) < .2F, "the road's end");

    const auto wilds = high::install(region);
    const auto report = fora::install(region);
    std::printf("%d models, %d homes, %d shops, %d lamps, %d boats, %d trees, %d rocks, %d cars, %d missing; %d in the highlands\n", report.models, report.homes,
                report.shops, report.lamps, report.boats, report.trees, report.rocks, report.cars, report.missing, wilds.trees);
    check(report.missing == 0 && report.models > 90 && report.homes >= 24 && report.shops >= 7 && report.lamps > 25 && report.boats == 6, "what was built");
    const auto towns = region.settlements().size();
    check(fora::install(region).models == 0 && region.settlements().size() == towns, "a second install");
    const auto& town = region.settlements().back();
    check(town.id == "fora_haveno" && town.name == "Fora Haveno", "its name");
    pavements::install(region);
    street_furniture::install(region);

    std::set<std::string> ids;
    for (const auto& s : region.settlements()) for (const auto& a : s.assets) check(ids.insert(a.id).second, a.id.c_str());

    // Only OUTLAND's own models.
    for (const auto& a : town.assets) {
        if (a.model_path.empty()) {check(a.type == AssetType::Tree, "a piece with no model"); continue;}
        bool own = false;
        for (const char* folder : {"assets/fora-haveno/", "assets/verda/city/", "assets/street-furniture/", "assets/sidewalks/"}) own |= a.model_path.starts_with(folder);
        check(own, a.model_path.c_str());
    }

    // Dirt is the only way in: every road that is not the town's own street and comes near is dirt.
    int streets = 0, tracks = 0;
    for (const auto& r : town.roads) {++streets; check(r.type == RoadType::Asphalt && fora::near(r.start.x, r.start.z, 0) && fora::near(r.end.x, r.end.z, 0), "a street outside the town");}
    for (const auto& s : region.settlements()) if (&s != &town) for (const auto& r : s.roads) {
        if (!fora::near(r.start.x, r.start.z, 300) && !fora::near(r.end.x, r.end.z, 300)) continue;
        ++tracks;
        check(r.type == RoadType::Dirt, "a paved road to the town", r.start.x, r.start.z);
    }
    check(streets == 7 && tracks > 5, "roads", static_cast<float>(streets), static_cast<float>(tracks));
    const roads::RoadGraph graph(region);
    for (const Vector3 from : {Vector3{0, 0, 0}, Vector3{-900, 0, -1885}}) for (const float x : {-90.0F, 90.0F}) {
        const auto route = graph.route(from, fora::at(x, fora::quay_street));
        bool by_road = false;
        for (const auto& p : route.points) by_road |= flat(p, road.points[road.points.size() / 2]) < 20;
        std::printf("%.1f km by road\n", route.length / 1000);
        check(route.complete && by_road, "the way there", route.length);
    }

    // Nothing stands in a street, or in the road: a car drives down either lane of each.
    for (const auto& r : town.roads) {
        const float length = flat(r.start, r.end);
        const Vector3 way{(r.end.x - r.start.x) / length, 0, (r.end.z - r.start.z) / length};
        for (float s = 0; s <= length; s += 1) for (const float side : {-1.9F, 1.9F}) {
            const Vector3 p{r.start.x + way.x * s - way.z * side, 0, r.start.z + way.z * s + way.x * side};
            const float feet = land(p);
            check(!WorldCollision::body_blocked({p.x, feet, p.z}, feet, region, 1), "something in a street", fora::local(p.x, p.z).x, fora::local(p.x, p.z).y);
            check(std::abs(WorldCollision::ground_height({p.x, feet, p.z}, feet, region) - feet) < .12F, "a step in a street", fora::local(p.x, p.z).x, fora::local(p.x, p.z).y);
        }
    }
    for (float s = 0; s < road.length(); s += 1) {
        const auto p = road.at(s);
        check(!WorldCollision::body_blocked({p.x, land(p), p.z}, land(p), region, 1.4F), "something in the road", s);
    }

    // The streets have their pavements, right up to the terraces' doorsteps.
    for (float x = 40; x <= 86; x += 2) for (const float side : {-1.0F, 1.0F}) for (const float z : {32.5F, 34.3F, 35.0F}) {
        const auto p = fora::at(side * x, z, fora::low);
        check(std::abs(WorldCollision::ground_height(p, fora::low, region) - fora::low - .15F) < .06F, "no pavement before the terraces", side * x, z);
    }
    for (float x = 44; x <= 82; x += 2) for (const float side : {-1.0F, 1.0F}) for (const float z : {fora::middle_street + 4.7F, fora::back_street - 4.7F}) {
        const auto p = fora::at(side * x, z, fora::high);
        check(WorldCollision::ground_height(p, fora::high, region) > fora::high + .1F, "no pavement in the upper town", side * x, z);
    }

    // Buildings stand on their ground and clear of one another; trees and lamps clear of buildings.
    std::vector<const WorldAsset*> houses;
    for (const auto& a : town.assets) if (a.type == AssetType::House && a.model_path.find("lighthouse") == std::string::npos) houses.push_back(&a);
    check(houses.size() == 25, "how many buildings", static_cast<float>(houses.size()));
    const auto inside = [](const WorldAsset& a, Vector3 p, float margin) {
        const float r = a.rotation_y * DEG2RAD, dx = p.x - a.position.x, dz = p.z - a.position.z;
        return std::abs(dx * std::cos(r) - dz * std::sin(r)) < a.size.x * .5F + margin && std::abs(dx * std::sin(r) + dz * std::cos(r)) < a.size.z * .5F + margin;
    };
    for (const auto* a : houses) {
        for (const auto* b : houses) if (a != b) {
            const float r = b->rotation_y * DEG2RAD;
            for (float x = -.5F; x <= .5F; x += .125F) for (float z = -.5F; z <= .5F; z += .125F) {
                const float lx = x * b->size.x, lz = z * b->size.z;
                check(!inside(*a, {b->position.x + lx * std::cos(r) + lz * std::sin(r), 0, b->position.z - lx * std::sin(r) + lz * std::cos(r)}, -.05F), b->id.c_str());
            }
        }
        for (const auto& t : town.assets) if (t.type == AssetType::Tree) check(!inside(*a, t.position, .8F), t.id.c_str());
        const float ground = WorldCollision::ground_height({a->position.x, a->position.y + 3, a->position.z}, a->position.y + .3F, region);
        check(ground > a->position.y - .3F, a->id.c_str(), ground, a->position.y);
    }

    // Boats float; the shore stones and trees are on the land.
    for (const auto& a : town.assets) {
        if (a.model_path.find("trawler") != std::string::npos || a.model_path.find("rowing") != std::string::npos || a.model_path.find("towboat") != std::string::npos) check(land(a.position) < layout::sea_level - 3, "a boat aground", a.position.x, a.position.z);
        if (a.type == AssetType::Tree) check(std::abs(a.position.y - land(a.position)) < .1F, "a tree off the ground");
    }

    // Every door is reached on foot from the street in front of it, and there is a floor behind it.
    const auto floor_at = [&](Vector3 p) { p.y = WorldCollision::ground_height(p, p.y + .6F, region); return p; };
    for (const auto& m : town.gameplay_markers) {
        if (m.type == GameplayMarkerType::VehicleSpawn) {
            const float feet = WorldCollision::ground_height(m.position, m.position.y + .5F, region);
            check(std::abs(feet - m.position.y) < .3F && !WorldCollision::body_blocked({m.position.x, feet, m.position.z}, feet, region, 1.1F), m.id.c_str(), feet, m.position.y);
        }
        if (m.type != GameplayMarkerType::BuildingPurpose || m.purpose == BuildingPurpose::Dock) continue;
        // (The chapel's door has one leaf open, on the right going in; the fish market's aisle is
        // open at the ends, not between its stalls.)
        const float r = m.rotation_y * DEG2RAD;
        const bool church = m.purpose == BuildingPurpose::Church, market = m.purpose == BuildingPurpose::Shop && fora::local(m.position.x, m.position.z).y < fora::quay_deep;
        const auto from = [&](float right, float out) { return Vector3{m.position.x - std::sin(r) * out + std::cos(r) * right, m.position.y + .4F, m.position.z - std::cos(r) * out - std::sin(r) * right}; };
        Vector3 p = floor_at(market ? from(-15, 0) : from(church ? .5F : 0, church ? 8.0F : 7.0F));
        if (church) walk(region, p, from(.5F, 0));
        const float left = walk(region, p, m.position);
        const auto q = fora::local(m.position.x, m.position.z);
        if (left > .3F || std::abs(p.y - m.position.y) > .5F) std::printf("%s at %.1f %.1f: %.2f m short, floor %.2f off\n", m.id.c_str(), q.x, q.y, left, p.y - m.position.y);
        check(left <= .3F && std::abs(p.y - m.position.y) <= .5F, m.id.c_str());
    }

    // From the quay street up the steps to the church; and out along the mole and up the lighthouse.
    {
        Vector3 p = fora::at(-3, 30, fora::low);
        for (const Vector2 to : {Vector2{-3, 44}, {-3, 53.5F}, {0, 54.8F}}) check(walk(region, p, fora::at(to.x, to.y)) < .1F, "the way to the church", to.x, to.y);
        check(std::abs(p.y - fora::high - .15F) < .2F, "the church's terrace", p.y);
    }
    {
        Vector3 p = fora::at(-93.4F, 26, fora::low);
        const float along = std::atan2(fora::mole_elbow.y - fora::mole_head.y, fora::mole_head.x - fora::mole_elbow.x);
        const auto tower = [&](float angle, float radius) {
            const float x = std::cos(angle) * radius, z = std::sin(angle) * radius;
            return fora::at(fora::mole_head.x + x * std::cos(along) + z * std::sin(along), fora::mole_head.y - x * std::sin(along) + z * std::cos(along));
        };
        for (const Vector2 to : {Vector2{-93.4F, 6}, {-93.4F, -82}}) check(walk(region, p, fora::at(to.x, to.y)) < .1F, "along the mole", to.x, to.y);
        check(walk(region, p, tower(PI, 7)) < .1F && walk(region, p, tower(PI, 1.5F)) < .1F, "in at the lighthouse's door", fora::local(p.x, p.z).x, fora::local(p.x, p.z).y);
        for (float a = PI; a < PI + 2 * PI * 5.9F; a += .12F) {
            if (std::abs(p.y - fora::low - fora::quay_top - fora::gallery) < .1F) break;
            check(walk(region, p, tower(a, 1.5F)) < .1F, "up the lighthouse", a, p.y - fora::low);
            if (failures > 40) break;
        }
        const float top = fora::low + fora::quay_top + .02F + fora::gallery;
        check(std::abs(p.y - top) < .1F, "the watch room", p.y - fora::low, top - fora::low);
        // Round the watch room to its door, and out.
        float reached = 0;
        for (int k = 0; k < 16; ++k) {
            Vector3 q = p;
            const float a = PI + static_cast<float>(k) * PI / 8;
            for (const float r : {1.5F}) {
                // (Round the open side of the well.)
                bool ok = true;
                const auto l = [&](Vector3 w) { const auto c = tower(0, 0); return Vector2{w.x - c.x, w.z - c.z}; };
                const float from = std::atan2(l(p).y, l(p).x), goal = std::atan2(l(tower(a, r)).y, l(tower(a, r)).x);
                float turn = std::fmod(goal - from + 4 * PI, 2 * PI);
                const Vector3 c = tower(0, 0);
                for (int s = 1; s <= 12 && ok; ++s) {
                    const float b = from + turn * static_cast<float>(s) / 12;
                    ok = walk(region, q, {c.x + r * std::cos(b), 0, c.z + r * std::sin(b)}) < .1F && std::abs(q.y - top) < .1F;
                }
                if (ok) {walk(region, q, tower(a, 3.3F)); if (std::abs(q.y - top) < .1F) reached = std::max(reached, flat(q, c));}
            }
        }
        check(reached > 3.2F, "out on the gallery", reached);
        // The rail holds: nobody walks off it.
        for (int k = 0; k < 16; ++k) {
            Vector3 q = tower(static_cast<float>(k) * PI / 8, 3.35F);
            q.y = top;
            walk(region, q, tower(static_cast<float>(k) * PI / 8, 8));
            check(flat(q, tower(0, 0)) < 4 && std::abs(q.y - top) < .1F, "over the rail", static_cast<float>(k), flat(q, tower(0, 0)));
        }
    }

    // People live here, trade here, and are told where they are.
    const auto island = outland::game::life::build_island(region, nullptr);
    const auto index = static_cast<int>(region.settlements().size() - 1);
    int homes = 0, people = 0, shops = 0;
    for (const auto& p : island.places) if (fora::near(p.door.x, p.door.z, 5)) {
        check(p.settlement == index, "whose town a place is in", p.door.x, p.door.z);
        homes += p.kind == outland::game::life::PlaceKind::Home;
        shops += p.kind == outland::game::life::PlaceKind::Shop;
    }
    for (const auto& r : island.residents) people += r.home >= 0 && island.places[static_cast<std::size_t>(r.home)].settlement == index;
    std::printf("%d homes, %d shops, %d people\n", homes, shops, people);
    int least = 99, most = 0;
    for (std::size_t i = 0; i < island.places.size(); ++i) if (island.places[i].settlement == index && island.places[i].home_capacity > 0) {
        const int here = static_cast<int>(std::count_if(island.residents.begin(), island.residents.end(), [&](const auto& r) { return r.home == static_cast<int>(i); }));
        least = std::min(least, here);
        most = std::max(most, here);
        check(here >= 1 && here <= island.places[i].home_capacity, "a crowded house", static_cast<float>(here));
    }
    std::printf("%d to %d people to a home\n", least, most);
    // The two families: one name over the tackle shop, the repair shed and the towboat, with nobody
    // else at work there; another at the lighthouse, where someone has the watch all night.
    {
        using outland::game::life::Occupation;
        const auto place = [&](const char* name) {
            for (std::size_t i = 0; i < island.places.size(); ++i) if (island.places[i].building_id == name) return static_cast<int>(i);
            check(false, name);
            return -1;
        };
        const int shop = place(fora::tackle_post), flat_above = place(fora::tackle_home), shed = place(fora::shed_post), berth = place(fora::towboat_post);
        const int light = place(fora::lighthouse_post), house = place(fora::keepers_home);
        std::set<std::string> trade, keepers;
        std::map<int, int> at_work;
        int trade_people = 0, keeper_people = 0;
        for (const auto& r : island.residents) {
            const bool family = r.home == shop || r.home == flat_above, keeper = r.home == house;
            if (family) {trade.insert(r.family_name); ++trade_people; check(r.work == shop || r.work == shed || r.work == berth, "one of the family works elsewhere");}
            if (keeper) {keepers.insert(r.family_name); ++keeper_people; check(r.work == light || r.occupation == Occupation::Retired, "a keeper works elsewhere");}
            if (r.work == shop || r.work == shed || r.work == berth) {check(family, "a stranger in the family's trade"); ++at_work[r.work];}
            if (r.work == light) {check(keeper && r.occupation == Occupation::LighthouseKeeper, "a stranger at the lighthouse"); ++at_work[r.work];}
        }
        check(trade.size() == 1 && keepers.size() == 1 && *trade.begin() != *keepers.begin(), "the families' names");
        check(trade_people == 6 && keeper_people == 4 && at_work[shop] == 2 && at_work[shed] == 2 && at_work[berth] == 2 && at_work[light] == 3, "who does what", static_cast<float>(trade_people), static_cast<float>(keeper_people));
        for (int day = 0; day < 7; ++day) for (const int hour : {0, 2, 4, 6, 9, 14, 17, 20, 23}) {
            int watch = 0;
            for (const auto& r : island.residents) watch += r.work == light && outland::game::life::planned_activity(r, static_cast<outland::game::life::Weekday>(day), hour * 60 + 40) == outland::game::life::Activity::Work;
            check(watch >= 1 || (hour >= 6 && hour < 17), "nobody at the light", static_cast<float>(day), static_cast<float>(hour));
        }
        // From the house to the light on foot, and out to the back of the yard.
        Vector3 p = fora::yard(-2.2F, 8.6F, .4F);
        for (const Vector2 to : {Vector2{-2.2F, 5.5F}, {2, 1.4F}, {12, 1.4F}}) check(walk(region, p, fora::yard(to.x, to.y, 0)) < .1F, "from the keepers' door to the light", to.x, to.y);
        p = fora::yard(2.6F, 1, 0);
        for (const Vector2 to : {Vector2{2.6F, 14.2F}, {-7.5F, 14.4F}}) check(walk(region, p, fora::yard(to.x, to.y, 0)) < .1F, "round the keepers' house", to.x, to.y);
        walk(region, p, fora::yard(-7.5F, 22, 0));
        check(p.y > fora::low, "off the back of the yard", p.y);
        // The way there can be found, from the house and from the town; the sea is no way anywhere.
        outland::world::navigation::NavGrid grid(region);
        outland::world::navigation::NavPath path;
        const Vector3 watch_at = island.places[static_cast<std::size_t>(light)].door;
        check(grid.find_path(fora::yard(-2.2F, 5.5F, 0), watch_at, path) && path.complete, "a route from the keepers' house to the light");
        check(grid.find_path(fora::at(-60, 5, fora::low + fora::quay_top), watch_at, path) && path.complete, "a route from the quay to the light");
        for (const Vector3 point : path.points) check(point.y > fora::low - .6F, "a route through the water", point.x, point.z);
        check(!grid.walkable(fora::at(-40, -50, fora::berth)), "the bed of the harbour");
        // Whoever has the watch is seen on the mole, not under it, and stays there.
        outland::game::life::LifeSimulation life;
        life.build(region, nullptr);
        outland::game::vehicles::VehicleRegistry models;
        outland::game::vehicles::VehicleSystem vehicles(models);
        life.bind_vehicles(&vehicles, &region);
        outland::characters::NpcSystem npcs;
        npcs.set_path_finder([&](Vector3 from, Vector3 to, outland::world::navigation::NavPath& found) { return grid.find_path(from, to, found); });
        for (const int hour : {14, 22, 2}) {
            life.reset(npcs, outland::game::life::WorldClock::at(1, hour, 0));
            const Vector3 player = fora::yard(20, 0, 0);
            outland::characters::NpcContext context;
            context.player_position = player;
            for (int i = 0; i < 200; ++i) {life.update(.1F, player, npcs); npcs.update(.1F, context, region);}
            int seen = 0;
            for (const auto& r : life.residents()) if (r.physical && r.work == light) {
                ++seen;
                std::printf("%02d:00 a keeper at %.1f %.1f, %.2f up\n", hour, fora::local(r.body.x, r.body.z).x, fora::local(r.body.x, r.body.z).y, r.body.y - fora::low);
                check(r.body.y > fora::low - .2F, "a keeper under the mole", r.body.y);
            }
            check(seen > 0, "no keeper to be seen", static_cast<float>(hour));
        }
        std::printf("trade: %s, keepers: %s\n", trade.begin()->c_str(), keepers.begin()->c_str());
    }
    // No gang has a crew here (the other towns have theirs).
    {
        outland::game::ai::BattleRoyaleBots bots;
        outland::game::mafia::Mafio mafio;
        check(mafio.start(island.places, region, bots, 11) > 5, "the gangs elsewhere");
        for (const auto& crew : mafio.crews()) check(crew.settlement != index && !fora::near(crew.door.x, crew.door.z, 50), "a gang in the town", crew.door.x, crew.door.z);
    }
    // The water stair leads somewhere: down to the landing stage, along it to the boats, and back up;
    // from its head over the stage to the towboat, down to her foredeck, aft along her side, and back.
    {
        const auto route = [&](std::vector<Vector2> way, const char* what) {
            Vector3 p = fora::at(way[0].x, way[0].y, fora::low + fora::quay_top + .1F);
            const auto go = [&](Vector2 to) { check(walk(region, p, fora::at(to.x, to.y), .35F) < .1F, what, fora::local(p.x, p.z).x, p.y - layout::sea_level); };
            for (const Vector2 to : way) go(to);
            const float end = p.y - layout::sea_level;
            for (auto to = way.rbegin(); to != way.rend(); ++to) go(*to);
            check(p.y > fora::low, "back on the quay", p.y);
            return end;
        };
        const float stage = route({{-70.2F, 2}, {-70.2F, -1}, {-63.5F, -1}, {-59, -1.7F}, {-47.6F, -1.7F}}, "the water stair");
        check(std::abs(stage - .4F) < .05F, "the landing stage's height", stage);
        const float side = fora::towboat.y - 1.55F;
        const float aboard = route({{-70.2F, 2}, {-70.2F, -1}, {-73, -3.2F}, {-77, -3.2F}, {-77.2F, side + .3F}, {-78.4F, side}, {-83.5F, side}, {-86, -3.2F}}, "aboard the towboat");
        check(aboard > .8F && aboard < 1.6F, "on her after deck", aboard);
        outland::game::vehicles::VehicleRegistry types;
        std::string error;
        check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), "the vehicles");
        outland::game::vehicles::VehicleSystem boats(types);
        check(boats.fits(region, fora::at(fora::row_boat.x, fora::row_boat.y, layout::sea_level), fora::yaw + 90, "boat_rowing"), "room for the rowing boat");
    }
    int hands = 0;
    for (const auto& r : island.residents) if (r.work >= 0 && island.places[static_cast<std::size_t>(r.work)].settlement == index) {++hands; check(r.settlement == index, "someone from another town works here");}
    check(hands > 10, "people at work", static_cast<float>(hands));
    check(homes == report.homes && people > 30, "people", static_cast<float>(homes), static_cast<float>(people));
    outland::game::economy::Economy economy;
    economy.build(island.places);
    int here = 0, tackle = 0, fish = 0;
    for (const auto& s : economy.shops()) {
        const bool ours = fora::near(s.door.x, s.door.z, 5);
        tackle += s.name == "Chandlery";
        here += ours && s.name == "Chandlery";
        fish += ours && s.kind == "fishmarket";
    }
    check(tackle == 2 && here == 1 && fish == 1, "each harbour's own chandlery", static_cast<float>(tackle), static_cast<float>(here));
    const auto signage = outland::game::culture::build_signage(region, island);
    // The boards over the fish markets and the tackle shops (Suda Haveno's too) say what they sell.
    int boards = 0;
    for (const auto& s : economy.shops()) for (const auto& board : signage.signs) if (board.place == s.id && !board.front.empty() && (s.kind == "fishmarket" || s.name == "Chandlery")) {
        ++boards;
        check(board.front.front().text == (s.kind == "fishmarket" ? "FIŜMERKATO" : "FIŜKAPTILOJ"), board.front.front().text.c_str());
    }
    check(boards == 6, "fish market (either side) and tackle shop boards", static_cast<float>(boards));
    std::set<std::string> markets;
    for (const auto& board : signage.signs) if (fora::near(board.position.x, board.position.z, 5) && !board.front.empty() && board.front.front().text == "FIŜMERKATO") markets.insert(board.place);
    check(markets.size() == 1, "one fish market in the town", static_cast<float>(markets.size()));
    std::set<std::string> said;
    for (const auto& board : signage.signs) if (fora::near(board.position.x, board.position.z, 8)) for (const auto& l : board.front) said.insert(l.text);
    for (const char* word : {"RIPAREJO DE BOATOJ", "TRENŜIPO", "LUMTURO", "HAVENO"}) check(said.contains(word), word);
    bool turning = false, welcome = false;
    for (const auto& s : signage.signs) for (const auto& l : s.front) if (l.text.find("FORA HAVENO") != std::string::npos) {
        turning |= s.place == "altaĵo:Haveno vojo";
        welcome |= s.place != "altaĵo:Haveno vojo";
        std::printf("sign: %s (%s) at %.0f %.0f\n", l.text.c_str(), s.place.c_str(), s.position.x, s.position.z);
    }
    check(turning && welcome, "its boards");

    // The empty house the skipper lends (game::campaign): nobody lives in it, it is a short walk up from
    // where the towboat puts people ashore, its door opens on a furnished room, and the pickup has a way out.
    {
        const auto home = outland::game::fora_haveno::lodging();
        for (const auto& p : island.places) check(flat(p.interior, home.centre) > 6, "somebody lives in the empty house");
        Vector3 p = fora::at(fora::ashore.x, fora::ashore.y, fora::low + fora::quay_top);
        for (const Vector2 to : {Vector2{-60, 8}, {-56, 26}, {-31.5F, 28}, {-31.5F, 88}, {-63, 89}, {-63, 97.5F}})
            check(walk(region, p, fora::at(to.x, to.y)) < .1F, "the way up to the empty house", to.x, to.y);
        check(outland::game::economy::inside(home, p), "in at its door", fora::local(p.x, p.z).x, fora::local(p.x, p.z).y);
        const auto pieces = outland::game::interiors::furnish_home(outland::game::economy::place_of(home), home.centre.y);
        bool bed = false;
        for (const auto& piece : pieces) {
            bed |= piece.model.ends_with("bed_double.glb");
            const auto at = fora::local(piece.at.x, piece.at.z);
            check(std::abs(at.x - fora::lodging_house.x) < 4.2F && std::abs(at.y - fora::lodging_house.y) < 3.7F, "furniture through a wall", at.x, at.y);
            check(std::abs(piece.at.y - p.y) < .1F, "furniture off the floor", piece.at.y, p.y);
        }
        check(bed && pieces.size() == 5, "a bed to sleep in");
        {   // It stands nose to the street: the way ahead of it is the way out.
            const auto from = fora::at(fora::lodging_pickup.x, fora::lodging_pickup.y);
            const auto ahead = fora::local(from.x + 5 * std::sin(fora::lodging_pickup_yaw * DEG2RAD), from.z + 5 * std::cos(fora::lodging_pickup_yaw * DEG2RAD));
            check(ahead.y < fora::lodging_pickup.y - 4.9F, "the pickup faces the garden", ahead.x, ahead.y);
        }
        for (float z = fora::lodging_pickup.y + 1.5F; z > fora::middle_street; z -= .5F) {
            const auto at = fora::at(fora::lodging_pickup.x, z);
            const float feet = WorldCollision::ground_height({at.x, fora::high + .5F, at.z}, fora::high + .5F, region);
            check(!WorldCollision::body_blocked({at.x, feet, at.z}, feet, region, 1.05F), "something in the pickup's way", fora::lodging_pickup.x, z);
        }
        outland::game::vehicles::VehicleRegistry types;
        std::string error;
        check(types.load("assets/verda/vehicles/vehicle_manifest.tsv", error), "the vehicles");
        outland::game::vehicles::VehicleSystem cars(types);
        check(cars.fits(region, home.parking, fora::lodging_pickup_yaw, "truck"), "no room for the pickup beside the house");
        // Whatever is parked between the houses drives straight out to the middle of its street: no lamp in its way.
        struct Parked { const char* type; float x, z, street; };
        for (const Parked& c : {Parked{"truck", fora::lodging_pickup.x, fora::lodging_pickup.y, fora::middle_street}, Parked{"truck", 4, 98, fora::middle_street},
                                Parked{"hatchback", 54.6F, 100, fora::middle_street}, Parked{"hatchback", -71.5F, 120, fora::back_street}}) {
            const float way = c.street > c.z ? 1.0F : -1.0F;
            for (float z = c.z + way * 5; (c.street - z) * way > 0; z += way * .5F)   // (clear of where it stands itself)
                check(cars.fits(region, fora::at(c.x, z, fora::high), fora::yaw + (way > 0 ? 0.0F : 180.0F), c.type), "a parked car can't drive straight out", c.x, z);
        }
        const auto skipper = fora::at(fora::skipper.x, fora::skipper.y, fora::low + fora::quay_top);
        check(!WorldCollision::body_blocked(skipper, skipper.y, region, .5F), "the skipper stands in something");
    }

    // Off the quay onto the towboat: her deck holds them however slow the frames are (falling as the
    // player does; it used to be passed between two frames, and they swam inside her hull).
    int decks = 0;
    for (const float dt : {1 / 60.0F, 1 / 30.0F, 1 / 20.0F}) for (float x = -86; x <= -75; x += .5F) for (float z = -4.5F; z <= -2; z += .5F) for (int phase = 0; phase < 4; ++phase) {
        const Vector3 p = fora::at(x, z, 0);
        const float quay = fora::low + fora::quay_top, deck = WorldCollision::ground_height(p, quay + .3F, region);
        if (deck < layout::sea_level) continue;
        ++decks;
        float feet = quay + .3F + static_cast<float>(phase) * .12F, falling = 0, ground = -1e9F;
        while (feet > ground && feet > layout::sea_level - 5) {
            const float before = feet;
            falling += 22 * dt;
            feet -= falling * dt;
            ground = WorldCollision::landing_height(p, before, feet, region);
        }
        check(std::abs(ground - deck) < .3F, "fell through the towboat's deck", x, z);
    }
    check(decks > 1000, "no deck to land on", static_cast<float>(decks));

    // The light: twice a turn it comes past everyone.
    int flashes = 0;
    bool on = false;
    for (float t = 0; t < fora::turn_seconds; t += .05F) {
        const bool now = fora::flash({-1500, 20, -2500}, t) > .5F;
        flashes += now && !on;
        on = now;
    }
    check(flashes == 2, "the light's flashes", static_cast<float>(flashes));
    if (failures) {std::printf("%d failed\n", failures); return 1;}
    std::puts("Fora Haveno tests passed");
}
