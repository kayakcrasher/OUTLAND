#pragma once
// Fiŝkaptado: fishing from the shore (docs/fishing.md). The rules only - no drawing, no input
// devices, no world queries: the game feeds it what the player presses, where the float landed
// and the hour, and draws what it says (the rod's angle and bend, the float, the line).
//
// The round: take the rod out at the water's edge; hold FIRE to wind up the cast and let go to
// throw (the longer the wind-up, the further it goes); the float lands and you wait; when it dips,
// press FIRE to strike; then the fight - hold FIRE to reel, let go when the line is near breaking,
// reel again when the fish tires. Land it and it goes in the bag. Bait brings bites sooner and
// bigger fish.
#include <array>
#include <cstdint>
#include <random>
#include <string>

namespace outland::game::fishing {

// The fish (docs/fishing.md). The first four are the shore's; then more of the shore's, the open
// sea's (from a boat) and the deep sea's (from a boat far out). New ones go at the end: the save's
// journal and the items keep their order. Omaro (lobster) comes from pots, later.
enum class Species : std::uint8_t {
    Skombro, Haringo, Moruo, Angilo,
    Sardino, Marlupo, Orbremo, Polpo,
    Barakudo, Diablofiso, Blusarko, Tinuso, Glavfiso, Sunfiso,
    Count
};
constexpr std::size_t species_count = static_cast<std::size_t>(Species::Count);
struct SpeciesInfo {
    Species id;
    const char* item;      // its inventory item (items.tsv)
    const char* name;      // Esperanto
    const char* english;
    float min_kg, max_kg;
    float fight;           // how hard it pulls, 0..1 (a big one of its kind pulls hardest)
    float heavy{0};        // 0..1: a big-game fish - its runs take more line, it comes in slower
};
const SpeciesInfo& info(Species species);
// Which species an inventory item is, if it is a fish.
bool species_of_item(const std::string& item, Species& out);

// The water the float is in: the harbours (quays and jetties), rocks (the breakwater, a rocky
// shore), off a beach; from a boat, the open sea (out past the shore's water) or the deep sea (far
// out, where the big ones are).
enum class Water : std::uint8_t { Harbour, Rocks, Beach, Open, Deep };
// From a boat this far off the land (metres) it is the open sea; this far, the deep sea.
constexpr float open_sea_from = 120, deep_sea_from = 400;
// How much line the reel holds: a shore cast's, or a boat rod's (more for the big ones).
float line_capacity(Water water);
const char* water_name(Water water);
// Night: the eels come out.
constexpr bool night(int hour) { return hour < 6 || hour >= 20; }
// Each species' chance (weights, summing to 100) in this water at this hour.
std::array<int, species_count> weights(Water water, int hour);

// A boat's fish hold (docs/fishing.md): every catch from a boat goes in it first (then the bag).
// Room is counted in crates: a rowing boat's few, a dinghy's more, a trawler's many; a fish takes
// one crate, a big one more (a tuna, a swordfish or a shark six, the sunfish ten).
int hold_room(float boat_length);
int hold_space(Species species);

enum class Stage : std::uint8_t {
    Off,        // the rod is away
    Ready,      // rod out, nothing cast
    Winding,    // FIRE held: winding up the cast
    Casting,    // the throw (the rod comes over)
    Flying,     // the float in the air
    Waiting,    // the float on the water
    Bite,       // the float dips: strike now
    Fight,      // hooked
    Landed,     // holding up the catch
    Lost        // it got away, or the line broke, or the cast came to nothing
};

struct Input {
    bool fire_down{false};      // FIRE held this frame
    bool fire_pressed{false};   // FIRE went down this frame
};

struct Catch {
    Species species{Species::Skombro};
    float kg{0};
    bool trophy{false};   // in the top tenth of its kind's sizes: bragging rights
};

// What happened this frame (at most one thing).
enum class Event : std::uint8_t {
    None,
    Cast,       // the throw left the hands: the caller spends a bait if `baited()`
    Splash,     // the float landed: the caller checks it is water (else call `fail`)
    Bite,       // the float dips
    Hooked,     // struck in time: the fight is on
    Missed,     // too slow: it stole the bait, the float is back up
    Snapped,    // the line broke under the tension
    Escaped,    // the line went slack too long and it threw the hook
    Landed      // in the hand: `last_catch()`
};
const char* event_text(Event event);

class Session {
public:
    // Rod out / away.
    void start();
    void stop();
    bool active() const { return stage_ != Stage::Off; }
    static constexpr float strike_window = 1.0F;
    float strike_remaining() const { return stage_ == Stage::Bite ? 1.0F - time_ / strike_window : 0.0F; }
    float preview_distance() const { return reach(power_ < .15F ? .15F : power_); }
    Stage stage() const { return stage_; }

    // One frame. `water` and `hour` decide what bites; `bait` whether the player has bait for the
    // next cast (spent on the Cast event).
    Event update(float dt, const Input& input, Water water, int hour, bool bait, std::mt19937& rng);
    // The cast came to nothing (it landed on dry ground, say): reel in and start again.
    void fail(const char* why);
    const std::string& note() const { return note_; }

    // Winding: 0..1, how far the cast will go.
    float power() const { return power_; }
    // How far out the float lands (metres from the caster), from the power.
    static float reach(float power) { return 6.0F + 22.0F * power; }
    float cast_distance() const { return cast_distance_; }
    // The float's flight 0..1 (Flying), its distance out now (the fight brings it in).
    float flight() const { return flight_; }
    float line_out() const { return line_out_; }
    // The fight: line tension 0..1 (1 breaks it), whether the fish is running.
    float tension() const { return tension_; }
    bool running() const { return running_; }
    // How spent the fish is, 0..1: a long fight wears a big one down (shorter runs, longer rests).
    float tired() const { return tired_; }
    // The float's dip under the surface (metres, Bite and Fight).
    float dip() const { return dip_; }
    bool baited() const { return baited_; }

    // For the body: the rod's angle above the horizontal in front (radians; past pi/2 it points
    // back over the shoulder), how much it bends (0..1), the reel handle's turn (radians).
    float rod_angle() const { return rod_angle_; }
    float rod_bend() const { return bend_; }
    float crank() const { return crank_; }

    const Catch& last_catch() const { return catch_; }
    // Seconds in the current stage.
    float time() const { return time_; }

private:
    void enter(Stage stage);
    Stage stage_{Stage::Off};
    float time_{0}, power_{0}, cast_distance_{0}, flight_{0}, line_out_{0};
    float wait_{0}, tension_{0}, slack_{0}, over_{0}, run_left_{0}, calm_left_{0};
    float strength_{0}, dip_{0}, rod_angle_{.55F}, bend_{0}, crank_{0}, wind_from_{.55F};
    float heavy_{0}, capacity_{34}, tired_{0}, run_age_{0};
    bool running_{false}, baited_{false};
    Catch catch_;
    std::string note_;
};

// Bragging rights: the most of each kind and the biggest one.
struct Journal {
    std::array<int, species_count> count{};
    std::array<float, species_count> best_kg{};
    int trophies{0};
    // Records a catch; true if it is the biggest of its kind yet.
    bool record(const Catch& fish);
    std::string serialise() const;
    bool parse(const std::string& text);
};

}  // namespace outland::game::fishing
