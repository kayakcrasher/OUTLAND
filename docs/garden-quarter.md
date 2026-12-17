# Ĝardenkvartalo: the garden quarter

Inside La Levita's two curves, west and east of Norda Kvartalo and behind the suburbs' north row,
the land used to be rough and empty: a 3 m dip on the west side and a 4 m hump on the east. Now
it is the **garden quarter**, where Norda Kvartalo's Chicago style and the suburbs' Verdan style
meet on one street.

Code: `dev::garden_quarter` in the world kit (built last, so nothing else on the map moved).
Level ground: `layout::garden_outside` (`TerrainHeight`).
Models (`tools/generate_city_kit.py`):
- `north/bungalow_{cream,sky,rose,sage}.glb`;
- `ground/garden_plaza.glb`;
- `ground/linear_park.glb`;
- `ground/garden_walk.glb`.

Test: `outland_garden_quarter_tests`.

## The street
- **The garden street:** Norda Kvartalo's street at z = −252 carries on out of the grid on each side (12 m wide). It ends in a ring road round **Placo Ĝardeno**, a round garden with:
  - a three-tier stone fountain, with water in its basins;
  - gravel walks round and across it;
  - four flower beds in the quarters, edged with clipped box hedges;
  - four benches facing the fountain;
  - lamps round the ring.
- **The linear park** runs along the north side, between the street and the L: a lawn, a paved walk, flower beds, benches facing the street, a clipped hedge along the back, and a row of trees.
- **Lamps** stand on both sides, in the gaps between the buildings, clear of the stoops. **Cars** are parked at the kerb on the row's side.

## The row: two styles on one street
Along the south side, from the avenue corner out to the plaza:

| Piece | Style | What it is |
|---|---|---|
| Corner tavern | Chicago | On the corner where Norda Kvartalo's street becomes the garden street. A pub. |
| Two three-flats | Chicago | Greystone, with stoops and bays. Homes. |
| Bungalow | Blend | Chicago's own small house in Verda's pastel render (below). A home. |
| Bungalow | Blend | |
| Walk-up | Chicago | Four storeys of brick, with a mural (Verda's on the west side, a geometric one on the east). Homes. |
| Bungalow | Blend | |

**The bungalow** is the blend:
- the shape is a Chicago brick bungalow: a storey and a half on a raised brick base, a three-sided bay beside the door, brick steps up to the porch, wide eaves under a low hipped roof with a dormer, and a chimney;
- the finish is Verdan: pastel stucco (cream, sky, rose or sage) with brick quoins and a brick band under the eaves, a red, slate or brown roof, and flower boxes under the bay;
- each stands back in a **front garden**, with a white picket fence along the walk, a gate on its path and a tree on the lawn, and a tree in the back garden;
- its windows are real openings with no glass (three down each side, two at the back, and the bay's three, the bay open to the front room), so you can see and shoot out;
- out of the back door is an **open back deck** (no roof), level with the floor, on posts, with a white rail round it and steps down to the back garden. *Status: built (Dec 2026), from the player's request.*

Every building is enterable. Island life fills the flats and bungalows: Verda City's population grows by two for each new home.

## Level ground
`layout::garden_outside` levels |x| 150–338, z −300 to −150, blending out over 80 m like the
other pads. The suburbs' north row and Norda Kvartalo already stood on level ground, so nothing
built before moved.

## The east blocks
East of the garden quarter's east pocket, the land between La Levita's east leg (x = 330) and the
east suburbs' edge street (x = 476) was still empty. Now it is two more Chicago blocks
(`dev::east_blocks`, after the garden quarter; level ground `layout::east_blocks_outside`,
x 338–484, z −376 to −150).

- **Streets:** an avenue at x = 366 (12 m) from the boulevard's cross street at z = −168 down to
  z = −364; cross streets at z = −280 and z = −364 (12 m) out to the suburbs' edge street, which
  now runs on to z = −364.
- **Under the L:** an 8 m street from the east point of the ring round Placo Ĝardeno (314, −252)
  runs under La Levita's east leg, between the bents at z −248.2 and the curve's at −264, to the
  avenue at z = −255.5, about 3.3 m clear of the legs on each side. The garden quarter and the east blocks are one neighbourhood now, not two
  dead ends. *Status: built (Dec 2026), from the player's report.*
- **The block** (centre 406, −322): three-flats, walk-ups and a corner tavern on both faces, back
  to back across an alley, with cars parked at the kerb (the same builder as Norda Kvartalo's rows,
  `ChicagoRows`).
- **The facing row** along the south side of z = −280, its fronts to the street and its back to
  the suburbs, with a paved **garden walk**, three lamps and a line of trees in front.
- A **pocket of trees** between the block and the edge street.
- Fences, bins and benches that the new avenue would have run through are taken out, and trees on
  any street are cleared.

Every building is enterable. Each home adds two to Verda City's population.
