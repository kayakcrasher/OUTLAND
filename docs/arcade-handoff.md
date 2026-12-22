# Market Street

Codex topic codex/arcade, based on 4647dbb including La Levita changes.
No edits to existing assets, world placements or the original cast list.

Enable OUTLAND_ARCADE to append three residents through Renderer.cpp. Owen
Zorić and Vera Hughes live in Verda City, Ivan Mercer in Porto Luma. These
use the existing PSX characters 04, Female 05 and 08 with new clothes,
dialogue and town preferences. The game chooses residents in those towns.
They are not bound to any specific premises.

With OUTLAND_DEV_TOOLS enabled, CreatorController.cpp also registers
11 Market Street buildings using game/arcade/Kit.hpp. Select Building
and look for Market Street. CMakeLists.txt gates both hooks and the test.

## Placing pieces

Front faces local -Z. Use an 8 m horizontal pitch. Use a complete row model
for a single placement, or stack a ground floor, upper floors and roof.
Place upper floors at 3.60 m and every 3.20 m above that. Roof base is
3.60 + 3.20 times the number of upper floors. Roof height is 2.96 m.
All three ground floors are enterable. Upper storeys are exterior shells.
Place and tag shops separately if they should provide economy services.
The game map and save data are unchanged.

## Checks

Rebuild with Python, Pillow and tools/arcade_street.py from the project root.
Configure OUTLAND_ARCADE, OUTLAND_DEV_TOOLS and OUTLAND_BUILD_TESTS on.
Build outland_arcade_tests and run ctest -R outland_arcade_tests.

Linux targeted verification used a standalone build of test_arcade.cpp
with MeshCollision.cpp and Verdans.cpp. All 11 registrations and mesh
bounds, six doorways and three assignments in a synthetic population passed.
Compiled the renderer object, syntax checked CreatorController and inspected
raylib model renders. Full game, Android, live town spawning, animations
and Creator placement remain to be checked. No Marnafto changes included.
