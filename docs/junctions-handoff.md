# Junctions

Branch `codex/junctions` starts from `cc6ef8d`. The latest reviewed Claude tip
`a5a6607` is already included. No map, traffic, grade, collision or save changes.

## Scope

- BUG-007. Surface.hpp and Surface.cpp under the engine junctions directories
  clip entering strips against the same 180-sided ring used by the asphalt.
  The outside paint stops at the six openings. World coordinates align the texture.
- BUG-008. Bank.hpp and Bank.cpp sample the two possible terrain grid diagonals
  and connect the facing, end wing and coping along the curve.
- CMakeLists.txt controls the guarded hooks in src/engine/render/HighwayRender.cpp,
  including slab clearance and terminal rail posts. The flag defaults off.
- tests/unit/junctions/test_junctions.cpp loads Verda, checks the four junctions,
  swept lane area at 180 bearings each, barrier clearance and all sixteen banks.

## Reproduce

Configure a desktop build with `-DOUTLAND_JUNCTIONS=ON -DOUTLAND_BUILD_TESTS=ON`.
Build the targets below and run the matching CTest selection.

```sh
cmake --build build/codex -j2 --target outland_junctions_tests outland_grade_tests outland_highway_tests outland_highway_patrol_tests outland_sidewalks_tests outland_vehicle_tests outland_road_conflict_tests outland_vehicle_jump_tests outland_harbour_tests
ctest --test-dir build/codex -R '^outland_(junctions|grade|highway|highway_patrol|sidewalks|vehicle|road_conflict|vehicle_jump|harbour)_tests$' --output-on-failure
```

Linux desktop, targeted checks only. The disabled renderer passed a syntax check.
The sandbox build volume could not execute binaries, so CTest ran copies in
a temporary directory. Two overlapping runs briefly shared a busy executable.
The final run used a separate directory.

## Playtest

At Porto Luma, drive both directions through the roundabout and follow each
slip road past the abutment. Look for paint crossing a lane and gaps between
the bank and rail. Compare at low camera height and while turning.
The desktop comparisons isolate the highway renderer with a simple terrain
grid. The overhead view still shows small patches on the island apron and
bridge seams. Confirm those in a full scene before changing the terrain.
Android depth precision and performance remain unverified.

## Final CTest result

```
100% tests passed out of 9

Total Test time (real) =  45.69 sec
```
