#pragma once
#include "outland/game/combat/WeaponDefinition.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>

namespace outland::game::gunmix {
using Id = combat::WeaponId;
struct Voice {
    float body_hz, decay_ms, action_ms, gain;
};
inline Voice voice(Id id) {
    switch (id) {
        case Id::Pistol: return {215, 62, 32, .67F};
        case Id::MachinePistol: return {235, 43, 26, .49F};
        case Id::Smg: return {178, 48, 31, .50F};
        case Id::Lmg: return {123, 74, 48, .51F};
        case Id::BurstCarbine: return {186, 53, 34, .51F};
        case Id::Rifle: return {154, 70, 41, .56F};
        case Id::Shotgun: return {103, 138, 0, .68F};
        case Id::DoubleBarrel: return {92, 158, 0, .69F};
        case Id::AutoShotgun: return {118, 94, 63, .59F};
        case Id::Sniper: return {110, 175, 0, .69F};
        case Id::LeverRifle: return {133, 121, 0, .66F};
        case Id::Revolver: return {160, 110, 0, .66F};
        case Id::HandCannon: return {126, 125, 55, .66F};
        case Id::BattleRifle: return {138, 88, 46, .58F};
        case Id::MarksmanRifle: return {142, 112, 52, .63F};
        default: return {}; // Rocket, crossbow and taser have their own sound design.
    }
}

// Morph from the close report to the muffled recording without changing
// propagation time. Equal power for the two independently generated takes.
inline float distant_weight(float metres) {
    const float t = std::clamp((metres - 22.F) / 30.F, 0.F, 1.F);
    return t*t*(3-2*t);
}

// One in-place pass over the shipped mono 32 kHz PCM when the bank loads.
// Keep the three takes, tightening their envelopes and adding slide
// detail only for actions which cycle on firing. No work in the audio callback.
inline void shape(std::span<short> pcm, Id id, unsigned take) {
    const Voice v = voice(id);
    if (!v.body_hz) return;
    const float decay = std::exp(-1.F / (32*v.decay_ms));
    const float pitch = v.body_hz * (.98F + .02F*take);
    const int action = static_cast<int>(32*v.action_ms);
    std::uint32_t seed = 19283u + take*71u + static_cast<unsigned>(id)*13u;
    float low=0, mid=0, energy=1, snap=1, action_env=0, phase=0, bend=1, last=0;
    const float snap_decay = std::exp(-1.F/120);
    const float bend_decay = std::exp(-1.F/580);
    const float metal_decay = std::exp(-1.F/105);
    int i=0;
    for (short& sample : pcm) {
        const float x=sample/32768.F;
        low += .044F*(x-low);
        mid += .42F*(x-mid);
        seed=1664525u*seed+1013904223u;
        const float noise=static_cast<float>(seed>>8)/8388608.F-1;
        const float edge=noise-last;
        last=noise;
        // The short downward resonance and its second harmonic carry on phone speakers.
        float body=0;
        if (i<6400) {
            phase += .00019634954F*pitch*(.68F+.62F*bend);
            body=(std::sin(phase)+.41F*std::sin(2*phase))*bend*(1-snap);
            bend *= bend_decay;
        }
        if (action && i==action) action_env=.14F;
        if (action && i==action+352) action_env=.075F;
        const float report=(.32F*low+.49F*(mid-low)+.30F*(x-mid))*(.34F+.66F*energy);
        const float y=report+.32F*body+.25F*edge*snap+edge*action_env;
        sample=static_cast<short>(std::clamp(y,-.84F,.84F)*32767);
        energy *= decay;
        snap = i<1600 ? snap*snap_decay : 0;
        action_env = action_env>.00001F ? action_env*metal_decay : 0;
        ++i;
    }
}
}
