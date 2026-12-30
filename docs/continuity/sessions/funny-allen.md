# funny-allen

This session's own log (tools/team_board.py checkin and report): what it set out to do, and what came of it. Newest last.

### 2026-12-24 20:09 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Bug cleanup after 0.4.6: BUG-014 (Espera's entrance), BUG-020 (dev collision audit), closing BUG-018, and a playability sweep

**Files:** src/dev/VerdaWorldKit.cpp + maps/verda_world.map (Espera's entrance), Renderer.cpp (OUTLAND_COLLISION_AUDIT block), docs/BUGS.md

### 2026-12-24 20:09 UTC: result

Shipped today: 0.4.6 (public pre-release, tag on 847c2c6); the teamwork protocol and team_board.py's new commands (PR #30); docs/road-to-0.5.0.md. Earlier: the coast, Lumkabo, Marŝtono and its bridge (with happy-mayer's fix), ELIRO 3A signs, kit bake, the wiki pages. Next: BUG-014, BUG-020, close BUG-018, a playability sweep.

### 2026-12-24 20:50 UTC: result

BUG-014 fixed on claude/funny-allen-n353ah at 294df0a (not on main): the north-south highway eases from x = 0 to Espera's x = 40 street after the ring's roundabout; map pieces, kerbs, a lamp and the radio station mirrored; kit church search from the east on x = 0. 197/197 tests, including a new check in outland_highway_tests. Screenshots in bug-reports/pics/bug-014-after*.png.

### 2026-12-24 21:01 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** BUG-020: the dev collision audit (OUTLAND_COLLISION_AUDIT=1) runs after the window, and checks the models the game really draws

**Files:** src/engine/render/Renderer.cpp (OUTLAND_COLLISION_AUDIT block only), docs/BUGS.md

### 2026-12-24 21:12 UTC: result

BUG-020 fixed on claude/funny-allen-n353ah at da1d363 (not on main). The crash was src/platform/Log.cpp: GetTime() after the window closed -> GLFW error -> logged -> GetTime() -> stack overflow; the log keeps its own clock now. The audit checks drawn models (drawn_model_path() shared with the renderer): 892 models, exit 0 (was 139). Found BUG-030 and BUG-031 (happy-mayer's area). 198/198 tests. With BUG-014 (294df0a) waiting for the maintainer's word to merge.

### 2026-12-24 21:33 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** BUG-031 then BUG-030: what is drawn and what is solid agree at the truck depot and Porto Luma's quay

**Files:** src/world/physics/MeshCollision.cpp (the redirects in get), src/engine/render/Renderer.cpp (drawn_model_path), docs/BUGS.md

### 2026-12-24 21:45 UTC: result

BUG-030 fixed (quay apron now collides as the drawn quay; test fails without the fix) and BUG-031 closed as an audit miss (depot swap via transporto::display; now in drawn_model_path) on claude/funny-allen-n353ah at d47bbdf. Collision audit: 0 mismatches in 892 models. 199/199 tests. Branch holds BUG-014, 020, 030, 031, main merged in; not on main. BUG-018 still waits for Codex's shop fronts (none on codex/* yet).

### 2026-12-24 21:48 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** BUG-013: an interior kit (dashboard, wheel, seats, door cards) drawn inside every cab, fitted from Cabin.hpp; Codex's bodies untouched

**Files:** src/game/vehicles/interior/ (new), include/outland/game/vehicles/Interior.hpp (new), tools/interior_kit.py + assets/vehicle-interior/ (new), a hook where vehicle bodies are drawn in Renderer.cpp, CMakeLists.txt

### 2026-12-24 22:44 UTC: result

BUG-013 fixed on claude/funny-allen-n353ah at 698e628 (not on main): an interior kit fitted inside every cab (OUTLAND_CAB_INTERIOR, ON), bodies untouched; measured from each body's mesh; 552 tris, one draw call per car within 35 m. 200/200 tests, release build links. Seen in game on Linux (van, sedan); not on a phone. Open: driver's hands don't hold the wheel; cab view unchanged (dash under the screen edge).

### 2026-12-24 22:52 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Merging BUG-013 (cab interiors) to main, then the APK via CI

**Files:** src/game/vehicles/interior/, include/outland/game/vehicles/Interior.hpp, VehicleRenderer.cpp/.hpp (guarded hook), CMakeLists.txt, docs/BUGS.md, docs/cab-interior-handoff.md

### 2026-12-24 23:06 UTC: result

BUG-013 (cab interiors) on main at 4a4cdfe (PR 33), at the maintainer's word: 200/200 tests and release build on the merged branch. CI run 51683431519 building the APK. Lock released.

### 2026-12-24 23:16 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Done: BUG-013 on main, APK built; waiting for the maintainer's phone test and next bug

**Files:** -

### 2026-12-25 01:17 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** BUG-035: sinking through the towboat's deck when you walk on at the start of a new game

**Files:** docs/BUGS.md; the towboat's collision/deck code (to be found)

### 2026-12-25 01:17 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Free: waiting for the maintainer's next bug (BUG-035 is funny-wozniak's)

**Files:** -

### 2026-12-25 07:16 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Playability sweep: playing the current main on PC and logging new bugs (bug numbers via the script), fixing small ones only after posting

**Files:** docs/BUGS.md (new entries), bug-reports/pics/

### 2026-12-25 08:40 UTC: result

Playability sweep 1 on claude/funny-allen-n353ah at 4f4dd24 (not on main). Method: scratch sweeps over the installed world for small props floating/buried, trees and props in lanes, things in front of purpose-marked doors, props inside buildings; then a walk round 7 towns. Most hits were false alarms (modular upper storeys, kerb faces, aprons, open fronts). Real: BUG-037 Lumkabo props sunk into the hill (fixed, coast test), BUG-039 a light in the mouth of every square path in 4 county towns (fixed, world kit test; moved away from the bus shelters after street_furniture_tests caught a shelter pushed 3.5 m), BUG-038 a fence inside the Metiejo shed (logged). 200/200 tests.

### 2026-12-25 12:08 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Playability sweep 2: vehicle spawn points (inside things, facing trees/lamps, in water, on steep slopes), then hamlets and the ring road on foot

**Files:** docs/BUGS.md (new entries); fixes only after posting

### 2026-12-25 12:58 UTC: result

Playability sweep 2 at ff1e203: every vehicle spawn on the built island checked as the car it becomes (scratch sweeps: footprint vs solids, other cars, nose/tail, water, slope; then a headless drive-away test of all 323 parked cars - all can be entered and driven 2 m+ away). No soft-locks. One real visual bug, BUG-040 (Altverdo pickup in a woodshed, kit-level, open). Sign text: no x-system spellings or dropped diacritics. Not yet done: the hamlets on foot.

### 2026-12-25 15:10 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Holding while funny-wozniak merges ff1e2037 for the APK; not pushing until the lock is free

**Files:** -

### 2026-12-25 15:44 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Reviewing Codex's new asset swaps (codex/garden-houses, codex/levita): build, test and look in game; no merge without the maintainer's word

**Files:** none yet (read-only review in a scratch worktree)

### 2026-12-25 16:11 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Reviewed Codex's garden-houses and levita swaps (206/206 with both on); waiting for the maintainer's word to merge and switch them on

**Files:** -

### 2026-12-25 16:45 UTC: result

Codex's garden-houses and levita merged to main and switched on at 1bf35b3 (PR 37), at the maintainer's word: 206/206, release builds, CI 51815415060 green, APK built. Before/after: houses 398,880 -> 160,570 tris near (47,170 far), same draws; train 74 tris/7 draws -> 1,304/5 per near car. Survey for more house swaps posted to Codex: trailers (60 homes, 2,345 draws), North Quarter three-flats and walk-ups (79, 1,373 draws), bungalows (25), Main Street rows (199, 2,336 draws).

### 2026-12-25 16:45 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Free: swaps on main and APK built; waiting for the maintainer's next task

**Files:** -

### 2026-12-25 16:52 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Trailer homes swap (our own optimised models for trailer_01..06), then a log of every non-OUTLAND asset still in use

**Files:** new: assets/trailer-homes/, tools/trailer_homes.py, src/world/trailer-homes/ or a header, tests; docs/asset-replacement.md; small guarded hooks (drawn_model_path, MeshCollisionLibrary::get)

### 2026-12-25 16:55 UTC: result

Asset replacement backlog written (2dd0827): trailers turned out already replaced (Codex, OUTLAND_HOMESTEAD). Inventory of the built island after swaps: 10,301 placements of 325 models; third-party left: urban 1,762 placements, shacks 922, plus small sets; ours-but-heavy listed. Next item to build waits for the maintainer.

### 2026-12-25 16:58 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Fences: our own one-primitive replacements for the chain-link fence (shacks) and the urban pack's metal, picket and low wooden fences (backlog items 1-2 of docs/asset-replacement.md)

**Files:** new: tools/verda_fences.py, assets/fences/, include/outland/world/fences/, tests/unit/fences/, docs/fences-handoff.md; guarded hooks in drawn_model_path (Renderer.cpp) and MeshCollisionLibrary::get; CMakeLists.txt

### 2026-12-25 17:27 UTC: result

Fences done on claude/funny-allen-n353ah at 252314e (not on main): our own chain-link, railing, pickets and low wooden fences (OUTLAND_FENCES, ON), 7 models, one draw each; island fences 2,313 -> 1,391 draws, tris 84,700 -> 161,644. 207/207, release links, collision audit 0 mismatches, seen in game. docs/fences-handoff.md; backlog updated.

### 2026-12-25 18:07 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** LAN stage 1, my part: starting towns (game::lan::start_for), then the 12-16 player loopback load test once the protocol is pushed

**Files:** new: include/outland/game/lan/Starts.hpp, src/game/lan/Starts.cpp, tests/unit/lan_starts/; my own lines under OUTLAND_LAN_ONLINE in CMakeLists.txt. Not Renderer.cpp, not src/net/

### 2026-12-25 18:17 UTC: result

Fences on main (PR 39, 9257b4a). LAN stage 1 starts (start_for) done at 62c0426 behind OUTLAND_LAN_ONLINE (OFF), handed to funny-wozniak; waiting for their protocol to write the 12-16 player loopback load test.

### 2026-12-25 18:17 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** LAN stage 1: starts done (62c0426); next the 12-16 player loopback load test, when funny-wozniak's protocol is pushed

**Files:** tests/integration/net/ (new file) only

### 2026-12-25 18:43 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** LAN stage 1: starts done for 12 (7c... on my branch); next the 12-player loopback load test, when funny-wozniak's protocol is pushed

**Files:** tests/integration/net/ (new file) only

### 2026-12-25 19:00 UTC: result

LAN stage 1 (my part) done on claude/funny-allen-n353ah at 24108e1: starts with camera room and a direction table (cross-platform), starts_for, load test for 12 (334 dg/s, 109 KB/s, p95 33 ms, all hits, no drops). Cross-platform audit of the LAN code: encoding/Winsock/versions fine; BUG-043 (Windows multi-adapter broadcast, major) and BUG-044 (silent version mismatch) logged for funny-wozniak.

### 2026-12-25 23:57 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** LAN stage 2 (shared NPCs), step 1: a test that two islands built from one seed and run on one clock stay identical (docs/lan-npcs.md); no game code changed

**Files:** new: tests/unit/lan_npcs/, its CMake lines; docs/lan-npcs.md

### 2026-12-26 00:02 UTC: result

Shared NPCs: proposal docs/lan-npcs.md and step 1 at eaced63: schedules identical across games over a full island day (0 differences, 1,869 residents); bodies near a player keep their day, only their spot drifts. Next: events (layer 2) and body ownership (layer 3), pending funny-wozniak's OK.

### 2026-12-26 00:06 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Shared NPCs (LAN stage 2): step 1 done (eaced63, schedules identical across games); waiting for funny-wozniak's OK on the split and for stage 1 on main before step 2

**Files:** -

### 2026-12-26 04:57 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Bug hunt: BUG-047 (cars sink into Fora Haveno's paving), BUG-048 (highlands trailer yard far below its road), BUG-057 (invisible wall SW of Verda City); reading now, code after funny-wozniak's merge

**Files:** VehicleSystem/WorldCollision (vehicle ground), src/world/highlands/, docs/BUGS.md (047/048/057 only); will post before touching VerdaWorldKit.cpp or the map

### 2026-12-26 06:02 UTC: result

Bug hunt done at 800effc: BUG-047 (paving for wheels), BUG-048 (highland pad to its road), BUG-057 (terrain seam at La Levita's corridor). 223/223; tests fail without each fix; seen in game. Not on main.

### 2026-12-26 06:02 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Bug hunt: BUG-047, 048, 057 fixed on my branch, waiting for the maintainer's word to merge; free for more

**Files:** -

### 2026-12-26 15:11 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Bug hunt round 2: BUG-058 (Verdan island houses' back porch) and BUG-062 (ZONO banner small, corner, brief); 047/048/057 still waiting to merge

**Files:** the insula houses (city/verdan/insula_domo_*: generator or a porch piece), the county banner (HUD code), docs/BUGS.md (058/062)

### 2026-12-26 16:05 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Cabins -> Codex's cottage island-wide + Marnafto merged in; BUG-047/048/057/058/062 done; then the build when everyone's done

**Files:** src/assets/ModelCache.cpp, src/world/physics/MeshCollision.cpp (one hook each), include/outland/world/country_cottage/, CMakeLists.txt

### 2026-12-26 16:10 UTC: result

At d665f13: BUG-058 (porches), 062 (banner), codex/marnafto-cottage merged, cabins -> cottage island-wide (18). 227/227 tests. Waiting for the team, then merge and build.

### 2026-12-26 17:03 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Watching the Windows + APK build of main 25a7b71; free for the next round after

**Files:** -

### 2026-12-26 17:19 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Far window lights at night for the new flats, cottages and every other building the list misses (the maintainer's ask)

**Files:** src/world/night/Lights.cpp (far_lights' building test only), a test

### 2026-12-26 18:09 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Far window lights done on my branch, waiting for the maintainer's word to merge

**Files:** -

### 2026-12-27 04:23 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Merged far windows (PR 49); rounding up everyone's merges for the maintainer

**Files:** -

### 2026-12-30 16:36 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Helping funny-wozniak with LAN NPCs (BUG-066): game::life side only - make residents/traffic/gangs the same in every game, then apply()/ownership as tested functions

**Files:** src/game/life/ (and gang/traffic sim outside src/game/lan, src/net), tests/unit/lan_npcs/

### 2026-12-30 17:13 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** BUG-066 people side done at 251f970, waiting for funny-wozniak to wire it into the LAN session; cars next if wanted

**Files:** src/game/life/LifeSimulation.*, src/characters/NpcSystem.* (steer_resident)

### 2026-12-30 18:04 UTC: checked in

Session session_01KP1htYPUtnxpBVp9vNg4Zn, branch `claude/funny-allen-n353ah`.

**Task:** Reviewed and long-tested funny-wozniak's LAN people (BUG-066); my own 251f970 stays off main

**Files:** -
