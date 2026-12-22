# Verdan office tower

Status: in the game since 2026-12-22, in both places (Verda City and Porto Lumo) and the Creator.
Model: `assets/skyline/glass_blue_tower.glb`. No map edits, new lore or changes to existing assets.

`OUTLAND_SKYLINE` (ON) draws and collides with it wherever the old path is used:
`include/outland/world/skyline/Towers.hpp`, called in `Renderer.cpp` (`get_world_asset_model`) and
`MeshCollision.cpp` (`MeshCollisionLibrary::get`). Maps, saves, office workers and roof flags keep
going by the old path. OFF brings the old tower back. Test: `outland_skyline_tests`.

After dark (`game::skyline::TowerGlow`, `src/game/skyline/Glow.cpp`) the offices, lobby, door lamps,
lettering and crown stars shine: one additive draw call per tower in view, after the night's
darkening; nothing by day. About 60% of the 1,760 windows are lit at dusk, 8% at 3 in the morning;
those painted as lit go dark last. The windows are found by their place in the texture sheet, so a
change to the sheet in `tools/skyline_tower.py` needs the same change at the top of `Glow.cpp`.
The town's name for the building (Registara Palaco, Urbodomo) stands on the ledge above the
lettering (`Signage.cpp`). Not measured on a phone; the light does not fall on the street or
neighbours.

The original blue office tower was already made in OUTLAND's city kit.
This new interpretation combines the capital's stone detailing, bronze-framed
glazing, green-star emblems and a stepped, patinated copper roof.

## Fit and installation

- Metres, +Y up. Origin at ground centre. Width X 22, depth Z 26, height Y 63.1.
  The primary doors and Esperanto OFICEJOJ lettering face −Z. The secondary
  door faces +Z. Exterior only, with a solid pedestrian boundary like the original.
- The old file extends 0.25 m beyond each lot edge and is 65.3 m high.
  This candidate follows the registered lot dimensions and ends at the existing
  flag's local base (0, 63.1, 0). No flag is baked into the model.
- The existing shared model key is `assets/verda/city/towers/glass_blue_tower.glb`.
  The map uses it at (31, 0.15, 28), yaw 90° in Verda City, and (1816, 6.15, −466),
  yaw 270° in Porto Luma. Replacing the shared file affects both and Creator.
  To restrict the new look to one location, select the placement by its ID
  `creator_city_glass_blue_tower_kit1` during integration. Preserve the original
  logical path for office population and rooftop flag detection.
- The city kit regenerates the old shared file. For a permanent replacement
  incorporate the new builder in the city kit generation process. Keep the
  standalone source until then.

## Source and checks

Original geometry and atlas generated for OUTLAND with Codex assistance.
No downloaded building meshes or texture packs. Project use, no separate
public licence specified. The sign is rasterised from the bundled DejaVu Sans
Bold under the [bundled licence](../assets/fonts/LICENSE-DejaVu.txt).
Run `python3 tools/skyline_tower.py` with Pillow installed to regenerate the
candidate. It uses Builder and Canvas from tools/generate_city_kit.py.

One mesh, one material, one embedded 512 × 512 PNG, 5,524 triangles.
Byte-identical regeneration checked. Checked indices, UV ranges, unit normals,
triangle winding, dimensions and PNG decoding. Loaded the old and new towers
through desktop ModelCache and WorldShading in isolation. The collision loader
saw the complete mesh, with both street approaches clear, ground-level facade
rays blocked and a roof at the flag anchor. Baseline cache and environment tests
passed. In-world installation, gameplay and Android performance remain untested.
