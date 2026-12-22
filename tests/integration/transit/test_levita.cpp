// Riding La Levita (game::transit::levita): a train stands at every platform within a round; the
// player boards from the platform beside it, rides pinned to a place in the car (level with the
// platform, moving smoothly round the loop), can't get off between stations, and steps off onto
// the platform at the next - a place on the map's platform a body can stand, clear of the benches.
#include "outland/characters/CharacterRegistry.hpp"
#include "outland/characters/NpcSystem.hpp"
#include "outland/creator/CreatorMapIO.hpp"
#include "outland/game/life/LifeSimulation.hpp"
#include "outland/game/transit/Levita.hpp"
#include "outland/world/VerdaRegion.hpp"
#include "outland/world/physics/MeshCollision.hpp"
#include "outland/world/physics/WorldCollision.hpp"
#include "outland/world/terrain/TerrainHeight.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>

using namespace outland;
namespace lv = game::transit::levita;
namespace north = world::north;
using world::physics::WorldCollision;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {++failures; std::cout << "FAIL: " << what << '\n';}
}
float flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
}

int main() {
    world::terrain::TerrainHeight::set_coastal_layout(true);
    world::physics::MeshCollisionLibrary::add_root(OUTLAND_SOURCE_DIR);
    world::VerdaRegion region(true);
    check(creator::CreatorMapIO::load(region, std::string(OUTLAND_SOURCE_DIR) + "/maps/verda_world.map"), "load world map");
    world::physics::MeshCollisionLibrary::preload(region);
    const float street = world::terrain::TerrainHeight::sample(0, 0);
    const double round = north::round_time();

    // Every platform: a train calls within a round, and stepping off it lands on the platform.
    for (std::size_t i = 0; i < north::stations.size(); ++i)
        for (int track = 0; track < 2; ++track) {
            const std::string where = std::string(north::stations[i].name) + " track " + std::to_string(track);
            const float wait = lv::next_train_in(static_cast<int>(i), track, 100);
            check(wait < round, "a train calls at " + where);
            const double t = 100 + wait;
            const int k = lv::train_standing(static_cast<int>(i), track, t);
            check(k >= 0 && (track == 0) == lv::forward(k), "the train standing at " + where + " goes its track's way");
            if (k < 0) continue;
            check(lv::standing_at(k, t) == static_cast<int>(i), "it stands at " + where);
            for (const float offset : {-12.0F, -4.0F, 3.0F, 11.0F}) {
                const Vector3 p = lv::platform_point(k, offset, t, street);
                const auto platform = lv::platform_at(p, street);
                check(platform.station == static_cast<int>(i) && platform.track == track, "the step-off point is on the platform at " + where);
                const float ground = WorldCollision::ground_height({p.x, p.y + .5F, p.z}, p.y + .5F, region);
                check(std::abs(ground - p.y) < .2F, "the platform floor under the step-off point at " + where + " (" + std::to_string(ground - street) + ")");
                check(!WorldCollision::body_blocked({p.x, ground, p.z}, ground, region, .3F), "room to stand at the step-off point at " + where);
                // Boarding from there: the place nearest, level with the platform, beside the track.
                lv::Ride ride;
                check(ride.board(p, t, street) && ride.train() == k, "boards the standing train at " + where);
                const auto seat = ride.where(t, street);
                check(std::abs(seat.feet.y - (street + north::l_platform)) < .25F, "the car's floor is level with the platform at " + where);
                check(flat(seat.feet, p) < 3.5F, "a place in the car beside where you stood at " + where);
            }
        }

    // A ride: from Centro on a clockwise train, round to the next station.
    {
        const int centro = 2;
        const double t0 = 50 + lv::next_train_in(centro, 0, 50);
        const int k = lv::train_standing(centro, 0, t0);
        check(k >= 0, "a clockwise train at Centro");
        lv::Ride ride;
        check(ride.board(lv::platform_point(k, 6, t0, street), t0, street), "on board at Centro");
        check(ride.status(t0).find("Centro") != std::string::npos, "the status says where it stands: " + ride.status(t0));
        const int next = lv::next_stop(k, t0);
        check(next == 3, "the next stop clockwise from Centro is Oriento");
        Vector3 out{};
        double t = t0;
        Vector3 last = ride.where(t, street).feet;
        bool left = false, jumped = false, refused = true;
        for (; t < t0 + round; t += .1) {
            const Vector3 now = ride.where(t, street).feet;
            jumped = jumped || flat(now, last) > 2.0F;
            last = now;
            if (lv::standing_at(k, t) < 0) {
                left = true;
                Vector3 nowhere{};
                lv::Ride copy = ride;
                refused = refused && !copy.alight(t, street, nowhere);
                if (ride.status(t).find(north::stations[static_cast<std::size_t>(next)].name) == std::string::npos)
                    check(false, "running, the status names the next stop: " + ride.status(t));
            } else if (left) {
                check(ride.alight(t, street, out), "off at the next station");
                break;
            }
        }
        check(left && !jumped, "the train pulls out and carries the rider smoothly");
        check(refused, "no getting off between stations");
        check(!ride.riding() && lv::platform_at(out, street).station == next, "stepped off onto Oriento's platform");
        std::cout << "Centro to Oriento in " << (t - t0) << " s\n";
    }

    // Anticlockwise trains call at the other side's platforms.
    {
        const double t = 10 + lv::next_train_in(0, 1, 10);
        const int k = lv::train_standing(0, 1, t);
        check(k >= 2 && lv::next_stop(k, t) == 8, "anticlockwise from Okcidenta Parko the next stop is Sudokcidenta");
    }
    // Off the platform: nothing to board.
    {
        lv::Ride ride;
        check(lv::platform_at({0, street, 0}, street).station < 0 && !ride.board({0, street, 0}, 0, street), "no boarding from the street");
    }

    // Residents ride too: over a working day in Verda City (no cars bound, the player far off),
    // some walk to a station, wait on its platform, ride and walk on from the far station.
    {
        characters::CharacterRegistry characters;
        std::string error;
        check(characters.load(std::string(OUTLAND_SOURCE_DIR) + "/assets/verda/characters/character_manifest.tsv", error), error);
        characters::NpcSystem npcs;
        game::life::LifeSimulation life;
        life.build(region, &characters);
        check(life.levita(), "island life knows La Levita");
        life.reset(npcs, game::life::WorldClock::at(0, 6, 0));
        std::set<int> waited, rode, arrived;
        std::size_t most = 0;
        std::string said;
        const Vector3 far_off{4000, 0, 4000};
        for (int step = 0; step < 4 * 60 * 25; ++step) {   // 25 real minutes: 12.5 island hours
            life.update(.25F, far_off, npcs);
            const auto riders = life.train_riders();
            most = std::max(most, riders.size());
            for (const auto& rider : riders) {
                (rider.aboard ? rode : waited).insert(rider.resident);
                const auto& r = life.residents()[static_cast<std::size_t>(rider.resident)];
                check(rider.station >= 0 && rider.station < static_cast<int>(north::stations.size()), "a rider's station");
                check(rider.track == (r.train_forward ? 0 : 1), "a rider's track is their way round");
                if (said.empty() && rider.aboard) said = life.describe(r);
            }
            for (const int id : rode) {
                const auto& r = life.residents()[static_cast<std::size_t>(id)];
                if (r.trip == game::life::Trip::Walk) arrived.insert(id);
            }
        }
        std::cout << waited.size() << " waited on a platform, " << rode.size() << " rode, " << arrived.size() << " got off and walked on; at most "
                  << most << " at once; e.g. " << said << '\n';
        check(rode.size() >= 20, "residents ride La Levita");
        check(arrived.size() * 10 >= rode.size() * 8, "and get off at the far end");
        check(said.find("on La Levita to") != std::string::npos, "described aboard: " + said);
    }

    // ---- A platform's waiting crowd keeps still between trains (BUG-017) ----
    // The renderer seeds who waits where from lv::last_called(): between two calls it must not change
    // however finely the clock runs (it used to flip between two values, so riders jumped about), and
    // it must move on once a train has called.
    {
        int steady = 0, moved = 0, platforms = 0;
        for (int station = 0; station < static_cast<int>(north::stations.size()); ++station)
            for (int track = 0; track < 2; ++track) {
                // A stretch with no train standing, just after one has left.
                double t = 1000;
                while (lv::train_standing(station, track, t) >= 0 || lv::train_standing(station, track, t - 1) < 0) t += .25;
                const double next = t + lv::next_train_in(station, track, t);
                if (next - t < 6) continue;
                ++platforms;
                const double seed = lv::last_called(station, track, t);
                bool same = true;
                for (double u = t; u < next - 1; u += 0.016) same = same && lv::last_called(station, track, u) == seed;
                steady += same;
                // After the next train has called and gone, a new crowd.
                double after = next;
                while (lv::train_standing(station, track, after) >= 0) after += .25;
                moved += lv::last_called(station, track, after + 1) > seed;
            }
        check(platforms >= 8, "platforms checked for a steady crowd: " + std::to_string(platforms));
        check(steady == platforms, "the waiting crowd keeps still between trains (" + std::to_string(steady) + "/" + std::to_string(platforms) + ")");
        check(moved == platforms, "and changes once a train has called (" + std::to_string(moved) + "/" + std::to_string(platforms) + ")");
    }

    if (failures) {std::cout << failures << " failures\n"; return 1;}
    std::cout << "La Levita rides: all good\n";
    return 0;
}
