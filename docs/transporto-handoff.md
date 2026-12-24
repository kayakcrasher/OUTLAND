# Verda Transporto headquarters

The depot in Verda City's industrial quarter keeps the original road, job contact,
truck spawns and repair menu. The new Verdan Art Deco frontage uses stepped
limestone, fluted piers, green enamel, a brass winged wheel and the Verdan flag.
Follow the twin green lines under the canopy for dispatch. Follow the white
chevrons for service.

## Use in OUTLAND

`OUTLAND_TRANSPORTO` is ON by default (`-DOUTLAND_TRANSPORTO=OFF` brings the old shed back).
The existing map is sufficient. At the yard road near (-560, -84) look toward
+Z. Tomaso Rado is at (-556.5, -71.5). Walk through the office, turn into either
workshop or continue past the seats to the rear exit. The desk and freight board
are scenery. The hiring interaction and background dispatcher simulation still
work through the existing systems.

Drop the trailer in the yard first (HITCH or J while stopped). Drive the tractor
forward into 01 or 02, stop over the inspection grate for the service menu, then
pull straight through. The grates are level. Each entrance is about 8.4 m wide
with 6.3 m headroom. The service trigger centres are local x = +12 (01) and
-12 (02), z from -10.6 to +10.6 m. See [trucking](trucking.md) for the jobs.

## Models

All three GLBs in `assets/transporto/` use metres, Y up and y = 0 at the base.
Each has one mesh, one material and one embedded PNG. Dimensions are X × Y × Z.
Coordinates in the last column are **map placement** X and Z after ground centring.

| File | Dimensions (m) | Triangles | Facing and placement |
| --- | --- | ---: | --- |
| depoto.glb | 38 × 14.36 × 31 | 3,720 | Front -Z at (-560, -56.5), including the flagpole |
| dungado.glb | 68 × 0.17 × 68 | 146 | Rigs face +Z at (-524, -126), hire 01–03 and cattle 04 |
| floto.glb | 68 × 0.17 × 68 | 126 | Rigs face +Z at (-592, -126), company 05–07 |

The raw hall spans z = -20 to +11, so the motor trade origin is (-560, 0, -52).
The two lots retain their original flat 0.15 m collision decks. Lines and
lettering sit slightly higher. The rear stands are painted parking guides.

Original geometry, emblem and texture artwork made for OUTLAND with Codex.
The models follow the project's ownership terms. No separate reuse licence is
granted here. The generator uses OUTLAND's city kit helpers and flag, and
rasterises DejaVu Sans Bold under [the bundled font licence](../assets/fonts/LICENSE-DejaVu.txt).
No external model packs. Run `python3 tools/transporto_build.py --check` with
Pillow to compare against the checked-in models. Omit `--check` to regenerate
only these three files. The game loads the checked-in assets directly.

## After dark

`src/game/transporto/Glow.cpp`, drawn by `game::skyline::TowerGlow`: the office and both bays are lit
and seen through their open doors, with the name, the winged wheel, the bay numbers, the lamps by the
doors and the underside of the canopy. The depot is open all night. Inside, the rooms' own light comes
up over the first 4 m from a door (`lit()`, used for the renderer's ambient light) as the glow fades.
`tests/unit/transporto/test_glow.cpp` checks what shines and where the light starts.

## Integration and checks

- CMakeLists.txt gates the three hooks and the headless test.
- Renderer.cpp consults `include/outland/game/transporto/Depot.hpp` while
  building the world draw cache. The two lot overrides match path and position.
- MeshCollision.cpp redirects the depot mesh while preserving the map's logical
  ID. Signage.cpp leaves the lettering to the building.
- `tests/unit/transporto/test_depot.cpp` loads the published map, checks all
  seven stalls against the actual painted edges, walks from hiring to dispatch,
  both side passages and the rear exit, then drives a semi through each trigger
  and out the back. The test covers trigger detection, not UI operation.

```sh
cmake -S . -B build/transporto -DCMAKE_BUILD_TYPE=Debug -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_TRANSPORTO=ON
cmake --build build/transporto -j2 --target outland outland_transporto_tests
ctest --test-dir build/transporto -R '^outland_transporto_tests$' --output-on-failure
```

Linux Debug checks used CTest with a launcher for the non-executable build
volume. The seven existing tests covered workshop, driveways, parking garage,
model cache, signage, autos and trucking. All seven passed on the baseline and again with the option OFF.
All eight passed with the headquarters enabled. The three GLBs passed geometry,
embedded PNG and regeneration checks and matched the staged runtime copies.
The previews show the models in isolation with OUTLAND's renderer components.

On Android and Windows, approach from the road with traffic active,
talk to Tomaso, unhitch, open service in each bay, drive out and re-hitch.
Check the crown and yard markings at low graphics settings. No device playtest
or frame-rate measurement yet.
