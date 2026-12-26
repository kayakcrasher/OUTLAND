# The start-up screen and the main menu (`OUTLAND_TITLE`)

Status: implemented, **off** until the maintainer says otherwise (2026-12-26). `-DOUTLAND_TITLE=ON` builds it in.
With it off the game starts and its menu looks as before.

## What the player sees

1. **GNOMEdata.** White, a black gnome, "A product of" above him, GNOMEdata larger below. It goes up as soon as
   there is a window, stays while the island loads (at least 2.4 s after it has faded in) and goes down through black.
2. **The menu, over the island.** A drone drifts over Verda City at dusk, Marŝtono and its bridge, and Sovaĝa Monto,
   round and round, with a fade to dark between them. The buttons stand on the left (in the middle on a tall screen).
   The save slots, settings, the Battle Royale card and the locker have the same look.

## How it works

| File | |
|---|---|
| `src/game/title/Splash.cpp` | the start-up screen: timing (tested without a window) and drawing |
| `src/game/title/Flight.cpp` | the camera's places, hours and cuts (`shots()`), tested without a window |
| `src/game/HomeScreen.cpp` | the menu's layout and look, under the option |
| `src/world/terrain/OpenSea.cpp` | the sea out to the horizon, shared with the LAN film |
| `assets/title/gnome.png` | drawn by `tools/title_gnome.py`: original, made of the curves in that file |
| `src/engine/render/Renderer.cpp` | `draw_title_world` (the world pass for the menu), the splash's hooks, the card and the locker |

- Nothing is simulated behind the menu: no traffic, no people. Only land, trees, buildings, lamps, sky and sea.
- A place is shown once its land and models are loaded; until then the menu stands on dark ground (8 s at most).
- It is drawn at 80 % of the screen's resolution, at 50 % and every other frame on FAST graphics. A driver without
  off-screen buffers draws it straight to the screen, as the game itself does.
- The menu's picture is freed when a game starts.

## Looking at it

Dev builds: `OUTLAND_DEV_SPLASH=0` no start-up screen; `OUTLAND_DEV_TITLE=1,8.5` a still of place 1 at 8.5 s;
`OUTLAND_DEV_TITLE_RATE=24` so many frames to the second, with `OUTLAND_DEV_TITLE_FROM=2` from place 2 and
`OUTLAND_DEV_TITLE_TO=/folder` every frame as a picture.

Tests: `ctest -R title` (timing, the flight's height and speed, cuts in the dark, no button over another at seven screen sizes).

## Known limitations

- Not tried on a real phone: how smooth the flight is there, and how long the start-up screen stays.
- Before the game itself runs, Android and the web page show their own launch colours (dark green); those files are
  under `platform/`, which needs the maintainer's yes.
