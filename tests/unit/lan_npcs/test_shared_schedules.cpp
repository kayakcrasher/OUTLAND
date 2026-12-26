// LAN stage 2, step 1 (docs/lan-npcs.md): the islanders' days are already shared. Two games build the island from
// the same seed and run it on the same clock (LAN stage 1 shares the host's): every resident must then be in the
// same state in both, with nothing sent. And a player in one game, not the other, must change nothing far from
// them - in a LAN match every game has its own player somewhere else.
#include "support/InstalledWorld.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include <raymath.h>
#include <cmath>
#include <cstdio>
#include <string>
#include <set>
#include <algorithm>
using namespace outland;
namespace {
int failures = 0, reported = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { if (++reported <= 12) std::printf("FAIL: %s\n", what.c_str()); ++failures; }
}
bool same(Vector3 a, Vector3 b) { return Vector3Distance(a, b) < 1e-3F; }
// Every resident `far_from` (more than `reach` from it) in the same state in a and b.
int compare(const game::life::LifeSimulation& a, const game::life::LifeSimulation& b, const std::string& when, Vector3 far_from, float reach) {
    int differ = 0;
    const auto& ra = a.residents();
    const auto& rb = b.residents();
    check(ra.size() == rb.size(), when + ": as many residents");
    for (std::size_t i = 0; i < ra.size() && i < rb.size(); ++i) {
        const auto &x = ra[i], &y = rb[i];
        if (Vector3Distance(x.body, far_from) < reach || Vector3Distance(y.body, far_from) < reach) continue;
        const bool ok = x.id == y.id && x.alive == y.alive && x.activity == y.activity && x.place == y.place && x.trip == y.trip &&
                        x.depart == y.depart && x.arrive == y.arrive && same(x.from, y.from) && same(x.body, y.body) &&
                        x.responding == y.responding && x.hospital_until == y.hospital_until && x.health == y.health;
        if (!ok) {
            ++differ;
            check(false, when + ": resident " + std::to_string(x.id) + " " + x.first_name + " " + x.family_name + " differs (activity " +
                             std::to_string(static_cast<int>(x.activity)) + "/" + std::to_string(static_cast<int>(y.activity)) + ", place " +
                             std::to_string(x.place) + "/" + std::to_string(y.place) + ")");
        }
    }
    const auto& ca = a.cars();
    const auto& cb = b.cars();
    for (std::size_t i = 0; i < ca.size() && i < cb.size(); ++i) {
        if (Vector3Distance(ca[i].position, far_from) < reach || Vector3Distance(cb[i].position, far_from) < reach) continue;
        if (!(ca[i].driving == cb[i].driving && ca[i].lost == cb[i].lost && same(ca[i].position, cb[i].position) && ca[i].destination == cb[i].destination)) {
            ++differ;
            check(false, when + ": island car " + std::to_string(i) + " differs");
        }
    }
    return differ;
}
}
int main() {
    SetTraceLogLevel(LOG_ERROR);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    if (!test::load_installed_world(region, OUTLAND_SOURCE_DIR)) { std::printf("FAIL: load the world\n"); return 1; }
    // Three games on one island: two with nobody near (at sea), one with a player standing in Verda City.
    game::life::LifeSimulation one, two, visited;
    characters::NpcSystem npcs_one, npcs_two, npcs_visited;
    for (auto* life : {&one, &two, &visited}) life->build(region, nullptr);
    const auto start = game::life::WorldClock::at(0, 6, 0);
    one.reset(npcs_one, start);
    two.reset(npcs_two, start);
    visited.reset(npcs_visited, start);
    const Vector3 at_sea{0, 0, 9000}, downtown{0, 0, 0};
    std::printf("%zu residents, %zu island cars\n", one.residents().size(), one.cars().size());
    check(!one.residents().empty(), "the island has residents");
    // A whole island day, in the same steps on the same clock; compared every island hour.
    constexpr float dt = .5F;
    int twins = 0, leaked = 0, most_bodies = 0;
    std::set<int> was_body;
    for (int step = 0; step < 5760; ++step) {
        one.update(dt, at_sea, npcs_one);
        two.update(dt, at_sea, npcs_two);
        visited.update(dt, downtown, npcs_visited);
        // The bodies near the player walk, as in the game (in short steps, as the game's frames are).
        characters::NpcContext near_player;
        near_player.player_position = downtown;
        near_player.player_alive = true;
        for (int k = 0; k < 5; ++k) npcs_visited.update(dt / 5, near_player, region);
        int bodies = 0;
        for (const auto& r : visited.residents()) bodies += r.physical;
        most_bodies = std::max(most_bodies, bodies);
        // Residents who were bodies near the player and walked off again: the case where games could drift apart.
        for (const auto& r : visited.residents())
            if (r.physical) was_body.insert(r.id);
        if (step % 240 == 239) {
            const std::string hour = "hour " + std::to_string(6 + (step + 1) / 240);
            check(one.clock().minutes == two.clock().minutes && one.clock().minutes == visited.clock().minutes, hour + ": one clock");
            twins += compare(one, two, hour + " (twin islands)", at_sea, 0);
            leaked += compare(one, visited, hour + " (a player in Verda City)", downtown, 250);
        }
    }
    // Of those who were bodies near the player, how many are now far away again, and do they agree with the island
    // that never had a player? (Compared above as part of everyone far from the player.)
    int walked_off = 0;
    for (const auto& r : visited.residents())
        if (was_body.contains(r.id) && Vector3Distance(r.body, downtown) >= 250) ++walked_off;
    std::printf("an island day: %d differences between twin islands, %d far from a player\n", twins, leaked);
    std::printf("near the player: up to %d bodies at once, %zu residents were bodies, %d of them far away again by night\n",
                most_bodies, was_body.size(), walked_off);
    check(most_bodies > 0, "residents become bodies near the player (or this test proves nothing)");
    // Those who were bodies, against the island that never had a player: how far their day has drifted. This is the
    // part the LAN games can't share for free (docs/lan-npcs.md, layer 3: one owner per body); reported, not failed.
    int drifted_place = 0, drifted_spot = 0;
    for (std::size_t i = 0; i < visited.residents().size(); ++i) {
        const auto &v = visited.residents()[i], &o = one.residents()[i];
        if (!was_body.contains(v.id)) continue;
        drifted_place += v.activity != o.activity || v.place != o.place;
        drifted_spot += Vector3Distance(v.body, o.body) > 2;
    }
    std::printf("of those bodies, by night: %d in another activity or place than on the twin island, %d more than 2 m away\n",
                drifted_place, drifted_spot);
    if (failures) return 1;
    std::printf("[PASS] the islanders' days are the same in every game\n");
    return 0;
}
