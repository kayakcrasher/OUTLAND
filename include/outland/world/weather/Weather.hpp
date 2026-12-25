#pragma once
#include "outland/world/sky/DayNight.hpp"
#include <cstdint>

// The weather over Verda (docs/weather.md): sun, overcast and rain, one spell after another by the island's
// clock. The rules only: a pure function of the clock and the session's seed, so there is nothing to save.
namespace outland::world::weather {

enum class Kind : std::uint8_t { Sun, Overcast, Rain };

struct State {
    Kind kind{Kind::Sun};     // the spell it is, or is turning into
    float cover{0};           // cloud: 0 a clear sky .. 1 none of it
    float rain{0};            // 0 dry .. 1 a downpour (only ever from a covered sky)
    float wet{0};             // the ground: follows the rain, and dries over an hour and a half after it
};

inline constexpr double spell = 180;      // island minutes from one spell to the next (6 real minutes) ...
inline constexpr double shift = 50;       // ... give or take this at either end
inline constexpr double turning = 30;     // a change takes this long (a real minute)
inline constexpr double drying = 90;
inline constexpr double grace = 90;       // a session's first three real minutes, at least, are dry

// The weather at `minutes` on the island's clock. `began`: when the session did (no rain before `grace` is up).
[[nodiscard]] State at(double minutes, std::uint64_t seed, double began = -1e18);
// One kind, settled.
[[nodiscard]] State settled(Kind kind);
[[nodiscard]] const char* name(Kind kind);

// The time of day's sky as this weather leaves it.
[[nodiscard]] sky::SkyState under(sky::SkyState clear, const State& weather);
}
