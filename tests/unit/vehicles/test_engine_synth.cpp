#include "outland/game/vehicles/EngineSynth.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
using namespace outland::game::vehicles;
namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { ++failures; std::cerr << "FAIL: " << what << '\n'; }
}
double rms(const std::vector<float>& s) {
    double sum = 0;
    for (const float v : s) sum += v * v;
    return std::sqrt(sum / static_cast<double>(s.size()));
}
} // namespace
int main() {
    constexpr int rate = 22050;
    // Every cylinder fires once every two turns: a four at 3000 rpm fires 100 times a second.
    {
        EngineSynth synth(rate);
        synth.set_profile(engine_profile("hatchback"));
        synth.set({true, 3000, .5F, 0, 0, 1, false});
        std::vector<float> second(rate);
        synth.render(second.data(), rate);
        check(std::abs(static_cast<double>(synth.firings()) - 100) <= 2, "a four at 3000 rpm fires 100 times a second: " + std::to_string(synth.firings()));
        bool finite = true, bounded = true;
        for (const float v : second) { finite &= std::isfinite(v); bounded &= std::abs(v) <= 1; }
        check(finite && bounded, "the samples are finite and in range");
        check(rms(second) > .02, "an engine you can hear");
    }
    // A V8 fires twice as often as a four at the same revs; working hard is louder than idling.
    {
        EngineSynth eight(rate), idle(rate), hard(rate);
        eight.set_profile(engine_profile("muscle"));
        eight.set({true, 3000, .5F, 0, 0, 1, false});
        std::vector<float> buffer(rate);
        eight.render(buffer.data(), rate);
        check(std::abs(static_cast<double>(eight.firings()) - 200) <= 2, "a V8 at 3000 rpm fires 200 times a second");
        idle.set_profile(engine_profile("sedan"));
        hard.set_profile(engine_profile("sedan"));
        idle.set({true, 700, 0, 0, 0, 1, false});
        hard.set({true, 5000, 1, 0, 0, 1, false});
        std::vector<float> a(rate), b(rate);
        idle.render(a.data(), rate);
        hard.render(b.data(), rate);
        check(rms(b) > rms(a) * 2, "full throttle at 5000 is much louder than idle");
        EngineSynth off(rate);
        off.set_profile(engine_profile("sedan"));
        off.set({false, 0, 0, 0, 0, 1, false});
        off.render(a.data(), rate);
        check(rms(a) < 1e-4 && off.firings() == 0, "an engine that isn't running is silent");
    }
    // The parts: straight pipes are louder and pop on the overrun; the racing engine revs higher.
    {
        const auto plain = engine_profile("hatchback"), piped = engine_profile("hatchback", 0, 2), racing = engine_profile("hatchback", 5);
        check(piped.gain > plain.gain && piped.pops && !plain.pops, "straight pipes: louder, and they pop");
        check(racing.redline > plain.redline, "the racing engine revs out further");
        check(engine_profile("hatchback", 2).cylinders == 8, "the big block is a V8");
        check(engine_profile("semi").diesel && engine_profile("semi").redline < 2500, "a big rig is a slow-revving diesel");
        EngineSynth synth(rate);
        synth.set_profile(piped);
        synth.set({true, 5000, 0, 20, 0, 1, false});   // off the gas, high revs: the overrun
        std::vector<float> buffer(rate);
        for (int i = 0; i < 4; ++i) synth.render(buffer.data(), rate);
        check(synth.pops() > 0, "straight pipes crackle on the overrun");
    }
    // Idling is soft, pulling hard loud; a big rig's engine brake barks off the gas at speed, and
    // its air brakes sigh when it stops.
    {
        const auto semi = engine_profile("semi");
        check(semi.jake && semi.air_brakes && !engine_profile("hatchback").jake, "a big rig has an engine brake and air brakes");
        EngineSynth idle(rate), hard(rate), coast(rate), barking(rate);
        for (auto* s : {&idle, &hard, &coast, &barking}) s->set_profile(semi);
        auto car = engine_profile("hatchback");
        car.jake = false;
        coast.set_profile(car);
        idle.set({true, semi.idle, 0, 0, 0, 1, false});
        hard.set({true, semi.redline * .9F, 1, 25, 0, 1, false});
        barking.set({true, semi.redline * .75F, 0, 25, 0, 1, false, 1});
        coast.set({true, car.redline * .6F, 0, 25, 0, 1, false});
        std::vector<float> a(rate), b(rate), c(rate), e(rate);
        for (int i = 0; i < 2; ++i) { idle.render(a.data(), rate); hard.render(b.data(), rate); barking.render(c.data(), rate); coast.render(e.data(), rate); }
        check(rms(b) > rms(a) * 2.5, "a rig pulling hard is far louder than idling: " + std::to_string(rms(b)) + " / " + std::to_string(rms(a)));
        check(rms(a) > .02, "you can hear a rig idle");
        check(barking.jake() > .9F && rms(c) > rms(b), "the engine brake barks, louder than pulling");
        check(rms(e) < rms(c) * .6, "a car coasting is nothing like it");
        EngineSynth stopping(rate);
        stopping.set_profile(semi);
        std::vector<float> chunk(rate / 10);
        for (float v = 12; v >= 0; v -= 1) { stopping.set({true, semi.idle, 0, v, 0, 1, false, 1}); stopping.render(chunk.data(), rate / 10); }
        check(stopping.sighs() == 1, "the air brakes sigh once as it stops");
    }
    // The road: the roar climbs steeply with speed; dirt drones louder than tarmac; a slide on the
    // tarmac sings (a tone well above the roar), on dirt only sprays.
    {
        const auto road = [&](float speed, float squeal, float surface) {
            EngineSynth s(rate);
            s.set_profile(engine_profile("hatchback"));
            EngineSynth::Params p;
            p.running = false; p.speed = speed; p.squeal = squeal; p.surface = surface;
            s.set(p);
            std::vector<float> out(rate * 2);
            s.render(out.data(), static_cast<int>(out.size()));
            return std::vector<float>(out.begin() + rate, out.end());
        };
        const auto slow = road(8, 0, 0), fast = road(32, 0, 0), dirt = road(15, 0, 1), paved = road(15, 0, 0);
        check(rms(fast) > rms(slow) * 4, "the tyres' roar climbs with the speed: " + std::to_string(rms(slow)) + " -> " + std::to_string(rms(fast)));
        check(rms(fast) < .2, "but the highway doesn't drown the engine: " + std::to_string(rms(fast)));
        check(rms(dirt) > rms(paved) * 1.2, "dirt drones louder than tarmac");
        // How tonal: the strongest frequency's share against the band's average (a slow DFT is fine here).
        const auto peakiness = [&](const std::vector<float>& x) {
            double best = 0, sum = 0;
            int bins = 0;
            for (int hz = 600; hz <= 2000; hz += 5) {
                double re = 0, im = 0;
                for (int i = 0; i < 8192; ++i) {
                    const double a = 2 * 3.14159265358979 * hz * i / rate;
                    re += x[static_cast<std::size_t>(i)] * std::cos(a);
                    im += x[static_cast<std::size_t>(i)] * std::sin(a);
                }
                const double m = re * re + im * im;
                best = std::max(best, m);
                sum += m;
                ++bins;
            }
            return best / (sum / bins);
        };
        const auto sliding = road(15, 1, 0), spraying = road(15, 1, 1);
        check(rms(sliding) > rms(paved) * 1.5, "a slide is heard over the roar");
        check(peakiness(sliding) > peakiness(paved) * 4, "the tyres sing: " + std::to_string(peakiness(sliding)) + " vs " + std::to_string(peakiness(paved)));
        check(peakiness(spraying) < peakiness(sliding) / 3, "on dirt they don't sing");
    }
    // The gearbox: pulling away the revs rise, it shifts up through the gears as the speed climbs,
    // and comes back down as it slows; the revs never pass the redline.
    {
        const auto p = engine_profile("sedan");
        Gearbox box;
        box.reset(p);
        float speed = 0, highest = 0;
        for (int i = 0; i < 600; ++i) {
            speed = std::min(1.0F, speed + .002F);
            highest = std::max(highest, box.update(1.0F / 60, speed, 1, p));
        }
        check(box.gear() == p.gears, "all the way up the gears: " + std::to_string(box.gear()));
        check(highest <= p.redline * 1.02F, "never past the redline");
        for (int i = 0; i < 600; ++i) {
            speed = std::max(0.0F, speed - .002F);
            box.update(1.0F / 60, speed, 0, p);
        }
        check(box.gear() <= 2 && box.rpm() < p.idle * 1.5F, "back down the gears to a stop");
        Gearbox belt;
        const auto sxs = engine_profile("sxs");
        belt.reset(sxs);
        for (int i = 0; i < 120; ++i) belt.update(1.0F / 60, 0, 1, sxs);
        check(sxs.cvt && belt.rpm() > sxs.idle * 2, "a belt drive revs up with the throttle");
    }
    // It shifts on the pedal held, not every blip of it: a key tapped four times a second at a
    // steady speed doesn't send it hunting up and down the gears (a choppy, hiccuping note).
    for (const char* car : {"hatchback", "muscle", "semi"}) {
        const auto p = engine_profile(car);
        Gearbox box;
        box.match(.4F, .2F, p);
        int shifts = 0, gear = box.gear();
        for (int i = 0; i < 600; ++i) {
            box.update(1.0F / 60, .4F, (i / 8) % 2 == 0 ? 1.0F : 0.0F, p);
            if (box.gear() != gear) { ++shifts; gear = box.gear(); }
        }
        check(shifts <= 3, std::string(car) + ": a tapped throttle doesn't hunt the gears: " + std::to_string(shifts) + " shifts in 10 s");
        // Off the gas at a steady speed it settles in a gear and stays there.
        for (int i = 0; i < 300; ++i) box.update(1.0F / 60, .4F, 0, p);
        gear = box.gear();
        shifts = 0;
        for (int i = 0; i < 600; ++i) {
            box.update(1.0F / 60, .4F, 0, p);
            shifts += box.gear() != gear;
            gear = box.gear();
        }
        check(shifts == 0, std::string(car) + ": cruising, it holds its gear");
    }
    // An engine first heard mid-drive is already in the gear it would have reached, at its revs.
    {
        const auto p = engine_profile("sedan");
        Gearbox driven, heard;
        driven.reset(p);
        float speed = 0;
        for (int i = 0; i < 1200; ++i) {
            speed = std::min(.6F, speed + .002F);
            driven.update(1.0F / 60, speed, .3F, p);
        }
        heard.match(.6F, .3F, p);
        check(heard.gear() > 1 && std::abs(heard.gear() - driven.gear()) <= 1, "matched to the gear it would be in: " + std::to_string(heard.gear()) + " / " + std::to_string(driven.gear()));
        check(std::abs(heard.rpm() - driven.rpm()) < p.redline * .15F, "and near its revs");
    }
    // The recordings: each kind of engine its own loops, played pitched to the revs.
    {
        check(engine_loops("semi").front() == "diesel_idle" && engine_loops("muscle").front() == "v8_lope" &&
                  engine_loops("police").front() == "v8_idle" && engine_loops("hatchback").size() == 4 &&
                  engine_loops("hatchback", 2).front() == "v8_lope",
              "diesels, V8s and fours each have their loops (and the big block is a V8)");
        check(engine_loop_hz("v8_high") > engine_loop_hz("v8_idle"), "the loops are recorded up the revs");
        // Two stand-in loops: a 40 Hz and an 80 Hz tone.
        EngineLoop low, high;
        low.hz = 40; high.hz = 80;
        for (int i = 0; i < rate; ++i) {
            low.pcm.push_back(.2F * std::sin(2 * 3.14159265F * 40 * static_cast<float>(i) / rate));
            high.pcm.push_back(.2F * std::sin(2 * 3.14159265F * 80 * static_cast<float>(i) / rate));
        }
        const auto crossings = [](const std::vector<float>& s) {
            int n = 0;
            for (std::size_t i = 1; i < s.size(); ++i) n += (s[i - 1] < 0) != (s[i] < 0);
            return n;
        };
        auto p = engine_profile("van");
        p.rasp = 0; p.turbo = 0;
        EngineSynth idle(rate), revving(rate);
        for (auto* s : {&idle, &revving}) { s->set_profile(p); s->set_loops({&low, &high}); }
        check(idle.recorded(), "the synth plays the recordings it is given");
        idle.set({true, p.idle, 0, 0, 0, 1, false});
        revving.set({true, p.idle * 3, 0, 0, 0, 1, false});
        std::vector<float> a(rate), b(rate);
        idle.render(a.data(), rate);
        revving.render(b.data(), rate);
        bool finite = true;
        for (const float v : b) finite &= std::isfinite(v) && std::abs(v) <= 1;
        check(finite && rms(a) > .02, "a recorded engine you can hear");
        check(crossings(b) > crossings(a) * 1.8, "the recording's pitch climbs with the revs: " + std::to_string(crossings(a)) + " -> " + std::to_string(crossings(b)));
        // Between two recordings' own rates only one leads, so the level holds steady: two played
        // together at the same pitch drift in and out of step (no recording is exactly at its
        // rate), swelling and hollowing several times a second.
        EngineLoop low_off;
        low_off.hz = 40;
        for (int i = 0; i < rate; ++i) low_off.pcm.push_back(.2F * std::sin(2 * 3.14159265F * 42 * static_cast<float>(i) / rate));
        const int n = std::max(1, p.cylinders);
        const float q0 = std::clamp(p.idle / 120 * static_cast<float>(n) / 40, .7F, 1.3F);
        for (const float along : {.3F, .45F, .6F}) {
            const float rpm = p.idle * std::pow(40 * std::pow(2.0F, along) / (40 * q0), 1 / .75F);
            EngineSynth between(rate);
            between.set_profile(p);
            between.set_loops({&low_off, &high});
            between.set({true, rpm, .5F, 0, 0, 1, false});
            std::vector<float> c(rate * 2);
            between.render(c.data(), static_cast<int>(c.size()));
            double lo = 1e9, hi = 0;
            const int w = rate / 20;
            for (int at = rate / 2; at + w <= static_cast<int>(c.size()); at += w) {
                const double level = rms(std::vector<float>(c.begin() + at, c.begin() + at + w));
                lo = std::min(lo, level);
                hi = std::max(hi, level);
            }
            check(hi < lo * 1.35, "between two recordings the level holds steady: " + std::to_string(lo) + " .. " + std::to_string(hi));
        }
        EngineSynth none(rate);
        none.set_loops({nullptr});
        check(!none.recorded(), "no recordings: synthesised");
    }
    // Above a recording's own rate it is replayed a firing at a time at the engine's firing rate:
    // the note follows the revs all the way up (before, the pitch rose only three quarters as fast
    // and the recording was sped up, so a four at the redline droned below 150 Hz), and the level
    // rises with the revs instead of staying flat.
    {
        EngineLoop loop;
        loop.hz = 22050.0F / 400;   // a firing every 400 samples
        loop.pcm.assign(400 * 40, 0);
        for (std::size_t i = 0; i < loop.pcm.size(); ++i) {
            const float u = static_cast<float>(i % 400) / 400;
            loop.pcm[i] = std::exp(-u * 18) * std::sin(u * 40) * .5F;   // a sharp pulse each firing, ringing down
        }
        loop.prepare();
        const auto pitch_of = [&](float rpm, double* level) {
            EngineSynth synth(rate);
            synth.set_profile(engine_profile("hatchback"));
            synth.set_loops({&loop});
            synth.set({true, rpm, 1, 0, 0, 1, false});
            std::vector<float> warm(rate / 2), s2(rate / 2);
            synth.render(warm.data(), static_cast<int>(warm.size()));
            synth.render(s2.data(), static_cast<int>(s2.size()));
            *level = rms(s2);
            int best = 0; double top = -1;
            for (int lag = 40; lag < 1200; ++lag) {
                double c = 0;
                for (std::size_t i = 0; i + static_cast<std::size_t>(lag) < s2.size(); ++i) c += s2[i] * s2[i + static_cast<std::size_t>(lag)];
                if (c > top) { top = c; best = lag; }
            }
            return static_cast<float>(rate) / static_cast<float>(best);
        };
        // The idle plays the loop near its own rate (held within 0.7 of it); the pitch then climbs in step.
        const float idle_hz = loop.hz * .7F;
        double low = 0, high = 0;
        const float slow = pitch_of(850, &low), fast = pitch_of(850 * 3, &high);
        check(std::abs(slow - idle_hz) < idle_hz * .04F, "at idle the loop plays at the idle's pitch: " + std::to_string(slow));
        check(std::abs(fast - idle_hz * 3) < idle_hz * 3 * .04F, "three times the revs, three times the pitch (it was 2.3): " + std::to_string(fast));
        check(high > low * 1.1, "louder at 2550 rpm on the throttle than at idle");
    }
    if (failures == 0) std::cout << "engine synth ok\n";
    return failures == 0 ? 0 : 1;
}
