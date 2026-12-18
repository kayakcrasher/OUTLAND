# Engine performance: benchmark and CPU overhaul

Measured on a cloud Linux container with Mesa llvmpipe (software OpenGL, 4 cores). Nothing here was
run on a laptop or phone GPU. The numbers show the **CPU side** of the frame; a real GPU changes the
`world`, `terrain` and `hud+present` stages completely. See *Limits* below.

## The benchmark: `OUTLAND_BENCH`

Every build (release and DEV) can measure itself the same way each time:

```bash
tools/bench.sh build/rel explore 3     # build dir, explore|royale, runs
```

Or directly:

```bash
OUTLAND_BENCH=explore OUTLAND_BENCH_SECONDS=30 OUTLAND_BENCH_WARMUP=8 ./outland
```

- The home screen is skipped and the mode starts at once (Explore: save slot 1; Royale: the drop).
- The frame cap is lifted (`OUTLAND_BENCH_UNCAPPED=0` keeps it) so the frame's real cost shows.
- After the warm-up (streaming, first model loads), the camera turns one full circle over the
  measured time, and every frame is recorded.
- The report (mean, p50, p95, p99, max per stage, average FPS and 1% low) goes to stdout and to
  `outland_bench.txt` in the save folder (`OUTLAND_SAVE_DIR`, else `~/.local/share/outland`), then
  the game quits.
- `tools/bench.sh` gives each run an empty save folder, so the same island state is measured every
  time. A previous run's save changes what loads (the campaign's opening, the ship's timetable).
  Without `DISPLAY` it starts Xvfb if installed, which is software rendering: CPU numbers only.

Stages: `sim` (everything before drawing), `terrain` (scene setup, sky, terrain chunks), `grass`,
`world` (static world, models, vehicles, people at the wheel, signs, bots and NPC submission),
`bodies` (character skinning and drawing), `hud+present` (HUD, menus, present pass). These are
wall-clock CPU times. With a real GPU driver, a stall can be charged to whichever GL call happens
to block, so compare totals and FPS, not one stage in isolation.

Implementation: `include/outland/engine/render/FrameBench.hpp` (unit-tested in
`tests/integration/world/test_trace_index.cpp`), wired in `Renderer::run`.

## What changed

### Combat traces: a segment index (`CombatWorld`)

`CombatWorld::trace_segment` is every line of sight and every bullet: NPC and police sight checks,
witnesses, bots, the crosshair (every frame), the muzzle, and shop and pickup reachability. It
tested every building and every asset on the island, over 20,000 on the shipped map, for each
line.

Now a uniform 16 m grid lists each building and static asset in every cell its broad-phase square
overlaps. That is the same `position ± (|size.x| + |size.z| + 2)` square the per-object test already
used to skip things. A trace visits only the cells its line crosses (a padded, conservative cover),
gathers what is listed there and tests those objects in the island's original order. Anything the
index skips could not have passed the old broad phase, and the order is the same, so **every hit
(kind, fraction, point, normal) is exactly the full scan's**. `outland_trace_index_tests` checks
this bit-for-bit on 4,900 lines of the real map: short sight lines, 500 m shots, vertical lines,
lines along cell edges, lines off the map, zero-length lines, an asset moved in place and a building
added.

Assets without a footprint (size ≤ 0) and vehicles (they move) are tested on every trace, as before.

Keeping it current:
- The region's vectors growing, shrinking or reallocating rebuilds it at once.
- `WorldCollision::invalidate_index()` (Creator edits) bumps `static_geometry_generation()`
  (`include/outland/world/physics/StaticGeometry.hpp`), and the index rebuilds.
- `CombatWorld::update()` runs once per gameplay frame. Each frame it compares one-eighth of the
  indexed footprints with the live objects, so anything moved in place without an invalidation is
  picked up within eight frames.

### Drawn assets: a compact list (`Renderer.cpp`, `DrawableAssets`)

`draw_model_backed_world_assets` walked all ~20,000 `WorldAsset`s every frame. Each asset is a
large struct with strings, and the loop compared three model paths with `ends_with` before the
distance test. The drawable static assets now sit in a compact array (position, size, wall flag,
pointer) in the region's order. The same distance, range and frustum tests run on it, so the same
models are drawn in the same order. It rebuilds and self-checks the same way as the trace index.

### Vehicle id lookups

`VehicleSystem`'s id maps and sets (`assets_`, `autopilot_`, `held_`, `kinematic_`) use a
transparent hash, so `asset(region, id)`, `autopiloted(id)` and the others look up a
`string_view` without allocating a `std::string` on every call.

### Crash on quit (all desktop builds)

The log callback stamped each line with raylib's `GetTime()`. After `CloseWindow`, GLFW reports
that call as an error through `TraceLog`, which went back into the callback, and the recursion
overflowed the stack. Every desktop quit ended in a segfault after the saves. The log now has its
own clock (`src/platform/Log.cpp`).

## Results (A/B, same container, interleaved runs, fresh saves)

Baseline: `c38e25b` plus only the benchmark harness and the quit fix.

| Mode | Build | avg FPS | 1% low | sim mean | sim p99 |
|---|---|---|---|---|---|
| Explore | before | 30.3 / 30.3 | 22.0 / 21.6 | 5.24 / 5.22 ms | 11.4 / 11.0 ms |
| Explore | after | 34.1 / 33.1 | 26.0 / 22.5 | 2.74 / 2.90 ms | 6.7 / 9.2 ms |
| Royale | before | 22.2 / 27.5 | 12.9 / 13.8 | 3.30 / 2.89 ms | 9.6 / 6.4 ms |
| Royale | after | 27.4 / 27.0 | 14.6 / 13.5 | 2.00 / 1.90 ms | 5.2 / 7.3 ms |

Per-frame simulation CPU is down about 45% in Explore and about 35% in Royale. Average FPS rises
about 10% under software rendering, where the rasteriser takes most of the frame. On a laptop with
a real GPU, the CPU share of the frame is larger, so the gain should be larger too, but that is
unmeasured. Software-GL FPS moves ±10% between runs on this host. Royale's measured window is the
helicopter drop, so its numbers are less steady.

Raw trace cost (`outland_trace_index_tests`, 4,902 mixed lines): 2,156 ms full scan → 474 ms
indexed. What remains per line is mostly terrain sampling along it (next section).

Other observations from the profiles:
- About 200 draw calls per frame in Explore, with low-poly models. Draw-call count is not the
  bottleneck.
- Under llvmpipe the time is in rasterising (fill). On a real GPU that is the dynamic-resolution
  system's job (`RenderScale`).

## Limits and next candidates (measured, not done)

- **Terrain sampling in traces.** After the index, a trace's cost is the ground march: one
  `TerrainHeight::sample` (about 1 µs) every 0.5 m. The crosshair's 500 m aim trace runs every
  frame, which is up to 1,000 samples (about 1 ms) when looking at the horizon. An exact speed-up
  needs a provable upper bound on terrain height per cell. Procedural terrain plus builder edits
  makes that non-trivial, so it was not done.
- **CPU skinning.** Characters are skinned on the CPU (`UpdateModelAnimationVertexBuffers`) and
  re-uploaded every frame. GPU skinning would cut `bodies` (about 3 ms in Royale) but changes the
  character pipeline and shaders.
- **Royale drop view.** High in the drop, `region` (static world) and far terrain dominate. That is
  GPU work and needs measuring on a real GPU before changing anything.
- No laptop, desktop GPU or phone was used. Please run `tools/bench.sh` (with a real `DISPLAY`) on
  the target machine, before and after, and compare the reports.
