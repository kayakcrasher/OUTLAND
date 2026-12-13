# Battle-royale feel: performance, gunplay, controls, driving

This round tuned Outland toward how PUBG plays. It was built from how that game behaves, not from its code: PUBG's code is proprietary and wasn't decompiled.

## Performance

Measured in the software-rendered desktop build (a stand-in for a weak phone GPU). Turn on `OUTLAND_PERF=1` to see the timing panel and a log line every two seconds.

| Mode | Before | After |
|---|---|---|
| Explore downtown | 40 fps | ~50 fps |
| Battle Royale | ~26 fps (bots alone 20–25 ms a frame) | ~45 fps (bots 1–2 ms) |

- **Dynamic resolution:** the 3D world draws into a scaled render target and is stretched to the screen; the HUD stays at full resolution.
  - The scale lowers when frames are slower than about 50 fps and the GPU is the bottleneck. It rises again above about 58 fps.
  - `OUTLAND_RENDER_SCALE=0.6` fixes the scale (allowed range 0.35–1).
- **4× MSAA is off by default.** On phones it multiplies the pixel work of every frame. `OUTLAND_MSAA=1` turns it back on.
- **Static meshes:** procedural houses, street trees, roads and the Esperanto signs are recorded once into GPU meshes (`engine::GeometryRecorder`, `engine::StaticWorld`). Before, they were rebuilt vertex by vertex every frame.
  - New recordings are capped at 6 per frame, so arriving somewhere new never stalls.
  - The map builder still draws them directly while editing.
- **Round joints on country and town roads.** These roads are chains of short straight pieces, and each piece was a plain rectangle, so every bend left a notch of grass on its outside corner and zig-zags showed a sawtooth. Where two dirt, gravel or asphalt roads meet end to end at an angle, a terrain-following disc is drawn a centimetre under the ribbons (`world::geometry::road`'s `joints`, found once in `StaticWorld::index`), so it only shows in the gap.
- **Collision index:** `WorldCollision` keeps a 16 m spatial index of static assets. Walking, driving and bot queries now test nearby assets instead of all ~1,700.
  - Vehicles are checked separately because they move.
  - The index rebuilds when assets are added or removed. Map-builder edits call `WorldCollision::invalidate_index()`.
- **Bots:** looking for a flanking spot used to simulate a full collision walk to each candidate; that was 81% of bot time. Now a bot only checks whether the spot is standable and visible, and searches at most every 1.5 s.

## Gunplay

- **Recoil moves your aim.** Each shot lifts `player.pitch` and kicks it sideways at random. The climb grows through a spray (+7% per shot for the rifle, up to 10 shots), and you pull it down.
  - When you let go, about 55% of the climb settles back by itself.
  - Crouching reduces recoil by 20%. Moving and jumping make it worse.
- **Spread:**
  - Hip fire is wide and blooms as you keep shooting.
  - Aimed fire is tight, and the first aimed shot is near perfect.
  - Moving and being in the air widen both.
- **Aiming down sights zooms per weapon:** rifle 46° field of view, pistol 55°. Look sensitivity slows in proportion to the zoom.
- **Damage zones:** heads ×2.35 (rifle) or ×2.1 (pistol), legs ×0.9. Bots use the same zones.
- **Weapon stats:**

  | Weapon | Damage | Fire rate | Muzzle velocity | Magazine |
  |---|---|---|---|---|
  | VR30 rifle | 41 (three body hits kill an unarmoured player) | 700 rounds/min | 880 m/s | 30 |
  | V9 pistol | 35 | semi-automatic, 0.135 s between shots | 380 m/s | 15 |

  Bullet drop and travel time were already simulated.
- **Fire mode:** the AUTO/SINGLE button (keyboard **B**) switches automatic weapons between full-auto and single shots.

## Controls

- **Left FIRE button** above the movement stick: the left thumb fires while the right thumb keeps aiming.
- **Aim button:** a tap toggles aiming down sights, a hold aims only while held. Sprinting drops the sights.

## Driving

| Control | Touch | Keyboard |
|---|---|---|
| Handbrake | JUMP | Space |
| Boost | SPRINT | Shift |
| Parking brake | CROUCH | — |
| Horn | — | H |

- **Drift:** the car's velocity lags its heading, and tyre grip pulls the two back together. The handbrake almost removes rear grip and swings the tail round.
- **Engine:** strong pull off the line that tapers toward top speed, plus air drag.
  - Boost gives +45% pull and +12% top speed.
  - The hatchback tops out at 130 km/h, up from 100.
- **Crashes:** damage grows with impact speed, and a crash above about 50 km/h also hurts the driver.
- Residents' autopilot brakes with the foot brake, so it never drifts into pedestrians.

## Tests

- **`outland_combat_tests`:** recoil grows through a spray, crouching steadies it, fire-mode toggling, and the zone and zoom values. The tests also reflect the new damage, magazine and fire-rate numbers.
- **`outland_vehicle_tests`:** boost pulls harder, the handbrake produces several times more sideways slip, and a wall crash costs health and stops the car.
- **`outland_traffic_tests`** still checks that resident cars stop for someone in the road.

## Combat feedback, aim assist and grenades

`game::combat::CombatFeedback` (`src/game/combat/CombatFeedback.cpp`) holds what the player feels
in a fight; the renderer draws it in every mode, not only Battle Royale:

- **Damage numbers** float up from whatever the player hit. Pellets and bursts on one body merge
  into one number. Headshots are orange; the killing blow is red with an X.
- **Kills** put a red cross over the crosshair, labelled ELIMINATED, then DOUBLE KILL, TRIPLE KILL
  or RAMPAGE for kills within 4 s of each other.
- **Being hurt** by anything flashes the screen edges red and shakes the camera. That covers bot
  and police shots, zombie bites, grenades, crashes and the zone. When there is an attacker, an
  arrow points to it. Under 30% health, the edges pulse.

**Touch aim assist** applies only when a touch screen is in use. With a hostile near the crosshair
(within 7° from the hip, 4° aimed, plus their body width), the look slows to 55%. While aiming or
firing, the sight drifts onto their chest. Walls hide targets from the assist. Hostiles are Battle
Royale bots, hostile and creature pools (zombies), and police who are chasing you.

**Frag grenades** (`src/game/combat/Grenades.cpp`):
- **Throwing:** G, or the NADE button between AIM and the look pad. A level lob lands about 25 m
  away; grenades bounce off the ground and walls.
- **Blast:** 2.8 s fuse. Lethal (160 damage) within 2.5 m, falling to nothing at 8.5 m. Walls
  shield people from the blast, and it hurts the player too, unless they are in a vehicle.
- **Targets:** it damages bots, residents (a crime if seen), police, zombies and cars, and bots
  hear it.
- **Supply:** grenades are a bag item, `frag_grenade` (stacks of 6; the model comes from
  `tools/generate_grenade_model.py`). The NADES count is the bag's, and each throw takes one from
  it.
  - A new bag starts with 2. Battle Royale starts a new bag every match; Explore and Zombie
    Survival keep their saved bags.
  - Loot: weapons caches (1-2), general loot, and zombie-mode camps.
  - Shops: general stores sell them at 45 kronoj (they buy them back at 18; 6 in stock).
  - The Dev Lab has 99.

Bots are less accurate past 40 m: their aim cone widens by 1/80 per metre beyond that. Bot and
police guns flash as they fire.

## Sights
Guns start on iron sights (the rifle's holographic sight and the SMG's red dot are no longer built
in); the sniper keeps its own fixed scope. Three optics are bag items (`utility`, stacks of 3),
found in weapons caches (red dot weight 8, 2x 6, 4x 3) and now and then in general loot, and sold
at general stores (red dot 60, 2x 90, 4x 150 kronoj):

| Optic | Fits | Aiming |
|---|---|---|
| Red dot | every gun but the sniper | the gun's own aim zoom, a red dot in an open reflex window |
| 2x scope | rifle, SMG, shotgun | 2x the hip view (38.6° FOV), a red dot inside a red ring |
| 4x scope | rifle, SMG | 4x (19.9° FOV), an illuminated chevron with 200–500 m drop marks |

Each copy in the bag can sit on one gun. A newly found optic goes on the held gun if it still wears
irons, else on another gun that does (as battle royales attach a pickup to an empty slot). X on a
keyboard, or the SIGHT button (between BAG and VIEW, labelled IRON, DOT, 2X or 4X), cycles the held
gun through the optics it fits and the bag holds. Selling or dropping an optic takes it off its
gun. Scopes are viewed through, filling the screen like the sniper's; the gun model shows the
mounted optic on its rail. Look speed while aiming scales with the zoom. The Dev Lab has every
optic. Logic: `game/combat/Sights` (tested by `outland_sight_tests`); models: `tools/generate_sight_models.py`.

## Bots on the road
Once every bot has parachuted down (see `docs/battle-royale-drop.md`), up to seven that landed
within 140 m of a running car take it (`game::ai::BotDrivers`) and drive the roads in toward the
zone (a road-graph route to a point well inside the circle, wherever it is), at up to ~60 km/h on
the straight and slower on bends, backing off when stuck. A driver gets out and fights on foot
when it arrives, when the player is within 55 m and in sight, after four failed tries at getting
unstuck, or after four minutes. While driving a bot is *mounted*: it does not think or shoot,
other bots cannot hit it, its body is hidden and its car takes the bullets - shots through the
windows (or into the cabin) hurt the driver, and a wrecked car throws it out hurt. The car is
handed back at the end of the match.

## The zone (the ring of death)
The zone closes in **seven phases**, as in PUBG (`CircleRules::phases`, `ModeSession::zone()`).
Each phase **waits** - the next circle is already marked, a white dashed ring standing on the
ground and a white ring on the map - then the wall **closes** on it, its centre and radius moving
together. Every next circle lies wholly inside the current one, at a random spot on land
(`ModeSession::plan_circles`, seeded per match), so the end can be anywhere on Verda, not always
the capital. The last circle closes to nothing.

| Phase | Wait | Closing | Closes to | Gas damage |
|---|---|---|---|---|
| 1 | 2:00 (the helicopters fly) | 1:30 | 1300 m | 1 HP/s |
| 2 | 1:15 | 1:10 | 750 m | 2 HP/s |
| 3 | 1:00 | 0:55 | 420 m | 4 HP/s |
| 4 | 0:50 | 0:45 | 220 m | 6 HP/s |
| 5 | 0:40 | 0:35 | 100 m | 9 HP/s |
| 6 | 0:30 | 0:30 | 35 m | 13 HP/s |
| 7 | 0:30 | 0:40 | 0 m | 18 HP/s |

The wall (`game::draw_zone_wall`) is a curtain of light 320 m tall, so it is seen from the
helicopters: strong at the foot, a seething line above the ground, fading upward to a pale crest;
its streaks drift up it, and race when the wall is moving. It deepens from PUBG blue toward
violet as the phases go by. Only the stretch within ~1.1 km of the camera is drawn.

On screen: **PHASE n/7 - ZONE CLOSES IN m:ss** (orange **ZONE CLOSING** while it moves), how far
the next zone is (or **INSIDE THE NEXT ZONE**), a white arrow under the compass pointing the way
in with the distance, and a banner and a warning tone when a new circle is marked, when the wall
starts to move and at the final zone. Outside the wall the whole view goes blue (deeper as the
damage rises), the screen edges pulse, and "OUTSIDE THE ZONE - n m TO SAFETY - n HP/s" shows;
the warning pulse sounds every second. Bots run for the next circle before the wall reaches them
(`BattleRoyaleBots::apply_circle`). Dev: `OUTLAND_DEV_ZONE=<metres>` starts the circle smaller.

## Loot
- **Rarity**: common (white), uncommon (green: pistol, rifle, red dot, grenades, bandages),
  rare (blue: SMG, shotgun, 2x, light vest, antibiotics, backpack) and epic (purple: sniper, 4x,
  plate carrier) - `rarity_of`. Anything better than common glows in a ring of its colour, turns
  and bobs; rare and epic finds send up a beam seen from 140 m. The pickup prompt shows the tier.
- **Loot in buildings**: every enterable building (kit buildings, procedural and model houses,
  Main Street rows) has a loot spot on its ground floor - 55% general, 20% medical, 25% weapons;
  541 loot spots on the island, up from 43. Pickups are capped at 4096.
- **Battle Royale's own loot** (`LootMode::Royale`, the `royale` rows of `loot_tables.tsv`): more
  finds at every spot (4 in general and weapons caches, 3 in medical and camp), mostly guns,
  ammunition, meds, grenades, armour and optics - no tents or cooking pots. **Every gun lies with
  a stack of its own ammunition beside it** (two magazines' worth). Explore
  keep their tables.
- **Real sizes**: each item's `size` in `items.tsv` is its longest side in metres and the model is
  scaled uniformly to it (`pickup_unit_scale`). Items used to be scaled by height, so anything
  flat or long came out giant - a vest lay 4.8 x 7.4 m on the ground, a lantern 1.7 m long,
  matches 0.9 m. A few oversized furniture models (fridge, beds, bathtub, toilet) were brought
  down to real size too. `tools/audit_loot_assets.py` (CTest) fails on any item over its
  category's limit.
- **Fallen bots drop their kit**: their gun (loaded), two magazines of ammo, and sometimes
  bandages, a vest or a grenade.
- **Armour**: a light vest (armour I, 30% less damage) and a plate carrier (armour II, 45%) from
  weapons caches, general loot, bots and stores (120 / 260 kronoj). The best vest in the bag
  soaks bullets, blasts and bites (not the zone or crashes); the HUD shows ARMOUR I / II.
  Models: `tools/generate_armour_models.py`.

## Supply drops

Each new circle from phase 1 to phase 5 brings one supply drop (`game::royale::SupplyDrops`).
It is announced as it leaves the plane with a banner and the zone horn. It is placed well inside
the next circle, on land, released 240 m up, and comes down on a red chute at 8 m/s, about half a
minute. It shows on the compass as SUPPLY DROP (FALLING), and then as SUPPLY DROP.

When it lands it spills a crate's worth of top loot around itself (`crate_loot`), and red smoke and
a beam rise over it until someone has been at it. There are four crates, picked by the match seed:

- a sniper with a 4x scope;
- an LMG with 120 rounds;
- a marksman rifle;
- a rocket launcher with an auto shotgun.

Every crate also holds a heavy vest, healing and grenades. The four nearest bots within 380 m
make for it (`BattleRoyaleBots::lure`), so a crate is a fight as often as it is a gift. Drops are
offline only: in a LAN match every crate would have to be agreed between the players.

Dev: `OUTLAND_DEV_SUPPLY=1` drops one near the player at the start of a match.

## Medals, XP and the record

Kills in a match earn medals (`game::royale::MatchTally`), called out at the top of the screen
with their XP:

| Medal | When | XP |
|---|---|---|
| FIRST BLOOD | the first kill of the match | 150 |
| DOUBLE / TRIPLE KILL | a second or third kill within 4.5 s | 100 / 200 |
| UNSTOPPABLE | a fourth or more within 4.5 s | 300 |
| SHARPSHOOTER | a kill at 150 m or more | 150 |
| CLOSE CALL | a kill on 20 HP or less | 100 |
| RAMPAGE | 5 kills | 250 |
| ONE-PERSON ARMY | 10 kills | 500 |

When the match ends, `Record::add` turns placement, kills, survival time and medals into XP.
`Record::add` also updates the record, which is kept next to the Battle Royale loot profile
as `battle_royale.loot.record`. The record holds:

- level, with each level 250 XP longer than the last;
- matches, wins and top tens;
- total and best kills;
- the longest kill.

The result screen shows, under its buttons:

- the medals;
- the XP lines;
- any new bests;
- the level bar;
- the record line.

## Daily challenges

Every day brings three challenges (`game::royale::Progression`, test `outland_royale_tests`).
They are the same for everyone that day and are picked from the local date: one easy, one middling,
one hard, never the same kind twice. They come from this pool, each in three sizes:

- kills: any gun, a shotgun, a pistol, a rifle;
- long shots of 100 m or more;
- double kills or better;
- medals;
- supply drops looted;
- top-10 finishes and wins;
- minutes survived in one match;
- kilometres driven.

Progress builds over the day's offline matches. A challenge completed pays its XP into the record
at once, shown at the top of the screen as `CHALLENGE  ...` and listed on the result screen. A new
day starts three new challenges.

## The locker

Levels unlock cosmetics, worn in Battle Royale and chosen in the **LOCKER**. The home screen has a
Battle Royale panel on the right with the level, the day's challenges and the next unlock, and the
locker opens from it.

| Level | Unlock |
| --- | --- |
| 2 | Vakera ĉapelo (the Vakeroj's cattleman hat) |
| 3 | Ruĝa: a red parachute |
| 4 | Stilo 07 (street clothes) |
| 5 | Kampanja ĉapelo (the patrol's campaign hat) |
| 6 | Ora: a gold parachute |
| 7 | Protekta kostumo (the hazmat suit) |
| 8 | Kasko (a combat helmet) |
| 10 | Nokta: a night-black parachute |
| 11 | Stilo 12 (street clothes) |
| 12 | Ĉefa kaskedo (the Chief's cap) |
| 14 | Ĉiela: a sky-blue parachute |
| 15 | Kostumo de la Verda Mano (the Green Hand's suit) |
| 20 | Ĉielarka: a rainbow parachute |

How each is worn:

- **Parachutes:** the player's own chute is a copy of the model with its green panels repainted.
  Everyone else's stays green.
- **Hats and outfits:** worn on the ground and in the dive.
- **Level-ups:** the result screen names whatever a level-up unlocked.

The challenges and the loadout are saved beside the record as `battle_royale.loot.progress`.
