# The island's new coast, and Lumkabo

Option `OUTLAND_COAST` (ON). Claude, `claude/funny-allen-n353ah`, 2026-12-24, at the maintainer's request:
"fix the egg shape", then "a small quaint coastal town, a dirt road, a lighthouse and a small harbour"
on the cape, "only homebrew assets".

## Status

| Part | Status |
|---|---|
| New coast: Kabo Sudorienta (the long cape), a second point, two south-west headlands round a bay, coves and points | implemented |
| Islets: three off the south-west bay (the big one level enough for a town), one off the cape | implemented |
| Lumkabo (working name): village in the cape's cove, quay, jetty, boats, lighthouse | implemented |
| Kaba vojo: dirt road from Suda Haveno's east street; Luma vojeto: track up the cape to the light | implemented |
| A town on the big islet, and a bridge to it from La Ringo | **planned**, needs the maintainer's word: a fifth La Ringo exit changes Codex's highway code |

## The coast (`include/outland/world/coast/Coast.hpp`)

The old shore is `layout::shore_radius`: a 2.2 km circle with two gentle ripples and the north bulge, the
egg. Like the highlands (`world/highlands/Land.hpp`), the new coast is land added past it, never taken
away (`coast::raised` never lowers the ground; tested).

- `coast::reach(bearing)`: how far past the old waterline the new one runs, from two tables of points (a
  Catmull-Rom curve). Bearings count from +x toward +z (south), as the highlands do.
  - South-east, 16-68 degrees: Kabo Sudorienta (about 1 km), a second point.
  - South-west, 112-170 degrees: two headlands with a bay between them.
- Noise turns the reach into coves and points.
- `coast::islets`: (x, z, radius, top, level). The first is the town islet: (-2238, 2087), 330 m across
  the middle, its top 9 m above the sea and level for 240 m from its centre, 300 m of water to the island.
- Untouched (all tested): the north beach, Espera Strando and its marina, Porto Luma's quay and jetty,
  Suda Haveno's harbour and lighthouse, Roka's ramp, the highlands, and the three oil rigs out at sea.
- Applied in `TerrainHeight.cpp` after the highlands. New land is 1.3 km².
- Moved, because the new coast reached it: the aquarium's sunfish spot ("far out to the south-west"),
  from (-1600, 2300) to (-1300, 2850), 659 m from land.
- The map screen now spans ±3,500 m (was ±3,000) so the islet is on it.

## Lumkabo (`include/outland/world/kabo/Kabo.hpp`, `src/world/kabo/Kabo.cpp`)

A fishing village in the sheltered cove on the cape's west side, built when the map loads (like Fora
Haveno), from the game's own models only:
- `tools/generate_city_kit.py`'s island houses, fish market, harbour row, general store, jetty and boats;
- Fora Haveno's harbour apron (the stone quay), harbour row, boat shed and lighthouse;
- the port street lamps.

One street winds down through it (gravel, 6.5 m), and every building's door is on it or on the quay:
- **The top** (sea + 22 m): the dirt road from Suda Haveno comes in. Six island houses and the general
  store stand above the street, each on its own plot.
- **The hairpin** at the east end, where the lighthouse track leaves.
- **The lower leg**, down at 7% onto the quay's west end: three more houses stand above it on plots
  level with the street at their doors, so the village steps down the hill.
- **The quay** (sea + 4 m, the jetty's deck): Fora Haveno's stone apron along the cove. On it: the fish
  market (shop), a harbour row (the pub), a fishers' row (home) and the boat shed. Off it: the jetty, two
  rowing boats and a trawler. The berth in front of the whole wall is dredged to sea - 5 m.
- **The lighthouse** on the knob at the cape's point (sea + 41 m).
- No gang ever got a foothold there (`Mafio.cpp`, as for Fora Haveno).

- **Kaba vojo**: dirt, from the end of Suda Haveno's east street (426, 1840) to the top of the village street, 1 km, never
  steeper than 9%.
- **Luma vojeto**: from the street's hairpin up the cape's back to the light, 720 m, 12% at most.
- Both profiles were worked out once from the terrain and written into `Kabo.hpp`. If the coast's tables
  change near the cape, they need working out again (the test checks they still lie on the ground).
- Trees on the village's ground, road and track are cleared when it loads (5).
- The life simulation finds 10 homes, the general store and the fish market (shops) and the pub by their
  purpose markers.

## Tests

`outland_coast_tests`:
- land only added, the protected places untouched;
- the cape and every islet above the sea, the town islet level, water between it and the island;
- the village complete with nothing missing and no downloaded models;
- the street on its bed and no steeper than 8%, every plot level with the street at its door;
- the road meets the street's top and the track leaves from the hairpin;
- the quay's level, open water before its whole wall, and no water anywhere inland of it;
- the road's and the track's slopes and beds.

## Open

- The town islet's town and its bridge. A road from La Ringo needs a new interchange; today the four are
  found where the two cross-island highways meet the ring, and their exit numbers and town names
  assume four (`highways::interchanges`, Codex's roads). The other way: a coast road from Roka or Suda.
- Names are working names (Lumkabo, Kaba vojo, Luma vojeto, Kabo Sudorienta): the maintainer decides.
- No signs or shopfronts for Lumkabo's shops yet, and no lighthouse keeper.
