# OUTLAND Bug Log

Bugs reported by the player during playtesting. Other Claude sessions: read this
before working on a fix, and when you fix one, move it to **Fixed** with the
commit hash.

## Format

```
### BUG-### — Short title
- **Reported:** YYYY-MM-DD
- **Version:** game version / build if known
- **Platform:** PC / Android / LAN etc.
- **Area:** system or location (e.g. vehicles, Battle Royale, harbour)
- **Severity:** crash / blocker / major / minor / cosmetic
- **What happens:** player's description
- **Expected:** what should happen
- **Repro steps:** if known
- **Notes:** suspected files, related docs, screenshots
- **Status:** open / in progress / fixed (commit)
```

> **Which code the build runs:** boats, marinas and the Suda Haveno harbour have been on `main`
> since 2026-12-19. BUG-001 to BUG-003 were filed against branch `claude/nifty-bell-8bcuw9`, so their
> file and line references point at that branch. BUG-004 on are filed against `main`.

## Open

### BUG-083 — The catch in the hold and the fish journal are lost when you quit (withdrawn)
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Status:** not a bug. `docs/fishing.md` said so, but `waterfront::Fishery` has kept both in the save since the waterfront work. The
  document is put right.

### BUG-103 — A shop's till is robbed from the middle of the room, not at its counter
- **Reported:** 2026-12-31 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (gang), shops
- **Severity:** major
- **What happens:** STORE ROBBERY says "USE at the counter", but at the counter of a bigger shop (a petrol station) USE opens the shop; the till
  only empties near the middle of the room, by the window.
- **Expected:** The till is where the cashier stands.
- **Notes:** Both robberies and the job's marker use the cashier's spot (`counters::tills`). Test: `outland_counters_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-31), not on `main` yet

### BUG-102 — Spraying the same spot again wastes a can and counts as another tag
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (gang)
- **Severity:** major
- **What happens:** Spray again where your own tag is: a can is gone, the screen says "Tagged" and nothing changes. TAG UP even counts it, so its
  five tags could be one spot five times.
- **Expected:** Told to find another stretch of wall, and the can kept.
- **Notes:** `Territory::tagged_by`. Test: `outland_territory_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-101 — EXTORTION's fight has no count and its marker stays at the gate
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (gang)
- **Severity:** minor
- **What happens:** The family won't pay and the job says to take down two of them, with no count, and a marker still at the gate behind you.
- **Expected:** "0 / 2 DOWN" and a marker where they are.
- **Notes:** The marker moves to the farmyard. Test: `outland_career_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-100 — TAKE TURF gives no spray cans and never shows how much hold is left
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (gang)
- **Severity:** major
- **What happens:** The job says to tag their walls and break their hold. A town takes 9 tags or 15 kills, the boss gives no cans (TAG UP
  does), and the hold is only shown for four seconds as you walk in. It feels like nothing is happening.
- **Expected:** The means to do it, and a count.
- **Notes:** Six cans come with the job, and its panel shows "THEIR HOLD 88" live. Test: `outland_career_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-099 — The police message says "Sxosea Patrolo"
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** HUD, police
- **Severity:** cosmetic
- **What happens:** On a contraband run the line under WANTED reads "the Sxosea Patrolo is out for it".
- **Expected:** "Ŝosea Patrolo".
- **Notes:** Text in raylib's own font is spelled in the X-system on purpose (`ui/HudText.hpp`), as that font has no Ŝ. This one line now
  uses the game's font instead; other places in the pixel font (the shop title "Fisxmerkato") still use the X-system. No automatic test.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-098 — The [E] prompt says "Talk to the trucker" but talks to the gang boss
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** HUD, careers
- **Severity:** minor
- **What happens:** With a trucker or the gun man beside a gang's boss or a man you could recruit, the prompt names one and USE goes to the other.
- **Expected:** The prompt says what USE does.
- **Notes:** The prompts now go in the order USE does. A message already read ("He's with you") no longer comes back at the next USE. No automatic
  test (it is in the game loop).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-097 — DRIVE-BY never says the driver can't shoot and needs a crew aboard
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers
- **Severity:** major
- **What happens:** "Drive past the Feraj Hundoj and hit 2 from the car": alone at the wheel nothing fires, and nothing says why.
- **Expected:** The job says what it takes.
- **Notes:** The job says to take some of the gang's men along (USE beside one): they shoot, you drive. Arrive alone and a line repeats it. A CONTRABAND RUN
  likewise says so when you arrive without a big rig or without its trailer. Test:
  `outland_career_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-096 — Two presses of USE at a rival boss swap your gang and wipe your respect
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers, gangs
- **Severity:** major
- **What happens:** A rival boss's menu opens on "Join". Choose it and you are in his gang at once: respect 0, and the old gang's crew still follows you.
- **Expected:** Asked to be sure, as when leaving a gang.
- **Notes:** The row says what it costs and opens ARE YOU SURE?; the old crew goes home. No automatic test (it is in the menus of the game loop).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-095 — A ringing phone takes the USE key while the screen says "Enter vehicle"
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** phone, vehicles, careers
- **Severity:** minor
- **What happens:** At a stopped rig with the prompt "[E] - Enter vehicle", USE answers a call instead, and then its next line, and the next.
- **Expected:** USE does what the prompt says.
- **Notes:** With a vehicle in reach USE gets in; the call goes on and can be answered at the wheel. No automatic test (it is in the game loop).
  Also at the wheel: once a call is answered USE gets out of the car again, instead of stepping through its lines. And at
  the till of the shop you were sent to rob, USE takes the till first.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-094 — A shop's till can be emptied from the street, through the wall
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers, STORE ROBBERY
- **Severity:** minor
- **What happens:** With a gun out beside the shop, "E - Empty the till" shows outside, and works.
- **Expected:** You have to go in.
- **Notes:** The counter must be in sight. No automatic test: it needs the shop's own walls.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-093 — ROB THE RIG: the rig drives through you as you reach its door
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers, freight
- **Severity:** major
- **What happens:** A rig stops for someone in the road ahead, but only from 4.5 m out: walk up to the cab and it sets off again, through you. Nothing in the
  job says how to stop it, and a pickup towing a boat is called "the supply rig".
- **Expected:** Stop it, open the door, drive off.
- **Notes:** It waits with the player at its bumper or cab. The job says to stand in the road, and names the pickup. Test: `outland_ranch_tests` (freight part).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-092 — The endgame's announcements run into the talk box and vanish against pale walls
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** HUD, the landing
- **Severity:** minor
- **What happens:** "RUSSIAN TROOPS HAVE COME ASHORE" lies on the phone call's box, and "RUSSIAN TROOPS HOLD 5 OF 5 TOWNS" can't be read against a white house.
- **Expected:** Both readable.
- **Notes:** The news stands clear above the talk box; the line at the top has a dark strip behind it.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-091 — A tag sprayed near a corner hangs in the air past the wall
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** gangs, TAG UP
- **Severity:** minor
- **What happens:** The tag is 1.9 m wide and centred where you aim, so by a corner a third of it floats beside the house.
- **Expected:** All of it on the wall.
- **Notes:** `mafia::fit_tag` slides it along the wall. Test: `outland_territory_tests`. (Tags and the prison photo drawn as black squares are only this
  repo's Linux raylib at `-O3`; at `-O2` they are right, and the Windows build doesn't have it.)
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-090 — A store robbery's till can be emptied twice, and its words overlap
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers, gang jobs
- **Severity:** minor
- **What happens:** The job empties the till and the prompt at once offers "Rob the till (your own work)" at the same counter. "The alarm went off - the police are on the way" runs under the job's panel. The panel still says "Rob the shop..." or "collect it in a car..." when the money or the goods are already aboard.
- **Expected:** One till, one take in ten minutes. Words that can be read, and that say what is left to do.
- **Notes:** Till and alarm line: `Renderer.cpp`, checked in play. The brief: `Career`, test in `outland_career_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-089 — Shot while being booked: YOU DIED on top of the prison card
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** the law
- **Severity:** major
- **What happens:** Arrested with armed people around, the player goes on being shot while the screen shows the ride and the booking card. They die, both screens show at once, and after respawning there is no sentence.
- **Expected:** In custody nobody can hurt them; the prison follows.
- **Notes:** `hurt_player` does nothing while `booking` runs. No unit test (in `Renderer.cpp`).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-088 — Promoted to Soldato, the gang's jobs stop and nothing says why
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers
- **Severity:** major
- **What happens:** From Soldato up the boss's jobs come only when you ask him. That was said once, at the promotion, and whatever
  was said in the same moment (a Payroll episode's closing) wrote over it. A job's pay line was lost the same way. So the phone just went quiet.
- **Expected:** Each line is read, and the player knows where the next job is.
- **Notes:** `Career::say`: the lines of a job's end follow one another. After every job a Soldato is told to ask the boss.
  Test: `outland_career_tests`. Dev: `OUTLAND_DEV_JOB="TAG UP"` picks which regular job comes.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-087 — The harbourmaster says "No boat?" to a boat owner
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** Boatejo Suda Haveno, Porto Luma
- **Severity:** trivial
- **What happens:** With your own trawler tied up in the slip, the first words are "No boat? La Fiŝkompanio is taking on hands and lends you one."
- **Expected:** The harbour's ordinary greeting.
- **Notes:** Now only for a player who owns no boat. No test (a line in `Renderer.cpp`).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-086 — A controller can't choose or buy in the shops, garages, boatyards, clothes store or bag
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** PC with a controller
- **Area:** menus
- **Severity:** major
- **What happens:** The lists only answered the keys, the mouse and touch. With a pad you could open a shop and leave it, and nothing else.
- **Expected:** D-pad or stick to choose, A to take it, B to leave, as in the other menus.
- **Notes:** `AutoMenu`, `Shop`, `StoreUI`, `LootUI`; the buttons are in `docs/controls.md`. Test: `outland_menus_by_pad_tests` (a virtual pad).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-085 — The shop lists' small print runs off the panel
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** menus
- **Severity:** minor
- **What happens:** At a Boatejo, "2 fish - the Havenestro sends them up to the..." runs past the panel and off the screen. A garage's terms too.
- **Expected:** All of it readable.
- **Notes:** `ui::fit_text`: smaller down to a limit, then two rows. Test: `outland_hud_text_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-084 — At a desk's or kiosk's list the arrow keys also walk the player off
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** PC
- **Area:** menus
- **Severity:** major
- **What happens:** Selling the catch at a Boatejo: Down moves the choice and the player steps back from the window, so the list closes. W and S did the same, at every desk and booth used on foot.
- **Expected:** The player stands still while a list is open.
- **Notes:** The walking controls are now held while a `motor_menu` or `gear_menu` is open, as in the shops. Checked in play; no unit test.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-082 — The skipper's line starts with a small letter for a player with no name
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** the campaign's words
- **Severity:** trivial
- **What happens:** "friend. You said that like you were choosing it."
- **Expected:** "Friend. ..."
- **Notes:** `campaign::address`. Test: `outland_campaign_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-081 — Message strips and talk boxes cover each other
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** the HUD
- **Severity:** minor
- **What happens:** At the wheel the little map covers what the warden or a partner says; a career's news is drawn under the word on what
  was just done ("Hands up!" over the call); GOAL MET is under Ron's words; the chapter's line is under a load's or a pizza's panel; and
  the compass drops the shooting range from the recruit's orders because it is straight below the Chief's office.
- **Expected:** Each in its own place.
- **Notes:** At the wheel talk boxes go up under the work in hand (`wheel_talk`); strips stack (`strip_lift`); the orders' panel says
  DOWNSTAIRS or UPSTAIRS.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-080 — Container stacks at the town freight yards flicker
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** the world map (Espera, Porto Luma, Suda Haveno, Roka freight yards)
- **Severity:** minor
- **What happens:** Two rows of containers stand partly in the same place, and the colours of the two shimmer.
- **Expected:** One row, or two clear of each other.
- **Notes:** A row is 37.5 m long and the two at a yard were 18 to 28 m apart. With the maintainer's word (2026-12-31) the second row at each
  of the four yards is gone from `maps/verda_world.map` (`container_stack_kit6`, `8`, `10`, `12`), and `freight_yards` in `VerdaWorldKit.cpp`
  lays one. Test: `outland_driveways_tests` (no two container rows on the map overlap).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-31), not on `main` yet

### BUG-079 — Long police calls run off both sides of the screen
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** the HUD's messages (careers, gangs, pizza, ranches, freight, the training camp)
- **Severity:** minor
- **What happens:** "Speeder through Verda: a midnight black Sedano, plate ..." is one line, wider than the screen: both ends are lost.
- **Expected:** All of it on the screen.
- **Notes:** `ui::hud_strip` breaks a message at its spaces past 80% of the screen's width, growing upward. Test: `outland_hud_text_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-078 — Police and gang jobs don't show the step, the count or the time left
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (gangs, the Policio, the brotherhood), the HUD
- **Severity:** major
- **What happens:** The instruction shows for a few seconds and goes. After that nothing on the screen says what to do, how many are
  down out of how many, or that there is a time limit at all: "too slow" comes from nowhere.
- **Expected:** What the freight and the pizza jobs have: a panel, top right, for as long as the job lasts.
- **Notes:** `Career::standing` gives the count and the clock; `Renderer.cpp` draws the panel. The chapter's line and the zone's name
  move under it. Test: `outland_career_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-077 — Career jobs: the time limits take no account of the distance
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (gangs, the Policio, the brotherhood)
- **Severity:** major
- **What happens:** A gang war is 5 minutes, a hit 6, a raid 7, wherever they are. The island is up to 8.3 km across by road (3.6 km on
  average between towns), so a far job was lost before the player got there; a robbed rig or a smuggled load got no more time for the way home.
- **Expected:** Always time to drive there at an ordinary speed, and then to do the work.
- **Notes:** `Career::drive_time`: 150 s and the way there at 43 km/h, as a floor under every job's limit, and again at each
  new leg (the next town, the way home). The limits near by are what they were. Test: `outland_career_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-076 — A police patrol through Espera, Porto Luma, Suda Haveno, Roka or Espera Strando counts for nothing
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (the Policio)
- **Severity:** major
- **What happens:** PATROL asks for the middle of a town, within 40 m. In these five the middle is a square, 40 m from the nearest
  street: only a car that left the road was counted.
- **Expected:** Driving through town counts.
- **Notes:** `career::patrol_stops`: the point of the town's streets nearest its middle. Test: `outland_road_audit_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-075 — Fishing from a boat: nothing says how, and the hold can't be read
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** fishing, boats, HUD
- **Severity:** minor
- **What happens:** Stopped at sea with a rod in the bag, nothing on the screen says USE takes the rod out. While fishing, "Fish hold 1 / 80"
  is drawn under the message box.
- **Expected:** The screen says what USE does.
- **Notes:** The usual prompt at the helm once she lies still: "Fish with the rod", or "Step ashore" where she can be left. The hold
  is shown over the line, on a dark strip. Seen in the running game (Linux).
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-074 — Big fish at sea can't be landed with ordinary reflexes
- **Reported:** 2026-12-30 (Claude, in the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** fishing (the fight)
- **Severity:** major
- **What happens:** A shark, tuna, swordfish or sunfish snaps the line within a third of a second of a run starting. Letting go
  0.4 s after the bar jumps (an ordinary reaction, more so on a phone) lost 200 of 200.
- **Expected:** Hard, not impossible.
- **Notes:** A run's surge builds over its first 0.7 s, the thick line holds a little longer, and EASE OFF! shows earlier. In a
  simulation 0.4 s now lands them, and somebody who never lets go still lands none. Test: `outland_fishing_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-073 — Police: once every gang is cleared the calls stop for good, and the story can't end
- **Reported:** 2026-12-30 (Claude, reading the careers through for the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** careers (the Policio), campaign chapter 4
- **Severity:** major (a dead end)
- **What happens:** An officer who breaks up the last crew gets no more work of any kind. If they have not done the ten
  routine calls by then, or not opened an outpost, "Join the Gang Task Force" and "Open a Ŝosea Patrolo outpost" can never be met.
- **Expected:** The gangs are gone; the ordinary work goes on.
- **Notes:** `Career::update` returned before any offer. Now patrols, outposts and routine calls still come (never a raid
  on a crew that isn't there). Test: `outland_career_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-072 — A fisher can't finish the story: the fishing company is not a "road"
- **Reported:** 2026-12-30 (Claude, reading the chapters through for the maintainer's bug round)
- **Version:** `main` at 9e0f257
- **Platform:** all
- **Area:** campaign (chapters 2 and 3), the bag's YOUR LIFE
- **Severity:** major (a dead end for anybody who only fishes)
- **What happens:** "Find your own road", "Move up a rank or a grade" and "Move up another rank" know the Policio, the gangs,
  the brotherhood, Picolando and Verda Transporto. Fishing trips count as jobs, but never as a road, and YOUR LIFE
  doesn't list the company at all.
- **Expected:** Fishing is a career like the others.
- **Notes:** The company has a ladder by trips landed (0, 3, 8, 15: Provfiŝisto, Fiŝisto, Sperta fiŝisto, Ĉeffiŝisto),
  read by the chapters and by YOUR LIFE, with milestones that pay once like the others'. The shares of the catch are not
  touched. Tests: `outland_chapters_tests`, `outland_life_ledger_tests`.
- **Status:** fixed on `claude/funny-wozniak-q3e1ee` (2026-12-30), not on `main` yet

### BUG-054 — Windows: Verda City's roads flicker (overlapping road surfaces)
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows (reported there; the phone build wasn't mentioned as flickering)
- **Area:** Verda City, rendering
- **Severity:** major (the capital is the most-visited place)
- **What happens:** Player: "On Windows Verda Urbo is flickering." No screenshot yet. The detail still to come is
  what flickers: building faces and windows swapping with the wall behind, roads and pavements, or the whole city
  popping in and out.
- **Expected:** Verda City draws steadily on Windows, as on the phone.
- **Repro steps:** Windows x64 build → drive or walk into Verda City and move the camera.
- **Notes:**
  - There's already a fix for exactly this, **`OUTLAND_CITYFIX`** (ON; `include/outland/render/cityfix/Depth.hpp`,
    `src/engine/render/WorldShading.cpp`, `docs/cityfix-handoff.md`). It raises the near plane to 30 cm round Verda
    so 4 cm window-glass-over-brick gaps get enough 24-bit depth steps. The handoff says it was **checked on
    Android only**.
  - Things to check on Windows:
    1. Is the depth buffer really 24-bit there? (raylib/GLFW context hints on Windows, and on a laptop with two
       GPUs; see **BUG-046**: Windows picks the weak integrated chip, which may give a 16-bit depth buffer or a
       different driver path.)
    2. Does `OUTLAND_CITYFIX` reach the Windows build (CMake option in the CI Windows job, line ~1180 of
       `CMakeLists.txt`)? Is the near-plane change applied on the Windows render path (`rlSetClipPlanes` calls in
       `Renderer.cpp` ~line 3491/3518)?
    3. Coplanar ground surfaces (road/pavement/lot pieces at one height) flicker on any GPU. See BUG-034,
       BUG-049, BUG-050. If it's the streets and not the buildings, it's that family.
  - Ask the maintainer for a screenshot or short video and whether the phone shows it too.
- **Update (maintainer, same day):** "I think it is the roads, because on the new Codex roads nothing is
  flickering." So it's the old road strips depth-fighting where they overlap (junctions, crossings, road over road
  or lot), not the buildings. Where Codex rebuilt the surfaces, it's steady.
  - **The model fix is already in the code:** Codex's junction surfaces (commit 35dc610, `src/engine/junctions/Surface.cpp`,
    `include/outland/engine/junctions/Surface.hpp`, wired in `src/engine/render/HighwayRender.cpp`) **split each
    approach strip against the polygon of the road it meets and emit each outside piece once**. No two road surfaces
    are drawn over the same ground, so nothing can depth-fight. Doing the same for Verda City's street grid (and the
    town and country roads in general) should cure this, plus **BUG-034, BUG-049, BUG-050**. One central fix for all four.
  - Windows probably shows it more than the phone because of the GPU and depth precision (BUG-046). Removing the
    overlaps fixes it everywhere regardless.
- **Looked for (funny-wozniak, 2026-12-26):** not reproduced on Linux. `OUTLAND_DEV_FLICKER` (dev builds) checked 107 views along
  the city's streets and at least 40 at its crossings, by day: no two road surfaces fight there. City streets are all one
  kind and one colour, so their overlaps don't show; only thin lattices and window edges shimmer. The report came from a build without
  vsync, which main has since PR 46. Not checked: night (the lamps' flat pools of light lie on the road, BUG-059) and a real
  Windows graphics card. Needed: does it still happen on main, a short video, and `%APPDATA%\OUTLAND\outland.log`.
- **Reported again (maintainer, after a LAN game on the newest build):** "The city still flickers."
- **Found (funny-wozniak, 2026-12-30):** the game keeps the last 64 building models it drew and loads one a frame. From many places
  in the city more than 64 different ones are in view (4 of the first 12 views tried: 81, 71, 71, 70). Each one loaded then pushed
  out another that was also in view, so buildings blinked in turn for as long as you looked. An old log of the Windows build shows it: the same
  37 models loaded round and round. It had been cured for the LAN film and the menu's flight only.
- **Fix:** `assets::ModelCache` never throws out what was drawn in the last 30 frames; a view that needs more room gets it, and gives it
  back afterwards. A PC keeps 192. Test: `outland_model_cache_tests` (the old cache fails it). `OUTLAND_DEV_FLICKER` now also prints how many models
  each view needs.
- **Also:** with GRAPHICS on AUTO, a graphics card just short of 60 frames a second swung between two resolutions every two or three
  seconds (119 changes in five minutes in the test). It now settles (16, two of them after the second minute): `RenderScale.hpp`, test
  `outland_render_scale_tests`.
- **Status:** fixed on `main` (2026-12-30); to be confirmed on the maintainer's PC

### BUG-012 — Marnafto filling station needs a rework: pump layout, pump function and the store inside
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** Marnafto filling stations (seen in Espera, beside the Orthodox church), fuel, shop interiors
- **Severity:** major (design)
- **What happens:**
  - **Pumps:** four squat pump boxes stand bunched under the canopy, two pairs close together, with
    little room for a car to pull up beside one. They're only props: they don't do anything you can see.
    Screenshots at MON 17:47 and 18:01.
  - **Store inside:** an empty beige room with a plain counter (black top), two red-and-blue striped blocks
    standing in for shelves, and bare walls. Player: "I went inside the store and died laughing."
    Screenshots at MON 17:51 and 17:52.
  - Side note: the shopkeeper's caption reads "Irena Kowalski, shopkeeper - working at home in Espera"
    while she stands in the store.
- **Expected:** Player: "MARNAFTO rework." Pumps properly spaced and placed in islands a car can pull up
  to, with more function (pull up, pump fuel, pay). The store inside made like a small-town gas station:
  shelves of snacks and drinks, a drinks cooler, a counter with a till, the clerk behind it, and the usual
  small-shop clutter.
- **Notes:** Pics in `bug-reports/pics/`: `bug-012-marnafto-pumps.jpg`, `bug-012-marnafto-forecourt.jpg`,
  `bug-012-marnafto-from-road.jpg`, `bug-012-marnafto-store-inside.jpg`, `bug-012-marnafto-store-counter.jpg`.
  Model: `gas_station()` and `marnafto_logo()` in `tools/generate_city_kit.py`
  (`assets/verda/city/civic/gas_station.glb`). Pump positions: `gas_islands` and `gas_pumps_z0`/`z1` in
  `include/outland/world/MotorTrade.hpp`; fuel and refuelling: `game::autos`. Placement: `src/dev/VerdaWorldKit.cpp`.
  Lore: `wiki/Marnafto.md`. Related: BUG-009 (shops serve only at the entrance; a clerk at each counter).
- **Status:** assigned to Codex (maintainer, 2026-12-22)

### BUG-018 — Suda Haveno's fishing district: too many of the same shop, and the shops can't be entered
- **Reported:** 2026-12-22
- **Version:** Android APK built from `main` at 7130351
- **Platform:** Android
- **Area:** Suda Haveno, Kajstrato (the quay street behind the fish market)
- **Severity:** major
- **What happens:** The fishing district is a row of near-identical shops you can't go into.
  - Kajstrato is six terraces of four houses (`suda/harbour_row_a/b/c.glb`, x 120-250).
  - Each house gets a shop purpose marker and a home for the flat (`docs/haveno-de-suda.md`), so the
    street has 24 shops of the same generic kind (apart from the pub in each B terrace).
  - The terrace models are exterior shells: you can't walk into any of the shops.
- **Expected:** A fishing district with a mix of different shops and places (for example a chandlery,
  bait and tackle, a fishmonger, a café, a bakery, a repair shop, the pub), each one enterable and staffed.
- **Notes:** Codex's Market Street modules (`assets/arcade/`, `docs/arcade-handoff.md`) are enterable,
  modular shop rows (bakery, books, repair) made to replace non-modular buildings like these. Keep the
  homes in the flats above (island life houses people there). Purpose markers and placements:
  `suda_harbour` in `src/dev/VerdaWorldKit.cpp`, mirrored into `maps/verda_world.map`. Related: BUG-009
  (staffed counters).
- **Progress (Claude, 2026-12-22):** Kajstrato is a mix now, checked in the running game.
  - The third terrace's plot is three of Codex's Market Street shops (`assets/arcade/`), enterable, each with
    a clerk behind its counter: **Panejo** (food and drink), **Librejo** (everyday things), **Riparejo**
    (hardware). Residents were seen queueing at Panejo's door and shopping inside.
  - The first terrace keeps the Chandlery and a general store; the pubs stay in the second and fifth (their
    fascias show them); every other house is a flat: 6 shops and 16 flats, from 12 near-identical shops.
  - Files: `suda_harbour()` in `src/dev/VerdaWorldKit.cpp` and its lines in `maps/verda_world.map`; the shops'
    kinds and names in `src/game/economy/Economy.cpp`; places see Market Street's models
    (`src/game/life/LifePopulation.cpp`); the clerk's spot (`src/game/counters/Staff.cpp`); buildings with their
    name in the model take no board (`culture::own_sign`).
  - With it: general stores sell only everyday things; the sights moved to Armilejo; a Meblejo (furniture
    store) in Verda City and Espera, as no furniture store existed. Pics: `bug-reports/pics/bug-018-after-*.png`.
  - Still to do: Codex has been asked (team board) for Market Street fronts for a chandlery, a tavern, a café and
    a fishmonger, so the first two terraces can become enterable shops too. Shoppers wait in Panejo's doorway
    (its place is just inside the door), which could block the way in.
- **Status:** in progress: the third plot done (Claude, branch `claude/funny-allen-n353ah`), the rest waits for Codex's fronts

## Fixed

### BUG-071 — Domo ĉe la Maro: USE by the bed doesn't sleep
- **Reported:** 2026-12-30 (funny-wozniak, found while putting Codex's houses in)
- **Platform:** all
- **Area:** homes (`src/game/economy/Homes.cpp`)
- **Severity:** minor
- **What happens:** the house you own says "USE by the bed: SLEEP", but nothing happens by its beds, and upstairs
  doesn't count as home at all.
- **Cause:** the game only knew beds that it puts in as furniture; this house's model has its own. "At home" was the
  ground floor only.
- **Status:** fixed on `main` (2026-12-30) with `OUTLAND_HOUSEWRIGHT`; checked by a test, the button itself not pressed in play yet. Test: `outland_housewright_tests`.

### BUG-070 — Hard landings hurt the driver and dent the car too easily
- **Reported:** 2026-12-30
- **Version:** newest APK from `main`
- **Platform:** all
- **Area:** vehicles, jumps (`VehicleSystem::update`, the landing)
- **Severity:** minor
- **What happens:** Player: "Make the vehicles be able to handle bigger drops. Only direct collisions should harm
  players health." A landing faster than 19 m/s hurt the driver, and the car was dented landing faster than 13 m/s
  (about an 8.6 m drop).
- **Status:** fixed on `main` (2026-12-30, by nifty-bell): a landing never hurts the driver (collisions and bullets still do);
  the car is dented only past 18 m/s (about a 16 m drop), 2 health per m/s past that. New drop checks in
  `outland_airtime_tests`: 6, 12, 16 m untouched, 30 m leaves the car at 88, the driver never hurt.

### BUG-069 — Cars catch air over the smallest bump (keep the hill jumps)
- **Reported:** 2026-12-30
- **Version:** newest APK from `main`
- **Platform:** all
- **Area:** vehicles, jumps (`include/outland/game/airtime/Flight.hpp`, `VehicleSystem::update`)
- **Severity:** minor
- **What happens:** Player: "every time my car would drive over the smallest bump it would catch air turn the gravity
  down just a little bit. It is fun to jump over hills though."
- **Cause:** At speed the springs let the wheels follow the road down only 12 cm, and any upward movement
  over a bump carried the car past that and off the ground.
- **Status:** fixed on `main` (2026-12-30, by nifty-bell): the car leaves the road only rising off it faster than 2.5 m/s or
  where the ground drops more than 1 m (`airtime::lifts`); gravity 9.81 (was 11). Test drives: 9 little hops in 40
  drives before, 2 after (at real gravity, 9.81, per the maintainer's next word); hill crests throw it as far as before.
  See docs/airtime-handoff.md.

### BUG-068 — The yellow goal banner and its tip stay on screen the whole drive, over the road
- **Reported:** 2026-12-27
- **Version:** newest APK from `main`
- **Platform:** all (seen on Android)
- **Area:** HUD, the campaign goal banner ("> Take the fish to Fajrejo · 3.3 km by road") and the tip under it
  ("The gold line on the little map is your road")
- **Severity:** minor (it covers the road ahead)
- **What happens:** Player: "Remove the annoying yellow message it blocks the players view. Let it show for a few
  seconds but let it disappear." The goal and its tip were drawn every frame while the goal held.
- **Expected:** Shown for a few seconds when it changes, then gone.
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/nifty-bell-8bcuw9` (2053ae1): each new goal or tip shows for 6 s and fades over the last
  second. The distance counting down doesn't bring it back; a new goal does. The compass at the top still points the way.

### BUG-067 — Opening film (Fora Haveno rescue): static over the side bars and the stormy sky on Android
- **Reported:** 2026-12-27
- **Version:** newest APK from `main`
- **Platform:** Android (a screen wider than 16:9)
- **Area:** `src/game/rescue/Scene.cpp`, the opening film
- **Severity:** major (the first thing a new player sees)
- **What happens:** Coloured static fills the bars at the sides of the screen, the sky where the storm clouds are, the
  tug's lamp beam and its glow.
- **Cause:** The film never cleared the screen itself, only its offscreen picture, so the side bars kept whatever was
  in memory. And the see-through clouds, beam, glow and rain left the offscreen picture's alpha below 1 there, so the
  uncleared screen showed through it.
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/nifty-bell-8bcuw9` (2053ae1): the screen is cleared to black first, and the picture's
  alpha is made solid after it is drawn. Not seen on a phone yet (the container's software GL draws no offscreen
  pictures).

### BUG-062 — Entering a county: the ZONO banner should be small, in the right-hand corner, and brief
- **Reported:** 2026-12-26
- **Version:** newest build from `main`, Windows x64
- **Platform:** all
- **Area:** HUD, the zone/county name shown when you cross into another zone (Verdkerno, Altverdo, Lumamaro,
  Marĉfluo, Ferarbaro)
- **Severity:** minor (UI polish; the banner gets in the way of driving)
- **What happens:** Player: "When you go to another county let it be smaller and on the right-hand corner briefly."
  Crossing a zone line puts a large banner across the middle of the screen, about a quarter of the way down: "ZONO
  <name>" in 34 px over a second line (meaning · character) in 18 px, on a dark box. It stays 4.5 s, right over the road
  ahead.
- **Expected:** A small, short notice in the right-hand corner (top right, under the BUILD/MAP/MENU buttons, clear of
  them and of the phone's touch buttons): the zone name with its colour bar, maybe the meaning in smaller type, shown
  for about 2–2.5 s with a quick fade.
- **Repro steps:** Drive across any zone boundary (e.g. out of Verda City along a highway).
- **Notes:**
  - Code: `src/engine/render/Renderer.cpp` ~line 16277 ("Entering a zone: its name, what it means..."):
    `zone_banner = 4.5F`, `big = 34, small = 18`, centred at `screen_width / 2`, `top = screen_height * .27F`.
  - Change: anchor to the right (`x = screen_width - width - margin`), `top` just below the top-right buttons
    (`map_button` / menu row; mind `touch_ui` layouts where the GUN/FIRE buttons sit on the right), sizes around 20/13,
    duration ~2.5 s (keep the fade-in/out, scaled). Keep it hidden while the map is open, as now.
- **Resolution:** The banner is now small and brief, in the top-right corner just under the BUILD / MAP / MENU row
  (y 90, clear of the phone's touch buttons further down): "ZONO <name>" in 20 px over its meaning in 13 px, right-aligned,
  with the zone's colour as a bar at its right edge. It shows for 2.5 s (was 4.5) with a 0.35 s fade in and out, and still
  hides while the map is open. Pic `bug-reports/pics/bug-062-after-banner.png` (taken from a build holding it on screen).
- **Status:** fixed (Claude funny-allen, `claude/funny-allen-n353ah`, 2026-12-26); not yet on main

### BUG-061 — Night horizon: distant lights are a row of big blobs; show the real city lights
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** all (seen on Windows)
- **Area:** night rendering, the view of a town from out of it (here Verda City from the highway, WED 00:53)
- **Severity:** minor (design)
- **What happens:** Player: "We need to improve the lights on the horizon. Is there a way we could use the actual city
  lights themselves?" On the horizon, the town is a line of large, fuzzy cream blobs, all about the same size whatever
  their distance, merging into a smeared band. No buildings, windows or shape of the town behind them. The town
  itself is dark.
- **Expected:** A town at night looks like a town: many small points of light at their true positions and size
  (street lamps, lit windows, signs, traffic), getting smaller and denser with distance, with a soft glow in the sky
  above it. Ideally the town's real lights, the same ones you see up close.
- **Repro steps:** At night, drive out of any town and look back, or approach Verda City along a highway.
- **Notes:**
  - Pic `bug-reports/pics/bug-061-horizon-blobs.jpg`.
  - **Cause (from the code):** `draw_lights()` in `src/world/sky/DayNight.cpp` (~line 172). Beyond `lamp_pool_range`
    (240 m) each street lamp is drawn as a single bulb sprite whose size **grows linearly with distance**
    (`2.6F * d / lamp_pool_range`), so every far lamp covers about the same screen area. Rows of lamps then overlap
    into blobs. Past `lamp_glow_range` (900 m, `include/outland/world/sky/` ~line 44) nothing is drawn at all, so a town
    farther than 900 m is simply dark.
  - Answer to "can we use the actual city lights?": yes, the data exists:
    1. **Lamps:** `collect_lights` already has every lamp's real position. Draw far lamps as small, constant-*world*-size
       points (or 1–2 px, with a slight distance fade) instead of growing sprites, and raise the range to the whole island.
       ~1,300 lamps is cheap as one point-sprite batch.
    2. **Windows:** give buildings lit windows at night (an emissive window mask in the models or a night texture,
       randomly on per room and time). Several towers already show yellow windows. Do it for all town buildings and
       the far LOD models (garden houses' `far_*.glb`, Codex's skyline work).
    3. **Sky glow:** a faint warm dome over each town (`layout::sites`) seen from far off.
    4. Traffic head/tail lights (BUG-059) add moving points on the roads.
  - Pairs with **BUG-059** (lamps and headlights as real lighting).
- **Fix:** each street lamp and about 2 000 windows are points of light at their true places, about a pixel wide, over the
  whole draw distance, with a faint glow over each town. Test `outland_night_tests`.
- **Status:** on `main` (checked 2026-12-30); fixed on claude/funny-wozniak-q3e1ee

### BUG-059 — Night: street lights and headlights need redoing to look realistic
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** all (seen on Windows)
- **Area:** rendering at night: street lamps, car headlights (and tail lights), everywhere. Seen in downtown Verda City
  outside La Laca Fiŝkaptisto, TUE 22:16
- **Severity:** major (design: half of every in-game day is night)
- **What happens:** Player: "Streetlights and headlights need to be redone to be more realistic." The street lamp
  throws one big flat cream ellipse onto the road and pavement, with a hard edge. The lamp's light doesn't touch the
  building front, the parked car or the pedestrian beside it, and the pool looks painted on. The player's car shows no
  beams, no lit road ahead and no glowing lamps on the car itself. Parked and traffic cars have no lights at all.
- **Expected:** Light that behaves like light. Lamps light what's under and near them (walls, cars, people) with a soft
  falloff and a visible cone or glare. Headlights throw two beams down the road that light whatever they hit. Every car
  shows lit head and tail lamps at night, with brake lights.
- **Repro steps:** Any town after ~20:00; drive or stand under a street light.
- **Notes:**
  - Pic `bug-reports/pics/bug-059-night-lights.jpg`.
  - Current system (`docs/day-night-lighting.md`, `src/world/sky/DayNight.cpp`): the scene is darkened, then light
    is **added as sprites and flat discs** (`draw_lights()` ~line 164: a `glow_disc` "pool" 0.12 m above the ground under
    each lamp within `lamp_pool_range` 240 m, plus bulb sprites; `draw_headlights()` ~line 195: one 9 × 4.5 m disc 10 m
    ahead of the car). Called from `Renderer.cpp` ~line 14655–14706, **only for the player's car, the towboat and
    buses**, so traffic and parked cars get none.
  - Fix idea: real per-pixel lighting in the world shader (`src/engine/render/WorldShading.cpp`). Pass the nearest N
    lamps (position, colour, radius) and the player's two headlight spotlights as uniforms, with distance falloff and a
    cone for the headlights, so walls, cars and characters are lit. Keep the far "town glow" bulb sprites. Add emissive
    head/tail lamp quads or materials to every vehicle model at night (brake lights on braking). Mind the phone budget:
    cap lights per draw, cull by distance.
  - Night gameplay limits in the same doc ("bots see as far at night") could ride on the same light data.
- **Fix:** the pass that darkens the night now reads the depth buffer and lights whatever the lamps and headlights reach
  (road, walls, cars, people) with a soft falloff. The player's car throws two beams, traffic and buses one each, and
  every car being driven has glowing head, tail and brake lamps. Test `outland_night_tests`; docs/day-night-lighting.md.
  Parked cars stay dark. Not measured: the cost on a real phone (graphics on Fast keeps the old pools).
- **Status:** on `main` (checked 2026-12-30); fixed on claude/funny-wozniak-q3e1ee

### BUG-058 — Verdan island houses need a back porch: the back door hangs over the tiled plinth
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** all (seen on Windows)
- **Area:** Kvartalo Verdana (the Verdan quarter inside La Levita's south curves, Verda City): the Insulaj Domoj,
  white lime-washed houses with green shutters, terracotta roof and a band of green star tiles round the foot
- **Severity:** minor (design; the back door is awkward to use and looks unfinished)
- **What happens:** Player: "These models need a back porch." Round the back of the house, the back door
  stands in the wall with its sill on top of the green star-tile band, about knee height above the lawn. No step, no
  landing, no porch: it opens onto thin air over the grass. TUE 20:14.
- **Expected:** Every island house has a back porch: a small tiled or stone terrace/landing at floor level outside
  the back door, with steps down to the garden (Verdan style to match the front loggia: a low parapet, a pergola or
  awning, a pot or two). Walking out the back door lands you on it.
- **Repro steps:** Verda City → Kvartalo Verdana (south, inside La Levita's curves) → walk round the back of any
  Insula Domo.
- **Notes:**
  - Pic `bug-reports/pics/bug-058-insula-domo-back-door.jpg`.
  - Model: `insula_domo()` in `tools/generate_city_kit.py` (~line 5039). `base = .45`, floor slab on top, so the floor
    and the back door's sill (`walk_in(..., (1.6, 2.6))`, the back opening) sit ≈ 0.6–0.65 m up. The front gets a loggia
    "up two steps" (`lz` block ~line 5097). The back gets nothing.
  - Add a back terrace + steps in `insula_domo()` and regenerate `verdan/insula_domo_*.glb`. Then widen the lot claim
    in `verdan_piece()` (`src/dev/VerdaWorldKit.cpp` ~line 4860, `half_d`) so nothing is placed on the new porch, and
    update the enterable-building record (`dev::KitBuilding`) if the back door becomes a way in.
  - Worth checking the other Verdan model, the Arkadaj Blokoj (`'A'`), and Codex's Orienta garden houses
    (`tools/garden_houses.py`) for the same raised back door.
- **Resolution:** A back porch behind every Insula Domo, all 72 (Verda City's Verdan quarter, Lumkabo, Marŝtono, Fora
  Haveno): a tiled terrace at the house's floor level (0.65 m) outside the back door, two steps down to the garden, a low
  rendered parapet with a pot of geraniums each side, the green star tiles along its face, and a green awning over the
  door. It is its own model (`tools/verdan_porch.py`, `assets/verdan-porch/back_porch.glb`, 118 triangles, one draw),
  laid at load by `world::verdan_porch::install` (`OUTLAND_VERDAN_PORCH`, on): changing the house model would have moved
  every house (the model cache centres a model on its footprint), so the houses, the map and the lots are untouched. Three
  woodpiles stood where porches go: Lumkabo's two moved 3 m east (`Kabo.cpp`), one in Fora Haveno to (84, 108.5)
  (`ForaHaveno.cpp`). Test: `outland_verdan_porch_tests`, out of every back door onto the porch at floor level and down to
  the garden, no step over 0.5 m, nothing in the way. Pic after: `bug-reports/pics/bug-058-after-porch.png`. Not done: the
  Arkadaj Blokoj and Codex's garden houses (the notes ask to check them too).
- **Status:** fixed (Claude funny-allen, `claude/funny-allen-n353ah`, 2026-12-26); not yet on main

### BUG-057 — Invisible wall in the open field south-west of Verda City
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows
- **Area:** the grass just outside Verda City's south-west edge, where the green Verdkerno zone meets Ferarbaro /
  Marĉfluo, heading south-west toward Sablovalo. Just south-west of the south H bus stop, below Stela Turo.
- **Severity:** major (blocks driving; may be part of a long line)
- **What happens:** Player: "Invisible wall." Driving south-west across open grass (waypoint set 2.6 km off, out
  past the ring road toward Marŝtono), the car stops dead at 0 km/h against nothing. Nothing is visible there: grass,
  a few tufts, a hill. TUE 17:59.
- **Expected:** Open countryside is drivable. Nothing solid that isn't drawn.
- **Repro steps:** From the south side of Verda City, drive off-road south-west across the field toward Sablovalo /
  Marŝtono, just past the city's green edge.
- **Notes:**
  - Pics `bug-reports/pics/bug-057-invisible-wall-field.jpg`, `bug-057-map-context.jpg` (the player's arrow at the
    south-west edge of the green Verdkerno circle; the pink waypoint line runs south-west).
  - Candidates to check:
    1. A collider without a drawn model: a model swapped for rendering but not for collision, or deleted from the
       draw list but not the collision list (cf. **BUG-030/031**, drawn as one model and colliding as another), or a
       prop the kit cleared from a town while its collision stayed.
    2. La Levita's viaduct or a station collider out of place (the loop runs round the city's edge; see BUG-056 for the
       nearby station), or Codex's redirected `stacio.glb` collision (`src/world/physics/MeshCollision.cpp`).
    3. The edge of the city's level pad (`layout::capital_flat_radius`): a terrain step or a "kept plot" box.
  - Tool: the dev collision audit (`OUTLAND_COLLISION_AUDIT=1`, `Renderer.cpp`; **BUG-020**) lists colliders with no
    drawn model. Run it round this spot. Docs/cities.md's earlier invisible-barrier sweep covered the five towns but
    not the countryside between them.
  - Related invisible-barrier bugs: **BUG-016** (La Ringo's off ramp).
- **Seen again (TUE 18:45, same session):** the player came back and hit it again at the same spot (still 2.6 km
  from the same waypoint), so it's repeatable and fixed in place. The map's position readout puts it at about
  **282 m W** of the island's centre, in ZONO Verdkerno, on its south-west edge (the south figure is cut off in the
  photo). Pics `bug-reports/pics/bug-057-invisible-wall-again.jpg`, `bug-057-map-coords.jpg`.
- **Resolution:** A cliff in the land, not a collider. La Levita's corridor levelling (`north::corridor_outside`,
  `include/outland/world/NorthQuarter.hpp`) returned 1e9 outside its two boxes. Where the line runs near a box's edge, the
  city's pad weight switched to another district's distance in one step, and the land jumped 1.4-3.8 m along a straight
  line at **z = 360** (x -100 to -400, south and south-west of Verda City; 282 m W is on it): steeper than any car climbs
  (28 degrees), and it reads as a grassy bank. Past the boxes the distance now keeps growing by how far outside the box
  the point is, so the levelling fades out over 80 m. South-west of the city, slopes steeper than 24 degrees over a car's
  length went from 255 to 0. No map asset stands on land that moved; three highway points moved 15-39 cm, inside its
  grades. Test: `outland_terrain_seams_tests` (no jump across any box edge; a car can cross every edge; fails without the fix).
- **Status:** fixed (Claude funny-allen, `claude/funny-allen-n353ah`, 2026-12-26); not yet on main

### BUG-056 — La Levita: station entrances stand on bare grass where the line crosses open ground
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42, with `OUTLAND_LEVITA_STATIONS` ON), Windows x64
- **Platform:** all (seen on Windows)
- **Area:** La Levita (Verda City's elevated railway), the stop on the south-west of the city, west of Stela Turo,
  where the viaduct runs over open grass rather than a street
- **Severity:** minor (looks unfinished; walkable)
- **What happens:** Player: "We need to fill some pavement for station stops so the grass isn't exposed." The
  two LA LEVITA entrances (portals, stairs and small tiled forecourts) sit in a grass field under the viaduct. The
  viaduct's legs stand on little concrete pads in the grass. No paved apron round the entrances, no path to the
  street, grass right up to the bottom step. TUE 17:18.
- **Expected:** Each stop has a paved plaza under the station: from the entrances out to the nearest pavement/street,
  round the viaduct legs between them, with no grass inside it.
- **Repro steps:** Verda City → south-west, under La Levita west of Stela Turo (the stop nearest the west end of the
  city's south side).
- **Notes:**
  - Pics `bug-reports/pics/bug-056-levita-station-on-grass.jpg`, `bug-056-map-context.jpg`.
  - The station model `assets/levita-stations/stacio.glb` (`tools/levita_stations.py`, handoff
    `docs/levita-stations-handoff.md`) assumes its origin is **"on the street under the middle of the rails"**: its
    forecourts are only 2.76 × 8 m. Stops where the loop crosses open ground (it was extended round the whole city)
    get no street under them, so the forecourts land on grass.
  - Fix idea: at every stop, lay a paved pad (e.g. 20 × 44 m, the station's footprint plus a margin) under the station
    and a footpath to the nearest pavement. Do it in the world kit where La Levita's stops are placed, or in
    `pavements::install` (`src/world/pavements/Paving.cpp`) as "pave round each station". Check all nine stops,
    not just this one.
  - The viaduct legs' footing pads in the grass between stops are fine. Inside a station plaza they should sit on the paving.
  - Same family as BUG-051 / BUG-053 (paving stops short and leaves grass showing).
- **Fix:** At load, a 20 × 44 m paved plaza under each of the nine stops, round the entrances and between the
  legs, and a 3 m path from the plaza to the nearest paving within 40 m (the two stops in the fields, Suda
  Okcidento and Suda Oriento, now have one north to the street). (`docs/pavements.md`, "Fills".)
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/bug-buster-paving` (bug-buster, 2026-12-26); seen in the game on Linux, not on
  Windows or a phone

### BUG-053 — Verda Transporto's depot: grass showing all over the yard; needs paving filled in
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows
- **Area:** Verda City's industrial quarter (west of Okcidenta), Verda Transporto's yard: the yard road (z = -84),
  the depot hall and office (north side), the truck park and containers (south side), the company's diesel lane
- **Severity:** minor (looks unfinished)
- **What happens:** Player: "Grass exposed at Verda Trucking. Needs more parking lot fill in." Three spots
  (TUE 14:57, 15:11, 15:30):
  1. Truck park: green verges with lamps between the yard road and the truck park's slabs, and gaps between
     the paved pieces where the rigs park.
  2. In front of the VERDA TRANSPORTO hall: a grass strip between the pavement and the hall's forecourt/parking.
  3. The diesel island (pumps under a canopy) stands on bare grass, with grass between it and the road and the
     pavement. A truck can't reach it over paving.
- **Expected:** The whole yard is hard standing: asphalt/concrete from the road to the hall, round the diesel lane,
  and across the truck park, with no grass inside the depot's bounds (`layout::freight_*`). Verges only at the
  outer edge.
- **Repro steps:** Verda City → west past Okcidenta along the truckers' road (z = -84) through the VERDA TRANSPORTO gantry.
- **Notes:**
  - Pics `bug-reports/pics/bug-053-transporto-truck-park.jpg`, `bug-053-transporto-front.jpg`,
    `bug-053-transporto-diesel-on-grass.jpg`.
  - Built by `freight_depot()` in `src/dev/VerdaWorldKit.cpp` (~line 2741): the yard road (`truck_road`) and turning
    bay, the depot model at (-560, -52), **two `ground/parking_lot_68.glb` pads** (68 × 68 m) at x -524 / -592,
    z -126, and the diesel island at `layout::depot_diesel` (-612, -72) with no pad under it. Nothing paves north of the
    road (between it and the hall), east of x -490 or west of x -626.
  - Fix idea: lay one ground pad (or several `parking_lot_*`/concrete pieces) over the whole
    `freight_x0..x1 × freight_z0..z1` box (`include/outland/world/VerdaLayout.hpp` ~line 97) under everything, plus a
    pad under the diesel lane. The pavements pass (`src/world/pavements/Paving.cpp`) then stops at the yard's edge.
  - **BUG-031** (depot drawn as the old `truck_depot.glb`, collides as the new Transporto hall) is in the same
    place. Whoever fixes one should check the other, and pave to the new hall's footprint.
  - The same "grass inside a lot" problem exists in town streets (BUG-051, Roka). A general "pave to the lot edge"
    pass would help both.
- **Fix:** At load, `pavements` fills every open cell of the yard's box with paving tiles: round the diesel
  lane (up to the island's kerb), in front of the hall, along the truck park's verges, and west of and behind the
  lots. The filling station and the hall are paved up to where they meet the ground, not their bounding boxes.
  No map change. (`docs/pavements.md`, "Fills"; `outland_pavements_tests`.)
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/bug-buster-paving` (bug-buster, 2026-12-26); seen in the game on Linux (software
  rendering), not on Windows or a phone

### BUG-051 — Roka's industrial streets: bare grass between the pavement and the buildings and lot edges
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows
- **Area:** Roka (west coast town), the industrial side: the street running south past the brick factory hall
  (chimney, shipyard crane behind) and the big paved parking lot with white concrete barriers
- **Severity:** minor (looks unfinished)
- **What happens:** Player: "Pavement has bare grass showing and needs the sidewalk to extend to the building and
  parking lot's edge." Beside the kerb there's one 2.5 m row of pavement slabs, then a bare strip of
  bright grass (1–3 m) before the brick building's own paved apron, and before the parking lot's edge further on.
  Concrete barriers stand in the grass strip. TUE 12:13 and 12:21.
- **Expected:** In town, the pavement runs from the kerb right up to the building fronts and the parking lot edge,
  with no leftover grass strip. Barriers along the lot sit on paving.
- **Repro steps:** Roka → the industrial streets on the town's south/west side, near the chimney and the crane.
- **Notes:**
  - Pics `bug-reports/pics/bug-051-roka-grass-by-building.jpg`, `bug-051-roka-grass-by-lot.jpg`, `bug-051-map-context.jpg`.
  - Pavements are laid at load by `pavements::install` (`src/world/pavements/Paving.cpp`, docs `docs/pavements.md`):
    a fixed `strip = 2.5F` along each asphalt street ≥ 6 m. Nothing fills the gap between that strip and a building,
    a pad or a lot. Fix idea: where the gap to a building/lot/paved pad is under ~6 m, pave it all the way (extra
    rows of cells out to the obstacle), so the grass strip disappears. Keep garden lawns in residential streets.
  - Probably the same in other towns' industrial/commercial blocks (Roka is just where it was seen). Related
    to **BUG-015** (unfinished sidewalks in Verda City).
  - The barrier props: check whoever places them (Roka's lot in `src/dev/VerdaWorldKit.cpp`) sits them on the paving once extended.
- **Fix:** Two parts. The pavement now counts works buildings, not only houses, as built up, so it runs on in
  front of Roka's ironworks (it stopped at z 406). And the gap between the pavement and a lot, an apron or a
  works building within 6 m is paved, everywhere in town, up to where the building meets the ground (the low
  wall of the works' gate, not its 1.9 m box). Houses keep their front lawns. The barriers along the lot now
  stand on paving. (`docs/pavements.md`; `outland_paving_fill_tests`.)
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/bug-buster-paving` (bug-buster, 2026-12-26); seen in the game on Linux, not on
  Windows or a phone

### BUG-050 — Mountain road pullouts: the gravel lay-by and the dirt road overlap and flicker
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows
- **Area:** Sovaĝa Monto's mountain road north of Sovaĝejo: a pullout with a trailer home, parking bays (red
  cars nosed in), a street light. Likely every pullout along the road.
- **Severity:** minor (looks broken; drivable)
- **What happens:** Player: "More flickering road." The grey gravel lay-by runs alongside the brown dirt road and
  the two strips overlap where the lay-by peels off and rejoins. The overlap flickers (z-fighting), and the lay-by
  reads as a second road laid over the first rather than a widened shoulder. TUE 11:19.
- **Expected:** The lay-by reads as one widened gravel shoulder off the road, with clean edges and no flicker.
- **Repro steps:** From Sovaĝejo drive north up the mountain road. The first pullouts are within a few hundred
  metres, below the Supra Sovaĝejo fork.
- **Notes:**
  - Pics `bug-reports/pics/bug-050-pullout-layby.jpg` and `bug-050-map-context.jpg`.
  - Built in `sovagejo_mountain()`, `src/dev/VerdaWorldKit.cpp` ("The pullouts' lay-bys"): three gravel pieces
    `on(-30) → p.at(-18, 9) → p.at(18, 9) → on(30)`, `mtn::layby_width` 6 m. The first and last start **on the
    dirt road's centre line** (`line.at(p.s ± 30)`), so for their first stretch they lie inside the 6 m dirt road
    (`mtn::road_width`) at the same height: coplanar → flicker. Layout in `include/outland/world/MountainRoad.hpp`.
  - Same root as **BUG-049** (Supra Sovaĝejo's lane ends) and **BUG-034** (Fajrejo). One fix for coplanar road
    surfaces (a draw order or depth offset per road type, or trimming a branch road at its parent's edge) should
    clear all of them. Worth doing it once, centrally, in the road mesh/draw code.
  - See **BUG-054**: the maintainer confirms Codex's clipped junction surfaces (`src/engine/junctions/Surface.cpp`) don't flicker. Use the same approach here.
- **Fix (funny-wozniak):** `world::roads::give_way`: where roads of two kinds meet, the one that ends on the other is
  cut at its edge. In the dev build's flicker check, fighting surfaces filled 2.05% and 1.96% of two lay-by views before and
  0.00% and 0.04% after. Test: `outland_road_joins_tests`.
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/funny-wozniak-q3e1ee` (2026-12-26)

### BUG-049 — Supra Sovaĝejo's lane: both ends join their dirt roads as hard stubs, and the surfaces flicker
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows
- **Area:** Supra Sovaĝejo (the trailer hamlet on the bench above the sea, north of Sovaĝejo), where Borda vojo
  (the brown dirt coast road down from Lund's) ends on the hamlet's grey gravel lane, by the Borda vojo sign
- **Severity:** minor (looks broken; drivable)
- **What happens:** Player: "This dirt road needs a better connection. There is also flickering where the 2 roads
  meet." The dirt road comes in across the grass and just stops on the gravel lane at an angle: a flat,
  squared-off stub with no widening, no rounded corners and no blend into the lane. Where the two road
  surfaces overlap they z-fight (flicker) as the camera moves. TUE 09:15, rain.
- **Expected:** A proper T-junction: the dirt road widens and curves into the lane with rounded corners, and one
  surface wins cleanly where they overlap, with no flicker.
- **Also at the other end (same day, TUE 10:38):** Player: "Same thing with the other side of this trailer park."
  Where the hamlet's gravel lane leaves the mountain road (Sovaĝa Monto's dirt road) at the fork, by the
  "SUPRA SOVAĜEJO" sign, the grey lane ends square on the brown road with a visible flickering patch where they
  overlap. Pics `bug-reports/pics/bug-049-fork-join.jpg` and `bug-049-fork-map-context.jpg`. That lane is laid in
  `sovagejo_mountain()` (`src/dev/VerdaWorldKit.cpp`): `{up.fork → up.centre}` with `mtn::lane_width`, starting
  on the mountain road's centre line (`world::mountain::hamlet().fork`, `include/outland/world/MountainRoad.hpp`).
- **Repro steps:** Drive north from Sovaĝejo up the mountain road to the Supra Sovaĝejo fork (first join), then along
  the hamlet's lane to where Borda vojo leaves it, between the last north-side trailer and the lamp by the fire pit
  (second join).
- **Notes:**
  - Pics `bug-reports/pics/bug-049-borda-vojo-join.jpg` and `bug-049-map-context.jpg`.
  - The join is made in `src/world/Backroads.cpp` (~line 129, `d.end == end_hamlet`): the track's last two
    bends are `up.at(18, 26)` → `up.at(18, 0)` on the hamlet pad (`world::mountain::hamlet()`), so the dirt
    road's end runs right onto the lane's centre line and both road meshes lie at the same height there.
  - Flicker: two coplanar road surfaces. Either stop the dirt road at the lane's edge (`lane_width / 2`)
    and add a junction piece, or draw one with a small depth offset / higher layer. Same family as **BUG-034**
    (Fajrejo: dirt road and the shop's paving flicker into each other). A general fix in the road/decal draw
    order would fix both, and the other track-to-track joins in `Backroads.cpp` (`parent` joins) likely do it too.
  - Corners: the other backroad joins have the same squared ends. Rounded junction fillets would help everywhere.
  - See **BUG-054**: the maintainer confirms Codex's clipped junction surfaces (`src/engine/junctions/Surface.cpp`) don't flicker. Use the same approach here.
- **Fix (funny-wozniak):** the same cut as BUG-050, at both ends of the lane. The corners are
  rounded, here and wherever a dirt or gravel road joins another of the other kind (36 corners: `roads::rounded_corners`,
  test `outland_road_joins_tests`).
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/funny-wozniak-q3e1ee` (2026-12-26)

### BUG-048 — Highlands west-coast trailer: its yard sits far below the road down a steep bank, unusable
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows
- **Area:** the north-west highlands, the trailer home on the west coast south of Fora Haveno (Ferarbaro,
  just below the Altverdo line). Highlands site `{Place::Trailer, {-2425, -1290}, ...}`
- **Severity:** major (a home you can't drive to or use)
- **What happens:** Player: "This ground needs to be raised to the same level as the road. There is NO way this
  is usable." The dirt road runs along the top of the slope. The trailer, its porch, woodpile and shed stand on a
  patch of grass well below it, down a steep green bank, with no driveway down. The trailer's red pickup
  spawns on the bank itself, nose-down beside the road. TUE 08:03.
- **Expected:** The trailer's yard level with the road (or a short, drivable driveway down to it), the pickup
  parked on the level yard, and the bank between them gentle enough to walk and drive.
- **Repro steps:** From Fora Haveno take the dirt road south down the west coast. The trailer is on the sea
  side of the road, about two thirds of the way to Ranĉo Montaro's latitude.
- **Notes:**
  - Pics `bug-reports/pics/bug-048-trailer-below-road.jpg` and `bug-048-map-context.jpg`.
  - The site is in `include/outland/world/highlands/Places.inc` (line 6): centre (-2425, -1290), facing
    (-2410, -1285), flat 11.
  - **Cause (from the code):** `include/outland/world/highlands/Tracks.hpp` (~line 89–94) sets each pad's
    level to the **average of the old terrain** in a ring round the site, not the road's level. On a steep coastal
    slope that average lands well below the road above it. Roads passing near (not ending on the pad,
    `Join::Pad`) keep their own height, so the cut-and-fill (`~line 222`, flat 11 + blend 16) leaves a steep bank between them.
  - Fix idea: for a site beside a road, take the pad level from the nearest road point (or clamp it within ~1 m
    of it). Or give it a short `Join::Pad` spur in `Courses.inc`, so the pad and the road meet level. The
    other highland sites (cabin, lookouts, the second trailer at (-1214, -2275)) are worth checking for the same
    gap.
  - The pickup: `settle()` in `src/world/highlands/Highlands.cpp` (`case Place::Trailer`) parks it at
    `at(-7, 5)`, which here is on the bank. Fixing the pad level should fix that too.
  - Changing the pad level changes the terrain hook, so check `maps/verda_world.map` and the world-kit tests.
- **Resolution:** As the notes said: the pad was levelled to the average of the old slope round it, 39.96 m, while
  the highland track 13.9 m away runs at 53.12 m, 13.2 m above the yard. In `highlands::plan()`
  (`include/outland/world/highlands/Tracks.hpp`) a site with a track passing within 6 m of its level ground now stands
  level with that track (if they differ by more than 1 m), and the tracks are laid again, so any that end on a moved
  site meet it. The trailer, its pickup (`at(-7, 5)`), woodpile, outhouse and mailbox are placed on the pad at load, so
  they rise with it; nothing in the map stands there. Of the other sites, none had a track that close and that far off.
  Test: `outland_highlands_tests` checks every site with a track close by is within 1 m of it (fails without the fix:
  "13.9 m from its track, 13.2 m below it"). Pic after: `bug-reports/pics/bug-048-after-trailer.png` (the yard level with the road).
- **Status:** fixed (Claude funny-allen, `claude/funny-allen-n353ah`, 2026-12-26); not yet on main

### BUG-047 — Cars sink into paved squares as if the paving were water
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42 CI artifacts), seen on the Windows x64 build
- **Platform:** Windows (the maintainer is also running the newest APK)
- **Area:** Fora Haveno (the far north-west harbour town): vehicles on its paved quay/square
- **Severity:** major
- **What happens:** A red sedan sits half-sunk in the cobbled paving. In one shot it's level with its wheels
  and sills below the stones. In the other its nose is buried and it's tilted forward, the rear wheel up
  on the surface. Player: "It's like the pavement is water for vehicles." The car is floating/settling as
  if in the sea, not resting on the paving. Seen twice in one session (MON 10:20 and 10:54), once with
  1 wanted star. The square is beside the road, with a dark green clapboard building with a yellow sign,
  a lamp post, the sea and a quay railing behind. Coloured terraced shops (La Rigla Kovo, Feraĵvendejo)
  and a church on the hill are nearby.
- **Expected:** Cars drive and park on paved squares and quays exactly as on the road.
- **Repro steps:** Drive (or let a traffic car drive) off the asphalt onto the paved square by the sea and stop.
- **Notes:**
  - Pics `bug-reports/pics/bug-047-car-sunk-square-a.jpg` and `-b.jpg` (photos of the Windows screen).
  - "Like water" points at the vehicle water/buoyancy path: places where the **terrain** under a paved
    model is at or below sea level (quays, the dredged harbour edges, cut pads) may count as sea for cars,
    even though a paved model sits on top. Compare how BUG-004 (0d8c6fa) taught vehicles the Strando pier
    deck: `src/game/vehicles/VehicleSystem.cpp`, `src/world/physics/WorldCollision.cpp` (~line 319, the
    car-over-water check), `src/world/repairs/Pier.cpp`. A general fix should take the walkable surface
    (model floor) for vehicle ground and water, not the terrain/sea level alone.
  - Related: BUG-004 (pier deck), `bug-reports/2026-12-16-bug-session.md` #10 (car stuck at a lot edge),
    BUG-035 (sinking through the towboat deck).
  - **Town: Fora Haveno** (confirmed by the maintainer). Its ground is laid out in
    `include/outland/world/fora_haveno/Town.hpp`: two levels, the quay and its street at `low =
    sea_level + 3` and the upper town at `high = low + 2.6`, the berth dredged to `sea_level - 7`, the
    square at `square_half 25, square_z0 34.5`. The town's code is in `src/world/fora_haveno/`. Its quay
    apron is also listed as paved in `include/outland/world/kabo/Kabo.hpp` (`quay_box`). Check that the
    car's ground/water sampling sees these raised levels (the terrain hook) and not the berth/sea beneath.
    BUG-035 (sinking through the towboat deck) is in the same town.
- **Resolution:** Not the water, as it turned out: nowhere there counts as sea. Cars rested on the **land** under
  the paving, and Fora Haveno's quay apron and square are paving models laid over it, 0.15 to 0.67 m above the land, so
  cars sat that deep in them. The game's vehicle surface (Renderer.cpp, `bind_surface`) now takes
  `WorldCollision::paving`: the floor of any model at least 2.4 m across, not a building or tree, lying within 1.2 m
  above the land (aprons, squares, quays, paved pads, kerbs), never props, walls or monuments. A roof still wins for a
  car coming down from the air; the parking garage keeps its own. Parked cars cost nothing (they don't ask for the
  ground). Test: `outland_vehicle_paving_tests` (parked on, and driven onto, the apron and the square). Pic after:
  `bug-reports/pics/bug-047-after-apron.png` (the red sedan on the cobbles, wheels on the stones).
- **Status:** fixed (Claude funny-allen, `claude/funny-allen-n353ah`, 2026-12-26); not yet on main

### BUG-034 — Fajrejo: the dirt road and the shop's paving flicker into each other where they meet
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** Fajrejo, before Vilaĝa Vendejo (about x -1680, z -45)
- **Severity:** cosmetic
- **What happens:** Ragged brown stripes show through the paving, and change as the camera moves.
- **Notes:** The two surfaces lie at almost the same height. Seen on a PC with software rendering; not checked on a phone.
- **Fix (funny-wozniak):** the "paving" is a 16 m wide gravel road the dirt tracks run onto; the gravel is now cut at the
  track's edge (`world::roads::give_way`, as BUG-050). The dev build's flicker check marked that edge before, and nothing after.
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/funny-wozniak-q3e1ee` (2026-12-26)

### BUG-055 — Verda City: replace the plain boxy brick blocks south of downtown
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** all (seen on Windows)
- **Area:** Verda City, just south of downtown near Stela Turo and the south bus stop (the crossroads with the zebra
  crossings at TUE 16:27)
- **Severity:** major (design: the capital's look)
- **What happens:** Player: "We need to replace these buildings." The blocks round the crossroads are plain
  four-storey boxes: flat brick or tan walls, a pale stone band at each floor, rows of tiny identical windows, one
  small door, flat roofs with no detail. They read as placeholders next to the newer models elsewhere (the Chicago
  neighbourhood's walk-ups and three-flats, Kvartalo Verdana's arcaded blocks, the harbour terraces).
- **Expected:** Proper Verdan city buildings here: shopfronts and awnings at street level, varied heights and
  facades, real entrances, roof detail, and enterable where others are.
- **Repro steps:** Verda City → south of downtown, round the crossroads by Stela Turo / the south H stop.
- **Notes:**
  - Pics `bug-reports/pics/bug-055-verda-boxy-blocks.jpg` and `bug-055-map-context.jpg`.
  - I haven't pinned down which pieces these are. Likely the older generic city blocks (from `maps/verda_world.map` or
    an early city-kit apartment/office block), not the newer `walkup_*` / `three_flat` / `verdan/` models placed in
    `src/dev/VerdaWorldKit.cpp`. Find them by position in the running game (the dev build's collision audit or
    asset picker) before replacing.
  - Good replacements already in the kit: `verdan/` (Kvartalo Verdana's Arkadaj Blokoj and Insulaj Domoj), the
    Chicago walk-ups, `suda/harbour_row_*` terraces. Or a new downtown set in `tools/generate_city_kit.py`.
  - Possibly the same buildings as **BUG-054** (Verda City flickers on Windows). The cityfix handoff names a
    walk-up whose window glass sits 4 cm in front of the brick. New models should put windows *into* the wall
    (recessed) or ≥ 10 cm proud, not 4 cm, so they never depth-fight.
- **Fix:** They were five downloaded models, 22 blocks in all: six in Verda City, eight in Roka, four each in Suda Haveno
  and Espera. All are now our own (`docs/flats.md`, `OUTLAND_FLATS`): shopfronts and awnings on the street, balconies,
  five different facades and roofs, windows set 22 cm into the wall, and halls to walk through. Lit up after dark.
  The flats upstairs and the shops can't be entered. Not tried on a phone.
- **Status:** on `main` (checked 2026-12-30); fixed on `claude/happy-mayer-l7w0db`

### BUG-066 — LAN: every player sees different people, gangs and traffic
- **Reported:** 2026-12-30 (maintainer: "LAN was a disaster... the npcs didnt match")
- **Platform:** LAN, all. **Severity:** major
- **What happens:** each game ran its own bodies near its player, so two friends in one street saw different people.
- **Fix (funny-wozniak):** the nearest player's game runs each body, gang member and moving car, and the others show it where
  that game has it. Hits, deaths, hospital and prison are shared. `docs/lan-npcs.md`, `OUTLAND_LAN_PEOPLE` (protocol 7: everybody needs
  the same version). Test: `outland_lan_people_tests` (189 of 616 out of place before, 0 of 726 after).
- **Status:** fixed on `main` (2026-12-30), switched on at the maintainer's word; not tried between real machines yet

### BUG-065 — LAN: friends are drawn facing backwards
- **Reported:** 2026-12-30 (maintainer: "Players were facing the wrong way")
- **Platform:** LAN, all. **Severity:** major
- **What happens:** `LanPlay` turned every friend's body half round (+180 degrees): they walked and aimed backwards.
- **Fix (funny-wozniak):** the half turn is gone (`src/game/lan/LanPlay.cpp`). Test: `outland_lan_cars_tests`.
- **Status:** fixed on `main` (2026-12-30)

### BUG-064 — Marŝtono: the road in from La Ringo is a mess; make it one road, Codex-style
- **Reported:** 2026-12-26
- **Version:** newest build from `main`, Windows x64
- **Platform:** all
- **Area:** the road from La Ringo (the ring highway) out to Marŝtono's bridge, south-west of Roka / Sablovalo
- **Severity:** minor (design / layout; companion to BUG-063)
- **What happens:** Player: "The road in from La Ringo is a mess. It just needs to be one road. Preferably in the Codex
  style." Instead of a single road, the way in is several overlapping pieces: an off-slip from the ring's outer
  carriageway, an on-slip back onto it, a short link road ("aisle") between them like a rest area, then the approach
  road out across the island to the cliff and the bridge.
- **Expected:** One road. A single clean junction off La Ringo (built like Codex's junctions: one surface with the
  approach clipped to the ring, no overlapping strips, kerbs/coping following the bank), then one road straight out to
  the bridge, which stays as it is. With BUG-063, one line from La Ringo over the bridge into the town's cross street.
- **Repro steps:** Drive La Ringo's south-west side to the Marŝtono turn-off.
- **Notes:**
  - Layout: `include/outland/world/insulo/Insulo.hpp` ~line 41: the baked point lists `off` (7 points), `on` (7), `aisle`
    and `approach` ("worked out once from the terrain", `docs/coast.md`), laid in `src/world/insulo/Insulo.cpp` ~line 47
    as `RoadType::Ramp` × 2 + `Asphalt` × 2. The terrain banks for them are in `TerrainHeight.cpp` (Insulo's land function).
  - "Codex style": `src/engine/junctions/Surface.cpp` / `Bank.cpp` (commit 35dc610, used for the roundabout approaches
    via `src/engine/render/HighwayRender.cpp`). Approach strips are split against the polygon of the road they meet and
    emitted once (no flicker, see BUG-054), with continuous coping along the bank. Build the Marŝtono turn-off as one
    such junction: either a plain T off the ring (if traffic rules allow on La Ringo) or a single slip that becomes the
    approach, not slip + link + slip.
  - Keep the road's 7% limit and its ends pinned to the ring and the deck (as the comment says). Check ring traffic
    and nav (`src/world/roads/RoadGraph.cpp`, the highway network) still join it after the change.
- **Status:** fixed (2026-12-26). One T-junction on La Ringo and one road straight out to the bridge; both slip roads and
  the link are gone. The junction is one surface flaring into the ring (`src/engine/junctions/Mouth.cpp`), with the
  gravel verge cut back to it and a give-way line. Both carriageways turn off there now, so its signs changed too.

### BUG-063 — Marŝtono: drop the big loop round the islet; line the bridge up with the first street
- **Reported:** 2026-12-26
- **Version:** newest build from `main`, Windows x64
- **Platform:** all
- **Area:** Marŝtono, the town islet off the south-west bay: the road from the high bridge into the town
- **Severity:** minor (design / layout)
- **What happens:** Player: "The bridge is perfect. The large loop on the island is not. I want the bridge to line up
  with that first street." On the map, the road comes off the bridge onto the islet's north-east headland, then
  swings right round a big loop over the islet's north side (most of the way round the town) before it reaches the
  streets in the middle.
- **Expected:** Keep the bridge exactly as it is. Off its end the road runs **straight on, in line with the bridge**,
  into the first town street, so the bridge and that street form one line into the town. No loop.
- **Repro steps:** Map → zoom on Marŝtono (south-west). Or drive across the bridge from La Ringo.
- **Notes:**
  - Pic `bug-reports/pics/bug-063-marstono-loop-map.jpg`.
  - Layout: `include/outland/world/insulo/Insulo.hpp` (~lines 96–135): the bridge lands at `landing_angle = -43°`,
    `landing = 250` m from the islet's middle. Then `curve()` (a 20 m bend right), `descent()` round the rim
    (`rim = 262`, from -48° to `descent_to = -159°`), then `street()` (the main street from the descent's foot through
    the middle to the harbour at 21°). Built in `src/world/insulo/Insulo.cpp`. The terrain cut follows the same
    functions in `TerrainHeight.cpp`.
  - **Why the loop exists, and the catch:** the bridge deck is at `deck = sea_level + 45` (the Verdan-law ship clearance)
    and the town at `town = sea_level + 9`, so the road must lose **36 m**. The loop spreads that over ~500 m (7.3%).
    Straight from the landing to the islet's middle is only ~250 m (≈14%), too steep.
  - Ways to keep the bridge and go straight:
    1. A straight ramp road on the bridge's line, as a stepped viaduct/embankment down from the abutment into the
       first street, continuing **past** the middle if needed to keep ≤ 8%, with the street grid laid along that line.
    2. Re-plan the town's streets so its first (main) street *is* the bridge's line (-43° → 137°), with the descent along it.
    3. Let the last spans before the abutment slope down (the clearance only matters over the channel), so less
       height is left to lose on the islet. Check this against the "perfect" bridge first.
  - Check after: the harbour road to the quay (`harbour_angle`), the lighthouse track (`lighthouse_angle`), Mafio /
    Signage / title-flight / LAN-opening references to Marŝtono (`src/game/...`), and the map file.
- **Which street (maintainer, same day):** "the short street pointing toward the bridge". That's the **cross
  street** through the square (`src/world/insulo/Insulo.cpp` ~line 110–115: `cross(±172, …)` along `n`, perpendicular to
  the main street's direction `d`). Its north-east arm points up toward the headland. The main street runs foot
  (-159°) → middle → harbour (21°), so the cross street lies at about **-69° / 111°**, while the bridge lands at **-43°**.
  Make the bridge and that arm one straight line: either swing the town's street plan about the middle by ~26° so the
  cross street points at -43° (the bridge's line, `landing_angle`), or keep the plan and bring the road off the bridge
  straight onto the arm's end. Then drop `curve()`/`descent()` and the loop. The 36 m drop (above) still has to be
  taken on that straight line, on a ramp or viaduct that meets the arm level at the town.
- **Status:** fixed (2026-12-26). The bridge has not moved. Off it the road runs straight on, on the bridge's line, down
  the hill into the square, and on toward the lighthouse; the loop is gone. The 36 m drop was too steep for that, so
  the town's ground is built up by 9 m (18 m above the sea): the hill is 12.9%, and so is the main street down to the
  quay. The houses up the hill stand on level plots. A car, a pickup and a big rig drive it both ways
  (`outland_marstono_drive_tests`), and `outland_coast_tests` checks the line, the slopes and every house's ground.

### BUG-060 — Headlights go out when driving uphill
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** all (seen on Windows)
- **Area:** night rendering, the player's headlights (also the bus and towboat, which use the same call)
- **Severity:** minor (with BUG-059 it makes night driving on hills dark)
- **What happens:** Player: "When I go uphill the headlights go out." On a rising country highway at night, the road
  ahead of the car is completely dark. No headlight pool at all. TUE 23:38.
- **Expected:** The headlights light the road ahead on any slope, uphill, downhill and on crests.
- **Repro steps:** At night, drive up any hill (e.g. the highways out of Verda City). The light ahead vanishes as the
  road starts to climb.
- **Notes:**
  - Pic `bug-reports/pics/bug-060-headlights-uphill.jpg`.
  - **Cause (from the code):** `draw_headlights()` in `src/world/sky/DayNight.cpp` (~line 195) builds the pool from a
    **level** forward vector (`{sin a, 0, cos a}`) and places a flat 9 × 4.5 m disc 10 m ahead at **the car's own height
    + 0.12 m**. Uphill, the road 10–19 m ahead is higher than that, so the disc is under the road surface and the depth
    test hides it. (Downhill it floats above the road instead.)
  - Quick fix: sample the ground at the pool's points (`TerrainHeight::sample` / the road surface) and lay the disc on
    it, or tilt it to the car's pitch. Proper fix: the real headlight spotlights proposed in **BUG-059**, which light the
    road wherever it is.
- **Status:** fixed (2026-12-26). The pool of light is laid along the ground ahead of the car, row by row, so it climbs and
  drops with the road; the same for the buses. The towboat's stays level, on the water. How the light itself looks is BUG-059.

### BUG-052 — Ball games: fans' cars jam the streets instead of using the ballpark's car park
- **Reported:** 2026-12-26
- **Version:** newest build from `main` (52d6d1c5 / PR 42), Windows x64
- **Platform:** Windows
- **Area:** La Verda Basballigo game days, seen at Roka's ballpark (Verda City at Roka, top of the 1st, TUE 13:12–13:15).
  Applies to every park.
- **Severity:** major (blocks traffic; looks broken)
- **What happens:** Player: "Baseball parking needs a fix. In Roka's case they have a complete parking lot right out
  front that needs to be utilized. If other fields don't have a lot that close then we need to make one."
  During the game, fans' cars are crammed along the street outside the police station and double-parked or stopped
  in the traffic lanes, all heading the same way. Meanwhile the ballpark's own big car park out front holds only a
  handful of cars and the two club buses.
- **Expected:** Fans drive into the ballpark's car park and fill its bays (overflow to a nearby lot), and the
  streets stay clear. Every park has a car park close to its gate. Where one is missing, build one.
- **Repro steps:** Be near Roka's ballpark (or any park) when a game starts. Fans set off ahead of first pitch.
- **Notes:**
  - Pics `bug-reports/pics/bug-052-roka-fans-cars-in-street.jpg`, `bug-052-roka-ballpark-lot.jpg`.
  - **Cause (from the code):** fans' cars use the generic `LifeSimulation::parking()` in
    `src/game/life/LifeTraffic.cpp` (~line 71). It takes the **nearest road to the park's door** (the gate,
    `world::ballpark::gate`), tries 11 kerbside slots 6.5 m apart, then a small ring (6–16 m) round the gate. When all
    are taken it falls back to `spot = road.point`, **the middle of the road**. With hundreds of fans
    (`world::ballpark::rows * seats_per_row`, Renderer.cpp ~line 12249 "The town turns out"), most cars end up stacked
    in the street.
  - Fix idea: give each ballpark a list of car-park bays in its model frame (`include/outland/world/Ballparks.hpp`,
    next to the bus bays and `gate`; the lot is in `ballpark()` in `tools/generate_city_kit.py`). Add a
    `PlaceKind::Ballpark` branch in `parking()` that hands out a free bay, then an overflow lot, and never the road
    point. Also make the final fallback never park on the carriageway for any place.
  - Check all five parks (`world::ballpark::parks`). Those whose model car park is small, or far from the town's
    streets (Verda City, Espera, Porto Luma, Suda Haveno), need a bigger lot or an overflow lot built by the world kit
    (`ballparks()` in `src/dev/VerdaWorldKit.cpp`).
- **Status:** fixed (2026-12-26). Every park has 48 bays on its own ground, and fans use them first, nearest the
  gate; when they are full, the nearest free kerb. No parking place is given out in a traffic lane any more, for anywhere on
  the island. (A car that gets stuck on the way is still left where it stopped, as before.) With the biggest crowd the game sends, 48 cars stood in the lanes at three of the parks before, and none do now
  (`outland_ballpark_parking_tests`, `outland_ballpark_driving_tests`; docs/ballpark_lots.md).

### BUG-046 — Windows: the picture flickers
- **Reported:** 2026-12-26 (the maintainer, playing LAN: "Windows, everything was flickering"; fine on the phone)
- **Version:** `main` at 52d6d1c
- **Platform:** Windows (the first cause: every platform)
- **Severity:** major
- **What happens:** The whole picture flickers while playing.
- **Expected:** A steady picture, as on the phone.
- **Notes:** Two causes found by running the Windows build and comparing its frames. (1) Seen from the air (the menu's
  flight, the LAN film, the Battle Royale drop), every 128 m whole fields dropped out for a few frames: the far, coarse
  land was thrown away before its finer land was built (`TerrainWorld::update`). Seen and fixed; test in
  `test_verda_layout.cpp`. (2) PCs never waited for the monitor (no vsync), unlike phones and browsers, so pictures
  changed while they were being shown. That one needs a real monitor to see. `OUTLAND_VSYNC=0` turns waiting off. Also:
  laptops with two graphics chips now ask for the fast one, and the LAN socket no longer stops reading when a player
  has left (`SIO_UDP_CONNRESET`). If it still flickers, `%APPDATA%\OUTLAND\outland.log` names the graphics card.
  **Not covered here:** Verda City's overlapping roads (BUG-054), which flicker for another reason and are still open.
- **Status:** fixed (2026-12-26) as far as it can be seen without that PC; to be confirmed on it

### BUG-045 — Main menu on phones: static in the strips beside the picture
- **Reported:** 2026-12-26 (seen in the maintainer's screenshot)
- **Version:** `main` at 52d6d1c
- **Platform:** Android, screens wider than 16:9
- **Severity:** minor
- **What happens:** Black and white static at the left and right edges of the main menu.
- **Expected:** Black, or the picture.
- **Notes:** The menu over the flight never cleared the screen itself, only what the picture covered.
- **Status:** fixed (2026-12-26); to be confirmed on the phone (no phone here)

### BUG-044 — LAN: a game on another protocol version is invisible in the games list, with no word why
- **Reported:** 2026-12-25 (Claude, the same audit)
- **Version:** `claude/funny-wozniak-q3e1ee` at 88bfdc5
- **Platform:** all (most likely a phone on an older APK with a laptop on a newer build)
- **Area:** LAN discovery (`src/net/LanProtocol.cpp`, `unpack`)
- **Severity:** minor (confusing, not broken)
- **What happens:** A beacon whose protocol version differs (4 without `OUTLAND_LAN_ONLINE`, 5 with it, and older APKs)
  fails `unpack` and is dropped, so the game simply isn't listed. A player whose friend's game doesn't show has no
  way to know they need the same build.
- **Expected:** The games list shows it greyed out: "NAME - another version of OUTLAND (update both)".
- **Notes:** Read the magic and version first, and list a mismatched beacon by its sender's address without decoding
  the rest. funny-wozniak's area.
- **Status:** fixed (2026-12-25)

### BUG-043 — LAN: a Windows host with several network adapters may beacon on the wrong one, so phones never see its game
- **Reported:** 2026-12-25 (Claude, a cross-platform audit of the LAN code at the maintainer's request)
- **Version:** `claude/funny-wozniak-q3e1ee` at 88bfdc5 (LAN online)
- **Platform:** Windows host, phones joining; found by reading the code, not yet seen
- **Area:** LAN discovery (`src/net/LanSocket.cpp`, `src/net/LanSession.cpp`)
- **Severity:** major (a phone and a laptop on the same Wi-Fi can't find each other)
- **What happens:** Beacons go only to the limited broadcast address `255.255.255.255`
  (`Address::broadcast`). Windows sends that out of one adapter only, the one with the lowest metric. On a laptop
  with a VPN, Hyper-V or WSL adapter, that is often not the Wi-Fi, so the beacon never reaches the phones.
- **Expected:** Every phone on the Wi-Fi sees the laptop's game.
- **Notes:** The usual fix: also send to each up, broadcast-capable adapter's own subnet broadcast address
  (`GetAdaptersAddresses` on Windows, `getifaddrs` on Android and Linux), and a "join by address" field as a
  fallback. Windows also asks once to let the game through its firewall: if that is refused, nothing is heard
  either; worth a line in `docs/lan-play.md`. funny-wozniak's area (src/net/).
- **Status:** fixed (2026-12-25): the host also calls on each adapter's own subnet. Compiled for Windows, not tried there yet

### BUG-042 — LAN Explore: a friend's own car can show as another car, or not at all
- **Reported:** 2026-12-25 (Claude, from reading the code; not seen in play)
- **Version:** `main` at 544a767d
- **Platform:** PC / Android (LAN)
- **Severity:** major in LAN Explore
- **What happens:** A driver's car is sent as its place in the game's list of vehicles. Bought cars, company boats and
  other spawned vehicles make that list differ from game to game, so the number can mean another car.
- **Expected:** Everyone sees the car that is really being driven.
- **Notes:** `game::lan::LanPlay::follow_car`, docs/lan-play.md.
- **Status:** on `main` since PR 40: the car is known by its own name, and stood in for when the other game has none like it (`tests/integration/net/test_lan_cars.cpp`)

### BUG-041 — LAN: whoever loads slowest is dropped from the match, and can't come back
- **Reported:** 2026-12-25 (Claude, measuring LAN play for the maintainer)
- **Version:** `main` at 544a767d
- **Platform:** PC / Android (LAN)
- **Severity:** major (an 8-player evening would likely lose somebody at the start)
- **What happens:** A game can't answer the network while the world loads, and a player silent for 8 seconds is dropped.
  With three real games on one PC, the slowest was dropped each time. Joining a running match is refused.
- **Expected:** Everyone who was in the lobby plays, however slow their phone.
- **Notes:** `OUTLAND_LAN_ONLINE` (docs/lan-play.md). Still there with it off.
- **Status:** fixed (2026-12-25)

### BUG-040 — Altverdo trailer lot: the pickup is parked half inside the lean-to woodshed
- **Reported:** 2026-12-25 (Claude, playability sweep 2: every vehicle spawn on the built island)
- **Version:** `main` at 4a4cdfe
- **Platform:** all
- **Area:** the Altverdo back road's trailer lots, (-1765.6, -1240.9): `vehicle_spawn_truck_altverdo_lot_9`
- **Severity:** minor (looks wrong; the truck drives out freely)
- **What happens:** The trailer's pickup spawns with its bed inside the lean-to woodshed beside it; the shed's roof
  runs through the truck. Pic `bug-reports/pics/bug-040-pickup-in-woodshed.png`.
- **Expected:** The truck parked clear of the shed.
- **Notes:** `mountain_trailer` (`src/dev/VerdaWorldKit.cpp`) sets the car's spawn without claiming its spot, so
  `creator_city_country_woodpile_kit11`, laid later, can land on it. Claiming the spot shifts the kit's later
  spot-finding across the island, so fix it with a kit pass, mirrored into the map.
- **Resolution:** The pickup stays; the woodpile moved to the trailer's far end, clear of its front door (`woodpiles_off_pickups`, one of the
  kit's last passes: moved any earlier, the woods planted after it would all shift). One line of
  `maps/verda_world.map` changed. `outland_world_kit_tests` checks all three trailer lots.
- **Status:** fixed (Claude, `claude/funny-wozniak-q3e1ee`, 2026-12-25)

### BUG-038 — Metiejo workshop shed (west of Espera): the homestead's fence runs through the inside of the shed
- **Reported:** 2026-12-25 (Claude, the playability sweep)
- **Version:** `main` at 4a4cdfe
- **Platform:** found on the built world (all platforms)
- **Area:** the homestead with the Metiejo workshop shed, about (-1681, -198), in Espera's countryside
- **Severity:** minor (hidden from outside; may stop you walking to the back of the shed)
- **What happens:** The homestead's fence runs into the shed's sides and on along its inside, about 1.3 m from
  its back wall: four closed fence pieces and an open one inside the shed's walls (map ids
  `creator_urban_fences_low_wooden_fence_wooden_fence_closed_kit87`, `..._kit88`, `..._open_kit47` and two
  more on that line).
- **Expected:** The fence stops at the shed's walls.
- **Notes:** The fence and the shed are both laid by the world kit (`src/dev/VerdaWorldKit.cpp`) and mirrored into
  `maps/verda_world.map`: fix it in both, or the kit puts it back. Pic `bug-reports/pics/bug-038-shed-back.png`
  (the fence meeting the shed's sides).
- **Resolution:** One of the kit's last passes (`fences_out_of_sheds`) takes out the five pieces inside a workshop shed
  and slides the one through each side wall along to end at it. The same in `maps/verda_world.map`: five lines
  out, two moved. `outland_world_kit_tests` checks both workshop sheds.
- **Status:** fixed (Claude, `claude/funny-wozniak-q3e1ee`, 2026-12-25)

### BUG-039 — Town squares: a street light stands in the mouth of every path into the square
- **Reported:** 2026-12-25 (Claude, the playability sweep: a walk round each town)
- **Version:** `main` at 4a4cdfe
- **Platform:** all
- **Area:** the squares of Espera, Porto Luma, Suda Haveno and Roka (`src/dev/VerdaWorldKit.cpp`)
- **Severity:** minor (you walk round it)
- **What happens:** Every block's kerb gets a light at the middle of each side. A town square's paths come in
  at exactly those points, so in all four county towns a light post stands dead centre in the mouth of each
  path, 16 lights in all.
- **Resolution:** On a square, the lights stand 9 m to one side of the path (as one already did beside the
  aquarium's door), in `county_town`, `roka_city` and `porto_luma_city`, with the 16 lights moved to match in
  `maps/verda_world.map`. Nothing else in the kit's world changed. They go to the side away from the bus
  shelters: on the other side, Roka's square light stood where a shelter goes and pushed it 3.5 m off its stop
  (`outland_street_furniture_tests` caught it); now every shelter fits in exactly as on `main`. `outland_world_kit_tests` checks that no
  light stands within 3 m of a square's path mouth (it fails without the fix). Pic
  `bug-reports/pics/bug-039-luma-square-before.png`.
- **Status:** fixed (Claude, `claude/funny-allen-n353ah`, 2026-12-25)

### BUG-037 — Lumkabo: the mailbox and both woodpiles are sunk into the hill
- **Reported:** 2026-12-25 (Claude, the playability sweep)
- **Version:** `main` at 4a4cdfe
- **Platform:** all
- **Area:** Lumkabo, the village on the cape (`src/world/kabo/Kabo.cpp`)
- **Severity:** minor (looks wrong)
- **What happens:** The mailbox by the store and the two woodpiles were put at the height of the street's top
  (−10). But the street slopes past the store, so the mailbox stood 0.7 m into it. The woodpiles stood in the
  gaps between the top row of houses, on the hill behind their level pads: 5.3 m and 7.7 m into the hillside,
  out of sight.
- **Resolution:** The mailbox stands on the ground where it is. The woodpiles moved onto the back of two
  houses' level pads (x 1480 and 1612), behind the houses. `outland_coast_tests` now checks that every small
  country prop in Lumkabo stands on the ground (it fails on the old placement).
- **Status:** fixed (Claude, `claude/funny-allen-n353ah`, 2026-12-25)

### BUG-035 — Fora Haveno: walking onto the moored towboat, you sink through her deck and swim inside the hull
- **Reported:** 2026-12-24 (Claude, playing a new game before a merge)
- **Version:** `main` at d3577ba4 with `claude/funny-allen-n353ah` (d47bbdf0); nothing in either changes the boat
- **Platform:** seen on a PC; not checked on a phone
- **Area:** Fora Haveno's quay, a few steps from where a new game starts
- **Severity:** major (the first thing a new player can walk onto)
- **What happens:** In a new game, holding forward from the start walks you off the quay onto the towboat. You stand
  chest-deep in her deck, and a little later swim inside the hull, with "SHIFT to swim faster". Seen in two runs out of two.
- **Expected:** You stand on the deck, or can't get aboard.
- **Cause:** Not the swimming code, as first guessed. While someone falls, the game looked for a floor only under
  where their feet were after the frame's fall, so on a slow frame they could pass a thin floor between two
  frames. At 30 frames a second, 106 of 532 test drops went through the towboat's deck, and 164 of 1332 test
  falls went through other models around the island. At 60, none on the deck and 33 of 1332.
- **Fix:** The floor is looked for from where the feet were before the frame (`WorldCollision::landing_height`).
  The same drops, at every frame rate tried: none go through. Fora Haveno's test has the towboat's deck in it.
- **Still so:** There is open water between the quay and the hull, and you can fall in it. JUMP climbs out from
  every place in it that was tried (299).
- **Status:** fixed on `main` (504f2694, 2026-12-25); played on a PC, not on a phone

### BUG-013 — Vehicle interiors need a second look
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** vehicle cabins, all vehicles (seen on the white box van with the green stripe, Verda City)
- **Severity:** minor (visual)
- **What happens:** Through the windscreen and side window the cab is nearly empty: two dark, blocky seat
  backs on a plain grey floor, with no dashboard, steering wheel or door panels to speak of. The driver
  sits low and small in that space. Screenshots at MON 09:55 (from the front) and 09:58 (from the side).
- **Expected:** Player: "Interiors of vehicles need a second look." Cabs that read as real interiors:
  a dashboard and steering wheel, shaped seats, door cards, and the driver sitting naturally at the wheel.
- **Notes:** Pics `bug-reports/pics/bug-013-van-cab-front.jpg` and `bug-reports/pics/bug-013-van-cab-side.jpg`.
  These are Codex's vehicle designs: bodies from `tools/vehicle_coachwork.py`, `tools/vehicle_panels.py` and
  the `tools/generate_*` vehicle scripts; seat and roof heights in `include/outland/game/vehicles/Cabin.hpp`;
  seated drivers in `include/outland/characters/SeatFit.hpp` and `draw_driver` in
  `src/engine/render/Renderer.cpp`. Under `AGENTS.md`, Codex's vehicle work wins conflicts, so improve the
  cabins inside those designs rather than replacing them.
- **Resolution:** An interior kit fitted inside every cab, Codex's bodies untouched
  (`OUTLAND_CAB_INTERIOR`, `docs/cab-interior-handoff.md`).
  - **What's in it:** carpet and a footwell, a dashboard with its binnacle, gauges and a screen, a
    three-spoke steering wheel, shaped front seats with bolsters and headrests, a centre console with a
    gear lever, and door cards with armrests.
  - **Fitted to each body:** rays from the driver's seat find the doors and the windscreen in the body's
    own mesh.
  - **Cost:** one mesh per vehicle type (552 triangles), one draw call per vehicle within 35 m.
  - **Drawn before the body:** its window glass would hide anything drawn after it.
  - **Test:** `outland_cab_interior_tests` fits all 16 cab types headlessly.
  - **Pics:** `bug-reports/pics/bug-013-after-van.png` (as the player's front shot),
    `bug-013-after-sedan-side.png`, `bug-013-kit-cutaways.png`.
  - **Not done:** the driver's hands don't hold the wheel, and from the cab view the dash sits just under
    the screen's edge.
- **Status:** fixed (Claude, `claude/funny-allen-n353ah`, 2026-12-24); needs a look on a phone

### BUG-031 — Truck depot: drawn as the old truck_depot.glb, collides as the new Transporto hall
- **Reported:** 2026-12-24 (Claude, the collision audit, BUG-020)
- **Version:** `claude/funny-allen-n353ah` with `main` of 2026-12-24
- **Area:** Verda Transporto's depot (`OUTLAND_TRANSPORTO`)
- **Severity:** major if confirmed in game: you would drive into walls you can't see
- **What happens:** `OUTLAND_COLLISION_AUDIT=1` reports `civic/truck_depot.glb` drawn as itself (18 meshes,
  9 m tall), while `MeshCollisionLibrary::get` collides it as `assets/transporto/depoto.glb` (1 mesh, 14.4 m
  tall). Either something else draws the new hall over the old model, or the old model is drawn and the
  new hall's walls are invisible.
- **Expected:** One building, drawn and solid the same.
- **Notes:** Check in game at the depot. If the new hall is drawn by another path, the audit should learn
  it (`drawn_model_path()`). claude/happy-mayer-l7w0db's area.
- **Resolution:** Not a real mismatch: the audit missed a swap. The renderer draws the new Transporto hall
  wherever the old depot stands, through `game::transporto::display()` in the static world's draw lists,
  which the audit didn't know about. The same function swaps two 68 m parking slabs, by position, for
  `dungado.glb` and `floto.glb`: both flat, within 2 cm of the slab, so as solid as what is drawn. The
  depot's unconditional swap is now in `drawn_model_path()` too, which the renderer and the audit share.
  - With BUG-030, `OUTLAND_COLLISION_AUDIT=1` reports **0 mismatches in 892 models**.
- **Status:** fixed (Claude, `claude/funny-allen-n353ah`, 2026-12-24)

### BUG-030 — Porto Luma's quay apron: drawn as the new terminal quay, collides as the old apron
- **Reported:** 2026-12-24 (Claude, the collision audit, BUG-020)
- **Version:** `claude/funny-allen-n353ah` with `main` of 2026-12-24
- **Area:** Porto Luma's cargo terminal (`OUTLAND_LUMA_PORT`)
- **Severity:** minor (check in game)
- **What happens:** `OUTLAND_COLLISION_AUDIT=1` reports `civic/quay_apron.glb`, drawn as
  `assets/luma-port/quay.glb` (1 mesh), still collides as the old apron (6 meshes). Their bounds agree to
  a centimetre, so the difference is in the detail: anything the new quay has and the old didn't (or the
  other way round) can be walked through, or stops you where nothing is drawn.
- **Expected:** What collides is what is drawn: `MeshCollisionLibrary::get` redirects the apron as the
  renderer does (`game::luma::apron_id` → `apron_model`), as it already does for the crane.
- **Notes:** The renderer's redirect is in `drawn_model_path()` (`Renderer.cpp`); the collision's is in
  `MeshCollisionLibrary::get` (`MeshCollision.cpp`). claude/happy-mayer-l7w0db's area.
- **Resolution:** A real mismatch. `MeshCollisionLibrary::get` (`src/world/physics/MeshCollision.cpp`)
  redirected Porto Luma's crane to the new gantry but not the quay, so the quay stayed solid as the old
  apron while the new one was drawn. It now redirects the apron to `assets/luma-port/quay.glb` as the
  renderer does. `outland_luma_port_tests` checks it (it fails without the fix).
- **Status:** fixed (Claude, `claude/funny-allen-n353ah`, 2026-12-24)

### BUG-020 — The dev collision audit (OUTLAND_COLLISION_AUDIT=1) crashes and flags swapped models
- **Reported:** 2026-12-23 (Claude, during the optimisation audit)
- **Version:** `main` at 9a4adde
- **Platform:** Linux dev build
- **Area:** dev tools, `src/engine/render/Renderer.cpp` (the `OUTLAND_COLLISION_AUDIT` block)
- **Severity:** minor (dev tool)
- **What happens:** `OUTLAND_COLLISION_AUDIT=1 ./outland` segfaults partway: it now runs before the window is
  created ("The GLFW library is not initialized"). Before it dies it reports 9 mismatches, all models the game
  swaps at load (skyline tower, Stela Turo, Workshop, the six trailers): it compares the collision mesh with the
  original model, while the game draws and collides with the replacement.
- **Expected:** The audit runs after the window exists and resolves the same model swaps the renderer does
  (`get_world_asset_model`), so a mismatch means a real difference between what's drawn and what's solid.
- **Notes:** See `docs/optimisation-audit-2026-12.md`.
- **Resolution:** Two separate faults.
  - **The crash was the game's log, not the audit.** `src/platform/Log.cpp` stamped every line with
    raylib's `GetTime()`. Once the window has closed, GLFW is shut down, so `GetTime()` reported a GLFW
    error through this same log, which asked for the time again, until the stack overflowed. Any line
    logged after the window closed did it; the audit, which ends just after start-up, always did. The log
    now keeps its own clock (`std::chrono::steady_clock`). The audit no longer closes the window itself:
    the normal shutdown does that.
  - **The false mismatches:** the audit loaded each model's original file. It now checks the model the
    game really draws, from one function the renderer uses too (`drawn_model_path()` in `Renderer.cpp`),
    plus the police HQ's and the bank's replacements.
  - **Result:** `OUTLAND_COLLISION_AUDIT=1 ./outland` checks 892 models and exits 0, with no GLFW errors
    (before: exit 139 and 2,108 GLFW errors). It reports two real mismatches, logged as BUG-030 and
    BUG-031.
  - **Test:** `outland_log_tests`: the log writes, stamped, with no window open. raylib keeps GLFW's
    functions to itself, so the GLFW loop can't be set up without a display; the audit run above is the
    proof of the crash and its fix.
- **Status:** fixed (Claude, `claude/funny-allen-n353ah`, 2026-12-24)

### BUG-014 — Espera's entrance doesn't line up with the town's blocks
- **Reported:** 2026-12-21
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** Espera, the main road into town from the south (the north-south highway off the ring)
- **Severity:** major (layout)
- **What happens:** Driving north into Espera, the road runs straight into the middle of a row of brick
  buildings and their sidewalk, instead of meeting one of the town's streets. Houses stand at odd angles
  on either side of the approach. Screenshot at MON 10:19, with the map putting the player at 3 m W,
  1654 m N, just south of Espera.
- **Expected:** The entrance road meets the town on one of its streets, in line with the block grid. Player:
  "The entire town might have to shift to make the entrance match the block system."
- **Notes:** Pics `bug-reports/pics/bug-014-espera-entrance.jpg` and `bug-reports/pics/bug-014-map-context.jpg`.
  The highway: `src/world/Highways.cpp` (around line 67, "from Espera's edge street"; Codex's `align()` at
  line 91 leaves Espera alone because "Espera already runs due north"). The town: `espera()` and
  `county_town(... "village_espera" ...)` in `src/dev/VerdaWorldKit.cpp` (around line 1455). Shifting the
  town also moves its places in `maps/verda_world.map` (mirrored by hand, see `docs/claude-handoff.md`),
  and Espera's bus stop, crews and other spots named in the kit. Codex's road alignment wins conflicts
  under `AGENTS.md`.
- **Resolution:** Espera's north-south streets run at x = -120, -40, 40 and 120, so no straight line
  at x = 0 could meet one. The highway now eases across from x = 0 to Espera's x = 40 street over its last
  140 m, after the ring's roundabout (`src/world/Highways.cpp`, `espera_street_x`). Its last 16 m are
  straight, so it meets the edge street squarely, and the curve is a smoothstep tangent to the road at
  both ends. The ring crossing and its interchange stay at x = 0.
  - The x = 40 street carries on through the town and up Strandvojo to Espera Strando, which was already
    on x = 40: one axis from the highway to the beach.
  - The town itself did not move.
  - In `maps/verda_world.map`: the highway's three old pieces became the kit's 50 along the bend. The
    pavement opens at the new mouth and closes the old one. A lamp moves out of the verge, and the Roko
    radio station moves 3 m west.
  - The kit now looks for a church on the island's north-south line from the east, so Espera's stays
    Orthodox and in the east, as the map has it.
  - Tested by `outland_highway_tests`: the highway meets Espera on one of its streets and still crosses
    the ring at x = 0. Pics `bug-reports/pics/bug-014-after.png`, `bug-014-after-approach.png`.
- **Status:** fixed (Claude, `claude/funny-allen-n353ah`, 2026-12-24)

### BUG-022 — New game: tapping USE through the skipper's words types into the name box
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** new game, the name and look screen
- **Severity:** minor
- **What happens:** USE tapped quickly through the talk goes on into the name box: the suggested name is wiped and replaced
  by "e".
- **Notes:** The box takes no typing for its first 1.5 s, and for as long as USE is still being tapped (`TypingGate`).
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/unit/campaign/test_arrival.cpp`.

### BUG-023 — First mission: the pink waypoint to the house hides the gold mark the tip tells you to follow
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** The long road out
- **Severity:** minor
- **What happens:** The tip says to follow the gold mark, but the house's pink waypoint sits on the same spot.
- **Notes:** Taking the job clears that waypoint. One the player set elsewhere stays.
- **Status:** fixed (2026-12-24, bd16bc1). Checked in the game.

### BUG-024 — Fora Haveno: the borrowed pickup is parked facing a tree, and street lamps stand in front of three parked cars
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** Fora Haveno
- **Severity:** minor
- **What happens:** The first thing a new driver does is drive into a tree, or into the lamp in front of the drive.
- **Notes:** The pickup faces the street; five lamps moved along the kerb. Every parked car can now drive straight out.
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/unit/fora_haveno/test_fora_haveno.cpp`.

### BUG-025 — Gang war news shows to newcomers who belong to no gang
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** everywhere on foot
- **Severity:** minor
- **What happens:** "… are driving on …" appears in the first minutes, about people the player has never heard of.
- **Notes:** Only gang members and police on duty get the news. Words said to the player still show.
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/integration/mafia/test_mafio.cpp`.

### BUG-026 — Continuing a game saved at the wheel puts you inside the car, with a gun drawn
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** campaign saves
- **Severity:** major
- **What happens:** The player comes back standing in the middle of the vehicle, pistol in hand though it was put away.
- **Notes:** They come back beside it, where its driver would get out, and the gun is in the bag.
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/integration/vehicles/test_vehicles.cpp`.

### BUG-027 — A parked car on a hill rolls all the way down when anything bumps it
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** vehicles, everywhere with a slope
- **Severity:** major
- **What happens:** Get out on the highland road, a car behind touches yours, and it rolls off by itself: 64 m the first time.
- **Notes:** Gravity pulled at any car going over 1.5 m/s, driver or not. With nobody in it, it now slides to a stop as on the flat.
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/integration/vehicles/test_vehicles.cpp`.

### BUG-028 — Continuing a game sends the borrowed pickup back to the house, however far away you left it
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** campaign saves, The long road out
- **Severity:** blocker
- **What happens:** Save half way over the highlands and you come back alone on the mountain. The pickup and the fish are up to
  3.6 km behind, and neither the goal nor the mark shows.
- **Notes:** Spawned vehicles aren't made again from the save. The slot now keeps where the pickup stands, its state and its fuel
  (`loan_at`). A game saved before this still starts with the pickup at the house.
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/unit/campaign/test_campaign.cpp`; checked in the game, after a restart and from the menu.

### BUG-029 — First mission: a parked pickup stands between you and the shopkeeper, so USE steals it and brings the police
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** Fajrejo, The long road out
- **Severity:** major
- **What happens:** Two pickups just like the player's are parked before the shop. USE a step too early takes one: wanted, seconds before
  the end of the first mission.
- **Notes:** The fish can be handed over from 10 m (it was 4.5), and there USE is the shopkeeper's.
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/unit/campaign/test_long_road.cpp`.

### BUG-032 — With a car parked beside the skipper, the shopkeeper or Ron, the hint says Enter vehicle though USE talks to them
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** hints on screen
- **Severity:** minor
- **What happens:** The hint names the wrong thing, and reads "[E] / E". A passer-by's name also shows through the talk box, and at the
  wheel it is half hidden behind the little map.
- **Notes:** The hint is the one for the person. Names show on foot only, and not during a talk. The radio's song title makes way for
  a message.
- **Status:** fixed (2026-12-24, bd16bc1). Checked in the game.

### BUG-033 — First mission: after wrecking the pickup nothing shows the way back to the skipper
- **Reported:** 2026-12-24 (found playing the opening through)
- **Platform:** all
- **Area:** The long road out
- **Severity:** major
- **What happens:** "Come and see me on the quay", from 4 km away with no car and no mark. Back quickly enough, the new pickup's door
  wouldn't open: it still counted as destroyed.
- **Notes:** The skipper is marked on the map, and the pickup is fully repaired.
- **Status:** fixed (2026-12-24, bd16bc1). Test in `tests/integration/vehicles/test_vehicles.cpp`; wrecked and driven again in the game.

### BUG-009 — Shops only serve you at the entrance; each shop needs its own NPC worker
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** shops everywhere (seen at La Forgesita Insulo, a pub/drinkejo at Espera Strando)
- **Severity:** major
- **What happens:** "USE - Shop: Pub" only shows near the front door. Walk inside to the bar and you
  can't buy anything. Screenshot at MON 15:16, with the map showing the player at Espera Strando.
- **Expected:** Player: "We need dedicated NPC worker for each shop." A clerk or bartender stands at
  each shop's counter, and you buy by walking up to them and pressing USE.
- **Notes:** Pics `bug-reports/pics/bug-009-pub-shop-at-entrance.jpg` and
  `bug-reports/pics/bug-009-map-context.jpg`. The cause is in `src/engine/render/Renderer.cpp` (around
  line 4225): a shop is served within 2.5 m of its door, or within 3.4 m of its `inside` point. That
  point is the building's purpose marker, which the world kit places about 2.6 m inside the front wall
  (`kit.purpose(... -half_d + 2.6F)` in `src/dev/VerdaWorldKit.cpp`), not at the counter or bar.
  Picolando and Freŝa already have clerks behind their counters, and La Ringo has a bartender; reuse that
  for every shop.
- **Fix:** every shop has a worker behind a counter, and that is where you buy; buildings with no counter got
  one. In the reported pub the bartender now stands at the bar at the back. The quay terraces still sell at a
  window, since nobody can go in (BUG-018). See [shop counters](counters-handoff.md).
- **Status:** fixed (2026-12-24), tests in `tests/unit/counters/` and
  `tests/integration/world/test_shop_counters.cpp`. Not yet tried on a phone.

### BUG-021 — Jumping goes through walls
- **Reported:** 2026-12-23
- **Platform:** all
- **Area:** everywhere (`WorldCollision::mesh_vault_target`)
- **Severity:** major
- **What happens:** "When the player hits jump, they can jump through walls."
- **Notes:** JUMP at something waist-high climbs over it. The way over it was checked against each model
  nearby by itself, so any one that was clear (a bin, a tree) let the player through all the others, and
  house walls weren't checked at all. Tried at 49,874 places round everything on the map: 11,908 climbs
  went through something solid before, none since; 1,645 climbs over low walls and in at windows remain.
  Tall fences can't be jumped through any more either. Over a rooftop's parapet the player now falls
  instead of landing on the street at once.
- **Status:** fixed (2026-12-23), tests in `tests/integration/world/test_mesh_collision.cpp`

The new pier, jetty and jukebox changes require `OUTLAND_REPAIRS=ON`. See [repair checks](repairs-handoff.md) for platform coverage.

### BUG-016 — Invisible barrier in the air by La Ringo's off ramp kills you when you jump it
- **Reported:** 2026-12-21
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** La Ringo (the roadhouse diner on the ring highway), its off ramp, vehicle collision
- **Severity:** major (sudden death)
- **What happens:** Player: "I ramped the off ramp by La Ringa diner, caught air and died abruptly." The car
  hit something invisible in mid-air and the crash killed the player. There are invisible barriers in
  the air there. No screenshot.
- **Expected:** A car that jumps off the ramp flies until it lands, with no solid shapes in empty air.
- **Repro steps:** Drive fast up the off ramp beside La Ringo so the car leaves the ground, and keep going.
- **Notes:** Candidates to check:
  - Collision boxes of the interchange's concrete banks and walls taller than the visible model: see
    "Interchanges look solid: concrete banks, slope paving" (8839c95) and the earlier invisible-wall fix,
    "Interchanges: no invisible wall at the ring's embankment edge" (ad3b5f5).
  - La Ringo's slip roads and forecourt (3c5f98d, ef5810b) and the rest-area pad in
    `src/world/Highways.cpp` / `src/world/roads/HighwayNetwork.cpp`.
  - Roadside signs and gantries whose collision box reaches higher or wider than the model.
  Also check why a single mid-air hit was fatal (crash damage at speed). Related: BUG-008 (interchange
  touch-up).
- **Progress:** 0d8c6fa checks vehicle contacts at flight height and bounds previously infinite post and small-prop tests. A controlled jump clears a low obstacle and still hits a tall one. The exact La Ringo launch and fatal impact have not been reproduced.
- **Fixed by:** nothing solid stands in empty air any more, and a car's jumps are smooth (`OUTLAND_AIRTIME`,
  [airtime](airtime-handoff.md)). The exact launch was never identified, so every slip road by La Ringo was driven at
  108 km/h: before, 11 of 38 cars got off the ground; now 32 of 39 do. Six of those met something in the
  air, each of them drawn: two trees, the bar and grill itself, a barrier and two guardrails.
- **Status:** fixed (`claude/funny-wozniak-q3e1ee`); needs a playtest on a phone

### BUG-017 — La Levita's Sudorienta station: waiting NPCs jump about, and lots of texture glitches
- **Reported:** 2026-12-22
- **Version:** Android playtest build with the new top bar HUD (exact commit unknown)
- **Platform:** Android
- **Area:** La Levita (the elevated railway), Sudorienta station platforms; waiting riders; station models
- **Severity:** major
- **What happens:**
  - **NPCs jump:** the people waiting on the platforms keep jumping about ("jump like crazy").
    Screenshots at MON 10:33 to 10:50, while waiting for the clockwise train.
  - **Texture glitches:**
    - Looking across the tracks, a huge flat dark-green slab fills the view, where the far side's
      wind screen or canopy should be.
    - A man stands sunk into a bench, his legs inside the seat.
    - The station's posts, screens and canopy edges show patchy, flickering surfaces.
- **Expected:** Riders stand or sit still while they wait, and walk normally when they move, without
  jumping. The station's screens, canopies, benches and posts are drawn cleanly, and people don't
  stand inside benches.
- **Notes:** Pics `bug-reports/pics/bug-017-levita-green-slab.jpg`, `bug-reports/pics/bug-017-levita-platform-far.jpg`,
  `bug-reports/pics/bug-017-levita-platform-near.jpg` and `bug-reports/pics/bug-017-levita-bench.jpg`.
  - Who waits on a platform is drawn by the renderer from `train_riders()`; a platform fills up the longer
    since its last train (`docs/norda-kvartalo.md`). Check whether the riders' positions are re-picked
    every frame or snap between spots (it would look like jumping), and their stair and step heights.
  - The new stair-movement code (`OUTLAND_STAIRS`) also changes how feet meet steps; check it isn't lifting
    them on the platform.
  - Station models: La Levita in `include/outland/world/NorthQuarter.hpp` and the city kit
    (`tools/generate_city_kit.py`).
  - Codex's Cityfix depth change (`OUTLAND_CITYFIX`) is for building facades; the slab may be a
    depth or draw-order problem of the same kind.
- **Progress (Claude, 2026-12-22):** looked at in the running game at Sudorienta (Xvfb). Three causes, fixed:
  - **Jumping riders:** the platform crowd is redrawn each frame from a seed meant to hold until the next
    train. It was measured back from the running clock in 2 s steps, so it flipped between two values
    and every rider swapped spot (and face) every couple of seconds. It now comes from
    `levita::last_called()`, on a fixed 2 s grid, and only changes when a train calls. Residents keep
    their own spot (keyed on who they are, not their place in the list), and the load inside a train
    no longer reshuffles every 30 s while it stands (keyed on when it arrived).
  - **The green slab:** the station-name board hung at head height in the middle of each platform
    (5.4 m out), right where riders wait, facing the tracks. From its own platform you saw its blank
    back from a metre away. It now sits on the back railing (6.7 m out, short of the stair landing),
    with the name on both faces.
  - **White ghost NPCs:** residents picked their body from every NPC model, including
    `character_female_01`, which the pack shipped without a texture. `choose_model()` now passes over
    skinless bodies without an extra random draw, so every other resident keeps the same look. (This
    ghost also showed up in pubs and on the street.)
  - Tests: `outland_levita_tests` checks the crowd seed holds between trains and moves after one calls
    on every platform; `outland_life_tests` checks no resident is a skinless body (fails on the old
    picker). After pics: `bug-reports/pics/bug-017-after-far-board.png`, `bug-017-after-board-view.png`.
  - **Sunk into a bench:** riders' spots along the platform could land on a bench; they now step clear
    of the three benches.
- **Status:** fixed (88827ca, on main via PR 15)

### BUG-019 — Fishing: fish caught "for no reason", the rod should be equipped like a gun, fish from a boat
- **Reported:** 2026-12-22
- **Version:** Android APK built from `main` at 7130351
- **Platform:** Android
- **Area:** fishing (`game::fishing`, `docs/fishing.md`), touch controls, boats
- **Severity:** major
- **What happens:**
  - **Fish caught by themselves:** with the rod out, fish get caught without the player meaning to.
    Checked on desktop (Xvfb, `OUTLAND_DEV_FISH=1` on the Suda quay, no input for several minutes): nothing
    happens, so the rod doesn't fish on its own. The likely cause is on touch: the right-hand FIRE button
    sits in the look area, and a thumb dragging on FIRE counts as both FIRE and look
    (`src/input/InputSystem.cpp`, `Control::Fire`: "the thumb on FIRE steers the sights as it slides").
    Turning to face the water with the rod out winds up and casts; a later swipe strikes the bite; holding
    to look reels it in.
  - **Taking the rod out:** today you must stand at a quay's or beach's edge facing open water and press USE.
    Player: "You need to be able to equip the fishing pole like a gun and be able to use it."
  - **From a boat:** it exists (stop the boat clear of land, USE; `docs/fishing.md`) but the player didn't
    find it. Player: "You need to be able to fish from your boat too."
- **Expected:** The rod is a slot in the GUN cycle once you own one: select it and it's in your hands, on
  foot or on your own boat. FIRE (on touch, a dedicated CAST button that doesn't double as look) winds up
  and casts where you look; a cast onto dry ground says so. No catch without a deliberate strike and reel.
- **Notes:** Fishing session: `src/game/fishing/Fishing.cpp`; wiring and boat fishing in
  `src/engine/render/Renderer.cpp` (`fishing.update`, `boat_fish`); touch layout `src/input/TouchHUD.cpp`
  (the boat already has a ROD/HELM button). Weapons are a guns-only system (`WeaponId`, 18 guns), so the
  rod is better as an extra slot in the cycle than as a 19th gun.
- **Progress (Claude, 2026-12-22):**
  - **The rod is a slot in the weapon cycle:** guns → fishing rod → empty hands (GUN on touch, Q on the
    keyboard), whenever there is a rod in the bag. With it in hand it fishes wherever you face; USE at the
    water's edge still takes it out too. Walking off or jumping with the line out reels in, and the rod stays
    in hand. The weapon readout says FISHING ROD with the bait left.
  - **No more accidental catches on touch:** with the rod in hand the right trigger reads CAST and no longer
    turns the view as the thumb slides (`InputSystem::set_rod`), and the left trigger is hidden. A swipe to
    look can't cast, strike or reel any more.
  - **From your boat:** the same slot. Selected on your boat (or with USE), the rod goes over the side once
    she's stopped clear of the land.
  - Small fish now show in grams ("Sardino - 45 g", not "0.0 kg").
  - Checked in the running game (Xvfb, keyboard and mouse): Q cycles FISHING ROD → UNARMED → V9 PISTOL →
    FISHING ROD; a cast from the Suda quay landed in the harbour, struck, fought and landed a sardine; on a
    dinghy at sea, Q alone put the rod over the side, the cast landed in the open sea and a barracuda bit.
    Pics: `bug-reports/pics/bug-019-rod-landed.png`, `bug-019-rod-on-boat.png`.
  - Not checked: on a real touch screen (the CAST button), and a controller.
- **Status:** fixed (677ff06, on main via PR 19); needs a playtest on a phone (the CAST button)

### BUG-001 — Moored fishing boats look crude and unfinished
- **Reported:** 2026-12-16
- **Version:** current Android build
- **Platform:** Android
- **Area:** Suda Haveno harbour (and every trawler/rowing boat prop), boat models
- **Severity:** major (visual quality)
- **What happens:** Player: "Boats need a lot of work." From the screenshot (quay by the lighthouse):
  - Each hull is one flat box: no shaped bow, no taper, no sheer line, no keel. It reads as a slab, not a boat.
  - The masts, outrigger poles and gantry legs are bare thin boxes that look like posts sticking out of
    the water, not connected to the boat. No rigging, booms or crossbars tie them together.
  - The wheelhouse is a plain white cube with a flat red lid on top.
  - The boats are static: they don't bob or sway on the water.
  - The rowing boat is a single white box.
- **Expected:** Recognisable small trawlers and a rowing boat: a shaped hull (pointed bow, rounded or
  transom stern, sheer), a proper wheelhouse, rigging and booms connecting the outriggers, and ideally
  a gentle bob on the water.
- **Repro steps:** Go down to Suda Haveno's quay (the lighthouse) and look at the moored boats.
- **Notes:**
  - Location is actually **Suda Haveno's harbour** (Kajo de Suda, the lighthouse on the breakwater).
  - All trawlers share one builder: `fishing_boat()` in `tools/generate_city_kit.py`. Suda Haveno places
    them as `suda/trawler_{blue,green,yellow}.glb` (`trawler()`), and the fishers' jetty bakes three into
    `civic/fishers_jetty.glb` (`fishers_jetty()`). Fixing `fishing_boat()` fixes all of them; then
    regenerate the city kit.
  - Rowing boats: `rowing_boats()` (`suda/rowing_boats.glb`) and the single box in `fishers_jetty()`.
  - The aluminium boat in `boat_trailer()` may need the same treatment.
  - Placement: `suda_harbour()` in `src/dev/VerdaWorldKit.cpp`. Bobbing would need the boats drawn as
    moving props, not static kit pieces.
  - The rideable boats on nifty-bell ("restyled boats", commit 44c2981) are separate from these
    moored props. Check them too.
- **Resolution:** Suda’s moored fleet uses the Waterfront models. Both fishers’ jetties now have three separate trawlers and a skiff each. Checked waterline, deck height, repeated installation and an isolated Suda render. Requires Waterfront for bobbing.
- **Status:** fixed (12e0df7, b493678)

### BUG-002 — Net-drying racks on Suda Haveno quay look like random green boards
- **Reported:** 2026-12-17
- **Version:** current Android build
- **Platform:** Android
- **Area:** Suda Haveno harbour, the quay (Kajo de Suda), east end in front of the Kajstrato terraces
- **Severity:** minor (visual / reads as junk)
- **What happens:** Player: "wtf is this? It's not even useful in any way." Down the middle of the
  quay stands a line of wooden frames holding flat, solid dark-green and brown panels, with green and
  brown blocks on the ground between them. They read as chalkboards or fences in the way, not as nets.
- **Expected:** Clearly fishing nets hung to dry (draped, see-through mesh, floats, sagging), or move
  them out of the walkway, or replace them with something that reads at a glance. It's also worth
  giving them a purpose (e.g. part of a fishing activity), since the player called them useless.
- **Repro steps:** Suda Haveno → down the ramp to the quay → walk east along the quay.
- **Notes:**
  - It's the "net racks at the east end" loop in `fishing_quay()`, `tools/generate_city_kit.py` on
    nifty-bell (~line 6670): 4 racks, each two timber frames with a `net`/`net_brown` panel drawn as an
    opaque flat box, plus "a net in a heap" (the blocks). Baked into `suda/fishing_quay.glb`.
  - The nets need a mesh/alpha texture (or a draped shape with floats) instead of `flat()` colour.
  - They sit right on the walkway in front of the terraces' shopfronts; consider pushing them to the
    quay edge or into a corner.
- **Resolution:** Verified the enabled Waterfront replacement for fishing_quay.glb. The generator produces sagging open mesh, ties and floats. All six generated Waterfront models match the checked-in files. The racks remain decorative.
- **Status:** fixed (12e0df7)

### BUG-003 — Suda Haveno harbour ramp road cuts diagonally across the grass, ignoring the town grid
- **Reported:** 2026-12-17
- **Version:** current Android build
- **Platform:** Android
- **Area:** Suda Haveno, the road from the town's south street down to the harbour quay
- **Severity:** major (layout looks wrong)
- **What happens:** Player: "WHY? Why not just use the grid to make the road down. This looks goofy!"
  The ramp road leaves the south street at an odd point between avenues and runs off at a long
  south-west diagonal across open grass. It lines up with nothing in the town's street grid and has
  no kerbs, pavement, lamps or verge.
- **Expected:** The road down to the harbour follows the grid. Carry one of the town's north-south
  avenues straight on south from the south street down the slope (switchbacks or a stepped
  descent if it's too steep), meeting the quay lane at a square T-junction. Give it the same
  street dressing as the town's streets (pavement, lamps).
- **Repro steps:** Suda Haveno → south edge street → look south/south-west toward the sea.
  Screenshot at roughly 164 m E, 1933 m S (Marĉfluo), during the Ambush street job.
- **Notes:**
  - Layout: `include/outland/world/VerdaLayout.hpp` (~line 139 on nifty-bell):
    `suda_ramp_top{220, 0, 1920}` → `suda_ramp_foot{70, 0, 2110}`: 150 m west over 190 m south.
  - Town centre is (300, 1800), avenues at x = 300 ± 40 and ± 120 (180, 260, 340, 420); x = 220
    sits between avenues 180 and 260.
  - Road built in `suda_harbour()`, `src/dev/VerdaWorldKit.cpp`: the two `town->roads.push_back`
    calls (ramp, then the quay lane from the foot). The terrain cut for the ramp follows the same
    constants in `src/world/terrain/TerrainHeight.cpp`. Move both together.
  - Watch the Kajstrato terraces: `cx = 120 + 26k` (k=0..5, ~24 m wide each, so x ≈ 108–262) along the
    back of the quay. An avenue coming straight down at x = 260 runs into the last terrace. x ≈ 275–290,
    or x = 340 turning west onto the quay lane, would stay clear. Or shift the terraces.
  - The quay is ~32 m below the town (pad 35 m up, quay sea_level + 3). Over ~170 m that's a ~19%
    straight grade, so a grid-aligned dog-leg or switchback may be needed.
- **Resolution:** The x=260 avenue continues to a square junction on Kajstrato. Both sidewalks and the stone wall follow the new route. Moved one terrace and its four entrances east to clear the street. Verified paths to both ends of the quay, vehicle clearance and a hatchback drive in each direction. Enable `OUTLAND_QUAY` for this [harbour update](quay-handoff.md).
- **Status:** fixed (b328094)

### BUG-004 — Car sinks through the Espera Strando pier deck
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** Espera Strando pier (`beach/strando_pier.glb`), vehicles on structures
- **Severity:** major
- **What happens:** A red coupe driven onto the pier sits sunk into the boardwalk. Its wheels and lower
  body are below the planks, and it rests tilted against the railing. Screenshot at MON 14:53.
- **Expected:** Cars drive on the pier deck like on a road (or are kept off the pier), and never sink
  into it.
- **Repro steps:** Drive a car from Placo Strando onto the pier and stop on the deck.
- **Notes:** Pic `bug-reports/pics/bug-004-espera-pier-car-sunk.jpg`. The pier is placed in
  `espera_strando()` in `src/dev/VerdaWorldKit.cpp` (around line 4079; its deck is 0.6 m above its
  origin) and built by `strando_pier()` in `tools/generate_city_kit.py`. Check whether vehicle wheels
  use the deck mesh or only terrain/road height there. Related to the earlier car-sinks-at-lot-edge
  bug (`bug-reports/2026-12-16-bug-session.md` #10).
- **Resolution:** The deck supports vehicles above the sea. A hatchback drove from z = -2529 to beyond -2713 in the integration test. Open water off the planks still blocks vehicles.
- **Status:** fixed (0d8c6fa)

### BUG-005 — Railing blocks the way from the Espera Strando pier to the marina: you have to hop it
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** Espera Strando pier and Boatejo Espera Strando (marina)
- **Severity:** major (the marina can't be reached on foot without jumping)
- **What happens:** The pier's white railing runs across the top of the gangway down to the marina,
  like a closed gate. To reach the boats you have to jump over it. Screenshots at MON 14:17 and 14:21.
- **Expected:** An opening in the pier railing where the gangway meets it, so you walk straight down
  to the marina.
- **Repro steps:** Walk out along the Espera Strando pier to the gangway that leads to the marina.
- **Notes:** Pics `bug-reports/pics/bug-005-espera-pier-marina-gate.jpg` and
  `bug-reports/pics/bug-005-espera-pier-gangway.jpg`. Marina: `marina_strando` in
  `include/outland/world/Marina.hpp` (around line 95), model from `marina()` in
  `tools/generate_city_kit.py`. Pier railings: `strando_pier()` in the same file (it takes a `gap`
  argument, so the gap for the gangway may be in the wrong place or not passed).
- **Resolution:** Moved the rail gap to the east side after the model rotation. Checked three walking lines across the gangway and collision with the adjacent rails.
- **Status:** fixed (0d8c6fa)

### BUG-006 — Request: a fishing supply booth at the end of the Espera Strando pier
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** all
- **Area:** Espera Strando pier, shops, fishing
- **Severity:** feature request
- **What happens:** There is nowhere at the pier to buy fishing gear.
- **Expected:** A small fishing supply store in a mini booth on the pier head, at the far end of the pier.
- **Notes:** The pier head is 20 x 14 m, with a red-roofed shelter, benches and a life ring
  (`docs/espera-strando.md`). Check what the existing fishing shops sell (`docs/fishing.md`) and the
  shop system before adding one. Its sign text in Esperanto (`docs/esperanto-signage.md`).
- **Resolution:** Added a marked fishing booth on the east side of the pier head. The shop test buys a rod, bait and a cool box from the shipped catalog.
- **Status:** fixed (0d8c6fa)

### BUG-007 — Roundabout road surface shows dark patches and mismatched pieces (Porto Luma approach)
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** roads, the roundabout/junction on the approach to Porto Luma (Porto Luma sign and town ahead)
- **Severity:** minor (visual)
- **What happens:** In the junction, the asphalt is a patchwork: darker and lighter slabs overlap, with a
  dark band and blotches in the middle, and the white edge line of one road runs straight across the
  other road's surface. It reads as several road pieces stacked on top of each other, flickering or
  fighting for the same spot. Screenshot at MON 09:58, heading SE.
- **Expected:** One continuous road surface through the roundabout, one shade of asphalt, and edge lines
  only along the outer kerbs.
- **Notes:** Pic `bug-reports/pics/bug-007-porto-luma-junction-texture.jpg`. Probably overlapping road
  pieces at the same height (z-fighting) where the highway approach meets the town roads. Codex re-shaped
  the highway approaches (`align()` in `src/world/Highways.cpp`, commit da88f5b); check whether this
  junction is one of them. Codex's Cityfix depth change (`OUTLAND_CITYFIX`) is for building facades only.
- **Status:** fixed (35dc610, OUTLAND_JUNCTIONS enabled). Desktop geometry and render checks. Android playtest pending.

### BUG-008 — Interchange needs a touch-up: blocky retaining walls and a rough join to the road
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** highway interchange embankments and walls (same trip as BUG-007, heading W)
- **Severity:** minor (visual and driving feel)
- **What happens:** Beside the road, the interchange's embankment is a row of pale concrete panels with
  jagged, stepped tops and visible facets, like separate blocks pushed together. Further along, the grass
  bank, the guardrail and the road don't meet cleanly. Screenshots at MON 09:46 and 09:47.
- **Expected:** Player: "Touch it up and make it connect more smoothly." A continuous wall or bank with an
  even top line, and the slip roads joining the road with a smooth curve and grade.
- **Notes:** Pics `bug-reports/pics/bug-008-interchange-walls.jpg` and
  `bug-reports/pics/bug-008-interchange-embankment.jpg`. The concrete banks came from "Interchanges look
  solid: concrete banks, slope paving, true colours" (8839c95) and "Interchanges: no invisible wall at the
  ring's embankment edge" (ad3b5f5). Interchange geometry: `src/world/roads/HighwayNetwork.cpp` and
  `src/world/Highways.cpp`. Codex's version of the roads wins over other work (`AGENTS.md`), so a fix should
  keep Codex's approach alignment.
- **Status:** fixed (35dc610, OUTLAND_JUNCTIONS enabled). Desktop geometry and render checks. Android playtest pending.

### BUG-010 — Request: jukeboxes play the radio, and USE changes the station
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** all
- **Area:** pub interiors (jukebox prop), radio
- **Severity:** feature request
- **What happens:** Jukeboxes stand in pubs as silent props.
- **Expected:** Each jukebox plays one of the radio stations from where it stands, like a sound source in
  the room, and pressing USE at it switches to the next station.
- **Notes:** Jukebox prop: `jukebox.glb`, placed by `src/game/interiors/Furnishing.cpp` (around line 111)
  and La Ringo (`docs/highways.md`). Stations: `docs/radio.md`.
- **Resolution:** Pub cabinets and both La Ringo diners tune the live stations. USE cycles stations within two metres. Verified range, cycling, station retention through furnishing rebuilds and radio playback state. Listening on Android is pending.
- **Status:** fixed (8cee9f3)

### BUG-011 — Churches need a total redesign: the inside has no purpose, and the faithful crowd the road
- **Reported:** 2026-12-20
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** churches (seen at the Orthodox church, Preĝejo, beside a Marnafto filling station)
- **Severity:** major (design)
- **What happens:**
  - Inside: a bare hall with plain walls, a few small round tables, and a flat yellow screen with blue
    and red squares and a doorway (the iconostasis). There's nothing to do there. Screenshot at MON 17:36.
  - Outside: a crowd of NPCs bunches up between the porch and the street, spilling to the road's
    edge beside the traffic, at MON 16:47 (a Monday afternoon).
- **Expected:** Player: "We need a total Church redesign." A church interior worth entering (something to
  see or do there), and the faithful gathering on the church's own grounds (porch, steps, yard), not along
  the road.
- **Notes:** Pics `bug-reports/pics/bug-011-church-crowd-at-road.jpg`,
  `bug-reports/pics/bug-011-church-inside.jpg` and `bug-reports/pics/bug-011-church-outside.jpg`.
  Design and schedule: `docs/churches.md` (`game::culture::Service`, `src/game/culture/Faith.cpp`).
  Models: `orthodox_church()` and the Baptist chapel in `tools/generate_city_kit.py`. The docs say the
  faithful gather at the door on Sundays, and on feast days stay outside until 17:30, so a Monday crowd
  at 16:47 may be a feast day. Either way, they stand where the door meets the street. Redesigning the
  churches touches Verda's culture, so check `docs/churches.md` and the lore before changing what they are.
- **Status:** fixed (e5c918d with OUTLAND_PARISH enabled). Android playtest pending. See [parish checks](parish-handoff.md).

### BUG-015 — Unfinished sidewalks in a residential street of Verda City
- **Reported:** 2026-12-21
- **Version:** Android APK built from `main` at 9b2ea09
- **Platform:** Android
- **Area:** sidewalks, a street of porch houses in Verda City (La Levita in view, Freŝa about 620 m away)
- **Severity:** minor (visual)
- **What happens:**
  - Stretches of street have no sidewalk at all: the grass runs to the kerb on one side while the other
    side has one.
  - Sidewalk pieces stop short and start again, leaving lone slabs in the grass.
  - At corners, raised slab ends overlap and step up and down instead of meeting cleanly.
  - Walks from front doors don't reach a sidewalk.
  Screenshots at MON 17:13 to 17:20.
- **Expected:** Player: "Unfinished sidewalks." A continuous sidewalk along both sides of every built-up
  street, flush corners, and front walks that join it.
- **Notes:** Pics `bug-reports/pics/bug-015-sidewalks-street.jpg`, `bug-reports/pics/bug-015-sidewalks-missing.jpg`,
  `bug-reports/pics/bug-015-sidewalks-corner.jpg` and `bug-reports/pics/bug-015-sidewalks-steps.jpg`.
  Fill-in sidewalks come from `town_pavements()` in `src/dev/VerdaWorldKit.cpp` (around line 4880), using
  `city/ground/sidewalk_strip_4.glb` and `sidewalk_strip_8.glb`. Check where it skips a street and how it
  joins at corners. Related to the "ground vs road surface" bugs in `bug-reports/2026-12-16-bug-session.md`
  (#3, #6, #10).
- **Resolution:** Verified the reported East Verda residential blocks, including all 72 front walks, adjacent corners, lamps and the rising eastern approach. Other neighbourhoods need their own checks.
- **Status:** fixed (c6ea20b, 13303d4)
