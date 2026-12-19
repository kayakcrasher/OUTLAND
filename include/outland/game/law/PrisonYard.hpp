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
// They are kept light: at each bell an inmate walks to one spot for the phase and stays there (his
// reps at the weights, a seat at a table, a place on the bleachers) until the next bell. Only the
// dealer and the snitch wander, and only the two in a fight and the guard who comes for them act.
//
// They are NpcSystem bot bodies with ids from first_bot up (like the Chief): the game spawns a body
// for each and moves it to where update() says; nobody here can be hurt or fights back.
namespace outland::game::law {

// The prison's day.
enum class PrisonPhase { LightsOut, Count, Breakfast, Yard, Lunch, Dinner, FreeTime };
[[nodiscard]] PrisonPhase phase_at(float hour);
[[nodiscard]] const char* phase_name(PrisonPhase phase);   // for the HUD (English)

// What a body is doing, for its pose (characters::BodyPlay): fists up, a punch, a lift at the
// weights, a pull-up, cheering a fight on.
enum class PrisonMove { None, Guard, Punch, Press, PullUp, Cheer };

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
    // Fights: who he's fighting (a bot id; player_foe; no_foe), his health, a punch under way,
    // knocked down (seconds), on the way to the SHU, in the SHU (seconds left).
    int foe{-2};
    float health{100};
    float punch{-1};              // 0..1 through a punch (-1: none)
    float punch_wait{0};
    float down{0};
    bool to_shu{false};
    float shu{0};
    int watching{-1};             // a fight he's gathered round (the fighter's bot, or player_foe)
    int responding{-2};           // a guard on his way to break up a fight (a fighter, or player_foe)
    float chase{0};               // ...for how long (he gives up on a runner)
    bool search{false};           // ...not a fight: a shakedown (he walks)
    PrisonMove move{PrisonMove::None};
    float move_phase{0};          // 0..1 through a rep or a punch
};

class PrisonYard {
public:
    static constexpr int player_foe = -1, no_foe = -2;
    static constexpr float run_speed = 3.4F;
    static constexpr float punch_reach = 1.5F;
    // A yard fight: the next one starts this long (seconds) after the last, during yard and free time.
    static constexpr float fight_every_min = 240, fight_every_max = 480;
    // An inmate in the background stays this long at his spot (the bell moves him sooner).
    static constexpr float settle_seconds = 1e6F;
    static constexpr float shu_seconds = 150;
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
    // Moves everyone along; hour is the island clock (0-24). `player`: the player's feet (world), and
    // whether they're inside the walls (fights against them, the crowd, the guards).
    void update(float dt, float hour = 12.0F);
    void set_player(Vector3 world, bool here) { player_ = world; player_here_ = here; }

    // Fights. Two inmates go at it (bot ids); false if either can't.
    bool start_fight(int a, int b);
    // The player throws a punch from `world` facing `facing_degrees` (world yaw), with `damage`.
    // Whoever it lands on fights back. Returns the bot hit (-1: nothing in reach); knocked_out says
    // whether that put him down.
    struct Punch { int bot{-1}; bool knocked_out{false}; };
    Punch player_punch(Vector3 world, float facing_degrees, float damage);
    // What landed on the player since the last call (raw damage; the game applies its own soak).
    float take_player_damage() { const float d = player_damage_; player_damage_ = 0; return d; }
    // A guard broke up the player's fight (once; the game sends the player to the SHU).
    bool take_player_caught() { const bool c = player_caught_; player_caught_ = false; return c; }
    // Someone is fighting the player now.
    [[nodiscard]] bool player_fighting() const;
    // The dealer: a gang man in the yard who sells contraband (his bot id, or -1).
    [[nodiscard]] int dealer() const { return dealer_; }
    // A shakedown: a guard on his feet walks over to search the player. False if none is free.
    bool shakedown_player();
    // The guard has reached the player for the search (once).
    bool take_player_searched() { const bool c = player_searched_; player_searched_ = false; return c; }
    [[nodiscard]] bool shakedown_coming() const;
    // A guard within `radius` metres (across the ground) of a point (world): he'd see.
    [[nodiscard]] bool guard_near(Vector3 world, float radius) const;
    // The player has had enough (low on health): whoever is on them stops.
    void player_beaten();
    // Down (knocked out), for the pose.
    [[nodiscard]] static bool downed(const PrisonPerson& p) { return p.down > 0; }
    // A fight is on anywhere (for the HUD and the crowd).
    [[nodiscard]] bool fight_on() const;
    // Seconds until the next yard fight (dev and tests can bring it on).
    void fight_in(float seconds) { next_fight_ = seconds; }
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
    void fight_step(PrisonPerson& p, float dt);
    void end_fight(int bot, bool to_shu);
    PrisonPerson* person(int bot);
    [[nodiscard]] Vector3 player_local() const;
    std::vector<PrisonPerson> people_;
    Vector3 player_{};
    bool player_here_{false};
    float player_damage_{0};
    bool player_caught_{false};
    bool player_searched_{false};
    int dealer_{-1};
    void pick_dealer();
    float next_fight_{240};
    float clock_{0};
    Vector3 centre_{};
    float yaw_{0};
    std::uint64_t rng_{1}, seed_{0};
    int next_bot_{first_bot};
    int snitch_{-1};
};

} // namespace outland::game::law
