# Lone Farm | Rural buildings and yard pieces

**Status** — in the game since 2026-12-22 (see "In the game"). All eleven
files in `assets/lone-farm/` are individually placeable glTF 2.0 binaries.
Each has one mesh, one opaque material, an embedded PNG and a ground-centred
pivot at the middle of its full XZ bounds. Use scale 1, metres, +Y up. Both
houses and the stable face −Z. Looking at the front, −X is on your right.

## Model guide

| File | X × Y × Z (m) | Triangles | Placement |
|---|---|---:|---|
| farmhouse.glb | 22.72 × 8.24 × 10.93 | 4,236 | Ivory siding, screened porch, attached carport on −X |
| cottage.glb | 11.54 × 8.24 × 10.93 | 3,534 | Smaller blue-green house, rust awnings, no carport |
| stable.glb | 12.08 × 6.94 × 18.69 | 2,466 | Open lean-to and sliding doors on −Z, rear exit on +Z |
| hedge.glb | 4.607 × 1.145 × 0.959 | 408 | Six clipped shrubs along X |
| bales.glb | 2.02 × 1.006 × 0.72 | 108 | Three tied bales, broad side faces −Z |
| hand_pump.glb | 0.80 × 1.504 × 1.085 | 492 | Spout points −Z, leave room behind the handle |
| trough.glb | 2.48 × 0.72 × 1.06 | 222 | Long axis X, static water surface |
| fence.glb | 4 × 1.46 × 0.225 | 156 | Rails on −Z, snap centres every 4 m along X |
| gate.glb | 4 × 1.46 × 0.17 | 204 | Fixed closed panel, diagonal stays on −Z |
| postbox.glb | 0.32 × 1.86 × 0.63 | 116 | Mail flap on −Z |
| picnic_table.glb | 2.14 × 0.762 × 1.742 | 144 | Benches along X, approach from either end |

## Placing a farm

Use level ground under the complete foundations. The meshes contain no
terrain adjustment. Keep the end of each approach clear of fences and props.
Use triangle collision so doorways stay open. A single box blocks access.

- **House** — The centre line through both doors is X = 3.34 on the farmhouse
  and X = 0 on the cottage. Stairs start at Z = −5.335 and +5.465. Three
  0.16 m rises lead to the 0.48 m floor. The front room connects to a hall
  and two rear rooms. Side doorways off the hall centre around Z = 2.15.
- **Parking** — Approach the farmhouse from −Z along X = −9.20 and −6.06.
  Centre vehicles around Z = −0.45. The slab is at Y = 0.07. The low crossbeam
  is at Y = 2.69. Keep tall trucks and wide loads out of the carport.
- **Stable** — Follow X = 0 from the lean-to through the building to the rear.
  The floor sits at Y = 0.08. Enter the stalls towards −X at Z = −1.73, 2.81
  and 7.35. Enter the tack room towards +X at Z = 5.88. The white side doors
  are fixed. The gap below each long eave is an open ventilation strip.
- **Example yard** — With the farmhouse at the origin and zero yaw, place
  hedges at (−0.84, −5.34) and (7.57, −5.34) in XZ. Place the postbox at
  (−4.22, −10.58) and table at (11.97, −4.40). A stable at (19.4, 14.3)
  facing a little towards −X leaves a separate track to the paddock.

## Source and scope

Original low-poly geometry and procedural textures created with Codex for
OUTLAND. The brief asked for a
farmhouse with a dormer, awnings and a carport, a barn and pasture details. No
photographs, third-party models, addresses or external texture files are
embedded. Treat these as first-party project assets. No separate third-party
asset licence or attribution is required for the new work.

The interiors and cottage are fictional game designs. Only the ground floor
is accessible. Windows are solid, doors on walking routes are open, and all
furniture and fittings are static. No basement, animals, terrain, roads,
trees, ponds or interactions are included in the models.

## Rebuild and verify in OUTLAND

The branch includes the source generator `tools/lone-farm_build.py` and
standalone regression `tests/unit/lone-farm/test_models.cpp`. The generator
imports Builder, Canvas and wall helpers from the existing city kit. Running
it without `--check` writes only this pack.

```sh
python3 tools/lone-farm_build.py --check
python3 tools/convert_glb_jpeg_to_png.py --check assets/lone-farm/*.glb
c++ -std=c++20 -Iinclude tests/unit/lone-farm/test_models.cpp \
    src/world/physics/MeshCollision.cpp $(pkg-config --cflags --libs raylib) -o /tmp/lone-farm-test
/tmp/lone-farm-test
cmake -S . -B build/lone-farm -G Ninja -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/lone-farm -j2 --target outland_environment_tests outland_model_cache_tests
ctest --test-dir build/lone-farm -R '^outland_(environment|model_cache)_tests$' --output-on-failure
```

The standalone test passed for all eleven collision meshes, central and
side routes, both approach lanes, the stable aisle, stalls and tack room.
It samples static spheres and floor heights. A driven vehicle, player camera
and mobile frame rate still need in-world testing. Both targeted CTest tests
passed. All models loaded in the desktop model cache. Inspected renders of
the three buildings with OUTLAND's world shader, checked triangle winding
against normals and verified identical GLB bytes after runtime staging.
Full game and Android playtests remain open.

## In the game

`OUTLAND_LONE_FARM` (ON by default, at the maintainer's word). Added by Claude on
`claude/funny-wozniak-q3e1ee`; the models are Codex's, unchanged.

- **In the world:** one farm (`src/world/lone_farm/Farm.cpp`), laid when the map loads, inside the
  ring highway about 380 m from Roka, at (-1445, -66). The farmhouse, a stable, a fenced paddock
  with a gate, the yard's props, a truck in the carport and a dirt track to the highway. It is a
  home for two. The map file is unchanged; if anything of a player's own stands there, none is put.
- **In the builder:** all eleven pieces, named "Lone Farm - ...". The cottage is only here.
- **Tests:** `outland_lone_farm_models_tests` (Codex's) and `outland_lone_farm_farm_tests`: every
  piece on the ground, the house and stable walked through, a truck driven in from the highway.
- **Not done:** no name for the farm or its people, no animals. Not tried on Android.
