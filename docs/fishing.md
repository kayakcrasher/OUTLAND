# Fiŝkaptado: fishing from the shore

Status: **step 1 (shore fishing) built**. Step 2 (boats, water physics) is built too: see
`docs/boats.md`. Step 3 (the fishing career) is planned in `docs/road-to-playable.md`.

## Playing it
1. **Get a rod.** Buy one at the **Chandlery** on Kajstrato in Suda Haveno (the west end of the
   harbour row). It also sells **bait** (worms) and a **cool box** (a bag with 8 more slots).
   - Rod: 120 kr.
   - Bait: 4 kr each.
   - Cool box: 60 kr.
2. **Face the water and press USE.** You have to stand at the edge: on a quay, a jetty, the
   breakwater, rocks or a beach, with open water 4–30 m ahead. USE again, walking off or jumping
   puts the rod away.
3. **Cast.** Hold FIRE to wind up; the bar shows how far the cast will go (6–28 m). Let go to
   throw. If it lands on dry ground, try again facing the water.
4. **Wait.** Bait brings a bite in 3–9 s; without bait it takes 6–16 s and the fish run smaller.
   Each cast spends one bait.
5. **Strike.** When the float dips ("STRIKE!" and a buzz on a phone), press FIRE within a second.
   Too slow and it steals the bait.
6. **The fight.** Hold FIRE to reel. The bar shows the line's tension:
   - In the red for a moment, the line snaps. Let go when the fish runs.
   - Grey means it's slack. Slack too long, or the fish runs out all the line, and it throws the
     hook. Reel again when it tires.
   - Bigger fish of a kind pull harder.
7. **Landed.** The fish goes in the bag, with its weight. A fish in the top tenth of its kind's
   sizes is a **trophy**.

## Selling and eating
Sell the catch at the **Fiŝmerkato** on the Suda Haveno quay. Fish are food, so you can eat them
from the bag. Cooking at home is not built yet.

| Fish | English | Weight | Sells for |
|---|---|---|---|
| Skombro | mackerel | 0.2–1.6 kg | 18 kr |
| Haringo | herring | 0.1–0.7 kg | 10 kr |
| Moruo | cod | 0.8–14 kg | 45 kr |
| Angilo | eel | 0.3–4 kg | 30 kr |

Omaro (lobster) comes later, from pots, with the boats.

## What bites where
The odds are in percent, in the order skombro / haringo / moruo / angilo. Night is 20:00 to 06:00.

| Water | Day | Night |
|---|---|---|
| Harbour (Suda Haveno's quays and jetties, Porto Luma's fishers' jetty) | 50 / 38 / 12 / 0 | 25 / 25 / 15 / 35 |
| Rocks (the Suda breakwater, or casting from more than 6 m up) | 20 / 10 / 70 / 0 | 10 / 5 / 55 / 30 |
| Beach (anywhere else) | 45 / 50 / 5 / 0 | 30 / 35 / 10 / 25 |

## Code
- `include/outland/game/fishing/Fishing.hpp` and `src/game/fishing/Fishing.cpp` hold the rules
  only: species, odds, and the round (`Session`) from rod out through cast, bite, fight and
  landing.
  - It has no drawing or input of its own: the renderer feeds it FIRE and the hour, checks where
    the float landed, and draws what it reports (rod angle and bend, float, line out, tension).
  - `Journal` keeps the counts and best weights.
- `tests/unit/fishing/test_fishing.cpp`:
  - The odds.
  - A scripted angler who lands most fish.
  - A greedy one whose line snaps.
  - Slack lines that lose fish.
  - The journal's save format.
- The body: `characters::BodyHold::Rod` in `SkeletalGait`.
  - `aim_pitch` is the rod's angle.
  - The right hand holds the reel seat. The left hand holds the butt, or turns the reel handle
    while reeling (`BodyPose::reeling`, `reel`).
- Drawing happens in `Renderer.cpp` (`draw_fishing_gear`):
  - The rod is a tapered blank that bends toward the pull, with a cork handle and a reel.
  - The line sags.
  - The float is red over white, with rings on the water.
  - The landed fish hangs from the hook.
- Models: `tools/generate_fishing_models.py` writes `assets/verda/fishing/*.glb` (the four fish,
  rod, bait tin and cool box).
- Shops: in `Economy.cpp`, a `fish_market` place is the Fiŝmerkato, and the westmost general shop
  on the harbour row is the Chandlery. The offers are in `assets/verda/economy/offers.tsv`.

## Not yet
- The journal is kept for the session only; it isn't saved.
- No touch-specific controls are needed: FIRE and USE are already on the touch HUD.
- Fish don't show in the water. The float and the fight carry it.
