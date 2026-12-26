// The Verdan office tower wherever the blue glass one stands on the map: it fits the lot, its flag
// stands on its roof, its offices keep their workers, its doors can be walked up to, and after dark
// its windows shine on the outside of its walls.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/culture/Signage.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/game/skyline/Glow.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/skyline/Towers.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace outland;
using namespace outland::world;
using physics::WorldCollision;

namespace {
// The tower's corners as the file has them: positions, normals and texture coordinates, one after
// the other, at the start of its binary chunk (tools/generate_city_kit.py, Builder.glb).
void check_glow(const physics::CollisionMesh& mesh) {
    std::ifstream file("assets/skyline/glass_blue_tower.glb", std::ios::binary);
    const std::string glb((std::istreambuf_iterator<char>(file)), {});
    unsigned json = 0;
    assert(glb.size() > 1000);
    std::memcpy(&json, glb.data() + 12, 4);
    const std::string head = glb.substr(20, json);
    const auto count = static_cast<std::size_t>(std::stoul(head.substr(head.find("\"count\"") + 8)));
    const char* bin = glb.data() + 28 + json;
    std::vector<float> at(count * 3), normal(count * 3), uv(count * 2);
    std::memcpy(at.data(), bin, count * 12);
    std::memcpy(normal.data(), bin + count * 12, count * 12);
    std::memcpy(uv.data(), bin + count * 24, count * 8);

    const auto s = game::skyline::shine(at, uv, normal);
    const auto corners = s.at.size() / 3;
    std::printf("glow: %d windows, %zu triangles\n", s.windows, corners / 3);
    assert(s.windows > 1000 && s.always > 0 && corners == static_cast<std::size_t>(s.always + s.windows * 6));
    assert(s.uv.size() == corners * 2 && s.colour.size() == corners * 4);
    int left = 0, low = 0, high = 0;
    for (std::size_t t = 0; t < corners; t += 3) {
        const auto p = [&](std::size_t k) { return Vector3{s.at[(t + k) * 3], s.at[(t + k) * 3 + 1], s.at[(t + k) * 3 + 2]}; };
        const Vector3 a = p(0), b = p(1), c = p(2);
        const Vector3 u{b.x - a.x, b.y - a.y, b.z - a.z}, v{c.x - a.x, c.y - a.y, c.z - a.z};
        Vector3 n{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        const float l = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        assert(l > .001F);
        n = {n.x / l, n.y / l, n.z / l};
        const Vector3 m{(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, (a.z + b.z + c.z) / 3};
        assert(std::abs(n.y) < .01F && m.y > 0 && m.y < 63.1F && std::abs(m.x) < 11.05F && std::abs(m.z) < 13.05F);
        // Its own wall is right behind it, and it faces away from that wall.
        float f = 1;
        Vector3 wall{};
        assert(mesh.segment({m.x + n.x * .005F, m.y, m.z + n.z * .005F}, {m.x - n.x * .1F, m.y, m.z - n.z * .1F}, f, wall) && f * .105F < .04F);
        if (t < static_cast<std::size_t>(s.always)) continue;
        ++(m.y < 33 ? low : high);
        left += m.x < 0;
    }
    // Windows on every side and all the way up, and the last ones lit are not all in one corner.
    assert(left > s.windows / 2 && left < s.windows * 3 / 2 && low > s.windows / 2 && high > s.windows / 4);
    for (float h = 0; h < 24; h += .25F) {
        const float lit = game::skyline::offices_lit(h);
        assert(lit > .05F && lit < .7F && std::abs(lit - game::skyline::offices_lit(h + .25F)) < .06F);
    }
    assert(game::skyline::offices_lit(18.5F) > .5F && game::skyline::offices_lit(3) < .12F);
}
}

int main() {
    VerdaRegion region(true);
    physics::MeshCollisionLibrary::add_root(".");
    assert(creator::CreatorMapIO::load(region, "maps/verda_world.map"));
    const auto island = game::life::build_island(region, nullptr);
    const auto signage = game::culture::build_signage(region, island);
    assert(!skyline::model("assets/verda/city/towers/glass_blue_midrise.glb") && !skyline::model(""));
    // One name board shines after dark: Kristala Turo's.
    int lit = 0;
    for (const auto& g : signage.signs) if (g.lit) { ++lit; assert(g.front.front().text == "KRISTALA TURO"); }
    assert(lit == 1);
    int towers = 0;
    for (const auto& town : region.settlements()) for (const auto& a : town.assets) {
        const auto* model = skyline::model(a.model_path);
        if (!model) continue;
        ++towers;
        assert(!skyline::model(*model));
        const auto* mesh = physics::MeshCollisionLibrary::get(a.model_path);
        assert(mesh && mesh == physics::MeshCollisionLibrary::get(*model));
        assert(mesh->min.x >= -a.size.x / 2 - .01F && mesh->max.x <= a.size.x / 2 + .01F && mesh->min.z >= -a.size.z / 2 - .01F &&
               mesh->max.z <= a.size.z / 2 + .01F && std::abs(mesh->max.y - a.size.y) < .01F && std::abs(mesh->min.y) < .01F);
        // The flag stands on the roof.
        int flags = 0;
        for (const auto& f : signage.flags) if (f.place == a.id && std::hypot(f.base.x - a.position.x, f.base.z - a.position.z) < .1F) {
            ++flags;
            float roof = 0;
            assert(mesh->floor_below(0, 0, a.size.y + 1, roof) && std::abs(a.position.y + roof - f.base.y) < .05F);
        }
        assert(flags == 1);
        const float r = a.rotation_y * DEG2RAD;
        const auto local = [&](float x, float z) { return Vector3{a.position.x + x * std::cos(r) + z * std::sin(r), a.position.y, a.position.z - x * std::sin(r) + z * std::cos(r)}; };
        // Its name stands on the ledge, clear of the lettering over the door (up to 4.7 m).
        int names = 0;
        for (const auto& g : signage.signs) if (g.place == a.id) {
            ++names;
            float height = 0;
            for (const auto& line : g.front) height += line.height;
            const float up = g.position.y - a.position.y, out = std::hypot(g.position.x - a.position.x, g.position.z - a.position.z);
            std::printf("%s: %.2f m up, %.2f m out\n", g.front.front().text.c_str(), up, out);
            assert(up - height / 2 > 5.4F && up < 7 && out > 11.6F && out < 12.3F);
        }
        assert(names == 1);
        // Its offices' door is at the main entrance.
        bool office = false;
        for (const auto& p : island.places) if (std::hypot(p.interior.x - a.position.x, p.interior.z - a.position.z) < .1F && p.kind == game::life::PlaceKind::Office) {
            const Vector3 front = local(0, -a.size.z / 2);
            std::printf("door %.1f m from the entrance\n", std::hypot(p.door.x - front.x, p.door.z - front.z));
            office = std::hypot(p.door.x - front.x, p.door.z - front.z) < 2.5F;
        }
        assert(office);
        // Up to both doors on foot, and no further than the glass.
        for (const float side : {-1.0F, 1.0F}) {
            Vector3 p = local(0, side * (a.size.z / 2 + 1.5F));
            p.y = WorldCollision::ground_height(p, p.y + .5F, region);
            const Vector3 to = local(0, 0);
            for (int step = 0; step < 200; ++step) {
                const float dx = to.x - p.x, dz = to.z - p.z, l = std::hypot(dx, dz);
                if (l < .1F) break;
                p = WorldCollision::resolve_body_movement(p, {p.x + .05F * dx / l, p.y, p.z + .05F * dz / l}, p.y, region, .35F);
                p.y = WorldCollision::ground_height(p, p.y, region);
            }
            const float in = std::hypot(p.x - to.x, p.z - to.z);
            std::printf("%s side %.0f: stopped %.2f m out, %.2f m up\n", a.id.c_str(), side, in, p.y - a.position.y);
            assert(in > 11.4F && in < 12.8F && std::abs(p.y - a.position.y) < .4F);
        }
    }
    check_glow(*physics::MeshCollisionLibrary::get("assets/skyline/glass_blue_tower.glb"));
    game::skyline::TowerGlow glow;
    glow.rebuild(region);
    int shining = 2 + 1;   // (and Kristala Turo)
#ifdef OUTLAND_BANKA
    shining += 1 + 8;   // (the bank and the eight central offices: game::banka)
#endif
#ifdef OUTLAND_POLICE_HQ
    shining += 1;       // (the police headquarters)
#endif
#ifdef OUTLAND_TRANSPORTO
    shining += 1;       // (the truck depot)
#endif
#ifdef OUTLAND_LUMA_PORT
    shining += 2;       // (Porto Luma's cranes)
#endif
#ifdef OUTLAND_FLATS
    shining += 22;      // (the blocks of flats)
#endif
    assert(glow.towers() == shining);
    std::printf("%d towers\n", towers);
    assert(towers == 2);
    std::printf("Skyline tests passed\n");
}
