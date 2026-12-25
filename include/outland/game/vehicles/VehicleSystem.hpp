#pragma once
#include "outland/game/boats/Boat.hpp"
#include "outland/game/combat/CombatWorld.hpp"
#include "outland/game/vehicles/VehicleRegistry.hpp"
#include "outland/world/VerdaRegion.hpp"
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <string_view>
namespace outland::game::vehicles {
enum class VehicleZone { Body, Window, Engine, Tire0, Tire1, Tire2, Tire3, Occupant };
struct VehicleInput {
    float throttle{}, steer{};
    bool brake{}, parking{}, horn{};
    // brake is the handbrake: it stops the car and lets the back step out (drifting).
    bool boost{};   // more power and a little more top speed, burning more fuel
};
struct VehicleRuntime {
    std::string id;
    Vector3 position{};
    float yaw{}, speed{}, steering{}, wheel_angle{}, pitch{}, roll{};
    float slip{};   // sideways velocity (m/s, + to the car's right): momentum carried through a turn
    float rough{};  // how far off the tarmac its wheels are, 0..1 (the player's vehicle; others keep to the roads)
    bool boosting{false};
    bool sleeping{true};
    float escape{0}; // metres a car that started inside an obstacle may still travel through it
    float wrecked{0}; // seconds a wreck has been out of the player's sight (towed home after tow_seconds)
    // The player's car only: its vertical speed (m/s, up +), and whether it has left the ground
    // (taken a crest too fast to follow it down).
    float climb{0};
    bool airborne{false};
    float gap{0};      // how far its springs are stretched over a crest, wheels still down (game::airtime)
    Vector3 dry{}, dry_before{};   // where it last stood on land, and some way before that (a car
    float dry_yaw{0}, dry_yaw_before{0};   // that flies into the sea is pulled out there)
    bool ashore{false};
};
struct VehicleEvents {
    bool started{}, stopped{}, door{}, horn{}, parking{}, collision{};
    float crash{}; // the player's car hit something this frame: the impact speed (m/s)
    float landed{}; // the player's car came down from a jump this frame: how hard (m/s, downward)
    bool sank{};    // the player's car flew into the sea this frame: the driver is out of it, in the
    Vector3 sank_at{};   // water here, and the car is back on land where it took off
};
// Backcountry yards keep dead cars as parts donors (marker ids "vehicle_spawn_<type>_donor_..."):
// they never run and sit on blocks where their wheels were.
inline bool parts_donor(const std::string& marker) { return marker.find("_donor_") != std::string::npos; }
// Cars on show at Aŭtovendejo Verda's lot (marker ids "vehicle_spawn_<type>_forsale_..."): nobody
// drives them off; buying one gets a car of your own.
inline bool for_sale(const std::string& marker) { return marker.find("_forsale_") != std::string::npos; }
class VehicleSystem {
  public:
    // Runtime vehicles at most (parked, driven and spawned together).
    static constexpr std::size_t max_vehicles = 360;
    // Wrecks are towed home and repaired after this long with the player this far away.
    static constexpr float tow_seconds = 90, tow_distance = 70;
    // A swimmer's feet hang this far under the surface (the player in the sea: head and shoulders out).
    static constexpr float swim_depth = 1.35F;
    explicit VehicleSystem(const VehicleRegistry &registry) : registry_(registry) {}
    [[nodiscard]] const VehicleRegistry &registry() const { return registry_; }
    bool reconcile(world::VerdaRegion &region);
    bool spawn(world::VerdaRegion &region, Vector3 near, float yaw,
               std::string_view definition = "hatchback");
    // Takes a spawned vehicle off the island (a getaway car towed). False if it is driven or not one.
    bool remove(world::VerdaRegion &region, std::string_view id);
    // The id of the vehicle the last successful spawn() made.
    [[nodiscard]] const std::string &last_spawned() const { return last_spawned_; }
    // Nearest usable vehicle whose body (not just its centre) is within `radius` of the player.
    int nearest(const world::VerdaRegion &region, Vector3 player, float radius = 2) const;
    void set_training_structure(bool solid) { training_structure_ = solid; }
    // Battle Royale: the cars on show at Aŭtovendejo Verda are anyone's to drive off (nobody sells
    // them in a fight); elsewhere they stay on the lot until bought.
    void set_showroom_open(bool open) { showroom_open_ = open; }
    [[nodiscard]] bool showroom_open() const { return showroom_open_; }
    bool enter(world::VerdaRegion &region, int index, Vector3 player);
    bool exit(world::VerdaRegion &region, Vector3 &destination, bool forced = false);
    // Feet inside a car or a truck (a game saved at the wheel) go to where its driver would get out.
    bool step_clear(world::VerdaRegion &region, Vector3 &feet) const;
    // The driven boat lies alongside a quay, jetty, breakwater or beach: where USE would step
    // ashore (false out at sea, or not in a boat).
    bool landing(const world::VerdaRegion &region, Vector3 &out) const;
    bool update(float dt, VehicleInput input, world::VerdaRegion &region, Vector3 player,
                bool paused = false);
    combat::BulletHit trace(const world::VerdaRegion &region, Vector3 start, Vector3 end,
                            bool occupants = true) const;
    void damage(world::VerdaRegion &region, const combat::BulletHit &hit, float amount);
    // A vehicle trace() passes through: the shooter's own (a roof gun over the cab, a drive-by
    // from the window - the player's rounds never hit what they are riding in). Set around that
    // shooter's shots only, so everyone else's still hit it; "" for none.
    void set_trace_ignore(std::string id) { trace_ignore_ = std::move(id); }
    [[nodiscard]] const std::string& trace_ignore() const { return trace_ignore_; }
    // Something solid in the footprint, or ground too steep to stand a vehicle on (placing one).
    bool beside(const world::VerdaRegion &region, const world::WorldAsset &asset, const VehicleDefinition &definition, Vector3 &spot) const;
    bool blocked(const world::VerdaRegion &region, Vector3 position, float yaw,
                 const VehicleDefinition &definition, float scale,
                 std::string_view ignore = {}) const;
    // Room for a vehicle of type `id` standing exactly there (nothing in the way, ground level enough).
    bool fits(const world::VerdaRegion &region, Vector3 position, float yaw, std::string_view id) const;
    // Only something solid in the footprint. A moving vehicle meets slopes as gravity and grip
    // (it slows uphill, and slides back down what is too steep for it), not as a wall; only a
    // sheer step (a kerb wall, a quay edge) stops it like one.
    bool solid(const world::VerdaRegion &region, Vector3 position, float yaw,
               const VehicleDefinition &definition, float scale,
               std::string_view ignore = {}, bool flying = false) const;
    static constexpr float gravity = 9.81F * .75F;   // the pull along a grade (softened a little)
    static constexpr float ledge = .45F;             // a rise this sheer at the bumper is a wall
    // Jumps (the player's car): gravity a little stronger than the real thing (a jump that hangs
    // reads floaty), the speed below which it never leaves the ground (m/s: about 40 km/h), and
    // the landing (m/s downward) past which it does the car harm.
    static constexpr float jump_gravity = 14.0F, jump_speed = 11.0F, hard_landing = 13.0F;
    const VehicleDefinition *definition(const world::WorldAsset &asset) const {
        return registry_.find(asset.vehicle.definition);
    }
    world::WorldAsset *asset(world::VerdaRegion &region, std::string_view id) const;
    const world::WorldAsset *asset(const world::VerdaRegion &region, std::string_view id) const;
    const std::vector<VehicleRuntime> &vehicles() const { return vehicles_; }
    const VehicleRuntime *driver() const;
    Vector3 seat(const world::VerdaRegion &region) const;
    void leave_session() {
        const bool occupied = !driver_id_.empty();
        driver_id_.clear();
        for (auto &v : vehicles_)
            v.speed = 0;
        events_.stopped |= occupied;
    }
    void begin_frame() { events_ = {}; }
    const VehicleEvents &events() const { return events_; }
    // Autopilot: a vehicle driven by someone other than the player (island life's drivers).
    // Its controls are applied every update until cleared; it never sleeps while set.
    void set_autopilot(std::string_view id, VehicleInput input) { autopilot_[std::string(id)] = input; }
    void clear_autopilot(std::string_view id) { autopilot_.erase(std::string(id)); }
    bool autopiloted(std::string_view id) const { return autopilot_.contains(id); }
    // What an autopiloted vehicle's driver is asking for (nullptr: nobody), and what the player
    // asked for at the last update (the engine's sound follows the throttle).
    const VehicleInput *autopilot(std::string_view id) const {
        const auto it = autopilot_.find(id);
        return it == autopilot_.end() ? nullptr : &it->second;
    }
    const VehicleInput &driver_input() const { return input_; }
    void clear_autopilots() { autopilot_.clear(); }
    // Pulled over (the police have a driver stopped): an autopiloted vehicle brakes and stays put
    // whatever its driver asks for, until released.
    void hold(std::string_view id, bool on) { if (on) held_.insert(std::string(id)); else held_.erase(std::string(id)); }
    bool held(std::string_view id) const { return held_.contains(id); }
    // A no-entry rule for a move (vehicle id, from, to, yaw): true refuses it, as a wall would.
    void bind_barrier(std::function<bool(std::string_view, Vector3, Vector3, float)> barrier) { barrier_ = std::move(barrier); }
    // What a car drives on at (x, z), coming from height `from`: the terrain unless something says
    // otherwise (a parking garage's decks and ramps). Unbound: the terrain.
    void bind_surface(std::function<float(Vector3, float)> surface) { surface_ = std::move(surface); }
    [[nodiscard]] float ground(Vector3 p, float from) const;
    // Off the road (grass, fields, the wild): how well a vehicle goes there, from 0 to 1 (0: on a
    // road or a paved lot). The player's vehicle loses top speed and pull there, by how much it is
    // built for it - a side-by-side barely at all, a road car more, a big rig most; bigger tyres
    // win some of it back. Unbound: everywhere is road.
    void bind_offroad(std::function<float(Vector3)> rough) { offroad_ = std::move(rough); }
    [[nodiscard]] static float offroad_pace(const VehicleDefinition &d, float wheel);
    // Index into vehicles(), or -1.
    int find(std::string_view id) const;
    // Move a vehicle to a new pose at rest (off-screen traffic, parking it home). Refused while
    // the player drives it.
    bool place(world::VerdaRegion &region, std::string_view id, Vector3 position, float yaw);
    // Kinematic driving (a bus line): someone else moves the vehicle along its path each frame,
    // with this speed and steering for the wheels; physics leaves it alone until release().
    // Kinematic vehicles can't be entered (unless set_boardable).
    bool glide(world::VerdaRegion &region, std::string_view id, Vector3 position, float yaw,
               float speed, float steering, float dt);
    // Held exactly there (a car or a boat riding a trailer: game::towing): kinematic, tilted to
    // `pitch`, and not solid to other vehicles or walls (the asset's collision off) until put
    // down again (release, and its collision back on).
    bool carry(world::VerdaRegion &region, std::string_view id, Vector3 position, float yaw, float pitch);
    // A vehicle made where it is to be carried (no room or water looked for): spawn() for a car
    // or boat that rides a trailer from the save.
    bool spawn_carried(world::VerdaRegion &region, Vector3 at, float yaw, std::string_view definition);
    void release(std::string_view id) { kinematic_.erase(std::string(id)); boardable_.erase(std::string(id)); }
    // A gliding vehicle stopped where someone can walk up to it (a rig held up in the road): its
    // door can be opened - the driver pulled out - though it is still gliding.
    void set_boardable(std::string_view id, bool on) { if (on) boardable_.insert(std::string(id)); else boardable_.erase(std::string(id)); }
    bool kinematic(std::string_view id) const { return kinematic_.contains(id); }
    void bind_occupant_damage(std::function<void(float)> damage) {
        occupant_damage_ = std::move(damage);
    }
    void bind_fuel(std::function<float(const std::string &, float)> consume) {
        fuel_hook_ = std::move(consume);
    }
    // Match-local damage/driving must not alter the persistent Explore/Creator fleet.
    std::vector<world::WorldAsset> checkpoint(const world::VerdaRegion&) const;
    void restore_checkpoint(world::VerdaRegion&, const std::vector<world::WorldAsset>&);
    void reset_match_fleet(world::VerdaRegion&);
    // Another game begins: the fleet as `original` (a checkpoint of the island before anyone played),
    // and every car an earlier game bought, was given or left about is gone.
    void restore_fleet(world::VerdaRegion&, const std::vector<world::WorldAsset>& original);
    bool save_state(const world::VerdaRegion &region, const std::string &path,
                    std::string &error) const;
    bool load_state(world::VerdaRegion &region, const std::string &path, std::string &error);
    static Vector3 world_point(Vector3 local, Vector3 origin, float yaw, float scale = 1);
    // Boats (VehicleDefinition::boat): the hull a definition makes, the water at a point for one
    // (its depth, and whether a quay, a jetty or another vehicle stands there), and where a
    // boat is on the swell (nullptr: not a boat, or not yet afloat).
    static boats::Hull hull_of(const VehicleDefinition &d, float scale);
    boats::Water water_at(const world::VerdaRegion &region, float x, float z, std::string_view self) const;
    const boats::Boat *boat(std::string_view id) const {
        const auto found = boats_.find(std::string(id));
        return found == boats_.end() ? nullptr : &found->second;
    }
    // Room for a boat there: water at least her draft deep under all of her, nothing in the way.
    bool afloat(const world::VerdaRegion &region, Vector3 position, float yaw, const VehicleDefinition &d, float scale,
                std::string_view ignore = {}) const;
    // Where a vehicle rests at (x, z): a boat on the sea, anything else on the ground.
    float rest_height(const VehicleDefinition &d, Vector3 p, float from) const;
    // The swell's clock (seconds).
    float sea_time() const { return sea_time_; }

  private:
    // One boat's step (the player's, or one bobbing at her mooring).
    bool update_boat(VehicleRuntime &v, world::WorldAsset &a, const VehicleDefinition &d, float scale,
                     const VehicleInput &controls, bool driving, float dt, const world::VerdaRegion &r);
    std::unordered_map<std::string, boats::Boat> boats_;
    float sea_time_{0};
    // The vehicle (index) whose body the footprint at `p` reaches, other than `self`; -1 none.
    int vehicle_hit(const world::VerdaRegion &r, Vector3 p, float yaw, const VehicleDefinition &d, float scale,
                    std::string_view self) const;
    bool showroom_open_{false};
    bool training_structure_{true};
    const VehicleRegistry &registry_;
    std::vector<VehicleRuntime> vehicles_;
    std::string driver_id_;
    VehicleEvents events_{};
    std::function<void(float)> occupant_damage_;
    std::string trace_ignore_;
    std::function<float(const std::string &, float)> fuel_hook_;
    std::function<float(Vector3)> offroad_;
    unsigned spawn_counter_{0};
    std::string last_spawned_;
    world::VerdaRegion *owner_{nullptr};
    // The vehicles' assets by id: pointers into the settlements' asset lists. Anything that adds
    // or erases assets elsewhere (a build, the patrol outposts) moves them, so the lists' layout
    // when it was made is kept and the index is made again when it no longer matches.
    // (Looked up by string_view without building a std::string each time.)
    struct IdHash { using is_transparent = void; std::size_t operator()(std::string_view id) const { return std::hash<std::string_view>{}(id); } };
    mutable std::unordered_map<std::string, world::WorldAsset *, IdHash, std::equal_to<>> assets_;
    mutable std::vector<std::pair<const void *, std::size_t>> asset_layout_;
    void index_assets(world::VerdaRegion &region) const;
    [[nodiscard]] bool index_current(const world::VerdaRegion &region) const;
    std::unordered_map<std::string, VehicleInput, IdHash, std::equal_to<>> autopilot_;
    VehicleInput input_{};
    std::unordered_set<std::string, IdHash, std::equal_to<>> kinematic_;
    std::unordered_set<std::string, IdHash, std::equal_to<>> held_;
    std::unordered_set<std::string, IdHash, std::equal_to<>> boardable_;
    std::function<bool(std::string_view, Vector3, Vector3, float)> barrier_;
    std::function<float(Vector3, float)> surface_;
};
} // namespace outland::game::vehicles
