# The north coast and Espera Strando

The island reaches about 320 m further north along its whole north side now, and comes down to the
sea over a long, gentle slope to a wide sandy beach. **Espera Strando** (Espera Beach) is the new
beach town on it, below Espera.

Code:
- `layout::north_reach`, `north_weight`, `coastal_plain`, `beach_*` and `strando_*` in
  `include/outland/world/VerdaLayout.hpp`;
- the shaping in `TerrainHeight::land` (`src/world/terrain/TerrainHeight.cpp`);
- the town and beach in `espera_strando()` (`src/dev/VerdaWorldKit.cpp`);
- the beach models in `tools/generate_city_kit.py` ("the north beach" section),
  `assets/verda/city/beach/`.

## The coast
- **The shore** (`shore_radius`) bulges north by `north_reach` (320 m). The bulge is full along the
  north side and fades out round to the north-east and north-west (`north_weight`).
- **The slope down to it** (`coastal_plain`): behind the beach the land is never higher than an even
  7% slope up from the sand. Below Espera that slope runs all the way up to the town's edge, so
  Strandvojo drives straight down it. Out to the sides it steepens further inland, so Altverdo's
  hills west of Espera stand as they were.
- **The beach:** 120 m of dry sand from the back of the beach to the waterline, a strip of wet sand,
  then the sea floor shelving away.
- **Sand colour:** the terrain is painted sand wherever it lies within a few metres of the sea,
  all round the island (`TerrainChunk`), and wet sand at the waterline. No grass or trees grow on it.
- **The map** now spans ±2,750 m so the new coast fits.
- **The counties:** the new land belongs to the county whose town is nearest, as all land does
  (`zones::zone_at`). Almost all of it is Altverdo's; the map draws the county lines over it.

## Espera Strando
On a level terrace (`strando_*`, 22 m below Espera) behind the beach:

| Street | Where |
|---|---|
| **Strandvojo** | Espera's x = 40 avenue carried on north, 470 m down the slope to the back street, lamps down its east side |
| **The back street** | along the terrace's landward side |
| **The promenade** | along its seaward edge, benches and lamps looking out over the beach |
| **Cross streets** | six, between them, every 80 m |

Five blocks between the back street and the promenade:
- **West end:** beach cottages facing the sea.
- **Main Street row:** shops on the promenade.
- **Placo Strando**, the middle block: a park square with trees, **Glaciaĵejo** (the ice-cream
  kiosk) facing the sea, and a bench shelter on the back street.
- **The beach bar** (a corner tavern, a pub in island life) and a shop with flats over it.
- **Hotelo Strando**, a seven-storey brick hotel looking out to sea.

Every block's back street side is a row of pastel beach cottages (the garden quarter's bungalows,
enterable, each a home). Cars park at the back street's kerb.

### The beach
- Striped **beach huts** along the back of the sand at both ends.
- **Umbrellas and sun loungers** scattered down to the water.
- Two **lifeguard towers**, two **volleyball nets**.
- **The pier** (`beach/strando_pier.glb`), below the plaza: a 6 m boardwalk that starts at the back
  of the beach, its deck level with the sand there, and runs 200 m straight out to sea on round piles,
  with white railings and lamps every 18 m. It ends in a 20 x 14 m head with a red-roofed shelter,
  benches and a life ring. The sand only falls away beneath it. (The pier it replaces was a level 90 m
  fishing pier set on the sloping sand. Its landward half was buried, and walking it took you inside
  the beach.)

## The bus
Linio 1 calls here between Espera and Ruldomaro. Its stop is on Strandvojo just above the town (east
kerb). Past the stop, a paved turnaround off to the east lets the bus turn and climb back up to
Espera. It's 5 kr a ride, as anywhere on the line. Placo Strando's bench shelter on the back street
is just a bench.
