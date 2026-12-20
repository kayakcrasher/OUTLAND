# Streetscape

First pass on 90bc443. Implemented behind OUTLAND_STREETSCAPE, off by default.
No save schema, map, asset manifest, new controls or network packet changes.

## What changed

* Motion.hpp supplies local entry, reaching, climb and stance timing. CharacterRenderer
  and SkeletalGait route these poses through the existing skeleton and hand targets.
  Renderer starts them from ordinary driver entry, nearby swinging building doors,
  successful vaults and water exits. Pizza delivery, collected smuggling cargo and
  the second payroll job's carry stage use two hands. Aiming or firing takes priority.
* WeaponSystem and Renderer provide braced fire after 0.2 seconds crouched, grounded
  and aiming almost motionless near cover. A 1.25 m forward check needs a hit at
  0.76 m and clearance at 1.13 m. Look for BRACED. Recoil is multiplied by 0.68
  and spread by 0.75. CombatBot gives cover extra priority during reloads or under
  fire with three rounds or fewer, and can top up in cover when reserves allow.
* Street.hpp and Street.cpp add original procedural trim, lanterns, parapets and
  planters to existing Main Street and northern walk-up assets. Western storefronts
  use warm colors and green, eastern fronts use blue and teal. WorldCollision
  uses the same local offsets as the five western bench groups for foot collision.
  No new signs. CMakeLists.txt registers the code and unit test.

## Reproduce

Run from the repository root with raylib 6 and C++20.

```sh
cmake -S . -B build/streetscape -G Ninja -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_STREETSCAPE=ON
cmake --build build/streetscape -j3 --target outland_render outland_{streetscape,casebook,stairs,combat,vehicle,stairwells,combat_bot,signage,road_conflict,skeletal_gait}_tests
ctest --test-dir build/streetscape --output-on-failure -R '^outland_(streetscape|casebook|stairs|combat|vehicle|stairwells|combat_bot|signage|road_conflict|skeletal_gait)_tests$'
```

The build command uses Bash brace expansion. Build target outland and run from
the repo with assets for a desktop playtest. In Explore, approach a swinging
door head-on, enter a low car in third person, vault and climb ashore. Aim over
a low barrier, move away and check that BRACED disappears. Walk past the west
shops near x -105, z -10 during pizza delivery.

## Verification and remaining work

Before and after with the feature off, combat and skeletal gait passed.
Also checked syntax of changed shared translation units with the option off.
With it enabled, built the render library and selected tests on Linux.
Final CTest result was 100% tests passed, 0 tests failed out of 10 in 75.65 seconds.
The build directory was on a noexec RAM disk, so a temporary CTest launcher copied
each binary to executable storage. The new test covers entry, climb, door
direction, stance, low cover, actual shot recoil, bot priorities and seating.
Inspected isolated raylib scenes with original shop models and character_02.
Moved benches off the entrance axis and checked the revised carry pose in motion.

No full game, Android performance or device playtest here. Vehicle entry is
a third-person body transition for enclosed vehicles below 2.4 m. The car
door mesh stays fixed and clipping is possible. Door reach is timed, without
exact handle tracking. Vault and shore motion follow existing collision decisions
and do not add climbable surfaces. Bench collision covers walkers, not ballistics.
Check night lighting, other character rigs, seat heights and phone frame times next.

Recent Claude tip 9b2ea09 is already in main. Older tips including bec2b6a
differ in shared files such as Renderer.cpp and CMakeLists.txt. The shallow
checkout lacks some merge bases, so those comparisons used tip diffs.
