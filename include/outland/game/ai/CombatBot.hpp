#pragma once
#include "outland/game/combat/WeaponDefinition.hpp"
#include "outland/world/navigation/NavGrid.hpp"
#include <raylib.h>
#include <cstdint>
#include <functional>
#include <vector>

// Battle Royale combat intelligence. A CombatBot is a tactical brain: it perceives other combatants
// only through sight (field of view + line of sight) and sound, remembers where it last saw them,
// and chooses between engaging, taking cover, reloading, healing, pushing, flanking, retreating,
// investigating and roaming. It never reads positions it has not perceived.
//
// Difficulty changes how fast and how well a bot thinks and shoots - reaction time, aim error and
// settle, decision rate and quality, aggression - never its health, damage, ammunition or knowledge.
namespace outland::game::ai {

enum class BotLevel : std::uint8_t { Easy, Medium, Hard };
const char* bot_level_name(BotLevel level);

struct BotDifficulty {
    float reaction{.55F};          // seconds of continuous sight before a new enemy is acted on
    float aim_error_deg{3.5F};     // spread when first aiming at a target
    float aim_floor_deg{.9F};      // best spread after settling
    float settle_seconds{1.2F};    // tracking time from first error to floor
    float decision_interval{.4F};  // seconds between tactical decisions
    float decision_quality{.8F};   // chance of picking the best-scored option (else the runner-up)
    float aggression{.5F};         // 0 cautious .. 1 reckless
    float view_distance{170};      // metres; sight still needs a clear line
    float fov_deg{120};
    float hearing_scale{1};
    bool lead_targets{false};      // aim ahead of moving targets
};
BotDifficulty bot_difficulty(BotLevel level);

// Everything that fights: the player and every bot. Positions are feet.
struct BotAgent {
    int id{0};
    Vector3 position{}, velocity{};
    bool alive{true};
};
struct BotSound { Vector3 position{}; float radius{0}; int source{-1}; };
struct BotShot { int shooter{0}; Vector3 origin{}, direction{}; float damage{0}; combat::WeaponId weapon{}; };
// A frag grenade a bot lobbed: from its hand with this velocity (the owner flies it).
struct BotThrow { int thrower{0}; Vector3 origin{}, velocity{}; };

struct BotEnvironment {
    std::function<bool(Vector3, Vector3)> line_of_sight;       // eye to eye, true if clear
    std::function<Vector3(Vector3 from, Vector3 to)> move;     // collision-resolved walk, returns feet
    world::navigation::PathFinder find_path;                   // optional routes through doors, stairs, round buildings
    // Who this bot fights (self, other). Unset: everyone (Battle Royale). Set (the Mafio crews):
    // others are ignored, and only their sounds are listened to.
    std::function<bool(int, int)> hostile;
};

enum class BotIntent : std::uint8_t { Roam, Investigate, Engage, TakeCover, Reload, Heal, Push, Flank, Retreat, Dead };
const char* bot_intent_name(BotIntent intent);

struct BotContact {
    int agent{-1};
    Vector3 last_seen{}, velocity{};
    double seen_at{-1e9}, checked_at{-1e9};
    bool visible{false};
    float awareness{0};   // 0..1; reaches 1 after the reaction time of continuous sight
    float tracking{0};    // seconds of steady aim on this contact
};

class CombatBot {
public:
    CombatBot(int id, BotLevel level, combat::WeaponId weapon, std::uint64_t seed);

    // One frame. `agents` includes this bot (ignored) and the player. Shots fired are appended.
    void tick(float dt, double now, const std::vector<BotAgent>& agents, const std::vector<BotSound>& sounds,
              const BotEnvironment& environment, std::vector<BotShot>& shots);
    // Damage taken (applied to health by the owner); the bot now knows roughly where it came from.
    void on_damage(float amount, Vector3 from, double now);
    // One of this bot's shots connected; confident bots press the advantage.
    void on_hit_given(double now) { last_hit_given_at_ = now; }

    int id() const { return id_; }
    BotLevel level() const { return level_; }
    const BotDifficulty& difficulty() const { return difficulty_; }
    BotIntent intent() const { return intent_; }
    Vector3 position() const { return position_; }
    void set_position(Vector3 feet) { position_ = feet; }
    Vector3 velocity() const { return velocity_; }
    float yaw() const { return yaw_; }
    void set_yaw(float degrees) { yaw_ = degrees; }
    float health() const { return health_; }
    void set_health(float health) { health_ = health; }
    bool alive() const { return health_ > 0; }
    bool moving() const { return moving_; }
    bool reloading() const { return reload_left_ > 0; }
    bool healing() const { return heal_left_ > 0; }
    int loaded() const { return loaded_; }
    int reserve() const { return reserve_; }
    int medkits() const { return medkits_; }
    void give_medkits(int count) { medkits_ += count; }
    // Frag grenades (Battle Royale bots only; nobody else carries them). A bot lobs one at an enemy
    // it was fighting who has just ducked out of sight behind cover, 9-32 m away, no more often
    // than every `grenade_cooldown` s. The throw is read once with take_throw().
    int grenades() const { return grenades_; }
    void give_grenades(int count) { grenades_ = count > 0 ? grenades_ + count : grenades_; }
    bool take_throw(BotThrow& out) { if (!throw_pending_) return false; out = throw_; throw_pending_ = false; return true; }
    static constexpr float grenade_min_range = 9, grenade_max_range = 32, grenade_cooldown = 12;
    // The lob that lands a grenade (gravity 9.81) from `from` on `to`: the launch velocity, false if
    // it is beyond a throw (speed over `max_speed` at both a low and a high arc).
    static bool lob(Vector3 from, Vector3 to, float max_speed, Vector3& velocity);
    combat::WeaponId weapon() const { return weapon_; }
    Vector3 destination() const { return destination_; }
    const world::navigation::PathFollower& follower() const { return follower_; }
    const BotContact* target() const;
    const std::vector<BotContact>& contacts() const { return contacts_; }
    void set_roam_center(Vector3 center, float radius) { roam_center_ = center; roam_radius_ = radius; }
    // Moved by a script while asleep (a calm townsperson walking their day): stands at `feet`
    // facing `yaw`, with the velocity that implies, so the body walks or stands still.
    void puppet(Vector3 feet, float yaw, float dt) {
        previous_ = position_;
        velocity_ = dt > 0 ? Vector3{(feet.x - position_.x) / dt, (feet.y - position_.y) / dt, (feet.z - position_.z) / dt} : Vector3{};
        moving_ = dt > 0 && (velocity_.x * velocity_.x + velocity_.z * velocity_.z) > .04F;
        position_ = feet;
        yaw_ = yaw;
        has_destination_ = false;
    }

    static constexpr float eye_height = 1.55F;
    static constexpr float walk_speed = 2.2F, run_speed = 4.6F; // same for every difficulty
    static constexpr float heal_seconds = 4.0F, heal_amount = 45.0F;

private:
    float random();
    void perceive(float dt, double now, const std::vector<BotAgent>& agents, const std::vector<BotSound>& sounds, const BotEnvironment& environment);
    void decide(double now, const BotEnvironment& environment);
    bool find_cover(Vector3 threat, const BotEnvironment& environment, Vector3& out);
    bool find_flank(Vector3 threat, const BotEnvironment& environment, Vector3& out);
    void act(float dt, double now, const BotEnvironment& environment, std::vector<BotShot>& shots);
    void consider_grenade(double now);
    float preferred_range() const;
    float effective_range() const;

    int id_;
    BotLevel level_;
    BotDifficulty difficulty_;
    combat::WeaponId weapon_;
    std::uint64_t rng_;
    Vector3 position_{}, previous_{}, velocity_{}, destination_{};
    float yaw_{0}, health_{100};
    BotIntent intent_{BotIntent::Roam};
    std::vector<BotContact> contacts_;
    int target_{-1};
    bool moving_{false}, has_destination_{false}, sound_pending_{false};
    Vector3 heard_{};
    double last_damage_at_{-1e9}, last_hit_given_at_{-1e9}, decided_at_{-1e9}, intent_since_{0}, flank_searched_at_{-1e9};
    Vector3 damage_from_{};
    float decision_clock_{0}, stuck_time_{0};
    int loaded_{0}, reserve_{0}, medkits_{1}, burst_{0}, grenades_{0};
    double grenade_at_{-1e9};
    bool throw_pending_{false};
    BotThrow throw_{};
    float cooldown_{0}, reload_left_{0}, heal_left_{0};
    world::navigation::PathFollower follower_;
    bool repathed_{false};
    Vector3 roam_center_{};
    float roam_radius_{120};
};
}
