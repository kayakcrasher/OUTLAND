# Engine Specifications

What OUTLAND runs on, its numbers and its limits. Where a number is a setting, the file that sets it is
named, so it can be checked again. How the parts fit together is in
[[Engine Architecture|Engine-Architecture]] and [[Rendering and Game Loop|Rendering-and-Game-Loop]].

> **Source audit:** 2026-12-25, `main` at `4fbec312`, version 0.4.6. Figures were read from the source
> and the published map. Status words follow the [[Documentation Standard|Documentation-Standard]].
> The source code wins when this page is out of date.

## At a glance

| | |
|---|---|
| **What it is** | An offline 3D open-world game: one island, played as a campaign, a battle royale or over a local network |
| **Language** | C++20 |
| **Built on** | raylib 6.0, pinned to one exact version: window, drawing, sound and input. The world, physics, AI, vehicles, saves and networking are OUTLAND's own code. |
| **Other libraries** | None. There is no separate physics, AI or networking library. |
| **Runs on** | Android, Windows, Linux, and web browsers (including iPhone Safari) |
| **Size** | About 112,000 lines of game code in 536 files, and 27,000 lines of tests |
| **Tests** | 207 test programs |
| **World** | An island about 4.4 km across, with 16,706 placed objects |
| **Models** | 1,100 GLB files |
| **Download** | About 185 MB (0.4.6: APK 189 MB, Windows zip 185 MB) |

## Platforms

| Platform | Graphics | Needs | Notes |
|---|---|---|---|
| Android | OpenGL ES 3.0 | Android 8.0 (API 26), 64-bit ARM | Built for API 35, landscape, 16 KB page size supported |
| Windows | OpenGL 3.3 | 64-bit Windows | Cross-compiled on Linux with MinGW-w64; no extra DLLs |
| Linux | OpenGL | raylib 6 installed | Where development and all tests run |
| Web | OpenGL ES 3.0 (WebGL) | A current browser | Emscripten 4.0.20; starts with 128 MB of memory and can grow to 2 GB. No LAN play: web pages cannot open UDP sockets. |

One game core is shared by all four. Platform differences are kept in `src/platform` and `platform/`.

## The frame loop

- All of OUTLAND's own code runs on **one thread**. (raylib mixes the sound on its own.)
- Each frame's time step is the real time since the last frame, capped at **50 ms**, so a hitch slows the
  game instead of throwing things through walls.
- The target is **60 frames a second**. PC players can choose 30 to 240, or no cap (`Settings.hpp`).
- The loop is `Renderer::run()` in `src/engine/render/Renderer.cpp`: one function of about 15,800 lines, in
  a file of 16,611. See [Known limits](#known-limits).

## Drawing

| Feature | How it works | Where |
|---|---|---|
| Light | The sun, sky and ground light each model, worked out per vertex to stay cheap on phones | `WorldShading.cpp` |
| Haze | Starts at 90 m and is thickest at 700 m; nearer and thicker in rain | `WorldShading.cpp` |
| Smooth edges | FXAA, with light sharpening when the picture is scaled up. Multisampling is off by default. | `WorldShading.cpp` |
| Dynamic resolution | The 3D world is drawn at 50% to 100% of the screen's resolution, adjusted to the frame rate. Phones start at 75%. The HUD always stays sharp. | `RenderScale.hpp` |
| Culling | Anything outside the camera's view is skipped | `ViewFrustum.hpp` |
| Merged buildings | Building pieces in each 64 m square are joined into a few meshes, so they draw in one go | `KitBake.hpp` |
| Merged scenery | Houses, trees and roads are recorded once into static meshes | `StaticWorld.cpp` |
| Night | Lamps light the ground within 240 m, and their bulbs can be seen from 900 m | `DayNight.hpp` |
| Weather | Sun, overcast and rain, changing by themselves; roads get wet | `docs/weather.md` |

**How far you can see** (from the ground; further during the battle royale parachute drop):

| What | Distance |
|---|---|
| Land | 3 rings of 128 m chunks around the camera; 6 rings in the drop |
| Roads | 340 m |
| Houses | 320 m, in full detail up to 90 m |
| Most models | 320 m |
| Very large models (40 m across or more, 5 m tall) | 800 m |
| Street trees | 260 m, in three levels of detail |

**Model memory.** Models are loaded when first needed and the least recently used are dropped. The world
keeps up to 64, characters 64, vehicles 128. At most one new world model is loaded per frame, to avoid
hitches.

## The world

- **Land** is calculated from formulas, not stored as a picture (`TerrainHeight`). The shoreline is about
  2,200 m from the centre, further out in the north. The builder's edits are laid on top.
- **Land is built in chunks** of 128 m, at most 2 a frame, with a finer 2 m grid beside the highways.
- **The map** is one text file, `maps/verda_world.map`: 17 settlements, 16,706 objects, 1,876 road pieces,
  1,579 markers and 88 built-in houses.
- **World passes** add to the map when the game loads (Roka's works, Fora Haveno, the fishing yards and
  others). Each lives in its own folder under `src/world/`, and the saved map file is not changed.
- **Time:** one game day lasts 48 real minutes.

## Collision and movement

- People, bullets and sight lines meet the **real triangles** of a model, so doorways, stairs and open
  windows work as they look (`MeshCollision`). A model that can't be read this way falls back to a box.
- Boats and cars use the same world with their own rules: a car brushes aside a fence or a bin, but not a
  wall or a tree (`WorldCollision`).
- Vehicles have grip, slopes, jumps, damage and fuel. There are 20 vehicle types, 3 of them boats, and up
  to 360 vehicles in the world at once.

## People and AI

- **Finding the way:** a grid of 0.5 m cells, built only where someone needs it, covering floors, stairs
  and roofs. Searches are limited to a small budget each frame (`docs/navigation-graph.md`).
- **Residents** have homes, jobs and daily schedules (`docs/life.md`).
- **Battle royale** has 99 bots against you.
- **Bodies:** 86 character models, posed by code for walking, driving, fishing, rowing and so on
  (`SkeletalGait`).

## Sound

- Engine sounds are recorded loops, pitched and blended to follow the revs. Turbo, tyres, road and air
  brakes are generated as you drive (`EngineSynth`).
- Guns, weather, radio stations and surroundings have their own players. Vehicles are heard within 40 m.

## Input

Touch, keyboard and mouse, and game controllers. Touch buttons can be moved and resized, keys can be
rebound, and a Windows touch screen works too (`docs/controls.md`).

## LAN play

- Up to **8 players** on the same Wi-Fi, over UDP. One player's game is the host.
- Players' positions are sent about 20 times a second, bots and moving cars 10 times.
- Protocol version 4; everyone needs a build with the same version (`docs/lan-play.md`).

## Saves

- The campaign has **3 save slots**; battle royale keeps its own profile.
- Saves are plain text files. A slot is a group of files that start with the same name (`explore.loot`,
  `explore.loot.career.fishing` and so on), and erasing the slot removes them all.
- **Where:** `%APPDATA%\OUTLAND` on Windows, `~/.local/share/outland` on Linux, the app's private storage on
  Android, and the browser's storage on the web.
- On Android, uninstalling the app deletes its saves.

## How the code is laid out

| Folder | Lines | What is in it |
|---|---|---|
| `game` | 49,300 | The rules: combat, careers, vehicles, AI, economy, law, campaign, menus |
| `engine` | 19,800 | The frame loop, drawing, sound |
| `world` | 17,200 | Land, roads, collision, navigation, weather, towns |
| `creator` | 13,400 | The map builder (development builds only) |
| `dev` | 5,700 | Development tools, including the kit that builds towns |
| `input` | 2,600 | Touch, keyboard, mouse, controller |
| `characters` | 2,000 | Bodies and animation |
| `net` | 850 | LAN messages and sockets |
| `assets`, `platform` | 780 | Model loading, saves folders, logs, vibration |

Code is split between `src/` and `include/outland/`; the lines count both. The aim is that rules never
depend on drawing, so they can be tested without a window.

## Known limits

- **`Renderer.cpp` is too big.** Almost every feature hooks into it, so sessions collide there, and it is
  slow to compile: about 3 minutes when last measured, at 12,191 lines
  (`docs/architecture/renderer-map.md`). A split into 22 parts exists on a branch and is on hold.
- **One processor core does all the work.** Phones have several; the others are unused by game code.
- **No phone measurements yet.** The frame rate on a phone has not been recorded, so 60 is a target
  and not a result.
- **The world's model memory (64) is listed as too small for Roka**, where models can reload and vanish
  (`docs/road-to-0.5.0.md`).
- **No real-time shadows.** Light and haze do that work.
- **Builds from GitHub are signed with a new key each time** unless a permanent key is set up. Android then
  refuses to update an installed copy, and uninstalling it loses the saves.
- **Downloaded models remain.** They are being replaced.
- **Some older documents are out of date.** `docs/architecture/PROJECT_STRUCTURE.md` describes planned
  folders that are still empty, such as `src/physics`. `config/verda_world.cfg` is not read by the game.

## Source References

- [Renderer.cpp](https://github.com/kayakcrasher/OUTLAND/blob/main/src/engine/render/Renderer.cpp)
- [RenderScale.hpp](https://github.com/kayakcrasher/OUTLAND/blob/main/include/outland/engine/render/RenderScale.hpp)
- [WorldShading.cpp](https://github.com/kayakcrasher/OUTLAND/blob/main/src/engine/render/WorldShading.cpp)
- [LanProtocol.hpp](https://github.com/kayakcrasher/OUTLAND/blob/main/include/outland/net/LanProtocol.hpp)
- [CMakeLists.txt](https://github.com/kayakcrasher/OUTLAND/blob/main/CMakeLists.txt)
- [Optimisation audit](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/optimisation-audit-2026-12.md)
- [Platform builds](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/multiplatform-build.md)
