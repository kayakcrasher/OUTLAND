# The fishing company's yards

Status: **built, behind `OUTLAND_FISH_YARDS`, off by default** until the maintainer switches it on.
The company itself is `docs/fishing-company.md`.

| | Suda Haveno | Porto Luma |
|---|---|---|
| Landing hall | east end of the quay, open to the sea (289.5, 2122.4) | on the shore just south of the quay, open to it (2229, -336.6) |
| Crane | at the quay's edge, over the first berth | out on the fishers' jetty, over the first berth |
| Net reel, crates, floats | west of the hall | west of the hall |
| Gangway | | past the fish stall that fills the jetty's head: without it the way to the boats was over the counter |

The hall is walked into: the boss stands under its roof. The signs read LA FIŜKOMPANIO, LIVREJO DE FIŜO
(fish deliveries) and OFICEJO. The company's trawler is blue, with its name on the wheelhouse.

The second berth at Suda Haveno moved from x 162 to 249.6, so both are at the yard. The boss, load and
berth places are in `include/outland/game/fishing_company/Yards.hpp`.

## Files

- `src/world/fish_yards/FishYards.cpp`: puts them up when the map loads; leaves out any piece that would
  stand on something of a player's own map. The saved map and the terrain are unchanged.
- `assets/fish_yards/`: original models, made by `tools/fish_yards_build.py`; the trawler is OUTLAND's own
  (`generate_boat_models.py`) in the company's colours.
- `tests/unit/fish_yards/test_fish_yards.cpp`: seven pieces on free ground, the boss under a roof, and on
  foot from the lane to the boss, along the quay and out on both jetties.
- `tests/unit/fishing_company/test_yards.cpp` now runs with the yards up, and looks for the floor from
  just over it, as the game does, so a roof is not taken for the floor.
- `VehicleRenderer.cpp`: draws a boat marked `company_boat` with the company's model.

## Not done

- The crane does not move, and the office door is shut.
