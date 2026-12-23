#include "outland/game/career/TrainingCamp.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/stairs/Steps.hpp"
#include "outland/world/Policio.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace outland;
using namespace world::physics;
namespace po = world::policio;

static void require(bool ok, const char* reason) {
    if (!ok) {
        std::cerr << reason << '\n';
        std::exit(1);
    }
}

static void circuit(const world::VerdaRegion& region, float offset, float speed, float dt) {
    Vector3 p = po::hq_point(0, 1.05F, -20);
#ifdef OUTLAND_STAIRS
    game::stairs::Motion motion;
#endif
    auto go = [&](float x, float z, int floor, float trim = 0) {
        const auto end = po::hq_point(x, po::level(floor) + 1 + trim, z);
        for (int frame = 0; frame < 1500; ++frame) {
            const float dx = end.x - p.x, dz = end.z - p.z;
            const float distance = std::hypot(dx, dz);
            if (distance < .01F) break;
            const float scale = std::min(1.F, speed * dt / distance);
            const Vector3 next{p.x + dx * scale, p.y, p.z + dz * scale};
            const auto before = p;
#ifdef OUTLAND_STAIRS
            p = game::stairs::walk(p, next, region, motion.remaining > 0);
#else
            p = WorldCollision::resolve_player_body(p, next, p.y - 1, region, .45F);
#endif
            p.y = 1 + WorldCollision::ground_height(p, before.y - 1, region);
            require(std::abs(before.y - p.y) < .211F, "skipped step or dropped through slab");
#ifdef OUTLAND_STAIRS
            motion.update(before, p, dt, true);
#endif
            if (std::hypot(p.x - before.x, p.z - before.z) < .0001F) break;
        }
        if (std::hypot(end.x - p.x, end.z - p.z) > .02F || std::abs(end.y - p.y) > .02F) {
            std::cerr << "Missed " << x << ", " << z << " floor " << floor
                      << " at world " << p.x << ", " << p.y << ", " << p.z << '\n';
            std::exit(1);
        }
    };
    const float a = -1.86F + offset, b = 1.86F + offset;
    go(0, po::lobby_z, 0);
    go(a, -2, 0);
    go(a, 8.2F, 1);
    go(b, 8.2F, 1);
    go(b, -2, 2);
    go(po::chief_desk.x, po::chief_desk.y + po::chief_talk - .55F, 2);
    go(b, -2, 2);
    go(b, 8.2F, 1);
    go(a, 8.2F, 1);
    go(a, -2, 0);
    go(b, -2, 0);
    go(b, 8.2F, -1);
    go(-10.2F, 8.2F, -1);
    go(-10.2F, po::range_stand.y, -1);
    go(po::range_stand.x, po::range_stand.y, -1);
    go(-10.2F, po::range_stand.y, -1);
    go(-10.2F, 8.2F, -1);
    go(b, 8.2F, -1);
    go(b, -2, 0);
    go(0, po::lobby_z, 0);
    go(0, -20, 0, -.20F);
}

int main() {
    world::VerdaRegion region;
    require(creator::CreatorMapIO::load(region, "maps/verda_world.map"), "map load");
    const auto* m = MeshCollisionLibrary::get(po::hq_model);
    require(m && m == MeshCollisionLibrary::get("assets/police-hq/cefejo.glb"), "HQ mapping");
    require(m->triangles.size() <= 9000 && m->mesh_knocked_out.size() == 1, "geometry budget");
    require(m->source_min.x == -14 && m->source_max.x == 14 && m->source_min.y == -4 &&
            m->source_min.z == -22 && m->source_max.z == 10.32F, "HQ registration");
    for (int i = 0; i < po::range_lanes; ++i) {
        // Convert from design coordinates to ground-centred collision coordinates.
        const float z = po::range_z0 + (i + .5F) * po::range_lane + 5.84F;
        float t = 1;
        Vector3 normal{};
        require(!m->segment({po::range_stand.x, 1.8F, z}, {po::range_backstop_x - .1F, 1.8F, z},
                            t, normal), "obstructed range");
        for (const auto& drill : game::career::drills) {
            t = 1;
            require(!m->segment({po::range_stand.x, 1.8F, po::range_stand.y + 5.84F},
                                {po::range_stand.x + drill.distance, 1.4F, z}, t, normal),
                    "blocked target from the training mark");
        }
    }
    circuit(region, 0, 6, 1.F / 60);
    circuit(region, -.85F, 10, 1.F / 30);
#ifdef OUTLAND_STAIRS
    circuit(region, .85F, 10, 1.F / 20);
#else
    circuit(region, .85F, 10, 1.F / 30);
#endif
}
