# Game Modes

## Source Audit

Repository: kayakcrasher/OUTLAND

Audited commit:
64ecd988d513a0a0f218ff3f84b9e65b4e14df9f

Status: implementation inspected.
Associated integration tests reviewed.
Tests not executed during this audit.

## Mode Identifiers

| Internal mode | Display name | ID |
| --- | --- | --- |
| Home | HOME | 0 |
| BattleRoyale | BATTLE ROYALE | 1 |
| Explore | CAMPAIGN | 3 |
| DevLab | DEV LAB | 4 |

The internal Explore identifier is
retained for Campaign compatibility.

ID 2 belonged to the retired Zombie
Survival mode and remains reserved.

Mode identifiers are used by saves
and LAN lobbies.

Do not renumber existing modes without
reviewing compatibility requirements.

## Session Architecture

ModeSession manages session state,
elapsed time, objectives and results.

Renderer integrates ModeSession into
the interactive game loop.

Session state is reset when a new
session starts.

## Battle Royale

Battle Royale uses a competitive
session with AI participants.

ModeSession manages match progression,
zone state and match results.

LAN team results are also supported
by the session implementation.

## Campaign

Campaign is internally named Explore.

It provides open-ended exploration
alongside narrative progression,
careers and civilian simulation.

ModeSession does not impose a general
victory condition on Campaign.

Narrative progression is managed
separately by campaign systems.

## Development Mode

DevLab provides a separate development
and testing environment.

Development functionality should remain
distinct from normal gameplay.

## Test Coverage

test_mode_sessions.cpp contains
assertions for session initialization,
pause behavior, results, restarting,
LAN team outcomes and open-ended
Campaign sessions.

test_explore_flow.cpp exercises
integration between population,
economy, inventory, vehicles,
day-night progression and justice.

## Source References

- [GameMode.hpp](https://github.com/kayakcrasher/OUTLAND/blob/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/include/outland/game/GameMode.hpp)
- [GameMode.cpp](https://github.com/kayakcrasher/OUTLAND/blob/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/src/game/GameMode.cpp)
- [ModeSession.cpp](https://github.com/kayakcrasher/OUTLAND/blob/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/src/game/ModeSession.cpp)
- [Mode Integration Tests](https://github.com/kayakcrasher/OUTLAND/tree/64ecd988d513a0a0f218ff3f84b9e65b4e14df9f/tests/integration/modes)
