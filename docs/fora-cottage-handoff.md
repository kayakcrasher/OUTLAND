# The skipper’s cottage

Implemented as an opt-in replacement for just the cream house lent to the player in [Fora Haveno](fora-haveno.md). It preserves the [campaign](campaign.md) marker, the pickup and the numbered farmhouse IDs. No save, map or furnishing migration. Front −Z, street side, pickup +X, origin at ground level, Y up. The shell is 9 × 8 m and the floor is 0.405 m up. The two steps at each entrance lead to a single room. Door leaves are fixed open. The roof space is decorative.

* `assets/fora-haveno/city/fora-cottage/farmhouse_cream.glb` is the new mesh. It uses 3,714 triangles and one embedded 512 × 512 texture. The original had 604 triangles and eight materials. This trades extra geometry on one house for more detail and fewer material changes.
* `tools/fora_cottage_model.py` builds original geometry and textures for OUTLAND with Codex assistance, Pillow and the existing city kit and Levita helpers. No external art or separate public licence.
* `CMakeLists.txt` adds OUTLAND_FORA_COTTAGE (default OFF, requires Fora Haveno and Highlands). The guarded hook in `src/world/fora_haveno/ForaHaveno.cpp` selects the cottage when installing the lodging.
* `tests/unit/fora-cottage/test_fora_cottage.cpp` checks the sole replacement, mesh budget, location and both exits with the campaign furniture loaded.

Run from the source root.

```sh
python3 tools/fora_cottage_model.py --check
cmake -S . -B build/house -DOUTLAND_FORA_COTTAGE=ON -DOUTLAND_DEV_TOOLS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/house -j2 --target outland outland_fora_cottage_tests outland_fora_haveno_tests outland_campaign_tests outland_rescue_tests outland_arrival_tests outland_clothing_and_furniture_tests outland_homes_for_sale_tests
ctest --test-dir build/house --output-on-failure -R '^outland_(fora_cottage|fora_haveno|campaign|rescue|arrival|clothing_and_furniture|homes_for_sale)_tests$'
```

In Explore, accept the skipper's offer and follow the marker uphill. Check the two approaches, walk to the bed, and drive the pickup down to the street. Android camera and frame pacing still need device testing.

Linux Debug build passed with the option on. All seven targeted tests passed. The original three targeted campaign, rescue and town checks also passed before enabling the replacement.
