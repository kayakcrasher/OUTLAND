# Roka: the industrial city, built

Roka is described everywhere as Verda's industrial city, but on the map its works were two gutted halls and a hangar on grass, and the first thing the highway met was two empty car parks. `OUTLAND_ROKA` (off by default) adds the industry when the shipped map loads. The map file is not changed.

## Status

**Implemented**

- **The ironworks**, north of the works road, inside the old chain-link fence: a melting shop with three open hearths, a teeming crane and a control gallery you can climb to; a 32 m blast furnace whose stair tower goes up to a platform at 25 m; two 42 m chimneys; an ore train.
- **The machine works**, south of the road: saw-tooth roof, lathes on a line shaft, a foreman's office, a chimney and a stock crane. Cars drive in at the front doors of both halls.
- **The works gate** over the road, with the city's saying: `ROKA FARAS ĜIN` facing the city, `SOVAĜEJO TENAS ĜIN VIVA` facing the works.
- **The goods yards** in the two east car parks: a warehouse on a loading dock, the ROKA water tower, a second stock crane.
- **The workers' square**: a monument (a steelworker and a woman raising the green star), and the sign reads `PLACO DE LA LABORISTOJ`, the name `docs/cities.md` already gives it. Without the option it still reads PLACO DE LA RESPUBLIKO.
- **The flats' yards**: washing lines, carpet frames, benches and planters.
- **Life**: three new works (`ŜTALEJO`, `MAŜINFABRIKO`, `MAGAZENO`), each with its own sign and six workers on the current map. Nine loot spots.
- **Air** (`game::roka`): chimney smoke that leans the way the flags fly; furnace light through the windows at night; red lamps on the chimneys; and a plain outline of the works from 320 m, where models stop being drawn, out to 950 m.
- **The lens**: inside Roka the near plane is the capital's (30 cm, 15 cm in first person) instead of 5 cm. Roka is 1.9 km from the origin, and lettering 20 m away was breaking up against its board.

- **Light on the big buildings after dark** (`game::roka::NightLights`). Once the night has darkened the scene, each big building near the eye is drawn a second time, additively, with a shader that works out up to 8 lamps per pixel: distance, the way the wall faces, the beam of a flood, and the wall's own texture.
  - The street lamps already on the map wash the fronts they stand by.
  - The works have wall lamps, yard floods and floodlit chimneys. The hearths light the melting shop, faintly by day too.
  - Shops and offices are lit inside and show through their openings: shops until 22:00, the floors above by who is up.
  - The flats' windows are lit one by one, about 7 in 10 at 21:00 and 1 in 14 at 03:00.
  - Lamps for a wall the eye cannot see are not counted, so one only comes or goes out of sight.
  - Walls out to 170 m (80 m on FAST graphics), windows out to 320 m. If the shader does not compile, nothing is drawn and the game goes on as before.

**Fixed for the whole game, not behind the option**

- `WorldShading.cpp`, `texture_quality`: textures that came back to the model cache lost their mipmaps, so brick swam with moire after you had been around for a while. It kept a list of GL texture ids already done, and GL reuses ids. It now asks the texture itself.

**Known limitations**

- The night light casts no shadows: a lamp can light the inside of a wall behind an open door, but light from inside a building is kept to that building. Vehicles, people, trees and the old procedural halls are not lit by it. There are no sun shadows by day.

- Adding workplaces changes who works where and, because names come from the same random sequence, the names of residents across the island. The number of residents and the Krimulo's hideout stay the same.
- It installs only on the shipped coastal Roka. If a builder's own piece stands where one of these would go, nothing is added at all.
- A map saved from the in-game builder keeps the pieces, and is then not installed twice.
- Frame rate has not been measured on a phone or a real GPU. Everything in view at once is about 27,000 triangles in 22 models, plus about 900 for smoke and glow. After dark the big buildings within 170 m are drawn twice, with a loop over 8 lamps in the fragment shader: this is the part to measure first on a phone.
- Not played through by hand: LAN, Battle Royale in Roka, and the builder on a map with the pieces in.

## Files added

- `tools/roka_models.py`: writes `assets/roka/*.glb` from the city kit's own materials (standard library only, nothing downloaded). `--check` confirms the files match.
- `assets/roka/`: 13 models.
- `include/outland/world/roka/Works.hpp`, `src/world/roka/Works.cpp`: what stands where, the works, the loot, the installer.
- `include/outland/game/roka/Air.hpp`, `src/game/roka/Air.cpp`: smoke, glow, outline, lens.
- `include/outland/game/roka/Night.hpp`, `src/game/roka/Night.cpp`: the lamps, which of them matter, the light pass.
- `tests/unit/roka/test_works.cpp`.

## Shared files changed

All behind the option except `src/engine/render/WorldShading.cpp`, the mipmap fix above, which the maintainer asked for.

- `CMakeLists.txt`: one block for the option, sources and test.
- `src/engine/render/Renderer.cpp`: the installer after the other map fixes; a flag for whether the works are there; one call each for smoke, glow, lamp housings and the night light; the near plane.
- `src/game/culture/Signage.cpp`: the three works' names, the square's name, the gate's two boards.

## Build, run, test

```sh
cmake -S . -B build/roka -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug -DOUTLAND_ROKA=ON
cmake --build build/roka -j4
ctest --test-dir build/roka --output-on-failure
python3 tools/roka_models.py --check
OUTLAND_DEV_SPAWN="-1862,450,270" build/roka/outland
```

`outland_roka_tests` checks, on the shipped map: installing once and refusing an edited map; every model against its table size and the level ground; routes unchanged; a lorry down the works road, under the gate and round the freight loop; cars into both halls; walking the furnace stairs, the gallery, the office, the dock and the warehouse; staff, doors and signs; the Krimulo's hideout; loot on floors; the night lights (every works and shop lit, none of it through walls, only fires by day); and the smoke and lens.

Results on this code merged with `main` at b2505fa (Linux, Debug, 2026-12-22): 166 of 166 tests pass with the option on, 165 of 165 with it off.

## Open questions for the maintainer

- Turn `OUTLAND_ROKA` on by default?
- Is `PLACO DE LA LABORISTOJ` right for the sign? `docs/cities.md` and the current sign disagree.
- The three works have plain trade names. Should they have proper ones?
