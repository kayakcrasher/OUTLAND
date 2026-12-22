# Verdan street furniture

Asset-only delivery in `assets/street-furniture/`. No placements, registration, lighting or gameplay changes.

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
