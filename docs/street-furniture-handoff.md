# Verdan street furniture

The models are in `assets/street-furniture/`. **In the game** (below) covers how they replace the old ones; the rest describes the models.

## Local coordinates

Metres, right-handed, +Y up. The origin is the horizontal centre of the full bounds at ground level (minimum Y = 0). Dimensions below are **X × Y × Z**. Turn about Y to face the road. Each file contains one mesh, one material and an embedded PNG.

| GLB | Size in metres | Triangles | Front and orientation | Source and licence key |
| --- | --- | ---: | --- | --- |
| street-lamp-town.glb | 2.060 × 6.608 × 0.706 | 232 | +X arm, lens faces down, badges ±Z | A |
| street-lamp-port.glb | 2.060 × 6.608 × 0.706 | 268 | +X arm, lens faces down, badges ±Z | A |
| bus-shelter-town.glb | 2.3085 × 3.200 × 4.261 | 732 | +X open front, bench runs along Z | A, B |
| bus-shelter-port.glb | 2.3085 × 3.200 × 4.261 | 732 | +X open front, bench runs along Z | A, B |
| bus-stop-sign-town.glb | 0.420 × 3.000 × 0.720 | 136 | +X front, second readable face at −X | A, B |
| bus-stop-sign-port.glb | 0.420 × 3.000 × 0.720 | 136 | +X front, second readable face at −X | A, B |

**Both lamps** have the pole axis at X = −0.677, Z = 0. The bulb centre is **(+0.705, 6.1975, 0)** in local XYZ, inside the cream diffuser. The lens underside is at Y = 6.141. A separate light can sit just below it at (+0.705, 6.10, 0), clear of the port model’s guard. Transform these points with the model’s yaw and translation. No light source is embedded.

## Source and licence

- **A — Original OUTLAND artwork.** The meshes, enamel finishes, badge, bus pictogram and travel posters were authored procedurally for OUTLAND with Codex assistance using the project's `tools/generate_city_kit.py` mesh writer and Pillow. The town and port variants adapt the original Streetside lamp and shelter designs. The signs and Porto Luma lighthouse poster are new. No downloaded meshes or texture packs were used. These are project assets for OUTLAND. No separate public reuse licence is granted here.
- **B — Rasterised lettering.** DejaVu Sans Bold from [the bundled font](../assets/fonts/DejaVuSans-Bold.ttf), under the [Bitstream Vera licence and DejaVu terms](../assets/fonts/LICENSE-DejaVu.txt). Only the rendered lettering is embedded. The Esperanto labels are HALTEJO and HORARO. VERDA, ALTVERDO and PORTO LUMA are place names. The timetable is decorative.

## Verification

Inspected GLB bounds, triangle indices, normals and embedded PNGs. Loaded and rendered all six through the desktop ModelCache and WorldShading in an isolated preview. The game map and Android build were not used.

## In the game

Implemented, on by default (`OUTLAND_STREET_FURNITURE`; OFF gives the old models back).

`street_furniture::install` (`src/world/street_furniture/Furniture.cpp`) swaps the models when the map loads, after every other pass, because those find lamps and stops by their old file names. `maps/verda_world.map` is not changed, and every asset keeps its id.

| Old model | New | Placed |
| --- | --- | --- |
| `street_light`, `street_light_clean` (906 in the map, 12 more on the Suda Haveno avenue) | street lamp | same spot, same heading |
| `transit/lamppost`, `lamppost_01` (11 telegraph poles that shone as lamps) | street lamp | post on the same spot, arm to the road |
| `transit/bus_stop`, `bus_stop_alt` (7, Linio 1's stops) | bus shelter | open to the road, back wall where the old one's was |
| `busstop_clean_bench` (14 wooden shelters) | bus shelter | turned a quarter to face the road (they stood end-on) |
| `transit/bus_stop_sign*` (7) | stop sign | same spot, same heading |

- **Room for the shelters:** the new ones are bigger. Each slides along its pavement, no further than it must, until no lamp, tree, sign or other shelter is in it. Four move more than half a metre: Linio 1's in Espera (2.5 m), Porto Luma (2.8 m) and Roka (0.7 m), and Roka's wooden one (1 m).
- **Town or port set:** port within 450 m of Porto Luma and Suda Haveno, where that is the nearest settlement; town everywhere else.
- **Bus line:** `street_furniture::line_stop` tells Linio 1's stops from the wooden shelters, which now share a model, by id. A shelter whose id starts `creator_urban_bus_stops_` is not a stop.
- **What the player builds** (bus stop, street lamp) uses the town or port set too and faces the street. The old bus stop was put down with its back to it.
- **Left alone:** the benches and two-seat units of the bus stop pack, and the ferry's `waiting_shelter`.

Shared files changed: `CMakeLists.txt` (option, source, test), `Renderer.cpp` (one call after the map loads), `BusLine.cpp`, `Signage.cpp` and `PlayerBuilds.cpp` (ask `street_furniture` what a stop is), `DayNight.cpp` (the new lamp's light), `WorldCollision.cpp` (cars hit its post, not its arm).

Test: `ctest --test-dir build/dev -R street_furniture --output-on-failure`.

**Port textures repainted (Claude, with the maintainer's OK):** the port set's blue had gone on half a swatch off (x 16-48 of the image instead of 32-64), leaving the shelter's roof half green and its navy half violet. The same colour shift is now on the whole green swatch. Shapes and every other pixel are as Codex made them; a script that exports the port set again needs the same correction.

### Known limitations

- The builder's catalogue still offers the old models. Those placed in dev mode change when the map is next loaded. Loading a map again from the builder's menu shows the old models until a restart.
