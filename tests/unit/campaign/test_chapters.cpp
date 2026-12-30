#include "outland/game/campaign/Campaign.hpp"
#include "outland/game/campaign/Chapters.hpp"
#include "outland/game/fishing_company/Company.hpp"
#include <iostream>
#include <string>
using namespace outland::game::campaign;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
} // namespace
int main() {
    Chapters chapters;
    Progress p;
    // A new life: chapter one, nothing met.
    check(chapters.number() == 1 && !chapters.finished(), "it starts at chapter one");
    auto news = chapters.update(p);
    check(news.goals_done.empty() && news.chapter_done == 0, "nothing met yet");
    check(chapters.next_goal(p) == "Do 3 jobs", "the first goal is work: " + chapters.next_goal(p));
    // Partly there: the count reads as it stands.
    p.pizzas = 2;
    p.earned = 420;
    auto c = chapters.current(p);
    check(c.goals[0].count == "2 / 3" && !c.goals[0].done && c.goals[1].count == "420 / 1,000 kr", "progress reads as counts: " + c.goals[1].count);
    // Two goals met: marked, and said once.
    p.pizzas = 3;
    p.earned = 1200;
    news = chapters.update(p);
    check(news.goals_done.size() == 2 && news.chapter_done == 0, "two goals met");
    check(chapters.update(p).goals_done.empty(), "and said only once");
    // Met stays met: the money spent, the goal still counts.
    p.earned = 1200;
    p.pizzas = 0;
    check(chapters.current(p).goals[0].done, "a goal met stays met");
    // The rest: the chapter closes, with its reward and a word.
    p.outfits = 1;
    p.km_driven = 12;
    p.met_ron = true;
    news = chapters.update(p);
    check(news.chapter_done == 1 && news.reward == 1500 && !news.word.empty() && news.caller == "Ron", "chapter one closes with a reward");
    check(chapters.number() == 2, "and chapter two opens");
    // Chapter two needs a road; a later goal met early counts when its chapter comes.
    p.cars = 1;
    p.money = 12000;
    news = chapters.update(p);
    check(news.goals_done.size() == 2 && news.chapter_done == 0, "a car and the savings, but no road yet");
    p.road = Road::Trucker;
    p.rank = 1;
    news = chapters.update(p);
    check(news.chapter_done == 2 && news.reward == 5000, "the road taken: chapter two closes");
    // Saved and restored: where it was.
    CampaignState state;
    state.goals = chapters.done();
    CampaignState loaded;
    check(parse(serialise(state), loaded) && loaded.goals == state.goals, "the goals save with the slot");
    Chapters again;
    again.restore(loaded.goals);
    check(again.number() == 3, "and restore to chapter three");
    // Chapter three, then the road's own end.
    p.race_wins = 1;
    p.street = 3;   // street events are the Policio's: they don't count on the trucker's road
    p.loads = 24;
    p.homes = 1;
    p.rank = 2;
    p.earned = 60000;
    news = again.update(p);
    check(news.chapter_done == 0, "24 jobs of 25: chapter three still open");
    {
        Progress cop = p;
        cop.road = Road::Cop;
        cop.street = 2;
        bool street_goal = false;
        for (const auto& g : again.current(cop).goals) street_goal |= g.id == "ch3_street" && !g.done;
        check(street_goal, "a cop's chapter three asks for street events");
    }
    p.loads = 25;
    news = again.update(p);
    check(news.chapter_done == 3 && again.number() == 4, "chapter three closes");
    {
        CampaignState s;
        s.street = 7;
        CampaignState back;
        check(parse(serialise(s), back) && back.street == 7, "street events save with the slot");
    }
    auto last = again.current(p);
    check(last.subtitle.find("Kamionistoj") != std::string::npos && last.goals.size() == 3, "the last chapter is the trucker's");
    // Changing road changes the last chapter's goals.
    Progress cop = p;
    cop.road = Road::Cop;
    check(again.current(cop).goals[0].text == "Join the Gang Task Force", "a cop's last chapter is the Policio's");
    Progress none = p;
    none.road = Road::None;
    check(again.current(none).goals.size() == 3 && again.current(none).goals[0].id == "ch4_own_work", "no road: a last chapter of its own");
    p.rig = true;
    p.loads = 25;
    p.rank = 4;
    news = again.update(p);
    check(news.chapter_done == 4 && news.finished && again.finished() && news.reward == 50000, "the end of the road");
    check(again.next_goal(p).empty() && again.update(p).chapter_done == 0, "finished: nothing more to do");
    // Nobody's badge, nobody's colours: a civilian goes the whole way on honest work alone.
    {
        Chapters own;
        Progress q;
        q.lodging = true;
        q.pizzas = 25; q.pizza_grade = 2; q.earned = 1500; q.outfits = 1; q.km_driven = 40;
        news = own.update(q);
        check(news.chapter_done == 1 && news.caller == Story::skipper && !news.word.empty(), "the skipper has a word for the lodger");
        q.cars = 1; q.money = 12000;
        news = own.update(q);
        check(news.chapter_done == 2, "a grade at Picolando is a road as good as any");
        q.loads = 25; q.truck_grade = 3; q.race_wins = 1; q.homes = 2; q.earned = 160000;
        check(own.update(q).chapter_done == 3, "chapter three on the depot's grades");
        check(!own.finished() && own.update(q).chapter_done == 0, "fifty jobs of sixty");
        q.pizzas = 35;
        news = own.update(q);
        check(news.chapter_done == 4 && news.finished && news.reward == 50000, "and the campaign ends without a side");
    }
    // A fisher goes the whole way too (BUG-072: the company's trips were jobs, but never a road).
    {
        Chapters sea;
        Progress q;
        const auto trips = [&](int n) { q.fish_trips = q.jobs = n; q.fish_grade = outland::game::fishing_company::fish_grade(n); };
        q.outfits = 1; q.km_driven = 12; q.earned = 1500; trips(3);
        check(sea.update(q).chapter_done == 1, "three trips are three jobs");
        q.cars = 1; q.money = 12000;
        check(sea.update(q).chapter_done == 0, "one grade: a road, not yet a grade further");
        trips(8);
        check(sea.update(q).chapter_done == 2, "chapter two on the fishing company's grades");
        q.race_wins = 1; q.homes = 2; q.earned = 160000; trips(24);
        check(sea.update(q).chapter_done == 0, "24 jobs of 25");
        trips(25);
        check(sea.update(q).chapter_done == 3, "chapter three on the fishing company's grades");
        trips(60);
        check(sea.update(q).finished, "and the end of the road, on fish alone");
    }
    // Who has a word: a gang's own for its member; nobody for somebody who has met nobody.
    {
        Progress q;
        const Chapters fresh;
        check(fresh.chapter(1, q).caller.empty() && fresh.chapter(1, q).word.empty(), "nobody knows them yet");
        q.met_ron = true; q.road = Road::Gang;
        check(fresh.chapter(2, q).caller == "Your crew", "another gang's crew");
        q.green_hand = true;
        check(fresh.chapter(2, q).caller == "Dario", "Dario for the Green Hand");
        for (const auto road : {Road::None, Road::Trucker, Road::Cop, Road::Gang})
            for (int n = 1; n <= Chapters::count; ++n) {
                q.road = road;
                const auto c = fresh.chapter(n, q);
                check(!c.word.empty() && c.word.find("ephew") == std::string::npos && c.word.find("amily") == std::string::npos, "a word, and no family in it: " + c.word);
            }
    }
    if (failures == 0) std::cout << "chapters ok\n";
    return failures == 0 ? 0 : 1;
}
