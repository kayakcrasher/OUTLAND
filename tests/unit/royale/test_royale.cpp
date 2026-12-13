#include "outland/game/royale/Medals.hpp"
#include "outland/game/royale/Progression.hpp"
#include "outland/game/royale/SupplyDrops.hpp"
#include <cmath>
#include <iostream>
#include <string>
using namespace outland::game::royale;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
bool has(const std::vector<Medal>& medals, const std::string& name) {
    for (const auto& m : medals) if (m.name == name) return true;
    return false;
}
} // namespace
int main() {
    // Supply drops: one for each phase that marks a new circle, inside it, on land, down in about
    // half a minute; looted once.
    {
        SupplyDrops drops;
        drops.start(42, [](float x, float) { return x > 0; }, [](float, float) { return 5.0F; });
        auto news = drops.update(.1F, 0, {0, 0}, 1300);
        check(!news.announced && drops.drops().empty(), "no crate while the helicopters fly");
        news = drops.update(.1F, 1, {100, 50}, 750);
        check(news.announced && drops.drops().size() == 1, "the second circle brings a crate");
        const auto& d = drops.drops().front();
        check(std::hypot(d.at.x - 100, d.at.z - 50) <= 750 * .7F + 1 && d.at.x > 0, "inside the circle, on land");
        check(std::abs(d.at.y - (5 + SupplyDrops::release_height)) < 2, "released high above the ground");
        news = drops.update(.1F, 1, {100, 50}, 750);
        check(!news.announced && drops.drops().size() == 1, "one crate a phase");
        bool landed = false;
        float t = 0;
        for (; t < 60 && !landed; t += .1F) landed = drops.update(.1F, 1, {100, 50}, 750).landed;
        check(landed && t > 20 && t < 40, "down on the chute in about half a minute: " + std::to_string(t));
        check(std::abs(drops.drops().front().at.y - 5) < .01F, "on the ground");
        const Vector3 by{drops.drops().front().at.x + 1, 5, drops.drops().front().at.z};
        check(drops.nearest(by, 3) == 0 && drops.nearest({by.x + 50, 5, by.z}, 3) == -1, "found close by, not from afar");
        check(drops.loot(0) && !drops.loot(0) && drops.nearest(by, 3) == -1, "looted once");
        for (int phase = 2; phase <= 7; ++phase) drops.update(.1F, phase, {100, 50}, 100);
        check(drops.drops().size() == 1 + (SupplyDrops::last_phase - 1), "a crate for each of phases 2 to 6: " + std::to_string(drops.drops().size()));
        bool stocked = true;
        for (int roll = 0; roll < 8; ++roll) {
            bool armour = false;
            for (const auto& item : crate_loot(roll)) armour |= std::string(item.item) == "vest_heavy";
            stocked = stocked && armour && crate_loot(roll).size() >= 5;
        }
        check(stocked, "every crate holds the best armour and more");
    }
    // Medals as kills happen.
    {
        MatchTally tally;
        auto m = tally.kill(30, 20, 100, true);
        check(has(m, "FIRST BLOOD") && m.size() == 1, "the first kill of the match");
        m = tally.kill(32, 20, 100, false);
        check(has(m, "DOUBLE KILL"), "two kills close together");
        m = tally.kill(35, 20, 100, false);
        check(has(m, "TRIPLE KILL"), "three");
        m = tally.kill(60, 210, 15, false);
        check(!has(m, "UNSTOPPABLE") && has(m, "SHARPSHOOTER") && has(m, "CLOSE CALL"), "a long shot on the edge of death, not a chain");
        m = tally.kill(61, 10, 100, false);
        check(has(m, "RAMPAGE") && has(m, "DOUBLE KILL"), "five kills: a rampage");
        check(tally.kills() == 5 && tally.best_chain() == 3 && std::abs(tally.longest() - 210) < .01F, "the tally");
    }
    // The record and the level.
    {
        check(Record::level_of(0) == 1 && Record::level_of(999) == 1 && Record::level_of(1000) == 2 && Record::level_of(2250) == 3, "levels step up");
        Record r;
        MatchTally first;
        first.kill(10, 30, 100, true);
        auto report = r.add(first, 40, 100);
        check(report.bests.empty() && r.matches == 1 && r.kills == 1 && r.best_place == 40, "the first match: no bests yet");
        check(report.xp == 100 + 150 + static_cast<int>(400.0 * 60 / 99), "xp for the kill, the medal and the place: " + std::to_string(report.xp));
        MatchTally better;
        better.kill(10, 30, 100, false);
        better.kill(12, 180, 100, false);
        report = r.add(better, 1, 100);
        bool win = false, kills = false, longest = false;
        for (const auto& b : report.bests) {
            win |= b == "FIRST WIN";
            kills |= b == "MOST KILLS: 2";
            longest |= b == "LONGEST KILL: 180 m";
        }
        check(win && kills && longest, "a win, the most kills and the longest kill are new bests");
        check(r.wins == 1 && r.top_tens == 1 && r.deaths == 1 && report.level_after >= report.level_before, "the record adds up");
        Record loaded;
        check(Record::parse(r.serialise(), loaded) && loaded.xp == r.xp && loaded.wins == 1 && loaded.best_chain == 2, "the record saves");
        check(!Record::parse("OUTLAND_ROYALE_RECORD 1\n1 5 0 0 0 0 0 0 0 0\n", loaded), "a record with more wins than matches is refused");
    }
    // Daily challenges: three a day, distinct, the same all day; counted, completed once.
    {
        using outland::game::royale::ChallengeKind;
        using outland::game::royale::Progression;
        const auto a = Progression::pick(20000), b = Progression::pick(20000), c = Progression::pick(20001);
        check(a[0].kind != a[1].kind && a[1].kind != a[2].kind && a[0].kind != a[2].kind, "three different challenges a day");
        check(a[0].text == b[0].text && a[2].text == b[2].text, "the same challenges all day");
        bool differs = false;
        for (int d = 20001; d < 20010; ++d) differs |= Progression::pick(d)[0].text != a[0].text;
        check(differs && !c[0].text.empty(), "new ones on other days");
        check(a[0].xp < a[2].xp || a[2].kind == ChallengeKind::Wins || a[0].kind == ChallengeKind::Wins, "the third is the hard one");
        Progression p;
        p.roll(20000);
        const auto kind = p.challenges()[0].kind;
        const int target = p.challenges()[0].target;
        int finished = 0;
        for (int i = 0; i < target + 3; ++i) finished += static_cast<int>(p.add(kind, kind == ChallengeKind::SurviveMinutes ? i + 1 : 1).size());
        check(finished == 1 && p.challenges()[0].done && p.challenges()[0].progress == target, "a challenge completes once");
        // Survive counts the best match, not the sum.
        auto survive = Progression::make(ChallengeKind::SurviveMinutes, 0);
        check(survive.target == 6 && survive.text == "Survive 6 minutes in one match", "survive: " + survive.text);
        check(Progression::make(ChallengeKind::DriveMetres, 1).text == "Drive 4 km in matches", "drive in km");
        // The locker: locked until the level; saved and read back.
        check(!p.wear(outland::game::royale::CosmeticKind::Hat, "hat_cowboy", 1) && p.wear(outland::game::royale::CosmeticKind::Hat, "hat_cowboy", 2),
              "the cowboy hat from level 2");
        check(!p.wear(outland::game::royale::CosmeticKind::Chute, "hat_cowboy", 50), "a hat is not a parachute");
        check(p.wear(outland::game::royale::CosmeticKind::Chute, "chute_gold", 9), "the gold chute");
        check(outland::game::royale::unlocked_at(2).size() == 1 && outland::game::royale::unlocked_at(9).empty(), "what each level unlocks");
        Progression back;
        check(Progression::parse(p.serialise(), back) && back.day() == 20000 && back.challenges()[0].done &&
              back.loadout.hat == "hat_cowboy" && back.loadout.chute == "chute_gold" && back.loadout.outfit.empty(), "progress saved and read back");
        check(Progression::parse("OUTLAND_ROYALE_PROGRESS 1\nday 20000\nhat ../../etc\nchute hat_cowboy\n", back) && back.loadout.hat.empty() &&
              back.loadout.chute.empty(), "unknown cosmetics fall back to the default");
        check(!Progression::parse("garbage", back), "garbage refused");
    }
    if (failures == 0) std::cout << "royale ok\n";
    return failures == 0 ? 0 : 1;
}
