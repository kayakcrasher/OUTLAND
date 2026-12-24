#include "outland/game/campaign/Life.hpp"
#include <iostream>
#include <string>
using namespace outland::game::campaign;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
int pillar(const LifeSummary& s, Pillar p) { return s.pillars[static_cast<std::size_t>(p)]; }
} // namespace
int main() {
    // Washed ashore: a borrowed roof and the clothes on your back.
    Progress p;
    check(pillar(summarise(p), Pillar::Home) == 0 && summarise(p).notes[static_cast<std::size_t>(Pillar::Home)] == "no roof of your own yet", "went off without a word: no roof");
    p.room = true;
    check(pillar(summarise(p), Pillar::Home) == 10 && summarise(p).notes[static_cast<std::size_t>(Pillar::Home)] == "a room at Ron's", "or the one at Ron's");
    p.room = false;
    p.lodging = true;
    auto s = summarise(p);
    check(s.stage == 0 && s.score < life_stages[1].score, "a new life starts at the bottom: " + std::to_string(s.score));
    check(pillar(s, Pillar::Home) == 10 && s.notes[static_cast<std::size_t>(Pillar::Home)] == "a borrowed house in Fora Haveno", "a roof over your head");
    check(pillar(s, Pillar::Work) == 0 && pillar(s, Pillar::Savings) == 0, "no work, no savings");

    // Savings: a quarter for every tenfold.
    p.money = 1000;
    check(pillar(summarise(p), Pillar::Savings) == 25, "1,000 kr is a quarter");
    p.money = 1000000;
    check(pillar(summarise(p), Pillar::Savings) == 100, "a million is all of it");
    p.money = 0;

    // Work: the best ladder counts, whichever it is.
    p.pizzas = 30;
    p.pizza_grade = 2;
    check(pillar(summarise(p), Pillar::Work) == 60, "Rapidulo at Picolando is 60");
    p.road = Road::Cop;
    p.rank = 4;
    s = summarise(p);
    check(pillar(s, Pillar::Work) == 100 && s.notes[0].find("Komisaro") != std::string::npos, "a Komisaro is all of it: " + s.notes[0]);
    p.road = Road::None;
    p.rank = 0;

    // Milestones: met once, paid once, kept.
    Life life;
    life.restore({Life::ledger_id});   // a slot the ledger has already run on
    auto news = life.update(p);
    check(news.reached.size() == 3 && news.reward == 100 + 250 + 500, "first pizza, Liveranto, Rapidulo: " + std::to_string(news.reward));
    check(life.update(p).reached.empty(), "and paid only once");
    p.pizzas = 0;   // a save's numbers can't take one back
    bool kept = false;
    for (const auto& m : life.milestones(p)) if (m.id == "life_pizza_grade2") kept = m.done;
    check(kept, "a milestone met stays met");
    p.pizzas = 30;

    // Every path has its milestones, and each reads where it stands.
    const auto careers = life.careers(p);
    check(static_cast<int>(careers.size()) == path_count, "every career has a line");
    for (const auto& c : careers) check(c.milestones >= 3, std::string(path_name(c.path)) + " has milestones");
    check(careers[0].started && careers[0].milestones_met == 3 && careers[0].next == "Make Ĉefliveranto (30 / 50)",
          "Picolando's next: " + careers[0].next);
    check(!careers[3].started && careers[3].standing.find("desk") != std::string::npos, "the Policio not started yet");

    // Ids: only the ledger's own are kept.
    Life loaded;
    loaded.restore({"ch1_work", "life_pizza_first", "ch1", "life_stage1", "life_pizza_first"});
    check(loaded.done().size() == 2 && loaded.best_stage() == 1, "restored: two life ids, stage one");
    check(Life::is_life_id("life_x") && !Life::is_life_id("ch2_road"), "life ids");

    // A life stage reached is told once, with the family's word.
    Progress rich;
    rich.money = 1000000;
    rich.homes = 3;
    rich.property_value = 110000;
    rich.cars = 3;
    rich.km_driven = 300;
    rich.road = Road::Gang;
    rich.rank = 4;
    rich.respect = 100;
    rich.race_wins = 6;
    rich.street = 6;
    Life rising;
    check(rising.update(Progress{}).caught_up == 0, "a new slot: nothing behind it yet");
    news = rising.update(rich);
    check(news.stage_up == life_stage_count - 1 && !news.word.empty(), "a pillar of Verda: " + std::to_string(summarise(rich).score));
    check(rising.update(rich).stage_up < 0, "told once");
    check(rising.best_stage() == life_stage_count - 1, "the best stage is kept");

    // A slot from before the ledger: what's already done is marked, quietly - no lump sum, no call.
    Life veteran;
    veteran.restore({"ch1_work", "ch1"});
    news = veteran.update(rich);
    check(news.caught_up == 4 && news.reward == 0 && news.reached.empty() && news.stage_up < 0,
          "an old slot catches up unpaid: " + std::to_string(news.caught_up));
    check(veteran.best_stage() == life_stage_count - 1, "and its stage is recorded");
    rich.race_wins = 10;
    news = veteran.update(rich);
    check(news.reached.size() == 1 && news.reward == 3000, "after that, new milestones pay");
    Life reloaded;
    reloaded.restore(veteran.done());
    check(reloaded.update(rich).reached.empty() && reloaded.update(rich).caught_up == 0, "saved: no second catch-up");

    // Payday: the wage by rank, the gang's cut, the brotherhood's retainer, rent from every home but yours.
    Progress cop;
    cop.road = Road::Cop;
    cop.rank = 2;
    cop.task_force = true;
    auto pay = Life::payday(cop, {});
    check(pay.total == Life::police_wage[2] + Life::task_force_allowance && pay.lines.size() == 2, "an officer's wage");
    Progress gangster;
    gangster.road = Road::Gang;
    gangster.rank = 0;
    gangster.towns = 2;
    check(Life::payday(gangster, {}).total == 2 * Life::gang_cut_per_town, "the cut of two towns");
    gangster.towns = 0;
    check(Life::payday(gangster, {}).total == 0, "no turf, no cut");
    pay = Life::payday(Progress{}, {5000, 100000, 3000});
    check(pay.total == 100 + 60 && pay.lines.size() == 1 && pay.lines[0].what == "Rent from 2 tenants", "rent from all but the dearest");
    check(Life::payday(Progress{}, {100000}).total == 0, "one home: you live in it");

    // Payday comes once each morning; loading a save pays nothing.
    Life clock;
    check(!clock.payday_due(3, 12), "the first look only starts the count");
    check(!clock.payday_due(3, 23), "same day: no pay");
    check(!clock.payday_due(4, 6.5F), "before seven: not yet");
    check(clock.payday_due(4, 7.2F), "seven o'clock: payday");
    check(!clock.payday_due(4, 9), "once a morning");
    check(clock.payday_due(6, 8), "slept through: paid once");

    // The day in review: what happened since the last payday.
    Life days;
    Progress d;
    d.earned = 1000; d.pizzas = 4; d.km_driven = 10;
    days.update(d);   // the first update starts the count
    check(days.day_review(d).empty(), "nothing done: nothing said");
    d.earned = 2840; d.pizzas = 10; d.loads = 2; d.km_driven = 24.5;
    const auto review = days.day_review(d);
    check(review == "Yesterday: 6 deliveries, 2 loads hauled, 1,840 kr earned and 14 km driven.", "the day: " + review);
    check(days.day_review(d).empty(), "and the next day starts from there");
    check(Life{}.day_review(d).empty(), "no count started: nothing said");

    // What people say about you: a stranger with nothing yet gets nothing; the life shows.
    Progress stranger;
    stranger.hours = 5;
    check(remark(stranger, 3).empty(), "nothing to say about a stranger");
    stranger.hours = 0;
    check(remark(stranger, 3).find("the towboat brought in") != std::string::npos, "word of the newcomer gets round");
    Progress known;
    known.road = Road::Cop;
    known.rank = 3;
    known.pizzas = 60;
    known.pizza_grade = 3;
    bool badge = false, pizza = false;
    for (std::uint32_t s = 0; s < 12; ++s) {
        const auto said = remark(known, s);
        badge = badge || said.find("Leŭtenanto") != std::string::npos;
        pizza = pizza || said.find("Ĉefliveranto") != std::string::npos;
        check(!said.empty(), "something to say about someone known");
    }
    check(badge && pizza, "the badge and the pizzas both come up");
    Progress feared;
    feared.road = Road::Gang;
    feared.notoriety = 60;
    check(remark(feared, 0).find("don't want any trouble") != std::string::npos, "the notorious are feared");

    if (failures == 0) std::cout << "life ledger: GREEN\n";
    return failures == 0 ? 0 : 1;
}
