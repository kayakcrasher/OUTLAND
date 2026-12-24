# La longa vojo: the first mission

**Status: implemented** (campaign only, with Fora Haveno built).

The towboat's skipper has six boxes of fish on ice for *Vilaĝa Vendejo*, the shop in Fajrejo: 3.6 km
of dirt road over the highlands' edge, in the pickup on loan. It shows how driving, the little map
and the big map work, and leaves the player where the rest of Verda begins.

## How it plays
1. **Asked.** Once the player has the house, talking to the skipper brings up the favour (a gold mark
   on the compass within 300 m says so). USE at the last line takes it; walking off is a no, and
   it can be asked again at any time. Older saves have it too.
2. **To the pickup.** The boxes are in the back. If the pickup is far off or wrecked, it is at the house again,
   mended. A goal line, a gold mark and a word on the map button.
3. **The drive.** The road to the shop is a gold line on the little map and the big one, found again
   after a detour. Three short lessons, one at a time: the gold line, the map (not if it has been
   opened), braking before bends. The skipper rings twice: out of town, and near the top.
4. **The boxes.** Every 9 points of damage to the pickup lose one; the last always gets there.
   Wreck the pickup and the skipper rings, is marked on the map, and asks again on the quay, in other words.
5. **The shop.** Pull up within 42 m, get out, talk to the shopkeeper (*Vendisto*, unnamed) from up to 10 m. It pays 100 kr a
   box, counts as one of chapter 1's three jobs, and the shopkeeper points on to Sovaĝejo and Roka.
6. **Afterwards** the skipper has a word of thanks.

## Files
- Added: `include/outland/game/campaign/LongRoad.hpp`, `src/game/campaign/LongRoad.cpp` (rules and
  words, no drawing), `tests/unit/campaign/test_long_road.cpp`, this file.
- `Campaign.hpp/.cpp`: `Story::tell` (words from anybody, heard to the end, or with a favour asked at the
  last line), `Who::Shopkeeper`, and `road=step,boxes` in the save. `loan_at` in the save is where the
  pickup stands, its state and its fuel: it is a spawned vehicle, so it has to be put back.
- `wayfinder/Hud`, `MapScreen`: an optional road to draw in gold.
- `Renderer.cpp`: the hooks: the shopkeeper, the route, the boxes in the bed (our own `cool_box.glb`),
  prompts, goal, compass marks and pay. The phone strip moves up under the goal at the wheel.
- `culture/Signage.cpp`: the country store's name is on the board made for it; the porch roof hid it.

## Test
`ctest --test-dir build -R "long_road|campaign"`. In the game (dev tools): `OUTLAND_DEV_SLOT=1
OUTLAND_DEV_ROAD=1200` starts on the job, beside the pickup, that many metres along the road.

Played through from a new game on 2026-12-24 on a PC with real keys: the film, the quay, the whole road,
the hand-over, leaving and coming back half way, and a wreck and a second try. What broke is BUG-022 to
BUG-029, BUG-032 and BUG-033 in the [bug log](BUGS.md).

## Known limitations
- Not tried on a phone. The skipper's calls are text, without a voice.
- The road is found by the game's road graph, built when the job is taken or loaded: a short pause (half a
  second in a debug build on a desktop).

## Open questions
- Names for the skipper and the shopkeeper are the maintainer's to give.
