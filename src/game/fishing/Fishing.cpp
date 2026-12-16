#include "outland/game/fishing/Fishing.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace outland::game::fishing {
namespace {
constexpr std::array<SpeciesInfo, species_count> table{{
    {Species::Skombro, "fish_skombro", "Skombro", "mackerel", .2F, 1.6F, .55F},
    {Species::Haringo, "fish_haringo", "Haringo", "herring", .1F, .7F, .35F},
    {Species::Moruo, "fish_moruo", "Moruo", "cod", .8F, 14.0F, .85F},
    {Species::Angilo, "fish_angilo", "Angilo", "eel", .3F, 4.0F, .7F},
}};
float uniform(std::mt19937& rng, float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
float ease(float t) { t = std::clamp(t, 0.0F, 1.0F); return t * t * (3 - 2 * t); }
constexpr float wind_time = 1.3F;      // seconds to a full wind-up
constexpr float throw_time = .32F;     // the rod coming over
constexpr float strike_window = 1.0F;  // seconds to strike once the float dips
constexpr float land_at = 1.5F;        // metres out: in the hand
constexpr float snap_after = .3F;      // seconds at full tension before the line breaks
constexpr float slack_after = 2.5F;    // seconds slack before it throws the hook
constexpr float rest_angle = .55F;     // the rod held out over the water
}  // namespace

const SpeciesInfo& info(Species species) { return table[static_cast<std::size_t>(species) % species_count]; }
bool species_of_item(const std::string& item, Species& out) {
    for (const auto& s : table)
        if (item == s.item) { out = s.id; return true; }
    return false;
}
const char* water_name(Water water) {
    switch (water) {
        case Water::Harbour: return "harbour";
        case Water::Rocks: return "rocks";
        default: return "beach";
    }
}
std::array<int, species_count> weights(Water water, int hour) {
    // Skombro, Haringo, Moruo, Angilo.
    const bool dark = night(hour);
    switch (water) {
        case Water::Harbour: return dark ? std::array<int, 4>{25, 25, 15, 35} : std::array<int, 4>{50, 38, 12, 0};
        case Water::Rocks: return dark ? std::array<int, 4>{10, 5, 55, 30} : std::array<int, 4>{20, 10, 70, 0};
        default: return dark ? std::array<int, 4>{30, 35, 10, 25} : std::array<int, 4>{45, 50, 5, 0};
    }
}
const char* event_text(Event event) {
    switch (event) {
        case Event::Bite: return "A bite! Strike!";
        case Event::Hooked: return "Hooked! Reel it in - ease off when the line's tight";
        case Event::Missed: return "Too slow - it stole the bait";
        case Event::Snapped: return "The line broke!";
        case Event::Escaped: return "It got away - keep the line tight and reel it in";
        default: return "";
    }
}

void Session::start() { enter(Stage::Ready); }
void Session::stop() { enter(Stage::Off); }
void Session::enter(Stage stage) {
    stage_ = stage;
    time_ = 0;
    if (stage == Stage::Ready || stage == Stage::Off) {
        power_ = flight_ = line_out_ = tension_ = dip_ = bend_ = 0;
        running_ = false;
    }
}
void Session::fail(const char* why) {
    note_ = why;
    enter(Stage::Lost);
}

Event Session::update(float dt, const Input& input, Water water, int hour, bool bait, std::mt19937& rng) {
    if (stage_ == Stage::Off) return Event::None;
    dt = std::clamp(dt, 0.0F, .1F);
    time_ += dt;
    const auto settle = [&](float to, float rate) { rod_angle_ += (to - rod_angle_) * std::min(1.0F, dt * rate); };
    switch (stage_) {
        case Stage::Ready:
            settle(rest_angle, 6);
            bend_ = 0;
            if (input.fire_pressed) { enter(Stage::Winding); power_ = 0; }
            return Event::None;
        case Stage::Winding:
            // Back over the shoulder as the power builds; let go to throw.
            power_ = std::min(1.0F, power_ + dt / wind_time);
            rod_angle_ = rest_angle + (2.35F - rest_angle) * ease(std::max(power_, .12F) * 1.1F);
            if (!input.fire_down) {
                power_ = std::max(power_, .15F);   // (a tap still casts a little way)
                wind_from_ = rod_angle_;
                cast_distance_ = reach(power_);
                enter(Stage::Casting);
            }
            return Event::None;
        case Stage::Casting:
            rod_angle_ = wind_from_ + (.3F - wind_from_) * ease(time_ / throw_time);
            if (time_ >= throw_time) {
                baited_ = bait;
                flight_ = 0;
                enter(Stage::Flying);
                return Event::Cast;
            }
            return Event::None;
        case Stage::Flying:
            settle(rest_angle, 4);
            flight_ = std::min(1.0F, time_ / (.35F + .025F * cast_distance_));
            line_out_ = cast_distance_ * flight_;
            if (flight_ >= 1) {
                line_out_ = cast_distance_;
                wait_ = baited_ ? uniform(rng, 3, 9) : uniform(rng, 6, 16);
                enter(Stage::Waiting);
                return Event::Splash;
            }
            return Event::None;
        case Stage::Waiting:
            settle(rest_angle, 4);
            bend_ = 0;
            dip_ = 0;
            if (input.fire_pressed) { note_ = "Reeled in"; enter(Stage::Ready); return Event::None; }
            wait_ -= dt;
            if (wait_ <= 0) {
                // What bit: by the water and the hour; bait brings the bigger ones.
                const auto w = weights(water, hour);
                std::discrete_distribution<int> pick(w.begin(), w.end());
                catch_.species = static_cast<Species>(pick(rng));
                const auto& s = info(catch_.species);
                const float size = std::pow(uniform(rng, 0, 1), baited_ ? 1.7F : 2.3F);
                catch_.kg = s.min_kg + (s.max_kg - s.min_kg) * size;
                catch_.trophy = size > .9F;
                strength_ = s.fight * (.35F + .65F * size);
                enter(Stage::Bite);
                return Event::Bite;
            }
            return Event::None;
        case Stage::Bite:
            dip_ = .25F + .1F * std::sin(time_ * 18);
            settle(rest_angle - .08F, 8);
            if (input.fire_pressed) {
                tension_ = .35F;
                running_ = true;
                run_left_ = uniform(rng, .6F, 1.4F);
                slack_ = over_ = 0;
                enter(Stage::Fight);
                return Event::Hooked;
            }
            if (time_ > strike_window) {
                baited_ = false;
                wait_ = uniform(rng, 6, 14);
                dip_ = 0;
                enter(Stage::Waiting);
                return Event::Missed;
            }
            return Event::None;
        case Stage::Fight: {
            // The fish: runs (pulling hard, taking line) and rests between, a big one more often.
            const float s = strength_;
            if (running_) {
                run_left_ -= dt;
                if (run_left_ <= 0) { running_ = false; calm_left_ = uniform(rng, 1.2F, 3.0F) * (1.3F - .5F * s); }
            } else {
                calm_left_ -= dt;
                if (calm_left_ <= 0) { running_ = true; run_left_ = uniform(rng, .6F, 1.6F) * (.6F + s); }
            }
            const float pull = running_ ? .55F + .45F * s : .15F + .2F * s;
            if (input.fire_down) {
                tension_ += (.55F * pull + .18F) * 1.6F * dt;
                line_out_ -= (running_ ? 1.2F : 3.4F) * (1 - .35F * s) * dt;
                crank_ += dt * 9;
            } else {
                tension_ += (pull * .45F - tension_) * std::min(1.0F, dt * 2.2F);
                if (running_) line_out_ = std::min(reach(1) + 6, line_out_ + (1.5F + 2 * s) * dt);
            }
            tension_ = std::clamp(tension_, 0.0F, 1.0F);
            over_ = tension_ >= 1 ? over_ + dt : 0;
            slack_ = tension_ < .12F ? slack_ + dt : 0;
            // (Let it run all the line out and it is gone too.)
            if (line_out_ >= reach(1) + 6 - 1e-3F) slack_ += dt;
            dip_ = .3F + .4F * tension_;
            bend_ = std::min(1.0F, tension_ * 1.1F);
            settle(.8F + .5F * tension_, 8);
            if (over_ > snap_after) { note_ = event_text(Event::Snapped); enter(Stage::Lost); return Event::Snapped; }
            if (slack_ > slack_after) { note_ = event_text(Event::Escaped); enter(Stage::Lost); return Event::Escaped; }
            if (line_out_ <= land_at) {
                tension_ = 0;
                bend_ = .35F;
                enter(Stage::Landed);
                return Event::Landed;
            }
            return Event::None;
        }
        case Stage::Landed:
            // Held up to look at; then the rod is ready again.
            settle(1.05F, 5);
            bend_ = .35F;
            if (time_ > 2.6F) enter(Stage::Ready);
            return Event::None;
        case Stage::Lost:
            settle(rest_angle, 5);
            bend_ = 0;
            line_out_ = std::max(0.0F, line_out_ - 25 * dt);
            if (time_ > 1.2F) enter(Stage::Ready);
            return Event::None;
        default:
            return Event::None;
    }
}

bool Journal::record(const Catch& fish) {
    const auto i = static_cast<std::size_t>(fish.species) % species_count;
    ++count[i];
    if (fish.trophy) ++trophies;
    const bool best = fish.kg > best_kg[i];
    if (best) best_kg[i] = fish.kg;
    return best;
}
std::string Journal::serialise() const {
    std::ostringstream out;
    for (std::size_t i = 0; i < species_count; ++i) out << count[i] << ' ' << best_kg[i] << ' ';
    out << trophies;
    return out.str();
}
bool Journal::parse(const std::string& text) {
    std::istringstream in(text);
    Journal j;
    for (std::size_t i = 0; i < species_count; ++i)
        if (!(in >> j.count[i] >> j.best_kg[i]) || j.count[i] < 0 || !(j.best_kg[i] >= 0) || j.best_kg[i] > 100) return false;
    if (!(in >> j.trophies) || j.trophies < 0) return false;
    *this = j;
    return true;
}

}  // namespace outland::game::fishing
