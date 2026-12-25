# Notes for New Sessions

Practical things earlier sessions learned the hard way, for the next Claude, Codex or person.
The rules themselves are in [AGENTS.md](https://github.com/kayakcrasher/OUTLAND/blob/main/AGENTS.md), which always wins over this page.

> **Source audit:** 2026-12-25, `main` at `1bf35b3b`, version 0.4.6. Figures were read from the source
> and the published map. Status words follow the [[Documentation Standard|Documentation-Standard]].
> The source code wins when this page is out of date.

## Before you start

- **Read the board again just before you say or build anything.** `tools/team_board.py read`. Work that
  was free an hour ago may be finished now.
- **Search `docs/` for your topic.** Most systems have a `docs/<topic>.md` or `docs/<topic>-handoff.md`.
- **Do not trust an old description over the source.** Some documents describe plans, not code.

## Building

- **CMake remembers old switch values.** When a feature is turned on by default in `CMakeLists.txt`, a
  build folder that already exists keeps its old OFF, and its tests are silently missing. Configure with
  `-U OUTLAND_<TOPIC>`, or check `CMakeCache.txt`. If your test count is lower than others report, look
  here first.
- **`Renderer.cpp` takes minutes to compile.** Put rules in their own files with their own tests, and get
  those right before touching it. `OUTLAND_QUICK_RENDERER=ON` compiles it faster, for development only.
- **Check the build with your switch on and off.** Off must behave exactly like `main`.
- **Build a release too** (`OUTLAND_DEV_TOOLS=OFF`): code that only exists in development builds breaks there.

## Testing

- **The full suite can be split** into parts that run side by side, for example
  `ctest --test-dir build/dev -I 1,,4`, then `-I 2,,4` and so on.
- **Tests for places should use the installed island.** `tests/support/InstalledWorld.hpp` loads the map and
  every world pass in the game's order. The bare map alone is not what the player sees.
- **Adding a world pass?** Add it to `InstalledWorld.hpp` and to `OUTLAND_WORLD_PASSES` in `CMakeLists.txt` as
  well as to `Renderer.cpp`.
- **Menu text overflows quietly.** The talk menu fits about 26 characters in a title, 43 in the detail line
  and 9 in the price. The fishing company's tests check this (`menu_fits`).
- **GitHub does not run the test suite.** A green build there means it compiled and packaged.

## Playing without a screen

The game runs on a virtual display with software drawing. It is slow (about 15 frames a second), so allow
time for the menu and the world to load before clicking.

```sh
Xvfb :81 -screen 0 1280x720x24 &
DISPLAY=:81 LIBGL_ALWAYS_SOFTWARE=1 HOME=/tmp/outland-home build/dev/outland
```

- **Give it its own `HOME`**, so test saves never mix with real ones.
- **Look at the screenshots.** Many faults here pass every test and are obvious in a picture.
- This is not a phone test. Say so when you report.

**Development switches** are environment variables that skip straight to a situation. They only work with
`OUTLAND_DEV_TOOLS=ON`. All of them: `grep -rn "OUTLAND_DEV_" src`.

| Variable | Does |
|---|---|
| `OUTLAND_DEV_SLOT=N` | Campaign goes straight into save slot N |
| `OUTLAND_DEV_STORY=wreck` or `skip` | Start on the quay, or in free play |
| `OUTLAND_DEV_CLOCK=day,hour` | Set the island's clock |
| `OUTLAND_DEV_WEATHER=sun`, `overcast` or `rain` | Hold the weather. Use `sun` for pictures you will compare. |
| `OUTLAND_DEV_MONEY=N` | That much in the wallet |
| `OUTLAND_DEV_DRIVE=hatchback` | At the wheel of that vehicle |
| `OUTLAND_DEV_CAREER=police` | Start in a career |
| `OUTLAND_DEV_BOAT=boat_dinghy` | At the helm of a boat |
| `OUTLAND_DEV_FISH=1` | A rod and bait |

## Where a feature connects

`Renderer.cpp` is the game loop, so most features need small hooks there, inside `#ifdef OUTLAND_<TOPIC>`.
Search for section titles such as `HOME SCREEN`, `MOVEMENT DIRECTIONS` and `CAMERA POSITION` instead of
line numbers, which change daily. A career usually needs these:

| Hook | Find it by |
|---|---|
| Its state, and where it is saved | `career_path+".` |
| Someone to talk to | `TalkWith` |
| "Are you sure?" questions | `Pending` |
| Compass marks | `compass_marks.push_back` |
| A line in the journal | `quests.push_back` |

[The fishing company](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/fishing-company.md) is a small complete example: rules and save in
`src/game/fishing_company`, tests beside it, and only hooks in the game loop.

## Surprises

- **Saves:** name a new save file after the slot's path (`career_path+".topic"`). Erasing a slot removes
  everything with that beginning, so a new file is covered without extra work.
- **Vehicles made while playing are not saved with the map.** If a boat or car must be there next time, your
  feature has to remember it and put it back.
- **The sea has things standing in it.** A free-looking berth may be under the cargo ship or on a moored
  boat that is only scenery. Check it on the real map and look at a picture.
- **A roof can be mistaken for the floor.** Look for the ground from just above the height you expect, not
  from high up.
- **Sea level is -32 m**, not 0.
- **A model's size does not say if you can walk through it.** Collision uses its real triangles.
- **`config/verda_world.cfg` is not read by the game**, and `src/physics` is empty: collision is in
  `src/world/physics`.

## Finishing

- Write down what is **not** done or not tried, as plainly as what is.
- Report real test numbers on the board, then check out.
- Only the maintainer decides what goes into `main`.
- When you learn something the next session would want to know, add it here.
