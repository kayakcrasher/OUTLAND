# Rescue | Fora Haveno

Implemented for the published Fora Haveno introduction. On by default since it was brought together with the campaign (2026-12-24); `-DOUTLAND_RESCUE=OFF` opens a new game on the character screen as before. Keep Highlands, Fora Haveno and Towboat enabled. Select an empty Explore slot. Loading an occupied slot, playing other modes or using a build without the town keeps the existing path.

## Sequence

- 0–8.4 seconds. The town's own towboat heads past the mole in a storm. The camera cuts to a listing dinghy as the towboat closes in. The recovery happens during the fade.
- 8.4–14.8 seconds. The aerial camera passes the lighthouse and looks inland across the actual quay and upper town. OUTLAND and FORA HAVENO appear as daylight returns.
- 14.8–18.8 seconds. The survivor blinks and the doubled image settles on the Ŝipestro at his campaign position.
- The first two lines from the existing campaign wait for input. Tap, click, press E, Enter, Space or controller accept to skip to the explanation or advance one line. Escape or controller back returns to slot selection. The name and appearance screen follows the question. After confirmation, ordinary campaign play resumes on the quay with the first line that uses the chosen name. No new save fields.

## Implementation

`include/outland/game/rescue/Sequence.hpp` handles timing and skips. `Scene.hpp` and `src/game/rescue/Scene.cpp` handle the camera, waves, weather, rendering and handoff. `CMakeLists.txt` adds the switch and test. The guarded hooks in `src/engine/render/Renderer.cpp` run during the new-slot flow and resume the conversation after character creation.

The scene uses the live settlement's placements and road segments, a local terrain mesh sampled from TerrainHeight, the original lighthouse beams, `assets/fora-haveno/city/towboat.glb`, `assets/verda/vehicles/runtime/boat_dinghy.glb` and the campaign's `character_03`. All are existing OUTLAND resources under their existing licences. No new media assets. The renderer uses separate weather, water, lighting and cameras. It leaves gameplay time, traffic, physics and saved positions alone. Its offscreen pass is capped at 1280 pixels wide and released before character selection. No recorded voices or new audio.

## Joining it to the game (Claude, 2026-12-24)

- A driver that refuses offscreen buffers left the film black. It now draws straight to the screen there, as the game itself does (`Scene::direct_`).
- WAKE UP goes to a dark LOADING screen. The main menu used to show again until the world had loaded.
- The film skips the campaign's own slow waking, which also hid the town while it loaded. `film_cover` in `Renderer.cpp` keeps the screen black for 3.5 seconds of play, then fades up on the quay with the skipper talking. USE is ignored until the fade.

## Verification

```sh
cmake -S . -B build/rescue -DOUTLAND_RESCUE=ON -DOUTLAND_BUILD_TESTS=ON
cmake --build build/rescue -j2 --target outland outland_rescue_tests outland_arrival_tests outland_campaign_tests outland_towboat_tests outland_fora_haveno_tests
ctest --test-dir build/rescue --output-on-failure -R '^outland_(rescue|arrival|campaign|towboat|fora_haveno)_tests$'
```

`tests/unit/rescue/test_rescue.cpp` checks timing, skip lockout, dialogue progression, missing town fallback and the installed towboat. On device, check the full sequence, skipping, backing out at both stages, rotating or suspending the phone, and reloading an occupied slot. Check frame pacing on first load. The close-up uses the standing mesh. Lip sync and the physical transfer of the survivor are outside this sequence.
