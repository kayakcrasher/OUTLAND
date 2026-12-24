#include "outland/game/vehicles/EngineSynth.hpp"
#ifdef OUTLAND_RIGSOUND
#include "outland/game/rigsound/Diesel.hpp"
#endif
#include <algorithm>
#include <cmath>
#include <numbers>

namespace outland::game::vehicles {

EngineProfile engine_profile(std::string_view d, int engine, int exhaust) {
    EngineProfile p;   // a small four (the hatchback)
#ifdef OUTLAND_RIGSOUND
    p.tractor = d == "semi";
#endif
    p.pipe = 2.4F; p.muffler = 800;
    if (d == "sedan") { p.cylinders = 6; p.idle = 700; p.redline = 6200; p.body_hz = 95; p.rasp = .35F; p.gain = .9F; p.pipe = 3.0F; p.muffler = 750; }
    else if (d == "wagon") { p.idle = 800; p.redline = 6000; p.body_hz = 105; p.rasp = .4F; p.gain = .85F; p.pipe = 2.8F; p.muffler = 750; }
    else if (d == "muscle") { p.cylinders = 8; p.idle = 650; p.redline = 6000; p.gears = 4; p.lope = .7F; p.body_hz = 68; p.rasp = .35F; p.gain = 1.25F; p.pipe = 3.2F; p.muffler = 1000; }
    else if (d == "green_hand_gt") { p.cylinders = 10; p.idle = 950; p.redline = 8500; p.gears = 6; p.lope = .1F; p.body_hz = 105; p.rasp = .8F; p.gain = 1.15F; p.pipe = 2.6F; p.muffler = 1700; }
    else if (d == "truck") { p.cylinders = 8; p.idle = 650; p.redline = 5200; p.gears = 4; p.lope = .4F; p.body_hz = 72; p.rasp = .3F; p.gain = 1.05F; p.pipe = 3.4F; p.muffler = 850; }
    else if (d == "police" || d == "interceptor" || d == "highway_patrol") {
        p.cylinders = 8; p.idle = 700; p.redline = 6000; p.lope = .3F; p.body_hz = 78; p.rasp = .4F; p.gain = 1.05F; p.pipe = 3.0F; p.muffler = 950;
    } else if (d == "ambulance") { p.cylinders = 8; p.diesel = true; p.idle = 650; p.redline = 3800; p.body_hz = 70; p.rasp = .25F; p.turbo = .3F; p.pipe = 3.4F; p.muffler = 700; }
    else if (d == "van") { p.diesel = true; p.idle = 750; p.redline = 4200; p.body_hz = 90; p.rasp = .3F; p.turbo = .25F; p.gain = .9F; p.pipe = 2.6F; p.muffler = 650; }
    else if (d == "flatbed") { p.cylinders = 6; p.diesel = true; p.idle = 650; p.redline = 3600; p.body_hz = 64; p.rasp = .25F; p.turbo = .4F; p.pipe = 3.6F; p.muffler = 600; p.gain = 1.3F; p.jake = true; p.air_brakes = true; }
    // The Fulmo's air-cooled twin: a lumpy idle, revs high through five gears, a raspy pair of pipes.
    else if (d == "motorcycle") { p.cylinders = 2; p.idle = 1100; p.redline = 9000; p.gears = 5; p.lope = .45F; p.body_hz = 130; p.rasp = .75F; p.gain = .95F; p.pipe = 1.2F; p.muffler = 1600; }
    else if (d == "sxs") { p.cylinders = 2; p.idle = 1200; p.redline = 7500; p.cvt = true; p.body_hz = 120; p.rasp = .8F; p.gain = .9F; p.pipe = 1.4F; p.muffler = 1400; }
    // The big rig's straight six breathes out of tall stacks; the bus's out of a long pipe under it.
    else if (d == "semi") { p.cylinders = 6; p.diesel = true; p.idle = 600; p.redline = 2100; p.gears = 10; p.body_hz = 52; p.rasp = .2F; p.turbo = .6F; p.gain = 1.8F; p.pipe = 5.0F; p.muffler = 650; p.jake = true; p.air_brakes = true; }
    // The boats: the dinghy's outboard buzzes (a small two-stroke twin, no gears: the revs follow
    // the throttle); the trawler's diesel thuds along slow and deep.
    else if (d == "boat_dinghy") { p.cylinders = 2; p.idle = 1000; p.redline = 5800; p.gears = 1; p.cvt = true; p.body_hz = 140; p.rasp = .7F; p.gain = .9F; p.pipe = 1.0F; p.muffler = 1800; }
    else if (d == "boat_trawler") { p.cylinders = 6; p.diesel = true; p.idle = 550; p.redline = 1800; p.gears = 1; p.cvt = true; p.body_hz = 48; p.rasp = .2F; p.turbo = .3F; p.gain = 1.4F; p.pipe = 4.0F; p.muffler = 500; }
    else if (d == "bus") { p.cylinders = 6; p.diesel = true; p.idle = 600; p.redline = 2400; p.gears = 6; p.body_hz = 58; p.rasp = .2F; p.turbo = .45F; p.gain = 1.5F; p.pipe = 4.0F; p.muffler = 550; p.air_brakes = true; }
    // The workshop's engines (game::autos::engines): a tune sharpens it; a big block is a V8;
    // turbos whistle, the supercharger whines; the racing engine revs out; bigger diesels pull
    // deeper and spool harder.
    switch (engine) {
    case 1: p.rasp = std::min(1.0F, p.rasp + .2F); p.redline += 400; break;
    case 2: if (!p.diesel) { p.cylinders = 8; p.lope = std::max(p.lope, .6F); p.body_hz = std::min(p.body_hz, 70.0F); p.gain *= 1.15F; } break;
    case 3: p.turbo = std::max(p.turbo, .75F); break;
    case 4: if (!p.diesel) { p.cylinders = 8; p.lope = std::max(p.lope, .45F); p.body_hz = std::min(p.body_hz, 74.0F); } p.whine = .8F; p.gain *= 1.15F; break;
    case 5: p.redline += 1600; p.rasp = std::min(1.0F, p.rasp + .35F); p.lope *= .3F; p.gain *= 1.2F; break;
    case 6: p.turbo = std::max(p.turbo, .55F); p.body_hz *= .92F; break;
    case 7: p.turbo = std::max(p.turbo, .85F); p.body_hz *= .88F; p.gain *= 1.1F; break;
    case 8: p.turbo = 1; p.body_hz *= .82F; p.gain *= 1.2F; break;
#ifdef OUTLAND_WORKSHOP
    case 9: p.cylinders=4; p.body_hz*=.9F; p.rasp=.48F; break;
    case 10: p.turbo=.94F; p.redline+=850; p.rasp=.65F; break;
    case 11: p.turbo=.72F; p.body_hz*=.89F; p.gain*=1.06F; break;
#endif
    default: break;
    }
    // Exhausts (game::autos::exhausts): louder and deeper; straight pipes crackle.
    if (exhaust == 1) { p.gain *= 1.3F; p.body_hz *= .92F; p.muffler *= 1.6F; }
    if (exhaust >= 2) { p.gain *= 1.7F; p.body_hz *= .86F; p.rasp = std::min(1.0F, p.rasp + .15F); p.pops = true; p.muffler *= 3.5F; }
    if (engine == 5) p.pops = true;
    // A big rig's tyres groan low; a V8's wide rubber sings lower than a small car's.
    p.squeal_hz = p.diesel ? 720 : p.cylinders >= 8 ? 960 : 1120;
    p.cylinders = std::clamp(p.cylinders, 1, 12);
    p.gears = std::max(1, p.gears);
    return p;
}

namespace {
// The loops tools/make_engine_loops.py cuts, and the firing rate each was recorded at.
struct LoopInfo { std::string_view name; float hz; };
constexpr std::array<LoopInfo, 9> kEngineLoops{{
    {"four_0", 42.82F}, {"four_1", 59.87F}, {"four_2", 70.28F}, {"four_3", 76.28F},
    {"v8_idle", 53.01F}, {"v8_lope", 42.75F}, {"v8_high", 91.78F},
    {"diesel_idle", 40.52F}, {"diesel_high", 81.99F},
}};
}

void EngineLoop::prepare() {
    // A windowed-sinc lowpass at a fifth of the sample rate, round the loop (so the seam stays clean).
    constexpr int half = 24;
    constexpr float cut = .2F;
    std::array<float, 2 * half + 1> taps{};
    float sum = 0;
    for (int k = -half; k <= half; ++k) {
        const float x = static_cast<float>(k);
        const float sinc = k == 0 ? 2 * cut : std::sin(2 * std::numbers::pi_v<float> * cut * x) / (std::numbers::pi_v<float> * x);
        const float window = .42F + .5F * std::cos(std::numbers::pi_v<float> * x / half) + .08F * std::cos(2 * std::numbers::pi_v<float> * x / half);
        taps[static_cast<std::size_t>(k + half)] = sinc * window;
        sum += sinc * window;
    }
    const auto size = static_cast<long>(pcm.size());
    soft.assign(pcm.size(), 0);
    if (size == 0) return;
    for (long i = 0; i < size; ++i) {
        float y = 0;
        for (int k = -half; k <= half; ++k) y += taps[static_cast<std::size_t>(k + half)] * pcm[static_cast<std::size_t>(((i + k) % size + size) % size)];
        soft[static_cast<std::size_t>(i)] = y / sum;
    }
}

float engine_loop_hz(std::string_view name) {
    for (const auto& loop : kEngineLoops)
        if (loop.name == name) return loop.hz;
    return 50;
}

std::vector<std::string_view> engine_loops(std::string_view definition, int engine, int exhaust) {
    const auto p = engine_profile(definition, engine, exhaust);
    if (p.diesel) return {"diesel_idle", "diesel_high"};
    // A V8 (a lumpy cam burbles at idle); anything that revs past 7500 sounds like the racing four.
    if (p.cylinders >= 8 && p.redline < 7500) return {p.lope >= .5F ? "v8_lope" : "v8_idle", "v8_high"};
    return {"four_0", "four_1", "four_2", "four_3"};
}

// After a change, how long the gearbox stays in the gear (seconds) unless it must change.
constexpr float kGearSettle = .9F;

float Gearbox::gear_rpm(int k, float speed, const EngineProfile& p) {
    // Gear k tops out at (k/n)^0.7 of top speed at 92% of the redline. A petrol engine's top
    // gears are overdrives: tall, so it cruises at top speed near 60% of the redline, not
    // screaming at 92% (a big rig's diesel keeps close ratios and runs near its governed speed).
#ifdef OUTLAND_RIGSOUND
    if (p.tractor) return rigsound::rpm(k, speed, p.redline);
#endif
    const bool governed = p.diesel && p.redline < 3000;
    const float share = static_cast<float>(k) / static_cast<float>(std::max(1, p.gears));
    const float top = std::pow(share, .7F) * (governed ? 1.0F : 1 + .5F * std::pow(share, 4.0F));
    return p.redline * .92F * speed / top;
}

// Keep the tractor above lugging speed while slowing down, so the engine
// brake has revs to work with. Use the same schedule for rolling starts.
static std::array<float, 2> shift_points(const EngineProfile& p, float gas) {
#ifdef OUTLAND_RIGSOUND
    if (p.tractor) return {p.redline * (.74F + .14F * gas), p.redline * (.50F + .05F * gas)};
#endif
    return {p.redline * (.36F + .52F * gas), p.redline * (.24F + .16F * gas)};
}

void Gearbox::match(float speed, float throttle, const EngineProfile& p) {
    reset(p);
    speed = std::clamp(std::abs(speed), 0.0F, 1.2F);
    gas_ = std::clamp(throttle, 0.0F, 1.0F);
    if (!p.cvt) {
        const auto [up, down] = shift_points(p, gas_);
        while (gear_ < p.gears && gear_rpm(gear_, speed, p) > up && gear_rpm(gear_ + 1, speed, p) > down + p.redline * .04F) ++gear_;
    }
    rpm_ = p.idle;
    for (int i = 0; i < 120; ++i) update(1.0F / 60, speed, throttle, p);   // (two seconds, settling the revs)
}

float Gearbox::update(float dt, float speed, float throttle, const EngineProfile& p) {
    if (rpm_ <= 0) rpm_ = p.idle;
    speed = std::clamp(std::abs(speed), 0.0F, 1.2F);
    const float gas = std::clamp(throttle, 0.0F, 1.0F);
    float target;
    if (p.cvt) {
        target = p.idle + (p.redline * .82F - p.idle) * std::max(gas * .85F, speed);
    } else {
        const auto in_gear = [&](int k) { return gear_rpm(k, speed, p); };
        shift_ = std::max(0.0F, shift_ - dt);
        settle_ = std::max(0.0F, settle_ - dt);
        // It shifts on the pedal held, not on every blip of it (a tapped key, a fluttering trigger):
        // the gas it goes by rises in about a third of a second and falls back in nearly one.
        if (gas_ < 0) gas_ = gas;
        gas_ += (gas - gas_) * (1 - std::exp(-dt / (gas > gas_ ? .35F : .9F)));
        if (shift_ <= 0) {
            // A steady light pedal shifts earlier than full throttle.
            const auto [up, down] = shift_points(p, gas_);
            // Up only into a gear it would stay in, and (once settled in a gear) not again for a
            // moment - unless the revs are running into the limiter or falling past a stall.
            const bool settled = settle_ <= 0;
            if (gear_ < p.gears && in_gear(gear_) > up && (settled || in_gear(gear_) > p.redline * .95F) &&
                in_gear(gear_ + 1) > down + p.redline * .04F) {
                ++gear_; shift_ = p.diesel ? .35F : .2F; settle_ = kGearSettle;
            } else if (gear_ > 1 && in_gear(gear_) < down && in_gear(gear_ - 1) < p.redline * .9F &&
                       (settled || in_gear(gear_) < p.idle)) {
                --gear_; shift_ = .15F; settle_ = kGearSettle;
            }
        }
        target = std::max(p.idle, in_gear(gear_));
        // Pulling away: the clutch (the converter) slips, so the revs rise before the wheels catch up.
        if (gear_ == 1) target = std::max(target, p.idle + (p.redline * .45F - p.idle) * gas);
        if (shift_ > 0) target = std::min(target, rpm_);   // off the gas for the change
    }
    target = std::min(target, p.redline * 1.01F);
    const float rate = shift_ > 0 ? 22.0F : target > rpm_ ? 9.0F : 6.0F;
    rpm_ += (target - rpm_) * (1 - std::exp(-dt * rate));
    return rpm_;
}

void EngineSynth::Band::tune(float hz, float q, float rate) {
    const float w = 2 * std::numbers::pi_v<float> * std::clamp(hz, 20.0F, rate * .45F) / rate;
    const float alpha = std::sin(w) / (2 * q), norm = 1 + alpha;
    b0 = alpha / norm;
    a1 = -2 * std::cos(w) / norm;
    a2 = (1 - alpha) / norm;
}

float EngineSynth::Band::run(float x) {
    const float y = b0 * (x - x2) - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x;
    y2 = y1; y1 = std::isfinite(y) ? y : 0;
    return y1;
}

float EngineSynth::noise() {
    seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
    return static_cast<float>(seed_ & 0xFFFFFF) / static_cast<float>(0x7FFFFF) - 1;
}

void EngineSynth::set_profile(const EngineProfile& profile) {
    profile_ = profile;
    const int n = std::clamp(profile.cylinders, 1, static_cast<int>(angle_.size()));
    // Even firing, pushed about by the lope (a cross-plane V8's two banks fire unevenly), and the
    // pulses' strengths uneven with it.
    static constexpr std::array<float, 12> shove{0, .55F, -.35F, .25F, 0, -.55F, .35F, -.25F, .15F, -.15F, .3F, -.3F};
    static constexpr std::array<float, 12> push{1, .7F, 1.15F, .8F, 1.1F, .75F, 1.2F, .85F, 1, .9F, 1.05F, .95F};
    for (int k = 0; k < n; ++k) {
        const auto i = static_cast<std::size_t>(k);
        angle_[i] = (static_cast<float>(k) + profile.lope * shove[i] * .45F) / static_cast<float>(n);
        punch_[i] = 1 + (push[i] - 1) * (.3F + profile.lope);
    }
    next_ = 0;
    phase_ = 0;
    retune_ = 0;
    carry_ = last_out_;   // (another engine: carry on from the last sample, not with a click)
    rpm_ = -1;            // (and its revs from where its own gearbox has them)
}

void EngineSynth::set_loops(const std::vector<const EngineLoop*>& loops) {
    loops_.clear();
    for (const auto* loop : loops)
        if (loop && loop->pcm.size() > 4 && loop->hz > 0 && loops_.size() < read_.size()) loops_.push_back(loop);
    read_.fill(0);
    for (std::size_t i = 0; i < loops_.size(); ++i) {
        // (tools/make_engine_loops.py trims each loop to a whole number of firings.)
        const double size = static_cast<double>(loops_[i]->pcm.size());
        const double firings = std::max(1.0, std::round(size * loops_[i]->hz / rate_));
        period_[i] = static_cast<float>(size / firings);
        double power = 0;
        for (const float v : loops_[i]->pcm) power += static_cast<double>(v) * v;
        loop_rms_[i] = static_cast<float>(std::sqrt(power / size));
        grain_power_[i] = loop_rms_[i] * loop_rms_[i];
    }
    for (auto& loop : grains_) for (auto& grain : loop) grain.on = false;
    grain_clock_ = 1;
    lead_ = -1;
    fade_in_ = 0;   // a new engine comes in over a few milliseconds, not with a click
    carry_ = last_out_;
}

void EngineSynth::render(short* out, int frames) {
    std::array<float, 512> chunk{};
    for (int done = 0; done < frames;) {
        const int n = std::min(frames - done, static_cast<int>(chunk.size()));
        render(chunk.data(), n);
        for (int i = 0; i < n; ++i) out[done + i] = static_cast<short>(std::clamp(chunk[static_cast<std::size_t>(i)], -1.0F, 1.0F) * 32000);
        done += n;
    }
}

namespace {
// Past the midpoint between two recordings' rates, how far the one playing holds on (in steps
// between them), and how long it takes to hand over to the next (seconds).
constexpr float kLoopHold = .15F, kLoopHandover = .12F;
// The recordings are levelled to -18 dBFS; this sits them where the synthesised engine was.
constexpr float kLoopLevel = 3.2F;

// A loop's sample at a fractional position (cubic Hermite, wrapping round).
float loop_at(const std::vector<float>& pcm, double at) {
    const auto size = static_cast<long>(pcm.size());
    const auto i = static_cast<long>(at);
    const auto t = static_cast<float>(at - static_cast<double>(i));
    const auto x = [&](long k) { return pcm[static_cast<std::size_t>(((i + k) % size + size) % size)]; };
    const float a = x(-1), b = x(0), c = x(1), d = x(2);
    const float c1 = .5F * (c - a), c2 = a - 2.5F * b + 2 * c - .5F * d, c3 = .5F * (d - a) + 1.5F * (b - c);
    return ((c3 * t + c2) * t + c1) * t + b;
}

// One exhaust pulse: a quick rise and a longer fall (peak 1 at 22% of its length).
float pulse_shape(float u) {
    const float x = u / .22F;
    return x * x * std::exp(2 * (1 - x));
}
}

void EngineSynth::render(float* out, int frames) {
    // In short blocks, each at the revs, load and volume glided a step closer to those last set:
    // a block's pitch and level are steady, but they never jump between one call and the next.
    constexpr int block = 32;
    const float rpm_glide = 1 - std::exp(-block / (rate_ * .035F));
    // The load opens up in 60 ms and dies back in 100 (an engine takes a moment to breathe in and
    // out): a key tapped on and off swells and eases instead of switching the sound on and off.
    const float load_rise = 1 - std::exp(-block / (rate_ * .06F)), load_fall = 1 - std::exp(-block / (rate_ * .1F));
    const float volume_glide = 1 - std::exp(-block / (rate_ * .03F));
    const float rpm_target = std::max(0.0F, params_.rpm), load_target = std::clamp(params_.load, 0.0F, 1.0F);
    const float volume_target = std::clamp(params_.volume, 0.0F, 1.0F);
    if (rpm_ < 0) {rpm_ = rpm_target; load_ = load_target; volume_ = volume_target;}
    for (int done = 0; done < frames;) {
        const int n = std::min(block, frames - done);
        rpm_ += (rpm_target - rpm_) * rpm_glide;
        load_ += (load_target - load_) * (load_target > load_ ? load_rise : load_fall);
        volume_ += (volume_target - volume_) * volume_glide;
        render_block(out + done, n);
        done += n;
    }
}

// One sample of the road under a moving vehicle (speed in m/s).
float EngineSynth::road(float speed) {
    const float paved = 1 - surface_, rough = surface_;
    // Every few hundredths of a second the surface changes a little (patched, worn, new): the
    // roar wanders by a few dB instead of hissing on as one flat noise; so do the wind's gusts.
    if (wander_-- <= 0) {
        wander_ = static_cast<int>(rate_ * .07F);
        texture_target_ = .5F * noise();
        if (noise() > .6F) gust_target_ = .5F + .5F * noise();
        chatter_target_ = .55F + .45F * std::abs(noise());
    }
    texture_ += (texture_target_ - texture_) * .0008F;
    gust_level_ += (gust_target_ - gust_level_) * .0002F;
    // The tyres' roar: the tread slapping the road (a band in the high hundreds) over the carcass's
    // drone; it climbs faster than the speed (about 35 dB from 20 to 100 km/h). Dirt and grass
    // drone lower and louder, with the tread's ring lost in it.
    const float pace = std::min(1.3F, std::pow(speed / 28, 1.4F));
    const float tread = tread_.run(noise()) * (.9F * paved + .35F * rough);
    const float carcass = carcass_.run(noise()) * (.8F + 1.1F * rough);
    rumble_ = rumble_ * .995F + noise() * .015F;   // the body shaking on the springs
    float out = (tread * 1.6F + carcass * 1.4F + rumble_ * (.4F + 1.2F * rough)) * pace * (1 + .45F * texture_);
    // The wind: little in town, a rush on the highway (its power climbs with the sixth power of the speed).
    const float rush = std::min(1.0F, speed * speed / 1500);
    wind_ = gust_.run(noise());
    out += wind_ * rush * rush * (.75F + .35F * gust_level_) * .9F;
    // Off the tarmac: stones and grit flicked up by the tyres, a crackle thickening with the speed.
    if (rough > .05F && speed > .5F && noise() * .5F + .5F < std::min(.5F, speed * rough * 3.5F / rate_ * 60)) grit_ += .4F + .6F * std::abs(noise());
    grit_ *= .86F;
    out += grit_band_.run(grit_ * noise()) * 1.1F * rough;
    // On the tarmac: the joints and patches, each felt twice (the front wheels, then the back).
    travelled_ += speed / rate_;
    float knock = 0;
    if (paved > .5F && speed > 4) {
        if (travelled_ >= next_joint_) {
            knock = .8F + .4F * std::abs(noise());
            second_axle_ = travelled_ + 2.6;
            next_joint_ = travelled_ + 9 + 26 * (.5F + .5F * noise());
        } else if (second_axle_ > 0 && travelled_ >= second_axle_) {
            knock = .65F;
            second_axle_ = -1;
        }
    } else if (travelled_ >= next_joint_) {
        next_joint_ = travelled_ + 9;
    }
    out += thump_band_.run(knock * std::min(1.0F, speed / 20)) * 2.2F;
    // A slide: the tyres sing (two of them, a little apart, each wavering and chattering as the
    // rubber grips and lets go), over the scrub of the rubber. On dirt there is no song, only the
    // spray of it.
    out *= .33F;
    float slide = 0;
    const float want = std::clamp(params_.squeal, 0.0F, 1.0F) * (speed > .3F ? 1.0F : 0.0F);
    squeal_level_ += (want - squeal_level_) * (want > squeal_level_ ? .0016F : .0006F);
    if (squeal_level_ > .002F) {
        squeal_drift_ += (noise() * .5F - squeal_drift_ * 3) / rate_ * 8;
        chatter_ += (chatter_target_ - chatter_) * .004F;
        const float pitch = profile_.squeal_hz * (1 + .1F * squeal_level_ + .04F * squeal_drift_);
        squeal_phase_[0] += pitch / rate_;
        squeal_phase_[1] += pitch * 1.071F / rate_;
        for (auto& ph : squeal_phase_) ph -= std::floor(ph);
        const auto tau = 2 * std::numbers::pi;
        const float song = static_cast<float>(std::sin(tau * squeal_phase_[0]) + .25 * std::sin(2 * tau * squeal_phase_[0]) + .08 * std::sin(3 * tau * squeal_phase_[0]) +
                                              .7 * std::sin(tau * squeal_phase_[1]));
        const float level = squeal_level_ * std::sqrt(squeal_level_);
        slide = (song * .13F * chatter_ * paved + scrub_.run(noise()) * (.35F * paved + .9F * rough)) * level;
        slide += carcass * level * rough * 1.2F;   // the spray off the dirt
    }
    return out + slide * .55F;
}

void EngineSynth::render_block(float* out, int frames) {
    const auto& p = profile_;
    const int n = std::clamp(p.cylinders, 1, static_cast<int>(angle_.size()));
    const float rpm = rpm_, load = load_, red = std::max(1000.0F, p.redline);
    const float rev = rpm / red;
    const float step = rpm / 120 / rate_;   // cycles (two turns) a sample
    const float burst_fall = std::exp(-1 / (rate_ * .0028F)), clatter_fall = std::exp(-1 / (rate_ * .0012F));
    const float blow_fall = std::exp(-1 / (rate_ * .35F)), spool_rate = 1 - std::exp(-1 / (rate_ * .7F));
    const float gain_rate = 1 - std::exp(-1 / (rate_ * .03F)), jake_rate = 1 - std::exp(-1 / (rate_ * .06F));
    const float sigh_fall = std::exp(-1 / (rate_ * .45F)), carry_fall = std::exp(-1 / (rate_ * .006F));
    const float speed = std::abs(params_.speed);
    surface_ += (std::clamp(params_.surface, 0.0F, 1.0F) - surface_) * std::min(1.0F, static_cast<float>(frames) / (rate_ * .15F));
    // Lifting off at speed: the overrun (and the turbo's blow-off).
    if (last_load_ - load > .4F && spool_ > .4F) blow_ = 1;
    overrun_ = load < .08F && rpm > p.idle * 1.7F ? std::min(1.0F, overrun_ + .2F) : std::max(0.0F, overrun_ - .05F);
    last_load_ = load;
    // The engine brake: off the gas at speed, the rig's jake barks (harder on the brakes).
    const bool barking = p.jake && params_.running && load < .08F && rpm > p.idle * 1.25F && speed > 3;
    float jake_target = barking ? std::clamp(.65F + .35F * params_.brake, 0.0F, 1.0F) : 0.0F;
#ifdef OUTLAND_RIGSOUND
    if (p.tractor && barking) jake_target = rigsound::compression(rpm, p.idle, params_.brake);
#endif
    // Air brakes: rolling, then stopped on the brakes - the sigh as they set.
    if (p.air_brakes) {
        if (speed > 2) held_ = 1;
        if (held_ > 0 && speed < .35F) { held_ = 0; sigh_ = 1; ++sighs_; }
    }
    // The pipe: the header's ring (a short pipe, its reflection back up) and the tailpipe's (an open
    // end, the wave comes back inverted). Sound runs about 520 m/s in hot exhaust gas.
    const int header_delay = std::clamp(static_cast<int>(2 * .7F / 520 * rate_), 1, static_cast<int>(header_.size()) - 1);
    const int tail_delay = std::clamp(static_cast<int>(2 * std::max(.5F, p.pipe) / 520 * rate_), 1, static_cast<int>(tail_.size()) - 1);
    const float through = std::clamp((p.muffler - 900) / 3000, 0.0F, .55F);   // how much gets past the muffler unsoftened
    const float cut = std::min(rate_ * .45F, p.muffler * (1 + .6F * load) * (1 + .5F * rev));
    const float muffle = 1 - std::exp(-2 * std::numbers::pi_v<float> * cut / rate_);
    // A pulse is as wide as the blowdown: about a sixth of a turn (wider on a diesel), sharper under load.
    const float cycle = rpm > 1 ? 120 / rpm : 1;
    // (Unity at 220 Hz; the rise with the revs tempered, so pulling hard is loud but not a roar
    // that runs the output into its limiter.)
    const float radiate = rate_ / (2 * std::numbers::pi_v<float> * 220) * std::pow(std::max(1.0F, p.idle) / std::max(rpm, p.idle), .35F) * 1.6F;
    const float width = std::clamp(cycle * (p.diesel ? .16F : .13F) * (1.15F - .3F * load), .0012F, .03F) * rate_;
    // The recordings: the lowest plays at the idle's firing rate (near its own), and the pitch
    // climbs with the revs (a little less than in step, so the top loop is never stretched thin).
    // One recording leads at a time: the one nearest the pitch, held a little past the midpoint to
    // the next (so revs hovering there don't flip it), handing over in a moment (equal power).
    // Two recordings held together at the same pitch drift in and out of step with each other
    // (their lengths differ), and the sum swells and hollows several times a second: choppy.
    std::array<float, 4> weight{}, speed_of{}, soft{};
    float tone_cut = 0, hz = 0;
    if (!loops_.empty()) {
        const float idle = std::max(1.0F, p.idle);
        // In step with the revs (the firing rate), from an idle held near the lowest loop's own rate.
        const float q0 = std::clamp(idle / 120 * static_cast<float>(n) / loops_[0]->hz, .7F, 1.3F);
        hz = loops_[0]->hz * q0 * std::max(rpm, idle * .5F) / idle;
        const auto last = loops_.size() - 1;
        // Where the pitch sits among the recordings' own rates (2.5: half way from the third to the fourth).
        float along = hz >= loops_[last]->hz ? static_cast<float>(last) : 0.0F;
        for (std::size_t i = 0; i < last; ++i)
            if (hz > loops_[i]->hz && hz < loops_[i + 1]->hz) {
                along = static_cast<float>(i) + std::log(hz / loops_[i]->hz) / std::log(loops_[i + 1]->hz / loops_[i]->hz);
                break;
            }
        const int nearest = std::clamp(static_cast<int>(std::lround(along)), 0, static_cast<int>(last));
        if (lead_ < 0 || lead_ > static_cast<int>(last)) {
            lead_ = nearest;
            hold_.fill(0);
            hold_[static_cast<std::size_t>(lead_)] = 1;
        } else if (nearest != lead_ && std::abs(along - static_cast<float>(lead_)) > .5F + kLoopHold) {
            lead_ = nearest;
        }
        const float handover = static_cast<float>(frames) / (rate_ * kLoopHandover);
        for (std::size_t i = 0; i < loops_.size(); ++i) {
            hold_[i] = static_cast<int>(i) == lead_ ? std::min(1.0F, hold_[i] + handover) : std::max(0.0F, hold_[i] - handover);
            weight[i] = std::sin(hold_[i] * std::numbers::pi_v<float> / 2);
        }
        for (std::size_t i = 0; i < loops_.size(); ++i) {
            // Slower than recorded: played slower. Faster: the firings come quicker, each read a
            // little faster too (a touch brighter as the revs climb, as an engine gets), the rest
            // made up by starting them sooner.
            const float ratio = hz / loops_[i]->hz;
            speed_of[i] = ratio <= 1 ? ratio : std::pow(ratio, .3F);
            soft[i] = std::clamp((speed_of[i] - 1.15F) / 1.1F, 0.0F, 1.0F);
        }
        // Off the throttle it's dull; on it, it opens up (more again through a sport exhaust).
        tone_cut = 1 - std::exp(-2 * std::numbers::pi_v<float> * std::min(rate_ * .45F, 650 * (1 + 2.2F * load) * (1 + rev)) / rate_);
    }
    const float bright = std::min(1.0F, .4F + .6F * load + through);
    // Louder as it revs, the more so pulling (the recordings are levelled flat: as they were, the
    // engine was as loud idling as at the redline).
    const float level = (.42F + .58F * load) * (1 - .4F * overrun_) * (1 + 1.5F * rev * rev * (.35F + .65F * load));
    const bool chop = params_.limiter && (firings_ / static_cast<std::uint64_t>(n)) % 3 == 0;
    for (int s = 0; s < frames; ++s) {
        if (retune_-- <= 0) {
            retune_ = 64;
            body_.tune(p.body_hz * (1 + .6F * rev), 1.6F, rate_);
            rasp_.tune(650 + rpm * .16F, 1.3F, rate_);
            crack_.tune(p.diesel ? 3300 : 2200, 1.6F, rate_);
            hiss_.tune(2600, 1.1F, rate_);
            // The tyres: the tread's roar (rising in pitch a little with speed), the carcass's
            // low drone, the wind round the body, the grit's crackle and the scrub of a slide.
            tread_.tune(620 + speed * 9, .9F, rate_);
            carcass_.tune(110 + speed * 2.5F, .8F, rate_);
            gust_.tune(900 + speed * 25, .5F, rate_);
            grit_band_.tune(2600, .9F, rate_);
            thump_band_.tune(68, 2.2F, rate_);
            scrub_.tune(2900, 1.1F, rate_);
            roar_.tune(220 + rpm * .12F, .9F, rate_);
            air_.tune(3800, .8F, rate_);
        }
        jake_ += (jake_target - jake_) * jake_rate;
        if (params_.running && step > 0 && n > 0) {
            // The next cylinder's firing point.
            phase_ += step;
            while (phase_ >= 0) {
                const auto i = static_cast<std::size_t>(next_);
                const float at = angle_[i];
                const float following = next_ + 1 < n ? angle_[i + 1] : 1 + angle_[0];
                ++firings_;
                const bool cut_out = params_.limiter && (++skip_ % 3 == 0);
                if (!cut_out) {
                    // Each firing a little different from the last.
                    float a = punch_[i] * (overrun_ > 0 ? .14F + .3F * (1 - overrun_) : .45F + .55F * load) * (1 + .1F * noise());
                    float wide = width * (1 + .06F * noise());
                    if (p.pops && overrun_ > .3F && (noise() > .78F)) { a += 2.6F; clatter_ += 1.6F; ++pops_; }
                    // The engine brake lets the compressed air out at the top: a hard, sharp bark.
                    if (jake_ > .05F) { a += jake_ * 1.8F; wide *= 1 - .5F * jake_; }
                    burst_ += a;
                    if (p.diesel) clatter_ += a * (.7F + .6F * (1 - load));   // the knock, loudest idling
                    for (auto& pulse : pulses_)
                        if (pulse.strength <= 0) { pulse = {0, std::max(2.0F, wide), a}; break; }
                }
                phase_ -= following - at;
                next_ = (next_ + 1) % n;
            }
        }
        // The pressure at the manifold: the pulses in flight.
        float pressure = 0;
        for (auto& pulse : pulses_) {
            if (pulse.strength <= 0) continue;
            pressure += pulse.strength * pulse_shape(pulse.at / pulse.length);
            if (++pulse.at >= pulse.length) pulse.strength = 0;
        }
        // Down the pipe: the header's and the tailpipe's rings.
        const float header = pressure + .3F * header_[static_cast<std::size_t>((header_at_ - header_delay + static_cast<int>(header_.size())) % static_cast<int>(header_.size()))];
        header_[static_cast<std::size_t>(header_at_)] = header;
        header_at_ = (header_at_ + 1) % static_cast<int>(header_.size());
        const float tail = header - .5F * tail_[static_cast<std::size_t>((tail_at_ - tail_delay + static_cast<int>(tail_.size())) % static_cast<int>(tail_.size()))];
        tail_[static_cast<std::size_t>(tail_at_)] = tail;
        tail_at_ = (tail_at_ + 1) % static_cast<int>(tail_.size());
        // The muffler (two gentle stages), and what gets past it raw (sport and straight pipes, the jake).
        muffle1_ += (tail - muffle1_) * muffle;
        muffle2_ += (muffle1_ - muffle2_) * muffle;
        const float raw = std::min(.85F, through + .55F * jake_);
        const float exhaust = muffle2_ + raw * (tail - muffle2_);
        // What comes out of the tailpipe is heard as the change in the flow (the steady push is
        // silent), so slow wide pulses at idle are soft and quick sharp ones at high revs loud.
        dc_out_ = (exhaust - dc_in_) * radiate;
        dc_in_ = exhaust;
        const float body = body_.run(dc_out_) * 1.6F;
        // The intake: a roar that breathes with the firings, under load and high in the revs.
        intake_ = roar_.run(noise() * (.25F + pressure * .5F)) * load * (.2F + .8F * rev) * 1.4F;
        burst_ *= burst_fall;
        clatter_ *= clatter_fall;
        const float rasp = rasp_.run(burst_ * noise()) * p.rasp * (.35F + .9F * load) * 3;
        const float clat = crack_.run(clatter_ * noise()) * 2.2F;
        // Turbo: spools with load and revs; whistles as it spins; blows off when the throttle lifts.
        spool_ += (load * rev - spool_) * spool_rate;
        float whistle_hz = 1800 + 5600 * spool_;
#ifdef OUTLAND_RIGSOUND
        if (p.tractor) {
            // A diesel turbine winds down through shifts without a petrol blow-off valve.
            blow_ = 0;
            whistle_hz = 650 + 1850 * spool_;
        }
#endif
        whistle_ += whistle_hz / rate_;
        whistle_ -= std::floor(whistle_);
        const float turbo = p.turbo * (std::sin(whistle_ * 2 * std::numbers::pi_v<float>) * spool_ * spool_ * .07F + hiss_.run(noise()) * blow_ * .6F);
        blow_ *= blow_fall;
        whine_phase_ += rpm / 60 * 4.6F / rate_;
        whine_phase_ -= std::floor(whine_phase_);
        const float whine = p.whine * std::sin(whine_phase_ * 2 * std::numbers::pi_v<float>) * (.015F + .05F * load) * rev;
        // The air brakes' sigh: a burst of air, falling away.
        const float sigh = air_.run(noise()) * sigh_ * (1 - std::exp(-(1 - sigh_) * 40)) * 1.3F;
        sigh_ *= sigh_fall;
        gain_ += ((params_.running ? 1.0F : 0.0F) - gain_) * gain_rate;
        float engine;
        if (loops_.empty()) {
            engine = (dc_out_ * 1.1F + body * .5F + intake_ * .6F + rasp * .6F + clat * .7F) * gain_ * p.gain + (turbo + whine) * gain_;
        } else {
            float recorded = 0;
            // The firing clock: when it comes round, each loop above its own rate starts a firing.
            const float power_glide = 1 / (rate_ * .12F);
            grain_clock_ += static_cast<double>(hz) / rate_;
            const bool fire = grain_clock_ >= 1;
            if (fire) grain_clock_ -= std::floor(grain_clock_);
            for (std::size_t i = 0; i < loops_.size(); ++i) {
                const auto& pcm = loops_[i]->pcm;
                const bool has_soft = soft[i] > 0 && loops_[i]->soft.size() == pcm.size();
                const auto sample = [&](double at) {
                    float x = loop_at(pcm, at);
                    if (has_soft) x += (loop_at(loops_[i]->soft, at) - x) * soft[i];
                    return x;
                };
                const double size = static_cast<double>(pcm.size());
                const float ratio = hz / loops_[i]->hz;
                auto& grains = grains_[i];
                if (weight[i] > 0 && ratio > 1) {
                    // A new firing: the recorded one nearest where the loop has got to, in a smooth
                    // window two firings wide (as read), its level shared with the others it overlaps.
                    if (fire) {
                        const double period = period_[i];
                        for (auto& grain : grains)
                            if (!grain.on) {
                                grain = {std::round(read_[i] / period) * period, 0, period_[i] / speed_of[i], true};
                                break;
                            }
                    }
                    float sum = 0;
                    for (auto& grain : grains) {
                        if (!grain.on) continue;
                        const float u = grain.at / grain.half - 1;   // -1 .. 1 across the window
                        const float window = .5F + .5F * std::cos(std::numbers::pi_v<float> * u);
                        double at = grain.centre + static_cast<double>((grain.at - grain.half) * speed_of[i]);
                        at -= std::floor(at / size) * size;
                        sum += window * sample(at);
                        if (++grain.at >= 2 * grain.half) grain.on = false;
                    }
                    // Held at the recording's own level: how much the overlapping firings add up to
                    // (or cancel, the recording's low drone between them) changes with the revs.
                    grain_power_[i] += (sum * sum - grain_power_[i]) * power_glide;
                    recorded += weight[i] * sum * std::clamp(loop_rms_[i] / std::sqrt(std::max(grain_power_[i], 1e-10F)), .25F, 8.0F);
                } else {
                    for (auto& grain : grains) grain.on = false;
                    if (weight[i] > 0) recorded += weight[i] * sample(read_[i]);
                }
                read_[i] += speed_of[i];
                if (read_[i] >= size) read_[i] -= size;
            }
#ifdef OUTLAND_RIGSOUND
            if (p.tractor) recorded *= .78F;
#endif
            tone_ += (recorded - tone_) * tone_cut;
            gate_ += ((chop ? .2F : 1.0F) - gate_) * gain_rate;
            // The jake's bark and the pops still come from the synthesised exhaust; the intake roar
            // and the rasp lift it under load. (A diesel's knock is in the recording.)
            float synth = (dc_out_ * 1.1F + body * .5F) * jake_ * .9F + intake_ * .35F + rasp * .3F + (p.diesel ? 0.0F : clat * .7F);
            fade_in_ = std::min(1.0F, fade_in_ + 1 / (rate_ * .02F));
            // The throttle eases the sound up and down (a step would click).
#ifdef OUTLAND_RIGSOUND
            if (p.tractor) {
                synth += rigsound::pulse(dc_out_, body, clat, load, jake_);
            }
#endif
            level_ += (level - level_) * gain_rate;
            bright_ += (bright - bright_) * gain_rate;
            engine = ((tone_ + (recorded - tone_) * bright_) * level_ * gate_ * fade_in_ * kLoopLevel + synth) * gain_ * p.gain + (turbo + whine) * gain_;
        }
        const float road = this->road(speed) + sigh;
        // (After a change of engine the old one's last sample fades out over a few milliseconds
        // instead of the sound jumping.)
        carry_ *= carry_fall;
        out[s] = std::tanh((engine * .42F + road) * 1.2F) * volume_ * .8F + carry_;
        last_out_ = out[s];
    }
}

} // namespace outland::game::vehicles
