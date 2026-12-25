# Weather: sun, overcast and rain

Status: **built and on (`OUTLAND_WEATHER`).** The maintainer asked for it on 2026-12-24 ("Yes dynamic if
possible. With rain and sun and overcast.") and on 2026-12-25 said to switch it on, with the rain "just a tad
bit rarer": it went from one spell in four to one in five.

## What it does
- **It changes by itself**, by the island's clock. A spell lasts about 80 to 280 island minutes (3 to 9 real
  minutes) and a change takes about one real minute. Rain only ever comes from a covered sky.
- **The shares:** of every five spells three are sun, one is overcast and one is rain, in a shuffled order (`hand`
  in `Weather.cpp`). In 40 simulated sessions of ten days the longest wait for rain was 24.8 island hours (50
  real minutes) and the longest rain 7.1 (14 real minutes).
- **Every session differs**, and none has rain in its first three real minutes.
- **Overcast:** a grey sky, no sun, moon or stars, flat and dimmer light.
- **Rain:** darker still, thicker haze, falling streaks, splashes on the ground, darker wet roads that dry over an
  hour and a half of island time, street lamps and headlights on when it is heavy, and the sound of it.
- **It stays dry under a roof**, a bridge or a tree, and the sound is duller there and in vehicles.
- **Explore only.** Battle Royale and the Dev Lab keep their light, so matches are fair to see in.

It is looks and sound only: nothing yet in how cars grip, fish bite or people behave.

## How it works
| File | What |
|---|---|
| `include/outland/world/weather/Weather.hpp`, `src/world/weather/Weather.cpp` | The rules: `at(minutes, seed, began)` gives kind, cover, rain and wet; `under(sky, state)` gives the sky as that weather leaves it. A pure function of the clock, so nothing is saved. |
| `Rainfall.hpp`, `Rainfall.cpp` (same folders) | The streaks and splashes round the camera. It asks what is highest at places 2 m apart, a few each frame, and only while it rains. |
| `engine/audio/RainAudio.hpp`, `RainAudio.cpp` | The loop. |
| `assets/weather/rain.wav` | Original; made by `tools/weather_rain_audio.py`, no recordings. |
| `tests/unit/weather/test_weather.cpp` | `outland_weather_tests` |

To use the weather elsewhere (fishing, driving), read `sky.rain`, `sky.cover` and `sky.wet`, or call
`world::weather::at` with the island's clock.

### Shared files
- `DayNight.hpp/.cpp`: `SkyState` has `cover`, `rain` and `wet` (0 on a clear day); cloud hides the sun and moon.
- `WorldShading.cpp`: cloud takes the sun's light, rain thickens the haze, wet roads are darker. With all three
  at 0 the numbers are what they were.
- `Renderer.cpp`: hooks under `OUTLAND_WEATHER`.

## Trying it
```sh
cmake -S . -B build/dev -DOUTLAND_DEV_TOOLS=ON   # (-DOUTLAND_WEATHER=OFF leaves it out)
```
- `OUTLAND_DEV_WEATHER=rain` (or `sun`, `overcast`): that and nothing else.
- `OUTLAND_DEV_WEATHER=3`: session 3's weather. With `OUTLAND_DEV_CLOCK=0,12` it clouds over at 12:10 and
  rains from 12:25.

## Checked
- The tests above; 500 indoor spots in the island's model buildings: rain reached none.
- Finding the roofs: 0.09 ms a frame on average driving at 40 m/s through Verda City, 0.26 ms at worst (a PC).
- In the running game on a PC with software drawing: sun, overcast, rain by day and by night, driving, on Fora
  Haveno's quay, under a filling station's roof, and a change from overcast to rain with nothing forced.

## Not done, or not known
- Not tried on a phone: neither the frame rate nor the look.
- Nobody has listened to the sound yet.
- Two players on a LAN may see different weather if their clocks differ.
- No thunder, wind, puddles or umbrellas.
