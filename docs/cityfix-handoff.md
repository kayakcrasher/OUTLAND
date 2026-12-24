# Verda City window flicker

## Status

Implemented for the Verda city centre and its approaches. The branch uses the repository's opt-in switch `OUTLAND_CITYFIX`. Enable it for release builds. No changes to models, placements, collision, or save data.

The window glass on the north walk-up sits 4 cm in front of brick. Viewed from 178 m, the original 5 cm near plane gives that gap about one 24-bit depth step. A small camera movement could replace a full row of windows with brick.

## Changes

- `include/outland/render/cityfix/Depth.hpp` chooses a 30 cm near plane around Verda, 15 cm for first person, scopes and aiming, and the original 60 cm during the airborne drop. The change fades out over 150 m on the approach roads.
- `src/engine/render/Renderer.cpp` applies one projection to the world and its lights and restores the usual near plane for subsequent menus.
- `src/engine/render/WorldShading.cpp` scales the existing road depth offset to keep the same separation from terrain. The high-altitude pass retains its original offset.
- `CMakeLists.txt` adds the build option and the headless test in `tests/unit/cityfix/test_depth.cpp`.
- `tools/cityfix_probe.cpp` is an optional desktop diagnostic. Compile as C++20 with the project and raylib 6 include directories and link outland_render, outland_core and raylib. Run from the repository root with a display. It writes facade-5.png, facade-15.png and facade-30.png to the working directory.

## Verification

Configure with `-DOUTLAND_CITYFIX=ON -DOUTLAND_BUILD_TESTS=ON`. Build outland_render and the six test targets below. Run:

```sh
ctest --test-dir build -R '^outland_(cityfix|signage|road_surface|road_conflict|stairs|wayfinder)_tests$' --output-on-failure
```

The original cached road-conflict executable failed. Rebuilding that test against unmodified main cleared the failure. The enabled run produced:

```text
1/6 Test  #3: outland_stairs_tests .............   Passed    5.84 sec
    Start  2: outland_wayfinder_tests
2/6 Test  #2: outland_wayfinder_tests ..........   Passed    0.02 sec
    Start  1: outland_cityfix_tests
3/6 Test  #1: outland_cityfix_tests ............   Passed    0.00 sec
    Start 65: outland_road_surface_tests
4/6 Test #54: outland_signage_tests ............   Passed   24.92 sec
5/6 Test #89: outland_road_conflict_tests ......   Passed   27.31 sec
6/6 Test #65: outland_road_surface_tests .......   Passed   28.68 sec

100% tests passed out of 6

Total Test time (real) =  34.57 sec
```

The 720 by 480 desktop probe measured 316,335 changed pixel samples over 21 transitions with a 5 cm near plane, 7,271 at 15 cm and 6,901 at 30 cm. This is an isolated GLB with a narrow field of view and slight camera motion, so the counts include normal edge and texture movement. It is not an Android benchmark.

## Follow-up

Playtest on Android. Check the walk-ups from down the street, then aim a rifle and move the camera near walls, doors, and railings. Objects closer than the new near plane can clip. This addresses depth conflicts, not distance culling, texture aliasing or unrelated placement errors.

The checkout was shallow. Merge bases were unavailable for recent Claude branches. Direct comparisons with 6e9715b, bec2b6a and 4f82f10 show differences in CMake and Renderer, and the latter two also differ in WorldShading. Codex assisted with the implementation and checks.
