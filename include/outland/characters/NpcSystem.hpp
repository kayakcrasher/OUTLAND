#pragma once
#include "outland/characters/NpcBehavior.hpp"
#include <array>
#include <string>
#include <vector>
namespace outland::world { class VerdaRegion; }
namespace outland::characters {
struct NpcInstance {
    std::string spawn_key, character_id;
    Vector3 position{}, spawn_position{}, waypoint{}, threat_position{};
    float yaw_degrees{0}, spawn_yaw{0}, health{100};
    CharacterPool pool{CharacterPool::Civilian};
    NpcState state{NpcState::Idle};
    bool active{false}, visible{false};
    bool hidden{false};              // a bot at the wheel: not drawn, not hit (the car is)
    float state_time{0}, decision_clock{0}, reaction_clock{0}, threat_timer{0}, attack_clock{0};
    std::uint64_t random_state{1};
    AnimationController animation;
    world::navigation::PathFollower follower; // route to the current trip or chase target
    float stuck_time{0};
    // Net progress toward the navigation goal: sliding to and fro along a wall moves the body
    // without getting it anywhere, which per-step stuck checks miss.
    Vector3 progress_goal{};
    float progress_best{0}, progress_clock{0};
    Vector3 animated_position{}; // where the body was last animated; gives gait ground speed
    bool animated{false};
    // Life-driven actors: owned by game::life, kept across marker reconciliation.
    int resident{-1};
    bool mirrored{false};   // LAN: another player's game runs this body (set_resident); this one only shows it
    bool directed{false}, travelling{false}, hurry{false};
    float anchor_radius{6}, idle_hold{1};
    // Battle Royale bodies: driven by game::ai, never ticked by NpcBehavior.
    int bot{-1};
    int weapon{-1}; // what the body carries (game::combat::WeaponId), -1 nothing
    // Police officers never flee gunfire; armed officers pursue the player and shoot (game::law).
    bool police{false}, armed{false}, fired{false};
    Vector3 shot_at{};
};
struct ResidentSpawn {
    int resident{-1};
    std::string character_id;
    CharacterPool pool{CharacterPool::Civilian};
    Vector3 position{}, anchor{};
    float yaw_degrees{0}, health{100}, anchor_radius{2};
    bool police{false};
};
struct NpcHit {
    int actor{-1}; float fraction{1}; Vector3 position{}, normal{}; bool headshot{false};
    bool legs{false}; // below the hips: leg hits do less damage
};
struct NpcShot { Vector3 from{}, to{}; bool hit{false}; int resident{-1}; };
struct NpcEvents { float player_damage{0}; int attacks{0}; std::vector<NpcShot> shots; Vector3 player_damage_from{}; };
class NpcSystem {
public:
    NpcSystem();
    void reconcile(const world::VerdaRegion& region,const CharacterRegistry& registry);
    void reset_session();
    void configure(CharacterPool category,NpcTuning tuning);
    const NpcTuning& tuning(CharacterPool category) const;
    void update(float dt,const NpcContext& context,const world::VerdaRegion& region);
    bool damage(std::size_t actor,float amount,Vector3 attacker);
    NpcHit trace_segment(Vector3 start,Vector3 end) const;
    std::size_t spawn_resident(const ResidentSpawn& spawn);
    bool despawn_resident(int resident);
    int find_resident(int resident) const;
    // Moves the schedule anchor; Idle/Wander actors walk there, threat states are untouched.
    void direct_resident(int resident,Vector3 anchor,float radius,bool hurry);
    // Armed officers chase and shoot the player; disarming returns them to their anchor.
    void arm_resident(int resident,bool armed);
    // LAN play (game::lan::LanPeople): a body another game runs - no mind of its own, only shown,
    // animated and hit. set_resident: where that game has it.
    void set_mirrored(int resident,bool mirrored);
    void set_resident(int resident,Vector3 position,float yaw_degrees,float health,NpcState state,bool armed);
    // Steady nerves (paramedics at work): a fleeing resident forgets the threat and goes back to
    // their anchor.
    void calm_resident(int resident);
    // Bot bodies are puppets: game::ai owns their brain, health and position; the system only
    // draws them, animates them and lets bullets find them.
    std::size_t spawn_bot(int bot,const std::string& character_id,Vector3 position,float yaw_degrees);
    int find_bot(int bot) const;
    void set_bot(int bot,Vector3 position,float yaw_degrees,float health,NpcState state);
    void set_bot_weapon(int bot,int weapon);
    void set_bot_hidden(int bot,bool hidden);
    bool despawn_bot(int bot);
    void clear_bots();
    // Routes for NPCs travelling or chasing; without one they walk straight (and slide on walls).
    void set_path_finder(world::navigation::PathFinder finder) { path_finder_=std::move(finder); }
    const NpcEvents& events() const { return events_; }
    const std::vector<NpcInstance>& actors() const { return actors_; }
private:
    std::array<NpcTuning,5> tuning_{};
    std::vector<NpcInstance> actors_;
    NpcEvents events_;
    float player_threat_timer_{0};
    std::uint64_t heard_up_to_{0};
    world::navigation::PathFinder path_finder_;
    double clock_{0};
    void hear(const game::sound::SoundBus& sounds);
};
}
