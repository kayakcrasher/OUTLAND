# The opening scene

Status: **the place for it is ready; the scene itself is Codex's** (the maintainer, 2026-12-24). Until it
lands a new game opens as it does today: black, one line, then the quay.

## When it plays

New game → KIU VI ESTAS? (name and look) → **the scene** → the player comes round on Fora Haveno's quay →
the skipper. Once, for a new slot only. The slot is saved before it starts, so quitting halfway leaves the
player on the quay. See [the campaign](campaign.md).

While it plays the game hides the HUD, keeps the player still, stops the story's clock and gives the scene
the camera. USE, JUMP, Enter, a click or a tap skips it after the first second; Escape pauses. **End on
black** (`ShotScene` does): the quay fades up from there.

## What it has to agree with

The skipper's first words follow straight on, so the scene must not contradict them (`Story::waking_lines()`):

- the player's ship was lost off Verda; the ship has no name yet, and why she was lost is open;
- Fora Haveno's towboat put a line on the wreck and found one person holding on to it;
- the player remembers nothing. They can look like any of 40 men and women: draw `SceneSetting::body`,
  and don't call them "he" or "she";
- the skipper has no name. Ron and Dario are not the player's family and have no part in it.

New lore goes in `docs/intro-scene-lore-proposal.md`, not in the scene.

## How to plug it in

`include/outland/game/campaign/OpeningScene.hpp` is all there is to it.

1. On `codex/intro-scene`, from the latest `main`, add `src/game/intro_scene/` and define
   `std::unique_ptr<OpeningScene> make_intro_scene()` in `outland::game::campaign`.
2. In `CMakeLists.txt`, one block after `outland_render` is made: `option(OUTLAND_INTRO_SCENE "..." OFF)`, and with
   it on, add the sources and the definition `OUTLAND_INTRO_SCENE=1` for `outland_render` (PUBLIC, so the
   tests agree with it).
3. Nothing in `Renderer.cpp` needs to change.

- **Camera moves and captions only:** return a `ShotScene` with a list of `Shot`s (from, to, seconds,
  caption). It eases the moves and draws the bars, the captions and the fades.
- **With people and boats:** derive from `ShotScene` (or `OpeningScene`) and override `draw_world`.
  `ScenePuppets::person` draws any character with any `BodyPose` and a walk; `ScenePuppets::model` draws a
  GLB from `assets/`, such as `assets/fora-haveno/city/towboat.glb`.
- **`hour()`** lights it for a time of day (21 is night: the lighthouse turns and the lamps are lit).
- **Where:** `fora_haveno::at(x, z, y)` in `Town.hpp` gives places in the town. The world is loaded round the
  player on the quay, so keep the camera within about 300 m of it. The open sea is there too.
- The towboat lies at her berth as a map asset, and the skipper stands on the quay already.
- It has to run on a phone: no allocations per frame, low-poly models. There is no video player, so a film
  file would need one: ask first.

## Trying it

Dev build: `OUTLAND_DEV_SCENE=1` plays a stand-in of three plain shots (`trial_scene`) at the start of any
campaign slot, when the build has no scene of its own for it.

Test: `outland_opening_scene_tests`.
