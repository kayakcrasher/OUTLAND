#pragma once
#include <raylib.h>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace outland::world { class VerdaRegion; }
namespace outland::world::boat_ramps { struct Ramp; }
namespace outland::game::vehicles { class VehicleSystem; }

// Verda Rimorko (docs/trailers.md): the player's trailer, towed on the ball behind a pickup (or a
// van, a flatbed, an estate, a side-by-side). It carries one boat (a rowing boat or a dinghy, her
// keel on the bunks) or one car (wheels on the deck). Dropped, it stands on its jack where it was
// left; back the tow ball up to its coupler to hitch it again.
//   - Loading a car: drive it up to the back of the trailer (hitched or dropped), stop, press HITCH.
//   - Unloading: USE beside the trailer: the car or boat comes off the back onto the ground.
//   - At a boat ramp (world::boat_ramps): back the trailer down the slipway and press HITCH - the
//     boat slides off into the water. Bring a boat to the slipway's foot with your empty trailer on
//     the slipway, stop, and press HITCH: she is winched back on.
// The trailer itself is drawn, not a vehicle; what it carries stays a vehicle, held on the deck
// (VehicleSystem::carry), not solid to the tow behind which it rides.
namespace outland::game::towing {

inline constexpr const char* model = "assets/verda/vehicles/runtime/trailer_tow.glb";
inline constexpr std::string_view name = "Verda Rimorko";
// Geometry (tools/generate_ranch_models.py trailer_tow; keep in step), from the trailer's
// centre (its model's origin, on the ground under the middle of the deck):
inline constexpr float coupler = 4.6F;            // the coupler, ahead (+z)
inline constexpr float axles = -1.0F;             // the tandem's middle
inline constexpr float coupler_to_axles = coupler - axles;
inline constexpr float ball_height = .5F;         // the coupler (and a tow ball) off the ground
inline constexpr float deck = .74F;               // the deck's top
inline constexpr float bunks = .9F;               // the bunks' top (a boat's keel)
inline constexpr float deck_front = 3.2F, deck_back = -3.6F;
inline constexpr float car_middle = -.2F, boat_middle = -.6F;   // where the cargo's centre rides
inline constexpr float longest_car = 6.4F, longest_boat = 5.0F, widest = 2.6F;
inline constexpr int price = 3500;                // at the Boatfarejo, alone or with a boat
inline constexpr std::size_t max_trailers = 4;
inline constexpr float hitch_reach = 1.8F;        // ball to coupler
inline constexpr float hitch_angle = 50;          // the tow and the trailer lined up within this
inline constexpr float max_fold = 80;             // never jack-knifed further (degrees)
inline constexpr float load_reach = 4.5F;         // a car's front this near the trailer's back

// The vehicles with a tow ball.
[[nodiscard]] bool can_tow(std::string_view definition);
// The tow ball behind a vehicle `length` long (local z from its centre).
[[nodiscard]] inline float ball(float length) { return -(length * .5F + .35F); }
// What the trailer takes: a boat up to longest_boat, a car up to longest_car (not a big rig, a bus).
[[nodiscard]] bool fits(bool boat, float length, float width);

struct Trailer {
    Vector3 coupler{};        // the coupler (y: ball_height over the ground under it)
    Vector3 axles{};          // the tandem's middle (y: the ground under it)
    std::string tow;          // the vehicle it's hitched to ("" dropped, on its jack)
    std::string cargo;        // the vehicle aboard ("" empty)
    bool boat{false};         // ...a boat, on the bunks
};
struct Pose { Vector3 centre{}; float yaw{0}, pitch{0}; };
[[nodiscard]] Pose pose(const Trailer& t);
// The tandem trails `ball_point` (the coupler goes there): pulled along the line between them,
// never folded more than max_fold from `forward` (the tow's heading).
void trail(Trailer& t, Vector3 ball_point, Vector3 forward);
// Where the cargo rides and how it sits: a car's wheels on the deck; a boat `lift` metres over the
// bunks (her position over her keel).
void cargo_place(const Trailer& t, bool boat, float lift, Vector3& at, float& yaw, float& pitch);
// The point behind the trailer's back (`behind` metres), along its line, on its ground.
[[nodiscard]] Vector3 behind(const Trailer& t, float behind);

// A save line (one of the economy's car lines): "trailer cx cy cz ax ay az [definition x y z]".
// The cargo is matched on load to the owned car of that kind standing at that point.
[[nodiscard]] std::string serialise(const Trailer& t, std::string_view cargo_definition, Vector3 cargo_at);
bool parse(std::string_view text, Trailer& out, std::string& cargo_definition, Vector3& cargo_at);
[[nodiscard]] inline bool is_trailer_line(std::string_view text) { return text.starts_with("trailer "); }

class Towing {
public:
    [[nodiscard]] std::vector<Trailer>& trailers() { return trailers_; }
    [[nodiscard]] const std::vector<Trailer>& trailers() const { return trailers_; }
    bool add(const Trailer& t);
    void clear() { trailers_.clear(); }
    // Each hitched trailer behind its tow (dropped where its tow went missing), each cargo held on
    // its deck (and set down, a trailer gone or its cargo driven off).
    void follow(world::VerdaRegion& region, vehicles::VehicleSystem& cars);
    [[nodiscard]] int hitched_to(std::string_view vehicle) const;
    // The trailer carrying `vehicle` (-1).
    [[nodiscard]] int carrying(std::string_view vehicle) const;
    // The dropped trailer the vehicle's ball is at, lined up (-1); `why` says what's wrong when one
    // is near but not ready.
    [[nodiscard]] int hitchable(const world::VerdaRegion& region, const vehicles::VehicleSystem& cars, std::string_view vehicle,
                                std::string* why = nullptr) const;
    // Drops the vehicle's trailer, or hitches the one at its ball. What happened, for the screen ("" nothing to do).
    std::string drop_or_hitch(const world::VerdaRegion& region, const vehicles::VehicleSystem& cars, std::string_view vehicle);
    // The empty trailer whose back the vehicle (stopped, behind it, facing it) is up against (-1).
    [[nodiscard]] int loadable(const world::VerdaRegion& region, const vehicles::VehicleSystem& cars, std::string_view vehicle) const;
    // The vehicle onto trailer `i`'s deck (or bunks). What happened.
    std::string load(world::VerdaRegion& region, vehicles::VehicleSystem& cars, int i, std::string_view vehicle);
    // Trailer `i`'s cargo off the back onto the ground behind it. False if there's no room.
    bool unload(world::VerdaRegion& region, vehicles::VehicleSystem& cars, int i);
    // At a ramp: trailer `i`'s boat off into the water at its foot. False if she can't go (no boat,
    // the trailer not on the slipway, or no room in the water).
    bool launch(world::VerdaRegion& region, vehicles::VehicleSystem& cars, int i, const world::boat_ramps::Ramp& ramp);
    // The empty trailer standing on `ramp`'s slipway (-1).
    [[nodiscard]] int on_ramp(const world::boat_ramps::Ramp& ramp) const;
    // The trailer whose middle is nearest `p` within `radius` (-1).
    [[nodiscard]] int nearest(Vector3 p, float radius) const;

private:
    std::vector<Trailer> trailers_;
};

} // namespace outland::game::towing
