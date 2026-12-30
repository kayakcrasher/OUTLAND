#include "outland/game/fishing/Fishing.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

namespace outland::game::fishing {
namespace {
constexpr std::array<SpeciesInfo, species_count> table{{
    {Species::Skombro, "fish_skombro", "Skombro", "mackerel", .2F, 1.6F, .55F},
    {Species::Haringo, "fish_haringo", "Haringo", "herring", .1F, .7F, .35F},
    {Species::Moruo, "fish_moruo", "Moruo", "cod", .8F, 14.0F, .85F},
    {Species::Angilo, "fish_angilo", "Angilo", "eel", .3F, 4.0F, .7F},
    {Species::Sardino, "fish_sardino", "Sardino", "sardine", .03F, .15F, .2F},
    {Species::Marlupo, "fish_marlupo", "Marlupo", "sea bass", .4F, 9.0F, .75F},
    {Species::Orbremo, "fish_orbremo", "Orbremo", "gilt-head bream", .2F, 4.0F, .6F},
    {Species::Polpo, "fish_polpo", "Polpo", "octopus", .5F, 10.0F, .5F, .1F},
    {Species::Barakudo, "fish_barakudo", "Barakudo", "barracuda", 1.0F, 12.0F, .8F, .15F},
    {Species::Diablofiso, "fish_diablofiso", "Diablofiŝo", "monkfish", 2.0F, 40.0F, .45F, .4F},
    {Species::Blusarko, "fish_blusarko", "Bluŝarko", "blue shark", 20.0F, 150.0F, .95F, .7F},
    {Species::Tinuso, "fish_tinuso", "Tinuso", "bluefin tuna", 15.0F, 300.0F, 1.0F, .9F},
    {Species::Glavfiso, "fish_glavfiso", "Glavfiŝo", "swordfish", 25.0F, 250.0F, .95F, .85F},
    {Species::Sunfiso, "fish_sunfiso", "Sunfiŝo", "ocean sunfish", 80.0F, 900.0F, .4F, 1.0F},
}};
float uniform(std::mt19937& rng, float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
float ease(float t) { t = std::clamp(t, 0.0F, 1.0F); return t * t * (3 - 2 * t); }
constexpr float wind_time = 1.3F;      // seconds to a full wind-up
constexpr float throw_time = .32F;     // the rod coming over
constexpr float land_at = 1.5F;        // metres out: in the hand
constexpr float snap_after = .3F;      // seconds at full tension before the line breaks
constexpr float slack_after = 2.5F;    // seconds slack before it throws the hook
constexpr float surge_time = .7F;      // seconds for a big fish's run to come fully onto the line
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
        case Water::Open: return "open sea";
        case Water::Deep: return "deep sea";
        default: return "beach";
    }
}
std::array<int, species_count> weights(Water water, int hour) {
    // Skombro Haringo Moruo Angilo | Sardino Marlupo Orbremo Polpo | Barakudo Diablofiŝo Bluŝarko
    // Tinuso Glavfiŝo Sunfiŝo. Each row sums to 100.
    using W = std::array<int, species_count>;
    const bool dark = night(hour);
    switch (water) {
        case Water::Harbour: return dark ? W{20, 18, 10, 30, 6, 6, 6, 4, 0, 0, 0, 0, 0, 0} : W{38, 26, 8, 0, 15, 3, 10, 0, 0, 0, 0, 0, 0, 0};
        case Water::Rocks: return dark ? W{8, 4, 38, 22, 0, 10, 4, 14, 0, 0, 0, 0, 0, 0} : W{16, 6, 48, 0, 0, 14, 10, 6, 0, 0, 0, 0, 0, 0};
        case Water::Beach: return dark ? W{24, 26, 6, 22, 8, 10, 2, 2, 0, 0, 0, 0, 0, 0} : W{36, 34, 4, 0, 16, 8, 2, 0, 0, 0, 0, 0, 0, 0};
        case Water::Open: return dark ? W{14, 4, 22, 10, 2, 12, 2, 6, 12, 12, 4, 0, 0, 0} : W{24, 6, 22, 0, 4, 12, 6, 0, 14, 10, 2, 0, 0, 0};
        default: return dark ? W{6, 0, 12, 4, 0, 0, 0, 0, 10, 12, 20, 14, 20, 2} : W{10, 0, 12, 0, 0, 0, 0, 0, 14, 12, 18, 20, 10, 4};
    }
}
float line_capacity(Water water) {
    switch (water) {
        case Water::Open: return 90;
        case Water::Deep: return 160;
        default: return Session::reach(1) + 6;
    }
}
int hold_room(float boat_length) {
    if (boat_length < 4.5F) return 8;     // the rowing boat
    if (boat_length < 8.0F) return 20;    // the motor dinghy
    return 80;                            // the trawler
}
int hold_space(Species species) {
    if (species == Species::Sunfiso) return 10;
    const float heavy = info(species).heavy;
    return heavy >= .7F ? 6 : heavy >= .4F ? 3 : 1;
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
            if (input.fire_down) power_ = std::min(1.0F, power_ + dt / wind_time);
            rod_angle_ = rest_angle + (2.35F - rest_angle) * ease(std::max(power_, .12F) * 1.1F);
            if (!input.fire_down) {
                power_ = std::max(power_, .15F);   // (a tap still casts a little way)
                wind_from_ = rod_angle_;
                cast_distance_ = preview_distance();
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
                heavy_ = info(catch_.species).heavy;
                tired_ = 0;
                capacity_ = line_capacity(water);
                // (Out at sea the fish is down deep: more line to win back, and a big one takes more on the strike.)
                if (water == Water::Open || water == Water::Deep) line_out_ = std::min(capacity_ * .6F, line_out_ + 8 + 25 * heavy_);
                run_left_ = uniform(rng, .6F, 1.4F) * (1 + .5F * heavy_);
                run_age_ = 0;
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
            // A big one tires as it pulls against the line: its runs shorten and its rests lengthen.
            tired_ = std::min(1.0F, tired_ + dt * (.2F + tension_) / (12 + 50 * heavy_));
            const float s = strength_ * (1 - .45F * tired_);
            if (running_) {
                run_left_ -= dt;
                if (run_left_ <= 0) { running_ = false; calm_left_ = uniform(rng, 1.2F, 3.0F) * (1.3F - .5F * s) * (1 + heavy_ * (.4F + 1.5F * tired_)); }
            } else {
                calm_left_ -= dt;
                if (calm_left_ <= 0) {
                    running_ = true;
                    run_left_ = uniform(rng, .6F, 1.6F) * (.6F + s) * (1 + .5F * heavy_) * (1 - .6F * tired_);
                    run_age_ = 0;
                }
            }
            // A big one surges as it goes, but not all at once: its weight comes onto the line over the first
            // moments of the run, so a hand with ordinary reflexes has time to let go (BUG-074).
            run_age_ += dt;
            const float surge = running_ ? std::min(1.0F, run_age_ / surge_time) : 0;
            if (running_ && run_age_ <= surge_time) tension_ += .3F * s * heavy_ * dt / surge_time;
            const float pull = running_ ? .55F + .45F * s : .15F + .2F * s;
            if (input.fire_down) {
                tension_ += (.55F * pull + .18F) * 1.6F * (1 + .9F * heavy_ * surge) * dt;
                line_out_ -= (running_ ? 1.2F : 3.4F) * (1 - .35F * s) * (1 - .3F * heavy_) * dt;
                crank_ += dt * 9;
            } else {
                tension_ += (pull * .45F - tension_) * std::min(1.0F, dt * 2.2F);
                if (running_) line_out_ = std::min(capacity_, line_out_ + (1.5F + 2 * s) * (1 + .6F * heavy_) * dt);
            }
            tension_ = std::clamp(tension_, 0.0F, 1.0F);
            over_ = tension_ >= 1 ? over_ + dt : 0;
            slack_ = tension_ < .12F ? slack_ + dt : 0;
            // (Let it run all the line out and it is gone too.)
            if (line_out_ >= capacity_ - 1e-3F) slack_ += dt;
            dip_ = .3F + .4F * tension_;
            bend_ = std::min(1.0F, tension_ * 1.1F);
            settle(.8F + .5F * tension_, 8);
            if (over_ > snap_after * (1 + .5F * heavy_)) { note_ = event_text(Event::Snapped); enter(Stage::Lost); return Event::Snapped; }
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
    // Pairs (count, best kg) per species, then the trophies: a save from before the new fish has
    // fewer pairs (theirs start at nothing).
    std::istringstream in(text);
    std::vector<double> n;
    for (double v; in >> v;) n.push_back(v);
    if (!in.eof() || n.size() % 2 == 0 || n.size() < 3 || (n.size() - 1) / 2 > species_count) return false;
    Journal j;
    for (std::size_t i = 0; i < (n.size() - 1) / 2; ++i) {
        const double c = n[2 * i], kg = n[2 * i + 1];
        if (c < 0 || c > 1e7 || c != std::floor(c) || !(kg >= 0) || kg > 1000) return false;
        j.count[i] = static_cast<int>(c);
        j.best_kg[i] = static_cast<float>(kg);
    }
    const double t = n.back();
    if (t < 0 || t > 1e7 || t != std::floor(t)) return false;
    j.trophies = static_cast<int>(t);
    *this = j;
    return true;
}

}  // namespace outland::game::fishing
