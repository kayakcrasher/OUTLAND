// Roads of two kinds never lie over each other as drawn (world::roads::give_way, outside). No window.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/world/Settlement.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/roads/Joins.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
using namespace outland;
using namespace outland::world;
namespace {
int failures = 0;
void check(bool ok, const char* what) { if (!ok) {std::printf("FAIL: %s\n", what); ++failures;} }
Road road(Vector3 a, Vector3 b, float width, RoadType type) { Road r; r.start = a; r.end = b; r.width = width; r.type = type; return r; }
float length(const Road& r) { return std::hypot(r.end.x - r.start.x, r.end.z - r.start.z); }
bool on(const Road& r, float x, float z, float in) {
    const float l = length(r), dx = (r.end.x - r.start.x) / l, dz = (r.end.z - r.start.z) / l;
    const float s = (x - r.start.x) * dx + (z - r.start.z) * dz, o = (x - r.start.x) * dz - (z - r.start.z) * dx;
    return s > in && s < l - in && std::abs(o) < r.width * .5F - in;
}
// What is left of a road, as area; and the largest depth any of it reaches into the roads it gives way to.
float drawn(const Road& r, const std::vector<Road>& over, bool& under) {
    const float l = length(r), x = (r.end.z - r.start.z) / l * r.width * .5F, z = -(r.end.x - r.start.x) / l * r.width * .5F;
    float sum = 0;
    roads::outside(over, {Vector3{r.start.x + x, 0, r.start.z + z}, Vector3{r.start.x - x, 0, r.start.z - z}, Vector3{r.end.x - x, 0, r.end.z - z}, Vector3{r.end.x + x, 0, r.end.z + z}}, 4,
        [&](const auto& p, int count) {
            float twice = 0, mx = 0, mz = 0;
            for (int i = 0; i < count; ++i) {
                const auto a = p[static_cast<std::size_t>(i)], b = p[static_cast<std::size_t>((i + 1) % count)];
                twice += a.x * b.z - b.x * a.z; mx += a.x / static_cast<float>(count); mz += a.z / static_cast<float>(count);
            }
            sum += std::abs(twice) * .5F;
            for (const auto& o : over) if (std::abs(twice) > .02F && on(o, mx, mz, .01F)) under = true;   // (convex: its middle tells)
        });
    return sum;
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    bool under = false;
    // A lane that starts on a road's centre line: cut at the road's edge.
    std::vector<Settlement> towns(1);
    towns[0].roads = {road({-50, 0, 0}, {0, 0, 0}, 6, RoadType::Dirt), road({0, 0, 0}, {50, 0, 0}, 6, RoadType::Dirt), road({0, 0, 0}, {0, 0, 40}, 4, RoadType::Gravel)};
    auto over = roads::give_way(towns);
    check(over.size() == 1 && over.contains({0, 2}) && over[{0, 2}].size() == 2, "the lane gives way to both pieces of the road it leaves");
    check(std::abs(drawn(towns[0].roads[2], over[{0, 2}], under) - 37 * 4) < .1F && !under, "and starts at its edge");
    // Its corners are rounded: one each side, off both roads, no further than the lane is wide.
    const auto rounded = roads::rounded_corners(towns[0].roads[2], over[{0, 2}]);
    check(rounded.size() == 2, "a lane's two corners are rounded");
    for (const auto& c : rounded) {
        check(std::abs(c.at.z - 3) < .01F && std::abs(std::abs(c.at.x) - 2) < .01F, "where its edge leaves the road's");
        check(std::abs(c.along_main.z - 3) < .01F && std::abs(c.along_main.x) > 4 && c.along_main.x * c.at.x > 0, "out along the road");
        check(c.along_side.z > 5 && std::abs(c.along_side.x - c.at.x) < .01F, "and up the lane");
        const auto middle = roads::on_curve(c, .5F);
        check(middle.z > 3 && middle.z < 4.5F && std::abs(middle.x) > 2 && std::abs(middle.x) < 3.5F, "the curve bows in towards the corner");
    }
    // The road it leaves bends there: nothing of the lane is left in the wedge outside the bend.
    towns[0].roads = {road({-50, 0, 12}, {0, 0, 0}, 7, RoadType::Dirt), road({0, 0, 0}, {50, 0, 12}, 7, RoadType::Dirt), road({0, 0, 0}, {0, 0, -40}, 4, RoadType::Gravel)};
    over = roads::give_way(towns);
    float nearest = 99;
    roads::outside(over[{0, 2}], {Vector3{-2, 0, 0}, Vector3{2, 0, 0}, Vector3{2, 0, -40}, Vector3{-2, 0, -40}}, 4, [&](const auto& p, int count) {
        for (int i = 0; i < count; ++i) nearest = std::min(nearest, std::abs(p[static_cast<std::size_t>(i)].z));
    });
    check(nearest > 3, "nothing of a lane shows in the wedge where the road bends");
    // The other way about: a dirt track that ends on a gravel lane.
    towns[0].roads = {road({-50, 0, 0}, {50, 0, 0}, 6, RoadType::Gravel), road({0, 0, 40}, {0, 0, 0}, 4, RoadType::Dirt)};
    over = roads::give_way(towns);
    check(over.size() == 1 && over.contains({0, 1}), "whichever ends on the other gives way");
    // A plain crossing: the rougher road gives way, and goes on beyond.
    towns[0].roads = {road({-50, 0, 0}, {50, 0, 0}, 6, RoadType::Asphalt), road({0, 0, -40}, {0, 0, 40}, 4, RoadType::Dirt)};
    over = roads::give_way(towns);
    check(over.size() == 1 && std::abs(drawn(towns[0].roads[1], over[{0, 1}], under) - 74 * 4) < .1F && !under, "a track is cut by the asphalt it crosses, both sides stay");
    // One kind, one colour: nothing to do. Roads apart: neither.
    towns[0].roads = {road({-50, 0, 0}, {50, 0, 0}, 6, RoadType::Dirt), road({0, 0, 0}, {0, 0, 40}, 4, RoadType::Dirt), road({0, 0, 60}, {30, 0, 60}, 4, RoadType::Gravel)};
    check(roads::give_way(towns).empty(), "roads of one kind, and roads apart, are drawn whole");

    // The real map.
    physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    const auto& all = region.settlements();
    const auto way = roads::give_way(all);
    std::size_t corners = 0;
    for (const auto& [id, others] : way) for (const auto& c : roads::rounded_corners(all[id.first].roads[id.second], others)) {
        ++corners;
        for (const float t : {.25F, .5F, .75F}) for (const auto& o : others) {
            const auto p = roads::on_curve(c, t);
            check(!on(o, p.x, p.z, .05F), "a rounded corner lies beside the road it joins");
        }
    }
    std::printf("%zu rounded corners\n", corners);
    check(corners >= 4, "the island's tracks have rounded corners");
    float cut = 0;
    for (const auto& [id, others] : way) {
        const auto& r = all[id.first].roads[id.second];
        cut += length(r) * r.width - drawn(r, others, under);
    }
    std::printf("%zu roads give way, %.0f m2 no longer drawn twice\n", way.size(), static_cast<double>(cut));
    check(!under, "nothing left in one plane with a road of another kind");
    check(way.size() > 10 && cut > 300 && cut < 1000, "the mountain road's lay-bys and lanes among them");
    if (failures == 0) std::puts("[PASS] road joins");
    return failures == 0 ? 0 : 1;
}
