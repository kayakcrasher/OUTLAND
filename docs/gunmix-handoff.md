# Gun audio

First pass on 3a1e651. OUTLAND_GUNMIX defaults to OFF. The option in
CMakeLists.txt applies to GunAudio.cpp and registers the headless test.
No new audio assets, generator changes, combat rules or save changes.

## Implementation

GunAudio.hpp adds a shared sound bank insertion helper. GunAudio.cpp loads
the existing close takes as waves and processes mono 16-bit 32 kHz audio
once before creating raylib aliases. Other formats use the original waveform.
Report.hpp provides 15 firearm profiles, attack and decay processing,
a falling resonance with a second harmonic, and brief action sounds.
Pump, bolt, lever and casing events remain in the existing playback path.
The rocket, taser and crossbow keep the original mix.

World shots crossfade over 22 to 52 metres using a continuous attenuation
curve, existing panning and sound travel delay. This can queue a second
voice inside the blend zone. Test large battles and startup times on Android.

## Verification

From the repository root with raylib 6 and Ninja installed, run

```sh
cmake -S . -B build/gunmix -G Ninja -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_GUNMIX=ON
cmake --build build/gunmix -j3 --target outland_gunmix_tests outland_gun_audio_tests outland_combat_tests outland_vehicle_audio_tests
ctest --test-dir build/gunmix -R '^outland_(gun_audio|gunmix|combat|vehicle_audio)_tests$' --output-on-failure
```

Linux CTest reported 100% tests passed, 0 tests failed out of 4 in 2.86 s.
A wrapper copied binaries off the noexec build volume. The existing gun mix
test passed before editing and with the option disabled after editing.
tests/unit/gunmix/test_report.cpp checks the distance curve, repeatability,
bounds, preserved special voices and five shipped WAVs.

A separate offline harness captured the game playback calls with a simple
stereo mixer, a 65% volume setting and 5 ms updates. The same pistol, rifle,
SMG, shotgun, sniper and three positional shots peaked at 2.004 before
and 0.653 after, relative to full scale 1. Playback previews were loudness
matched after measurement. This is a scripted comparison, not a device test.
Check audibility against vehicles, ambience and dialogue on phone speakers
and headphones before final tuning. The latest inspected Claude tip 9b2ea09
is already in main. Only CMakeLists.txt among these shared files differs
between that commit and the base.
