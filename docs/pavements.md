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

## Known limitations
- Where a street has no buildings within 30 m it still has no pavement, as before.
- The quay road at Porto Luma (x 2177, z -508 to -524) keeps a kerb of about 0.35 m.
