#pragma once
#include <raylib.h>
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

// Driving for Verda Transporto (Explore): the trucking company at its depot in Verda City's
// industrial quarter. Anyone but a serving police officer can sign on with the boss at the depot
// door (USE, then USE again). He gives out one load at a time:
//   IMPORT       a container off the ship at Porto Luma's cargo terminal, to a town;
//   EXPORT       goods from the depot to the cargo terminal, for the ship;
//   DELIVERY     goods from the depot to a town;
//   CATTLE HAUL  a ranch's cattle (the family brings them to the corral) to the cattle quay at the
//                cargo terminal, where they are shipped and the ranch is paid;
//   SUPERMARKET  groceries from the depot (or imported, off the ship) to one of Freŝa's
//                supermarkets (world::supermarkets), unloaded at its loading bay: its shelves
//                are full again.
// Take one of the company's rigs from the yard (a box-trailer rig, or the stock-trailer rig for
// cattle), pull up at the pickup and stop: loading takes a few seconds; then the drop; then back to
// the boss, who pays for the trip and has the next load ready.
//
// The rules and the bookkeeping only: the game says where the player is and what they drive, and
// does what the events ask (call cattle to the corral, load them, ship them).
namespace outland::game::freight {

enum class HaulKind : std::uint8_t { None, Import, Export, Delivery, Cattle, Supermarket };
enum class HaulStage : std::uint8_t { None, Pickup, Deliver, Report };
const char* haul_name(HaulKind kind);

struct HaulPlace { std::string name; Vector3 point{}; int ranch{-1}; int store{-1}; };

// Where loads come from and go (on the road, where a rig pulls up).
struct HaulWorld {
    Vector3 depot{};                  // the yard road at the depot's door
    Vector3 cargo_quay{};             // the quay lane under the cranes
    Vector3 cattle_quay{};            // the quay lane beside the cattle chute
    bool terminal{false};             // the cargo terminal is there
    std::vector<HaulPlace> towns;     // drops
    std::vector<HaulPlace> ranches;   // cattle pickups (their chutes), ranch = index
    std::vector<HaulPlace> supermarkets;   // Freŝa's loading bays (on the street), store = index
};

struct Haul {
    HaulKind kind{HaulKind::None};
    HaulStage stage{HaulStage::None};
    std::string cargo;                // "machine parts", "4 head of cattle"
    std::string from_name, to_name;
    Vector3 from{}, to{};
    int ranch{-1};                    // a cattle haul's ranch
    int store{-1};                    // a supermarket load's store (world::supermarkets index)
    int head{0};                      // cattle aboard
    int pay{0};                       // the rate for the trip (the grade's rate included), before bonuses
    float work{0};                    // seconds of loading / unloading done
    // On the road with it (from loading to the drop):
    float allow{0};                   // seconds the drop is due in (from loading)
    float elapsed{0};                 // seconds since loading
    float damage{0};                  // health points the rig has lost since loading
    bool fragile{false};              // wine, electronics, furniture, olive oil, cattle: knocks count double
    bool rush{false};                 // a rush load (a senior driver's): less time, half again the pay
    std::string rig;                  // the rig carrying it, and its health a frame ago (for `damage`)
    float rig_health{-1};
    [[nodiscard]] float condition() const { return std::clamp(100.0F - damage * (fragile ? 2.0F : 1.0F), 0.0F, 100.0F); }
};

// What a finished load paid, and why (the dispatcher reads it out).
struct HaulReceipt {
    int rate{0}, paid{0};
    bool on_time{false};
    float late{0};                    // seconds past due
    float condition{100};
    int streak{0};                    // clean runs in a row, this one included
};

// Verda Transporto's grades: earned by the loads delivered, each a better rate. A senior driver
// (Sperta) is also given rush loads.
struct TruckGrade { const char* name; int trips; float rate; };
inline constexpr TruckGrade truck_grades[]{{"Provŝoforo", 0, 1.0F}, {"Ŝoforo", 5, 1.1F}, {"Sperta ŝoforo", 12, 1.2F}, {"Ĉefŝoforo", 25, 1.3F}};
[[nodiscard]] int truck_grade(int trips);

struct TruckFrame {
    float dt{0};
    double now{0};
    Vector3 player{};                 // feet
    std::string driving;              // vehicle id at the player's wheel ("" on foot)
    float speed{0};                   // its speed, m/s
    float health{100};                // its health (0-100): knocks on the road damage the cargo
};

// Diesel for the big rigs: Marnafto's diesel lanes (DIZELO, city kit civic/diesel_island.glb) in
// Verda Transporto's yard, on Porto Luma's quay and in every freight yard - the places a trucker
// passes anyway. A rig runs about range_km on a tank (a car about 25). Pull up beside a lane's
// island and stop: it fills by itself, no menu - on the company's account while you drive one of
// its rigs for it, otherwise at tank_price for a full tank.
struct Diesel {
    static constexpr float range_km = 100;
    static constexpr float reach = 12;               // the rig this close to the island's centre (on the road beside it)
    static constexpr float still = .8F;              // ...and stopped (m/s)
    static constexpr float fill_per_second = .125F;  // empty to full in 8 s
    static constexpr int tank_price = 300;           // kr for a full tank, off the company's account
    // Fills `fuel` (0..1) for `dt` seconds; `owed` carries part-kronoj between frames. Returns the
    // kronoj taken from `money` (none on the company's account; it stops when the cash runs out).
    // `tanks`: the rig's tank size against the factory's (bigger tanks take longer and cost more).
    static std::int64_t fill(float& fuel, float dt, bool company, std::int64_t& money, float& owed, float tanks = 1);
};

enum class TruckEvent : std::uint8_t { None, CallCattle, LoadCattle, ShipCattle, Loaded, Delivered };

class Trucking {
public:
    static constexpr float stop_radius = 16;     // pulled up at a pickup or drop
    static constexpr float still = 1.2F;         // ...and stopped (m/s)
    static constexpr float work_seconds = 6;     // loading or unloading
    static constexpr int base_pay = 180, head_pay = 60;
    static constexpr float pay_per_km = 120;
    static constexpr double confirm_seconds = 5;
    // The drop is due in: the straight-line distance, a fifth again for the roads, at 10 m/s, plus
    // 75 s (a rush load: 70% of that). On time pays a fifth more; late loses up to 40%, the more
    // the later. The cargo's condition takes up to half off. Clean runs (on time, 95% or better)
    // in a row add 5% each, up to 25%.
    static constexpr float due_speed = 10, due_slack = 75, rush_time = .7F, rush_rate = 1.5F;
    static constexpr float on_time_bonus = .2F, late_most = .4F, streak_step = .05F;
    static constexpr int streak_most = 5;

    // Talking to the boss at the depot door. `cop`: a serving officer (he won't hire one).
    // Returns what he says.
    std::string talk(bool cop, double now, const HaulWorld& world);
    // Each frame; what the game must do about it (CallCattle / LoadCattle / ShipCattle: then report
    // back with cattle_loaded / nothing).
    TruckEvent update(const TruckFrame& frame);
    void cattle_loaded(int head);
    // A rig of the company's that can carry this load (box trailer, or the stock trailer for cattle):
    // the yard's rigs for hire (semi_depot), and any of the island's other big rigs the player takes
    // over - the company drivers' (semi_haul), the supply and cattle rigs (semi_freight, semi_cattle).
    // They all wear the same colours, so all of them count.
    [[nodiscard]] static bool company_rig(const std::string& vehicle) { return vehicle.find("vehicle_spawn_semi_") != std::string::npos; }
    [[nodiscard]] static bool stock_rig(const std::string& vehicle) { return company_rig(vehicle) && vehicle.find("cattle") != std::string::npos; }
    [[nodiscard]] bool right_rig(const std::string& vehicle) const {
        if (!own_rig_.empty() && vehicle == own_rig_) return job_.kind != HaulKind::Cattle;   // the player's own (a box trailer)
        return company_rig(vehicle) && (job_.kind == HaulKind::Cattle) == stock_rig(vehicle);
    }
    // The player's own rig (an outlaw trucker's, from the brotherhood): it hauls box loads too.
    void set_own_rig(std::string vehicle) { own_rig_ = std::move(vehicle); }
    [[nodiscard]] const std::string& own_rig() const { return own_rig_; }

    [[nodiscard]] bool hired() const { return hired_; }
    [[nodiscard]] const Haul& job() const { return job_; }
    [[nodiscard]] Vector3 target() const;          // where to go now (the depot when reporting)
    [[nodiscard]] std::string title() const;       // "IMPORT", "CATTLE HAUL"...
    [[nodiscard]] std::string detail() const;      // what to do now
    [[nodiscard]] int trips() const { return trips_; }
    [[nodiscard]] int grade() const { return truck_grade(trips_); }
    [[nodiscard]] const char* grade_name() const { return truck_grades[grade()].name; }
    [[nodiscard]] int streak() const { return streak_; }
    [[nodiscard]] const HaulReceipt& receipt() const { return receipt_; }
    // Seconds left before the drop is due (negative: late); only meaningful while delivering.
    [[nodiscard]] float due_in() const { return job_.allow - job_.elapsed; }
    // The places loads come from and go to (for the dispatcher, who sends the next load over the
    // radio when one is delivered, and for a load restored from a save).
    void set_world(const HaulWorld& world) { world_ = world; depot_ = world.depot; }
    [[nodiscard]] std::int64_t earned() const { return earned_; }
    int take_pay() { const int p = pay_; pay_ = 0; return p; }
    [[nodiscard]] const std::string& message() const { return message_; }
    [[nodiscard]] float message_time() const { return message_time_; }
    void quit() { hired_ = false; job_ = {}; }
    // The supermarket a load was just delivered to (its shelves to fill), once; -1 for none.
    int take_stocked() { const int s = stocked_; stocked_ = -1; return s; }

    void seed(std::uint64_t value) { rng_ = (value ^ 0x51ed270b2a1f7c3dULL) | 1; }
    [[nodiscard]] std::string serialise() const;
    bool parse(const std::string& text);

private:
    Haul next_job(const HaulWorld& world, Vector3 start);
    Haul next_job(const HaulWorld& world) { return next_job(world, world.depot); }
    int settle(Vector3 here);   // a load delivered: work out the pay, start the next
    float random();
    void say(std::string text, float seconds = 4) { message_ = std::move(text); message_time_ = seconds; }

    bool hired_{false};
    std::string own_rig_;
    int trips_{0};
    std::int64_t earned_{0};
    Haul job_;
    Vector3 depot_{};
    int pay_{0};
    double offer_until_{-1};
    bool offer_quit_{false};
    std::uint64_t rng_{0x2545f4914f6cdd1dULL};
    std::string message_;
    float message_time_{0};
    float nag_{0};                    // seconds before the next "wrong rig" reminder
    int cattle_tries_{0};             // waiting at the corral for the family
    bool call_pending_{false};        // the family to be told to bring cattle to the corral
    HaulWorld world_;
    int streak_{0};
    HaulReceipt receipt_;
    int stocked_{-1};
};

} // namespace outland::game::freight
