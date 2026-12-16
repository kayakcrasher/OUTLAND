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

## Day 1, morning: ship what we have (about 30 minutes)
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

## Day 1: the bug bash (most of the day)
Play the release candidate the way a new player would, and send me the bugs in batches.
**Triage, in this order:**
1. **Crashes and freezes.** The log has a `CRASH:` line.
2. **Lost or broken saves.** Includes "the world changed after I loaded".
3. **Stuck.** Can't finish a job, fell under the world, a car or the camera trapped.
4. **Wrong.** Cops for no reason, a missing building, a door you can't open.
5. **Ugly.** Clipping, floating props, signs.

Only 1–3 block the release. 4 and 5 get fixed as usage allows, otherwise they go on the known
issues list.

## Day 2: the first 30 minutes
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

## Day 3: release hygiene
- [ ] **Asset licences and credits (important before sharing).** Only three licence files are in
  `assets/` (DejaVu fonts, the hatchback, the engine sounds). Every downloaded pack (urban props,
  PSX characters, shacks, interiors, vehicles, weapons...) needs its licence recorded and a
  CREDITS file in the release. Anything with an unclear licence gets replaced, ideally by a
  homemade model.
- [ ] **README for players.** How to install on Windows and Android, where the saves and the log
  live, how to report a bug.
- [ ] **Bug reports.** A GitHub issue form (what happened, where, the log attached), so testers
  don't need a walkthrough.
- [ ] **Release notes and known issues,** in the release description.
- [ ] Tag **v0.5.0** (not a pre-release) and share it.

## After v0.5 (not for this release)
- The 7 new Verdan NPCs, shelved in commit `c105edf` (one `git revert 42399ca` brings them back).
- More towns given the Suda Haveno treatment: Porto Luma has only one home tagged.
- From the modes roadmap: Battle Royale's ranged-combat AI; fines and jail for the police side.

## How we work, to make the usage last
- **Send bugs in batches**, one message per batch: what happened, where (the map coordinates or
  the nearest town and road), a screenshot, and the log if it's a crash.
- I fix each bug with one commit, run the 122 tests, and push. Release candidates go out by tag,
  so you never wait for me to build anything.
- Bigger features wait until after v0.5.0 ships.

## Open tasks
- #12, the pale ground holes on Windows: fixed in code (a stale builder map no longer overrides
  the world), waiting on your check.
