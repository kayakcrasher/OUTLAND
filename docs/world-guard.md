# The world guard

Tests that check the island as the game builds it, not just the saved map. Most towns, bridges, quays,
lamps and pavements are laid on the map when it loads, and the older road audit never saw them.

## Status

Implemented. No option: tests only, nothing in the game.

## What it checks

| Test | Checks |
| --- | --- |
| `outland_installed_road_audit_tests` | The road audit (`outland_road_audit_tests`) on the finished island: a hatchback, a truck and a big rig can move off anywhere on every lane, no road stops just short of another, no stretch of road is cut off, and every bridge laid with its town has its deck under its road. |
| `outland_world_guard_tests` | No building floats, is buried, is run into another, or has a tree through it. |

Each was shown to fail on a planted fault: a house lifted 2 m, one sunk 4 m, two houses overlapping, and
the bridge set 30 m back.

## Files

- `tests/support/InstalledWorld.hpp`: loads the map and runs every pass in `Renderer.cpp`'s order.
- `tests/integration/world/test_world_guard.cpp`
- Shared: `tests/integration/world/test_road_audit.cpp` (the `installed` argument), `CMakeLists.txt`.

**When you add something to the world at load** (`install()` in `Renderer.cpp`), add it to
`InstalledWorld.hpp` too, and its option to `OUTLAND_WORLD_PASSES` in `CMakeLists.txt`.

## What it found first

- Lumkabo: two lamps in the street, the fish market over the end of it, the lighthouse track 1.7 m short.
- Marŝtono: a lamp in the mouth of the cross street.
- The north-west highlands: a trailer home over the edge of the dirt road.

## Limits

- "Nothing solid on a carriageway" is checked on the saved map only. On the finished island the bridges and
  quays are roads themselves; the cars driven down every lane find what is really in the way.
- It cannot tell whether a place looks right. Look at it in the game.
