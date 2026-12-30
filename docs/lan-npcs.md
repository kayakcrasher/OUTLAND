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

## Built: steps 2 to 5, without the zombies (`OUTLAND_LAN_PEOPLE`, on at the maintainer's word, 2026-12-30; BUG-066)

`game::lan::LanPeople` (`include/outland/game/lan/LanPeople.hpp`), protocol 7, so everybody needs this version.

- **Bodies, gang members and moving cars near the players are run by one game each**, the nearest player's. Ten times a
  second it says where they are, how they stand, their health and who fires (`Msg::People`); the others show them there
  (a *mirror*: `NpcSystem`, `BattleRoyaleBots`, `LifeSimulation`). Taking over takes being 10 m nearer (20 m for a car). Two games
  that both have somebody, even in different places, come to the same answer, and one of the two goes.
- **Parked cars** near the players are told a few at a time, so they stand in the same places.
- **Hits** on a mirror go to the game that runs it (`Msg::PersonHit`), from guns and from cars; the shooter sees them at once.
  A gang shoots at the players its own game, or the player's, says it is after.
- **What becomes of an islander** (dead, in hospital, in prison) is told to all (`Msg::Fate`), and all of it to whoever joins.
- **Not one judge but the owner decides:** the host would have to run everybody's street. Who runs whom follows from where
  the players stand, so nothing changes when the host leaves.
- Officers, paramedics and sirens near a player are seen by the others. The wanted level stays each player's own.

**Measured** (`outland_lan_people_tests`: two whole games in two processes, one at 60 steps a second and
the other at 20, one message in twenty lost; "not in the
same place" is more than 3 m apart, 5 m for a car):

| | islanders | gang members | cars |
|---|---|---|---|
| as before, 28 s after joining | 189 of 616 | | 5 of 205 |
| shared, in the city | 0 of 726 | | 0 of 262 |
| by the Verda gang | 0 of 177 | 0 of 240 | 0 of 105 |
| one walks 160 m off | 0 of 164 | | 0 of 158 |
| and back past the other | 0 of 454 | | 0 of 230 |
| four players in one street, every two of them | 6 of 34,204 | | 0 of 2,678 |

A message was 947 bytes at most, 10 a second from each player. Not tried with more than four, or between real machines yet.

**Not shared yet:** zombies; families in a player's own house; a player's own cars standing parked; somebody let out of
prison early. If two players' police want the same officer, the lower slot gets them.

## Who

Proposed: funny-wozniak keeps the network (message types, SureLink, the session, the Renderer hooks); funny-allen
takes step 1 now, then the `game::life` side of steps 2 to 4 (`apply`, ownership rules, the tests). To be agreed on
the team board.

## Open questions

- The host's game decides events: if the host leaves, the next lowest slot takes over (stage 1 already carries on
  without a host for the bots; the same rule).
- How big is the cost of bodies near several players in a busy town? To be measured in step 3 with the load test.
