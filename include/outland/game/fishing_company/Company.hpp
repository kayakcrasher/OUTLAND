#pragma once
#include "outland/game/fishing/Fishing.hpp"
#include "outland/game/fishing_company/Yards.hpp"
#include <functional>
#include <string>
#include <vector>

// Working for the fishing company (docs/fishing-company.md): signing on with the boss of a yard, the
// boat they lend, putting the catch ashore and the share it pays. The rules and the words only: the
// game places the boat and the boss, keeps the holds and hands over the money.
namespace outland::game::fishing_company {

inline constexpr const char* company = "La Fiŝkompanio";   // "the fishing company"; no name given yet
inline constexpr const char* boss = "La estro";            // "the boss"; no name given yet
inline constexpr const char* boat_type = "boat_trawler";

// The crew's share of what the catch sells for, in percent (the maintainer, 2026-12-25).
struct Shares {
    int crew{30};         // no boat of their own
    int owner{45};        // owns a boat, out in the company's
    int own_boat{70};     // owns a boat, and brought the catch in with her
};
inline constexpr Shares shares{};
[[nodiscard]] constexpr int share(bool owns_boat, bool in_own_boat) {
    return !owns_boat ? shares.crew : in_own_boat ? shares.own_boat : shares.owner;
}

inline constexpr int trip_crates = 5;   // a landing this big counts as a trip (one herring does not)

// The company's ladder, by trips landed, like Verda Transporto's by loads (fewer: a trip is longer). It is what
// the story reads as "a grade" (campaign::Chapters); the shares are the same on every step.
struct FishGrade { const char* name; int trips; };
inline constexpr FishGrade fish_grades[]{{"Provfiŝisto", 0}, {"Fiŝisto", 3}, {"Sperta fiŝisto", 8}, {"Ĉeffiŝisto", 15}};
inline constexpr int fish_grade_count = static_cast<int>(sizeof(fish_grades) / sizeof(fish_grades[0]));
[[nodiscard]] constexpr int fish_grade(int trips) {
    int g = 0;
    for (int i = 0; i < fish_grade_count; ++i) if (trips >= fish_grades[i].trips) g = i;
    return g;
}

struct Boat {
    bool kept{false};     // where she was left is known
    Vector3 at{};
    float yaw{0}, health{100}, engine{100}, fuel{1};
    std::vector<fishing::Catch> hold;
    std::string vehicle;  // the one in the world (not saved: ids change)
};
struct State {
    int yard{-1};         // signed on here (-1: nowhere)
    bool rod{false};      // the company's rod has been handed over: once
    int trips{0}, crates{0};
    long long earned{0};
    Boat boat;            // the company's, on loan
};

// One hold put ashore.
struct Load {
    std::vector<fishing::Catch> fish;
    bool own_boat{false};
};
struct Landing {
    int fish{0}, crates{0};
    int sold{0};          // what the company got for it
    int pay{0};           // the player's part
    int percent{0};       // ...as a share (the best of them, if there were two boats)
    bool trip{false};
};

enum class BoatPlace { Moored, Away, Wrecked, Aboard };   // the company's boat, as the boss sees her
struct Situation {
    bool owner{false};       // the player owns a boat
    bool on_duty{false};     // in the Policio's uniform
    int fish{0};             // in the boats lying at this yard
    int pay{0};              // what they would pay
    bool catch_out{false};   // there is still a catch in the company's boat, wherever she is
    BoatPlace boat{BoatPlace::Moored};
};
enum class Do { SignOn, Unload, Fetch, Talk, Leave };
struct Choice {
    Do what;
    std::string title, detail, price;
    bool may{true};
};

class Company {
public:
    [[nodiscard]] const State& state() const { return state_; }
    [[nodiscard]] Boat& boat() { return state_.boat; }
    [[nodiscard]] bool hired() const { return state_.yard >= 0; }
    [[nodiscard]] const Yard* yard() const { return hired() ? &yards[static_cast<std::size_t>(state_.yard)] : nullptr; }

    // What can be asked of the boss of yard `at`, the likeliest first.
    [[nodiscard]] std::vector<Choice> choices(int at, const Situation& now) const;
    // "" and signed on, or why not. `rod`: the company's rod is to be handed over (the first time).
    std::string sign_on(int at, const Situation& now, bool& rod);
    // "" and out, or why not. The boat stays with the company.
    std::string leave(const Situation& now);
    // The loads sold and the player's share worked out; the caller empties the holds and pays.
    Landing land(const std::vector<Load>& loads, bool owner, const std::function<int(const fishing::Catch&)>& price);
    // The same, only reckoned.
    [[nodiscard]] static Landing reckon(const std::vector<Load>& loads, bool owner, const std::function<int(const fishing::Catch&)>& price);

    [[nodiscard]] std::string welcome(bool owner, bool rod) const;
    [[nodiscard]] static std::string receipt(const Landing& landing);
    [[nodiscard]] std::string talk(int at, const Situation& now);

    [[nodiscard]] std::string serialise() const;
    bool parse(const std::string& text);   // false (and unchanged) if it makes no sense

private:
    State state_;
    int said_{0};
};

} // namespace outland::game::fishing_company
