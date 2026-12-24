#include "outland/game/gunmix/Report.hpp"
#include <raylib.h>
#include <cassert>
#include <vector>

using namespace outland::game::gunmix;

int main() {
    assert(distant_weight(10) == 0 && distant_weight(55) == 1);
    float prev = 0;
    for (int i = 0; i < 700; ++i) {
        const float w = distant_weight(i*.1F);
        assert(w >= prev && w-prev < .006F);
        prev = w;
    }
    std::vector<short> signal(32000, 1000);
    for (Id id : {Id::Crossbow, Id::Rocket, Id::Taser}) {
        auto copy = signal;
        shape(copy, id, 0);
        assert(copy == signal);
    }
    for (size_t i=0; i<outland::game::combat::weapon_count; ++i) {
        const Id id = static_cast<Id>(i);
        if (!voice(id).gain) continue;
        auto a = signal, b = signal;
        shape(a, id, 0);
        shape(b, id, 1);
        assert(a != b);
        for (auto x : a) assert(std::abs(int(x)) <= 27525);
    }
    SetTraceLogLevel(LOG_WARNING);
    // The retail WAVs must work without an audio device. Check the initial
    // attack, attenuation of accumulated tails and deterministic processing.
    auto check = [](const char* path, Id id) {
        Wave w = LoadWave(path);
        assert(IsWaveValid(w) && w.channels == 1 && w.sampleRate == 32000 && w.sampleSize == 16);
        auto samples = std::span(static_cast<short*>(w.data), w.frameCount);
        const std::vector<short> original(samples.begin(), samples.end());
        auto again = original;
        shape(samples, id, 0);
        shape(again, id, 0);
        assert(std::equal(again.begin(), again.end(), samples.begin()));
        double attack=0, old_tail=0, tail=0;
        for (size_t i=0; i<samples.size(); ++i) {
            if (i<1280) attack += double(samples[i])*samples[i];
            if (i>=6400) {
                tail += double(samples[i])*samples[i];
                old_tail += double(original[i])*original[i];
            }
        }
        assert(attack > 1280.*1000*1000 && tail > 0 && tail < old_tail*.2);
        UnloadWave(w);
    };
    check("assets/audio/weapons/smg_0.wav", Id::Smg);
    check("assets/audio/weapons/shotgun_0.wav", Id::Shotgun);
    check("assets/audio/weapons/rifle_0.wav", Id::Rifle);
    check("assets/audio/weapons/pistol_0.wav", Id::Pistol);
    check("assets/audio/weapons/sniper_0.wav", Id::Sniper);
}
