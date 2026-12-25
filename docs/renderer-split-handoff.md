# Renderer.cpp split: handoff

Branch: `claude/nice-ritchie-n34y3v` (alias `nice-ritchie`). **Not on main**: it goes there only on
the maintainer's word, under the board's merge lock.

## What it is

`src/engine/render/Renderer.cpp` was 16,061 lines, and `Renderer::run()` alone was 15,244 of them:
the game's setup and its whole frame loop in one function. Several sessions edit it at the same time.

`run()` is now cut into 22 parts in `src/engine/render/renderer_run/*.inc`. Each part is
`#include`d back inside `run()` at the exact place its text came from. `Renderer.cpp` keeps the
helpers above `run()`, the start of the setup, the frame loop's opening lines and its last lines:
1,092 lines.

**This is a move, not a rewrite.** Not one character of code changed. The compiler sees the same
function:
- `tools/split_renderer.py check` preprocesses the joined and the split file (`g++ -E -P`) with the
  real build's flags from `build/*/compile_commands.json`, and again without `OUTLAND_DEV_TOOLS`
  (the release build). The output is byte-identical: 117,815 and 109,893 lines.
- `join` gives back the original file exactly.
- A part is not a header and not a separate source file. It is `run()`'s own text: its locals,
  lambdas and `continue`s all work as before. Every part starts and ends at the top level of `run()`
  or of the frame loop. The tool refuses any cut that splits a `{ }` block or an `#if ... #endif`.

| Part | Lines | What |
|---|---|---|
| `01_setup_world` … `05_setup_late` | 163-538 each | run()'s setup, before the frame loop |
| `10_home_screen` | 1,307 | HOME SCREEN |
| `11_pause_menu` | 177 | PAUSE MENU AND RETURN HOME |
| `12_input` | 1,227 | INPUT |
| `13_policio_armory` | 261 | the Policio's desk and armory, the gangs' gun men |
| `14_motor_trade` | 1,473 | the motor trade: pumps, Meĥanikejo bays, the car lot |
| `15_police_car_lights` | 659 | from LIGHTS / L in a police car to DEV LAB |
| `20_movement` | 502 | DEV LAB, view mode, sights, camera look, movement, vault, jump, the drop |
| `23_camera` | 475 | CAMERA POSITION, up to the first-person gun |
| `24_guns` | 884 | the first-person gun, reloads, shooting |
| `25_lan_and_world` | 1,536 | LAN play, then the world's update up to DRAW |
| `30_draw_setup` | 236 | DRAW, TIME OF DAY |
| `31_draw_world` | 1,297 | VERDA TERRAIN, FOLIAGE, the training arena and the world's models |
| `32_player_body` | 389 | PLAYER BODY |
| `33_hud` … `36_hud_compass` | 470-883 each | HUD, La Mafio, MENU, the compass |

The cuts are defined by **lines of code, not line numbers** (`PARTS` in `tools/split_renderer.py`):
mostly the `// ====` section titles already in `run()`, plus a few comment lines in the setup.
Please keep those lines as they are. If you need to change one, change it in `PARTS` too.

## Working with it

- **Edit the part** that holds the code, as you would have edited `Renderer.cpp`. Parts compile
  only inside `run()`.
- **Moving code between parts, or adding a part:** `join`, edit, change `PARTS`, `split`, then
  `check`.
- **Test:** `outland_renderer_split_tests` (ctest) runs `tools/split_renderer.py verify`, which only
  reads. It checks that the files on disk are exactly the tool's split: every cut line still in place
  and at the top level, and no header or `#include` edited.
- `tools/split_renderer.py points` lists every place `run()` could be cut.
- Grep across `src/engine/render/` (not only `Renderer.cpp`) to find code in `run()`.

## Your branch has edits in Renderer.cpp from before the split

Git does not follow text from one file into another, so merging the split into a branch that changed
`run()` conflicts. Don't port your hunks by hand. Merge the unsplit main first, then let the tool
split your merged file the same way:

```bash
git fetch origin
# The commit on main that split the file (the one that added renderer_run/):
SPLIT=$(git log origin/main --diff-filter=A --format=%H -1 -- src/engine/render/renderer_run/10_home_screen.inc)

# 1. Main as it was just before the split: an ordinary merge (resolve, build, test, commit).
git merge "$SPLIT^"

# 2. The split itself, made from your merged Renderer.cpp.
git merge --no-commit "$SPLIT" || true                 # (conflicts in Renderer.cpp: expected)
git checkout --ours src/engine/render/Renderer.cpp     # your merged file, in one piece
python3 tools/split_renderer.py split                  # rewrites renderer_run/*.inc from your text
python3 tools/split_renderer.py verify
git add src/engine/render/Renderer.cpp src/engine/render/renderer_run
git commit                                             # build and run the tests first

# 3. Anything on main after the split: an ordinary merge.
git merge origin/main
```

The split commit holds only the move (`Renderer.cpp` and `renderer_run/`). The tool, its test and
this document come in the commit before it, so step 1 already brings them, and step 2 takes nothing
from `$SPLIT` but the move, made again from your own text. If `split` stops because a cut line is
gone (your branch edited a section title), put the line back or tell `nice-ritchie` on the board.

Or the other way round: on a split branch, `tools/split_renderer.py join` gives you the one-piece
file to merge or compare, and `split` cuts it again afterwards.

## How it fits docs/architecture/renderer-map.md (main's plan)

That plan's aim is **build time**: the optimizer's cost grows with one function's size, and `run()`
is one function. **This split does not change that.** The `#include`d parts are still one function
in one translation unit, so an edit to any part recompiles the whole of `run()` as before. What it
gives is readability, smaller files to own and merge, and a map that matches the plan's sections
(home screen, input, motor trade, drawing, HUD...). That should make the plan's steps 2 and 3
(gather the variables into a `GameSession`, then pull sections out as real functions) easier to do
and to review, one part at a time. The plan's step 1, moving the file-scope helpers out, is not
done here.

## Not done (next steps, for the maintainer to choose)

- The parts still share `run()`'s ~1,000 locals. Turning the big ones into real functions, or a
  game-session class with members, is the next step. It is a real rewrite, best done one part at a
  time, each when nobody else has open edits in it.
- `PROJECT_STRUCTURE.md` does not mention `renderer_run/` yet.
- The helpers above `run()` (about 750 lines: the world draw cache, thumbnails, the model cache)
  could move to their own `.cpp` files. Not done, to keep this change a pure move.
