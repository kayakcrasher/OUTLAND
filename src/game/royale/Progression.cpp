#include "outland/game/royale/Progression.hpp"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <sstream>

namespace outland::game::royale {
namespace {
std::uint64_t mix(std::uint64_t z) {
    z += 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
bool safe_id(const std::string& id) {
    return id.size() < 48 && std::all_of(id.begin(), id.end(), [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; });
}
}

const char* cosmetic_kind_name(CosmeticKind kind) {
    switch (kind) {
        case CosmeticKind::Hat: return "HAT";
        case CosmeticKind::Outfit: return "OUTFIT";
        case CosmeticKind::Chute: return "PARACHUTE";
    }
    return "";
}

const std::vector<Cosmetic>& cosmetics() {
    static const std::vector<Cosmetic> all{
        {"hat_cowboy", "Vakera ĉapelo (cattleman's hat)", CosmeticKind::Hat, 2, "model:assets/verda/ranch/cowboy_hat.glb"},
        {"chute_red", "Ruĝa (red)", CosmeticKind::Chute, 3, "", {214, 48, 40, 255}},
        {"outfit_stilo", "Stilo 07 (street clothes)", CosmeticKind::Outfit, 4, "look_character_07"},
        {"hat_campaign", "Kampanja ĉapelo (campaign hat)", CosmeticKind::Hat, 5, "model:assets/verda/ranch/trooper_hat.glb"},
        {"chute_gold", "Ora (gold)", CosmeticKind::Chute, 6, "", {236, 186, 46, 255}},
        {"outfit_hazmat", "Protekta kostumo (hazmat suit)", CosmeticKind::Outfit, 7, "look_character_27_hm"},
        {"hat_helmet", "Kasko (combat helmet)", CosmeticKind::Hat, 8, "helmet"},
        {"chute_night", "Nokta (night black)", CosmeticKind::Chute, 10, "", {38, 40, 48, 255}},
        {"outfit_stilo12", "Stilo 12 (street clothes)", CosmeticKind::Outfit, 11, "look_character_12"},
        {"hat_chief", "Ĉefa kaskedo (Chief's cap)", CosmeticKind::Hat, 12, "chief"},
        {"chute_sky", "Ĉiela (sky blue)", CosmeticKind::Chute, 14, "", {70, 150, 230, 255}},
        {"outfit_mano", "Kostumo de la Verda Mano (suit)", CosmeticKind::Outfit, 15, "look_verda_mano_kapo"},
        {"chute_rainbow", "Ĉielarka (rainbow)", CosmeticKind::Chute, 20, "", {255, 255, 255, 255}, true},
    };
    return all;
}

const Cosmetic* cosmetic(const std::string& id) {
    for (const auto& c : cosmetics()) if (c.id == id) return &c;
    return nullptr;
}

std::vector<const Cosmetic*> unlocked_at(int level) {
    std::vector<const Cosmetic*> out;
    for (const auto& c : cosmetics()) if (c.level == level) out.push_back(&c);
    return out;
}

const std::string& Loadout::slot(CosmeticKind kind) const {
    return kind == CosmeticKind::Hat ? hat : kind == CosmeticKind::Outfit ? outfit : chute;
}
std::string& Loadout::slot(CosmeticKind kind) {
    return kind == CosmeticKind::Hat ? hat : kind == CosmeticKind::Outfit ? outfit : chute;
}

bool Progression::wear(CosmeticKind kind, const std::string& id, int level) {
    if (id.empty()) { loadout.slot(kind).clear(); return true; }
    const auto* c = cosmetic(id);
    if (!c || c->kind != kind || c->level > level) return false;
    loadout.slot(kind) = id;
    return true;
}

int Progression::today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    // Days since the epoch by the local calendar.
    const int y = local.tm_year + 1900, m = local.tm_mon + 1, d = local.tm_mday;
    const int a = (14 - m) / 12, yy = y + 4800 - a, mm = m + 12 * a - 3;
    const long jdn = d + (153L * mm + 2) / 5 + 365L * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
    return static_cast<int>(jdn - 2440588);
}

Challenge Progression::make(ChallengeKind kind, int tier) {
    tier = std::clamp(tier, 0, 2);
    Challenge c;
    c.kind = kind;
    const auto set = [&](std::array<int, 3> targets, std::array<int, 3> xps, const std::string& before, const std::string& after) {
        c.target = targets[static_cast<std::size_t>(tier)];
        c.xp = xps[static_cast<std::size_t>(tier)];
        c.text = before + std::to_string(c.target) + after;
    };
    switch (kind) {
        case ChallengeKind::Kills: set({5, 10, 20}, {300, 550, 1000}, "Get ", " kills"); break;
        case ChallengeKind::ShotgunKills: set({2, 4, 8}, {300, 500, 900}, "Get ", " kills with a shotgun"); break;
        case ChallengeKind::PistolKills: set({2, 4, 8}, {300, 500, 900}, "Get ", " kills with a pistol"); break;
        case ChallengeKind::RifleKills: set({3, 6, 12}, {300, 500, 900}, "Get ", " kills with a rifle"); break;
        case ChallengeKind::LongShots: set({1, 2, 4}, {300, 550, 1000}, "Get ", " kills from 100 m or more"); break;
        case ChallengeKind::MultiKills: set({1, 2, 3}, {350, 600, 900}, "Get ", " double kills (or better)"); break;
        case ChallengeKind::Medals: set({3, 6, 12}, {300, 500, 900}, "Earn ", " medals"); break;
        case ChallengeKind::SupplyDrops: set({1, 2, 4}, {300, 550, 1000}, "Loot ", " supply drops"); break;
        case ChallengeKind::TopTens: set({1, 2, 4}, {250, 450, 850}, "Finish in the top 10 ", " times"); break;
        case ChallengeKind::Wins: set({1, 1, 2}, {800, 800, 1500}, "Win ", " matches"); break;
        case ChallengeKind::SurviveMinutes: set({6, 10, 15}, {250, 450, 800}, "Survive ", " minutes in one match"); break;
        case ChallengeKind::DriveMetres:
            set({2000, 4000, 8000}, {250, 400, 700}, "", "");
            c.text = "Drive " + std::to_string(c.target / 1000) + " km in matches";
            break;
        case ChallengeKind::Count: break;
    }
    if (kind == ChallengeKind::TopTens && c.target == 1) c.text = "Finish in the top 10";
    if (kind == ChallengeKind::Wins && c.target == 1) c.text = "Win a match";
    if (kind == ChallengeKind::LongShots && c.target == 1) c.text = "Get a kill from 100 m or more";
    if (kind == ChallengeKind::MultiKills && c.target == 1) c.text = "Get a double kill (or better)";
    if (kind == ChallengeKind::SupplyDrops && c.target == 1) c.text = "Loot a supply drop";
    return c;
}

std::array<Challenge, Progression::daily> Progression::pick(int day) {
    std::array<Challenge, daily> out{};
    std::uint64_t h = mix(static_cast<std::uint64_t>(day) * 0x51ab9ULL + 77);
    std::vector<ChallengeKind> pool;
    for (int k = 0; k < static_cast<int>(ChallengeKind::Count); ++k) pool.push_back(static_cast<ChallengeKind>(k));
    // One easy, one middling, one hard; never the same kind twice in a day.
    for (int i = 0; i < daily; ++i) {
        h = mix(h);
        const auto at = static_cast<std::ptrdiff_t>(h % pool.size());
        out[static_cast<std::size_t>(i)] = make(pool[static_cast<std::size_t>(at)], i);
        pool.erase(pool.begin() + at);
    }
    return out;
}

void Progression::roll(int day) {
    if (day == day_) return;
    day_ = day;
    challenges_ = pick(day);
}

std::vector<Challenge> Progression::add(ChallengeKind kind, int amount) {
    std::vector<Challenge> finished;
    if (amount <= 0) return finished;
    for (auto& c : challenges_) {
        if (c.done || c.kind != kind) continue;
        c.progress = kind == ChallengeKind::SurviveMinutes ? std::max(c.progress, amount) : c.progress + amount;
        c.progress = std::min(c.progress, c.target);
        if (c.progress >= c.target) { c.done = true; finished.push_back(c); }
    }
    return finished;
}

std::string Progression::serialise() const {
    std::ostringstream out;
    out << "OUTLAND_ROYALE_PROGRESS 1\n";
    out << "day " << day_ << '\n';
    for (const auto& c : challenges_) out << "challenge " << c.progress << ' ' << (c.done ? 1 : 0) << '\n';
    out << "hat " << (loadout.hat.empty() ? "-" : loadout.hat) << '\n';
    out << "outfit " << (loadout.outfit.empty() ? "-" : loadout.outfit) << '\n';
    out << "chute " << (loadout.chute.empty() ? "-" : loadout.chute) << '\n';
    return out.str();
}

bool Progression::parse(const std::string& text, Progression& p) {
    std::istringstream in(text);
    std::string line;
    if (!std::getline(in, line) || line != "OUTLAND_ROYALE_PROGRESS 1") return false;
    Progression read;
    std::size_t next = 0;
    while (std::getline(in, line)) {
        std::istringstream words(line);
        std::string key;
        words >> key;
        if (key == "day") {
            int day = -1;
            if (!(words >> day) || day < 0) return false;
            read.day_ = day;
            read.challenges_ = pick(day);
        } else if (key == "challenge") {
            int progress = 0, done = 0;
            if (read.day_ < 0 || next >= read.challenges_.size() || !(words >> progress >> done)) return false;
            auto& c = read.challenges_[next++];
            c.progress = std::clamp(progress, 0, c.target);
            c.done = done == 1 && c.progress >= c.target;
        } else if (key == "hat" || key == "outfit" || key == "chute") {
            std::string id;
            if (!(words >> id)) return false;
            if (id == "-") id.clear();
            const auto kind = key == "hat" ? CosmeticKind::Hat : key == "outfit" ? CosmeticKind::Outfit : CosmeticKind::Chute;
            const auto* c = id.empty() ? nullptr : cosmetic(id);
            if (!id.empty() && (!safe_id(id) || !c || c->kind != kind)) continue;   // an unknown one: back to the default
            read.loadout.slot(kind) = id;
        }
    }
    p = read;
    return true;
}

} // namespace outland::game::royale
