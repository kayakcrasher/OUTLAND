#include "outland/game/aquarium/Aquarium.hpp"
#include "outland/world/VerdaLayout.hpp"
#include <cmath>
#include <sstream>

namespace outland::game::aquarium {
namespace {
constexpr float sea = world::layout::sea_level;
std::uint32_t mix(std::uint32_t h) {
    h ^= h >> 16; h *= 0x7feb352dU; h ^= h >> 15; h *= 0x846ca68bU;
    return h ^ (h >> 16);
}
}

// Tanks: 0 Granda Oceano, 1 Haveno, 2 Roka Bordo, 3 Malferma Maro (world::aquarium::tanks).
const std::array<Lost, lost_count> lost{{
    // Haveno's: in the harbours, a few metres off something to stand on (a quay's edge, a pier, a
    // slipway's jetty, the breakwater): net them from there, or swim.
    {Species::Skombro, 1, {148.2F, sea, 2141.2F}, Reach::Quay, "under the quay at Haveno de Suda"},
    {Species::Skombro, 1, {2256.2F, sea, -416.8F}, Reach::Quay, "along the pontoons at Boatejo Porto Luma"},
    {Species::Haringo, 1, {228.7F, sea, 2142.1F}, Reach::Quay, "among the trawlers off Kajo de Suda"},
    {Species::Haringo, 1, {2240.8F, sea, -524.2F}, Reach::Quay, "off the fishers' quay at Porto Luma"},
    {Species::Sardino, 1, {31.8F, sea, 2148.2F}, Reach::Quay, "by the jetty at Lanĉejo Suda Haveno"},
    {Species::Sardino, 1, {-7, sea, -2700}, Reach::Quay, "under the pier at Espera Strando"},
    {Species::Sardino, 1, {72, sea, 2190}, Reach::Quay, "inside the breakwater, Haveno de Suda"},
    {Species::Angilo, 1, {-2182, sea, -19}, Reach::Quay, "by the jetty at Lanĉejo Roka"},
    // Roka Bordo's: round the stonework and the jetties (Roka's own rocks are cliffs, too high to
    // net from).
    {Species::Marlupo, 2, {60, sea, 2240}, Reach::Shore, "off the outside of the breakwater, Suda Haveno"},
    {Species::Marlupo, 2, {2142.9F, sea, -535.1F}, Reach::Shore, "by the jetty at Lanĉejo Porto Luma"},
    {Species::Orbremo, 2, {6, sea, -2680}, Reach::Shore, "off the east side of the pier at Espera Strando"},
    {Species::Orbremo, 2, {128.8F, sea, 2243.8F}, Reach::Shore, "round Suda Lumturo"},
    {Species::Polpo, 2, {-254.5F, sea, -2615.1F}, Reach::Shore, "under the jetty at Lanĉejo Espera Strando"},
    {Species::Moruo, 2, {2275.2F, sea, -414.9F}, Reach::Shore, "off the end of the pontoons at Boatejo Porto Luma"},
    // Malferma Maro's: out on the open sea (a boat).
    {Species::Barakudo, 3, {300, sea, 2400}, Reach::Open, "out past Suda Haveno's harbour"},
    {Species::Barakudo, 3, {2500, sea, -300}, Reach::Open, "out off Porto Luma"},
    {Species::Diablofiso, 3, {-2450, sea, 300}, Reach::Open, "out off Roka"},
    // Granda Oceano's: far out in the deep (a boat, and a long way).
    {Species::Blusarko, 0, {0, sea, 2800}, Reach::Deep, "far out to the south"},
    {Species::Tinuso, 0, {2800, sea, -600}, Reach::Deep, "far out to the east"},
    {Species::Tinuso, 0, {-2800, sea, -200}, Reach::Deep, "far out to the west"},
    {Species::Glavfiso, 0, {300, sea, -3100}, Reach::Deep, "far out to the north, past Espera Strando"},
    {Species::Sunfiso, 0, {-1300, sea, 2850}, Reach::Deep, "far out to the south-west"},   // (out past the new headland and islets: world/coast)
}};

int school(Species species) {
    switch (species) {
        case Species::Sardino: return 12;
        case Species::Haringo: return 8;
        case Species::Skombro: return 5;
        case Species::Orbremo: return 3;
        case Species::Marlupo: case Species::Barakudo: case Species::Tinuso: return 2;
        default: return 1;
    }
}

float seen_radius(std::size_t index) { return lost[index].reach == Reach::Deep ? 160.0F : lost[index].reach == Reach::Open ? 90.0F : 45.0F; }

Vector3 seen_centre(std::size_t index) {
    // Off the fish by up to two-thirds of the circle, the same way every time.
    const auto h = mix(static_cast<std::uint32_t>(index) * 2654435761U + 17U);
    const float a = static_cast<float>(h % 6283U) / 1000.0F, r = seen_radius(index) * .66F * static_cast<float>((h >> 13) % 1000U) / 1000.0F;
    const auto& f = lost[index];
    return {f.at.x + std::cos(a) * r, f.at.y, f.at.z + std::sin(a) * r};
}

float net_reach(Reach reach) { return reach == Reach::Quay ? 6.0F : reach == Reach::Shore ? 5.0F : 7.0F; }

std::int64_t reward(Species species) {
    const auto& kind = fishing::info(species);
    if (kind.heavy >= .7F) return 2500;
    if (kind.heavy >= .15F || kind.max_kg >= 9) return 900;
    return 300;
}

bool Hunt::net(std::size_t i) {
    if (i >= lost_count || states_[i] != State::Lost) return false;
    states_[i] = State::Carried;
    started_ = true;
    return true;
}

int Hunt::carried() const {
    int n = 0;
    for (const auto s : states_) n += s == State::Carried;
    return n;
}

int Hunt::home() const {
    int n = 0;
    for (const auto s : states_) n += s == State::Home;
    return n;
}

std::int64_t Hunt::deliver() {
    std::int64_t pay = 0;
    const bool was_done = done();
    for (std::size_t i = 0; i < lost_count; ++i)
        if (states_[i] == State::Carried) {states_[i] = State::Home; pay += reward(lost[i].species);}
    if (!was_done && done()) pay += all_home_bonus;
    return pay;
}

int Hunt::home_in(int tank) const {
    int n = 0;
    for (std::size_t i = 0; i < lost_count; ++i) n += lost[i].tank == tank && states_[i] == State::Home;
    return n;
}

int Hunt::nearest_lost(Vector3 p, float radius) const {
    int best = -1;
    float d = radius;
    for (std::size_t i = 0; i < lost_count; ++i) {
        if (states_[i] != State::Lost) continue;
        const float f = std::hypot(lost[i].at.x - p.x, lost[i].at.z - p.z);
        if (f < d) {d = f; best = static_cast<int>(i);}
    }
    return best;
}

std::string Hunt::serialise() const {
    if (!started_ && home() == 0 && carried() == 0) return {};
    std::string out = "v1 ";
    out += started_ ? 'S' : 's';
    out += ' ';
    for (const auto s : states_) out += s == State::Lost ? '0' : s == State::Carried ? 'c' : 'h';
    return out;
}

bool Hunt::parse(const std::string& text) {
    if (text.empty()) {*this = {}; return true;}
    std::istringstream in(text);
    std::string version, flag, states, extra;
    if (!(in >> version >> flag >> states) || (in >> extra) || version != "v1" || (flag != "S" && flag != "s") || states.size() != lost_count) return false;
    Hunt parsed;
    parsed.started_ = flag == "S";
    for (std::size_t i = 0; i < lost_count; ++i) {
        const char c = states[i];
        if (c != '0' && c != 'c' && c != 'h') return false;
        parsed.states_[i] = c == '0' ? State::Lost : c == 'c' ? State::Carried : State::Home;
    }
    *this = parsed;
    return true;
}

} // namespace outland::game::aquarium
