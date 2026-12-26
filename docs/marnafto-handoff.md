# Marnafto filling stations

The OUTLAND_MARNAFTO option defaults to OFF. Enable it to replace all seven gas stations at their existing locations. No changes to maps, saves, shop inventory, freight diesel lanes or the original station file.

## Model and sources

* `assets/marnafto/stacio.glb` is 24 m wide by 22 m deep and 6.2 m high. Y is up. The ground origin is centred on the plot and the canopy faces the road at −Z. One material, one embedded 512 × 512 PNG, 2,768 triangles.
* `tools/marnafto_station.py` creates the mesh, lettering and atlas. Original OUTLAND work with Codex assistance, no separate public licence. Uses Pillow, the project's Levita coach and city kit helpers and the bundled DejaVu Sans Bold font under `assets/fonts/LICENSE-DejaVu.txt`. The colours, rig and drop emblem, slogan and station layout follow [Marnafto](../wiki/Marnafto.md) and [the motor trade](motor-trade.md).
* The two islands at X ±3.5 have dispensers at Z −7.02 and −0.98. The canopy supports sit within the islands. Approach either side of a dispenser and stop. The pump menu identifies the dispenser, tank contents, unit price and cost. Buy 10 L, 20 L or as much as will fit within your budget. The receipt uses the existing fuel and wallet rules.
* Walk through the rear shop's open street entrance and approach the till on the right. The clerk position remains X 3.6, Z 10 when counters are enabled. Shelves, coffee machine and hoses are scenery. Purchases use the existing menus.

## Integration

CMakeLists.txt gates the feature and test. The ModelCache and MeshCollision hooks resolve the existing station ID to the same new GLB. MotorTrade checks the pump lanes. Renderer displays the options and applies the selected sale. Both use `include/outland/game/marnafto/Pump.hpp`.

Run from the repository root. Use Pillow 13.0 for the byte check.

```sh
python3 tools/marnafto_station.py --check
cmake -S . -B build/gas -DOUTLAND_MARNAFTO=ON -DOUTLAND_COUNTERS=ON -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/gas -j2 --target outland outland_marnafto_tests outland_autos_tests outland_signage_tests outland_counters_tests outland_clothing_and_furniture_tests
ctest --test-dir build/gas --output-on-failure -R '^outland_(marnafto|autos|signage|counters|clothing_and_furniture)_tests$'
```

The Marnafto test loads the real map, checks clearance along four lanes per site, checks pickup and sedan fit on both sides of each dispenser, samples pedestrian paths and tests pricing, capacity and insufficient cash. With counters enabled it checks the service point and staff assignment without a sightline callback. Still check touch input, attendant visibility and frame pacing in the APK.
