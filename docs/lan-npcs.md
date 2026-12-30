# Shared NPCs over LAN: a proposal (LAN stage 2)

**Asked for:** "We need to fix that" (the maintainer, 2026-12-25), on hearing that in LAN only the players and the
Battle Royale bots are shared, while every game runs its own residents, police, traffic, gangs and zombies.
LAN is funny-wozniak's area (`docs/lan-play.md`); this is a design to agree on before anyone builds it.

## What is there to build on

- **The islanders are already the same in every game.** `game::life` builds them from `PopulationOptions::seed` with
  its own integer xorshift (`LifePopulation.cpp`, `struct Random`), not the C++ library's distributions, so a phone
  and a Windows laptop get the same people, homes, jobs and weekly schedules.
- **What they do follows the clock.** A resident's day is a schedule (`Resident::days`); away from the player their
  position comes from `depart`, `arrive` and the island clock. Stage 1 gives everyone **one clock** (the host's).
  So, left alone, every game already has the same resident in the same place doing the same thing.
- **What breaks it is what happens to them:** a shot or a scare (they flee home), a death, the hospital, a police
  officer sent somewhere (`responding`), a car taken. And near a player, residents become **physical** bodies
  (`NpcSystem`) whose steps come from local physics, different in each game.

## The design: three layers

1. **Schedules: shared for free.** Same seed, same clock: nothing to send. (Step 1 below proves it with a test.)
2. **Events: one judge, told to all.** Anything that changes an islander's day is decided once, by the host, and
   sent to everyone as a message that must arrive (SureLink): *resident N hurt / killed / frightened (flees home) /
   taken to hospital until T / sent to respond at P / arrested / car K taken by player S*. Every game applies it to
   its own `LifeSimulation` through one new entry point. A player who shoots a resident sends the hit to the host,
   as for the bots now.
3. **Bodies near players: one owner each.** A physical resident (or a resident's car) near one or more players is
   **owned** by one game: the player nearest to it (ties: the lower slot), which every game works out the same way
   from the players' positions. The owner simulates it and sends its position, heading and animation 10 times a
   second to games with a player within 150 m of it; the others draw it from those, smoothed, as they draw remote
   players. When players move, ownership moves (with a short overlap, so nobody pops). Far from every player it is
   only a schedule again, so the traffic stays small: only bodies near two or more players cost anything.

**Police** are residents with jobs, so they follow the same three layers; the **wanted level** becomes per player
and shared (an event). **Traffic** is residents' cars: the same, with the car as the body. **La Mafio and the
gangs**, and **zombies**, have their own systems: the same pattern, later (step 5).

## Steps

1. **Prove the schedules match** (no change to the game): a test builds the island twice from the same seed and runs
   both through an island day on the same clock, and checks that every resident far from a player is in the same
   state (activity, place, trip, times) in both. If anything differs, fix that first.
2. **Events:** the message types (funny-wozniak: `LanProtocol.hpp`), `LifeSimulation::apply(const LifeEvent&)`, and
   the host as judge for hits on residents. Test: two simulations, events applied to one through the network, the
   two still agree.
3. **Ownership and body snapshots** for physical residents near players; a test with two players walking into the
   same street.
4. **Police and the wanted level**, and **residents' cars** (traffic and parked).
5. **La Mafio, the gangs, zombies.**

## Step 1, done: the schedules match (2026-12-26)

`outland_lan_npcs_tests` (`tests/unit/lan_npcs/test_shared_schedules.cpp`), on the island as the game builds it:
three simulations, 1,869 residents and 222 island cars each, run through a whole island day in the same steps on
one clock, two with nobody near and one with a player standing in Verda City whose bodies walk (`NpcSystem`).

- **Twin islands: 0 differences** all day (activity, place, trip, times, positions; every island car).
- **Far from the player: 0 differences.** One game's player changes nothing elsewhere.
- **The 126 residents who were bodies near the player** (up to 24 at once): **0** are in another activity or place
  than on the island with no player; **125** stand more than 2 m from where that island has them.

So layer 1 holds even through being a body: physics never knocks anyone off their day. What differs is only where
a body stands near a player, and that is exactly layer 3. Layer 3 has to keep **body positions** in step near
players, not anyone's schedule. (Not yet tested: a phone against a desktop; the generator is integer, the
schedules are clock arithmetic in doubles, which every platform does alike.)

## Who

Proposed: funny-wozniak keeps the network (message types, SureLink, the session, the Renderer hooks); funny-allen
takes step 1 now, then the `game::life` side of steps 2 to 4 (`apply`, ownership rules, the tests). To be agreed on
the team board.

## Open questions

- The host's game decides events: if the host leaves, the next lowest slot takes over (stage 1 already carries on
  without a host for the bots; the same rule).
- How big is the cost of bodies near several players in a busy town? To be measured in step 3 with the load test.

## Step 3, the people side: built (Claude funny-allen, 2026-12-30, BUG-066)

**Cause, measured.** Two games on the installed island from 08:00, players downtown:
- Same spot and same frame rate: identical, all 24 bodies to the centimetre.
- 60 fps against 30 fps: after 6 minutes, 9 of 24 bodies were more than 1 m apart, and the worst was 97 m.
- Players 2 m apart: the bodies drift too, because they react to the local player, and which residents become bodies depends on that player's distance.

Nothing in the NPC or `game::life` code uses randomness, the clock is shared, and the population seed is fixed. The abstract tier therefore agrees, as step 1's test showed. The physical tier cannot agree by itself, and a fixed step would not stop a Windows PC and an ARM phone drifting, because they round differently.

**What `game::life` now offers** (`include/outland/game/life/LifeSimulation.hpp`, all off until called):
- `set_players(local_slot, {{slot, position}, ...})` lists the other players. Bodies are then chosen near *any* player, so every game brings the same residents to life. Each body has one owner: the game whose player is nearest its copy, with the lower slot winning a tie.
- `owned_bodies(npcs, local)` returns the bodies to send, as `BodyState`: resident, owner slot, position, yaw, health and fleeing, about 30 bytes each. It also returns any body nobody has sent for a second, which brings back together two copies that drifted so far apart that each game thought the other owned it.
- `apply_bodies(list, local, npcs)` applies another game's bodies. A body not yet alive here is brought to life, then pulled to the owner's position through `NpcSystem::steer_resident`: 60 % of the way each time, or all of it when more than 6 m off. Deaths and frights are taken over. If both games claim a body, the lower slot keeps it.

**Wiring it** (funny-wozniak, in the session):

```cpp
// every frame, before island_life.update:
island_life.set_players(lan.slot(), friends);   // std::vector<game::life::LanPlayer>{{slot, position}, ...}
// 5 times a second:
send(Msg::Bodies, island_life.owned_bodies(npcs, player.position));
// on receipt:
island_life.apply_bodies(bodies, player.position, npcs);
```

At 24 bodies that is about 700 bytes a send: 3.5 KB/s per player at 5 Hz.

**Test.** `outland_lan_bodies_tests` runs two games, slots 0 and 1, at 60 fps and 30 fps, sharing five times a second, for 10 minutes:

| Players | Worst gap | Bodies in one game only |
|:---|:---|:---|
| Side by side | 0.64 m | 6 (just materialising) |
| 150 m apart | 0.67 m | 0 |
| Not shared (control) | 180 m | |

**Not done:**
- The residents' cars driven near the players (the vehicle system's tier) come next.
- Gangs and the Mafio are untouched.
