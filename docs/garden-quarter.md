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
- each stands back in a **front garden**, with a white picket fence along the walk, a gate on its path and a tree on the lawn, and a tree in the back garden.

Every building is enterable. Island life fills the flats and bungalows: Verda City's population grows by two for each new home.

## Level ground
`layout::garden_outside` levels |x| 150–338, z −300 to −150, blending out over 80 m like the
other pads. The suburbs' north row and Norda Kvartalo already stood on level ground, so nothing
built before moved.
