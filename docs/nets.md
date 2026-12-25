# Net fishing

Status: **built, behind `OUTLAND_NETS`, off by default** until the maintainer switches it on. Half B of
the fishing career (`docs/fishing-company.md` is half A; the yards are `docs/fish-yards.md`).

The model is RuneScape's: one tap, then the character works by themselves, a skill grows, and the
spots move. The rod is unchanged: you fight each fish, and the big ones (blue shark, tuna, swordfish,
sunfish) only come to the rod.

## Playing it

1. **Find a shoal.** At the helm of any boat with a fish hold, shoals gather round about: gulls over
   dark, bubbling water. The nearest one you can net is marked SHOAL on the compass.
2. **Stop by it and press USE.** The net goes out and your character hauls it, again and again. Watch,
   look round, or put the phone down.
3. **Fish and XP come in.** Every 3.2 seconds a haul may bring one fish, later two, into her hold.
4. **Move on.** After about two to four minutes the fish leave. The birds go up and the net comes in.
5. **Take her home** when the hold is full: to the company's yard, a Boatejo or the Fiŝmerkato.

USE takes the net in early; so does the throttle or the wheel. JUMP goes over the side. Alongside a quay
USE steps ashore, as before.

## The levels

One skill, Fishing, 1 to 50 (`src/game/nets/Nets.cpp`). Kept in the slot's `.career.nets`.

| Level | Opens |
|---|---|
| 1 | shore waters: haringo, sardino |
| 5 / 8 | skombro / angilo |
| 10 | the open sea (120 m off the land) |
| 12 / 15 | orbremo / moruo |
| 20 / 25 | polpo / marlupo |
| 30 | the deep sea (400 m off) |
| 32 / 40 | barakudo / diablofiŝo |

A haul succeeds 45% of the time at level 1 and 85% at 50; a second fish comes 0% to 30% of the time.
What swims where, and when, is the rod's own table (`fishing::weights`).

A trawler's 80 crates by day, measured by running the rules (40 holds each, hauling only, no sailing).
Kronoj are the Fiŝmerkato's price; the company's crew get 30% of it, an owner with their own boat 70%.

| Level, water | Minutes | Sells for | 30% | 70% |
|---|---|---|---|---|
| 1, shore | 9.5 | 686 | 206 | 480 |
| 10, open sea | 8.0 | 1203 | 361 | 842 |
| 15, open sea | 7.1 | 2299 | 690 | 1609 |
| 30, deep sea | 5.3 | 2547 | 764 | 1783 |
| 50, deep sea | 2.6 | 2647 | 794 | 1853 |

For scale, a Verda Transporto trip pays 180 kr and 120 kr a kilometre.

## Files

- `include/outland/game/nets/Nets.hpp`, `src/game/nets/Nets.cpp`: the rules. No drawing, input or world.
- `NetsDraw.hpp`, `NetsDraw.cpp`: the gulls, the bubbles, the net. Nothing allocated per frame.
- `assets/nets/bag.glb`, `buoy.glb`: original, made by `tools/fish_yards_build.py` (`--check` compares).
- `tests/unit/nets/test_nets.cpp`: levels, save, what is netted where, shoals, hauling, a full hold.

Shared files: `Renderer.cpp` (state, prompt, USE, the rail, load and save, drawing, HUD, compass),
`SkeletalGait` (`BodyPlay::Haul`), `Company.cpp` (one line the boss says), `CMakeLists.txt`.

## Trying it

`OUTLAND_DEV_BOAT=boat_trawler OUTLAND_DEV_BOAT_AT=300,2420,0` puts you at a helm at sea.
`OUTLAND_DEV_SHOAL=90` keeps a shoal beside the boat, each for 90 s. `OUTLAND_DEV_NETS=12` starts at that level.

## Not done

- Not tried on a phone, only with the phone's buttons on a PC.
- No sound of its own (gulls, the winch).
- Shoals are the player's own: in a LAN game others do not see them.
