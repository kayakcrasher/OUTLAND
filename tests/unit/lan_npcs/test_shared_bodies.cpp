// LAN stage 2, step 3 (docs/lan-npcs.md, BUG-066: "the npcs didnt match"): the residents near the players are bodies,
// and each game moves its own. Left alone two games drift apart in minutes (a PC at 60 fps and a phone at 30 put the
// same resident 97 m apart in six); with one owner per body sending where it is, the others follow. Two games here,
// slots 0 and 1, at 60 and 30 fps, their players side by side and then 150 m apart: every body both have stays together.
#include "support/InstalledWorld.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raymath.h>
#include <algorithm>
#include <cstdio>
#include <string>
using namespace outland;
namespace {
int failures = 0, reported = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { if (++reported <= 12) std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
struct Game {
    game::life::LifeSimulation life;
    characters::NpcSystem npcs;
    int slot;
    Vector3 player;
    float fps;
    double t{0};
};
// Ten minutes of play, sharing (or not) five times a second; returns the worst gap between the two games' copies of
// a body, and how many bodies they had in common.
struct Result { float worst{0}; int common{0}, apart{0}, only_one{0}; };
Result play(const world::VerdaRegion& region, Vector3 a_at, Vector3 b_at, bool share) {
    Game a{{}, {}, 0, a_at, 60}, b{{}, {}, 1, b_at, 30};
    for (auto* g : {&a, &b}) {
        g->life.build(region, nullptr);
        g->life.reset(g->npcs, game::life::WorldClock::at(0, 8, 0));
    }
    if (share) {
        a.life.set_players(0, {{1, b_at}});
        b.life.set_players(1, {{0, a_at}});
    }
    Result out;
    for (int tick = 1; tick <= 600 * 5; ++tick) {
        const double until = tick / 5.0;
        for (auto* g : {&a, &b}) {
            characters::NpcContext context;
            context.player_position = g->player;
            context.player_alive = true;
            while (g->t < until) {
                const float dt = 1 / g->fps;
                g->life.update(dt, g->player, g->npcs);
                g->npcs.update(dt, context, region);
                g->t += dt;
            }
        }
        // Measured before this round is sent: the most the copies drift between two sends.
        if (tick % 25 == 0 && tick > 50) {
            const auto &ra = a.life.residents(), &rb = b.life.residents();
            for (std::size_t i = 0; i < ra.size(); ++i) {
                const int ia = a.npcs.find_resident(ra[i].id), ib = b.npcs.find_resident(rb[i].id);
                if (ia < 0 && ib < 0) continue;
                if (ia < 0 || ib < 0) {++out.only_one; continue;}
                const float d = Vector3Distance(a.npcs.actors()[static_cast<std::size_t>(ia)].position, b.npcs.actors()[static_cast<std::size_t>(ib)].position);
                ++out.common;
                out.worst = std::max(out.worst, d);
                out.apart += d > 1.0F;
            }
        }
        if (share) {
            const auto from_a = a.life.owned_bodies(a.npcs, a.player), from_b = b.life.owned_bodies(b.npcs, b.player);
            b.life.apply_bodies(from_a, b.player, b.npcs);
            a.life.apply_bodies(from_b, a.player, a.npcs);
        }
    }
    return out;
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) { std::printf("FAIL: load the world\n"); return 1; }
    const Vector3 downtown{0, 0, 0}, beside{2, 0, 0}, down_the_street{150, 0, 0};
    const auto alone = play(region, downtown, beside, false);
    std::printf("not shared, side by side, 60 vs 30 fps: worst %.1f m apart, %d of %d samples over 1 m\n", alone.worst, alone.apart, alone.common);
    check(alone.worst > 5, "without sharing the games drift apart (or this test proves nothing)");
    for (const auto& [name, b_at] : {std::pair{"side by side", beside}, std::pair{"150 m apart", down_the_street}}) {
        const auto shared = play(region, downtown, b_at, true);
        std::printf("shared, %s, 60 vs 30 fps: worst %.2f m apart over %d samples, %d over 1 m, %d bodies in one game only\n",
                    name, shared.worst, shared.common, shared.apart, shared.only_one);
        check(shared.common > 100, std::string(name) + ": bodies in both games to compare");
        check(shared.worst < 1.5F, std::string(name) + ": every body within 1.5 m in both games (worst " + std::to_string(shared.worst) + " m)");
        check(shared.only_one * 20 < shared.common, std::string(name) + ": hardly any body in one game and not the other");
    }
    if (failures) return 1;
    std::printf("[PASS] with one owner per body, the residents near the players are the same in both games\n");
    return 0;
}
