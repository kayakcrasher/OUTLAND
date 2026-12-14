# Population Simulation

Verda uses a two-tier population
simulation designed to support a
living world without rendering every
resident simultaneously.

## Abstract Residents

Residents can exist as simulation
records without physical NPC bodies.

Abstract simulation tracks schedules,
locations, destinations and travel.

This allows island activity to continue
without requiring every resident to
be rendered.

## Physical Residents

Nearby residents can materialize as
physical NPC actors.

NpcSystem handles their physical
representation and movement.

The life simulation directs residents
toward their scheduled destinations.

## Default Configuration

| Setting | Default |
| --- | --- |
| Time scale | 30x |
| Real minutes per island day | 48 |
| Materialization radius | 110 m |
| Dematerialization radius | 150 m |
| Indoor relevance radius | 18 m |
| Physical resident budget | 24 |

These are configurable defaults,
not permanent gameplay limits.

## Civilian Activity

The life simulation supports resident
homes, workplaces and destinations.

Resident activity includes:

- Household membership
- Employment
- Travel
- Indoor activity
- Shelter behavior
- Hospital treatment
- Imprisonment
- Attendance at sporting events
- Elevated railway travel

## Transportation

Residents can use vehicles for trips.

Vehicle activity also uses abstract
and physical simulation tiers.

RoadGraph provides the road network.

Traffic signals participate in
civilian traffic simulation.

## Architecture

| Component | Responsibility |
| --- | --- |
| LifePopulation | Population construction |
| LifeSimulation | Resident activity |
| LifeTraffic | Vehicle activity |
| LifeTypes | Shared simulation types |
| Verdans | Named character population |
| NpcSystem | Physical resident actors |

## Design Principles

Population records should remain
separate from rendered bodies.

New civilian systems should reuse
existing residents and destinations.

Avoid introducing duplicate population
or scheduling systems.

Preserve mobile performance through
bounded physical simulation.

## Source References

- [Life Simulation Source](https://github.com/kayakcrasher/OUTLAND/tree/main/src/game/life)
- [LifeSimulation Interface](https://github.com/kayakcrasher/OUTLAND/blob/main/include/outland/game/life/LifeSimulation.hpp)
- [[NPC and Character Simulation|NPC-and-Character-Simulation]]
- [[World Architecture|World-Architecture]]
