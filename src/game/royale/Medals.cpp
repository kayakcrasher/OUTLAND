#include "outland/game/royale/Medals.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace outland::game::royale {
namespace {
// The xp a level asks for: 1,000 for the first step, 250 more each level after.
std::int64_t step_of(int level) { return 1000 + 250 * static_cast<std::int64_t>(level - 1); }
} // namespace

std::vector<Medal> MatchTally::kill(double at, float distance, float health, bool first_of_match) {
    std::vector<Medal> earned;
    ++kills_;
    chain_ = at - last_kill_ <= chain_seconds ? chain_ + 1 : 1;
    last_kill_ = at;
    best_chain_ = std::max(best_chain_, chain_);
    longest_ = std::max(longest_, distance);
    if (first_of_match) earned.push_back({"FIRST BLOOD", 150});
    if (chain_ == 2) earned.push_back({"DOUBLE KILL", 100});
    else if (chain_ == 3) earned.push_back({"TRIPLE KILL", 200});
    else if (chain_ >= 4) earned.push_back({"UNSTOPPABLE", 300});
    if (distance >= long_shot) earned.push_back({"SHARPSHOOTER", 150});
    if (health > 0 && health <= close_call) earned.push_back({"CLOSE CALL", 100});
    if (kills_ == 5) earned.push_back({"RAMPAGE", 250});
    else if (kills_ == 10) earned.push_back({"ONE-PERSON ARMY", 500});
    medals_.insert(medals_.end(), earned.begin(), earned.end());
    return earned;
}

int Record::level_of(std::int64_t xp) {
    int level = 1;
    while (xp >= step_of(level) && level < 999) { xp -= step_of(level); ++level; }
    return level;
}

std::int64_t Record::step() const { return step_of(level()); }

std::int64_t Record::to_next() const {
    std::int64_t left = xp;
    int level = 1;
    while (left >= step_of(level) && level < 999) { left -= step_of(level); ++level; }
    return step_of(level) - left;
}

MatchReport Record::add(const MatchTally& tally, int place, int players) {
    MatchReport report;
    report.level_before = level();
    place = std::max(1, place);
    players = std::max(place, players);
    const bool won = place == 1, top_ten = place <= 10;
    // What it was worth: every kill, every medal, how long the player lasted, and the win.
    const int kill_xp = 100 * tally.kills();
    int medal_xp = 0;
    for (const auto& m : tally.medals()) medal_xp += m.xp;
    const int place_xp = static_cast<int>(400.0 * (players - place) / std::max(1, players - 1));
    const int win_xp = won ? 1000 : top_ten ? 200 : 0;
    report.xp = kill_xp + medal_xp + place_xp + win_xp;
    if (tally.kills() > 0) report.lines.push_back(std::to_string(tally.kills()) + (tally.kills() == 1 ? " kill" : " kills") + "  +" + std::to_string(kill_xp));
    if (medal_xp > 0) report.lines.push_back(std::to_string(tally.medals().size()) + (tally.medals().size() == 1 ? " medal" : " medals") + "  +" + std::to_string(medal_xp));
    report.lines.push_back("Placed #" + std::to_string(place) + "  +" + std::to_string(place_xp));
    if (win_xp > 0) report.lines.push_back(std::string(won ? "The win" : "Top ten") + "  +" + std::to_string(win_xp));
    // The bests (not on the very first match: everything would be one).
    const bool first = matches == 0;
    if (won && wins == 0) report.bests.push_back("FIRST WIN");
    if (!first && tally.kills() > best_kills) report.bests.push_back("MOST KILLS: " + std::to_string(tally.kills()));
    if (!first && tally.longest() > longest + .5F && tally.kills() > 0)
        report.bests.push_back("LONGEST KILL: " + std::to_string(static_cast<int>(tally.longest())) + " m");
    if (!first && (best_place == 0 || place < best_place) && !won) report.bests.push_back("BEST PLACE: #" + std::to_string(place));
    if (!first && tally.best_chain() > best_chain && tally.best_chain() >= 2)
        report.bests.push_back("BIGGEST MULTI-KILL: " + std::to_string(tally.best_chain()));
    // Into the record.
    ++matches;
    wins += won;
    top_tens += top_ten;
    deaths += won ? 0 : 1;
    kills += tally.kills();
    best_kills = std::max(best_kills, tally.kills());
    best_place = best_place == 0 ? place : std::min(best_place, place);
    best_chain = std::max(best_chain, tally.best_chain());
    longest = std::max(longest, tally.longest());
    xp += report.xp;
    report.level_after = level();
    return report;
}

std::string Record::serialise() const {
    std::ostringstream out;
    out << "OUTLAND_ROYALE_RECORD 1\n";
    out << matches << ' ' << wins << ' ' << top_tens << ' ' << kills << ' ' << deaths << ' ' << best_kills << ' ' << best_place << ' '
        << best_chain << ' ' << longest << ' ' << xp << '\n';
    return out.str();
}

bool Record::parse(const std::string& text, Record& record) {
    std::istringstream in(text);
    std::string magic;
    int version = 0;
    Record r;
    if (!(in >> magic >> version) || magic != "OUTLAND_ROYALE_RECORD" || version != 1) return false;
    if (!(in >> r.matches >> r.wins >> r.top_tens >> r.kills >> r.deaths >> r.best_kills >> r.best_place >> r.best_chain >> r.longest >> r.xp)) return false;
    if (r.matches < 0 || r.wins < 0 || r.wins > r.matches || r.kills < 0 || r.xp < 0 || !std::isfinite(r.longest)) return false;
    record = r;
    return true;
}

} // namespace outland::game::royale
