# Stair movement and switchback prototype

## What works

Branch `codex/stairs` is based on `80e3622`. Turn on `OUTLAND_STAIRS` for player movement and posing in existing stairwells. The option defaults to OFF. The new two-flight module is a separate collision fixture and design sample. It is not placed in the world.

The normal sprint can travel 50 cm in one 50 ms frame. A 28 cm tread can be missed. Grounded movement now checks shorter horizontal segments, yields at the first riser and lets normal floor resolution place the body. The player slows to 22% of the requested speed on a flight, including a 39 cm runout. The camera eases the vertical change separately from collision and weapon origin. The shoulder camera moves closer and checks clearance around the lens. The leg solver uses bind lengths and local floor samples.

## Files

- `include/outland/game/stairs/{Steps,Legs,Camera}.hpp` and `src/game/stairs/Steps.cpp` hold movement, foot targets, leg fitting and camera clearance.
- `tools/stairs_model.py` creates the original `assets/stairs/switchback.glb` using Python's standard library. Two 1.8 m lanes share a 1.8 m deep turn. Each flight rises 3.6 m in 18 steps. The lower and upper exits are open for connection to building floors. Use the same GLB for rendering and collision.
- `tests/unit/stairs/test_steps.cpp` covers the prototype, the three-story brown 12 m Main Street building and a synthetic rig.
- Shared changes include the CMake switch and test, the movement and view hooks in Renderer.cpp, pose and cache fields in SkeletalGait.hpp and CharacterRenderer.hpp, procedural pose selection in CharacterRenderer.cpp and leg and ankle hooks in SkeletalGait.cpp.

## Build and verify

Use the repository's desktop toolchain from the project root.

```sh
cmake -S . -B build -DOUTLAND_STAIRS=ON -DOUTLAND_BUILD_TESTS=ON
cmake --build build --target outland_stairs_tests outland_stairwells_tests outland_mesh_collision_tests outland_skeletal_gait_tests
ctest --test-dir build -R '^outland_(stairs|stairwells|mesh_collision|skeletal_gait)_tests$' --output-on-failure
cmake --build build --target outland
```

Launch the desktop game from the repository root. Enter a three-story Main Street building. Walk and sprint both ways, stop mid-flight, turn, aim, and switch views. Check tread contact, shoulder clearance, weapon alignment and recovery on flat ground.

## Limits and next checks

- Rises and drops of 14.5 to 23.5 cm can trigger the gait, including isolated curbs. Foot placement is approximate, especially on diagonal approaches. Crouching keeps its normal pose. NPCs are unchanged.
- The camera test checks eye and lens positions against prototype triangles along a representative path. It does not simulate every look direction, combat trace or device. Check frame time and camera behavior on Android before enabling by default.
- The 90-flight slow traversal suite checks existing geometry. The new fast tests cover two buildings at 20, 30 and 60 FPS. Review the prototype in context before adapting other buildings. No existing generated assets, maps, save data or workflows changed.
- The shallow checkout lacks merge bases for recent Claude tips. Direct comparisons with nice-ritchie, nifty-bell and charming-sagan show differences in all six shared files. Check concurrent changes when merging.
- Codex assisted with implementation, model generation, tests and review.

## Results

Baseline with the option off passed all three original targeted tests. Final shared translation units passed syntax checking with the option off. The enabled desktop run below includes Shopping and Waterfront. The renderer and tests were built. No complete game package, full suite or Android build was run.

```text
    Start   1: outland_stairs_tests
1/4 Test   #1: outland_stairs_tests .............   Passed    3.63 sec
    Start  45: outland_mesh_collision_tests
2/4 Test  #45: outland_mesh_collision_tests .....   Passed   17.66 sec
    Start  46: outland_stairwells_tests
3/4 Test  #46: outland_stairwells_tests .........   Passed   31.53 sec
    Start 129: outland_skeletal_gait_tests
4/4 Test #129: outland_skeletal_gait_tests ......   Passed    0.02 sec

100% tests passed out of 4

Total Test time (real) =  52.86 sec
```
