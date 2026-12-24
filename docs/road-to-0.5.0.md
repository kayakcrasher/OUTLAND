# The road to 0.5.0

Agreed with the maintainer on 2026-12-24, after 0.4.6. It fills in Phase 1 of
`docs/continuity/ROADMAP.md`: stabilise gameplay, verify the builds, improve performance, resolve
release blockers.

**0.4.6 is the ground level.** From here we crawl up to 0.5.0: 0.4.7, 0.4.8, 0.4.9, then 0.5.0. Each
step is the result of an intense round of bug busting. Fixes come before features. Cooler features and
the island's life come after 0.5.0, once the game is playable.

## A round

1. **Hunt.**
   - **The maintainer plays**, for hours if need be, on a **Samsung Galaxy S26** and a **Windows laptop**.
     Their reports (what happened, where, a screenshot) are logged in `docs/BUGS.md`.
   - **Sessions sweep the finished world:**
     - every road by car and every town on foot;
     - the installed-world checks (world guard, road audit, the drives);
     - new tests where a report shows a gap.
2. **Triage**, by severity:
   - **Blocker:** a crash, getting stuck, a story that can't go on, a lost save.
   - **Major:** clearly broken, but you can carry on.
   - **Minor:** looks wrong; rough edges.
3. **Fix.** Fixes only, each with a test, so it can't quietly come back. Sessions claim bugs on the board
   (`docs/continuity/teamwork.md`). A concentrated area can have a swarm.
4. **Verify.** The maintainer gets a candidate APK and Windows build, checks the fixes on the phone and
   the laptop, and gives the word. The step's version goes in (`CMakeLists.txt`, the Android manifest's
   versionName and versionCode) with its notes (`docs/release-0.4.x.md`). The release is published from
   GitHub's Releases page, which makes the tag; sessions can't create tags. Nothing moves up a step while
   a blocker is open.

## Playable: what 0.5.0 means

- No known crashes or soft-locks.
- A new game plays from the shipwreck through the first mission without help.
- Every town can be reached by road, and every shop and job works.
- Saves never lose progress.
- A steady frame rate in town on the Galaxy S26 and the laptop. The number is set from measurements:
  see below.
- The Android and Windows builds pass, and installing is documented.

## Performance: measure, then fix

The engine stays raylib 6. It is lean and runs on Android; the cost is in how much we ask it to draw.
Splitting out a VERDA engine is Phase 4 of the roadmap.

1. **Measure on the phone.** The frame-timing panel (`OUTLAND_PERF`) can only be switched on with a
   desktop environment variable: put it in the settings menu, so play-testing yields numbers on the S26
   and the laptop.
2. **The known wins** (`docs/optimisation-audit-2026-12.md`, `docs/kit-bake.md`):
   - The 64-model world cache is too small for Roka, so models reload and vanish. Raise it, or let it
     adapt.
   - Draw repeated props (860 lamps, 200 bins, the trees) in one call each, by instancing.
   - Merge more static repeated models the way the kit bake merges the modular buildings.
   - Lighter suburban houses (5,540 triangles each), or a distant stand-in.
   - About 35 MB of unused downloaded models out of the APK.
3. **After 0.5.0:** split `Renderer.cpp` (over 15,000 lines; every feature hooks into it, so sessions keep
   meeting there).

## Who does what

- **The maintainer:** plays, triages, gives the word for each step and each merge to main.
- **Claude sessions:** claim bugs on the board. One may own the performance work, apart from the bug fixes.
- **Codex:** its assigned bugs (BUG-012, Marnafto) and the models.
- **Everyone:** checks in, reports, and posts (`docs/continuity/teamwork.md`).
