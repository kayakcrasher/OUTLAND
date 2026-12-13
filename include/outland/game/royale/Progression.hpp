#pragma once
#include <raylib.h>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Battle Royale progression beyond the record (game::royale::Record): daily challenges that pay
// experience, and the cosmetics the levels unlock (a hat, an outfit, the parachute's colour),
// chosen in the LOCKER on the home screen. Saved beside the record (".progress").
namespace outland::game::royale {

// ---- Cosmetics ---------------------------------------------------------------------------------
enum class CosmeticKind : std::uint8_t { Hat, Outfit, Chute };
const char* cosmetic_kind_name(CosmeticKind kind);   // "HAT"

struct Cosmetic {
    std::string id;          // saved ("hat_cowboy", "chute_gold")
    std::string name;        // shown in the locker
    CosmeticKind kind{CosmeticKind::Hat};
    int level{1};            // unlocked from this level
    std::string ref;         // hat: "model:<glb>", "helmet" or "chief"; outfit: a wardrobe look id; chute: ""
    Color colour{255, 255, 255, 255};   // a chute's panels (rainbow: see `rainbow`)
    bool rainbow{false};
};
// Every cosmetic, in unlocking order. The defaults (no hat, your own clothes, the green chute)
// are always there and have empty ids.
const std::vector<Cosmetic>& cosmetics();
const Cosmetic* cosmetic(const std::string& id);
// What reaching `level` (from `level - 1`) unlocks.
std::vector<const Cosmetic*> unlocked_at(int level);

struct Loadout {
    std::string hat, outfit, chute;   // cosmetic ids, "" for the default
    [[nodiscard]] const std::string& slot(CosmeticKind kind) const;
    std::string& slot(CosmeticKind kind);
};

// ---- Daily challenges --------------------------------------------------------------------------
enum class ChallengeKind : std::uint8_t {
    Kills, ShotgunKills, PistolKills, RifleKills, LongShots, MultiKills, Medals,
    SupplyDrops, TopTens, Wins, SurviveMinutes, DriveMetres, Count
};

struct Challenge {
    ChallengeKind kind{ChallengeKind::Kills};
    std::string text;        // "Get 8 kills"
    int target{1};
    int xp{0};
    int progress{0};
    bool done{false};
};

class Progression {
public:
    static constexpr int daily = 3;
    // Today (days since 1 Jan 1970, local time).
    static int today();
    // The day's three challenges (the same for everyone that day); a new day starts them afresh.
    void roll(int day);
    [[nodiscard]] int day() const { return day_; }
    [[nodiscard]] const std::array<Challenge, daily>& challenges() const { return challenges_; }

    // Something counted toward the challenges. Returns those it just completed (their xp is the
    // caller's to add to the record). SurviveMinutes counts the best in one match, not a sum.
    std::vector<Challenge> add(ChallengeKind kind, int amount = 1);

    Loadout loadout;
    // Wears `id` (a cosmetic unlocked at `level`, or "" for the default of `kind`). False if locked.
    bool wear(CosmeticKind kind, const std::string& id, int level);

    [[nodiscard]] std::string serialise() const;
    static bool parse(const std::string& text, Progression& progression);

    // The pool and one day's pick (tests).
    static Challenge make(ChallengeKind kind, int tier);
    static std::array<Challenge, daily> pick(int day);

private:
    int day_{-1};
    std::array<Challenge, daily> challenges_{};
};

} // namespace outland::game::royale
