#pragma once

#include "outland/world/VerdaRegion.hpp"
#include <array>
#include <functional>
#include <memory>

namespace outland::game::combat {

enum class HitKind { None, Ground, Building, Tree, Structure, Target, Npc, Vehicle, VehicleWindow, VehicleOccupant };
struct BulletHit {
    HitKind kind{HitKind::None};
    float fraction{1.0F};
    Vector3 position{};
    Vector3 normal{};
    int target{-1};
    bool headshot{false};
    int zone{0};
    float penetration{0};
    [[nodiscard]] bool hit() const { return kind != HitKind::None; }
};

struct RangeTarget {
    Vector3 center{};
    float health{100.0F};
    float reset_timer{0.0F};
};

class CombatWorld {
public:
    explicit CombatWorld(const world::VerdaRegion& region);
    [[nodiscard]] BulletHit trace_segment(Vector3 start, Vector3 end, bool actors=true, bool targets=true, bool vehicles=true) const;
    void bind_actors(std::function<BulletHit(Vector3,Vector3)> trace, std::function<void(int,float,Vector3)> damage) {
        actor_trace_=std::move(trace);actor_damage_=std::move(damage);
    }
    void bind_vehicles(std::function<BulletHit(Vector3,Vector3,bool)> trace,std::function<void(const BulletHit&,float)> damage) {vehicle_trace_=std::move(trace);vehicle_damage_=std::move(damage);}
    // Extra targets (the police training camp's pop-ups): hit as HitKind::Target with indices
    // from drill_base up; `hit` hears which, and whether it was a head shot.
    static constexpr int drill_base = 100;
    void bind_drill(std::function<BulletHit(Vector3,Vector3)> trace, std::function<void(int,bool)> hit) {
        drill_trace_=std::move(trace);drill_hit_=std::move(hit);
    }
    void damage_hit(const BulletHit& hit,float damage,Vector3 attacker);
    void damage_target(int index, float damage);
    void update(float dt, bool respawn_targets);
    void reset_targets();
    [[nodiscard]] const std::array<RangeTarget, 9>& targets() const { return targets_; }
    // The DEV training range (targets and the grey inspection cube at the origin) exists only
    // where it is wanted; downtown's main intersection is at the origin in the played modes.
    void set_training_range(bool enabled) { training_range_=enabled; }
    [[nodiscard]] bool training_range() const { return training_range_; }
    // Static geometry the segment index knows (buildings and assets with collision), for tests.
    [[nodiscard]] std::size_t indexed_entries() const;
    // Tests: trace against every building and asset (the scan the index replaces), for comparison.
    void set_exhaustive(bool on) { exhaustive_=on; }
private:
    struct SegmentIndex;
    // A uniform grid over the island's buildings and static assets, so a trace tests the few
    // near its line instead of every one (shared by copies: they look at the same region).
    std::shared_ptr<SegmentIndex> index_;
    bool training_range_{true};
    bool exhaustive_{false};
    std::function<BulletHit(Vector3,Vector3,bool)> vehicle_trace_;
    std::function<void(const BulletHit&,float)> vehicle_damage_;
    std::function<BulletHit(Vector3,Vector3)> actor_trace_;
    std::function<void(int,float,Vector3)> actor_damage_;
    std::function<BulletHit(Vector3,Vector3)> drill_trace_;
    std::function<void(int,bool)> drill_hit_;
    const world::VerdaRegion& region_;
    std::array<RangeTarget, 9> targets_{};
};

} // namespace outland::game::combat
