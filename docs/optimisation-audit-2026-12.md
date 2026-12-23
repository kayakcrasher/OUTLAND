# Optimisation and invisible-barrier audit (2026-12-23)

Claude (`claude/funny-allen-n353ah`), on `main` at 9a4adde with Kajstrato (BUG-018) merged in. Read-only: no
game files were changed for this audit. The world was loaded as the game loads it (the map, then every
load-time pass in `Renderer.cpp`: homestead, sidewalks, grade, quay, driveways, Roka, highlands, Fora Haveno,
crops, Lone Farm, pavements, street furniture).

## Invisible barriers: none found

- **Roads, by car.** 29,155 points every 3 m down every lane of every road (both lanes of a divided road),
  tested with `WorldCollision::vehicle_blocked` at the road's surface, car-sized (0.9 m). 5 are blocked
  (0.02%), and none by something you can't see:
  - 4 at the ring's interchanges with the four radial highways, about 1,500 m out: (-1469, 325), (-46, -1494),
    (-46, -1504), (1435, -420). The slip road's curve passes close to the overpass's concrete abutment, which
    is there to see (screenshot checked). Tight clearance: a car's side can scrape it.
  - 1 at Bovbazaro de Porto Luma (1293, -793): the ranch's **loading chute** (`ranch/loading_chute.glb`)
    stands across its 6 m track between the fences. A layout fix.
- **On foot.** 150,957 points on a 4 m grid round every town: none blocks a walker without a model or a
  building within 6 m.
- **The highway median** has a top now (blocks a car on the ground, not 1.5 m up): the earlier "medians with no
  top height" is fixed.
- **Box collision.** Every collidable model in the map is a `.glb` that loads, so each gets its real mesh; none
  falls back to a full-size box.
- **`OUTLAND_COLLISION_AUDIT=1` is out of date** (logged as a bug): it crashes (it now runs before the window
  is created: "The GLFW library is not initialized"), and it compares the collision mesh with the *original*
  model, so the swapped models (skyline tower, Stela Turo, Workshop, the six trailers) show as 9 false
  mismatches. The game draws and collides with the same swapped model.

## Clutter

- **No true duplicates**: no model stands twice at the same place, height and angle. Pairs at one spot are
  floors over floors, wall corners and back-to-back double lamps: deliberate.
- **Props inside buildings' footprints**: 14, all on forecourts, car parks and yards (checked against each
  model's real shape), plus one Borda vojo board inside a trailer home's footprint, which
  `homestead::clear_kitchen` already moves at load.
- **Modular kit buildings are the real clutter**: 1,864 of 16,704 map assets (11%) are separate kit pieces
  (3 x 3 m floor and roof slabs, wall and window panels): Roka 696, Verda City 566, Porto Luma 358, Espera 174,
  Suda Haveno 70. The densest 20 m squares on the island (99 and 98 assets, by Roka) are kit buildings.
  Every model asset is drawn on its own (`DrawModelEx` per part per copy, `draw_model_backed_world_assets`);
  only trees, roads and procedural houses are recorded into static meshes.

## What to rebuild, by what it costs

Triangles in the map (copies x triangles of the model drawn):

| Model | Copies | Triangles each | Total | Note |
|---|---|---|---|---|
| `urban/Traffic lights/street_light.glb` | 860 | 346 | 298k | swapped at load for `street-furniture/street-lamp-*` (232-268): fine |
| `residential/houses/house_white/blue/cream/sage.glb` | 76 | 5,540 | 421k | one untextured part each: a simple house at 5.5k triangles; **rebuild lower** |
| `ranch/crop_corn.glb` | 45 | 2,572 | 116k | swapped by `crops/corn.glb` (4,704): **heavier after the swap** |
| `urban/Litter/TrashCan/trash_can_alt1.glb` | 200 | 484 | 97k | a bin at ~500 triangles; **rebuild lower** |
| `city/towers/stela_turo.glb` | 1 | 63k (23 parts) | 63k | swapped for `stela-distance/stela_turo.glb` (52k, 7 parts) near, `stela_far.glb` (1.2k) far: fine |
| Main Street and north-quarter buildings | 12-24 each | 2.3k-4.5k (11-18 parts) | 50-80k each | enterable interiors; the parts count matters more than triangles |

1. **Bake the modular kit buildings** into one model each (or record model assets into static meshes the way
   trees and houses are): up to ~1,900 draws saved where they're in view, most in Roka.
2. **The suburban houses** (`house_*.glb`, 5,540 triangles for a plain box with a roof) and the **bins**.
3. **The new corn** (`crops/corn.glb`) has more triangles than the field it replaced.

## The APK (185 MB at 7130351)

| | MB | |
|---|---|---|
| Characters | 69 | all 84 models are used |
| Urban asset pack | 39 | **438 of its 483 models (35 MB) are used by nothing in the game**: roads, fences, litter, walls, building parts, bus stops, cones, pipes. They're the Creator's palette, and release builds have no Creator. |
| Radio | 20 | |
| City kit | 11 | |

- Leaving the urban pack's unused models out of release builds (`tools/stage_runtime_assets.py`) would take
  about 35 MB off the APK. The pack's `.fbx` and `.blend` sources (65 MB) are already left out.
- The six original trailers (`residential/trailers/trailer_0*.glb`, 1.5 MB and 37-43 parts each) are still
  shipped although the game draws the trailer homes in their place.
- 11 models are referenced nowhere (0.4 MB, in `assets/quay/` and `assets/street-furniture/`).

## Method

`/tmp` scratch tools, not committed: a Python pass over `maps/verda_world.map` and the GLBs (triangles, parts,
textures, duplicates, footprints, references), and a C++ scan linked against `outland_render` with the game's
own build flags (`compile_commands.json` for `Renderer.cpp`), which loads the world as the game does and asks
`WorldCollision` along every road and over every town. Ask Claude to add either to `tools/` if it should be kept.
