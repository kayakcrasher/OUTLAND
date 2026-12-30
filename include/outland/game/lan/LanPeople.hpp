#pragma once
#include "outland/net/LanProtocol.hpp"
#include <raylib.h>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace outland::world { class VerdaRegion; }
namespace outland::characters { class NpcSystem; class CharacterRegistry; }
namespace outland::game::ai { class BattleRoyaleBots; }
namespace outland::game::life { class LifeSimulation; }
namespace outland::game::vehicles { class VehicleSystem; }

// The same people and traffic for everyone in a LAN game (docs/lan-npcs.md). Everybody's island has
// the same people on the same day already; what differs is where their bodies are near a player. So
// each body, and each moving car, near the players is run by one game - the nearest player's - which
// says ten times a second where it is; the others show it there (a mirror). Hits on a mirror go to the
// game that runs it. Behind OUTLAND_LAN_PEOPLE.
namespace outland::game::lan {

struct Companion { std::uint8_t slot{0}; Vector3 feet{}; };

// The world the bodies are in: this game's own systems.
struct PeopleWorld {
    life::LifeSimulation* life{nullptr};            // the islanders (nullptr: none)
    characters::NpcSystem& npcs;
    ai::BattleRoyaleBots* bots{nullptr};            // the gangs and other armed people
    vehicles::VehicleSystem& cars;
    world::VerdaRegion& region;
    const characters::CharacterRegistry* registry{nullptr};
};

class LanPeople {
public:
    static constexpr double rate = .1;              // seconds between snapshots
    static constexpr double forget = .7;            // a mirror not heard of this long is nobody's
    static constexpr double quiet = 3;              // a player whose game has said nothing this long is no companion
    static constexpr float body_reach = 170, car_reach = 320; // what a player can see of them
    static constexpr float take_over = 10;          // metres nearer than whoever has them, to take them over

    void clear();
    // Another game's people and cars, as it has just said.
    void received(std::uint8_t slot, const net::People& people, double now, PeopleWorld& world);
    // Every frame, after the island's own systems: whose is whose, and every mirror to where its game has it.
    void update(double now, float dt, std::uint8_t me, Vector3 feet, const std::vector<Companion>& others, PeopleWorld& world);
    // What this game runs near the others, if it is time to say so.
    bool snapshot(net::People& out, double now, PeopleWorld& world);

    // With this player whoever is nearer: their crew, their prisoner, the bus they are on.
    std::function<bool(int)> held_bot;
    std::function<bool(const std::string&)> held_car;
    // Another player is at the wheel (their game says so already).
    std::function<bool(const std::string&)> driven_car;
    std::function<bool(const std::string&)> siren_on;
    // How many of the residents are the island's own (a family in a player's own house lives in that
    // player's game only). 0: all of them.
    std::size_t islanders{0};
    // The gangs shooting at this player (a bit each), for the others' games.
    std::uint8_t angry{0};
    [[nodiscard]] bool angry_with(std::uint8_t slot, int gang) const;

    // A round of this player's hit this body: whose it is, and as what. False: this game's own.
    [[nodiscard]] bool owner(int resident, int bot, std::uint8_t& slot, net::PersonHit& hit) const;
    // Another player's round hit one this game runs. True if it killed.
    bool struck(const net::PersonHit& hit, double now, const std::string& who, PeopleWorld& world);
    // This player's round brought a mirror down: it stays down until its game says so too.
    void felled(int resident, int bot, double now);

    // What became of islanders since last asked (killed, in hospital, in prison), for everyone; all of
    // it for somebody who has just come.
    std::vector<net::Fate> take_fates(const life::LifeSimulation& life);
    [[nodiscard]] std::vector<net::Fate> all_fates(const life::LifeSimulation& life) const;
    void apply(const net::Fate& fate, PeopleWorld& world);

    // Shots their people fired since last asked: from where, and with what weapon.
    std::vector<std::pair<Vector3, std::uint8_t>> take_shots() { return std::exchange(heard_shots_, {}); }
    [[nodiscard]] bool siren(const std::string& vehicle) const;
    [[nodiscard]] bool mirrored_car(const std::string& vehicle) const;
    struct Counts { int people{0}, cars{0}, sent_people{0}, sent_cars{0}; };
    [[nodiscard]] Counts counts() const { return {static_cast<int>(people_.size()), static_cast<int>(cars_.size()), sent_people_, sent_cars_}; }

    static constexpr int crew_base = 3000000;       // somebody else's officers and paramedics here: + slot * 65536 + number

private:
    struct Body {
        net::PersonState last;
        int local{-1};                 // resident or bot id in this game
        std::uint8_t slot{0};
        Vector3 shown{}, velocity{};
        float yaw{0};
        double heard{0}, down_until{0};
    };
    struct Car {
        net::MovingCar last;
        std::string id;
        std::uint8_t slot{0};
        Vector3 velocity{};
        double heard{0};
    };
    struct Known { std::uint8_t slot{0}; Vector3 feet{}; double heard{-1e9}; std::uint8_t angry{0}; bool here{false}; };
    struct Moved { Vector3 at{}; double until{-1e9}; };
    [[nodiscard]] Known* player(std::uint8_t slot);
    [[nodiscard]] const Known* player(std::uint8_t slot) const;
    [[nodiscard]] float distance(std::uint8_t slot, Vector3 at) const;
    [[nodiscard]] bool mine_is_better(std::uint8_t theirs, bool they_hold, bool i_hold, Vector3 mine_at, Vector3 theirs_at) const;
    void hear_person(std::uint8_t slot, const net::PersonState& p, double now, PeopleWorld& world);
    void hear_car(std::uint8_t slot, const net::MovingCar& c, double now, PeopleWorld& world);
    void park(std::uint8_t slot, const net::MovingCar& c, PeopleWorld& world);
    void release(const Body& b, bool here, PeopleWorld& world);
    void release(const Car& c, PeopleWorld& world);
    [[nodiscard]] int find_car(std::uint32_t key, const PeopleWorld& world);
    [[nodiscard]] bool near_others(Vector3 at, float reach) const;

    std::vector<Body> people_;
    std::vector<Car> cars_;
    std::vector<Known> players_;
    std::vector<Vector3> near_;                    // scratch: the companions, for the island
    std::vector<int> firing_;                      // own people who fired since the last snapshot (bot id, or -1 - resident)
    std::vector<Moved> moved_;                     // by vehicle index
    std::vector<std::uint32_t> keys_;              // hashes of the vehicles' ids, by index
    std::size_t parked_next_{0};
    std::vector<std::pair<Vector3, std::uint8_t>> heard_shots_;
    std::vector<std::uint8_t> fates_;              // by resident: FateKind as last told
    std::uint8_t me_{0};
    Vector3 feet_{};
    double next_{0};
    int sent_people_{0}, sent_cars_{0};
};

}
