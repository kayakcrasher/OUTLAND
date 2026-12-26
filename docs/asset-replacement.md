# Asset replacement: OUTLAND's own, optimised models everywhere

**Goal (the maintainer, 2026-12-25):** every asset that isn't OUTLAND's own is replaced with one of ours that is
more optimised. This file is the backlog: what is still third-party, what has been swapped, and what of
our own is heavy enough to rebuild. Take an item on the team board (`tools/team_board.py checkin`) before
starting it, and update this file when it lands.

## How a swap is done (the pattern that works)

The garden houses (`docs/garden-houses-handoff.md`), the trailer homes (`OUTLAND_HOMESTEAD`) and the Levita
coaches (`docs/levita-handoff.md`) set the recipe:

- **Our own model, from our own generator** (`tools/<topic>*.py`, original geometry and texture), recorded in a
  handoff with its authorship.
- **One primitive and one material per model**, with a 512 × 512 texture atlas. A draw call is the phone's main
  cost here, far more than triangles at these sizes. Add a **far model** where it is seen from a distance.
- **Same footprint, origin and facing** as the model it replaces, so the map, lots, collision flags and purposes
  stay as they are. Swap by path at load (`world::homestead::model`, `world::skyline::model`, ...), and give
  collision the same swap (`MeshCollisionLibrary::get`) and the renderer's list (`drawn_model_path()` in
  `Renderer.cpp`), or `OUTLAND_COLLISION_AUDIT=1` will flag it.
- Behind an `OUTLAND_<TOPIC>` switch, tested with it on and off; switched on at the maintainer's word.

## Measured: what the built island draws (2026-12-25, `main` at 1bf35b3)

Counted on the island as the game builds it (the installed world), **after** the load-time swaps, from the
model files: placements, draw calls (one per glTF primitive) and triangles. 10,301 placements of 325 models.

| Origin | Models | Placements | Draw calls | Triangles |
|---|---:|---:|---:|---:|
| OUTLAND's own | 273 | 7,566 | 20,913 | 3,277,156 |
| Urban pack (downloaded, `assets/verda/urban/`) | 35 | 1,762 | 1,924 | 243,900 |
| Shacks (`assets/verda/industrial/shacks/`, source unrecorded) | 8 | 922 | 1,682 | 17,840 |
| Downloaded houses (`assets/verda/residential/houses/`) | 5 | 5 | 5 | 27,700 |
| Survival pack (`assets/verda/survival/`, converted) | 3 | 32 | 32 | 6,956 |
| Bus stop kit (El Bolillo Duro, `assets/verda/transit/`) | 1 | 14 | 14 | 140 |

(Totals are what is placed, not what is on screen at once: the game draws only what is near the camera.)

## Already swapped (on `main`)

| What | Replaced | Switch | Result |
|---|---|---|---|
| Trailer homes, 60 | Trailer Park pack (El Bolillo Duro) `trailer_01..06` | `OUTLAND_HOMESTEAD` | 37–43 draws each → 1 |
| Orienta's garden houses, 72 | `residential/houses/house_*` | `OUTLAND_GARDEN_HOUSES` | 398,880 → 160,570 tris (47,170 far), furnished |
| La Levita's coaches | `city/north/l_car.glb` | `OUTLAND_LEVITA_DECO` | 7 draws → 5 near, 1 far |
| Fences, 1,391 (chain-link, railings, pickets, low wooden) | shacks `Chainlink Fence.glb`, urban metal, picket and low wooden fences | `OUTLAND_FENCES` | 2,313 → 1,391 draws (`docs/fences-handoff.md`) |
| Blocks of flats, 22 | urban pack `Buildings Prebuild/flat_square_*`, `flat_Lshape_brick` | `OUTLAND_FLATS` | ours (`docs/flats.md`), 1 draw each; 3,600–4,400 tris (were ~1,140–1,330), halls to walk through |
| Street lamps, shelters, signs | urban pack `Traffic lights/street_light*`, bus shelters | `OUTLAND_STREET_FURNITURE` | ours (`street-lamp-*`), 1 draw each |
| Towers, workshop, depot, police HQ, Porto Luma's cranes and quay, Stela Turo | earlier city-kit and civic models | `OUTLAND_SKYLINE`, `_WORKSHOP`, `_TRANSPORTO`, `_POLICE_HQ`, `_LUMA_PORT`, `_STELA` | ours, one primitive each |

## Backlog 1: third-party still drawn on the island

In order of what each saves (draw calls first).

| # | What | Placements | Draws now | Notes |
|---:|---|---:|---:|---|
| 1 | ~~**Chain-link fence**~~ | 760 | ~~1,520~~ | **Done** (`OUTLAND_FENCES`, `docs/fences-handoff.md`): 760 draws now. |
| 2 | ~~**Urban pack fences**~~ (metal top-bar, white picket, low wooden) | 631 | ~~793~~ | **Done** (`OUTLAND_FENCES`): 631 draws now. |
| 3 | **Bins** (`Litter/TrashCan/trash_can_alt1.glb`) | 200 | 200 | 484 triangles each: 96,800 in all, for a bin. A 60-triangle one would do. |
| 4 | **Modular wall pieces** (urban `Building Parts/`: brick, stucco, fancy brick; walls, windows, corners, door frames) | about 640 | about 640 | The modular buildings (BR town, Espera's edges). Our own wall set, or whole buildings in one model. |
| 5 | **Traffic lights** (`Traffic lights/traffic_light.glb`) | 50 | 50 | 516 triangles each. |
| 6 | **Bollards, bus-stop benches, rusted pipes** | 118 | 118 | Small props. |
| 7 | **Shacks pack props**: barrels, pallets, stairs, shacks, lean-tos, barricades | 162 | 162 | Also: no source recorded for this folder; check its licence. |
| 8 | **Downloaded houses left**: `house_blue/cream/sage/white/suda` (the gang houses, Domo ĉe la Maro) | 5 | 5 | 5,540 triangles each; the garden-house models could take them. |
| 9 | **Survival props**: bonfire, branch, tent | 32 | 32 | |
| 10 | **Bus stop pad** (`transit/concrete.glb`) | 14 | 14 | |

**Not on the map, but drawn in play:**

- **Character pack** (`assets/verda/characters/`, 84 models): every resident, gang member, police officer and the
  player. The biggest single replacement job; see `docs/production-character-handoff.md`.
- **PSX Retro Interior Pack** (Dissonant Void, `assets/verda/interiors/`, 43 models): furniture inside buildings.
- **Urban pack and Downtown pack in the Creator catalogue** (483 + 45): placeable in the Creator, not on the island
  map. The Downtown pack's textures are missing (it draws white).

## Backlog 2: our own, but heavy

Ours already, but built before the one-primitive recipe. Same treatment saves the most draw calls of all.

| What | Placements | Draws each | Draws now |
|---|---:|---:|---:|
| Pavement strips (`city/ground/sidewalk_strip_8/4.glb`), and `short.glb`, `one.glb` | 2,623 | 2 | 5,246 |
| Boulders (`city/nature/boulder_a/b.glb`) | 340 | 3 | 1,020 |
| Lumkabo's and Marŝtono's houses (`city/verdan/insula_domo_*`) | 72 | 17 | 1,224 |
| Main Street rows (`city/main_street/*`, 13 models, all five towns) | 199 | 11–12 | 2,336 |
| North Quarter three-flats and walk-ups (`city/north/three_flat_*`, `walkup_*`) | 79 | 15–18 | 1,373 |
| La Levita's deck (`city/north/l_deck*.glb`) | 184 | 4 | 736 |
| Bungalows (`city/north/bungalow_*`) | 25 | 13 | 325 |
| Cliff faces (`city/nature/cliff_face_*`) | 79+ | 3 | 237+ |
| Kit floor and roof slabs (`kit/*_slab_3x3.glb`) | 1,140 | 1 | 1,140 |

## Re-measuring

The counts above came from a scratch inventory over `tests/support/InstalledWorld.hpp`, resolving the same
load-time swaps as `drawn_model_path()`. Re-run it (or turn it into a test) when items land, and update the
tables.
