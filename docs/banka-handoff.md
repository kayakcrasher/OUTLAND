# Banko de Verda and the central offices

Implemented on `codex/banka` against main with Stela Turo and the Skyline tower enabled. `OUTLAND_BANKA` is ON by default since it was merged (2026-12-23). Keep the existing city map and identifiers. The feature replaces the appearances at their existing sites. No second bank is needed.

## Play in solo Explore

The dark tower opposite Stela Turo is at (31, 0.15, −28) facing west. Walk between the columns. The public entrance is 5.2 m wide. The lift bank at the rear has three doors on each level. Approach the destination you want and press E or USE. The doors close on screen for a short transfer. The player arrives facing the room. The building has four accessible levels and no simulated moving cabin.

| Door sign | Destination | Local floor height | Point of interest |
| --- | --- | ---: | --- |
| TREZOREJO | Underground vault | −4.8 m | KASETO 17 on the far wall |
| HALO | Banking hall | 0.2 m | KASO on the left when entering |
| DIREKCIO | Directors' office | 66.2 m | Red file on the desk |
| TEGMENTO | Roof | 71.2 m | Red beacon opposite the lifts |

At the counter, visitors get directions. On-duty police can trace duplicate payroll records from the red file to case 17, then bring the ledger back to the counter for 150 kr. Gang members can pick up bearer bonds in the vault, exchange them at the desk and deliver the notes to the roof beacon for 180 kr. These are short, independent interaction jobs. They do not change the main campaign. One payout per bank session, capped by the wallet limit. Starting a new Explore life resets the job. Earned cash uses the existing wallet. Job progress is not saved. Staff are fixed low-poly figures. The security guard and courier have no separate AI.

## Asset contract

All seven original GLBs use metres, Y up, local −Z front, one mesh primitive and a 512 × 512 embedded PNG apiece. The four offices embed the same atlas. GPU texture deduplication depends on the loader. Raw files total 530,156 bytes in addition to the original assets. The pack trades more triangles for fewer material submissions and useful interiors. The old bank used 108 triangles and five primitives, and the old offices used 90 and five each. No device frame-rate gain has been measured.

| File in assets/banka | Triangles | Use |
| --- | ---: | --- |
| banko.glb | 3,444 | Full geometry through 48 m, permanent collision |
| street.glb | 1,370 | Street model above 48 m through 155 m |
| silhouette.glb | 242 | Skyline above 155 m |
| oficejo_briko.glb | 380 | Office kit IDs 1 and 5, brick piers |
| oficejo_bluo.glb | 236 | IDs 2 and 6, blue ribbon glazing |
| oficejo_arko.glb | 392 | IDs 3 and 7, stone arches |
| oficejo_kupro.glb | 236 | IDs 4 and 8, copper chevrons |

All bank versions have the same 24 × 24 m lot and rise 77.5 m above the street. The full model extends to −5 m below its street anchor. OUTLAND centres loaded models on their lowest point. The renderer and collision code therefore offset that model down 5 m. Distance is horizontal from the camera. Switching detail can be visible. The detailed mesh is kept for physics. Room fixtures are omitted from distant views.

The offices keep the kit roof and envelope of 30.5 × 22.5 m, with rooftop plant reaching 36.5 m. Their cornices are decorative. They retain the original sealed building collision, office names and NPC schedules. Office kit 9 outside the city and user-placed copies are untouched.

## After dark

The bank's and the offices' windows light up as the Skyline tower's do: `game::skyline::TowerGlow` draws one small mesh to a building over the darkened scene, and fewer windows are lit as the night goes on (`offices_lit`). What shines is found in the models by their texture sheet (`src/game/banka/Glow.cpp`): the windows, the street front and doors, and on the bank its name and stars. If `tools/banka_build.py` moves something in the atlas, move it there too. The bank's mesh comes from `street.glb` and serves at every distance. `Bank::light_sign` (the portico's gold line and star) is drawn in the same pass.

Indoors, `Bank::lit` says how much of the rooms' own light there is at the camera: full in the vault and the directors' office, softer in the hall, none at the open doorway. The renderer then darkens the whole picture less, so the street seen through the doorway is brighter from inside too.

`banka::clear_front` takes two of the map's trees (`creator_kit_tree_99` and `_182`) from before the portico at load, because they hid the name. `in_vault` tells `CombatWorld::trace_segment` where the ground is dug out, so the camera and shots work in the vault.

## Source, rights and integration

The new models and textures are generated for OUTLAND by `tools/banka_build.py` using the project's city kit GLB writer. They follow OUTLAND's project terms. Lettering uses the bundled DejaVu Sans Bold under `assets/fonts/LICENSE-DejaVu.txt`. No external models. The generator writes only under `assets/banka` and needs Pillow. Run it without `--check` to regenerate.

The implementation lives in `include/outland/game/banka/Bank.hpp` and `src/game/banka/Bank.cpp`. Shared changes cover CMake for the flag and test, Renderer.cpp for visuals and interaction, Signage.cpp to avoid a second storefront board, MeshCollision.cpp to load the bank at its street anchor, WorldCollision.cpp for the underground floor and walls, CombatWorld.cpp for sight lines in the vault, and skyline/Glow.cpp for the night windows. No map, save format, wiki or platform files changed. The models ZIP is for art review. The Git bundle contains the gameplay and collision code too.

## Build and test

```sh
python3 tools/banka_build.py --check
python3 tools/convert_glb_jpeg_to_png.py --check assets/banka/*.glb
cmake -S . -B build/codex -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BANKA=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/codex -j2 --target outland outland_banka_tests outland_stela_tests outland_sky_tower_tests outland_environment_tests outland_economy_tests outland_model_cache_tests
ctest --test-dir build/codex -R '^outland_(banka|stela|sky_tower|environment|economy|model_cache)_tests$' --output-on-failure
./build/codex/outland
```

The focused test in `tests/unit/banka/test_bank.cpp` uses the shipped map to check office assignment, navigation, collision, every directed lift trip, both payouts and cancellation. Before enabling in a release, play both roles on Android, check the vault camera and the night lights, and profile draw time looking toward the bank from the west. The distance thresholds are candidates for tuning.
