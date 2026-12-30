#include "outland/game/campaign/Life.hpp"
#include "outland/game/fishing_company/Company.hpp"
#include "outland/game/freight/Trucking.hpp"
#include "outland/game/pizza/Picolando.hpp"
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
int clamp100(double v) { return static_cast<int>(std::lround(std::clamp(v, 0.0, 100.0))); }

constexpr const char* gang_ranks[]{"Novulo", "Soldato", "Kapo", "Leŭtenanto", "Estro"};
constexpr const char* police_ranks[]{"Kadeto", "Patrolano", "Serĝento", "Leŭtenanto", "Komisaro"};
constexpr const char* trucker_ranks[]{"Novulo", "Ŝoforo", "Veterano", "Ŝosea Lupo", "Reĝo de la Vojo"};
constexpr int truck_grade_count = static_cast<int>(sizeof(freight::truck_grades) / sizeof(freight::truck_grades[0]));

// A ladder's worth to WORK: started at all is 20, every grade up 20 more (the top of a five-step
// ladder is 100; Verda Transporto's four steps top out at 80).
int ladder(bool started, int grade) { return started ? 20 + 20 * std::clamp(grade, 0, 4) : 0; }

Milestone counted(std::string id, LifePath path, std::string text, std::int64_t reward, double have, double want) {
    Milestone m;
    m.id = std::move(id);
    m.path = path;
    m.text = std::move(text);
    m.reward = reward;
    m.share = static_cast<float>(std::clamp(have / want, 0.0, 1.0));
    m.count = grouped(static_cast<std::int64_t>(std::floor(std::min(have, want)))) + " / " + grouped(static_cast<std::int64_t>(want));
    return m;
}
Milestone flag(std::string id, LifePath path, std::string text, std::int64_t reward, bool met) {
    Milestone m;
    m.id = std::move(id);
    m.path = path;
    m.text = std::move(text);
    m.reward = reward;
    m.share = met ? 1.0F : 0.0F;
    return m;
}
} // namespace

const char* pillar_name(Pillar pillar) {
    switch (pillar) {
    case Pillar::Work: return "WORK";
    case Pillar::Home: return "HOME";
    case Pillar::Wheels: return "WHEELS";
    case Pillar::Savings: return "SAVINGS";
    case Pillar::Name: return "NAME";
    }
    return "";
}
const char* pillar_esperanto(Pillar pillar) {
    switch (pillar) {
    case Pillar::Work: return "Laboro";
    case Pillar::Home: return "Hejmo";
    case Pillar::Wheels: return "Radoj";
    case Pillar::Savings: return "Ŝparaĵoj";
    case Pillar::Name: return "Nomo";
    }
    return "";
}
const char* path_name(LifePath path) {
    switch (path) {
    case LifePath::Picolando: return "PICOLANDO";
    case LifePath::Transporto: return "VERDA TRANSPORTO";
    case LifePath::Brotherhood: return "LA FRATECO";
    case LifePath::Policio: return "POLICIO DE VERDA";
    case LifePath::Gang: return "LA MAFIO";
    case LifePath::Street: return "THE STREET";
    case LifePath::Fishing: return "LA FIŜKOMPANIO";
    }
    return "";
}
const char* path_payer(LifePath path) {
    switch (path) {
    case LifePath::Picolando: return "Picolando";
    case LifePath::Transporto: return "Verda Transporto";
    case LifePath::Brotherhood: return "The brotherhood";
    case LifePath::Policio: return "The Policio";
    case LifePath::Gang: return "The family";
    case LifePath::Street: return "Word on the street";
    case LifePath::Fishing: return "The fishing company";
    }
    return "";
}

int stage_of(int score) {
    int s = 0;
    for (int i = 0; i < life_stage_count; ++i) if (score >= life_stages[i].score) s = i;
    return s;
}

LifeSummary summarise(const Progress& p) {
    LifeSummary out;
    const auto at = [&](Pillar k) -> int& { return out.pillars[static_cast<std::size_t>(k)]; };
    const auto note = [&](Pillar k) -> std::string& { return out.notes[static_cast<std::size_t>(k)]; };

    // WORK: the best ladder the player stands on.
    const bool cop = p.road == Road::Cop, gang = p.road == Road::Gang, brother = p.road == Road::Trucker;
    int work = 0;
    std::string best = "no work yet";
    const auto consider = [&](int v, std::string what) { if (v > work) { work = v; best = std::move(what); } };
    if (cop) consider(ladder(true, p.rank), std::string("Policio, ") + police_ranks[std::clamp(p.rank, 0, 4)]);
    if (gang) consider(ladder(true, p.rank), std::string("La Mafio, ") + gang_ranks[std::clamp(p.rank, 0, 4)]);
    if (brother) consider(ladder(true, p.rank), std::string("La Frateco, ") + trucker_ranks[std::clamp(p.rank, 0, 4)]);
    if (p.pizzas > 0) consider(ladder(true, p.pizza_grade), std::string("Picolando, ") + pizza::pizza_grades[std::clamp(p.pizza_grade, 0, pizza::pizza_grade_count - 1)].name);
    if (p.loads > 0) consider(ladder(true, p.truck_grade), std::string("Verda Transporto, ") + freight::truck_grades[std::clamp(p.truck_grade, 0, truck_grade_count - 1)].name);
    if (p.fish_trips > 0) consider(ladder(true, p.fish_grade), std::string("La Fiŝkompanio, ") + fishing_company::fish_grades[std::clamp(p.fish_grade, 0, fishing_company::fish_grade_count - 1)].name);
    at(Pillar::Work) = clamp100(work);
    note(Pillar::Work) = best;

    // HOME: a roof of your own, then more of them, and what they're worth.
    const double home = p.homes <= 0 ? (p.room || p.lodging ? 10 : 0) : std::min(70, 25 + 15 * p.homes) + std::min(30.0, static_cast<double>(p.property_value) / 3500.0);
    at(Pillar::Home) = clamp100(home);
    note(Pillar::Home) = p.homes <= 0 ? std::string(p.lodging ? "a borrowed house in Fora Haveno" : p.room ? "a room at Ron's" : "no roof of your own yet") :
        std::to_string(p.homes) + (p.homes == 1 ? " home, " : " homes, ") + grouped(p.property_value) + " kr";

    // WHEELS: a car of your own, then a garage of them, and the miles on them.
    const double wheels = (p.cars <= 0 ? std::min(20.0, p.km_driven) : std::min(80, 40 + 15 * (p.cars - 1)) + std::min(20.0, p.km_driven / 10));
    at(Pillar::Wheels) = clamp100(wheels);
    note(Pillar::Wheels) = (p.cars <= 0 ? std::string("no car of your own") : std::to_string(p.cars) + (p.cars == 1 ? " car" : " cars")) +
                           ", " + std::to_string(static_cast<int>(p.km_driven)) + " km";

    // SAVINGS: kronoj in hand, a quarter of the way for every tenfold (100 kr nothing, 1,000,000 kr all).
    const double money = static_cast<double>(std::max<std::int64_t>(p.money, 0));
    at(Pillar::Savings) = clamp100(money <= 100 ? 0.0 : 25.0 * std::log10(money / 100.0));
    note(Pillar::Savings) = grouped(p.money) + " kr in hand";

    // NAME: what the island knows you for.
    const double fame = std::min(30, 6 * p.race_wins) + std::min(30, 5 * p.street) +
                        std::min(40.0, 0.4 * std::max<double>(p.road == Road::None ? 0 : p.respect, p.notoriety));
    at(Pillar::Name) = clamp100(fame);
    note(Pillar::Name) = std::to_string(p.race_wins) + (p.race_wins == 1 ? " race won, " : " races won, ") + std::to_string(p.street) + " good turns" +
                         (p.notoriety >= 25 ? ", notorious" : "");

    int sum = 0;
    for (const int v : out.pillars) sum += v;
    out.score = static_cast<int>(std::lround(static_cast<double>(sum) / pillar_count));
    out.stage = stage_of(out.score);
    return out;
}

void Life::restore(const std::vector<std::string>& ids) {
    done_.clear();
    for (const auto& id : ids) if (is_life_id(id) && !met(id)) done_.push_back(id);
    catch_up_ = !met(ledger_id);
}

bool Life::met(const std::string& id) const { return std::find(done_.begin(), done_.end(), id) != done_.end(); }

int Life::best_stage() const {
    int best = 0;
    for (int s = 1; s < life_stage_count; ++s) if (met("life_stage" + std::to_string(s))) best = s;
    return best;
}

std::vector<Milestone> Life::milestones(const Progress& p) const {
    const bool cop = p.road == Road::Cop, gang = p.road == Road::Gang, brother = p.road == Road::Trucker;
    std::vector<Milestone> m;
    // Picolando: the ladder, the hot streak, the parties.
    m.push_back(counted("life_pizza_first", LifePath::Picolando, "Deliver your first pizza", 100, p.pizzas, 1));
    for (int g = 1; g < pizza::pizza_grade_count; ++g)
        m.push_back(counted("life_pizza_grade" + std::to_string(g), LifePath::Picolando, std::string("Make ") + pizza::pizza_grades[g].name,
                            static_cast<std::int64_t>(250) << (g - 1), p.pizzas, pizza::pizza_grades[g].deliveries));
    m.push_back(counted("life_pizza_streak", LifePath::Picolando, "Deliver 10 hot in a row", 750, p.pizza_streak, 10));
    m.push_back(counted("life_pizza_party", LifePath::Picolando, "Deliver 10 party orders", 1000, p.pizza_parties, 10));
    // Verda Transporto: the company's ladder.
    m.push_back(counted("life_haul_first", LifePath::Transporto, "Haul your first load", 150, p.loads, 1));
    for (int g = 1; g < truck_grade_count; ++g)
        m.push_back(counted("life_haul_grade" + std::to_string(g), LifePath::Transporto, std::string("Make ") + freight::truck_grades[g].name,
                            static_cast<std::int64_t>(400) * g * g, p.loads, freight::truck_grades[g].trips));
    m.push_back(counted("life_haul_100", LifePath::Transporto, "Haul 100 loads", 5000, p.loads, 100));
    // La Frateco de Kamionistoj.
    m.push_back(flag("life_frat_join", LifePath::Brotherhood, "Join the brotherhood", 500, brother || p.brotherhood));
    m.push_back(flag("life_frat_rig", LifePath::Brotherhood, "Drive a rig of your own", 500, p.rig));
    m.push_back(flag("life_frat_raise", LifePath::Brotherhood, "Win a raise on strike", 750, p.union_raise > 0));
    m.push_back(flag("life_frat_lupo", LifePath::Brotherhood, "Make Ŝosea Lupo", 2500, brother && p.rank >= 3));
    m.push_back(flag("life_frat_full", LifePath::Brotherhood, "Win every raise the union can", 2000, p.union_raise >= .249F));
    // The Policio.
    m.push_back(flag("life_cop_join", LifePath::Policio, "Join the Policio", 300, cop));
    m.push_back(flag("life_cop_badge", LifePath::Policio, "Make Patrolano", 750, cop && p.rank >= 1));
    m.push_back(flag("life_cop_force", LifePath::Policio, "Join the Gang Task Force", 1500, cop && p.task_force));
    m.push_back(counted("life_cop_arrests", LifePath::Policio, "Book 25 prisoners", 2500, p.arrests, 25));
    m.push_back(flag("life_cop_post", LifePath::Policio, "Open a Ŝosea Patrolo outpost", 2000, cop && p.outposts > 0));
    m.push_back(flag("life_cop_top", LifePath::Policio, "Make Komisaro", 6000, cop && p.rank >= 4));
    // A gang of La Mafio.
    m.push_back(flag("life_gang_join", LifePath::Gang, "Join a gang", 300, gang));
    m.push_back(flag("life_gang_bones", LifePath::Gang, "Earn your bones", 500, gang && p.bones));
    m.push_back(flag("life_gang_kapo", LifePath::Gang, "Make Kapo", 1500, gang && p.rank >= 2));
    m.push_back(counted("life_gang_towns", LifePath::Gang, "Hold a town", 2000, gang ? p.towns : 0, 1));
    m.push_back(flag("life_gang_estro", LifePath::Gang, "Make Estro", 6000, gang && p.rank >= 4));
    m.push_back(flag("life_gang_rule", LifePath::Gang, "Rule Verda", 10000, gang && p.rules_island));
    // The street: races, and a hand to whoever needs it.
    m.push_back(counted("life_street_race", LifePath::Street, "Win a street race", 500, p.race_wins, 1));
    m.push_back(counted("life_street_races", LifePath::Street, "Win 10 street races", 3000, p.race_wins, 10));
    m.push_back(counted("life_street_help", LifePath::Street, "Lend a hand on the street 10 times", 1500, p.street, 10));
    // La Fiŝkompanio: the company's ladder.
    m.push_back(counted("life_fish_first", LifePath::Fishing, "Bring in your first catch for the company", 150, p.fish_trips, 1));
    for (int g = 1; g < fishing_company::fish_grade_count; ++g)
        m.push_back(counted("life_fish_grade" + std::to_string(g), LifePath::Fishing, std::string("Make ") + fishing_company::fish_grades[g].name,
                            static_cast<std::int64_t>(400) * g * g, p.fish_trips, fishing_company::fish_grades[g].trips));
    m.push_back(counted("life_fish_50", LifePath::Fishing, "Bring in 50 catches", 5000, p.fish_trips, 50));
    for (auto& x : m) {
        x.done = met(x.id) || x.share >= 1;
        if (x.done) x.share = 1;
    }
    return m;
}

std::vector<CareerLine> Life::careers(const Progress& p) const {
    const auto all = milestones(p);
    std::vector<CareerLine> out;
    for (int i = 0; i < path_count; ++i) {
        CareerLine c;
        c.path = static_cast<LifePath>(i);
        for (const auto& m : all) {
            if (m.path != c.path) continue;
            ++c.milestones;
            if (m.done) ++c.milestones_met;
            else if (c.next.empty()) c.next = m.text + (m.count.empty() ? std::string() : " (" + m.count + ")");
        }
        switch (c.path) {
        case LifePath::Picolando:
            c.started = p.pizzas > 0;
            c.standing = c.started ? std::string(pizza::pizza_grades[std::clamp(p.pizza_grade, 0, pizza::pizza_grade_count - 1)].name) + ", " +
                                     std::to_string(p.pizzas) + " deliveries" : "sign on at a Picolando counter";
            break;
        case LifePath::Transporto:
            c.started = p.loads > 0;
            c.standing = c.started ? std::string(freight::truck_grades[std::clamp(p.truck_grade, 0, truck_grade_count - 1)].name) + ", " +
                                     std::to_string(p.loads) + " loads" : "sign on at the depot in Verda City";
            break;
        case LifePath::Brotherhood:
            c.started = p.road == Road::Trucker || p.brotherhood;
            c.standing = p.road == Road::Trucker ? std::string(trucker_ranks[std::clamp(p.rank, 0, 4)]) + ", union rate +" +
                                                   std::to_string(static_cast<int>(std::lround((.25 + p.union_raise) * 100))) + "%" :
                         p.brotherhood ? "out of the brotherhood" : "put the miles in, then see Ivo";
            break;
        case LifePath::Policio:
            c.started = p.road == Road::Cop;
            c.standing = c.started ? std::string(police_ranks[std::clamp(p.rank, 0, 4)]) + ", " + std::to_string(p.arrests) + " booked" :
                                     "a clean record and any station's desk";
            break;
        case LifePath::Gang:
            c.started = p.road == Road::Gang;
            c.standing = c.started ? std::string(gang_ranks[std::clamp(p.rank, 0, 4)]) + ", " + std::to_string(p.towns) +
                                     (p.towns == 1 ? " town held" : " towns held") : "a word with a boss at a hideout door";
            break;
        case LifePath::Street:
            c.started = p.race_wins > 0 || p.street > 0;
            c.standing = std::to_string(p.race_wins) + (p.race_wins == 1 ? " race won, " : " races won, ") + std::to_string(p.street) + " good turns";
            break;
        case LifePath::Fishing:
            c.started = p.fish_trips > 0;
            c.standing = c.started ? std::string(fishing_company::fish_grades[std::clamp(p.fish_grade, 0, fishing_company::fish_grade_count - 1)].name) + ", " +
                                     std::to_string(p.fish_trips) + (p.fish_trips == 1 ? " trip" : " trips") : "the boss on the quay in Suda Haveno or Porto Luma";
            break;
        }
        out.push_back(std::move(c));
    }
    return out;
}

LifeNews Life::update(const Progress& progress) {
    LifeNews news;
    if (!day_started_) { day_start_ = tally_of(progress); day_started_ = true; }
    const bool quiet = catch_up_;
    if (catch_up_) {
        catch_up_ = false;
        if (!met(ledger_id)) done_.push_back(ledger_id);
    }
    for (auto& m : milestones(progress)) {
        if (!m.done || met(m.id)) continue;
        done_.push_back(m.id);
        if (quiet) { ++news.caught_up; continue; }
        news.reward += m.reward;
        news.reached.push_back(std::move(m));
    }
    const int stage = summarise(progress).stage;
    if (quiet) {
        for (int s = best_stage() + 1; s <= stage; ++s) done_.push_back("life_stage" + std::to_string(s));
        return news;
    }
    if (stage > best_stage()) {
        for (int s = best_stage() + 1; s <= stage; ++s) done_.push_back("life_stage" + std::to_string(s));
        news.stage_up = stage;
        news.word = life_stages[stage].word;
    }
    return news;
}

Payday Life::payday(const Progress& p, const std::vector<std::int64_t>& homes) {
    Payday pay;
    const int rank = std::clamp(p.rank, 0, 4);
    const auto add = [&](std::string what, std::int64_t amount) {
        if (amount <= 0) return;
        pay.total += amount;
        pay.lines.push_back({std::move(what), amount});
    };
    if (p.road == Road::Cop) {
        add(std::string("Policio wage (") + police_ranks[rank] + ")", police_wage[static_cast<std::size_t>(rank)]);
        if (p.task_force) add("Task force allowance", task_force_allowance);
    } else if (p.road == Road::Gang) {
        add("The family's cut of " + std::to_string(p.towns) + (p.towns == 1 ? " town" : " towns"),
            static_cast<std::int64_t>(std::lround(gang_cut_per_town * p.towns * (1 + .25 * rank))));
    } else if (p.road == Road::Trucker) {
        add("The brotherhood's retainer", brotherhood_retainer[static_cast<std::size_t>(rank)]);
    }
    // Rent from every home but the one you live in (the dearest).
    if (homes.size() > 1) {
        std::vector<std::int64_t> let = homes;
        std::sort(let.begin(), let.end());
        let.pop_back();
        std::int64_t rent = 0;
        for (const auto price : let) rent += static_cast<std::int64_t>(std::lround(static_cast<double>(price) * rent_share));
        add("Rent from " + std::to_string(let.size()) + (let.size() == 1 ? " tenant" : " tenants"), rent);
    }
    return pay;
}

bool Life::payday_due(int day, float hour) {
    const int due = hour >= payday_hour ? day : day - 1;
    if (paid_day_ < 0) { paid_day_ = due; return false; }
    if (due <= paid_day_) return false;
    paid_day_ = due;
    return true;
}

std::string Life::day_review(const Progress& p) {
    const Tally now = tally_of(p), was = day_start_;
    const bool had = day_started_;
    day_start_ = now;
    day_started_ = true;
    if (!had) return {};
    std::vector<std::string> parts;
    const auto count = [&](int n, const char* one, const char* many) {
        if (n > 0) parts.push_back(std::to_string(n) + " " + (n == 1 ? one : many));
    };
    count(now.pizzas - was.pizzas, "delivery", "deliveries");
    count(now.loads - was.loads, "load hauled", "loads hauled");
    count(now.trips - was.trips, "fishing trip", "fishing trips");
    count((now.jobs - was.jobs) - (now.trips - was.trips), "job done", "jobs done");
    count(now.arrests - was.arrests, "prisoner booked", "prisoners booked");
    count(now.race_wins - was.race_wins, "race won", "races won");
    count(now.street - was.street, "good turn", "good turns");
    if (now.earned > was.earned) parts.push_back(grouped(now.earned - was.earned) + " kr earned");
    if (now.km - was.km >= 1) parts.push_back(std::to_string(static_cast<int>(now.km - was.km)) + " km driven");
    if (parts.empty()) return {};
    std::string out = "Yesterday: ";
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i == 0 ? "" : i + 1 == parts.size() ? " and " : ", ") + parts[i];
    return out + ".";
}

std::string remark(const Progress& p, std::uint32_t seed) {
    std::vector<std::string> said;
    const int rank = std::clamp(p.rank, 0, 4);
    if (p.road == Road::Cop) {
        said.push_back(rank >= 3 ? std::string("Good day, ") + police_ranks[rank] + ". My boy wants to join the Policio, because of you."
                                 : "Officer. Thank you for keeping the streets quiet - mostly.");
        if (p.task_force) said.push_back("You're on the Gang Task Force? Be careful. Those boys don't play by any rules.");
    }
    if (p.notoriety >= 40) said.push_back("I know who you are. I don't want any trouble. Truly.");
    else if (p.road == Road::Gang) {
        said.push_back(rank >= 3 ? "The whole street knows whose word you carry. We keep our heads down and our doors shut."
                                 : "Those colours... my nephew runs with a crew too. If you see him, tell him to call his mother.");
        if (p.towns > 0) said.push_back("Your people run this town now? Then keep the peace. That's all we ask.");
    }
    if (p.pizza_grade >= 3) said.push_back(std::string("The ") + pizza::pizza_grades[std::clamp(p.pizza_grade, 0, pizza::pizza_grade_count - 1)].name +
                                           " in person! The Diabla you brought last week was still too hot to touch.");
    else if (p.pizzas >= 5) said.push_back("Aren't you the Picolando driver? Hot pizza, quick feet. The kids love you.");
    if (p.road == Road::Trucker) said.push_back("The brotherhood's holding out for fair pay. Good. Loyalty goes both ways - somebody has to remind the bosses.");
    else if (p.loads >= 12) said.push_back("Saw your rig on the highway. You drive it like it's your own.");
    if (p.race_wins >= 3) said.push_back("You're the one who wins on the ring road at night! My boy watches from the bridge. Don't tell his mother.");
    if (p.street >= 3) said.push_back("You helped my neighbour when her car broke down. Dankon - not everyone stops.");
    if (p.homes >= 2) said.push_back("They say you own half a street now. Be a fair landlord - fix things when they break.");
    if (p.money >= 100000) said.push_back("All that money, and you still stop to talk to us. That's a good Verdan.");
    if (p.cars >= 2) said.push_back("How many cars does one person need? ...Can I sit in the red one?");
    const int stage = stage_of(summarise(p).score);
    if (stage == 0 && p.hours < 2) said.push_back("You're the one the towboat brought in! Bonvenon hejmen. Welcome home - whoever you are.");
    if (stage >= 4) said.push_back("They say you're somebody on Verda now. Niaj geavoj venis de ĉie - and look what you made here.");
    if (said.empty()) return {};
    return said[seed % said.size()];
}

} // namespace outland::game::campaign
