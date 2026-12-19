# Expanded bags and the shop

Branch `codex/shopping` starts at main `bdb647d`. Since Dec 19 the feature is part of the main game: `OUTLAND_SHOPPING` defaults to ON, so every build (desktop, Android, Windows, Web) includes it. The OUTLAND Market test APK enables it and has a separate app ID, `org.outland.game.market`. Existing OUTLAND apps and saves stay separate. This branch includes Harbour and Tides from main. Living Waterfront remains a separate optional branch.

## Player changes

- The standard bag holds 30 ordinary stacks. A backpack adds 12 for a total of 42, including the backpack itself. Other containers retain their original bonuses.
- All items classified as ammunition, including shells, bolts, cartridges and rockets, use zero bag slots. Up to 64 ammo stacks remain visible in the inventory and available to the existing reload, drop and trade systems. Partial stacks still accept matching rounds. Loaded rounds keep the original magazine limits.
- The regular shop has six category tabs, stock and owned counts, separate buy and sell totals, a balance preview, and quantity buttons. The amount resets on a new selection. The maximum per trade is one stack. Specialized vehicle, wardrobe and service menus retain their original flows.
- Use Tab to cycle available categories, up and down to browse items, left and right to adjust quantity, Enter to buy, Delete to sell and I to close. A held touch does not repeat a purchase. The game still validates trades against current stock, cash, capacity and equipment restrictions.

## Saves

The save file uses the same stack records. Existing valid inventories fit the new limits. A game without the option can reject an expanded inventory when it exceeds its old slot limit. Use a separate slot or back up saves before switching desktop builds. The APK does not import an existing game's save files.

## Implementation

- CMakeLists.txt gates the option, new module and test. The definition is public on outland_render to keep headers consistent.
- Inventory.hpp sets the starting capacity. Inventory.cpp checks ordinary slots separately for pickup, equipping, removal and restore. The new shopping/Reserve.hpp defines the reserve and serialized bounds. LootSave.cpp accepts the additional records. LootUI.cpp counts only ordinary slots and labels ammo.
- PlayUI.hpp and PlayUI.cpp retain the old shop when disabled. src/game/shopping/Shop.cpp implements layout, drawing and input with original procedural icons. Renderer.cpp passes the registry and chosen quantity into the regular trade path. No catalogue prices, generated assets, maps, workflows or Android project files were changed.
- tests/unit/shopping/test_shopping.cpp covers full bags, ammunition, trading, touch controls, bounds, container removal and save round trips. tests/integration/inventory/test_loot.cpp checks exact capacity and partial pickup boundaries under each option.

## Reproduce

Use the normal OUTLAND desktop prerequisites. Run from the repository root.

```sh
cmake -S . -B build/market -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_SHOPPING=ON
cmake --build build/market --target outland_shopping_tests outland_loot_tests outland_loot_ui_tests outland_play_ui_tests
ctest --test-dir build/market -R '^outland_(shopping|loot|loot_ui|play_ui)_tests$' --output-on-failure
cmake --build build/market --target outland
./build/market/outland
```

To check defaults configure a separate build with OUTLAND_SHOPPING=OFF and omit outland_shopping_tests. The standard build defaults to ON. Android packaging for the playtest uses a separate temporary manifest, arm64-v8a, API 26 minimum and local signing.

## Device checks

Try buying ten rounds with 30 occupied bag slots, then sell one and reload. Equip a backpack and confirm 42 slots, including the equipped container. Check the last page and drop a regular item. Test both a general store and a specialized counter. The screenshots are isolated raylib shop renders. A physical phone playthrough remains outstanding.

## Verification

On Linux with raylib 6, the baseline loot, loot UI and play UI tests passed (3/3). After the expansion those tests passed with shopping OFF (3/3). With shopping ON, those tests and outland_shopping_tests passed (4/4). The new test fills 30 ordinary slots, buys ammunition, equips a backpack, checks the 42-slot limit and restores a full inventory including 64 additional ammo stacks. Layout tests cover four aspect ratios. No full-suite or device-playtest claim is made.
