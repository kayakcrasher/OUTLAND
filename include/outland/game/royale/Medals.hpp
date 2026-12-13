#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Battle Royale's medals and the player's record across matches.
//
// In a match, kills earn medals as they happen (FIRST BLOOD, DOUBLE KILL, a long shot, a kill on
// the edge of death...), each called out on screen. At the end the match is added to the record
// (matches, wins, top tens, kills, the best of each) and to the player's level: experience for
// every kill, medal and place, a win worth most. A new best is called out on the result screen.
namespace outland::game::royale {

struct Medal {
    std::string name;      // "DOUBLE KILL"
    int xp{0};
};

// One match, as it goes.
class MatchTally {
public:
    static constexpr float chain_seconds = 4.5F;    // kills this close together are one multi-kill
    static constexpr float long_shot = 150;         // metres: a SHARPSHOOTER kill
    static constexpr float close_call = 20;         // health: a kill at or below it is a CLOSE CALL

    // The player killed someone: when (match seconds), how far away, with how much health left.
    // Returns the medals it earned (to call out), in order.
    std::vector<Medal> kill(double at, float distance, float health, bool first_of_match);

    [[nodiscard]] int kills() const { return kills_; }
    [[nodiscard]] float longest() const { return longest_; }
    [[nodiscard]] int best_chain() const { return best_chain_; }
    [[nodiscard]] const std::vector<Medal>& medals() const { return medals_; }

private:
    int kills_{0}, chain_{0}, best_chain_{0};
    double last_kill_{-1e9};
    float longest_{0};
    std::vector<Medal> medals_;
};

// What a match was worth, and what it changed.
struct MatchReport {
    int xp{0};                          // experience earned
    int level_before{1}, level_after{1};
    std::vector<std::string> bests;     // "MOST KILLS: 7", "LONGEST KILL: 212 m", "FIRST WIN"
    std::vector<std::string> lines;     // how the xp was made ("7 kills  +700")
};

// The player's Battle Royale record (saved beside the Battle Royale profile).
struct Record {
    int matches{0}, wins{0}, top_tens{0}, kills{0}, deaths{0};
    int best_kills{0}, best_place{0}, best_chain{0};
    float longest{0};
    std::int64_t xp{0};

    // The level for so much experience (1, 2, ...): each level asks a little more than the last.
    [[nodiscard]] static int level_of(std::int64_t xp);
    [[nodiscard]] int level() const { return level_of(xp); }
    // Experience still to the next level, and the size of this level's step.
    [[nodiscard]] std::int64_t to_next() const;
    [[nodiscard]] std::int64_t step() const;

    // A match over: placed `place` of `players` (1: won), with this tally. Adds it in.
    MatchReport add(const MatchTally& tally, int place, int players);

    [[nodiscard]] std::string serialise() const;
    static bool parse(const std::string& text, Record& record);
};

} // namespace outland::game::royale
