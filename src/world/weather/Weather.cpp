#include "outland/world/weather/Weather.hpp"
#include <algorithm>
#include <cmath>

namespace outland::world::weather {
namespace {
constexpr float overcast = .9F;
constexpr std::int64_t hand = 5;

std::uint64_t hash(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}
float chance(std::int64_t k, std::uint64_t seed, std::uint64_t what) {
    return static_cast<float>(hash(hash(static_cast<std::uint64_t>(k) ^ hash(seed)) + what) >> 40) / static_cast<float>(1 << 24);
}
float ease(double t) {
    const float x = static_cast<float>(std::clamp(t, 0.0, 1.0));
    return x * x * (3 - 2 * x);
}
// When spell k begins.
double begins(std::int64_t k, std::uint64_t seed) {
    return static_cast<double>(k) * spell + (chance(k, seed, 1) * 2 - 1) * shift;
}
std::int64_t spell_at(double minutes, std::uint64_t seed) {
    auto k = static_cast<std::int64_t>(std::floor(minutes / spell));
    if (minutes >= begins(k + 1, seed)) ++k;
    else if (minutes < begins(k, seed)) --k;
    return k;
}
struct Spell { Kind kind; float cover, rain; };
Spell of(std::int64_t k, std::uint64_t seed, std::int64_t first) {
    // Dealt out five at a time, shuffled: three of sun, one of cloud, one of rain. (Left to chance, some
    // sessions never saw rain and others nothing else.) The session's first is dry.
    const std::int64_t deal = (k - (k % hand + hand) % hand) / hand, turn = k - deal * hand;
    const auto wet = std::min<std::int64_t>(hand - 1, static_cast<std::int64_t>(chance(deal, seed, 4) * hand));
    const auto grey = (wet + 1 + std::min<std::int64_t>(hand - 2, static_cast<std::int64_t>(chance(deal, seed, 5) * (hand - 1)))) % hand;
    if (k < first || (turn != wet && turn != grey)) return {Kind::Sun, .08F * chance(k, seed, 3), 0};
    if (turn == grey || k == first) return {Kind::Overcast, overcast - .15F * chance(k, seed, 3), 0};
    return {Kind::Rain, 1, .4F + .6F * chance(k, seed, 3)};
}
struct Now { Spell spell; float cover, rain; };
Now now(double minutes, std::uint64_t seed, std::int64_t first) {
    const auto k = spell_at(minutes, seed);
    const Spell a = of(k - 1, seed, first), b = of(k, seed, first);
    const double t = (minutes - begins(k, seed)) / turning;
    // The cloud comes before the rain, and the rain stops before the cloud goes.
    const float cover = ease(b.cover > a.cover ? t / .6 : (t - .4) / .6), rain = ease(b.rain > a.rain ? (t - .5) / .5 : t / .5);
    return {b, a.cover + (b.cover - a.cover) * cover, a.rain + (b.rain - a.rain) * rain};
}
Color toward(Color a, Color b, float t) {
    const auto channel = [&](unsigned char x, unsigned char y) { return static_cast<unsigned char>(std::clamp(std::lround(x + (y - x) * t), 0L, 255L)); };
    return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), 255};
}
Color times(Color c, float r, float g, float b) {
    const auto channel = [](unsigned char x, float k) { return static_cast<unsigned char>(std::clamp(std::lround(x * k), 0L, 255L)); };
    return {channel(c.r, r), channel(c.g, g), channel(c.b, b), 255};
}
}

State at(double minutes, std::uint64_t seed, double began) {
    if (!std::isfinite(minutes)) return {};
    const auto first = began < -1e15 ? static_cast<std::int64_t>(std::floor(began / spell)) : spell_at(began + grace, seed);
    const Now n = now(minutes, seed, first);
    State s{n.spell.kind, n.cover, n.rain, n.rain};
    for (double ago = 5; ago < drying; ago += 5) s.wet = std::max(s.wet, now(minutes - ago, seed, first).rain * static_cast<float>(1 - ago / drying));
    s.wet = std::min(1.0F, s.wet * 1.4F);
    return s;
}

State settled(Kind kind) {
    if (kind == Kind::Rain) return {kind, 1, .85F, 1};
    if (kind == Kind::Overcast) return {kind, overcast, 0, 0};
    return {};
}

const char* name(Kind kind) { return kind == Kind::Rain ? "rain" : kind == Kind::Overcast ? "overcast" : "sun"; }

sky::SkyState under(sky::SkyState s, const State& w) {
    const float cover = std::clamp(w.cover, 0.0F, 1.0F), rain = std::clamp(w.rain, 0.0F, 1.0F);
    if (cover <= 0 && rain <= 0) return s;
    // The cloud: as light as the horizon was, with hardly any colour of its own, and darker overhead.
    const float light = (.3F * s.horizon.r + .59F * s.horizon.g + .11F * s.horizon.b) * (1 - .24F * rain);
    const auto grey = [&](float k) { return times(WHITE, light * k * .96F / 255, light * k / 255, std::min(1.0F, light * k * 1.05F / 255)); };
    s.horizon = toward(s.horizon, grey(.88F), cover * .95F);
    s.zenith = toward(s.zenith, grey(.64F), cover * .95F);
    // (The night is dark enough already.)
    const float dim = .3F + .7F * s.daylight, c = cover * dim, r = rain * dim;
    s.ambient = times(s.ambient, 1 - .15F * c - .17F * r, 1 - .12F * c - .15F * r, 1 - .07F * c - .12F * r);
    s.stars *= 1 - cover;
    s.cover = cover;
    s.rain = rain;
    s.wet = std::clamp(w.wet, 0.0F, 1.0F);
    s.lamps = std::max(s.lamps, .45F * std::clamp((rain - .35F) / .4F, 0.0F, 1.0F));   // (dark enough for the street lamps)
    return s;
}
}
