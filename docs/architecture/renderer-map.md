# Renderer.cpp: the map, the measurements and the plan to split it

`src/engine/render/Renderer.cpp` is 12,191 lines. Despite its name, it is OUTLAND's whole game
loop: the main menu, input, every interaction, combat, cameras, the drawing and the HUD. This
page records what is in it, why it makes builds slow, and how to take it apart safely.

*Status: measured and mapped (Dec 17, 2026). The split itself has not started: it needs a decision
(see "The plan").*

## The measurements
Measured in the cloud build machine (4 cores, GCC, RelWithDebInfo):

| What | Time |
|---|---|
| Rebuild after touching `Renderer.cpp`, before today | about 228 s |
| …of which: compiling `Renderer.cpp` at `-O2 -g` | about 188 s |
| …of which: archiving and relinking every test | about 6 s |
| Parsing the file alone (`-fsyntax-only`) | about 5 s |
| Compiling it at `-O1 -g` | 86 s |
| Compiling it at `-O0 -g` | 20 s |
| Full build from scratch, with ccache | 202 s |
| Rebuild after `touch` with no real change, with ccache | 4 s |

**Why it's slow.** Parsing takes seconds, but the optimizer works on whole functions, and its
cost grows faster than the function's size. `Renderer::run()` is a single function, lines
567–12171 (about 11,600 lines), with 67 lambdas inside it. The fix is to make it many smaller
functions. That would also make it an engine and a game instead of one thing.

## What changed today (in effect now)
- **ccache.** CMake uses it automatically when it's installed (`OUTLAND_CCACHE`, on by
  default). Rebuilds after switching branches, reverting or cleaning reuse earlier work.
- **`OUTLAND_QUICK_RENDERER`** (off by default; development only, never a release). Compiles
  `Renderer.cpp` at `-O1`. A rebuild after editing it takes about 88 s instead of about 228 s,
  and all 122 tests pass with it on.

## The map
`Renderer.cpp`, by line (Dec 17, 2026):

| Lines | What |
|---|---|
| 1–155 | Includes |
| 156–517 | File-scope helpers: keyed text, bus stops, the model cache, window knock-outs, draw stats, `AssetThumbnails`, `WorldDrawCache`, `PlayerState` |
| 518–562 | `Renderer::initialize`: the window |
| 567–2317 | `run()` setup: about **860 variables** for the whole session (world, life, careers, vehicles, menus, saves) and most of the 67 lambdas (`save_campaign`, `apply_settings`, `rebuild_signs`, `furnish_island`, `krimulo_hostile`, the hat and locker drawing, `tour_shot`...) |
| 2318 | The frame loop: `while (!WindowShouldClose())`, about **4,900 variables** declared at its top level |
| 2383–3575 | The home screen (main menu, slots, settings, campaign start) |
| 3576–3728 | The pause menu and returning home |
| 3729–4771 | Input, and everything USE does: shops, robbery, poker, arrests, the truckers, joining sides, the crew, the Chief, doors, island life (gossip, Sundays, races), churches, the car dealer |
| 4772–5032 | The Policio's desk and armory, the gangs' gun men |
| 5033–5877 | The motor trade (pumps, Meĥanikejo, the car lot) and driving: lights, hitching, the radio, CB backup, throttle, getting unstuck |
| 5878–5908 | The Dev Lab |
| 5909–6309 | View mode, sights, camera look, movement, window vault, terrain follow, jump and gravity, the ballpark stands, the parachute drop |
| 6310–6660 | Camera position (scopes, the drop, riding with the crew, La Levita, the bus) |
| 6661–7302 | Shooting, tags, grenades, healing, reloads, the match clock, police gunfire, cars hitting people |
| 7303–8709 | LAN play, then bots, NPCs, life, traffic and the rest of the world update |
| 8710–9747 | Drawing: time of day, the terrain, foliage, the world, vehicles, characters |
| 9748–10027 | The player's body |
| 10028–12170 | The HUD (about 2,100 lines): every panel, the phone, the map, the menus' overlays |
| 12175– | `Renderer::shutdown` |

## The plan
Moving a section out can't be a plain cut and paste. Each section reads and writes dozens of
the session's 860 variables and the frame's 4,900, through the lambdas' `[&]` captures.
Splitting it needs those variables gathered into named state first. In order, each step is
built, tested (122 tests) and pushed on its own:

1. **Move the file-scope helpers (lines 156–517) into their own files.** This is a pure move
   with no risk, but a small gain.
2. **Gather the session's variables into a `GameSession` struct.** In `run()`, each one becomes a
   reference to the struct's member (`auto& money = session.money;`), so not one line of the
   loop changes. This step is mechanical but large (about 860 lines). It's the step that
   unlocks everything after it.
3. **Pull out sections as functions taking `GameSession&`,** starting with the ones that read
   more than they write: the HUD (about 2,100 lines), then the home screen and the pause menu,
   then the drawing. Their frame-level inputs go in a small per-frame struct. Each function
   lands in `src/game/` (for example `game/ui/Hud.cpp`) or `src/engine/render/` (the drawing),
   so the engine side keeps only drawing.
4. **Turn the lambdas into named functions,** grouped by system (saves, settings, prison,
   outfits), in their systems' own files.
5. **Last:** what's left of `run()` is OUTLAND's game loop, calling an engine that draws. Then
   the engine can be built as its own library.

**The risks, and how we contain them.**
- Step 2 touches every system at once. Mistakes would mostly fail to compile rather than
  misbehave, and the tests cover saves, roads, traffic, combat, careers and life.
- One thing tests don't see is initialization order: some variables are set up from others. The
  struct must keep their order exactly.
- After step 2, play the game for 10 minutes before going on.

**Expected gain:** an edit to the HUD or a menu recompiles only its own file, in seconds. The
loop that remains should compile in well under a minute at `-O2`.
