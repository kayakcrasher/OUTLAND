#include "outland/game/campaign/Campaign.hpp"
#include "outland/game/campaign/Chapters.hpp"
#include <algorithm>
#include <cmath>

namespace outland::game::campaign {
namespace {
// 12345 -> "12,345"
std::string grouped(std::int64_t n) {
    std::string digits = std::to_string(n < 0 ? -n : n), out;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        if (i > 0 && (digits.size() - i) % 3 == 0) out += ',';
        out += digits[i];
    }
    return n < 0 ? "-" + out : out;
}

// A goal counted toward a target ("3 / 5").
Goal counted(std::string id, std::string text, std::string hint, double have, double want, const std::string& unit = "") {
    Goal g;
    g.id = std::move(id);
    g.text = std::move(text);
    g.hint = std::move(hint);
    g.share = static_cast<float>(std::clamp(have / want, 0.0, 1.0));
    const auto shown = static_cast<std::int64_t>(std::floor(std::min(have, want)));
    g.count = grouped(shown) + " / " + grouped(static_cast<std::int64_t>(want)) + unit;
    return g;
}

// A goal that is met or not.
Goal flag(std::string id, std::string text, std::string hint, bool met) {
    Goal g;
    g.id = std::move(id);
    g.text = std::move(text);
    g.hint = std::move(hint);
    g.share = met ? 1.0F : 0.0F;
    return g;
}

const char* road_name(Road r) {
    switch (r) {
    case Road::Trucker: return "La Frateco de Kamionistoj";
    case Road::Cop: return "the Policio";
    case Road::Gang: return "the gang's";
    default: return "your own";
    }
}

// How far the player has come at whatever they do: 0 nowhere yet, 1 started for good, 2 a grade up,
// 3 a grade further. The brotherhood, the Policio and the gangs have their ranks; a civilian has
// Picolando's, Verda Transporto's and the fishing company's grades, and needs nobody's badge or colours.
int standing(const Progress& p) {
    return std::max({p.road != Road::None ? p.rank + 1 : 0, p.pizza_grade, p.truck_grade, p.fish_grade});
}

// Who has a word when a chapter closes: the Green Hand's boss for its own, another gang's crew, or
// Ron for anybody he has met, or the skipper for the lodger up the hill.
void word(Chapter& c, const Progress& p, const char* ron, const char* gang, const char* skipper = "") {
    if (p.road == Road::Gang) { c.caller = p.green_hand ? Story::brother_name : "Your crew"; c.word = gang; }
    else if (p.met_ron) { c.caller = Story::ron; c.word = ron; }
    else if (p.lodging && *skipper) { c.caller = Story::skipper; c.word = skipper; }
}
} // namespace

void Chapters::restore(std::vector<std::string> done) { done_ = std::move(done); }

bool Chapters::met(const std::string& id) const { return std::find(done_.begin(), done_.end(), id) != done_.end(); }

int Chapters::number() const {
    for (int n = 1; n <= count; ++n)
        if (!met("ch" + std::to_string(n))) return n;
    return count + 1;
}

Chapter Chapters::chapter(int number, const Progress& p) const {
    Chapter c;
    c.number = number;
    switch (number) {
    case 1:
        c.title = "Bonvenon hejmen";
        c.subtitle = "Welcome home";
        c.goals = {
            counted("ch1_work", "Do 3 jobs", "Picolando's counters take on drivers, Verda Transporto's depot too, and the fishing company wants hands",
                    p.pizzas + p.loads + p.jobs, 3),
            counted("ch1_earn", "Earn 1,000 kr", "Pizzas pay by the drop, tips on top", static_cast<double>(p.earned), 1000, " kr"),
            flag("ch1_look", "Buy something new to wear", "Vestaĵejo Verda, on Verda City's main street", p.outfits > 0),
            counted("ch1_drive", "Drive 10 km", "Any car with the keys in it", p.km_driven, 10, " km"),
        };
        c.reward = 1500;
        word(c, p, "Look at you - working, dressed like a Verdan again. It didn't take long. Here, a little something for the tank.",
             "You've been busy. We notice people who keep busy. Here - for the tank.",
             "Look at you. Working, dry, dressed like a Verdan. You'd not know we pulled you out of the sea. Here - put it in the tank.");
        break;
    case 2:
        c.title = "La vivo";
        c.subtitle = "Making a living";
        c.goals = {
            flag("ch2_road", "Find your own road", "A grade at Picolando, Verda Transporto or the fishing company, the truckers' brotherhood, the Policio, a gang: up to you",
                 standing(p) >= 1),
            flag("ch2_rank", "Move up a rank or a grade", "Keep at whatever you chose", standing(p) >= 2),
            flag("ch2_car", "Buy a car of your own", "Aŭtovendejo Verda, on the ring road", p.cars > 0),
            counted("ch2_save", "Have 10,000 kr in hand", "Better jobs pay better: rank up", static_cast<double>(p.money), 10000, " kr"),
        };
        c.reward = 5000;
        word(c, p, "A car, money put by, work you're good at. And nobody handed you any of it. This is from me - spend it on something daft.",
             "The whole island knows the name now. We look after our own - this is from all of us. Spend it on something that shines.",
             "A car of your own! Then bring mine back some time. No, no hurry. This is from the harbour. You've earned it.");
        break;
    case 3:
        c.title = "Nomo sur Verda";
        c.subtitle = "A name on Verda";
        c.goals = {
            counted("ch3_race", "Win a street race", "Fulmo's meet on the ring road, in the evenings", p.race_wins, 1),
            // Muggings, car thieves and stranded drivers come up for the Policio only (game::street).
            p.road == Road::Cop
                ? counted("ch3_street", "Lend a hand on the street 3 times", "Muggings, car thieves, stranded drivers: they come up as you patrol",
                          p.street, 3)
                : counted("ch3_work", "Do 25 jobs", "Deliveries, loads, your road's work: it all counts",
                          p.pizzas + p.loads + p.jobs, 25),
            flag("ch3_home", "Buy a home of your own", "The homes for sale show on the map; or a penthouse in the towers", p.homes > 0),
            flag("ch3_rank", "Move up another rank or grade", "Keep at it: the jobs grow with you", standing(p) >= 3),
            counted("ch3_earn", "Earn 50,000 kr in all", "Every job, every win", static_cast<double>(p.earned), 50000, " kr"),
        };
        c.reward = 15000;
        word(c, p, "A house of your own. They say you came ashore with nothing but wet clothes - and now look. Come by for soup sometimes, eh?",
             "A house of your own, and a name to go on the door. People step aside for you now. Don't get used to it.",
             "A house with your own name on the door. The name you chose, too. There's still a bed for you up the hill.");
        break;
    default: {
        // The last chapter: the player's own road, all the way - whichever it is, none included.
        const Road road = p.road;
        c.number = count;
        c.title = "La fino de la vojo";
        c.subtitle = std::string("The end of the road: ") + road_name(road);
        if (road == Road::Trucker) {
            c.goals = {
                flag("ch4_truck_rig", "Get a rig of your own", "The brotherhood hands one to a trucker who's put the work in", p.rig),
                counted("ch4_truck_loads", "Haul 25 loads", "Verda Transporto always has freight", p.loads, 25),
                flag("ch4_truck_king", "Become Reĝo de la Vojo", "The top of the brotherhood's ladder", p.rank >= 4),
            };
            word(c, p, "Reĝo de la Vojo! Top of the road. Honest miles, every one. You've made an old man very happy.", "");
        } else if (road == Road::Cop) {
            c.goals = {
                flag("ch4_cop_force", "Join the Gang Task Force", "Ten calls answered, and the Ĉefo sends you after the gangs", p.task_force),
                flag("ch4_cop_patrol", "Open a Ŝosea Patrolo outpost", "Authority builds the highway patrol", p.outposts > 0),
                flag("ch4_cop_rank", "Make Leŭtenanto", "Fourth on the Policio's ladder", p.rank >= 3),
            };
            word(c, p, "Leŭtenanto! I'm putting your picture on the wall, right next to the boat. Verda is safer with you in it.", "");
        } else if (road == Road::Gang) {
            c.goals = {
                counted("ch4_gang_towns", "Hold 3 towns", "Take turf town by town", p.towns, 3),
                flag("ch4_gang_rule", "Rule Verda", "Every turf your gang's", p.rules_island),
                flag("ch4_gang_free", "Drive out the occupiers", "When they come, they don't leave on their own", p.liberated),
            };
            word(c, p, "", "Verda is ours, and it is free. Nobody - nobody - will ever take this island from us again. Saluton, Estro.");
        } else {
            // Nobody's badge, nobody's colours: a life built on its own.
            c.goals = {
                counted("ch4_own_work", "Do 60 jobs", "Deliveries, loads, fishing trips: honest work, on your own terms", p.pizzas + p.loads + p.jobs, 60),
                counted("ch4_own_homes", "Own 2 homes", "One to live in, one to let", p.homes, 2),
                counted("ch4_own_earn", "Earn 150,000 kr in all", "Work, rent and winnings", static_cast<double>(p.earned), 150000, " kr"),
            };
            word(c, p, "You never took anybody's badge or anybody's colours. You just built a life here. That's all any of us came for.", "",
                 "You came out of that water with nothing, not even a name. And look at the life you've put to it. Nobody gave you that.");
        }
        c.reward = 50000;
        break;
    }
    }
    for (auto& g : c.goals) g.done = met(g.id) || g.share >= 1;
    return c;
}

Chapter Chapters::current(const Progress& progress) const { return chapter(std::min(number(), count), progress); }

std::string Chapters::next_goal(const Progress& progress) const {
    if (finished()) return {};
    for (const auto& g : current(progress).goals)
        if (!g.done) return g.text;
    return {};
}

ChapterNews Chapters::update(const Progress& progress) {
    ChapterNews news;
    if (finished()) return news;
    const auto c = current(progress);
    bool all = !c.goals.empty();
    for (const auto& g : c.goals) {
        if (g.done && !met(g.id)) {
            done_.push_back(g.id);
            news.goals_done.push_back(g.text);
        }
        all = all && g.done;
    }
    if (all) {
        done_.push_back("ch" + std::to_string(c.number));
        news.chapter_done = c.number;
        news.reward = c.reward;
        news.caller = c.caller;
        news.word = c.word;
        news.finished = finished();
    }
    return news;
}

} // namespace outland::game::campaign
