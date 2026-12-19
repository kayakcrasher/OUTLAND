#pragma once
#include "outland/game/career/Callouts.hpp"
#include <raylib.h>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace outland::world { class VerdaRegion; }
namespace outland::game::ai { class BattleRoyaleBots; class BotDrivers; }
namespace outland::game::vehicles { class VehicleSystem; }

// Street events (Explore, a Policio officer off duty): small surprises that come up as the officer roams the island,
// a few minutes apart, each on the compass with a card under the money.
//
// - MUGGING: a man robbing someone outside a shop or a house. Close in and he runs or pulls his
//   gun; stop him (catch him, wound him, or put him down) and the victim pays a reward.
// - CAR THIEF: a car stolen from the kerb, driving off. Damage it (ram it, shoot it) until he
//   bails out, then stop him: the owner pays.
// - STRANDED DRIVER: a car with a flat at the kerb, its driver waving. Walk up and USE to change the
//   wheel (stay close a few seconds) and he pays. Now and then it's a setup: his two friends come
//   out of the house armed, and he pulls a gun too.
// - AMBUSH: three gunmen waiting up the road ahead (only while the player drives). Put them down
//   for the cash on them, or drive through and get away.
// - CASH VAN: an armoured van crashed at the kerb, money bags spilled. Walk over them to grab
//   them: easy money, but it's robbery (a crime, if anyone sees) and the two guards fight for them.
//
// Three civilian bodies in the shared ai::BattleRoyaleBots, out of the game between events. Shooting
// at the event's bad guys while they fight is self-defence (no crime); robbing the van is not.
namespace outland::game::street {

enum class EventKind : std::uint8_t { Mugging, CarThief, Stranded, Ambush, CashVan };
const char* event_name(EventKind kind);   // "MUGGING"

struct StreetFrame {
    float dt{0};
    double now{0};
    Vector3 player{};          // feet
    float yaw{0};              // the player's heading (radians: forward is {sin, 0, cos})
    bool alive{true};
    bool driving{false};
    bool busy{false};          // on duty, on a job's clock, in prison...: no new events
};

struct StreetNews {
    std::string said;          // a line for the news strip ("" none)
    int pay{0};                // kronoj to the player
    bool started{false};
    bool done{false};          // an event seen through (counts for the campaign)
    bool crime{false};         // a robbery this frame (the van's money)
};

class StreetEvents {
public:
    static constexpr int crew = 3;
    static constexpr float scene_near = 110, scene_far = 520;   // where an event comes up, from the player
    static constexpr float engage = 140;                         // this close, the player is in it
    static constexpr float leave = 420;                          // this far once in it: walked away
    static constexpr float face_off = 22;                        // a mugger decides this close
    static constexpr float help_reach = 3.2F, help_seconds = 4;  // changing the wheel
    static constexpr float bag_reach = 1.7F;
    static constexpr int bag_pay = 260, ambush_pay = 140;        // a bag; each gunman's pocket
    static constexpr float give_up_health = 70;
    static constexpr double first_after = 80, gap_min = 140, gap_max = 300, unseen_expiry = 300;

    // The bodies (added once a session, out of the game until an event).
    void start(ai::BattleRoyaleBots& bots, Vector3 park, std::uint64_t seed);
    void clear() { *this = StreetEvents{}; }

    StreetNews update(const StreetFrame& frame, const std::vector<career::CallScene>& scenes, ai::BattleRoyaleBots& bots,
                      ai::BotDrivers& drivers, vehicles::VehicleSystem& cars, world::VerdaRegion& region);

    // The stranded driver: in reach for USE; starting on the wheel.
    [[nodiscard]] bool can_help(Vector3 feet, ai::BattleRoyaleBots& bots) const;
    void help(double now);
    [[nodiscard]] float helping(double now) const;   // 0..1 while the wheel is being changed, else -1

    [[nodiscard]] bool active() const { return kind_set_; }
    [[nodiscard]] EventKind kind() const { return kind_; }
    [[nodiscard]] bool engaged() const { return engaged_; }
    [[nodiscard]] const std::string& title() const { return title_; }
    [[nodiscard]] const std::string& detail() const { return detail_; }
    // Where to look now (the thief's car while he drives, the mugger on the run, the scene).
    [[nodiscard]] Vector3 where(ai::BattleRoyaleBots& bots, vehicles::VehicleSystem& cars) const;
    [[nodiscard]] const std::vector<Vector3>& bags() const { return bags_; }

    [[nodiscard]] bool ours(int bot) const;
    // An event's bad guys fight the player (only) while they're fighting.
    [[nodiscard]] bool hostile(int a, int b) const;
    [[nodiscard]] bool fighting() const;
    [[nodiscard]] bool armed(int bot) const;
    [[nodiscard]] int done() const { return done_; }
    void set_done(int count) { done_ = count < 0 ? 0 : count; }
    [[nodiscard]] double next_at() const { return next_at_; }
    void bring_forward(double at) { next_at_ = at; }   // dev: the next event sooner
    // The next event is this one (tests, OUTLAND_DEV_STREET), if a scene suits it.
    void want(EventKind kind) { wanted_ = static_cast<int>(kind); }

    // Pure parts (tests): which event a roll brings, and what it pays.
    static EventKind pick(std::uint64_t roll, bool driving);
    static int reward(EventKind kind, std::uint64_t roll);

private:
    enum class Role : std::uint8_t { Off, Calm, Running, Fighting, GaveUp, Driving };
    bool begin(const StreetFrame& frame, const std::vector<career::CallScene>& scenes, ai::BattleRoyaleBots& bots,
               ai::BotDrivers& drivers, vehicles::VehicleSystem& cars, world::VerdaRegion& region, std::uint64_t roll);
    void finish(StreetNews& news, const std::string& said, int pay, bool counted, ai::BattleRoyaleBots& bots,
                ai::BotDrivers& drivers, vehicles::VehicleSystem& cars);
    void place(int slot, Vector3 at, float yaw, ai::BattleRoyaleBots& bots, world::VerdaRegion& region, Role role);
    void fight(int slot, ai::BattleRoyaleBots& bots);
    std::array<int, crew> bots_{-1, -1, -1};
    std::array<Role, crew> role_{};
    std::array<bool, crew> used_{};
    std::array<bool, crew> tidy_{};          // to put away once out of the player's sight
    bool kind_set_{false}, engaged_{false}, setup_{false}, robbed_{false};
    EventKind kind_{EventKind::Mugging};
    career::CallScene scene_;
    std::string car_, stale_car_, title_, detail_;
    std::vector<Vector3> bags_;
    double started_{0}, next_at_{-1}, help_from_{-1};
    int pay_{0}, taken_{0}, done_{0}, wanted_{-1};
    std::uint64_t seed_{0}, roll_{0};
};

} // namespace outland::game::street
