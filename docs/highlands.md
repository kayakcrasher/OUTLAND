# The north-west highlands

New land past Sovaĝa Monto: the island's north-west shoulder carried up to 1.2 km further out to sea
(about 1.9 km²), a second range along it, dirt roads right round it and through it, and a secluded beach.

Status: implemented. Option `OUTLAND_HIGHLANDS`, **on** by default. The map file is unchanged: the
land is shaped in `TerrainHeight`, and everything on it is put there when the map loads.

## The land
`include/outland/world/highlands/Land.hpp`

- **The coast:** `coast` says how far past the old waterline the land runs, by bearing, so it swells
  out of the old coast above Sovaĝejo, makes two headlands with a bay between, and comes back to the
  north beach before the fishing pier. To reshape it, change that table.
- **The range:** `peaks`. The highest is about 187 m; Sovaĝa Monto (289 m) stays the island's highest.
- **The old land:** nothing inside the old coast changes. Of what the map already had there, only 23
  trees by the old shore stood on ground that rose; they are set back on it.

## The roads
`Courses.inc` (bends), `Tracks.hpp` (profiles, cut and fill). Dirt, 5.5 m wide, never steeper than 1 in 8.

| Road | Length | From | To |
|---|---|---|---|
| **Kabovojo** | 4.3 km | Borda vojo, above Supra Sovaĝejo | right round the outside, to the coast road west of Espera |
| **Plaĝa vojeto** | 0.5 km | Kabovojo | the beach |
| **Vala vojo** (woodland) | 1.9 km | Kabovojo's south end | up the valley behind the range, to Kabovojo's north end |
| **Monta vojo** (woodland) | 2.3 km | the valley | over the pass (133 m), down to the north coast |
| **Okcidenta Kabo** | 0.2 km | Kabovojo | the camp on the western headland |
| **Norda Kabo** | 0.3 km | Kabovojo | the lookout on the northern headland |
| **Haveno vojo** | 0.2 km | Okcidenta Kabo | the harbour town, [Fora Haveno](fora-haveno.md) (`OUTLAND_FORA_HAVENO`) |

The names only describe the roads (cape road, beach track, valley road, mountain road, west cape,
north cape). They are not lore, and are easy to change.

## What is there
`Places.inc`, `src/world/highlands/Highlands.cpp`

- **The beach**, at the head of the bay under the mountains: a fire, a tent, a table, two loungers.
- The camp, the two lookouts, a cabin in the valley, two trailers. The three homes are Sovaĝejo's.
- About 2,600 trees, and 360 rock faces and boulders.
- Loot at each place, seven vehicles, nine boards at the turnings (`highland_signs` in `Signage.cpp`).

It uses only models the map already has, at the size the map has them. A replaced model file is picked
up here too.

## Shared files changed
Each behind `OUTLAND_HIGHLANDS`, but for the last:
`TerrainHeight.cpp` (the land, the roads' beds), `TerrainWorld.cpp` (finer ground by the roads),
`TerrainChunk.cpp` (rock on the steep slopes), `LifePopulation.cpp` (whose homes they are),
`Signage.cpp`, `HelicopterDrop.cpp` (flights begin and end out at sea past the headlands), `Renderer.cpp` (`install`), `CMakeLists.txt`; and `MapScreen.hpp` (the map shows
±3,000 m, so that the headlands fit).

## Testing
```sh
ctest --test-dir build/<yours> -R highlands --output-on-failure
```
It checks that everything already on the map kept its ground, that the roads are never too steep and
the land is level across them, that nothing stands in them, that a car can reach every place from
Sovaĝejo and from the north coast, the beach, the homes' floors and the boards.

## Known limits
- A Battle Royale zone still starts at 2,450 m from the island's middle, so the outer headlands start outside it.
- The speed has not been measured on a phone.
