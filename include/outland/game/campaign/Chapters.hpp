#pragma once
#include <cstdint>
#include <string>
#include <vector>

// The campaign's chapters (game::campaign, in free play): once Uncle Ron has given the player his
// house, the rest of the island is theirs - and the chapters are the shape of it. Each is a few
// goals across what Verda offers (work, a car, a home, the street races, a career and how far it
// goes); finish them all and the chapter closes with money in hand and a word from the family. The
// last chapter is the player's own road's: the truckers, the Policio or the Green Hand, each to its
// end.
//
// The game takes a snapshot of the slot (Progress) now and then; a goal, once met, stays met (it is
// saved with the slot), so spending the money or losing the rank later takes nothing back.
namespace outland::game::campaign {

// The road the chapters follow at the end (the player's career, as it stands).
enum class Road : std::uint8_t { None, Trucker, Cop, Gang };

// Where the player stands, as the goals read it.
struct Progress {
    std::int64_t money{0};        // kronoj in hand
    std::int64_t earned{0};       // kronoj earned in all (game::player::PlayerStats)
    double km_driven{0};
    int outfits{0};               // looks and hats bought (game::wardrobe)
    int cars{0};                  // cars of the player's own (game::autos)
    int homes{0};                 // homes bought (beyond Uncle Ron's)
    int pizzas{0};                // Picolando deliveries
    int loads{0};                 // freight hauled (trucking)
    int jobs{0};                  // career jobs done
    int race_wins{0};
    int street{0};                // street events seen through (game::street)
    Road road{Road::None};
    int rank{0};                  // 0..4 on the road's ladder
    bool task_force{false};       // a cop on the Gang Task Force
    int outposts{0};              // Ŝosea Patrolo outposts opened
    bool rig{false};              // the brotherhood handed the trucker a rig
    int towns{0};                 // towns the player's gang holds
    bool rules_island{false};     // the player's gang rules Verda
    bool liberated{false};        // the endgame won: the occupiers driven out
};

struct Goal {
    std::string id;               // saved ("ch1_earn")
    std::string text;             // "Earn 1,000 kr"
    std::string hint;             // where to start ("Sign on at a Picolando counter")
    // How far along (0..1) and how it reads ("420 / 1,000 kr"; "" when it is all or nothing).
    float share{0};
    std::string count;
    bool done{false};
};

struct Chapter {
    int number{1};
    std::string title;            // "Bonvenon hejmen"
    std::string subtitle;         // "Welcome home"
    std::vector<Goal> goals;
    std::int64_t reward{0};       // kronoj when it closes
    std::string caller;           // who has a word when it closes ("Uncle Ron")
    std::string word;             // what they say
};

// What happened at the last update (each once).
struct ChapterNews {
    std::vector<std::string> goals_done;   // the goals' texts
    int chapter_done{0};                   // the chapter that closed (0: none)
    std::int64_t reward{0};
    std::string caller, word;
    bool finished{false};                  // the last chapter closed: the campaign is done
};

class Chapters {
public:
    static constexpr int count = 4;

    // The goals already met (saved with the slot).
    void restore(std::vector<std::string> done);
    [[nodiscard]] const std::vector<std::string>& done() const { return done_; }

    // Read where the player stands: goals met are marked (for good); a chapter whose goals are all
    // met closes, and the next opens. Returns what happened.
    ChapterNews update(const Progress& progress);

    // The chapter in hand (the last one, all done, once the campaign is finished).
    [[nodiscard]] Chapter current(const Progress& progress) const;
    [[nodiscard]] int number() const;                 // 1..count; count+1 once all are done
    [[nodiscard]] bool finished() const { return number() > count; }
    // The first goal not yet met in the current chapter ("" once finished).
    [[nodiscard]] std::string next_goal(const Progress& progress) const;

    // Every chapter as it reads with this progress (goals marked from what is saved).
    [[nodiscard]] Chapter chapter(int number, const Progress& progress) const;

private:
    [[nodiscard]] bool met(const std::string& id) const;
    std::vector<std::string> done_;
};

} // namespace outland::game::campaign
