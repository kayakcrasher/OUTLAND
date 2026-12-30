# La Fiŝkompanio: working for the fishing company

Status: **half A of the fishing career, built (`OUTLAND_FISHING_COMPANY`, on by
default since 2026-12-25).**
The plan is `docs/fishing-career-handoff.md` (branch `claude/fishing-career-spec`). Half B is
`docs/fish-yards.md` (the two yards) and `docs/nets.md` (the nets).

## Playing it

1. **Find the boss.** The yards are marks on the compass: the east end of the quay in
   **Suda Haveno**, or the head of the fishers' jetty in **Porto Luma**. The Havenestro at the
   Boatejo points a player who has no work there the right way.
2. **Sign on** (USE). It takes no money and no boat. Officers hand in their badge first; anybody else
   may work here beside whatever else they do. A player with no rod is given one, once.
3. **Take her out.** The company's trawler lies bow to the sea: board her, throttle, and away. Fish
   from her as from any boat (`docs/fishing.md`); the catch goes in her hold, 80 crates.
4. **Bring it back.** Lie her at the yard, step off and tell the boss: **Put the catch ashore**. The
   company sells it at the Fiŝmerkato's price and pays the player's share there and then.

The boat stays the company's. She cannot be stored, sold or tuned, and her catch cannot be sold at the
Boatejo's kiosk. The company fills her tank whenever she lies at the yard. If she is wrecked or left
somewhere, the boss has her brought back for nothing, but what was in her hold is lost.

A player can move to the other yard (Work from here instead) or leave, once the catch is ashore. The
record stays.

## The share

Set by the maintainer on 2026-12-25; all in one table, `Shares` in `Company.hpp`.

| Who | Share of what the catch sells for |
|---|---|
| Does not own a boat | 30% |
| Owns a boat, out in the company's | 45% |
| Owns a boat, and brings the catch in with her | 70% |

An owner still gets the whole price at the Boatejo or the Fiŝmerkato. What the company's yard gives an
owner for the other 30% is a full tank and a repaired boat each time she brings in fish. *(That is a
suggestion, for the maintainer to keep or change.)*

A landing of five crates or more is a **trip**. Trips count as honest work in the campaign (chapter 4's
60 jobs, and the earlier ones like it).

## The ladder
By trips landed (`fishers::fish_grades`): Provfiŝisto, **Fiŝisto** (3), **Sperta fiŝisto** (8), **Ĉeffiŝisto** (15).
It is a road like any other career's: [the chapters](campaign.md) and [YOUR LIFE](life.md) count it. The
grade does not change the share.

## How it works (for the code)

- `include/outland/game/fishing_company/Company.hpp`, `src/game/fishing_company/Company.cpp`: the
  rules, the words and the save. No drawing, no input, no world.
- `include/outland/game/fishing_company/Yards.hpp`: **the seam with half B.** For each yard: where the
  boss stands, where the load is put ashore, the boats' berths and how near counts as lying there.
  Nothing else in the career names a position. `test_yards.cpp` checks every berth on the real map:
  room, water, boarding, out to sea on the throttle alone, stepping off.
- The nets only have to put fish in `loot_session.economy().fishery.holds[hold_key(boat)]`, as the rod
  does. The company sells whatever is in the hold and does not ask how it got there.
- Saved in the slot's `.career.fishing`, beside the other work; the slot's erase takes it too. The boat
  on loan is saved here (place, health, fuel, hold), because spawned vehicles are not in the fleet's
  save.
- `Renderer.cpp` has small hooks, each in `#ifdef OUTLAND_FISHING_COMPANY`.

## Build and test

```sh
cmake -S . -B build/codex -DOUTLAND_DEV_TOOLS=ON
cmake --build build/codex -j2
ctest --test-dir build/codex -R fishing --output-on-failure
```

## Not done

- **The yards themselves**, the company's colours on its boat, and its sign: half B. Until then the
  boss stands on the open quay.
- **Nets**: half B.
- **Weather**: sun, overcast and rain change by themselves (`docs/weather.md`), but a trip does not take
  any notice of them yet, and has no time limit.
- **Names**: the company is "La Fiŝkompanio" (the fishing company) and its bosses "La estro" (the
  boss). Real names are the maintainer's to give.
- The haul to the Freŝa supermarkets (later, in the plan).
