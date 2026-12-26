# Blocks of flats of our own (BUG-055)

Status: **built (`OUTLAND_FLATS`, ON).** Off: the downloaded boxes come back.

The plain brick and tan boxes south of downtown Verda City were five downloaded models (`assets/verda/urban/Buildings
Prebuild/flat_*`). The same ones stood in Roka, Suda Haveno and Espera. All 22 are now ours:

| Model (`assets/flats/`) | Stands in for | Look |
|---|---|---|
| `koralo.glb` | `flat_square_brick` | coral brick, green shutters, a tiled turret on the street corner |
| `okro.glb` | `flat_square_concrete` | ochre render, long balconies, a stepped crest with the star |
| `rozo.glb` | `flat_square_brick_alt` | rose render under a wide green-tiled roof |
| `maro.glb` | `flat_square_concrete_alt` | sea green, a pergola and tubs on the roof |
| `kremo.glb` | `flat_Lshape_brick` | cream brick, three floors, an L with a low turret |

- Shopfronts with striped awnings along the street (-Z), kaheloj and speed lines from `docs/verdan-style.md`, balconies
  with a sunburst in the railing, LOĜEJOJ (flats) over the doors. The shops are fronts only: nothing is for sale.
- **A hall to walk through**: in at the front door (-X), out at the back (+X) or into the court (+Z), with the flats'
  doors and the letter boxes. The residents' markers were inside a solid box before; now they stand on the hall's floor.
  The flats themselves are not furnished.
- After dark the windows of those at home are lit (about 70% at nine in the evening, 7% before dawn), with the
  shopfronts, the halls and the lamps over the doors.

## How it works

- `tools/verda_flats.py` makes all five (`--check` compares). One mesh, one material, one 512 x 512 sheet each, 3,600 to
  4,400 triangles (the old: about 1,140 to 1,330). Original OUTLAND geometry and artwork; the lettering is the bundled
  DejaVu Sans Bold (`assets/fonts/LICENSE-DejaVu.txt`).
- `include/outland/world/flats/Flats.hpp` swaps by path, in `drawn_model_path()` (`Renderer.cpp`) and
  `MeshCollisionLibrary::get`. Footprint, origin and front are the old ones', so the map, saves and the Creator are as
  they were.
- `src/game/flats/Glow.cpp` finds the windows by their place in the sheet, for `game::skyline::TowerGlow` (one more draw
  call per block at night; needs `OUTLAND_SKYLINE`). Change the sheet and it together. Roka's own window shader
  (`src/game/roka/Night.cpp`) leaves these alone.

## Tests

`outland_flats_tests`: every block on the map swapped and within its old lot, the halls clear at a player's width with
floor all the way, the residents' markers on that floor, no two faces close enough to flicker, the lit windows on the
outside of their walls.

## Known limits

- No far model: a block is drawn whole as far as the old ones were (320 m).
- Every block of a kind lights the same windows. Verda City has two of `okro`; the rest are one of each to a block.
- Not tried on a phone.
- The other downloaded flats (`flat_Lshape`, `flat_Lshape_large_alt`, `flat_Lshape_vertical_stripes`) are only in the
  Creator's list, and `Hangar1` stands three times in Roka: not changed.
