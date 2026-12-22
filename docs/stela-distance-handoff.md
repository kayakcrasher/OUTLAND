# Stela Turo · Verda City

Implemented on `codex/stela-distance`; in the game since 2026-12-22, at the maintainer's word: `OUTLAND_STELA` (the tower, skyline model and Explore elevator) is ON by default. Keep the original map ID and model key so the penthouse, economy, loot and signs can still find the building. Do not place a second tower.

## Design and models

Both models are Y up in metres, ground-centred, front facing local −Z. The envelope is 30.6 m wide, 29.2 m deep and 86.2 m tall. The existing map rotates the building 270 degrees at (−31, 0.15, −28). The crown and the lift share a five-pointed green star with gold rays. Patinated copper, limestone, gold fluting and enamel chevrons frame the stepped roofline.

| Model | Triangles | Raylib meshes | Use |
| --- | ---: | ---: | --- |
| Original city kit | 63,472 | 23 | Unchanged fallback when disabled |
| assets/stela-distance/stela_turo.glb | 52,490 | 7 | Full detail, two stairs, open windows, penthouse and collision |
| assets/stela-distance/stela_far.glb | 1,202 | 1 | Distant shell with painted windows, one 256 × 256 atlas |

The shell can draw beyond 180 m horizontally from the camera in solo Explore at 48° FOV or wider while the player is not aiming. Range and frustum culling still apply. The model swap can be visible. The distant windows are opaque, so occupants may disappear at range. Aiming restores detail. Collision always uses the detailed version. Both GLBs together add 3,725,692 uncompressed bytes to asset staging, including builds with the switch off. The triangle reduction is a per-tower figure. Frame time on devices is unmeasured.

## Elevator

In solo Explore, walk to the central LIFTO doors and press E or USE. Tap or click a floor, or highlight with arrows or the D-pad and confirm with Enter or A. The current floor, FERMI, Escape or controller Back cancels selection. The doors close on screen, the counter runs, and one transfer places the player facing away from the doors. This is a timed transition. There is no moving 3D cabin. The staircase to the roof remains the way up past 17.

The call points are local (0.15, 0.25 + 3.6 × i, −4.55) for i from 0 to 16. At the doors the game consumes USE and suppresses the purchase prompt. Step away to buy the suite or approach the bed to sleep. No new save fields. The lobby and the suite remain accessible by stairs.

## Implementation

- `tools/stela-distance_build.py` imports the in-house city kit builder for the detailed mesh, then adds original trim, doors and embedded textures. It writes only the two GLBs here. No downloaded models. Same rights as the OUTLAND project. Numerals and lettering use the project's DejaVu Sans Bold, see `assets/fonts/LICENSE-DejaVu.txt`.
- `include/outland/game/stela/Lift.hpp` and `src/game/stela/Lift.cpp` contain the landings, trip state, controls and panel. `tests/unit/stela/test_lift.cpp` exercises map placement, collision, trip events, cancellation and distance selection.
- Shared changes are the CMake option and test, Renderer.cpp for model selection, input, player transfer and HUD, and MeshCollision.cpp for the detailed model lookup. The original assets, maps, wiki and property identifiers are unchanged.

## Build and verify

From the repository root with the usual desktop dependencies and Pillow for regeneration, run

```sh
python3 tools/stela-distance_build.py --check
python3 tools/convert_glb_jpeg_to_png.py --check assets/stela-distance/*.glb
cmake -S . -B build/codex -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_STELA=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/codex -j2 --target outland outland_stela_tests outland_environment_tests outland_economy_tests outland_model_cache_tests outland_stairwells_tests outland_sky_tower_tests
ctest --test-dir build/codex --output-on-failure -R '^outland_(stela|environment|economy|model_cache|stairwells|sky_tower)_tests$'
./build/codex/outland
```

For intentional model edits, omit `--check` from the first command to regenerate. The separate model ZIP needs the source bundle for gameplay integration.

Desktop verification used raylib 6, a debug game build and the six focused suites above. All six passed, including 17 landing clearances and all 272 distinct ordered trips in the state machine. The five existing suites also passed before the change and with the option switched back off. The desktop preview harness loaded the GLBs through ModelCache, and simulated arrow keys and Enter selected 17 and triggered one arrival. Runtime staging included both GLBs. No complete game playthrough, Android hardware test or full repository test sweep.

Still to be checked on a device: the transition at 180 m in both directions, tap 01 and 17 on a phone, check the wallet at the doors, buy away from the doors, sleep, and exit both stair cores. The best distance threshold for low-end phones remains open.
