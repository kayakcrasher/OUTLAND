#pragma once
#include "outland/game/campaign/Chapters.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Via vivo - the life the player builds on Verda (Explore, beside the chapters).
//
// The chapters are the story's shape; the life ledger is what the player has made of it, read
// from the same snapshot (Progress), never counted twice:
//
// - Five PILLARS of a Verdan life, each 0-100: WORK (how far up a career's ladder: the gang, the
//   Policio, the brotherhood, Picolando, Verda Transporto or the fishing company - the best of them), HOME (homes owned
//   and what they are worth), WHEELS (cars of the player's own, and the miles), SAVINGS (kronoj in
//   hand) and NAME (the races, the help given on the street, and what the island makes of you:
//   respect on your road, or notoriety).
// - A LIFE STAGE from their average, from "Washed ashore" to "A pillar of Verda"; the family
//   has a word the first time each one is reached.
// - MILESTONES on every career, each paid once by whoever is pleased with you (Picolando, Verda
//   Transporto, the brotherhood, the Policio, the gang, the street). Met once, met for good.
// - PAYDAY each island morning (07:00): an officer's wage, a gangster's cut of the towns the gang
//   holds, the brotherhood's retainer, and rent from every home but the one the player lives in
//   (the dearest).
//
// The rules and the bookkeeping only; the game takes the snapshot and pays out.
namespace outland::game::campaign {

enum class Pillar : std::uint8_t { Work, Home, Wheels, Savings, Name };
inline constexpr int pillar_count = 5;
const char* pillar_name(Pillar pillar);       // "WORK"
const char* pillar_esperanto(Pillar pillar);  // "Laboro"

// The careers a milestone belongs to.
enum class LifePath : std::uint8_t { Picolando, Transporto, Brotherhood, Policio, Gang, Street, Fishing };
inline constexpr int path_count = 7;
const char* path_name(LifePath path);             // "PICOLANDO"
const char* path_payer(LifePath path);            // who pays its milestones ("Picolando")

struct LifeStage { const char* name; int score; const char* word; };
inline constexpr LifeStage life_stages[]{
    {"Washed ashore", 0, ""},
    {"Finding your feet", 10, "You're finding your feet. Verda takes a while to get back into the blood."},
    {"Making a living", 25, "Making your own living! Come by for soup - and bring your appetite, not your wallet."},
    {"Settled", 40, "Settled. A roof, wheels, money in the bank. And to think the sea spat you out with nothing."},
    {"Somebody on Verda", 60, "People ask me if I really know you. Imagine that - me, famous for a bowl of soup."},
    {"A pillar of Verda", 80, "A pillar of Verda. Niaj geavoj venis de ĉie - and you made something here. I'm proud of you."},
};
inline constexpr int life_stage_count = static_cast<int>(sizeof(life_stages) / sizeof(life_stages[0]));

struct LifeSummary {
    std::array<int, pillar_count> pillars{};   // 0-100 each
    std::array<std::string, pillar_count> notes{};   // what each is made of ("2 homes, 9,500 kr")
    int score{0};                               // their average
    int stage{0};                               // into life_stages
};
[[nodiscard]] LifeSummary summarise(const Progress& progress);
[[nodiscard]] int stage_of(int score);

struct Milestone {
    std::string id;              // saved ("life_pizza_grade2")
    LifePath path{LifePath::Picolando};
    std::string text;            // "Make Rapidulo at Picolando"
    std::int64_t reward{0};      // kronoj, once
    float share{0};              // how far along (0..1)
    std::string count;           // "14 / 25" ("" when all or nothing)
    bool done{false};
};

// A career's place on the island, for the bag ("PICOLANDO", "Rapidulo - 31 deliveries").
struct CareerLine { LifePath path{}; std::string standing; bool started{false}; int milestones{0}, milestones_met{0}; std::string next; };

// The day's pay (each island morning).
struct PayLine { std::string what; std::int64_t amount{0}; };
struct Payday {
    std::vector<PayLine> lines;
    std::int64_t total{0};
};

struct LifeNews {
    std::vector<Milestone> reached;   // milestones met at this update (each once)
    std::int64_t reward{0};           // what they pay, all together
    int stage_up{-1};                 // a life stage reached for the first time (-1: none)
    std::string word;                 // ...and what the family says
    int caught_up{0};                 // a slot from before the ledger: milestones already behind the player, marked unpaid
};

// What the island says about the player when they stop to talk: one remark picked by `seed` from
// what they're known for (their badge or their colours, the pizzas, the rig, the races, the
// houses, the money, how far they've come). "" for a stranger with nothing to say about.
[[nodiscard]] std::string remark(const Progress& progress, std::uint32_t seed);

class Life {
public:
    // Police wages by rank; the gang's cut a town (grown by rank); the brotherhood's retainer by rank.
    static constexpr std::array<int, 5> police_wage{300, 450, 650, 900, 1200};
    static constexpr int task_force_allowance = 150;
    static constexpr int gang_cut_per_town = 140;
    static constexpr std::array<int, 5> brotherhood_retainer{100, 175, 250, 350, 500};
    static constexpr float rent_share = .02F;   // a day's rent: this share of what the home cost
    static constexpr float payday_hour = 7;

    // Saved ids (the "life_" ones; anything else is left to the chapters).
    [[nodiscard]] static bool is_life_id(const std::string& id) { return id.rfind("life_", 0) == 0; }
    void restore(const std::vector<std::string>& ids);
    [[nodiscard]] const std::vector<std::string>& done() const { return done_; }

    // Every milestone as it reads with this progress (met ones marked from what is saved).
    [[nodiscard]] std::vector<Milestone> milestones(const Progress& progress) const;
    [[nodiscard]] std::vector<CareerLine> careers(const Progress& progress) const;
    // The highest stage ever reached (it is not taken back when the money is spent).
    [[nodiscard]] int best_stage() const;

    // Read where the player stands: milestones met are marked for good and paid; a new life stage is
    // told once.
    // A slot saved before the ledger existed (no `ledger_id` in it): its first update marks what the
    // player has already done as met, without paying or phoning (caught_up says how many), so an old
    // save doesn't land a lump sum. A new slot starts the same way, with nothing yet to mark.
    LifeNews update(const Progress& progress);
    static constexpr const char* ledger_id = "life_ledger";

    // The morning's pay, as it would be with this progress. `homes`: what each home the player
    // bought cost.
    [[nodiscard]] static Payday payday(const Progress& progress, const std::vector<std::int64_t>& homes);
    // Whether the island clock has come round to payday since last asked: true once a morning (the
    // first call only starts the count, so loading a save pays nothing).
    bool payday_due(int day, float hour);

    // The day in review, said at payday: what the player did since the last one ("6 deliveries,
    // 2 loads, 1,840 kr earned, 14 km driven"; "" when nothing much happened). Starts the next day's
    // count. The first update starts the first count.
    std::string day_review(const Progress& progress);

private:
    struct Tally { std::int64_t earned{0}; int pizzas{0}, loads{0}, jobs{0}, race_wins{0}, street{0}, arrests{0}, trips{0}; double km{0}; };
    static Tally tally_of(const Progress& p) { return {p.earned, p.pizzas, p.loads, p.jobs, p.race_wins, p.street, p.arrests, p.fish_trips, p.km_driven}; }
    Tally day_start_{};
    bool day_started_{false};
    [[nodiscard]] bool met(const std::string& id) const;
    std::vector<std::string> done_;
    int paid_day_{-1};
    bool catch_up_{true};
};

} // namespace outland::game::campaign
