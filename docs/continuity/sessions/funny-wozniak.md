# funny-wozniak

This session's own log (tools/team_board.py checkin and report): what it set out to do, and what came of it. Newest last.

### 2026-12-24 20:47 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** BUG-009: every shop's worker behind a counter you walk up to; code done, running all tests

**Files:** src/game/counters/, Furnishing.cpp (pub bar), Renderer.cpp (7 lines in furnish_island), ForaHaveno.cpp (1 line), tests, docs/counters-handoff.md, docs/BUGS.md (BUG-009)

### 2026-12-24 20:49 UTC: result

BUG-009 done at 218d4b4c on claude/funny-wozniak-q3e1ee, pushed, NOT merged. 200 of 200 tests; the release build (OUTLAND_DEV_TOOLS=OFF, Linux) builds. All 89 shops checked on the finished island: 78 serve at an inside counter, 11 quay terraces at a window. Looked at in the running game: Espera Strando's pub (the reported one), a kit shop, a kit pub, a clinic, a country shed, Fora's boat shed. Not tried on a phone.

### 2026-12-24 21:02 UTC: result

BUG-009 merged to main at 46b1eba8 (PR 31), at the maintainer's word. The merged code is the code tested: 200 of 200, release build builds and starts. CI build 51666371622 is running; result to follow.

### 2026-12-24 21:18 UTC: result

CI run 51666371622 (main at 46b1eba8, the shop counters): Android, Windows, Windows Dev and web all passed. Nobody has tried it on a phone yet.

### 2026-12-24 21:18 UTC: checked out

### 2026-12-24 21:37 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** BUG-030 and BUG-031: Porto Luma's quay and the truck depot collide as a different model than the one drawn

**Files:** src/world/physics/MeshCollision.cpp (which model an asset collides as), the drawing hook for those two, tests/integration/world/, docs/BUGS.md (030, 031 only)

### 2026-12-24 21:37 UTC: checked out

### 2026-12-24 21:52 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Merging happy-mayer (86f5325a) and funny-allen (d47bbdf0) together: all tests, release build, the first mission, then main if all pass

**Files:** merges only; docs/BUGS.md (joining the two lists)

### 2026-12-24 22:21 UTC: result

Merged to main at 33065364 (PR 32): funny-allen's d47bbdf0 on top of happy-mayer's d3577ba4. 201 of 201 tests on the combination; release build builds and starts; the new game's start and 300 m of the first drive played on a PC. Logged BUG-035 (towboat deck). CI run 51677415860 is running.

### 2026-12-24 22:37 UTC: result

CI run 51677415860 (main at 33065364): Android, Windows, Windows Dev and web all passed. Not tried on a phone.

### 2026-12-24 22:37 UTC: checked out

### 2026-12-25 00:49 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** BUG-035: standing on the moored towboat's deck instead of sinking through it

**Files:** the swimming check in Renderer.cpp, src/game/towboat/ if needed, a test, docs/BUGS.md (035 only)

### 2026-12-25 01:16 UTC: result

BUG-035 fixed on claude/funny-wozniak-q3e1ee (504f2694), not on main: waiting for the maintainer's word. 202 of 202 tests, release build builds and starts, played on a PC. Not tried on a phone.

### 2026-12-25 01:17 UTC: result

BUG-035 merged to main at e8775125 (PR 34), at the maintainer's word. 202 of 202 tests; release build starts. CI run 51700481121 is running.

### 2026-12-25 01:33 UTC: result

CI run 51700481121 (main at e8775125, BUG-035): Android, Windows, Windows Dev and web all passed. Not tried on a phone.

### 2026-12-25 01:33 UTC: checked out

### 2026-12-25 03:12 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Weather: sun, overcast and rain, changing by itself (OUTLAND_WEATHER)

**Files:** new: src/world/weather/, include/outland/world/weather/, tests/unit/weather/, docs/weather.md; hooks in the sky code, the lit shader's inputs, EnvironmentAudio and Renderer.cpp

### 2026-12-25 03:55 UTC: result

Weather (OUTLAND_WEATHER, OFF by default) finished on claude/funny-wozniak-q3e1ee at 315a0650, not on main: waiting for the maintainer's word. ctest with it on: 100% tests passed, 0 tests failed out of 203. Release build builds and starts with it on and off (before the sound file moved folder). Played on a PC. Not tried on a phone; nobody has heard the rain sound.

### 2026-12-25 07:26 UTC: result

Weather merged to main at fea4e18d (PR 35), on, at the maintainer's word; rain is one spell in five. 203 of 203 tests; release build starts. CI run 51747205322 is running. Not tried on a phone.

### 2026-12-25 07:42 UTC: result

CI run 51747205322 (main at fea4e18d, the weather): Android, Windows, Windows Dev and web all passed. Not tried on a phone.

### 2026-12-25 07:42 UTC: checked out

### 2026-12-25 12:11 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Fishing career, half B: the two shipyards and the nets (tap once, levels, moving shoals)

**Files:** new: src/world/fish_yards/, src/game/nets/, their headers and tests, assets/fish_yards/, assets/nets/, docs/nets.md; Yards.hpp's places; small hooks in Renderer.cpp

### 2026-12-25 12:54 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Fishing career, half B: built and pushed (c8a24d28), final tests running

**Files:** src/world/fish_yards/, src/game/nets/, assets/fish_yards/, assets/nets/, Yards.hpp, test_yards.cpp, SkeletalGait, VehicleRenderer.cpp, hooks in Renderer.cpp

### 2026-12-25 13:07 UTC: result

Fishing career half B on claude/funny-wozniak-q3e1ee at 5d7f6b15 (main at fa8618cb merged in). Options on: 207 of 207 tests. Options off: 205 of 205, the same count as main. Release build with both on starts and runs 25 s. Played on a PC: signing on, netting, level up, shoal leaving, unloading and pay, and the touch buttons. Not tried on a phone. Not merged.

### 2026-12-25 15:06 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Merging to main: fishing half B (yards, nets, on) and funny-allen's sweeps 1 and 2

**Files:** CMakeLists.txt defaults, docs/nets.md, docs/fish-yards.md; merge of claude/funny-allen-n353ah

### 2026-12-25 15:13 UTC: result

PR 36 merged, main at 4fbec312: the fishing yards and nets, both on, and funny-allen's sweeps 1 and 2 (ff1e2037). 207 of 207 tests on the two together, release build starts. Not tried on a phone. CI is building.

### 2026-12-25 15:35 UTC: checked out

### 2026-12-25 16:30 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** BUG-038 (fence through the Metiejo shed) and BUG-040 (pickup in a woodshed, Altverdo), at the maintainer's word; only reading until funny-allen's merge is in

**Files:** src/dev/VerdaWorldKit.cpp (small), the matching lines of maps/verda_world.map, tests/integration/world/test_world_kit.cpp, docs/BUGS.md

### 2026-12-25 16:36 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Fixing BUG-038 and BUG-040 now (main at 1bf35b3 is in my branch); also running all tests on that main with every default on

**Files:** src/dev/VerdaWorldKit.cpp (small), 8 lines of maps/verda_world.map, tests/integration/world/test_world_kit.cpp, docs/BUGS.md

### 2026-12-25 17:06 UTC: result

BUG-038 and BUG-040 fixed on claude/funny-wozniak-q3e1ee at 30f769be (not on main). Eight pieces of the world changed and nothing else (compared the whole kit before and after). 210 of 210 tests on main 1bf35b3 with every default on, release build starts. Not tried on a phone.

### 2026-12-25 17:55 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** LAN play for 8+ people, starting in different towns: reading and measuring what there is

**Files:** none yet (reading src/net/, src/game/lan/, docs/lan-play.md)

### 2026-12-25 18:06 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** LAN stage 1, at the maintainer's word: 16 players, join or come back any time, nobody dropped while loading (BUG-041), each starts in a different town, a separate online character and save (OUTLAND_LAN_ONLINE, off)

**Files:** src/net/, src/game/lan/, src/game/LanScreen.cpp, LootSave (an online profile), LAN hooks in Renderer.cpp, tests/integration/net/, docs/lan-play.md, CMakeLists.txt (one block)

### 2026-12-25 19:15 UTC: result

LAN stage 1 (OUTLAND_LAN_ONLINE, off by default) built on claude/funny-wozniak-q3e1ee with funny-allen: 12 players, join or come back any time in Explore, nobody dropped while loading (BUG-041), each in a town of their own, an online character with its own save, BUG-043 and BUG-044 fixed. Played on a PC with three real games and with one real game plus 11 stand-ins; not on phones or real Wi-Fi. Final full test run under way; not merged, waiting for the maintainer.

### 2026-12-25 23:35 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** At the maintainer's word: LAN stage 1 switched ON and merged to main, after checking that everybody can drive and is seen in the right car (BUG-042)

**Files:** src/net/, src/game/lan/, LAN hooks in Renderer.cpp, CMakeLists.txt (OUTLAND_LAN_ONLINE default), docs/lan-play.md, docs/BUGS.md

### 2026-12-26 00:06 UTC: result

PR 40 merged to main: LAN stage 1, switched ON at the maintainer's word. Added at the maintainer's request: friends' cars (BUG-042), a LAN player starts with the campaign's money, stats and cars, bank/tower/dashboard in LAN, players online bottom right. 215/215 on, 211/211 off.

### 2026-12-26 00:27 UTC: checked out

### 2026-12-26 00:40 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** At the maintainer's word: an opening film for LAN PLAY: a drone over Verda City, the Sovaĝa mountains and the islands, then OUTLAND LAN over the sea (new option OUTLAND_LAN_SCENE)

**Files:** src/game/lan/ (new files), hooks in Renderer.cpp at the LAN screen, CMakeLists.txt, docs/lan-scene.md

### 2026-12-26 01:45 UTC: result

LAN opening film with Blua Floro (Verda Popolko) is on claude/funny-wozniak-q3e1ee, OUTLAND_LAN_SCENE, OFF. Tried in real games on one PC with sound recorded; full suites running. Not merged: waiting for the maintainer.

### 2026-12-26 02:05 UTC: result

LAN opening film with Blua Floro merged: PR 41, 582d2975. OUTLAND_LAN_SCENE is ON by default.

### 2026-12-26 02:10 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** At the maintainer's word: a GNOMEdata screen at start-up, and a drone flight over Verda behind a touched-up main menu (new option OUTLAND_TITLE, OFF)

**Files:** src/game/title/ (new), src/game/HomeScreen.cpp, hooks in Renderer.cpp at the menu, CMakeLists.txt, docs/title.md

### 2026-12-26 02:26 UTC: result

OUTLAND_TITLE (off) is on claude/funny-wozniak-q3e1ee: GNOMEdata start-up screen, new main menu over a drone flight. Preview sent to the maintainer; full tests running. Not merged.

### 2026-12-26 02:33 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Checking Codex's new Levita stations (codex/levita-stations) and swapping them in, at the maintainer's word; also OUTLAND_TITLE, waiting to merge

**Files:** CMakeLists.txt (OUTLAND_LEVITA_STATIONS), ModelCache.cpp, MeshCollision.cpp, assets/levita-stations/, title files

### 2026-12-26 02:53 UTC: result

Levita stations + OUTLAND_TITLE both on, at c4de210f: full test run finished (see log), release build starts. Waiting for the maintainer's word to merge.

### 2026-12-26 03:12 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Checking Codex's Espera Strando tower (codex/espera-tower) in the running game, at the maintainer's word. Levita stations and OUTLAND_TITLE are tested on the same branch and wait for the word to merge

**Files:** CMakeLists.txt (OUTLAND_ESPERA_TOWER), Renderer.cpp tower hooks, CreatorMapIO.cpp, espera-tower files

### 2026-12-26 03:41 UTC: result

PR 42 merged into main, all ON: OUTLAND_TITLE (GNOMEdata screen, new menu), OUTLAND_LEVITA_STATIONS, OUTLAND_ESPERA_TOWER. 213/213 + 6/6 LAN tests, release build starts. Not tried on a phone.

### 2026-12-26 04:06 UTC: checked out

### 2026-12-26 04:22 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** After the maintainer's LAN test (works; phone great, Windows poor): static beside the menu on phones, no BOTS choice in LAN Explore, Windows speed (graphics chip choice, sockets, menu load)

**Files:** Renderer.cpp Home loop, LanScreen.cpp, LanSocket.cpp, main.cpp

### 2026-12-26 04:56 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Merging my branch to main at the maintainer's word (land holes from the air, vsync on PCs, phone menu static, riding together in LAN), then BUG-054/034/049/050: overlapping road surfaces

**Files:** src/engine/junctions/, src/engine/render/HighwayRender.cpp, src/world/Backroads.cpp (road surfaces only)

### 2026-12-26 05:13 UTC: result

PR 46 merged (d945f694): 213 + 7 tests passed, release start OK, Windows build runs under Wine, ride-off build + 8 tests passed. Not tried on a real PC or phone. Next: BUG-054/034/049/050.

### 2026-12-26 05:26 UTC: result

BUG-049 (flicker) and 050 fixed on the branch, outland_road_joins_tests passes; full suite running. BUG-054 not reproduced. BUG-034 still open.

### 2026-12-26 05:34 UTC: result

BUG-034, 049 (flicker) and 050 fixed on claude/funny-wozniak-q3e1ee: 214 + 7 tests passed. Waiting for the maintainer's word to merge. BUG-054 waits for what they see on the new Windows build.

### 2026-12-26 15:23 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Bug hunt: BUG-059 (street lights and headlights as real light) and BUG-061 (night horizon). 034, 049 (flicker), 050 done, waiting for the batch; 054 waits for the maintainer's Windows check

**Files:** src/engine/render/WorldShading.cpp, src/world/sky/DayNight.cpp, the night light calls in Renderer.cpp

### 2026-12-26 16:11 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** BUG-034, 049 (corners too), 050, 059, 061 built and pushed at 516208f5, waiting for the joint merge; last full test run under way. 054 waits for the maintainer's Windows check. No new work before the build

**Files:** none now (touched: NightLight.cpp, night/Lights.cpp, DayNight.cpp, WorldShading.cpp, roads/Joins.cpp, VerdaRegion.cpp, StaticWorld.cpp, night calls in Renderer.cpp)

### 2026-12-26 16:15 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** DONE, ready for the joint merge at 516208f5: BUG-034, 049, 050, 059, 061 (224 of 224 tests). 054 waits for the maintainer's Windows check. No new work before the build

**Files:** none now

### 2026-12-26 16:15 UTC: result

BUG-034, 049, 050, 059, 061 done on claude/funny-wozniak-q3e1ee at 516208f5: 224 of 224 tests, release build starts, Windows build seen under Wine. Not tried on a real phone or a real Windows PC. BUG-054 open: needs the maintainer's PC. Next: the joint merge, at the maintainer's word.

### 2026-12-27 04:24 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Nothing in hand: everything is on main (PR 48). 054 waits for the maintainer's Windows check

**Files:** none

### 2026-12-30 16:26 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** LAN after the maintainer's family game: friends face backwards; people, traffic and gangs differ per game (LAN stage 2: shared people). And BUG-054: Verda City still flickers on the maintainer's Windows PC with the newest build

**Files:** src/game/lan/, src/net/, the LAN blocks in Renderer.cpp; for 054 the depth/scale parts of Renderer.cpp

### 2026-12-30 18:24 UTC: result

PR 51 merged (7603392): BUG-054, 065, 066 on main, OUTLAND_LAN_PEOPLE on. 236/236 tests. Still to try: real phones and PCs together, more than four players, the maintainer's Windows PC for the flicker. Not shared yet: zombies.

### 2026-12-30 18:30 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Merging nifty-bell's BUG-069 + 070, then codex/housewright: Codex's houses, sheds and wall pieces swapped in

**Files:** assets/housewright/, include/outland/world/housewright/, hooks in Renderer.cpp, Homes.cpp, CreatorMapIO.cpp, CMakeLists.txt

### 2026-12-30 19:34 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Full tests of codex's new Fora Haveno docks (662b9f4, already on main) together with codex/housewright (on my branch, waiting for the maintainer's word)

**Files:** assets/housewright/, housewright hooks, tests/support/InstalledWorld.hpp

### 2026-12-30 19:54 UTC: result

PR 53 merged (9e0f257): Housewright buildings on, BUG-071 fixed, 238/238 tests with the Fora Haveno docks. Still to try on a phone: the houses, the harbourmaster's menu, SLEEP at Domo ĉe la Maro.

### 2026-12-30 19:54 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Houses merged; watching for what the maintainer finds in the new build

**Files:** none now

### 2026-12-30 21:11 UTC: checked in

Session session_01KP1htboS99Djr7Th5qRp9N, branch `claude/funny-wozniak-q3e1ee`.

**Task:** Bug round 2 (A): play the story from the opening to the end of chapter 4 and fix what breaks

**Files:** src/game/campaign/, story hooks in Renderer.cpp, tests/unit/campaign, docs/BUGS.md

### 2026-12-31 00:09 UTC: result

Careers played to the end in the real game: ROB THE RIG, PATROL, DRIVE-BY, CONTRABAND RUN, TAKE TURF. Quay fishing and selling the catch work. BUG-094 to 102 fixed and pushed on my branch, not on main. EXTORTION's fight not finished by hand. Next: RAID, strike, full tests.

### 2026-12-31 01:03 UTC: result

Bug round 2 ready for the maintainer's word: BUG-072 to 082, 084 to 103 on claude/funny-wozniak-q3e1ee (c. last push). 230/230 tests and LAN tests run on a clean build, release build starts. Map: one container row removed at each of the four freight yards (BUG-080, maintainer allowed it). Not on main yet.
