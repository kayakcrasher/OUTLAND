#pragma once
#include "outland/game/ai/BattleRoyaleBots.hpp"
#include "outland/net/LanProtocol.hpp"
#include <raylib.h>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace outland::world { class VerdaRegion; }
namespace outland::characters { class NpcSystem; class CharacterRegistry; }
namespace outland::game::vehicles { class VehicleSystem; }

// The other people in a LAN match, as this game sees them: each a body in NpcSystem (drawn,
// animated and hit like a bot), smoothed between the states they send, at the wheel of whichever
// car they drive. Also the host's side of the bots: snapshots of every bot and moving car for the
// clients, who mirror them instead of running their own.
namespace outland::game::lan {

struct Remote {
    std::uint8_t slot{0};
    std::string name;
    net::PlayerState state;       // the latest
    Vector3 shown{};              // smoothed feet
    float shown_yaw{0};
    double heard{0};
    bool known{false};
    int car{-1};                  // the car they are gliding (released when they stop driving)
    int fired{0};                 // shots heard since last asked (for the gunfire sound)
    std::uint8_t last_flags{0};
#ifdef OUTLAND_LAN_ONLINE
    std::string character, outfit;   // the look they picked: its body, and a texture swapped onto it
    // The car they drive, as this game has it: the island's own (the same in every game), or a
    // stand-in of the same kind and paint for one only their game has (bought, or a boat).
    std::string car_id, stand_in;
    std::uint32_t car_key{0}, stand_key{0};
    bool at_wheel{false};
    double car_wait{0};           // no room for one: the next try
#endif
};

class LanPlay {
public:
    static constexpr int body_base = 900000;   // remote players' NpcSystem bot ids: body_base + slot
    static constexpr float state_rate = 20, snapshot_rate = 10;

    void clear(characters::NpcSystem* npcs = nullptr);
    void received(std::uint8_t slot, const std::string& name, const net::PlayerState& state, double now);
    void remove(std::uint8_t slot, characters::NpcSystem& npcs, vehicles::VehicleSystem& cars, world::VerdaRegion* region = nullptr);
    // Smooth toward the latest states; bodies and cars follow.
    void update(float dt, characters::NpcSystem& npcs, const characters::CharacterRegistry* registry,
                vehicles::VehicleSystem& cars, world::VerdaRegion& region);

#ifdef OUTLAND_LAN_ONLINE
    // What each of them wears (body, outfit), as `look` says: somebody who changed is drawn anew.
    void dress(const std::function<std::pair<std::string, std::string>(std::uint8_t)>& look, characters::NpcSystem& npcs);
    // Set before update(): may this car of the island be theirs (its owner is out of it, no patrol
    // or bus needs it)? And whether they may have stand-ins (not in a Battle Royale match).
    std::function<bool(const std::string&)> claim;
    bool stand_ins{true}, name_drivers{false};
    // Whoever is at the wheel of this vehicle (nullptr: none of them).
    [[nodiscard]] const Remote* driver_of(std::string_view vehicle) const;
#endif
#ifdef OUTLAND_LAN_RIDE
    // The seats taken in `driver`'s car, a bit each: everyone's, or only of those with a slot below `below`.
    [[nodiscard]] std::uint32_t taken_seats(std::uint8_t driver, int below = 256) const;
    [[nodiscard]] const Remote* rider(std::uint8_t driver, int seat) const;
    // The nearest friend's car with its body within `reach` of `feet` (its driver; nullptr: none).
    [[nodiscard]] const Remote* car_near(Vector3 feet, float reach, const vehicles::VehicleSystem& cars, const world::VerdaRegion& region) const;
#endif

    [[nodiscard]] static bool is_remote_body(int bot) { return bot >= body_base && bot < body_base + net::max_players; }
    [[nodiscard]] static std::uint8_t slot_of(int bot) { return static_cast<std::uint8_t>(bot - body_base); }
    [[nodiscard]] const std::vector<Remote>& remotes() const { return remotes_; }
    [[nodiscard]] Remote* find(std::uint8_t slot);
    [[nodiscard]] int alive() const;
    // Where each person who fired since last asked is, and with what (their gunfire, heard here).
    std::vector<std::pair<Vector3, std::uint8_t>> take_shots();
    [[nodiscard]] std::vector<ai::OtherPlayer> others() const;
    // Names over the heads of the people in view. Those `friendly` says are on the player's side
    // show green, with how far, from any distance (through walls too).
    void draw_names(const Camera3D& camera, int width, int height, const std::function<bool(std::uint8_t)>& friendly = {}) const;

    // Host: every bot and every car that moved since the last snapshot.
    net::BotSnapshot snapshot(const ai::BattleRoyaleBots& bots, const vehicles::VehicleSystem& cars, float elapsed);
    // Client: the bots and cars as the host has them.
    void apply(const net::BotSnapshot& snapshot, ai::BattleRoyaleBots& bots, vehicles::VehicleSystem& cars,
               world::VerdaRegion& region, float dt);

private:
#ifdef OUTLAND_LAN_ONLINE
    void follow_car(Remote& r, float follow, float dt, vehicles::VehicleSystem& cars, world::VerdaRegion& region);
    void leave_car(Remote& r, vehicles::VehicleSystem& cars, world::VerdaRegion* region);
    double seconds_{0};
#endif
    std::vector<Remote> remotes_;
    std::vector<Vector3> last_cars_;          // host: where each car was at the last snapshot
    std::vector<int> mirrored_cars_;          // client: cars moved by snapshots
};

}
