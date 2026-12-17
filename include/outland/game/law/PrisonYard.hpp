#pragma once
#include "outland/characters/NpcSystem.hpp"
#include <raylib.h>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// The people of Ŝtata Malliberejo, the state prison (world::prison, StatePrison.hpp): armed guards
// in the four corner towers and at the gate, one at the cell block's desk, two more on the move, and
// the inmates - the island's law breakers and the gang members the Policio has put away. Every
// prisoner an officer books in at the gate joins them (admit()), up to a full house.
//
// The day runs by the island clock (phase_at()): lights out in the cells, the morning count at the
// cell doors, breakfast in the mess hall, the yard, lunch, the yard, dinner, free time in the day room
// or the yard, the evening count, lights out. Inmates walk between them through the doors (the mess
// hall's, the cell block's, their own cell's); in the yard the gangs keep to the bleachers and the
// rest work out, sit at the tables or walk. One guard walks the yard; the other follows the inmates
// (the mess hall at meals, the cell fronts at count and lights out).
//
// They are NpcSystem bot bodies with ids from first_bot up (like the Chief): the game spawns a body
// for each and moves it to where update() says; nobody here can be hurt or fights back.
namespace outland::game::law {

// The prison's day.
enum class PrisonPhase { LightsOut, Count, Breakfast, Yard, Lunch, Dinner, FreeTime };
[[nodiscard]] PrisonPhase phase_at(float hour);
[[nodiscard]] const char* phase_name(PrisonPhase phase);   // for the HUD (English)

struct PrisonLeg {
    Vector2 at{};        // local x, z
    float dwell{0};      // seconds to stand there on arrival
};

struct PrisonPerson {
    int bot{-1};
    std::string character;
    bool guard{false}, gang{false};
    Vector3 local{};              // in the prison's frame (x across, z from the gate (-) to the back), y up
    float yaw{0};                 // in the prison's frame
    Vector3 target{};             // where they are walking (yard), local
    float wait{0};                // standing where he got to
    float held{0};                // stopped for someone (pause())
    bool walking{false};
    Vector3 patrol_a{}, patrol_b{};   // a moving guard's beat (for the phase)
    bool rover{false};            // a guard who moves with the phases (yard, mess, cell fronts)
    int slot{0};                  // an inmate's place in the house (his cell, his habits)
    int cell{0};                  // his cell (never the player's)
    std::vector<PrisonLeg> route; // where he is going, in order
    bool phase_known{false};
    PrisonPhase phase{PrisonPhase::Yard};
};

class PrisonYard {
public:
    static constexpr int first_bot = 920001;
    static constexpr int max_inmates = 16;
    static constexpr float walk_speed = 1.1F, patrol_speed = 1.3F;
    // Who wears which body: a guard, a gang member or a law breaker (seeded).
    using Chooser = std::function<std::string(bool guard, bool gang, std::uint64_t seed)>;

    // Guards at their posts and the yard's first inmates (law breakers and a few gangsters).
    // hour: the island clock, so everyone starts where the day has them.
    void start(Vector3 centre, float yaw, std::uint64_t seed, const Chooser& choose, float hour = 12.0F);
    void clear() { people_.clear(); }
    // A prisoner booked in: into the yard. Returns the new person's bot id, or -1 when it is full.
    int admit(bool gang, const Chooser& choose);
    // Moves everyone along; hour is the island clock (0-24).
    void update(float dt, float hour = 12.0F);
    [[nodiscard]] PrisonPhase phase() const { return phase_; }

    // The snitch (a law breaker who talked to the Policio): someone a jailed gang member can put
    // in work on. Picks one from the yard (his bot id), or -1 when there's nobody.
    int mark_snitch();
    [[nodiscard]] int snitch() const { return snitch_; }
    // Stops someone where they stand for `seconds` (they turn to whoever is there).
    void pause(int bot, float seconds);
    // An inmate joins a gang inside: a new body in its colours where he stood (his new bot id; the
    // old body is the game's to hide). -1 if he isn't here.
    int recruit(int bot, const Chooser& choose);
    // Out of the yard for good (the snitch, shanked).
    bool remove(int bot);
    [[nodiscard]] const PrisonPerson* find(int bot) const;

    [[nodiscard]] const std::vector<PrisonPerson>& people() const { return people_; }
    [[nodiscard]] int inmates() const;
    // A person's place in the world (feet; y from the ground at the prison's centre) and heading.
    [[nodiscard]] Vector3 world(const PrisonPerson& p) const;
    [[nodiscard]] float world_yaw(const PrisonPerson& p) const { return yaw_ + p.yaw; }
    [[nodiscard]] characters::NpcState state(const PrisonPerson& p) const {
        return p.walking ? characters::NpcState::Wander : characters::NpcState::Idle;
    }
    // Inside the walls (any point, world).
    [[nodiscard]] bool inside(Vector3 p) const;

private:
    Vector3 yard_spot();
    float random();
    // Where an inmate goes for a phase (and what he does when he gets there); a guard's beat.
    PrisonLeg activity(const PrisonPerson& p, PrisonPhase phase);
    void plan(PrisonPerson& p, PrisonPhase phase);
    void route_to(PrisonPerson& p, PrisonLeg goal, bool via_counter = false);
    PrisonPhase phase_{PrisonPhase::Yard};
    int next_slot_{0};
    std::vector<PrisonPerson> people_;
    Vector3 centre_{};
    float yaw_{0};
    std::uint64_t rng_{1}, seed_{0};
    int next_bot_{first_bot};
    int snitch_{-1};
};

} // namespace outland::game::law
