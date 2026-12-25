# La Levita • Verdan rolling stock

Implemented for the moving trains in Explore and the other modes that draw the line. The switch `OUTLAND_LEVITA_DECO` is ON by default, at the maintainer's word (2026-12-25). The Creator catalogue, static train pieces, track layout and stations are unchanged.

## Design

The passenger operator is **La Nacia Transportservo**. The winged green star, green enamel, gold speed lines, ivory fascia and red waist stripe are artwork for this pack. The red stripe recalls the previous train. The design takes its cues from [Verdan style](verdan-style.md) and [La Levita](../wiki/La-Levita.md). The name board reads LA LEVITA, since the trains circulate on a loop. No new route, terminal, history or fare was added.

## Files and coordinates

Each GLB in `assets/levita/` has one primitive, one material and a self-contained 512 × 512 PNG. Metres, Y up, origin on the rail heads, cab toward +Z. The unassembled coach has open doorways.

| File | X × Y × Z in metres | Triangles | Purpose |
| --- | --- | ---: | --- |
| coach.glb | 2.82 × 3.8 × 14.7 | 1,272 | Near body, windows, saloon and wheelsets |
| doors.glb | 0 × 2.24 × 8.24 | 8 | Two matching leaves, one per doorway. Both faces draw. Four placements per car |
| distant.glb | 2.8 × 3.8 × 14.7 | 168 | One-piece exterior with painted windows at 110 m and beyond |

For the doors, local X = ±1.42 and Y = 1. The two leaves within each mesh are centred on Z = ±3.75. Draw two instances on each side at Z = ±0.37 closed or ±1.11 open. Rotate the negative X side by 180° about Y. The visual plates reach across the roughly 0.7 m platform gap as doors open. They do not change the boarding trigger. The player still uses the existing interaction from a platform while a train is standing. There is no free walking or new door collision on the moving train.

## Integration

- `CMakeLists.txt` adds the option and a CPU test. The guarded hook in `src/engine/render/Renderer.cpp` uses the existing model cache and clock.
- `include/outland/game/levita/Coach.hpp` handles cab orientation, platform selection and door travel. `Draw.hpp` draws the body, panels and boarding plates. The cabs point away from one another. Coach 0 is turned 180° relative to the track tangent. Both cars still use the game's independent positions through curves.
- Only the platform side opens. Travel takes 0.85 seconds at each end of the existing 14-second dwell. The game still runs four pairs, with the original 3 kr fare and all nine stops.
- The prior asset had 74 triangles spread across seven primitives. A complete new near car uses 1,304 model triangles across five draws, plus the two small procedural plates while open. The distant coach uses one draw. This trades more geometry for more detail and fewer model draws. Phone frame rate has not been measured.

## Build and checks

Run at the repository root in the OUTLAND desktop development environment.

```sh
cmake -S . -B build/levita -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_LEVITA_DECO=ON
cmake --build build/levita -j2 --target outland outland_levita_tests outland_levita_coach_tests
ctest --test-dir build/levita --output-on-failure -R '^outland_levita(_coach)?_tests$'
python3 tools/levita_coach.py --check
```

The desktop build and both targeted tests passed. The original ride test also passed with the option off. `tests/unit/levita/test_coach.cpp` checks the models, rider aisle, thresholds and the 36 station calls in a complete cycle, including 144 doorway alignments. All three GLBs were detected by runtime staging. The separate silent preview uses the game clock, map geometry, shader and new draw routine in an isolated camera pass. It omits the HUD, crowd and other gameplay systems. No Android playtest was performed.

## Source and licence

Original OUTLAND coach design, meshes and textures authored with Codex assistance in `tools/levita_coach.py`. The generator uses the existing city kit GLB writer and Pillow (tested with 13.0.0). Run without `--check` to rebuild the three files. Lettering is rasterised from the project's DejaVu Sans Bold under the [bundled licence](../assets/fonts/LICENSE-DejaVu.txt). No third-party train meshes, photos or texture packs. For use in OUTLAND, with no separate public licence granted here.
