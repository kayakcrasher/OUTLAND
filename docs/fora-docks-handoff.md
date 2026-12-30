# Fora Haveno • Boatejo

Implemented on `codex/fora-docks`. Enable `OUTLAND_FORA_DOCKS` with the town
and highlands enabled. It defaults to OFF for review. No map bake, save
migration or replacement of the original files is required.

## Playing in Explore

From the fish market, walk east along the seawall to the green BOATEJO
gate. Descend the gangway. Use E or USE at the HAVENESTRO window on the
right. Store a boat lying in a slip here, launch one from storage, or sell
the eligible catch in a berthed boat's hold. Boat purchases remain at Suda
Haveno. The standard paid fill triggers when stopped in a slip with a motor
boat low enough on fuel and enough money.

Slip 1 gets a public rowing boat if free when the session starts. Slip 2 is
kept free of random traffic. Saved boats take priority. The other civilian
boats are private. Board from the central walkway at the bow, reverse until
clear of the outer piles, then turn. Come back bow first. Fish from the
open end beyond the last slips. The original public rowboat, rescue boat,
repair shed and water stair remain at the west landing.

## Implementation

* `assets/fora-haveno/fora-docks/harbour_apron.glb` replaces the 196 by 24 m
  quay at the town's street datum. The sea face points down local Z. The
  deck sits 3.12 m above water and the west landing sits 0.40 m above it.
* `assets/fora-haveno/fora-docks/boatejo.glb` starts at the waterline 74 m
  east of the quay origin. Local +Z runs seaward, 180 degrees from the town
  frame. A 12 m gangway drops 2.62 m to the head. The counter faces local
  -X. Three pairs of 12 m fingers at 7.2 m pitch take hulls up to 13 m.
  The fishing deck ends 43.5 m out.
* `tools/fora_docks_models.py` builds both original OUTLAND assets with
  Codex assistance. Each uses metres, Y up, one primitive and one embedded
  512 px PNG. Geometry and textures are generated here using Pillow and
  project helpers from generate_city_kit, levita_coach and fora_haveno_models.
  No imported art or separate public licence. Lettering uses the bundled
  DejaVu Sans Bold under assets/fonts/LICENSE-DejaVu.txt.
* `include/outland/world/fora-docks/Port.hpp` defines the marina, local
  fishing water and storage ID `marina_fora`. Only the runtime list gains
  a fourth site. The three baked sites keep their IDs and order.
* Shared changes in `CMakeLists.txt` select two source hooks and the test.
  `src/world/fora_haveno/ForaHaveno.cpp` installs the new pair in place
  of the old apron and jetty. `src/engine/render/Renderer.cpp` connects the
  service list to the keeper, desk, boat recovery, spawning, refuelling and
  navigation. It also selects harbour fish in the basin.
* `tests/unit/fora-docks/test_port.cpp` walks the gangway, counter,
  spine, fingers and fishing deck with the movement solver. It boards,
  reverses, returns and lands all three hull types in every slip. It also
  checks the occupied marina against double booking.

## Build and checks

Run from the repository root with the project's raylib 6 setup.

```sh
python3 tools/fora_docks_models.py --check
cmake -S . -B build/codex -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_FORA_DOCKS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/codex -j2
ctest --test-dir build/codex --output-on-failure -R '^outland_(fora_docks|fora_haveno|fora_cottage|towboat|rescue|waterfront|fishing|boat|arrival|harbour|marina)_tests$'
./build/codex/outland
```

## Limits and playtest

The hand derricks, pump casing and ladders are scenery. The boat services
use the existing marina interactions. There is no scripted crane operation
or new towing destination. Leave the rescue route at the west end.
On Android, check the touch prompts, store and relaunch across a save,
sell a catch and replay the rescue intro. The automated route checks do
not operate the full UI or measure frame time on a phone.
