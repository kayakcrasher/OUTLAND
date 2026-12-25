#include "outland/game/nets/Nets.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>

namespace outland::game::nets {
namespace {
struct Kind { int level, xp; };   // level 0: not for nets
// In the order of fishing::Species.
constexpr std::array<Kind, fishing::species_count> kinds{{
    {5, 14}, {1, 10}, {15, 26}, {8, 24},      // skombro, haringo, moruo, angilo
    {1, 8}, {25, 32}, {12, 22}, {20, 34},     // sardino, marlupo, orbremo, polpo
    {32, 40}, {40, 60}, {}, {}, {}, {},       // barakudo, diablofiŝo; sharks, tuna, swordfish, sunfish: the rod's
}};
float uniform(std::mt19937& rng, float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
const std::array<int, max_level + 1>& ladder() {
    static const auto steps = [] {
        std::array<int, max_level + 1> total{};
        double step = 60;
        for (int level = 2; level <= max_level; ++level) {
            total[static_cast<std::size_t>(level)] = total[static_cast<std::size_t>(level - 1)] + static_cast<int>(std::lround(step / 5) * 5);
            step *= 1.12;
        }
        return total;
    }();
    return steps;
}
}

int xp_for(int level) { return ladder()[static_cast<std::size_t>(std::clamp(level, 1, max_level))]; }
int level_of(int xp) {
    int level = 1;
    while (level < max_level && xp >= xp_for(level + 1)) ++level;
    return level;
}
int needs(Water water) { return water == Water::Deep ? 30 : water == Water::Open ? 10 : 1; }
int needs(Species species) { return kinds[static_cast<std::size_t>(species)].level; }
int xp_of(Species species) { return kinds[static_cast<std::size_t>(species)].xp; }
float chance(int level) { return .45F + .40F * static_cast<float>(std::clamp(level, 1, max_level) - 1) / (max_level - 1); }
float pair(int level) { return .30F * static_cast<float>(std::clamp(level, 1, max_level) - 1) / (max_level - 1); }

float Skill::progress() const {
    const int at = level();
    if (at >= max_level) return 1;
    return static_cast<float>(xp - xp_for(at)) / static_cast<float>(xp_for(at + 1) - xp_for(at));
}
std::string Skill::serialise() const { return "NETS 1 " + std::to_string(xp) + "\n"; }
bool Skill::parse(std::string_view text) {
    constexpr std::string_view head = "NETS 1 ";
    if (!text.starts_with(head)) return false;
    text.remove_prefix(head.size());
    int read = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), read);
    if (error != std::errc{} || read < 0 || (end != text.data() + text.size() && *end != '\n' && *end != '\r')) return false;
    xp = read;
    return true;
}
std::string opened_at(int level) {
    std::string open;
    const auto add = [&](const std::string& what) { open += (open.empty() ? "" : ", ") + what; };
    if (level > 1) for (const auto water : {Water::Open, Water::Deep}) if (needs(water) == level) add(std::string("the ") + fishing::water_name(water));
    for (std::size_t i = 0; i < kinds.size(); ++i)
        if (kinds[i].level == level) {
            const auto& fish = fishing::info(static_cast<Species>(i));
            add(std::string(fish.name) + " (" + fish.english + ")");
        }
    return open;
}

std::array<int, fishing::species_count> weights(Water water, int hour, int level) {
    auto w = fishing::weights(water, hour);
    for (std::size_t i = 0; i < w.size(); ++i) if (kinds[i].level == 0 || kinds[i].level > level) w[i] = 0;
    return w;
}
std::optional<Catch> roll(Water water, int hour, int level, std::mt19937& rng) {
    const auto w = weights(water, hour, level);
    int total = 0;
    for (const int n : w) total += n;
    if (total <= 0) return std::nullopt;
    int pick = std::uniform_int_distribution<int>(0, total - 1)(rng);
    std::size_t i = 0;
    while (pick >= w[i]) pick -= w[i++];
    const auto species = static_cast<Species>(i);
    const auto& fish = fishing::info(species);
    // A net takes them as they come: mostly small ones.
    const float size = std::pow(uniform(rng, 0, 1), 2.2F);
    return Catch{species, std::clamp(fish.min_kg + (fish.max_kg - fish.min_kg) * size, fish.min_kg, fish.max_kg), size > .9F};
}

float Shoal::strength() const { return id ? std::clamp(std::min(age / 6, left / 12), 0.0F, 1.0F) : 0; }
void Shoals::clear() { shoals_ = {}; look_ = 0; }
const Shoal* Shoals::find(unsigned id) const {
    for (const auto& s : shoals_) if (id && s.id == id) return &s;
    return nullptr;
}
const Shoal* Shoals::near(Vector3 boat) const {
    const Shoal* best = nullptr;
    float range = reach;
    for (const auto& s : shoals_) if (s.id)
        if (const float d = std::hypot(s.at.x - boat.x, s.at.z - boat.z); d < range) range = d, best = &s;
    return best;
}
const Shoal* Shoals::closest(Vector3 boat, int level) const {
    const Shoal* best = nullptr;
    float range = std::numeric_limits<float>::max();
    for (const auto& s : shoals_) if (s.id && needs(s.water) <= level)
        if (const float d = std::hypot(s.at.x - boat.x, s.at.z - boat.z); d < range) range = d, best = &s;
    return best;
}
void Shoals::put(Vector3 at, Water water, float left) {
    auto slot = std::find_if(shoals_.begin(), shoals_.end(), [](const Shoal& s) { return s.id == 0; });
    if (slot == shoals_.end()) slot = shoals_.begin();
    *slot = {at, water, left, 0, next_++};
}
void Shoals::update(float dt, Vector3 boat, int level, const Sea& sea, std::mt19937& rng) {
    int here = 0, open = 0;
    for (auto& s : shoals_) {
        if (!s.id) continue;
        s.left -= dt;
        s.age += dt;
        if (s.left <= 0 || std::hypot(s.at.x - boat.x, s.at.z - boat.z) > forget) {s = {}; continue;}
        ++here;
        if (needs(s.water) <= level) ++open;
    }
    // One look round the sea for the next, now and then: quicker while there is little to fish.
    if (here == static_cast<int>(shoals_.size()) || (look_ -= dt) > 0) return;
    look_ = open < 2 ? .4F : 5;
    const float bearing = uniform(rng, 0, 2 * PI), far = uniform(rng, nearest, open == 0 ? nearest * 3 : furthest);
    const Vector3 at{boat.x + std::sin(bearing) * far, boat.y, boat.z + std::cos(bearing) * far};
    for (const auto& s : shoals_) if (s.id && std::hypot(s.at.x - at.x, s.at.z - at.z) < apart) return;
    const auto water = sea(at.x, at.z);
    // Grounds beyond the fisher's level show themselves too, but never in place of the ones within it.
    if (!water || (needs(*water) > level && open < 2)) return;
    put(at, *water, uniform(rng, shortest, longest));
}

void Netting::start(const Shoal& shoal) {
    shoal_ = shoal.id;
    time_ = 0;
    since_catch_ = 1e9F;
    last_ = {};
}
Event Netting::update(float dt, const Shoals& shoals, int level, int hour, int room, std::mt19937& rng) {
    if (!active()) return Event::None;
    const auto* shoal = shoals.find(shoal_);
    if (!shoal) {stop(); return Event::Moved;}
    if (room <= 0) {stop(); return Event::Full;}
    time_ += dt;
    since_catch_ += dt;
    if (time_ < period) return Event::None;
    time_ = std::fmod(time_, period);
    last_ = {};
    if (uniform(rng, 0, 1) >= chance(level)) return Event::Empty;
    const int most = uniform(rng, 0, 1) < pair(level) ? 2 : 1;
    for (int n = 0; n < most; ++n) {
        const auto fish = roll(shoal->water, hour, level, rng);
        if (!fish || fishing::hold_space(fish->species) > room) break;
        room -= fishing::hold_space(fish->species);
        last_.fish[static_cast<std::size_t>(last_.count++)] = *fish;
        last_.xp += xp_of(fish->species);
    }
    if (!last_.count) return Event::Empty;
    since_catch_ = 0;
    return Event::Caught;
}
}
