#include "outland/game/life/Verdans.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>

namespace outland::game::life {
namespace {
std::vector<std::string> split(const std::string& text, char by) {
    std::vector<std::string> out;
    std::string part;
    std::istringstream in(text);
    while (std::getline(in, part, by)) out.push_back(part);
    if (!text.empty() && text.back() == by) out.emplace_back();
    return out;
}
bool occupation_from(const std::string& name, Occupation& out) {
    static const std::pair<const char*, Occupation> names[]{
        {"mechanic", Occupation::Mechanic}, {"dockworker", Occupation::Dockworker}, {"factory", Occupation::FactoryWorker},
        {"shopkeeper", Occupation::Shopkeeper}, {"publican", Occupation::Publican}, {"pastor", Occupation::Pastor},
        {"doctor", Occupation::Doctor}, {"clerk", Occupation::Clerk}, {"farmer", Occupation::Farmer},
        {"retired", Occupation::Retired}, {"unemployed", Occupation::Unemployed}};
    for (const auto& [key, value] : names) if (name == key) { out = value; return true; }
    return false;
}
bool temper_from(const std::string& name, Temper& out) {
    static const std::pair<const char*, Temper> names[]{
        {"warm", Temper::Warm}, {"gruff", Temper::Gruff}, {"chatty", Temper::Chatty},
        {"shy", Temper::Shy}, {"proud", Temper::Proud}, {"wry", Temper::Wry}};
    for (const auto& [key, value] : names) if (name == key) { out = value; return true; }
    return false;
}
std::uint64_t hash(const std::string& text) {
    std::uint64_t h = 1469598103934665603ULL;
    for (const char c : text) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    return h;
}
}

bool parse_verdans(const std::string& text, std::vector<Verdan>& cast, std::string& error) {
    cast.clear();
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line)) { error = "verdans: empty roster"; return false; }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const auto header = split(line, '\t');
    const auto column = [&](const char* name) {
        const auto at = std::find(header.begin(), header.end(), name);
        return at == header.end() ? -1 : static_cast<int>(at - header.begin());
    };
    const int id = column("id"), first = column("first"), family = column("family"), body = column("body"),
              tint = column("tint"), town = column("town"), job = column("occupation"), temper = column("temper"),
              gift = column("gift"), intro = column("intro"), lines = column("lines");
    for (const int c : {id, first, family, body, tint, town, job, temper, gift, intro, lines})
        if (c < 0) { error = "verdans: missing column"; return false; }
    int row = 1;
    while (std::getline(in, line)) {
        ++row;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const auto cells = split(line, '\t');
        if (cells.size() < header.size()) { error = "verdans: row " + std::to_string(row) + " is short"; return false; }
        Verdan v;
        v.id = cells[static_cast<std::size_t>(id)];
        v.first_name = cells[static_cast<std::size_t>(first)];
        v.family_name = cells[static_cast<std::size_t>(family)];
        v.body = cells[static_cast<std::size_t>(body)];
        v.town = cells[static_cast<std::size_t>(town)];
        const auto& colour = cells[static_cast<std::size_t>(tint)];
        if (!colour.empty() && colour != "-") v.outfit = "verdan_" + v.id;
        if (!occupation_from(cells[static_cast<std::size_t>(job)], v.occupation)) { error = "verdans: " + v.id + ": unknown occupation"; return false; }
        if (!temper_from(cells[static_cast<std::size_t>(temper)], v.temper)) { error = "verdans: " + v.id + ": unknown temper"; return false; }
        try { v.gift = std::max(0, std::stoi(cells[static_cast<std::size_t>(gift)])); }
        catch (...) { error = "verdans: " + v.id + ": bad gift"; return false; }
        v.intro = cells[static_cast<std::size_t>(intro)];
        for (auto& said : split(cells[static_cast<std::size_t>(lines)], '|')) if (!said.empty()) v.lines.push_back(said);
        if (v.id.empty() || v.first_name.empty() || v.body.empty() || v.intro.empty() || v.lines.empty()) {
            error = "verdans: row " + std::to_string(row) + " is incomplete";
            return false;
        }
        if (std::any_of(cast.begin(), cast.end(), [&](const Verdan& o) { return o.id == v.id; })) {
            error = "verdans: " + v.id + " twice";
            return false;
        }
        cast.push_back(std::move(v));
    }
    return true;
}

bool load_verdans(const std::string& path, std::vector<Verdan>& cast, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) { error = "verdans: cannot open " + path; return false; }
    std::ostringstream text;
    text << file.rdbuf();
    return parse_verdans(text.str(), cast, error);
}

int seat_verdans(Island& island, const std::vector<Verdan>& cast) {
    for (auto& r : island.residents) r.verdan = -1;
    int seated = 0;
    for (std::size_t k = 0; k < cast.size(); ++k) {
        const auto& v = cast[k];
        const auto town = std::find(island.settlement_ids.begin(), island.settlement_ids.end(), v.town);
        if (town == island.settlement_ids.end()) continue;
        const int settlement = static_cast<int>(town - island.settlement_ids.begin());
        // Everyone free in their town: someone in their line of work first, then anyone; the
        // pick among them is fixed by the Verdan's id, so the same map always seats them alike.
        Resident* best = nullptr;
        int best_rank = 3;
        std::uint64_t best_key = 0;
        for (auto& r : island.residents) {
            if (r.settlement != settlement || r.verdan >= 0 || r.faction == Faction::Police || r.faction == Faction::Krimulo ||
                r.occupation == Occupation::PoliceOfficer || r.home < 0)
                continue;
            const int rank = r.occupation == v.occupation ? 0 : 1;
            const std::uint64_t key = hash(v.id + ":" + std::to_string(r.id));
            if (!best || rank < best_rank || (rank == best_rank && key < best_key)) { best = &r; best_rank = rank; best_key = key; }
        }
        if (!best) continue;
        best->verdan = static_cast<int>(k);
        best->first_name = v.first_name;
        best->family_name = v.family_name;
        best->character_id = v.body;
        best->female = v.body.find("female") != std::string::npos;
        ++seated;
    }
    return seated;
}

std::string verdan_says(const Verdan& v, const TalkContext& context) {
    const auto quote = [&](const std::string& said) { return v.full_name() + ": \"" + said + "\""; };
    if (context.frightened) {
        switch (v.temper) {
            case Temper::Gruff: return quote("Not now. Somebody's shooting. Get down or get lost.");
            case Temper::Shy: return quote("I - I can't. Did you hear that? I'm going home.");
            case Temper::Proud: return quote("In MY town? Someone call the Policio. Now.");
            case Temper::Wry: return quote("Lovely weather for a gunfight. Excuse me while I'm elsewhere.");
            default: return quote("Did you hear the shots? Stay off the street, please, stay safe.");
        }
    }
    if (context.met == 0) return quote(v.intro);
    // A greeting by temper (and the hour), then something of their own in turn.
    std::string hello;
    const bool friendly = context.met >= friend_talks;
    switch (v.temper) {
        case Temper::Warm: hello = friendly ? "There's my friend! " : "Good to see you again. "; break;
        case Temper::Gruff: hello = friendly ? "You again. Good. " : "Hm. "; break;
        case Temper::Chatty: hello = friendly ? "Oh, my favourite listener! " : "Oh, it's you! Listen - "; break;
        case Temper::Shy: hello = friendly ? "Hello, friend. " : "Oh. Hello. "; break;
        case Temper::Proud: hello = friendly ? "Ah, a person of taste returns. " : "You again. "; break;
        case Temper::Wry: hello = friendly ? "My favourite troublemaker. " : "Back for more? "; break;
    }
    if (context.night && v.temper != Temper::Chatty) hello += "Late, isn't it? ";
    if (context.activity == Activity::Work && v.temper == Temper::Gruff) hello += "I'm working. Quick. ";
    // Every third talk, what they've heard about you (the life you're building), if anything.
    if (!context.remark.empty() && context.met % 3 == 2) return quote(hello + context.remark);
    const auto& said = v.lines[static_cast<std::size_t>(context.met - 1) % v.lines.size()];
    return quote(hello + said);
}

bool Acquaintances::talked(const std::string& id) {
    const int before = met(id);
    met_[id] = before + 1;
    return before + 1 == friend_talks;
}

int Acquaintances::met(const std::string& id) const {
    const auto at = met_.find(id);
    return at == met_.end() ? 0 : at->second;
}

int Acquaintances::friends() const {
    return static_cast<int>(std::count_if(met_.begin(), met_.end(), [](const auto& m) { return m.second >= friend_talks; }));
}

std::string Acquaintances::serialise() const {
    std::string out;
    for (const auto& [id, count] : met_) out += id + " " + std::to_string(count) + "\n";
    return out;
}

void Acquaintances::parse(const std::string& text) {
    met_.clear();
    std::istringstream in(text);
    std::string id;
    int count = 0;
    while (in >> id >> count) if (count > 0) met_[id] = count;
}

} // namespace outland::game::life
