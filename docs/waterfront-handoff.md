# Living Waterfront playtest

This is a partial implementation based on main at bdb647d. Since Dec 19 it is part of the main game (`OUTLAND_WATERFRONT` defaults to ON). Use a **fresh save slot**. This build can read older saves. The stock version rejects the optional FISHERY record once this build has saved a catch.

## What to try

1. Visit Suda Haveno. Walk along the seaward edge of the stone quay. Look through the net racks, watch the painted fleet rise and fall, and check the fishing lines at x 159 and 194 near z 2138. The anglers, schools, and foam are cosmetic. Fish jump independently of the catch simulation.
2. Launch an owned rowing boat, accelerate in third person, reverse, then stop. The moving boat has a separate hull and moving oars. Check hand contact and seat height with different outfits. The powered boats retain their previous controls.
3. Catch fish in an owned boat. Record hold occupancy, store the boat, save, quit, reload, and relaunch that same boat. Check occupancy and the dealer's quote before selling. Confirm the payout, save, and reload to check for duplicates.
4. Check a second owned boat of the same type. Its hold should stay independent. A larger specimen of the same species is worth more, from 75% to 150% of the base value with integer rounding. Bag items lack weights and keep base pricing.

## Build and test

From the repository root with the regular desktop prerequisites installed, run these commands.

```sh
cmake -S . -B build/waterfront -DOUTLAND_WATERFRONT=ON -DOUTLAND_BUILD_TESTS=ON
cmake --build build/waterfront --target outland outland_waterfront_tests outland_marina_tests outland_fishing_tests outland_boat_tests outland_loot_tests
ctest --test-dir build/waterfront -R '^outland_(waterfront|marina|fishing|boat|loot)_tests$' --output-on-failure
python3 tools/waterfront_models.py --check
./build/waterfront/outland
```

The option defaults to ON, so a standard release includes it. Desktop builds copy the assets tree. Check the mobile package contains assets/waterfront before testing on Android.

## Files and sources

- CMakeLists.txt gates the implementation and its test. The definition propagates to clients of outland_render so the guarded struct layouts agree.
- include/outland/game/waterfront and src/game/waterfront contain Fishery (price, boat identity and save validation), Rowing (stroke and shaft geometry), and Harbour (display paths and drawing). tests/unit/waterfront/test_waterfront.cpp covers the new logic.
- Renderer.cpp switches display paths, adds Suda activity, supplies rowing poses, and connects the hold, journal, and dealer to the active slot. Economy.hpp and LootSave.cpp hold and serialize that slot's fishing data.
- VehicleRenderer.cpp selects the active skiff and draws the moving oars. SkeletalGait.hpp and SkeletalGait.cpp supply reach and dip to the existing arm solver. CharacterRenderer.hpp includes both in pose comparisons.
- tools/waterfront_models.py creates six display-only GLBs in assets/waterfront. The three trawler colours, paired skiffs and active skiff derive from OUTLAND's own generate_boat_models.py geometry. The fishing quay derives from generate_city_kit.py with new hanging mesh, ties and cork floats. No existing generated files were replaced.

## Limits and follow-up

Owned cargo follows the saved vehicle purchase order. Preserve that order or migrate the keys if vehicle deletion or reordering is added. Unowned cargo lasts for the session. The save tests exercise the serializer and changes of vehicle ID, not an end-to-end game restart. Original placement and collision bounds are unchanged. Check boat clearance, hand contact across skins and mobile frame time in gameplay. The harbour approach road, broader shoreline effects and reflections remain open. No Verda City, map, platform or workflow edits were made.

## Verification

On Linux with raylib 6, the original boat, marina and fishing tests passed. With the option enabled, the five focused tests passed (5/5, 7.44 seconds). All six generated files matched the generator. Separate raylib test scenes exercised the models, two rowing poses and a dock angler. Full-game playtesting, the full suite and Android builds remain unverified.

With OUTLAND_WATERFRONT disabled, the final boat, fishing, loot and marina run reported the following result.

    100% tests passed out of 4
