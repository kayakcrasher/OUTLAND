# The film a LAN game opens on

Status: **implemented**, behind `OUTLAND_LAN_SCENE` (**ON** since 2026-12-26, at the maintainer's word; needs `OUTLAND_LAN_ONLINE`).

When a LAN game starts, a drone flies over the live island before the player gets control: Verda City, the
Sovaĝa mountains (round the north side of Sovaĝa Monto, then up over its top with the highlands behind),
Marŝtono and its high bridge, and the open sea, where **OUTLAND LAN** rises out of the water. 38 seconds.
A tap, click, key or button skips it. It is the game's own camera, not a video: it costs no download.

## How it works

- `include/outland/game/lan/Opening.hpp`, `src/game/lan/Opening.cpp` (and `OpeningSong` beside them): the shots (`shots()`: where the drone
  starts and ends, and looks), the cuts, skipping, the lettering. No window needed but for `draw()`.
- Each cut is made in the black, and stays black until the land and the models in view are there (6 s at most,
  `Opening::patience`). A slow phone shows a longer black, never a half-built town.
- It plays in the light of 17:33 with a clear sky, whatever the island's clock says. The clock itself, the
  weather and the other players carry on.
- While it plays the player can't move or be hurt, and nothing else is written on the screen.
- The song is *Blua Floro* from Verda Popolko (the maintainer's choice, 2026-12-26):
  `OpeningSong.hpp`. It is joined 41 s in, so that its bridge, the biggest part, begins as the lettering rises.
  On a phone that holds the cuts longer it is put right in the black before the last shot. It follows the
  volume and radio volume settings, and dies away over the first 2.5 s of the game, or when the film is skipped.
- It plays once per LAN start, for the host and for those who join. Not after a death.

## Shared files changed

- `src/engine/render/Renderer.cpp`: hooks under `OUTLAND_LAN_SCENE` (start, input, camera, light, streaming, picture).
- `src/world/terrain/TerrainWorld`: `settled()`: is all the land round here built?
- `src/assets/ModelCache`: `set_capacity()`. The city from the air is about 140 models and the cache holds 64;
  during the film it holds 192, then 64 again.
- `src/game/culture/SignRenderer`: `from_the_air` draws flag staffs thick enough to see (off outside the film).

## Try it (dev builds)

- `OUTLAND_DEV_LAN=host:explore OUTLAND_DEV_LAN_PLAYERS=1`: straight into a LAN game.
- `OUTLAND_DEV_LAN_FILM=12.5`: a still of that second. `OUTLAND_DEV_LAN_FILM=rate:24` with
  `OUTLAND_DEV_LAN_FILM_TO=/some/folder`: every frame as a picture. `OUTLAND_DEV_LAN_SHOT=2`: from that shot on.
- Test: `outland_lan_scene_tests`.

## Known limitations

- Not run on a phone yet.
- Tapping to skip was tried with a mouse and a keyboard, not on a touch screen.
