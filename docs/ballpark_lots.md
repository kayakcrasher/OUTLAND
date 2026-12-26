# The ballparks' car parks (BUG-052)

Status: **built (`OUTLAND_BALLPARK_LOTS`).** Off: the parks keep only their own small lots and fans park at kerbs near by.

A park's own lot is mostly bus bays and the walk to the gate. Fans' cars took 11 kerb slots and the ring round the
gate; every one after that was left in the middle of the road, one on top of another. Now:

- Every park has **48 bays**, on its own ground: the paving is carried on across the empty grass either side of the
  lot. It is the same at all five parks and needs no new land, no map edit and no terrain edit.
- A fan drives to the **bay nearest the gate that is free**, straight in, and leaves straight out of the back of it.
- The bus bays, the gate's approach and the locker room's door are clear.
- When the bays are full, cars take the nearest free kerb of any street round about (up to 400 m).
- **No parking place is given out in a traffic lane, for any place on the island**, not only the ballparks.

With the biggest crowd the game sends (70 of the town and 40 from away, those with cars first):

| Park | Cars | In the park's bays | In the traffic lanes, before | after |
|---|---|---|---|---|
| Verda City | 52 | 48 (4 at kerbs) | 32 | 0 |
| Espera | 4 | 4 | 0 | 0 |
| Porto Luma | 11 | 11 | 1 | 0 |
| Suda Haveno | 7 | 7 | 0 | 0 |
| Roka | 31 | 31 | 15 | 0 |

## How it works

- `include/outland/world/ballpark_lots/Lots.hpp`: the plan, in the park's model frame: the bays, the lanes, the ways
  in and out.
- `src/world/ballpark_lots/Lots.cpp`: `install()` lays the model at each park when the map loads. It takes up the ends of the
  pavements beside the road in where the lane crosses them, and runs before the pavements' pass, which meets its edges.
- `assets/ballpark_lots/ground/lot.glb`: original, made by `tools/ballpark_lots_build.py` (`--check` compares). Keep the
  script and `Lots.hpp` together.
- `Renderer.cpp`, `vehicles.bind_surface`: a car on the paving stands on it (`ballpark_lots::surface`), not on the land bedded
  20 cm under it.
- `src/game/life/LifeTraffic.cpp`: `parking()` hands out the bays; `route_car()` adds the car park's lanes to the route;
  `creep()` moves a car that can be seen through the car park at a crawl with its corners rounded. (Under the
  autopilot they turned in crooked and clipped each other.) It waits for people, the player and other cars.

## Tests

- `outland_ballpark_parking_tests`: the plan (bays apart, nothing in them, no way in or out across another bay), and a
  full crowd at each park.
- `outland_ballpark_driving_tests`: Roka, seen from the gate: cars driven in, square in their bays, and home again.

## Known limits

- A car that gets stuck on the road is still left where it stopped, as before.
- Wheels don't roll while a car creeps through the car park.
- If the player parks across the lane, cars wait there for them to move.
- Roka itself has only two residents, so its home crowd is tiny; most of the cars there are visitors'.
