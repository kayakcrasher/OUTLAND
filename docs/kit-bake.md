# Kit bake: modular buildings drawn as merged meshes

Option `OUTLAND_KIT_BAKE` (ON). Claude, `claude/funny-allen-n353ah`, 2026-12-24.
Follows the optimisation audit (`docs/optimisation-audit-2026-12.md`).

## Status: implemented

The Building Parts walls (`assets/verda/urban/Building Parts/`) and the kit's floor and roof slabs
(`assets/verda/kit/`) were placed and drawn one by one: 1,864 pieces in the map, one `DrawModelEx` each,
696 of them in Roka. They use three textures between them (the walls share one atlas). They're now
merged when the world loads into one mesh per 64 m square and material: **1,864 pieces become 210 meshes**
(17 models, 0 failed).

Nothing changes in the map, the Creator, collision or the models:
- The same models, readied the same way (window knock-outs, back faces on the Building Parts, the lit
  shader), are read once, and each piece's triangles are placed where `DrawModelEx` would have drawn them,
  relative to the square's middle (no seams from rounding far out on the island).
- Collision still uses each piece (`WorldCollision`, unchanged).
- Pieces the Creator adds, removes or moves are picked up: the bake is rebuilt when the kit pieces'
  positions change (checked with the draw cache, every few seconds).
- A kit model that fails to load is drawn one by one as before.

## Measured (Roka, Linux dev build, software rendering)

Same spot and view, `OUTLAND_PERF=1`, bake on and off (`OUTLAND_DEV_KIT_BAKE=0`):

| | models drawn | meshes | asset drawing |
|---|---|---|---|
| Before | 712 | ~1,192 | 38-40 ms |
| Baked | 269 | 777 | 30.5 ms |

Side effect: from the same viewpoint, Roka's gantry-crane yard wasn't drawn before. The world model cache
holds 64 models and Roka needs more, so it was pushed out. The bake keeps its 17 models out of that cache,
and the yard is drawn again. (Roka was over the cache's limit before; other crowded places may still be.)

## Files

- `include/outland/engine/render/KitBake.hpp`, `src/engine/render/KitBake.cpp`: the bake.
  - `append()` is the CPU half, tested without a window.
  - `KitBake` owns its source models: a `ModelCache` of its own, so their textures stay loaded.
- `tests/unit/kit_bake/test_kit_bake.cpp` (`outland_kit_bake_tests`): placement matches `DrawModelEx`,
  normals turn with the piece, knocked-out windows are left out, indexed and plain meshes.
- Shared, changed:
  - `CMakeLists.txt`: the option block.
  - `src/engine/render/Renderer.cpp`, `draw_model_backed_world_assets`:
    - rebuild the bake with the draw cache;
    - leave covered pieces out of the per-piece cells;
    - draw the bake.

  All of it is behind `#ifdef OUTLAND_KIT_BAKE`.

## Dev switch

`OUTLAND_DEV_KIT_BAKE=0` (dev builds) draws the pieces one by one, to compare.

## Limits and next steps

- Culling is per batch (a 64 m square), not per piece: a little more is sent to the GPU when only part of a
  square is in view, in exchange for far fewer draw calls.
- Same reach as before (320 m, more in the drop). Small kit pieces had no shorter fade before either:
  walls are `AssetType::Wall`.
- Other repeated models (lamps, bins, fences) could be merged the same way. They aren't yet: lamps are
  swapped at load, and props fade at their own distance.
- The 64-model world cache is too small for Roka. Worth raising, or measuring per town.
