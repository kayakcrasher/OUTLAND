# Pavements and street lamps

Every town pavement and every street lamp on the map was measured (22 Dec 2026).

| Found | Now |
| --- | --- |
| 442 lamps with the arm along the street, or away from it, so that they lit shopfronts and lawns: all the town blocks, the boulevard's median, the suburb circles' corners | the arm reaches over the street, and so does its light |
| Posts at the middle or the back of the pavement | half a metre behind the kerb (621 moved), clear of trees, bins, signs, driveways and side streets |
| Lamps hanging up to 0.39 m over the ground, or sunk in it | on the ground (67) |
| Verda City's western streets full of holes: garden fences stood where the pavement goes | the fences are at the edge of the lawn (240 pieces) and the pavement is whole |
| Bare street corners in the suburbs | the pavement goes round them |
| Pieces across a street's mouth, on a highway, sunk in a slope or standing in long steps up it, and scraps round the circles | taken up, and laid again in shorter pieces where there is room (194 up, 649 laid) |

## How it works
`pavements::install` (`src/world/pavements/`) runs once when the map has loaded, after everything
else that lays paving. The map file is unchanged, and running it again changes nothing.

- `Paving.cpp` sets the fences back, takes up the bad pieces, then walks both sides of every asphalt
  street at least 6 m wide in half-metre cells. A cell is paved if there is a building within 30 m
  and nothing is in the way: other paving, a driveway, a garage's mouth (4 m), a building, another
  street, a steep bank. It uses the pavement pieces there already are (8, 4, 3, 1.5 and 1 m), shorter
  ones on a slope.
- `Lamps.cpp` turns each lamp to its nearest street (within 3.5 m), brings it to the kerb and
  stands it on the ground. A yard's own lamps, further off, are left alone.
- The option is `OUTLAND_PAVEMENTS`, on by default.

Test: `outland_pavements_tests` looks at the whole map: every lamp by a street reaches over it and
stands on its ground; every piece is on the land, off the streets and the driveways, with no two in
one place; the western streets are whole.

## Fills: paving to the edge (BUG-051, BUG-053, BUG-056)

Also in `Paving.cpp`, after the strips and in the same settle-down loop (a filled gap can join a short
run of pavement on, and a new run can open the next gap): square tiles on a half-metre grid where grass
showed inside paved places.

- **Verda Transporto's yard** (`layout::freight_*`): every open cell of the yard is paved, including
  round the diesel lane, in front of the hall, along the truck park's verges, and west of and behind
  the lots.
- **La Levita's stops**: a 20 × 44 m plaza under each of the nine stations, round the entrances and
  between the viaduct's legs. Each also gets a 3 m path from the plaza to the nearest paving or
  street, within 40 m. The two stops out in the fields (Suda Okcidento, Suda Oriento) had none.
- **Gaps**: beside a street's pavement, out to a lot, an apron, other paving or a works building
  within 6 m. Houses and garden fences keep their front lawns. The city's civic buildings (`/civic/`)
  count as works, even where the map types them as houses: the filling stations, the depot, the
  churches.
- **The strips** now count works buildings as built up, not only houses: halls, sheds, gates and
  mills at least 2.5 m tall and 20 m² in footprint. Roka's ironworks street had no pavement in front
  of the works.

How a cell is judged:
- **Kept off:** a street (a highway's 1.85 m verge outside downtown), any paving, a highway apron or
  a driveway cut, the water, and whatever stands there.
- **What stands there:** for a house or a fence, its whole box. For anything else, only where its
  model meets the ground: its collision triangles within 0.4 m of its foot, drawn into a 0.25 m mask
  once per model. A canopy's roof, an awning, the top of a low wall and a gate's opening keep no
  paving off.
- **Inside counts as standing:** a closed building's floor space is reached from outside only
  through doors up to 2.5 m wide, so it is not open ground. Without this, a fill walking in at a
  church door paved the nave.
- **Tile sizes:** 8, 4, 2, 1 and 0.5 m, biggest first, laid anywhere on the grid. A tile is laid
  only on level, dry land, and never over other paving: coplanar paving flickers (the BUG-054
  family).

The tiles (`assets/paving-fill/tile_*.glb`) are cut by `tools/paving_fill_pieces.py` from the 4 m
pavement strip, as `tools/sidewalks_pieces.py` cuts its lengths: the same pavers, 15 cm top and
50 cm skirt. Run `python3 tools/paving_fill_pieces.py --check` to compare the committed tiles with a
fresh cut. The kit bake (`KitBake.cpp`) merges them per 64 m square, so about 3,900 tiles become
about 350 meshes, not a draw call each. `OUTLAND_DEV_FILL=0` (DEV builds) leaves the fills out, to
compare.

Measured (this container, RelWithDebInfo):
- `pavements::install` takes about 1.0 s with the fills, against 0.3 s before.
- About 3,400 tiles on the pavements test's island, and about 3,900 on the installed island.
- Tests: `outland_pavements_tests` checks the yard, every station and its path, a house's lawn, the
  churches, and no tile over paving or on a street. `outland_paving_fill_tests` checks the same over
  every world pass, and Roka's ironworks street.

## Known limitations
- Where a street has no buildings within 30 m it still has no pavement, as before.
- The quay road at Porto Luma (x 2177, z -508 to -524) keeps a kerb of about 0.35 m.
- Fills: a few small corners remain where a model's footprint is wider than what shows of it at the
  ground: the end of the diesel island by its bollard, the foot of Roka's gate pillar (under 0.5 m
  each). The fills add about 0.7 s to loading on this machine. That has not been measured on a
  phone.
