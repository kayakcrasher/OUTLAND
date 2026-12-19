# Map edits: changing Verda by hand (and by AI)

**Status: working.** Tested end to end in the game and covered by `outland_map_edits_tests`.

Verda's world map, `maps/verda_world.map`, is **generated**. `outland_build_world` builds it from
code (`src/dev/VerdaWorldKit.cpp`), so any hand edit to that file is lost the next time it is
regenerated. Map edits fix that. The builder saves only **what you changed**, as a short text file.
After generating the towns, the generator replays that file every time.

```
the code (VerdaWorldKit)  ->  generated towns  ->  + maps/verda_edits.txt  ->  maps/verda_world.map
```

## The workflow

1. Download **OUTLAND-Dev-windows-x64** from a build run (the GitHub Actions *Android, Windows and
   Safari builds* workflow). It is the Windows game with the map builder on. Unzip it anywhere.
2. Run `OUTLAND.exe` and choose **CREATIVE BUILDER (DEV)**. Fly round and fix things: delete,
   place, slide, turn, shape the land, draw roads. See [creative-builder.md](creative-builder.md).
   The builder saves by itself, and your map comes back the next time you open it.
3. Press **F6**. This writes `verda_edits.txt` next to `OUTLAND.exe`. The file holds every change
   you have made since the world that download shipped with. The status line says how many.
4. Send that file in to be committed. It becomes the project's `maps/verda_edits.txt`, the map is
   regenerated, and the next build has your edits in everybody's Verda.

Pressing F6 again rewrites the file with all your changes so far, so always send the newest one.
After a new Dev download, its world already contains your committed edits. The next file holds
only what you change after that.

Run from a source checkout (`-DOUTLAND_DEV_TOOLS=ON`), F6 works differently. It **appends** the
new edits to the project's `maps/verda_edits.txt` and publishes `maps/verda_world.map` directly.

## The file

Plain text with one edit per line. Lines run top to bottom, so a later line can undo an earlier
one. `#` starts a comment. Positions are world metres, the same numbers the inspector shows (**I**
in the builder).

| Line | Meaning |
|---|---|
| `remove "town" "model" x y z [yaw "id"]` | Remove the thing of that model nearest x, z (within 1 m). The yaw and id are optional; when two things stand in one place, they pick the right one. |
| `add "town" "id" type "model" x y z  sx sy sz  yaw  r g b a  r g b a  collision [purpose]` | Place a thing. The fields are the same as an `ASSET` line in the map. |
| `road "town" x1 y1 z1  x2 y2 z2  width type` | A road. Type 0 dirt, 1 gravel, 2 asphalt, 3 highway, 4 slip road, 5 roundabout. |
| `unroad "town" x1 z1  x2 z2` | Remove the road with those ends (within 2 m). |
| `land x z raise ground` | One 2 m grid point of the land, in grid units (metres ÷ 2). `raise` is metres added. `ground` is 0 natural, 1 grass, 2 meadow, 3 dirt, 4 sand, 5 rock, 6 gravel, 7 snow, 8 mud. `0 0` is as generated. |

A move or a turn is written as a `remove` of the old thing followed by an `add` of the new one.
"town" is the settlement id (`capital_verda`, `village_espera`, ...); the inspector shows it.

The file is meant to be easy for a person or an AI to write. For example, to take away a bin and
put a bench in its place:

```
remove "capital_verda" "assets/verda/urban/Litter/trashcan.glb" -210.5 3.2 118
add "capital_verda" "creator_bench_1" 9 "assets/verda/urban/Benches/bench.glb"  -210.5 3.2 118  1.8 0.9 0.6  90  255 255 255 255  80 80 80 255  1
```

## What counts as an edit

- Things the shipped world has, and things placed in the builder (ids starting `creator_`).
- Roads and the land.
- **Not** the things the game adds as it runs: parked cars at their markers, furniture inside
  buildings, player builds, police outposts.
- **Not yet:** gameplay markers (spawns, loot) and the old procedural buildings. Change those in
  code for now.

## When the code changes

`outland_build_world` reports each edit it applies. When a `remove` finds nothing (because the
generator now puts that thing somewhere else), it is skipped and reported as
`edit no longer matches (skipped)`. Nothing is guessed.

```
maps/verda_edits.txt: 12 added, 9 removed, 2 road changes, 140 land points
```

## Code

- `include/outland/creator/MapEdits.hpp`, `src/creator/MapEdits.cpp`: diff, read, write, apply.
- `src/creator/CreatorSession.cpp`: F6 writes the file (`write_edits`).
- `src/dev/BuildVerdaWorld.cpp`: replays `maps/verda_edits.txt` after generating the towns.
- `tools/build_windows.sh --dev`: the OUTLAND-Dev zip. CMake allows `OUTLAND_DEV_TOOLS` on
  Windows only; Android and the web never get it.
- `tests/integration/creator/test_map_edits.cpp`.
