# Espera Strando east promenade tower

Built on `codex/espera-tower`, switched by `OUTLAND_ESPERA_TOWER`: ON at the maintainer's word (2026-12-26). The tower follows [Espera Strando](espera-strando.md) and [Verdan style](verdan-style.md). Its jade balcony bands, striped shades, cream walls and gilded sunburst face the sea. The brick Hotelo Strando and nearby cottages stay in place. This adds no named business, rental system or new story canon.

## Find and use it

In Explore, follow the promenade to the east side of Hotelo Strando. The entrance under ESPERA STRANDO faces −Z. The base is centred at (182, −21.85, −2459) with zero yaw. The footprint is 16 m along X by 18 m along Z. The finial reaches 51.6 m above the base, with Y up.

* Level 1 is the open lobby, 0.16 m above the anchor.
* Levels 2–11 have two furnished rooms per floor opening to a shared sea balcony. Follow the numbered stair landings. Each storey rises 3.6 m over two flights.
* Level 12 is the observation deck at local Y 39.76 m. Check the view through the railings and take the stairs back down.
* On foot in solo Explore, stand by LIFTO at local X 4.5, Z 1 on level 1 or 12. Press E or tap USE for an instant express transfer to the other end. Intermediate floors use the stairs. There is no moving cabin. Furnishings are static.

## Files and integration

* `assets/espera-tower/turo.glb` is the walkable mesh, 7,402 triangles with a 512 × 512 embedded atlas. `skyline.glb` is the visual substitute beyond 155 m horizontally when skyline rendering is active, 1,128 triangles with a 256 × 256 atlas. Each file uses one material. Keep the full mesh for collision.
* `tools/espera_tower.py` generates both from source using Pillow and the existing city kit and Levita coach helpers. Original OUTLAND geometry and artwork made with Codex assistance for this project. No separate public licence is granted. Raster lettering uses DejaVu Sans Bold under the terms in `assets/fonts/LICENSE-DejaVu.txt`.
* `include/outland/world/espera-tower/Tower.hpp` checks for the hotel, original pavement and a free lot, installs one runtime asset and defines lift calls and distance selection. Edited maps without the expected site skip installation.
* `CMakeLists.txt` adds the option and `tests/unit/espera-tower/test_tower.cpp` target. `src/engine/render/Renderer.cpp` installs it on startup, switches the visual model, and handles the prompt and transfer. `src/creator/CreatorMapIO.cpp` omits the runtime instance from saved maps. No shared map edit is needed.

## Reproduce and check

Run from the repository root. The Python check is optional for builds using the committed GLBs. To regenerate them, omit `--check`. The reference build used Pillow 13.0.

```sh
python3 tools/espera_tower.py --check
cmake -S . -B build/espera -DCMAKE_BUILD_TYPE=Debug -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_ESPERA_TOWER=ON
cmake --build build/espera -j2 --target outland outland_espera_tower_tests outland_stela_tests outland_skyline_tests outland_coast_tests outland_stairs_tests outland_pavements_tests
ctest --test-dir build/espera --output-on-failure -R '^outland_(espera_tower|pavements|stela|skyline|coast|stairs)_tests$'
./build/espera/outland
```

Linux Debug build and all six targeted tests passed. Also checked staged model bytes and ran the collision route against the installed world. Checks include all 20 rooms and balcony exits, 220 risers each way, both lift endpoints, duplicate and occupied lots, mesh budgets and a creator save round trip. The route uses automated collision probes. It does not test the live input prompt or camera.

Before release, check the camera on the stair turns, touch USE at both lift doors and check the distance transition on a phone. Android performance and the full test suite remain unverified. No outstanding design dependency.
