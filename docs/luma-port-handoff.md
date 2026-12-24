# Porto Luma · Working cargo quay

Built on `codex/luma-port`, behind `OUTLAND_LUMA_PORT`, ON by default. The game still uses the original map IDs, the cargo road, Monday timetable, arrival story, marina, fishing quay and freight contracts. No save changes.

## See the terminal

- Start Explore at Porto Luma, or drive east down the cargo ramp. The quay stands at Y −28 m. The road centre is X 2214. Keep clear of the amber and black rail markings. The blue strip leads south to arrivals.
- Watch the north gantry at Z −492. A spreader locks onto a 20-foot box on the sorting rack, lifts, traverses and lowers it onto the first port-side stack of Stella Maris. It releases, then retrieves the box. The opening holds the ship alongside until you speak to Uncle Ron. On departure the gantry returns to the central rack and works the truck-side shelf while the ship is away.
- For the south gantry at Z −470, take a Verda Transporto import or export job from the depot in Verda City. Bring a hitched box rig to the existing freight marker at (2214, −481) in X/Z and stop. The hoist follows the six-second dispatch timer. Drive away early and the transfer reverses. Export runs work the opposite way. Imported supermarket loads and scheduled hauliers also use this crane. Cattle still use their own chute.

## After dark

`src/game/luma-port/Glow.cpp`: the cranes' names, badges, load plates and cabs glow and red lamps burn on
the masts (`shine()`, drawn by `game::skyline::TowerGlow`). Each crane has two floodlights under its side
frames (`floodlights()`), drawn with the street lamps. `tests/unit/luma-port/test_glow.cpp` checks them,
and that the lamps hang clear of the hoist.

`tests/integration/world/test_road_audit.cpp` set its car down at an absolute 1.5 m. At this quay (Y −28)
that was up on the gantry's beam, 30 m over the lane. It now uses the lower of that and the road's level.

## Integration and assets

- `CMakeLists.txt` adds the option, terminal source and test. `src/engine/render/Renderer.cpp` substitutes the gantry and apron, tracks both cranes with the existing harbour pieces and draws the hoist parts within 420 m. `src/world/physics/MeshCollision.cpp` uses the new static frame for collision, preserving the rail spacing and through route.
- `include/outland/game/luma-port/Terminal.hpp` and `src/game/luma-port/Terminal.cpp` handle motion, game time, freight state and placement. Fixed gantries use the map's 58 × 15 m footprint and 42 m height. Each trolley travels along X. Four cables share a single scaled mesh. The minimum container bottom is 6 m above the quay.
- `assets/luma-port/` contains six self-contained Y-up GLBs in metres. The gantry has 1,672 triangles, the quay 716, the trolley 72, the four cables 48, the spreader 60 and the box 64. Each has one primitive and an embedded PNG. The gantry has its long outreach toward +X. The quay has fenders along +X. Use the map asset centres and the transforms from `parts()`.
- `tools/luma-port_build.py` builds original geometry and textures for OUTLAND under the project's terms, using the project's city kit helpers and Verdan flag. Lettering uses DejaVu Sans Bold under `assets/fonts/LICENSE-DejaVu.txt`. No third-party models are required.

## Verification

```sh
cmake -S . -B build/luma-port -DOUTLAND_LUMA_PORT=ON -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/luma-port -j2 --target outland outland_luma_port_tests outland_harbour_tests outland_trucking_tests outland_model_cache_tests
ctest --test-dir build/luma-port -R '^outland_(luma_port|harbour|trucking|model_cache)_tests$' --output-on-failure
python3 tools/luma-port_build.py --check
```

Linux game build completed. Three baseline suites passed with the feature off. All four selected suites passed with it on. `tests/unit/luma-port/test_terminal.cpp` checks gear clearance, landing against the ship mesh, departure mid-operation, paused time, reset, import, interrupted pickup, export and grocery routing. The six regenerated files matched the runtime staging copy.

## Limits

Cranes run automatically. Moving parts are visual and stay above traffic. The road-side handoff uses a fixed elevated shelf beside the marked lane. Box trailers keep their existing visuals and the freight system controls payment and inventory. The circulating boxes do not deplete ship or yard stock. The preview uses the model cache and world shader in an isolated scene with a simulated freight order. Android performance and a full in-game drive still need device testing.
