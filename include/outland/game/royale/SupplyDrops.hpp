#pragma once
#include <raylib.h>
#include <cstdint>
#include <functional>
#include <vector>

// Battle Royale's supply drops: when the zone marks a new circle (phases 2 to 6), a crate comes
// down on a parachute somewhere inside it - red smoke and a beam to steer by, the best loot on the
// island inside. It is announced as it leaves the plane, so everyone near (bots included) has time
// to get there: a fight worth having, every phase.
namespace outland::game::royale {

struct SupplyDrop {
    Vector3 at{};          // where it is now (the crate's foot)
    float ground{0};       // where it will land (height)
    bool landed{false};
    bool looted{false};    // someone has been at it (its loot spilled out)
    float since{0};        // seconds since it was announced
};

struct DropNews {
    bool announced{false}; // a new crate is on its way (the last one in drops())
    bool landed{false};    // one touched down (the last one landed: spill its loot there)
    Vector3 where{};
};

class SupplyDrops {
public:
    static constexpr float release_height = 240;   // metres above the ground
    static constexpr float fall_speed = 8;          // on the chute (about half a minute down)
    static constexpr int first_phase = 1, last_phase = 5;   // ZoneState::phase indices that bring one

    // A new match: `on_land` says where a crate may come down; `ground` is the height there.
    void start(std::uint64_t seed, std::function<bool(float x, float z)> on_land, std::function<float(float x, float z)> ground);
    void clear() { drops_.clear(); phase_seen_ = -1; }
    // Every frame, with the zone: a phase that marks a new circle sends a crate into it.
    DropNews update(float dt, int phase, Vector2 next_center, float next_radius);
    // The player (or a bot) at a landed crate: its loot is out. True the first time.
    bool loot(std::size_t index);

    [[nodiscard]] const std::vector<SupplyDrop>& drops() const { return drops_; }
    // The nearest landed, unlooted crate within `radius` of `feet` (-1 if none).
    [[nodiscard]] int nearest(Vector3 feet, float radius) const;

private:
    float random();
    std::vector<SupplyDrop> drops_;
    std::function<bool(float, float)> on_land_;
    std::function<float(float, float)> ground_;
    std::uint32_t seed_{0x5eed1u};
    int phase_seen_{-1};
};

// What a crate holds: the best on the island (item ids and how many).
struct CrateItem { const char* item; int quantity; };
const std::vector<CrateItem>& crate_loot(int roll);

} // namespace outland::game::royale
