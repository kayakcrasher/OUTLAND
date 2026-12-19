# Altverdo's backroads

Rough dirt tracks through the hills west of Espera, between the town, the new north coast and Sovaĝa
Monto's road. They lead to secluded coastal properties, through woodland, to a scenic overlook and to
a fishing spot on the beach.

Code:
- `world/Backroads.hpp` lays out the tracks and the sites, and grades the land to them;
- `outland_build_world` (`altverdo_backroads()` in `src/dev/VerdaWorldKit.cpp`) builds on them.

## The tracks
Nine tracks, 5 m wide, dirt:

| Track | From | To |
|---|---|---|
| **Marborda vojo** (the coast road) | Espera's west edge street (z = −1840) | out along the bluffs above the north beach to the north-west point |
| **Fiŝista vojeto** | the coast road | the fishing spot on the beach |
| **Duna vojeto** | the fishing track | the house in the dunes |
| **Arbara vojo** (woodland) | the coast road | south up through the woods to Sovaĝa Monto's road |
| **Ĉasista vojeto** (woodland) | the woodland road | the hunting cabin in the woods |
| **Belvidejo vojo** (woodland) | the woodland road | west along the ridge's flank to the overlook |
| **Okcidenta vojeto** | the end of the coast road | the cabin on the west coast |
| **Klifa vojeto** | the west track | the house on the point |
| **Borda vojo** (the west coast road) | the west track, inland of the cabin | 1.5 km south along the coastal shelf under Sovaĝa Monto's west flank, onto Supra Sovaĝejo's lane |

The coast road and the woodland road make a loop with the mountain road: Espera, out along the coast,
up through the woods, and back round by Sovaĝa Monto's road and the ring road. Borda vojo joins
Altverdo's backroads to Ferarbaro: from the west coast cabin down to Supra Sovaĝejo, and from there
by the mountain road.

A painted welcome board, "Borda Vojo", stands at each end of the west coast road, on the incoming
driver's right: a green board with the road winding along the cliffs to the sea, a cream border and
rusty bolts, on two weathered posts (`city/country/borda_vojo_sign.glb`). It is cut from the concept
painting in `assets/source/borda_vojo/` by `tools/prepare_borda_vojo_sign.py`, and modelled by
`generate_city_kit.py`.

Each track follows the land, evened out, and is never steeper than 12% (the last few metres onto the
mountain road a little more). Like Sovaĝejo's county tracks, the land is cut and filled to its bed and
to a level pad under each site, and the shaping fades out toward the mountain road's own bed.

## Woods
The woodland tracks run between trees: a tree every few metres on both sides, some in a second
row behind, and a stand of trees round the hunting cabin.

## The sites

| Site | What's there |
|---|---|
| **The house on the point** (Martel) | a farmhouse looking out over the north-west coast, a boat on its trailer, a picnic table |
| **The west coast cabin** (Lund) | a log cabin, a boat, a woodpile, an outhouse |
| **The house in the dunes** (Okafor) | a beach cottage above the north beach, an umbrella and a lounger |
| **The hunting cabin** (Holm) | a dark log cabin in the woods, a deer stand, a tent |
| **The fishing spot** (Fiŝloko) | a 90 m pier from the beach out over the water, a fishers' shack, a boat, a fire pit |
| **Along Borda vojo** | six remote lots, each 15 m off the road and level with it: three bungalows looking out to sea (Aalto, Dubois, Sato), each with a car, a picnic table and a tree; three trailers (Brennan and Ivanov on the hill side, Quinn by the sea), each with a pickup, a woodpile and an outhouse |
| **The overlook** (Belvidejo) | a gravel pull-off on the ridge's shoulder, about 70 m above the sea: coin viewers looking out over the north beach and Espera Strando, picnic tables, a lamp |

Every home is lived in (island life puts a family in each), and each has its car.
