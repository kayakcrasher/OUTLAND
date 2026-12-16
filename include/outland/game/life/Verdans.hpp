#pragma once
#include "outland/game/life/LifePopulation.hpp"
#include <map>
#include <string>
#include <vector>

namespace outland::game::life {

// The Verdans: a hand-written cast of islanders (assets/verda/characters/verdans.tsv), each on
// a PSX body from the character pack in their own clothes (outfits/verdan_<id>.png, made by
// tools/generate_verdan_outfits.py). They live ordinary lives among the generated residents -
// a home, work, the pub, church - but have their own names, temper and things to say, and they
// remember how often the player has stopped to talk.
enum class Temper : unsigned char { Warm, Gruff, Chatty, Shy, Proud, Wry };

struct Verdan {
    std::string id, first_name, family_name, body, town;
    std::string outfit;          // texture stem in outfits/ ("" keeps the body's own clothes)
    Occupation occupation{Occupation::Unemployed};
    Temper temper{Temper::Warm};
    int gift{0};                 // kronoj handed over the day they call you a friend (0: none)
    std::string intro;           // the first time
    std::vector<std::string> lines; // later, in turn
    [[nodiscard]] std::string full_name() const { return first_name+" "+family_name; }
};

// Talks before a Verdan calls the player a friend (and hands over their gift).
inline constexpr int friend_talks = 4;

bool load_verdans(const std::string& path, std::vector<Verdan>& cast, std::string& error);
bool parse_verdans(const std::string& text, std::vector<Verdan>& cast, std::string& error);

// Seats the cast among the island's residents: each takes over a resident of their town (by
// Island::settlement_ids) - one in their line of work if there is one, never a police officer
// or a Krimulo - and with them that resident's home, workplace and days. Their name, body and Resident::verdan are set.
// Deterministic. Returns how many were seated (a Verdan whose town has nobody is left out).
int seat_verdans(Island& island, const std::vector<Verdan>& cast);

struct TalkContext {
    int met{0};            // times talked to before this one
    bool night{false};
    bool frightened{false};
    Activity activity{Activity::Home};
    std::string remark;    // what the island knows the player for (game::campaign::remark); "" none
};
// What they say, quoted with their name ("Marta Kovač: \"...\"").
std::string verdan_says(const Verdan& verdan, const TalkContext& context);

// How often the player has talked to each Verdan (by id), saved with the profile.
class Acquaintances {
public:
    // Counts this talk; true when it made them a friend (the gift is due).
    bool talked(const std::string& id);
    [[nodiscard]] int met(const std::string& id) const;
    [[nodiscard]] bool friend_of(const std::string& id) const { return met(id) >= friend_talks; }
    [[nodiscard]] int friends() const;
    [[nodiscard]] std::string serialise() const;
    void parse(const std::string& text);
private:
    std::map<std::string, int> met_;
};

} // namespace outland::game::life
