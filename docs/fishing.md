# Fiŝkaptado: fishing from the shore and from a boat

Status: **step 1 (shore fishing) built; fishing from a boat, the open and deep sea, and ten new
fish built** (the foundation: playable, to be tuned from play). Step 1 was shore fishing. Step 2 (boats, water physics) is built too: see
`docs/boats.md`. Step 3 (the fishing career) is planned in `docs/road-to-playable.md`.

## Playing it
1. **Get a rod.** Buy one at the **Chandlery** on Kajstrato in Suda Haveno (the west end of the
   harbour row). It also sells **bait** (worms) and a **cool box** (a bag with 8 more slots).
   - Rod: 120 kr.
   - Bait: 4 kr each.
   - Cool box: 60 kr.
2. **Take the rod out.** It's a slot in the weapon cycle: press **GUN** (touch) or **Q** to go
   through your guns, then the **fishing rod**, then empty hands. With the rod in hand, the weapon
   readout says FISHING ROD and how much bait you have. You can also press **USE** facing the water
   from a quay's, a jetty's or a beach's edge. Cycling on (GUN / Q) puts it away.
   - On touch, the right-hand trigger reads **CAST**. It only fishes: sliding your thumb on it
     doesn't turn the view (swipe elsewhere to look), so looking round can't cast, strike or reel by
     accident. The left trigger goes while the rod is out.
   - The rod works wherever you face. A cast that lands on dry ground says so and spends no bait.
   - Walking off or jumping with the line out reels it in; the rod stays in your hand.
3. **Cast.** Hold FIRE to wind up; the bar shows how far the cast will go (9.3–28 m).
   Teal means water. If the bar turns coral, turn towards water before releasing FIRE.
   When fishing from a boat, use the camera to aim.
4. **Wait.** Bait brings a bite in 3–9 s; without bait it takes 6–16 s and the fish run smaller.
   Only a cast that lands in water spends bait.
5. **Strike.** When the float dips ("STRIKE!" and a buzz on a phone), press FIRE within a second.
   A gold bar counts down the time left to strike.
6. **The fight.** Hold FIRE to reel. The bar shows the line's tension:
   - In the red for a moment, the line snaps. Let go when the fish runs.
   - Grey means it's slack. Slack too long, or the fish runs out all the line, and it throws the
     hook. Reel again when it tires.
   - Bigger fish of a kind pull harder.
7. **Landed.** The fish goes in the bag, with its weight. A fish in the top tenth of its kind's
   sizes is a **trophy**.

## Fishing from a boat

On your own boat, take the rod out (GUN / Q, or **USE**) once she's stopped clear of the land: it
goes over the side. The prompt over the dial says so. (Select it while she's moving and it comes out as soon as she stops.)
On mobile, hold **STOP** until the boat settles, then tap **USE** in open water.
Hold **ROD** to wind up, release to cast, tap at the bite and hold to reel.
Tap **HELM** to put the rod away or **SWIM** to leave the boat.
On a controller use the right bumper for the rod. The triggers still drive.
While the rod is out the boat slows to rest. Steering or using a pedal returns
you to the helm. On shore, face the water with a rod in your bag to reveal **USE**.

1. **Take a boat out** (`docs/boats.md`) with a rod in the bag, and **stop** her clear of the
   land (not alongside a quay or a beach: there USE still steps ashore).
2. **USE** takes the rod out. You stand at her rail: the trawler's afterdeck, the dinghy forward
   of the helm seat, the rowing boat between the thwarts. You're still her skipper.
3. **Turn the view** toward the side to fish. The cast goes where you look, and you move to that
   rail. Then it's the same as from the shore: wind up, cast, wait, strike, fight.
4. **USE** puts the rod away (back at the helm). **Throttle or steering** puts it away too, and
   she's under way. **JUMP** goes over the side.

### The fish hold
Every boat has a hold. Fish you catch from a boat go into **her hold** first, and into your bag
only when the hold is full. "Fish hold 12 / 80" shows over the line while you're fishing from her.

| Boat | Hold (crates) |
|---|---|
| Verda Remboato (rowing boat) | 8 |
| Verda Motorboato (motor dinghy) | 20 |
| Verda Fiŝŝipo (trawler) | 80 |

A fish takes one crate. Monkfish take 3, tuna, swordfish and sharks 6, and the sunfish 10. A
trawler holds a dozen tuna; a dinghy, three. The big game (the monkfish up) never goes in the bag:
if the hold is full, it goes back.

**Selling the catch:** bring her into a slip at any Boatejo and go to the kiosk. "Sell your
catch" sells the holds of all your boats lying in that marina's slips, at the Fiŝmerkato's
prices. If your catch is in a boat lying somewhere else, the kiosk says so.

Where the float lands decides the water:
- **Near the land** (within 120 m): the shore's water, the same as fishing from a quay or a beach.
- **The open sea** (120–400 m from the nearest land): barracuda and monkfish join the cod and
  mackerel, and a rare blue shark. The reel holds 90 m of line.
- **The deep sea** (more than 400 m out): the big game. Tuna, swordfish, blue sharks and, rarely,
  an ocean sunfish. The reel holds 160 m. (Verda's sea floor is level, so it's the distance from
  land that counts, not the depth.)

### Big fish
Big-game fish (the monkfish up) fight differently. "Something BIG!" says when one is on.
- They're hooked deep: there's 30–60 m of line to win back.
- Their runs take line fast, and they **surge** as a run starts. Let go of FIRE when the bar
  jumps, or the line snaps sooner than with a small fish.
- They **tire**: the longer the fight, the shorter their runs and the longer their rests. Reel
  while it rests.
- A careful fight takes about 1–2 minutes. A run's pull builds over its first 0.7 s
  (`surge_time`), so letting go within about half a second of the bar jumping saves the line
  (BUG-074). Never letting go lands none.

## Selling and eating
Sell the catch at the **Fiŝmerkato** on the Suda Haveno quay. Fish are food, so you can eat them
from the bag. Cooking at home is not built yet.

The Esperanto names are what players see. The newer ones are playful: Marlupo is "sea wolf",
Orbremo "gold bream", Diablofiŝo "devil fish", Sunfiŝo "sun fish". The player approved them.

| Fish | English | Where | Weight | Sells for |
|---|---|---|---|---|
| Skombro | mackerel | everywhere | 0.2–1.6 kg | 18 kr |
| Haringo | herring | harbour, beach | 0.1–0.7 kg | 10 kr |
| Moruo | cod | rocks, the open sea | 0.8–14 kg | 45 kr |
| Angilo | eel | night, inshore | 0.3–4 kg | 30 kr |
| Sardino | sardine | harbour, beach | 0.03–0.15 kg | 6 kr |
| Marlupo | sea bass | rocks, beach, open sea | 0.4–9 kg | 60 kr |
| Orbremo | gilt-head bream | harbour, rocks | 0.2–4 kg | 50 kr |
| Polpo | octopus | rocks (more at night) | 0.5–10 kg | 55 kr |
| Barakudo | barracuda | open and deep sea | 1–12 kg | 50 kr |
| Diablofiŝo | monkfish | open and deep sea | 2–40 kg | 80 kr |
| Bluŝarko | blue shark | deep sea (rare in the open) | 20–150 kg | 160 kr |
| Tinuso | bluefin tuna | deep sea | 15–300 kg | 450 kr |
| Glavfiŝo | swordfish | deep sea (more at night) | 25–250 kg | 380 kr |
| Sunfiŝo | ocean sunfish | deep sea, rare | 80–900 kg | 250 kr |

A fish out of a hold sells by its weight: 75% of the market's price for the smallest of its kind, 150% for
the biggest (`waterfront::price`). Big fish take one slot in the bag each, like any item. The journal and the
holds of your own boats are kept in the save.

Omaro (lobster) comes later, from pots, with the boats.

## What bites where
The odds are in percent, in the order skombro / haringo / moruo / angilo / sardino / marlupo /
orbremo / polpo / barakudo / diablofiŝo / bluŝarko / tinuso / glavfiŝo / sunfiŝo. Night is 20:00
to 06:00.

| Water | Day | Night |
|---|---|---|
| Harbour (Suda Haveno's quays and jetties, Porto Luma's fishers' jetty) | 38/26/8/0/15/3/10/0/0/0/0/0/0/0 | 20/18/10/30/6/6/6/4/0/0/0/0/0/0 |
| Rocks (the Suda breakwater, or casting from more than 6 m up) | 16/6/48/0/0/14/10/6/0/0/0/0/0/0 | 8/4/38/22/0/10/4/14/0/0/0/0/0/0 |
| Beach (anywhere else inshore) | 36/34/4/0/16/8/2/0/0/0/0/0/0/0 | 24/26/6/22/8/10/2/2/0/0/0/0/0/0 |
| Open sea (from a boat, 120–400 m out) | 24/6/22/0/4/12/6/0/14/10/2/0/0/0 | 14/4/22/10/2/12/2/6/12/12/4/0/0/0 |
| Deep sea (from a boat, past 400 m) | 10/0/12/0/0/0/0/0/14/12/18/20/10/4 | 6/0/12/4/0/0/0/0/10/12/20/14/20/2 |

## Code
- `include/outland/game/fishing/Fishing.hpp` and `src/game/fishing/Fishing.cpp` hold the rules
  only: species, odds, and the round (`Session`) from rod out through cast, bite, fight and
  landing.
  - It has no drawing or input of its own: the renderer feeds it FIRE and the hour, checks where
    the float landed, and draws what it reports (rod angle and bend, float, line out, tension).
  - `Journal` keeps the counts and best weights. It reads an old save's four-fish journal.
  - `SpeciesInfo::heavy` marks the big game; `Session::tired()` is how spent the fish is.
  - New species go at the end of `Species`: the journal and the items keep their order.
- `tests/unit/fishing/test_fishing.cpp`:
  - The odds.
  - A scripted angler who lands most fish.
  - A greedy one whose line snaps.
  - Slack lines that lose fish.
  - The journal's save format, and an old save's.
  - The deep sea: big game bites there and nowhere inshore; a careful angler lands most of it
    after a long fight.
- The body: `characters::BodyHold::Rod` in `SkeletalGait`.
  - `aim_pitch` is the rod's angle.
  - The right hand holds the reel seat. The left hand holds the butt, or turns the reel handle
    while reeling (`BodyPose::reeling`, `reel`).
- Drawing happens in `Renderer.cpp` (`draw_fishing_gear`):
  - The rod is a tapered blank that bends toward the pull, with a cork handle and a reel.
  - The line sags.
  - The float is red over white, with rings on the water.
  - The landed fish hangs from the hook.
- Models: `tools/generate_fishing_models.py` writes `assets/verda/fishing/*.glb` (the fourteen
  fish, rod, bait tin and cool box), each after the real animal: the tuna's yellow finlets and
  sickle tail, the swordfish's sword, the shark's long upper tail lobe, the monkfish's lure, the
  sunfish's cut-off back end, the octopus's eight arms.
- Fishing from a boat is in `Renderer.cpp` (`boat_fish`, `fish_sea_kind`, `fish_holds`). The
  hold sizes are `game::fishing::hold_room` and `hold_space`.
  `VehicleSystem::landing` says whether a stopped boat lies alongside something.
- Dev hooks: `OUTLAND_DEV_FISH=1` puts a rod and bait in the bag.
  `OUTLAND_DEV_BOAT=boat_trawler OUTLAND_DEV_BOAT_AT="190,2750,0"` puts you at her helm out at sea.
- Shops: in `Economy.cpp`, a `fish_market` place is the Fiŝmerkato, and the westmost general shop
  on the harbour row is the Chandlery. The offers are in `assets/verda/economy/offers.tsv`.

## Not yet
- No touch-specific controls are needed: FIRE and USE are already on the touch HUD.
- Fish don't show in the water. The float and the fight carry it.
- Big fish hang from the rod tip when landed, the same as small ones (no gaff or hauling aboard).
- A fish sold from the bag has no weight, so it goes for the base price.
- No coast guard, fishing licence or catch limits yet.
- The hold of a boat that is neither yours nor the company's is kept for the session only: land it before you quit.
