# Homestead | Verdan trailer homes

Implemented on codex/trailer-homes from ece2d82. The first commit provides the six
models and generator alone. The second adds opt-in integration. No map rebake.

## Models

Original OUTLAND geometry, procedural siding, upholstery, timber and metalwork by
Codex for this project. tools/homestead_build.py uses our city kit's Builder and
Canvas. No imported mesh or image data is included in the new GLBs. Each has a
single embedded 256 × 256 PNG. Regenerate with `python3 tools/homestead_build.py`.

| assets/homestead/ | Metres X × Y × Z | Design |
| --- | --- | --- |
| trailer_01.glb | 6.21 × 5.70 × 15.11 | Ivory and green, covered landing |
| trailer_02.glb | 6.35 × 5.85 × 15.11 | White and blue, red roof, bench |
| trailer_03.glb | 6.36 × 5.64 × 15.12 | Timber, long railed deck |
| trailer_04.glb | 6.46 × 5.65 × 15.25 | Sea green, covered veranda |
| trailer_05.glb | 5.51 × 5.72 × 15.11 | Cedar, straight steps |
| trailer_06.glb | 5.67 × 5.17 × 15.03 | Ochre, covered straight steps |

Ground-centred, +Y up. Heights include the aerial. Door on −X at Z = 0.56,
clear width 1.36 m. This follows the traversal test, despite the old Creator
catalogue comment. Approach 01–04 from +Z along X = −1.5. Approach 05–06
from −X. The floor and porch are at 0.85 m, with five 170 mm rises. The
HOME point at (0.25, 0.85, 0.56) and loot near (0.25, 0.90, −2.2) stay clear.
Windows and entrances are open geometry. Furniture is static.

## Integration

- CMakeLists.txt registers OUTLAND_HOMESTEAD (ON since 2026-12-22, at the maintainer's word) and the movement test.
- include/outland/world/homestead/Homes.hpp resolves only the six original paths.
  src/engine/render/Renderer.cpp and src/world/physics/MeshCollision.cpp share the
  substitution for saved lots and Creator. The original assets remain packaged.
- include/outland/world/homestead/Board.hpp moves the Borda vojo board that
  bisects one kitchen. The renderer calls it after loading the map. It checks
  the shipped pair, shoulder clearance and terrain before moving the sign to
  (−1837.96, ground, −606.333). No edit to the map file.

## Verification

    cmake -S . -B build/homes -G Ninja -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_HOMESTEAD=ON
    cmake --build build/homes -j2
    ctest --test-dir build/homes -R '^outland_(homestead_tests|environment_tests|model_cache_tests|trailer_texture_validation)$' --output-on-failure
    python3 tools/convert_glb_jpeg_to_png.py --check assets/homestead/*.glb
    ./build/homes/outland

On 85b98d5 the original centred entry probe reached 60/60. With centre
and ±20 cm approaches the original geometry allowed 90 entries and 71
round trips out of 180. The replacement passed all 180. The expanded
tests/unit/homestead/test_homes.cpp on the updated base also visited all
60 interiors, checked bounds and tested that the sign fix runs only once.

Baseline environment and cache tests passed. Compiled renderer and collision
objects. Limited workspace storage required linking the CMake test object
to the relevant world, map and collision objects and running CTest binaries
from executable storage. The legacy texture test covers the original pack.
Checked new PNGs separately and verified runtime staging and desktop renders.

    100% tests passed, 0 tests failed out of 4
    Total Test time (real) = 10.52 sec

Full game, full suite and Android playtesting remain open. Check camera
clearance, mobile performance and the sign by the upper village in gameplay.
