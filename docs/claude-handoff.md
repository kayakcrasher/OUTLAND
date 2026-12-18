# Handoff for the next Claude session

Written Dec 16, 2026, at the end of a long session whose context has already been summarised
once. Read this before doing anything else. Then read `docs/road-to-playable.md`, which is the
plan.

## Who and how
- The player and their wife play OUTLAND together. They are in **US Central time**, and usage
  refills at **8:59 AM Central**.
- Work on branch `claude/charming-sagan-7n7ess`. Commit and push there only. Don't open PRs
  or merge to `main` unless asked.
- Commit message trailer:
  ```
  Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
  Claude-Session: https://claude.ai/code/session_01KP1htauWEY9RmRrMe31xLs
  ```
- Docs rules: document what exists and mark its status. New names or lore need the player's
  sign-off. All current names are approved, including Freŝa, the castle houses, the Domaro and
  everything at the harbour.
- The player likes homemade (generated) assets more than downloaded ones. Bug reports come
  first, before planned work.

## Today's job (Dec 17): separate the engine from OUTLAND (measured and mapped; the split waits for a go-ahead)
Read `docs/architecture/renderer-map.md` first.
See "First: separate the engine from OUTLAND" in `docs/road-to-playable.md`. In short:
`src/engine/render/Renderer.cpp` (12,191 lines, 1,163 references to `game::`) holds the main
loop, menus, HUD, phone and job boards as well as the drawing. Move the game parts out into
`src/game/` as **pure moves** (no gameplay changes), one step at a time. Build, run all 122 tests
and push after each step. Revert a step that breaks something.

## Building (the scratchpad may have been wiped; rebuild it if so)
- raylib 6: CMake fetches the pinned commit for the cross builds. The desktop builds here used a
  local install at `$S/raylib/install` (`S=/tmp/claude-0/s/949774981917/scratchpad`). If that's
  gone, build raylib 6 from source into it, or let CMake fetch it.
- **ccache** is installed in the cloud machine (`apt-get install -y ccache` if it's gone).
  CMake uses it automatically.
- Configure the main build with **`-DOUTLAND_QUICK_RENDERER=ON`** for fast iteration:
  `Renderer.cpp` builds at `-O1`, about 88 s instead of about 228 s per edit. Never use it for
  release builds.
- **Main build** (the tests): `$S/build`, Ninja, RelWithDebInfo, `OUTLAND_BUILD_TESTS=ON`,
  `OUTLAND_DEV_TOOLS=OFF`.
  - `timeout 590 cmake --build . -j4`, then `ctest -j4`: **122 tests, all passing** at commit
    time.
  - A full build takes several minutes, so run it in the background.
- **Dev build** (game with dev tools, world builder): `$S/devbuild`, `OUTLAND_DEV_TOOLS=ON`,
  `OUTLAND_BUILD_TESTS=OFF`.
  - Targets `outland` and `outland_build_world`.
  - Dev-only tests (for example `outland_creator_session_tests`) need `OUTLAND_BUILD_TESTS=ON`
    in this build.
- The city kit generator (`python3 tools/generate_city_kit.py`, `--check` in ctest) writes
  `assets/verda/city/**` and `include/outland/creator/CityAssetCatalog.hpp`.

## Seeing the game (headless)
- Xvfb: `Xvfb :99 -screen 0 1280x720x24 &`, then `DISPLAY=:99`. Use `LIBGL_ALWAYS_SOFTWARE=1`.
  Programs linked to the shared raylib need
  `LD_LIBRARY_PATH=$S/raylib/install/lib`.
- To screenshot from a fixed camera, launch the dev build with these environment variables:
  ```
  HOME=$S/home3 OUTLAND_DEV_SLOT=2 OUTLAND_DEV_STORY=skip OUTLAND_DEV_CLOCK=1,13
  OUTLAND_DEV_SPAWN="x,z,yaw" OUTLAND_DEV_EYE="ex,ey,ez,tx,ty,tz"
  ```
  Then: wait 20 s, click at (640, 390) with xdotool to start, wait about 2 minutes,
  `import -window root shot.png`, and `pkill -f devbuild/outland`.
- On foot, the same command without `OUTLAND_DEV_EYE` (press `m` for the map).
- `OUTLAND_DEV_SPAWN="x,z,yaw,height"`: the height picks the floor under it (upper storeys, the basement). Yaw 0 faces south (+z), 90 east, 180 north.
- `OUTLAND_DEV_TRACE=1` logs the player's position twice a second (`TRACE player x y z grounded`): walk with `xdotool keydown w` and read where you got to.
- The Polico HQ's model frame: world x = -28 - local x, world z = -198 - local z, ground floor at local y 0.25. The stair foot (first flight) is world (-16, -199.3), facing north.

## The world map: an important gotcha
`maps/verda_world.map` (the shipped world) is **not** regenerated from the world builder: the
builder's output differs from it. New kit pieces are placed at the **end** of
`build_verda_towns` (after `suda_harbour`), so older ids stay stable. Their lines are then
**mirrored** by hand into the committed map:
- ASSET, MARKER and PURPOSE lines go after the last line of each kind in the first settlement
  section (`village_espera`);
- ROAD lines go into the town's own section.

The script used for the harbour shows how (the gist):
`$S/devbuild/outland_build_world $S/kitworld.map /home/user/OUTLAND`, then copy the new lines
across.

## Recent work (all pushed)
- **Suda Haveno's harbour:** quay, Kajstrato terraces, fish market, trawlers, breakwater and
  lighthouse. See `docs/haveno-de-suda.md`; layout in `layout::suda_*`.
- **Castle houses and the Domaro** in Verda City (`docs/cities.md`).
- **The stale builder map fix.** A personal `verda_creator.map` older than the shipped world no
  longer overrides it (`CreatorMapIO::startup_map`). This should fix the pale ground holes on the
  player's Windows PC (task #12, waiting on their check).
- **Seven new NPCs:** shelved at the player's request (commit `c105edf`, reverted by
  `42399ca`). Bring them back only when asked.

## Next after the split
In order:
1. the v0.5 release candidate;
2. the bug bash;
3. the first 30 minutes;
4. `CREDITS.md` (all downloaded packs are free with credit);
5. fishing and boats, the first big feature after v0.5 (no water physics exists yet).

## Bug bash, December 17 (in progress)

Rule from James: no builds until tonight; commit everything. Bug fixes and polish to what exists
come before new features.

Done and pushed:
- Version back to 0.4.0, the current release. It becomes 0.5.0 only when James says v0.5 ships.
- Campaign opening: the player arrives unarmed. Uncle Ron talks from 4.5 m. Talk boxes sit low on
  the screen, and the message rows move up to clear them. Pop-up messages have a dark band.
- Map: town names and the Stela Turo label are drawn on top of the icons.
- Street events (muggings, stranded drivers and the rest) come up for the Polico only. Chapter 3's
  street goal is "Do 25 jobs" for everyone else.
- Picolando:
  - named as itself, not "Pub";
  - the order card wraps;
  - the camera stops at shop signs;
  - paved fronts (`civic/pizzeria_forecourt.glb`), mirrored into `verda_world.map`;
  - a permanent clerk behind each counter;
  - the clerks' red polo and cap.

Not yet seen running: the clerk's uniform. It passes `-fsyntax-only`; build and check it tonight.

Seen, still open:
- About 8 townspeople crowd Picolando Verda's door at lunchtime.
- The gang news line can overlap other messages.
- The pizza delivery drive itself is untested (too slow under software rendering here).

### The Polico redesign (December 17, not built yet)

See [polico.md](polico.md). New and changed:
- Models: `civic/police_hq.glb` (Art Deco, three storeys and a basement range),
  `civic/police_garage.glb` (the HQ's four-bay garage) and `civic/police_station.glb` (now two
  storeys with an open garage, same bounds as before).
- `world::polico` (`include/outland/world/Polico.hpp`) holds the HQ's and garage's positions and
  the points in them.
- The world kit puts the HQ and garage in Verda City and the towns' cars in their garages. The map
  lines were mirrored **by hand**: run `outland_build_world` tonight and diff the police lines
  against `verda_world.map`.
- The cellar: `WorldCollision::ground_height` and `CombatWorld::trace_segment` ignore the land
  inside the HQ's walls.
- The training camp is now the basement range. The outdoor camp and its search are gone, and the
  drills are 10/17/13 m.
- The Ĉefo stands in his office. The Interceptor spawns on the garage's apron.

Check tonight:
- the unit and integration tests (emergency services and world kit updated, HQ front door added);
- walking down to the range and shooting a drill;
- that the third-person camera behaves in the basement and the stairwell;
- that a patrol car drives out of a station's garage and out of the HQ garage;
- the Ĉefo's talk distance across his desk;
- that no grass shows inside the HQ.

### Interchange embankments and Picolando's door (not yet built)

- **Invisible wall at the roundabout interchanges.** The retaining walls beside each ring's
  climb stopped anything within 3 m of their foot, a car up on the ring included (the drawn wall
  stands 15 cm above the ring road). Highway collision runs now carry their drawn top: retaining
  walls, parapets (1.05 m), guardrails (.74 m) and interchange Jersey barriers (.82 m). Anything
  over the top passes. A car's collision probes now sit at the car's own height when it is
  airborne. `test_interchanges` checks a retaining wall at both levels.
- **Crowd at Picolando's door.** The pizzeria's life place was a 3 m box round the marker just
  inside the door, so lunch crowds stopped in a knot there. The place is now the front room
  (`picolando::dining_z`, `dining_size`). Everyone going into any building now heads for their own
  spot in it (`inside_spot`), not its middle.

Check tonight: drive off a ring's embankment and land; drive into a retaining wall from the slip
road (still a wall); lunchtime at Picolando Verda (people spread in the front room); that diners
don't get stuck on the little tables.

## The message stack (no more overlapping news lines)
The news lines, prompts and status rows across the middle of the screen used to sit at fixed heights. Because of that, the gang news, the career CALL line, cheat and story messages lay over each other and over talk boxes.

They are now gathered through the frame (`Banner`, `banner(...)` in Renderer.cpp) and drawn together at its end:
- **Placement:** they stack upward from just above the bottom prompts, and above a talk box.
- **Wrapping:** each line wraps to most of the screen's width.
- **Order, lowest first:**
  1. Prompts and status (desk, prison, home, bus/train, poker).
  2. Your own messages.
  3. Pizza.
  4. Career.
  5. Mafio.
  6. Walking man.
  7. Ranch/freight news.
  8. Gang news.
- **Overflow:** a message that doesn't fit under the top HUD waits its turn.

Gang news (raids, turf, gang wars, the gangs in prison) reaches gang members and on-duty police only. The gang system's war and drive-by announcements are marked `message_gang_news()`.
