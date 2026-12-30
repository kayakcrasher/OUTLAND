# Airtime: jumps, and no walls in empty air

**Status:** implemented, `OUTLAND_AIRTIME` (ON by default: the maintainer asked for it in the game,
2026-12-22). BUG-016. With it OFF the old behaviour is compiled.

## What was invisible, and what was done

Found by asking the game's own collision, every 4 m over the whole island and at four heights,
whether a car is stopped where nothing is drawn within a metre.

| What | Where | Now |
|---|---|---|
| The city boulevard's median had no top: a wall to the sky, 1.3 km of it | `HighwayNetwork.cpp` | as tall as its hedges, in lengths that know their ground |
| A house's walls went on up above its roof | `WorldCollision.cpp` | up to the roof; a car (or a person) that comes down on it stands on it |
| The shoreline was a wall, in the air too | `WorldCollision.cpp`, `VehicleSystem.cpp` | open to a car in the air. It goes into the water: the driver swims, the car is pulled out where it took off (20 health lost). Down a beach it stops in the surf, unhurt |
| Vehicles, trees and small things stopped a car at any height, over or under | `WorldCollision.cpp`, `VehicleSystem::vehicle_hit` | only at their own height: a car on a bridge no longer stops one below it |
| Guardrails were felt .4 m before they are drawn | `HighwayNetwork.cpp` | as thin as they look |

Left as they are, because they are drawn: guardrails, bridge parapets, retaining walls, trees,
posts. Left on purpose: the edge of the sea (1.5 km out), and at under 40 km/h the edge of a quay.

## Jumps

`game/airtime/Flight.hpp` holds the numbers, `VehicleSystem::update` the moving. Player's vehicle
only, under 8 m long (not rigs and buses).

- A car used to leave the ground only if the road fell 10 cm away within a single frame, so smooth
  hills never threw it and a slow phone jumped more than a fast one. The rise now adds up from frame
  to frame (`VehicleState::gap`), so any crest taken fast enough throws the car, at any frame rate.
- In the air it keeps its speed: no engine, brakes, hill or tyres, a little steering.
- Gravity 9.81, the earth's (was 14, then 11, then 10.5; the maintainer 2026-12-30: "we want realistic gravity"). A landing on ground that falls away is softer. Coming down on rising ground
  is a landing, not a crash.
- A slow car's springs soak a crest up: no hops at a crawl.
- **Small bumps don't throw the car** (BUG-069, the maintainer 2026-12-30: "every time my car would
  drive over the smallest bump it would catch air"). It leaves the road only rising off it faster
  than 2.5 m/s (a crest taken fast) or where the ground drops away by more than 1 m
  (`airtime::lifts`). On 40 ordinary drives in the test: 23 times in the air and 9 little hops
  under 0.6 m before; 14 and 2 now, at real gravity. Hill crests still
  throw it as far (about 5 s in the air over 4 crests, both before and after).
- **Landings never hurt the driver** (BUG-070, the maintainer 2026-12-30: "only direct collisions
  should harm players health"). Only a collision (another car, a wall) or a bullet reaches the
  people inside. The car itself takes bigger drops: it is dented only landing faster than 18 m/s
  (about a 16 m drop; it was 13 m/s, about 8.6 m), and at 2 health a m/s past that (was 3). In the
  test: drops of 6, 12 and 16 m leave it untouched; 30 m (24 m/s) leaves it at 88.

## Tests

`outland_airtime_tests` (medians, every drawn house, over and under a bridge, crests at 30 and 60
frames a second, the coast) and `outland_vehicle_jump_tests`.

## Not done

- Not tried on Android.
- A car can come to rest on a flat roof. The "stuck" prompt (RELOAD / R) puts it back on a road.
- Rigs and buses still never leave the ground.

## Measured

The same 203 hatchback runs with the option OFF and ON (every third of the roads' crests, and across the highways):
31 cars left the ground before, 143 after; 38 seconds in the air before, 218 after. At La Ringo's slip
roads: 11 of 38 before, 32 of 39 after. What still stops a car in the air is drawn: trees, buildings, rails.
