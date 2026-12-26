# The island's new coast, Lumkabo and Marŝtono

Option `OUTLAND_COAST` (ON). Claude, `claude/funny-allen-n353ah`, 2026-12-24, at the maintainer's request:
"fix the egg shape", then "a small quaint coastal town, a dirt road, a lighthouse and a small harbour"
on the cape, "only homebrew assets"; then a town on the big islet with its own lighthouse and harbour,
"a bridge that connects to La Ringo", "tall enough for a large ship to go underneath it (Verdan law)".
The islet town's name, Marŝtono, is the maintainer's.

## Status

| Part | Status |
|---|---|
| New coast: Kabo Sudorienta (the long cape), a second point, two south-west headlands round a bay, coves and points | implemented |
| Islets: three off the south-west bay (the big one level enough for a town), one off the cape | implemented |
| Lumkabo (working name): village in the cape's cove, quay, jetty, boats, lighthouse | implemented |
| Kaba vojo: dirt road from Suda Haveno's east street; Luma vojeto: track up the cape to the light | implemented |
| Marŝtono: the town on the big islet, its harbour and lighthouse | implemented |
| Its road: one T-junction off La Ringo, straight out over the high bridge and down into the square | implemented |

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
- **The church**: the Esperanto Orthodox church (the east of the island is Orthodox) on its own plot at
  the lower street's west end, its front to the street and the harbour.
- No gang ever got a foothold there (`Mafio.cpp`, as for Fora Haveno).

- **Kaba vojo**: dirt, from the end of Suda Haveno's east street (426, 1840) to the top of the village street, 1 km, never
  steeper than 9%.
- **Luma vojeto**: from the street's hairpin up the cape's back to the light, 720 m, 12% at most.
- Both profiles were worked out once from the terrain and written into `Kabo.hpp`. If the coast's tables
  change near the cape, they need working out again (the test checks they still lie on the ground).
- Trees on the village's ground, road and track are cleared when it loads (5).
- The life simulation finds 10 homes, the general store and the fish market (shops) and the pub by their
  purpose markers.

## Marŝtono (`include/outland/world/insulo/Insulo.hpp`, `src/world/insulo/Insulo.cpp`)

The town on the islet off the south-west bay, built when the map loads. The game's own models only,
plus four generated for it (`tools/coast_models.py`, `assets/coast/`): a 60 m bridge span, the same with
its pier built in, the bridge's abutment, and the islet's stone quay.

- **Off La Ringo** (BUG-064, 2026-12-26): one road, one T-junction. The ring's paved edge flares into the
  road on a 14.6 m curve each side, drawn as one surface (`engine/junctions/Mouth`), with the ring's gravel
  verge cut back to it and a give-way line. The median is paint there, so both carriageways turn off.
  - It used to be a slip road off, another back on, and a link between them.
- **The road out**: 760 m across the island to the cliff top, never steeper than 7%.
- **The bridge**: 540 m in nine 60 m spans on twin-column piers, its roadway 45 m over the water, its
  girders 41 m.
  - *Verdan law (the maintainer, 2026-12-24): a bridge over open water leaves room for the largest ship
    to pass beneath it.* Porto Luma's cargo ship stands 32 m from keel to mast.
  - An abutment at each end; footways and green rails along both sides.
  - Cars and people use the deck as ground (model-backed floors), and the parapets keep them on it.
- **The first street** (BUG-063, 2026-12-26). Off the bridge the road runs straight on, on the bridge's own
  line, down the hill into the square, and on toward the lighthouse. No loop round the islet.
  - The deck is 45 m above the sea. The town was 9 m above it, too steep a drop for one straight street, so
    its level ground is now built up to 18 m (`town`). The hill is 12.9% (`first_level()`), eased in and out.
  - The houses up the hill stand on plots of their own, each level with the street at its door (`plot_level()`).
  - The main street falls the 14 m to the quay past the terraced rows, also 12-13% (`main_level()`).
  - The bridge itself, the quay, the jetty and the lighthouse have not moved.
- **Driving there.** Cars are kept out of deep water by `WorldCollision`; `on_bridge()` lets them (and a LAN
  player's car, `VehicleSystem::glide`) up on this deck. The land ends square under both ends of the
  bridge, and the bridge's road isn't drawn on the ground below it (`StaticWorld`).
  `tests/unit/coast/test_marstono_drive.cpp` drives a car, a pickup and a big rig from La Ringo to the quay
  and back.
- **The town**:
  - The main street runs straight across the islet, crossing the first street at the square, to the harbour.
  - Island houses 22 m apart along both streets (38), each with a tree in its back garden.
  - Terraced rows (Suda Haveno's harbour rows, 8) shoulder to shoulder down the main street to the harbour.
  - The general store and, across the street, the Baptist chapel on the square: a church in every
    town, Baptist in the west of the island (`game::culture::Faith`). The pub and the fish market by
    the harbour.
  - Lamps along both streets; street trees, a ring of trees round the square, and groves over the rest
    of the islet and up the headland (133 trees, a fixed scatter clear of every building, road, the
    quay and the lighthouse).
- **The harbour** on the islet's east-south-east side, sheltered by the island: the stone quay (60 m,
  4 m over the water), the fishers' jetty, a rowing boat and a trawler, the berth dredged before it.
- **The lighthouse** on the islet's south-west point.
- No gang there (`Mafio.cpp`).
- **Road signs** (`Signage.cpp`, `marstono_signs`). The exit is **ELIRO 3A**, between Suda Haveno's exit
  (3) and Roka's (4): on each carriageway a green board 1 km before it and one just short of it, and
  RINGVOJO on the road itself where it comes back up to the ring.
- Large models (40 m or more across and 5 m tall) are now drawn out to 2.5 times the usual distance
  (`Renderer.cpp`, `WorldDrawCache::far`): the bridge from the shore, and 39 others such as the oil rigs,
  the cargo ship and the elevated stations.

## Tests

`outland_coast_tests`:
- land only added, the protected places untouched;
- the cape and every islet above the sea, the town islet level, water between it and the island;
- the village complete with nothing missing and no downloaded models;
- the street on its bed and no steeper than 8%, every plot level with the street at its door;
- the road meets the street's top and the track leaves from the hairpin;
- the quay's level, open water before its whole wall, and no water anywhere inland of it;
- the road's and the track's slopes and beds;
- Marŝtono complete, no downloaded models;
- a church in each town, of the right faith;
- no two buildings standing in each other, in either town;
- the bridge's clearance by Verdan law and water under it;
- both landings level with the deck;
- the road's start on La Ringo, no step in the junction, the road out and the first street on the bridge's
  line, every road's slope and bed, every building level on its ground;
- the town's level, the quay, the berth and the lighthouse's ground.

## The quay at Lumkabo

The land stops at `quay_front`, 9 m behind the wall, under the apron's stones. The land is drawn on a coarse
grid, and nearer the wall it sloped out past it as a strip of sand.

The cove west of the quay (`cove`) is cut back to 85 m of open water between the wall's end and the shore
(it was 30 m).

## Placing models (`include/outland/world/coast/Builder.hpp`)

`put()` takes where the middle of a model's footprint goes: the world draws and collides every model
centred on its footprint. (It used to take the model's own centre off again, so anything not centred on
its own origin stood half its length out: the bridge 30 m back from the islet, both quays 10 m seaward.)

## Open

- Names still to confirm: Lumkabo, Kaba vojo, Luma vojeto, Kabo Sudorienta.
- The Verdan bridge law belongs in the canon register (`wiki/Canon-Register.md`) once the maintainer says so.
- No signs or shopfronts for Lumkabo's or Marŝtono's shops yet, and no lighthouse keepers.
