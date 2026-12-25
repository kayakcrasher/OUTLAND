# Fences: handoff

OUTLAND's own fences in place of the downloaded ones, the first two items of the asset-replacement backlog
(`docs/asset-replacement.md`).

## Status

Implemented, behind `OUTLAND_FENCES` (ON). Checked in the running game on Linux (`bug-reports/pics/fences-in-game.png`: Verda City's west suburb's
pickets, a chain-link run near Roka). `OUTLAND_COLLISION_AUDIT=1`: 892 models, 0 mismatched. Old and new side by side: `bug-reports/pics/fences-compare.png`. Not yet seen on a phone.

## What is replaced

| Ours (`assets/fences/`) | Replaces | On the island | Triangles (was) | Draws (was) |
|---|---|---:|---:|---:|
| `chainlink.glb` | `industrial/shacks/Chainlink Fence.glb` (source unrecorded) | 760 | 26 (16) | 1 (2) |
| `railing.glb` | urban `Fences/metal_fence/metalfence_one_side_topbar.glb` | 162 | 296 (34) | 1 (2) |
| `picket_left.glb`, `picket_right.glb` | urban `white_picket_fence_closed_left/right.glb` | 258 | 222 (156) | 1 (1) |
| `wooden_closed.glb`, `wooden_open.glb`, `wooden_broken.glb` | urban `Fences/low_wooden_fence/wooden_fence_*.glb` | 211 | 56 / 46 / 46 (144 / 108 / 108) | 1 (1) |

**All 1,391 fences on the island: 2,313 draw calls → 1,391 (−40%); 84,700 triangles → 135,804.** The triangles go up
because the railing's bars and the pickets' points are real geometry where the downloaded ones were thin flat
cut-outs; on a phone the draw calls are the limit, and only the fences near the camera are drawn. If the
triangles show up in a profile, the railing's 18 bars are the place to cut.

## How

- **`tools/verda_fences.py`** builds all seven: original geometry and painting (Verdan palette: galvanised grey,
  Verdan green iron with gold finials, white paint, weathered wood), one primitive each on one shared 256 × 256
  RGBA atlas, nearest filtering. Uses `generate_city_kit.Builder`'s GLB writer. `--check` fails on a stale model.
  - Each is built at **exactly the size of the model it replaces** (measured through `MeshCollisionLibrary`, i.e.
    with the files' node transforms), centred, bottom at 0, long side along x: the model cache centres every model
    on its footprint, so a fence of the same size stands exactly where the old one did.
  - The chain-link panel has one post, at its -x end, as the original has: in a run its mesh reaches the next
    panel's post. Runs step down slopes panel by panel, so a post at both ends (or a top rail) showed every
    step as a doubled post (the maintainer's playtest, 2026-12-25).
  - The chain-link mesh is see-through: clear pixels between the wires, blended like the original's (no shader
    discards them, so, as before, a clear pixel can hide something drawn after it behind the fence).
  - The variants keep their shape: the open piece has its one post where the original's was, the broken one's
    planks rest on the ground at the far end and fan up to the post (you can step over the low end).
- **`include/outland/world/fences/Fences.hpp`**: the seven path swaps (`fences::swaps()`, `fences::model()`).
- **Hooks** (guarded by `OUTLAND_FENCES`): `drawn_model_path()` in `src/engine/render/Renderer.cpp` (what is drawn;
  the collision audit uses it too) and `MeshCollisionLibrary::get` in `src/world/physics/MeshCollision.cpp` (what
  collides). The map, footprints, collision flags and the kit are untouched.

## Test

`outland_fences_tests`: for each pair, against the downloaded model as the game loads it: the same size within
1 cm on every axis; one primitive; at most 400 triangles; collision uses ours; the same outline along the length
(the highest solid point over six stretches within 35 cm), so a gap stays a gap and a post where a post was; and
the broken fence's fallen end stays low enough to step over.

## Not done

- Not seen on a phone.
- The shacks pack's other props, the urban pack's bins, walls, traffic lights, bollards and benches are the next
  items in `docs/asset-replacement.md`.
