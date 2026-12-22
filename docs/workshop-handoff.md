# Workshop

Implemented on codex/workshop from d61b84c. Opt in with OUTLAND_WORKSHOP.
Both bays offer the same jobs at all five existing garage placements. The lifts are static.

## Files and behaviour

- tools/workshop_garage.py generates assets/workshop/mechanic_shop.glb from our Verda city kit, original procedural props and the bundled DejaVu Sans Bold font using Pillow.
- include/outland/game/workshop/Shop.hpp contains the service prices, four packs and six-part factory reset. Quotes charge only for changed parts. Removed parts earn no credit. Other customisation stays fitted.
- CMakeLists.txt enables the catalogue consistently and registers tests/unit/workshop/test_shop.cpp.
- src/engine/render/Renderer.cpp routes the menu, purchases and garage model. src/world/physics/MeshCollision.cpp selects matching collision geometry.
- include/outland/game/autos/Autos.hpp adds three engine options. src/game/vehicles/EngineSynth.cpp supplies engine audio profiles. src/game/autos/Autos.cpp reserves the new IDs for full records. Back up saves before trying this. Older builds can reject cars fitted with engines 9–11.

## Verification

    cmake -S . -B build/workshop -DOUTLAND_WORKSHOP=ON -DOUTLAND_BUILD_TESTS=ON
    cmake --build build/workshop -j2
    ctest --test-dir build/workshop -R '^outland_(workshop|autos)_tests$' --output-on-failure
    ./build/workshop/outland

Baseline autos passed. Compiled renderer, vehicle save, autos and engine audio objects. Ran targeted CTest with the autos executable and a standalone link of workshop tests against the relevant sources on executable storage.

    100% tests passed, 0 tests failed out of 2

Rendered isolated garage and menu views. Disk space limited verification to focused builds. Full game, Android and live driving remain untested. Drive a sedan and semi into both bays, try cancelling and insufficient funds, fit a pack, save and reload, then check steering and sound. Check touch selection and sign visibility. Open question for playtesting is whether diesel pack prices feel fair.
