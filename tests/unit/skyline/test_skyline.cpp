// The Verdan office tower wherever the blue glass one stands on the map: it fits the lot, its flag
// stands on its roof, its offices keep their workers, and its doors can be walked up to.
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/culture/Signage.hpp"
#include "outland/game/life/LifePopulation.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/skyline/Towers.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace outland;
using namespace outland::world;
using physics::WorldCollision;

int main() {
    VerdaRegion region(true);
    physics::MeshCollisionLibrary::add_root(".");
    assert(creator::CreatorMapIO::load(region, "maps/verda_world.map"));
    const auto island = game::life::build_island(region, nullptr);
    const auto signage = game::culture::build_signage(region, island);
    assert(!skyline::model("assets/verda/city/towers/glass_blue_midrise.glb") && !skyline::model(""));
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
    std::printf("%d towers\n", towers);
    assert(towers == 2);
    std::printf("Skyline tests passed\n");
}
