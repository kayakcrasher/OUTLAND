// The weather: sun, cloud and rain by turns, nothing sudden, and rain that stops at a roof.
#include "outland/world/weather/Rainfall.hpp"
#include "outland/world/weather/Weather.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace outland::world;
namespace {
int failures = 0;
void check(bool ok, const char* what, double a = 0, double b = 0) {
    if (ok) return;
    if (++failures < 20) std::printf("FAILED: %s (%.3f, %.3f)\n", what, a, b);
}
int apart(Color a, Color b) { return std::max({std::abs(a.r - b.r), std::abs(a.g - b.g), std::abs(a.b - b.b)}); }
int bright(Color c) { return c.r + c.g + c.b; }
}

int main() {
    using weather::Kind;
    constexpr double morning = 9.5 * 60;
    std::array<int, 3> minutes{};
    int settled = 0, wet_after = 0;
    double longest_dry = 0, longest_wet = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        double dry = 0, raining = 0;
        for (double t = morning; t < morning + 10 * 1440; t += 1) {
            const auto a = weather::at(t, seed, morning), b = weather::at(t + 1, seed, morning), again = weather::at(t, seed, morning);
            check(a.cover == again.cover && a.rain == again.rain && a.kind == again.kind, "the same minute, two weathers", t);
            check(a.cover >= 0 && a.cover <= 1 && a.rain >= 0 && a.rain <= 1 && a.wet >= a.rain - 1e-5F && a.wet <= 1, "out of range", a.cover, a.rain);
            // (A minute is two real seconds.)
            check(std::abs(a.cover - b.cover) < .1F && std::abs(a.rain - b.rain) < .12F && std::abs(a.wet - b.wet) < .17F, "a sudden change", t, static_cast<double>(seed));
            check(a.rain == 0 || a.cover > .7F, "rain from a clear sky", a.cover, a.rain);
            ++minutes[static_cast<std::size_t>(a.kind)];
            settled += a.cover < .1F || a.cover > .7F;
            wet_after += a.rain == 0 && a.wet > .1F;
            dry = a.rain > 0 ? 0 : dry + 1;
            raining = a.rain > 0 ? raining + 1 : 0;
            longest_dry = std::max(longest_dry, dry);
            longest_wet = std::max(longest_wet, raining);
        }
        for (double t = morning; t < morning + weather::grace; t += 1) check(weather::at(t, seed, morning).rain == 0, "a session begins in rain", t);
    }
    const double all = minutes[0] + minutes[1] + minutes[2];
    std::printf("sun %.0f%%, overcast %.0f%%, rain %.0f%%; settled %.0f%%; longest dry %.1f h, longest rain %.1f h of the island\n",
                100 * minutes[0] / all, 100 * minutes[1] / all, 100 * minutes[2] / all, 100 * settled / all, longest_dry / 60, longest_wet / 60);
    check(minutes[0] / all > .5 && minutes[0] / all < .7, "sun's share", minutes[0] / all);
    check(minutes[1] / all > .15 && minutes[2] / all > .15 && minutes[2] / all < .25, "cloud's and rain's share", minutes[1] / all, minutes[2] / all);
    // (48 real minutes to an island day: rain within an hour, and over in twenty minutes.)
    check(longest_dry < 28 * 60 && longest_wet < 10 * 60, "too long without rain, or too long in it", longest_dry / 60, longest_wet / 60);
    check(settled / all > .8, "always half and half", settled / all);
    check(wet_after > 0, "the ground dries at once");
    check(weather::at(NAN, 1).cover == 0, "no clock is a clear day");
    bool differ = false;
    for (double t = morning; t < morning + 1440; t += 30) differ |= weather::at(t, 1, morning).kind != weather::at(t, 2, morning).kind;
    check(differ, "every session the same");

    // The sky under it: unchanged on a clear day, grey and dimmer under cloud, dimmer still in rain.
    for (float h = 0; h < 24; h += .25F) {
        const auto clear = sky::sky_at(h), same = weather::under(clear, {});
        check(!apart(clear.zenith, same.zenith) && !apart(clear.horizon, same.horizon) && !apart(clear.ambient, same.ambient) && clear.lamps == same.lamps && clear.stars == same.stars, "a clear day changed", h);
        const auto cloud = weather::under(clear, weather::settled(Kind::Overcast)), rain = weather::under(clear, weather::settled(Kind::Rain));
        check(bright(cloud.ambient) < bright(clear.ambient) && bright(rain.ambient) < bright(cloud.ambient), "no darker under cloud", h);
        check(bright(rain.ambient) > bright(clear.ambient) * .6F, "too dark to see", h);
        check(rain.stars < .01F && rain.lamps >= clear.lamps && cloud.lamps == clear.lamps, "stars or lamps", h);
        for (const Color c : {rain.zenith, rain.horizon}) check(std::max({c.r, c.g, c.b}) - std::min({c.r, c.g, c.b}) < 40, "a coloured rain cloud", h);
    }

    // A house 8 m wide and 5 m high on flat land.
    const auto top = [](float x, float z) { return std::abs(x) <= 4 && std::abs(z) <= 4 ? 5.0F : 0.0F; };
    weather::Rainfall rain;
    int asked = 0, most = 0;
    const auto run = [&](Vector3 at, float amount, int frames) {
        for (int i = 0; i < frames; ++i) {
            asked = 0;
            rain.update(1 / 60.0F, amount, at, [&](float x, float z) { ++asked; return top(x, z); }, 10);
            most = std::max(most, asked);
        }
    };
    run({0, 1.7F, 0}, 0, 60);
    check(most == 0 && rain.splashes() == 0, "work done on a dry day", most);
    run({0, 1.7F, 0}, 1, 90);
    check(rain.sheltered() == 1, "not sheltered indoors", rain.sheltered());
    check(most <= 13, "too much asked in one frame", most);
    float floor = 0;
    for (float x = -3.9F; x <= 3.9F; x += .3F) for (float z = -3.9F; z <= 3.9F; z += .3F) check(rain.floor_at(x, z, floor) && floor == 5, "rain in the house", x, z);
    check(rain.floor_at(8, 8, floor) && floor == 0, "no rain outside", floor);
    run({12, 1.7F, 0}, 1, 90);
    check(rain.sheltered() == 0 && rain.splashes() > 5, "outside is dry", rain.sheltered(), rain.splashes());
    check(!rain.floor_at(500, 500, floor), "knows a place nobody asked about");
    run({12, 1.7F, 0}, 0, 60);
    check(rain.splashes() == 0, "splashes after the rain");
    if (failures) {std::printf("%d failed\n", failures); return 1;}
    std::puts("Weather tests passed");
}
