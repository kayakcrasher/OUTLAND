# Baseball Simulation

OUTLAND implements an autonomous
baseball league through its C++
sports simulation systems.

## Architecture

| Component | Responsibility |
|---|---|
| GameSim.cpp | Baseball game simulation |
| League.cpp | Fixtures, standings, seasons and persistence |
| BallGame.cpp | Time-dependent on-field presentation |
| Ballparks.hpp | Ballpark geometry and placement references |

## Game simulation

The simulate_game function calculates
games between two generated rosters.

Individual abilities influence:

- Pitch selection and control.
- Batter contact and power.
- Strikeouts and walks.
- Fielding and throwing.
- Base running.
- Pitcher fatigue.
- Defensive errors.

Batted-ball trajectories incorporate
gravity and aerodynamic drag.

The simulation supports extra innings,
walk-off victories and bullpen changes.

## Deterministic results

The league uses seeded simulation.

A fixture generated from the same
season state and seed produces
the same simulated game.

This allows the league to reconstruct
game progress from the island clock
without requiring continuous rendering
of every ballpark.

## Visual presentation

BallGame.cpp reconstructs the field
scene from simulated plays and
elapsed game time.

The presentation includes:

- Pitching and batting motions.
- Ball trajectories.
- Fielding and throwing.
- Base running.
- Dugout activity.
- Postgame celebrations.

The scoreboard reflects simulated
runs, hits, errors and inning progress.

## Civilian integration

The league integrates with the
island's resident simulation.

Residents attend games, travel
to ballparks and return home.

Rivalries affect travelling support
and crowd behaviour.

## Persistence

League persistence records the
season, starting day, simulation seed
and rivalry state.

Fixtures and results can be
reconstructed from this information.

## Current limitations

The league is a spectator system.

The deciding pitch of each plate
appearance is visually presented,
rather than every simulated pitch.

The simulation uses simplified
movement and ball physics.

Baseball players are rendered
participants rather than ordinary
persistent island residents.

## Source references

- [League implementation](https://github.com/kayakcrasher/OUTLAND/blob/main/src/game/sports/League.cpp)
- [Game simulation](https://github.com/kayakcrasher/OUTLAND/blob/main/src/game/sports/GameSim.cpp)
- [On-field presentation](https://github.com/kayakcrasher/OUTLAND/blob/main/src/game/sports/BallGame.cpp)
- [Repository baseball documentation](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/baseball.md)

## Related articles

- [[La Verda Basballigo|La-Verda-Basballigo]]
- [[Population Simulation|Population-Simulation]]
- [[Development]]
