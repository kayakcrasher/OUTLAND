# The truckers' driveways

Every place a rig loads or unloads was looked at from the air and measured (22 Dec 2026).

| Place | Found | Now |
| --- | --- | --- |
| Freight yards: Espera, Porto Luma, Suda Haveno, Roka | a ledge of up to 1.15 m where the driveway left the highway, grass eating its edges, the highway's gravel across the mouth, an unbroken kerb round the lot, the hill standing over the lot's corners (up to 0.96 m at Roka), a lamp at the mouth | an even slope from highway to lot, a wider paved mouth, a cut through the kerb, level ground under the whole lot, the lamp clear of it |
| Verda Transporto's depot, Verda City | a kerb and a strip of grass between the rigs and the yard road; two lamps straight in front of parked rigs | four cuts in the kerb; the lamps stand between the rigs |
| Freŝa Roka | a street lamp in the loading driveway | beside it |
| Roka's workshop (Meĥanikejo) | a street lamp in front of its doors | along the pavement |
| La Ringo's truck parks (both) | cut off from the car park by a kerb and a strip of grass, no way in at all; a tree in a bay at La Ringo Oriento | two paved links across; the tree past the end of the bays |
| Freŝa Verda and Porto Luma, the cargo quay, the cattle quay, the five ranches' chutes, Bovbazaro, Verda City's drop on Main Street | nothing wrong | unchanged |

## How it works
- `include/outland/world/driveways/Driveways.hpp` (header only) lists the cuts and shapes the land.
  `TerrainHeight::generated` calls `driveways::graded` last, so the ground that is driven on and the
  ground that is drawn agree. The highways' roadbeds are not touched.
- `highways::Network` adds an apron for each cut that has its lot on the map. `StaticWorld` records
  each apron once, like a stretch of road. (All aprons, the filling stations' too, used to be worked
  out again every frame.)
- `driveways::install` (`src/world/driveways/Lamps.cpp`) moves the lamps and the tree when the map loads. The map
  file is unchanged.
- The option is `OUTLAND_DRIVEWAYS`, on by default.

Test: `outland_driveways_tests` rolls up every cut a quarter of a metre at a time (no step over
6 cm), and checks that no grass stands over a driveway or a lot, that every rig parked at the depot
has a way out ahead of it, and that no lamp stands in a way in.
