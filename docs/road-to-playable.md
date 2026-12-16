# The road to playable: the plan for v0.5

The goal is to put OUTLAND in front of a small, dedicated audience, people who will forgive
rough edges but not lost saves, crashes or getting stuck. This is the plan for getting there,
written Dec 16, 2026, to start on the next working day.

*Status: plan. Nothing below is done unless it says so.*

## What "playable" means here
A new player on Windows (or Android) can:
1. download one file from the Releases page and start the game without help;
2. start a campaign and understand what to do in the first 30 minutes (Uncle Ron, the first job,
   the controls);
3. play for 2 hours or more without a crash, a soft-lock or a lost save;
4. tell us when something goes wrong, with the log attached.

## First: separate the engine from OUTLAND (started Dec 17)
The player asked for this first. It also makes every later build faster, which saves usage on
everything after it. The code is mostly split already (`src/engine`, `src/world`, `src/game`),
apart from one knot: `src/engine/render/Renderer.cpp` (12,191 lines). It refers to game code
1,163 times, because it holds the main loop, the menus, the HUD, the phone and the job boards as
well as the drawing.

Done in small steps on the branch. Each step builds, passes all 122 tests and is pushed:
1. **Measure.** How long a one-line change in `Renderer.cpp` takes to rebuild, and whether a
   compiler cache (ccache) is available, to see whether we've gained.
2. **Map the file.** Find its sections: drawing, main loop, HUD, menus, phone, jobs, builder.
   Record the map in `docs/architecture/`.
3. **Move the game parts out**, one at a time, into `src/game/` (for example `game/ui/Hud.cpp`,
   `game/ui/Menus.cpp`, `game/ui/Phone.cpp`). Behaviour stays exactly the same: pure moves,
   nothing rewritten.
4. **Leave `Renderer.cpp` drawing only**, called by an OUTLAND game loop.
5. **Later:** move Verda's own terrain shaping (the quays, the town pads) out of
   `src/world/terrain` into OUTLAND's content, and build the engine as its own library
   (`outland_engine`).

Rules: never change gameplay during the split. If a step breaks a test, revert it rather than
patch over it. Bug reports from the player come before the next split step.

## Then, ship what we have (about 30 minutes)
- [ ] **Version number.** `CMakeLists.txt` still says `VERSION 0.3.0`, but the last release was
  v0.4.0, so the game reports the wrong version. Set it to 0.5.0.
- [ ] **Merge.** Open a pull request from `claude/charming-sagan-7n7ess` into `main` (19+
  commits: the harbour, the castle houses, the Domaro, the stale builder map fix). Check that the
  CI builds pass, then merge.
- [ ] **Pre-release.** Tag `v0.5.0-rc1` and let CI publish the Windows zip and the APK.
- [ ] **Check on Windows** (you):
  - the new world loads (the harbour is at the bottom of Suda Haveno's south street);
  - the pale ground holes near the Sovaĝejo junctions are gone (task #12);
  - send `%APPDATA%\OUTLAND\outland.log` if anything is off.

## The bug bash
Play the release candidate the way a new player would, and send me the bugs in batches.
**Triage, in this order:**
1. **Crashes and freezes.** The log has a `CRASH:` line.
2. **Lost or broken saves.** Includes "the world changed after I loaded".
3. **Stuck.** Can't finish a job, fell under the world, a car or the camera trapped.
4. **Wrong.** Cops for no reason, a missing building, a door you can't open.
5. **Ugly.** Clipping, floating props, signs.

Only 1–3 block the release. 4 and 5 get fixed as usage allows, otherwise they go on the known
issues list.

## The first 30 minutes
A small audience decides in the first half hour. Audit, then fix:
- [ ] **The menu.** Clear Continue and New campaign, the version shown, nothing broken or
  dev-only visible.
- [ ] **The opening.** Uncle Ron's intro and the quick tutorial (the port, Verda Transporto,
  the towns): does a newcomer know where to go and how to earn the first kronoj?
- [ ] **Controls.** An in-game controls screen for keyboard + mouse and for touch, including
  the new fire key and the touchscreen PC.
- [ ] **Settings.** Check what exists and fill any gaps: volume, mouse sensitivity, graphics
  quality (the trees, draw distance), fullscreen.
- [ ] **Performance.** We see about 35–40 FPS in the cloud's software renderer. Measure on your PC
  in the heaviest spots (downtown Verda at night, Roka, the harbour) and fix anything under 30.

## Release hygiene
- [ ] **Credits.** Every downloaded pack is free with credit (confirmed by the player). Write
  `CREDITS.md`, listing each pack with its author, source and licence, and ship it in the release
  zip and the APK. Credit is owed even for models we've altered. Watch for any "non-commercial"
  licence in case OUTLAND is ever sold.
- [ ] **README for players.** How to install on Windows and Android, where the saves and the log
  live, how to report a bug.
- [ ] **Bug reports.** A GitHub issue form (what happened, where, the log attached), so testers
  don't need a walkthrough.
- [ ] **Release notes and known issues,** in the release description.
- [ ] Tag **v0.5.0** (not a pre-release) and share it.

## After v0.5: fishing and boats (the first big feature)
The new harbour at Suda Haveno is the home base. Right now there are **no drivable boats and no
water physics**: vehicles, the player and the bots all ignore the sea. So it's built in three steps,
each one fun on its own:

**Step 1: fishing from the shore** (built: see `docs/fishing.md`. Cooking at home and the omaro
pots are still to come.)
- A fishing rod you buy at a Kajstrato shop (a chandlery: rods, bait, a cool box).
- Cast from the quay, the breakwater, the jetties or a beach. A bite, then a short reel-in
  minigame that works on keyboard and touch. Bigger fish fight harder.
- Fish by place and time:
  - harbour: skombro (mackerel), haringo (herring);
  - breakwater and rocks: moruo (cod), omaro (lobster, from pots);
  - at night: angilo (eel);
  - rare fish give bragging rights.
- Sell the catch at the Fiŝmerkato, or cook it at home.
- Homemade models: the rod, the reel, low-poly PSX fish, a cool box.

**Step 2: boats** (built: see `docs/boats.md`. The oars don't animate yet, and there's one
boatyard, at Suda Haveno.)
- A new vehicle class that floats: it can only go where the sea is deep enough, bobs on the
  swell, leaves a wake, and runs aground in the shallows.
- Three boats: a rowing boat, a motor dinghy and a trawler (the Suda Haveno trawlers made
  drivable). Buy them at the harbour, board from the quay, and they're saved like your cars.
- Engine sounds come from the existing engine synth.
- The player falls in the water instead of walking on the sea bed (swim, climb a ladder out).

**Step 3: the fishing career**
- Take a trawler out to fishing grounds offshore (marked on the map), work the nets, and come
  back before the weather turns.
- The catch feeds the island: a truck haul from Suda Haveno to the Freŝa supermarkets, so
  trucking and fishing connect.
- After dark, the smugglers use the same water.

## After v0.5: the rest
- The 7 new Verdan NPCs, shelved in commit `c105edf` (one `git revert 42399ca` brings them back).
- More towns given the Suda Haveno treatment: Porto Luma has only one home tagged.
- From the modes roadmap: Battle Royale's ranged-combat AI; fines and jail for the police side.

## How we work, to make the usage last
- **Send bugs in batches**, one message per batch: what happened, where (the map coordinates or
  the nearest town and road), a screenshot, and the log if it's a crash.
- I fix each bug with one commit, run the 127 tests, and push. Release candidates go out by tag,
  so you never wait for me to build anything.
- Bigger features wait until after v0.5.0 ships.

## Open tasks
- #12, the pale ground holes on Windows: fixed in code (a stale builder map no longer overrides
  the world), waiting on your check.
