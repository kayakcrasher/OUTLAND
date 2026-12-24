#pragma once
#include "outland/game/fishing/Fishing.hpp"
#include <raylib.h>
#include <array>
#include <cstdint>
#include <string>

// La Granda Forfluo, "the great flush" (docs/aquarium.md): the night the sea-water valve behind
// Akvario de Suda Haveno failed open, every tank drained down the pipe to the sea and the fish went
// with it. Twenty-two of them - a school counts as one - are out there now, round the island's
// harbours and rocks, off its shores, and far out in the deep. Find each and net it (USE when it's
// within reach, from the quay, swimming, or from a boat), keep it in the live well, and bring it home
// to the family at the desk; it goes back in its tank.
//
// The rules only: where the fish are, what's found, carried and home, the reward, and the save
// line. The Renderer draws them and asks.
namespace outland::game::aquarium {

using fishing::Species;

// Where a lost fish was carried, and how you'd reach it.
enum class Reach : std::uint8_t { Quay, Shore, Open, Deep };

struct Lost {
    Species species;
    int tank;              // world::aquarium::tanks index it goes home to
    Vector3 at;            // where it swims (x, z; y: the sea's surface)
    Reach reach;
    const char* where;     // a hint, as the family heard it
};
inline constexpr std::size_t lost_count = 22;
extern const std::array<Lost, lost_count> lost;

// How many swim together for one of these (a school of sardines is one find).
int school(Species species);
// The circle on the map where it was seen (it's somewhere inside): centre and radius.
Vector3 seen_centre(std::size_t index);
float seen_radius(std::size_t index);
// Within this of it (feet or hull, flat distance) it can be netted.
float net_reach(Reach reach);
// Netting the deep and open sea's big ones needs a boat under you.
inline bool needs_boat(Reach reach) { return reach == Reach::Deep || reach == Reach::Open; }
// What bringing one home pays (the family's thanks), and the bonus for the last.
std::int64_t reward(Species species);
inline constexpr std::int64_t all_home_bonus = 10000;

enum class State : std::uint8_t { Lost, Carried, Home };

class Hunt {
public:
    // The family told you (the map shows where each was seen).
    [[nodiscard]] bool started() const { return started_; }
    void start() { started_ = true; }
    [[nodiscard]] State state(std::size_t i) const { return states_[i]; }
    // Net it: it goes in the live well (false if it isn't lost any more).
    bool net(std::size_t i);
    [[nodiscard]] int carried() const;
    [[nodiscard]] int home() const;
    [[nodiscard]] bool done() const { return home() == static_cast<int>(lost_count); }
    // Bring the live well's fish home: what it pays (all of them home at last: the bonus too).
    std::int64_t deliver();
    // How many of a tank's lost fish are home (drawn swimming in it).
    [[nodiscard]] int home_in(int tank) const;
    // The lost fish nearest `p` still lost (index), within `radius` of it, else -1.
    [[nodiscard]] int nearest_lost(Vector3 p, float radius) const;

    // The save line ("" when nothing's happened yet); parse refuses anything malformed.
    [[nodiscard]] std::string serialise() const;
    bool parse(const std::string& text);

private:
    bool started_{false};
    std::array<State, lost_count> states_{};
};

} // namespace outland::game::aquarium
