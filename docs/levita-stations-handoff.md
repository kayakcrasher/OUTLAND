# La Levita station kit

Implemented behind `OUTLAND_LEVITA_STATIONS`, ON at the maintainer's word (2026-12-26). `-DOUTLAND_LEVITA_STATIONS=OFF` brings the old station back. Enabling it replaces the shared station at all nine stops. The coaches have their own option. Existing saves keep the original asset IDs. The line, fare, timetable, boarding controls and station names are unchanged.

## Asset

`assets/levita-stations/stacio.glb` is a single mesh with one material and one embedded 512 × 512 PNG. Metres, Y up. The origin is on the street under the middle of the rails. X spans −8.3 to 8.3 m, Z spans −20 to 20 m and the roof reaches 11.1 m. The street entrances face +Z. The +X platform serves track zero (Perono 1) and the −X platform serves track one (Perono 2).

- The green star and wings link the forecourt to the rolling stock. Fluted cream pillars, checker tiles, enamel trim and fan panels follow the [Verdan style guide](verdan-style.md).
- Each forecourt is 2.76 m wide and 8 m long, including a 1.5 m sloped approach to its 20 cm plinth. The entrance stands beyond the wide track supports. The street diagram shows the nine stops in that platform's travel order and the 3 kr fare. This is fixed artwork. If the loop or fare changes, update the generator.
- The two flights per side have 21 risers each and a shared intermediate landing at 4.05 m. Both platform surfaces stay at 7.9 m. The ramp only covers the street approach. Access to the trains is by stairs.
- The 40 × 3 m platforms have a textured warning strip, four boarding chevrons at the door positions, end guards, bench seats and sheltered waiting space. The back rail opens at the upper landing. The centre and trackside lanes stay clear. The game adds the stop names on the back rails.
- The platform numbers are on the roof's edge, facing the tracks. They first hung across the platform at 2.3 m, where they stood between a waiting player and the camera (as in BUG-017). Keep that space clear.
- Geometry falls from 1,728 to 1,676 triangles per stop and six material primitives become one. The file grows from 144,180 to 188,284 bytes. The new atlas costs more texture memory than the old six 64 × 64 textures. No device frame rate or memory measurements.

## Integration

`CMakeLists.txt` sets the flag on two source files and registers the new test. `src/assets/ModelCache.cpp` redirects the old station path for rendering. `src/world/physics/MeshCollision.cpp` uses the same redirect for collision. The original path remains in the map so the elevated-rail rules, traffic under the tracks and dynamic name boards continue to work. No map edits or extra scene entities.

The old and new models remain in staged assets. Use the build flag to select which is drawn. Turning the feature off requires rebuilding. A running APK cannot be updated by copying a GLB into Downloads.

## Build and check

From the repository root with the usual OUTLAND desktop dependencies installed:

```sh
cmake -S . -B build/levita-stations -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_LEVITA_STATIONS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/levita-stations -j2 --target outland outland_levita_stations_tests outland_levita_coach_tests outland_levita_tests outland_north_quarter_tests outland_sidewalks_tests outland_pavements_tests outland_grade_tests outland_road_audit_tests
ctest --test-dir build/levita-stations --output-on-failure -R '^outland_(grade|sidewalks|pavements|north_quarter|levita|levita_stations|levita_coach|installed_road_audit)_tests$'
python3 tools/levita_stations.py --check
```

`tests/unit/levita-stations/test_stations.cpp` checks the mesh alias, height, guards, stair treads and a complete walk up and back on each side at every stop. It approaches all 72 door locations and checks the boarding query. The endpoint is the local pavement height, including the 15 cm raised alleys in Norda Kvartalo.

The Linux debug build passed with the option enabled. All seven targeted tests passed for the station, coach, ride, north quarter, street grade, sidewalks and pavements. The separate installed road audit passed with 2,926 segments, zero gaps, zero isolated road networks and zero obstacles. The same walking test also passed in a separate run using the installed world helper, including the runtime pavement changes. Rebuilding the asset reproduced the committed file and the staged runtime copy matched. Before the upgrade the baseline build and the three existing train and north quarter tests passed.

For a visual check, visit Centro and Orienta Verda. Approach from the +Z end in station coordinates, look at both numbered entrances, climb to the upper landing and turn inward to board. Check the exit from the train and the camera while descending with a phone controller. Desktop preview stills use the map, game shader, model cache and train routine in an isolated view. They omit dynamic name boards, crowds, HUD and other gameplay systems. No Android playtest or complete project test suite was run.

## Source and rights

Original station geometry and artwork for OUTLAND, made with Codex assistance in `tools/levita_stations.py`. Run without `--check` to regenerate. Uses the project's city kit GLB writer, Levita coach face and lettering helpers, and Pillow (tested with 13.0.0). Lettering uses DejaVu Sans Bold under the [included licence](../assets/fonts/LICENSE-DejaVu.txt). The operator and route follow [La Levita](../wiki/La-Levita.md). No imported station assets. For use in OUTLAND, with no separate public licence granted here.
