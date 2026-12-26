// The island's new coast (world/coast) and Lumkabo, the village in the cape's cove (world/kabo).
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/coast/Coast.hpp"
#include "outland/world/kabo/Kabo.hpp"
#include "outland/world/insulo/Insulo.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <raymath.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace outland::world;
namespace L = layout;

static int failures = 0;
static void check(bool ok, const std::string& what, float a = 0, float b = 0) {
    if (!ok) {std::printf("FAILED: %s (%.2f, %.2f)\n", what.c_str(), a, b); ++failures;}
}

int main() {
    terrain::TerrainHeight::set_coastal_layout(true);
    physics::MeshCollisionLibrary::add_root("");

    // Land is only ever added.
    for (int i = 0; i < 20000; ++i) {
        const float x = -3800 + 7600 * static_cast<float>((i * 7919) % 10007) / 10007, z = -3800 + 7600 * static_cast<float>((i * 104729) % 10009) / 10009;
        for (const float h : {L::sea_level - 20, L::sea_level - 1, L::sea_level + 30})
            check(coast::raised(x, z, h) >= h, "the coast lowers land", x, z);
    }
    // Nothing built at the water moves: the oil rigs, the quays and jetties, the beach and the ramps.
    for (const Vector2 p : {Vector2{1505, -2618}, {2694, 479}, {680, 2536}, {2266, -361}, {287, 2166}, {119, 2229}, {18, -2690},
                             {-2165, -26}, {0, -2438}, {1800, -400}, {300, 2100}})
        for (const float h : {L::sea_level - 8, L::sea_level + 2})
            check(coast::raised(p.x, p.y, h) == h, "a protected place changes", p.x, p.y);
    // Only the south-east and south-west stretches reach out.
    for (float b = 0; b < 360; b += .5F)
        if ((b < 16 || b > 68) && (b < 112 || b > 170)) check(coast::reach(b) == 0, "reach outside its stretches", b);
    check(coast::reach(45) > 900, "Kabo Sudorienta's length", coast::reach(45));

    // The cape's back and point, and every islet, stand clear of the sea.
    const auto ground = [](float x, float z) { return terrain::TerrainHeight::sample(x, z); };
    check(ground(1950, 1950) > L::sea_level + 20, "the cape's back", ground(1950, 1950));
    for (const auto& i : coast::islets) check(ground(i.x, i.z) > L::sea_level + 2, "an islet under water", i.x, i.z);
    // The town islet: level ground across its middle (Marŝtono's, built up over the islet's own), 300 m of water to the island.
    const auto& t = coast::town_islet;
    for (const Vector2 o : {Vector2{0, 0}, {180, 0}, {-180, 0}, {0, 180}, {0, -180}, {130, 130}})
        check(std::abs(ground(t.x + o.x, t.z + o.y) - insulo::town) < .3F, "the town islet's pad", o.x, o.y);
    {
        const float r = std::hypot(t.x, t.z), ux = t.x / r, uz = t.z / r;
        for (float d = t.radius + 50; d < t.radius + 250; d += 10)
            check(ground(t.x - ux * d, t.z - uz * d) < L::sea_level, "water between the islet and the island", d);
    }

    // Lumkabo.
    VerdaRegion region(false);
    check(outland::creator::CreatorMapIO::load(region, "maps/verda_world.map"), "the map loads");
    const auto report = kabo::install(region);
    std::printf("Lumkabo: %d models, %d homes, %d shops, %d lamps, %d boats, %d roads, %d trees cleared, %d missing\n",
                report.models, report.homes, report.shops, report.lamps, report.boats, report.roads, report.cleared, report.missing);
    check(report.missing == 0, "a model missing", static_cast<float>(report.missing));
    check(report.homes == 10 && report.shops == 3, "homes and shops", static_cast<float>(report.homes), static_cast<float>(report.shops));
    check(kabo::install(region).models == 0, "installed twice");
    // A church in every town: Orthodox in the east (Lumkabo), Baptist in the west (Marŝtono).
    const auto churches = [&](const char* id, const char* model) {
        int found = 0, marked = 0;
        for (const auto& town : region.settlements())
            if (town.id == id) {
                for (const auto& a : town.assets) found += a.model_path.ends_with(model);
                for (const auto& m : town.gameplay_markers) marked += m.purpose == BuildingPurpose::Church;
            }
        return found == 1 && marked == 1;
    };
    check(churches(kabo::id, "church_orthodox.glb"), "Lumkabo's church");
    {
        const auto l = kabo::lot_church();
        check(std::abs(ground(l.x, l.z) - l.y) < .3F, "the church's plot", ground(l.x, l.z), l.y);
    }
    // Every model is one of the game's own.
    for (const auto& town : region.settlements())
        if (town.id == kabo::id)
            for (const auto& a : town.assets)
                check(a.model_path.find("/urban/") == std::string::npos && a.model_path.find("/survival/") == std::string::npos, "a downloaded model: " + a.model_path);
    // The levels: the street on its bed all the way down, every plot level with the street at its door, the quay, the berth.
    for (std::size_t i = 0; i < kabo::street.size(); ++i)
        check(std::abs(ground(kabo::street[i].x, kabo::street[i].z) - kabo::street[i].y) < .3F, "the street off its bed", static_cast<float>(i));
    for (std::size_t i = 0; i + 1 < kabo::street.size(); ++i) {
        const float run = std::hypot(kabo::street[i + 1].x - kabo::street[i].x, kabo::street[i + 1].z - kabo::street[i].z);
        check(std::abs(kabo::street[i + 1].y - kabo::street[i].y) / run < .08F, "the street too steep", static_cast<float>(i));
    }
    for (const float x : kabo::top_row) check(std::abs(ground(x, kabo::top_row_z) - kabo::top) < .3F, "a top plot", x);
    for (const float x : kabo::lower_row) {
        const auto l = kabo::lot_lower(x);
        check(std::abs(ground(l.x, l.z) - l.y) < .3F, "a lower plot", x, ground(l.x, l.z));
    }
    check(std::abs(ground(1560, 1900) - kabo::quay) < .2F, "the quay", ground(1560, 1900));
    // The village's small things (the mailbox, the woodpiles) stand on the ground: not floating, not
    // sunk into the hill (they once stood at the street's height, up to 7.7 m into it).
    for (const auto& town : region.settlements())
        if (town.id == kabo::id)
            for (const auto& a : town.assets) {
                if (a.model_path.find("/city/country/") == std::string::npos || a.type == AssetType::House) continue;
                const float r = a.rotation_y * DEG2RAD;
                float highest = -1e9F;
                for (const float u : {-.45F, .45F}) for (const float v : {-.45F, .45F}) {
                    const float x = u * a.size.x, z = v * a.size.z;
                    highest = std::max(highest, ground(a.position.x + x * std::cos(r) + z * std::sin(r), a.position.z - x * std::sin(r) + z * std::cos(r)));
                }
                check(highest < a.position.y + .3F, "sunk into the ground: " + a.id, highest, a.position.y);
                check(ground(a.position.x, a.position.z) > a.position.y - .3F, "floating: " + a.id, ground(a.position.x, a.position.z), a.position.y);
            }
    // The whole quay's wall has water before it, deep enough for the boats.
    for (float x = kabo::quay_box.x0; x <= kabo::quay_box.x1; x += 6)
        check(ground(x, kabo::quay_box.z1 + 6) < L::sea_level - 3, "land before the quay's wall", x, ground(x, kabo::quay_box.z1 + 6));
    // Over the last of it the apron's own stones are the ground, right out to the wall.
    for (float x = 1571 - 96; x < 1571 + 96; x += 4)
        for (float z = kabo::quay_front - 4; z < kabo::quay_box.z1 - .5F; z += 1)
            check(physics::WorldCollision::ground_height({x, kabo::quay + .3F, z}, kabo::quay + .3F, region) > kabo::quay - .2F, "a hole in the quay", x, z);
    // West of the quay the cove is open water, 80 m of it, out to the sea.
    for (float x = 1392; x < 1473; x += 4)
        check(terrain::TerrainHeight::sample(x, 1968) < L::sea_level - 1, "the cove is too narrow", x, 1968);
    for (float z = 1925; z < 2160; z += 5)
        check(terrain::TerrainHeight::sample(1441, z) < L::sea_level - 3, "the cove is too shallow", 1441, z);
    // No water on land: nowhere inland of the quay's wall, between the streets and the plots, is below the sea.
    for (float x = 1430; x < 1720; x += 4)
        for (float z = 1790; z < kabo::quay_front - 1; z += 4)
            check(ground(x, z) > L::sea_level + .3F, "water inland of the quay", x, z);
    check(std::abs(ground(kabo::lighthouse.x, kabo::lighthouse.z) - kabo::lighthouse.y) < .2F, "the lighthouse's ground");
    // The road meets the street's top, the track leaves from the hairpin.
    check(Vector3Distance(kabo::road.back(), kabo::street.front()) < .5F, "the road meets the street");
    check(Vector2Distance({kabo::track.front().x, kabo::track.front().z}, {kabo::street[4].x, kabo::street[4].z}) < 8 &&
          std::abs(kabo::track.front().y - kabo::street[4].y) < .5F, "the track leaves from the hairpin");
    // The road and the track: their beds where the land is, and never too steep.
    const auto along = [&](const auto& line, float most, const char* what) {
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            const float run = std::hypot(line[i + 1].x - line[i].x, line[i + 1].z - line[i].z);
            check(std::abs(line[i + 1].y - line[i].y) / run <= most + .005F, std::string(what) + " too steep", static_cast<float>(i));
            check(std::abs(ground(line[i].x, line[i].z) - line[i].y) < .3F, std::string(what) + " off its bed", line[i].x, line[i].z);
        }
    };
    along(kabo::road, .09F, "Kaba vojo");
    along(kabo::track, .12F, "Luma vojeto");
    // The road starts at the end of Suda Haveno's east street.
    check(std::abs(kabo::road.front().x - 426) < .1F && std::abs(kabo::road.front().z - 1840) < .1F, "the road's start");

    // Marŝtono: the town on the islet, its harbour and lighthouse, and its road over the bridge from La Ringo.
    {
        namespace I = insulo;
        const auto made = I::install(region);
        std::printf("Marŝtono: %d models, %d homes, %d shops, %d lamps, %d boats, %d trees, %d roads, %d trees cleared, %d missing\n",
                    made.models, made.homes, made.shops, made.lamps, made.boats, made.trees, made.roads, made.cleared, made.missing);
        check(made.missing == 0, "a Marŝtono model missing", static_cast<float>(made.missing));
        check(made.homes == 46 && made.shops == 3 && made.trees > 80, "Marŝtono's homes, shops and trees", static_cast<float>(made.homes), static_cast<float>(made.trees));
        check(I::install(region).models == 0, "Marŝtono installed twice");
        check(churches(I::id, "church_baptist.glb"), "Marŝtono's chapel");
        int spans = 0, piers = 0, lights = 0, quays = 0;
        for (const auto& town : region.settlements())
            if (town.id == I::id)
                for (const auto& a : town.assets) {
                    check(a.model_path.find("/urban/") == std::string::npos && a.model_path.find("/survival/") == std::string::npos, "a downloaded model: " + a.model_path);
                    spans += a.model_path.ends_with("bridge_span.glb") || a.model_path.ends_with("bridge_span_pier.glb"); piers += a.model_path.ends_with("bridge_span_pier.glb");
                    lights += a.model_path.ends_with("lighthouse.glb"); quays += a.model_path.ends_with("islet_quay.glb");
                }
        check(spans == I::spans && piers == I::spans - 1 && lights == 1 && quays == 1, "the bridge, the lighthouse, the quay", static_cast<float>(spans), static_cast<float>(piers));
        // Verdan law: 40 m clear over the water under the girders (4 m deep), and water under the bridge.
        check(I::deck - 4 - L::sea_level >= 40, "the bridge's clearance", I::deck - 4 - L::sea_level);
        const Vector2 out = I::outward();
        int over_water = 0;
        for (float s = I::bridge_from + 10; s < I::bridge_to - 60; s += 10) {   // (short of the islet's headland, built up to the landing)
            const float g = ground(out.x * s, out.y * s);
            check(g < I::deck - 4, "the land up under the bridge", s, g);
            over_water += g < L::sea_level - 1;
        }
        check(over_water >= 18, "water under the bridge", static_cast<float>(over_water));
        // The landings: level with the deck at both ends.
        check(std::abs(ground(out.x * I::bridge_from, out.y * I::bridge_from) - I::deck) < .5F, "the island's landing", ground(out.x * I::bridge_from, out.y * I::bridge_from));
        check(std::abs(ground(I::first(I::landing).x, I::first(I::landing).z) - I::deck) < .5F, "the islet's landing", ground(I::first(I::landing).x, I::first(I::landing).z));
        // One road from the ring (BUG-064): it starts on the ring's centre line and runs straight out to the bridge.
        check(std::abs(std::hypot(I::approach.front().x, I::approach.front().z) - 1500) < .5F, "the road's start on La Ringo");
        for (const auto& p : I::approach) check(std::abs(I::beside_road(p.x, p.z).y) < .5F, "the road out off the bridge's line", p.x, p.z);
        // Its mouth on the ring: level with the ring's edge all along it, and no step between there and the road.
        for (float w = -17; w <= 17; w += 2)
            for (float d = 0; d < I::mouth_bend; d += 1) {
                if (std::abs(w) > I::mouth_half(d)) continue;
                const float b = std::atan2(out.y, out.x) + w / 1500, r = I::mouth_from + d;
                const auto land = [&](float at) { return ground(at * std::cos(b), at * std::sin(b)); };
                check(std::abs(land(r) - land(r + 1)) < .12F, "a step in the junction", w, d);
                check(std::abs(land(r) - land(I::mouth_from)) < .9F, "the junction leans off the ring", w, d);
            }
        check(std::abs(I::approach.back().y - I::deck) < .3F, "the road out reaches the deck", I::approach.back().y);
        const auto gentle = [&](const auto& line, float most, const char* what) {
            for (std::size_t i = 0; i + 1 < line.size(); ++i) {
                const float run = std::hypot(line[i + 1].x - line[i].x, line[i + 1].z - line[i].z);
                check(std::abs(line[i + 1].y - line[i].y) / run <= most, std::string(what) + " too steep", static_cast<float>(i));
                check(std::abs(ground(line[i].x, line[i].z) - line[i].y) < .4F, std::string(what) + " off its bed", line[i].x, line[i].z);
            }
        };
        gentle(I::approach, .075F, "the road out");
        // Off the bridge the first street runs straight on, in line with it, into the square (BUG-063).
        std::vector<Vector3> first, main;
        for (float a = I::landing; a >= 0; a -= 5) first.push_back(I::first(a));
        for (float r = -I::west_end; r <= I::harbour_foot; r += 5) main.push_back(I::main_street(r));
        gentle(first, .135F, "the first street");
        gentle(main, .135F, "the main street");
        for (const auto& p : first) check(std::abs(I::beside_road(p.x, p.z).y) < 1, "the first street off the bridge's line", p.x, p.z);
        // Every house level with the ground at its corners, and with the street at its door.
        for (const auto& town : region.settlements())
            if (town.id == I::id)
                for (const auto& a : town.assets) {
                    if (a.type != AssetType::House || a.model_path.ends_with("lighthouse.glb")) continue;
                    const float yaw = a.rotation_y * DEG2RAD;
                    for (const float u : {-.5F, 0.0F, .5F})
                        for (const float v : {-.5F, 0.0F, .5F}) {
                            const float x = a.position.x + a.size.x * u * std::cos(yaw) + a.size.z * v * std::sin(yaw);
                            const float z = a.position.z - a.size.x * u * std::sin(yaw) + a.size.z * v * std::cos(yaw);
                            check(std::abs(ground(x, z) - a.position.y) < .7F, "off its plot: " + a.id, ground(x, z), a.position.y);
                        }
                }
        // The town's level, the street down onto the quay, the berth, the lighthouse's ground.
        check(std::abs(ground(I::centre.x, I::centre.y) - I::town) < .3F, "the islet's middle", ground(I::centre.x, I::centre.y));
        const Vector2 face = I::at(I::harbour_angle, I::quay_face);
        const Vector2 berth = I::at(I::harbour_angle, I::quay_face + 25), behind = I::at(I::harbour_angle, I::quay_face - 12);
        check(ground(berth.x, berth.y) < L::sea_level - 4, "the islet's berth", ground(berth.x, berth.y));
        check(std::abs(ground(behind.x, behind.y) - (I::quay - .45F)) < .3F, "under the islet's quay", ground(behind.x, behind.y));
        (void)face;
        const Vector2 lh = I::at(I::lighthouse_angle, I::lighthouse_r);
        check(std::abs(ground(lh.x, lh.y) - I::lighthouse_ground) < .3F, "the islet lighthouse's ground", ground(lh.x, lh.y));
    }

    // No two buildings stand in each other, in either town (footprints as turned rectangles).
    for (const char* id : {kabo::id, insulo::id}) {
        struct Box { Vector2 c, u, v; float hu, hv; std::string model; };
        std::vector<Box> boxes;
        for (const auto& town : region.settlements())
            if (town.id == id)
                for (const auto& a : town.assets) {
                    if (a.type != AssetType::House) continue;
                    // (A model's position is its footprint's middle: the world centres it there.)
                    const float yaw = a.rotation_y * DEG2RAD;
                    boxes.push_back({{a.position.x, a.position.z},
                                     {std::cos(yaw), -std::sin(yaw)}, {std::sin(yaw), std::cos(yaw)}, a.size.x * .5F, a.size.z * .5F, a.model_path});
                }
        const auto apart = [](const Box& a, const Box& b) {
            const Vector2 d{b.c.x - a.c.x, b.c.y - a.c.y};
            for (const Vector2 axis : {a.u, a.v, b.u, b.v}) {
                const auto reach = [&](const Box& k) { return k.hu * std::abs(k.u.x * axis.x + k.u.y * axis.y) + k.hv * std::abs(k.v.x * axis.x + k.v.y * axis.y); };
                if (std::abs(d.x * axis.x + d.y * axis.y) >= reach(a) + reach(b) - .05F) return true;
            }
            return false;
        };
        for (std::size_t i = 0; i < boxes.size(); ++i)
            for (std::size_t j = i + 1; j < boxes.size(); ++j)
                check(apart(boxes[i], boxes[j]), std::string(id) + ": " + boxes[i].model.substr(boxes[i].model.rfind('/') + 1) + " in " + boxes[j].model.substr(boxes[j].model.rfind('/') + 1), boxes[i].c.x, boxes[i].c.y);
    }

    if (failures) {std::printf("%d failed\n", failures); return 1;}
    std::puts("coast: ok");
    return 0;
}
