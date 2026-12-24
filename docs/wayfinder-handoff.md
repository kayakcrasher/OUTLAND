# Explore HUD playtest

This is the first HUD pass on main 80e3622. Enable OUTLAND_WAYFINDER at configure time. The option defaults to OFF and does not change saves or touch layout settings.

## In play

In solo Explore mode, health, boost and time share the top row with navigation. Set a waypoint on the map to give it priority. Without a waypoint the nearest leading objective wins. With neither, the heading and up to seven nearby landmarks ahead occupy the strip. Below 620 pixels wide the original compass is retained.

Driving a land vehicle brings up a north-up street map, speed, gear, boost and fuel. The map reads settlement roads directly, expands from 300 to 620 metres across at speed, and pins an offscreen target at the edge. The arrow on the road map follows the vehicle. The top arrow follows the camera. Distances are straight-line distances. Tap the panel to switch camera. Boats, LAN and other modes retain the previous dial. Touch button colours, text fitting and removal of the permanent driving swipe reminder apply across modes.

## Build and check

Run from the OUTLAND root with desktop prerequisites installed.

```sh
cmake -S . -B build/hud -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_WAYFINDER=ON
cmake --build build/hud --target outland_wayfinder_tests outland_instrument_tests outland_play_ui_tests outland_loot_ui_tests outland_loot_tests outland_waterfront_tests outland_shopping_tests
ctest --test-dir build/hud -R '^outland_(instrument|wayfinder|play_ui|shopping|loot|loot_ui|waterfront)_tests$' --output-on-failure
cmake --build build/hud --target outland
./build/hud/outland
```

CMakeLists.txt registers the optional files and test. Renderer.cpp selects the Explore instruments and routes camera taps. TouchHUD.cpp draws the restyled circular buttons. include/outland/game/wayfinder/Hud.hpp and src/game/wayfinder/Hud.cpp implement the instruments. tests/unit/wayfinder/test_hud.cpp covers projection, clipping, target priority and dashboard bounds. No new imported assets.

The previews are isolated raylib scenes with the default touch controls, a sample street, the existing hatchback body, actual road records and simulated driving values. They omit other game overlays. Test custom layouts, corner prompts, phone frame time in dense settlements, sunlight readability and switching between the full map and the dashboard on a device. A player can move custom touch controls into the dashboard area. The road pass currently scans settlement road segments and rejects distant ones before drawing. There is no turn-by-turn routing or terrain layer.

## Proposed next passes

These are design suggestions. No gameplay changes for items 24 through 30 are included.

| Priority | Feature | First playtest |
| --- | --- | --- |
| 24 | Animation | Walk, run and stop on stairs with foot placement matched to each tread. Check camera clearance in both views. |
| 25 | Buildings | Rebuild one repeatable stairwell with a clear landing and matching collision. Test every floor in both directions before propagating it. |
| 26 | Economy | Let a completed freight delivery replenish one shop and compare its prices and stock before and after a reload. |
| 27 | Companions | Ask a resident to follow, wait, take an empty passenger seat and exit safely. |
| 28 | First person | Match the hands to one steering wheel, then one fishing rod and one reload animation. |
| 29 | Regional identity | Give Suda Haveno a coherent approach road, working quay signage and distinct storefronts, starting with BUG-003. |
| 30 | Radio | Interrupt one station with a bulletin triggered by a real street event. Resume the song and suppress duplicate reports. |

## Results

Linux with raylib 6 passed six baseline tests, seven with Wayfinder enabled and six after disabling it again. No APK or physical device playtest was performed for this branch.
