# Big rig audio

Implemented for the semi tractor on 05a90d0. OUTLAND_RIGSOUND defaults to OFF.
The change affects sound only. Handling, fuel use, brakes, saves, and the driving
HUD use the existing simulation.

## What changed

* EngineSynth.hpp and EngineSynth.cpp flag the semi profile, schedule ten audio
  ratios and blend the existing exhaust and knock pulses with the recorded diesel.
  A lower turbine whistle winds down without a blow-off sound. The compression
  brake now needs braking input and fades near idle. Other vehicles keep their tuning.
* VehicleAudio.cpp reduces player engine load during shifts. Diesel.hpp contains
  the ratio, fuel, compression and pulse calculations. No new recordings or dependencies.
  The existing Detroit 6.2L loops are credited in assets/audio/engines/CREDITS.md.
* CMakeLists.txt registers the optional code and tests/unit/rigsound/test_diesel.cpp.
  Keep the definition public on outland_render so consumers share the same profile layout.

## Reproduce

From the repository root with raylib 6 and Ninja installed, run

```sh
cmake -S . -B build/rigsound -G Ninja -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_RIGSOUND=ON
cmake --build build/rigsound -j3 --target outland_rigsound_tests outland_engine_synth_tests outland_vehicle_audio_tests outland_vehicle_tests
ctest --test-dir build/rigsound -R '^outland_(rigsound|engine_synth|vehicle_audio|vehicle)_tests$' --output-on-failure
```

Before editing, the engine synth and vehicle audio tests passed. With the feature
disabled after editing, ran the engine synth test and syntax-checked VehicleAudio.
The Linux build used a noexec RAM disk, so a CTest wrapper copied each test
to executable storage before running it. Recent Claude tip 9b2ea09 is already
in main. Among these shared files only CMakeLists.txt differs from that tip.

With the feature enabled, CTest reported 100% tests passed out of 4 in 3.14 seconds.

## Listen on device

The comparison clips use the stock diesel WAV files and an 18-second scripted
drive including idle, acceleration, lift, braking and stopping. The new mix
reached 0.512 peak or less at the player volume setting of 0.65. No full
Android or cab speaker test yet. Check the stock semi and an upgraded tractor
with the radio off. Listen for brief dips under power, a quieter coast, stronger
compression on the brake and a single air release at a stop. Compare a flatbed
to verify that other diesel profiles retain the old sound.
