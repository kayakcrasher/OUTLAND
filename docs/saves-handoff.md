# Save slots

**Status:** implemented. Tested by `outland_saves_tests` and by playing it on Linux; not yet on a phone.

## What a slot holds
Everything is in `profiles/`, and every name starts from the slot's profile: `explore.loot`,
`explore_2.loot`, `explore_3.loot` (`game::inventory::LootSave::slot_path`), plus `.campaign`, `.career`
(and `.career.*`), `.territory`, `.endgame` and `.vehicles`; and its builds, `explore.builds`.
**A new kind of save must start with the profile's name** - then ERASE clears it with the rest.

## What was wrong
- All three slots shared one car file (`maps/verda_creator.map.vehicles`), and erasing never touched it:
  a new game began with the last one's cars, damage and fuel.
- Cars bought in one game stayed on the island for the next one, until the game was closed.
- What was under way stayed in memory: a prison sentence, an escape, a hit and run, a lift from the
  prison gate, Uncle Ron's waiting lines, a bus or train ride, the valet.
- A save during a Battle Royale match could write the match's cars into the campaign.

## How it works now
- `LootSave::erase_slot` removes every file of the slot, and says if any is left.
- `VehicleSystem::restore_fleet` puts the island's own cars back at the start of every campaign; then the
  slot's `.vehicles` is read. A slot saved before this has none, so it starts from the old shared file once.
- A new game, or a different slot, also clears what was under way (`Renderer.cpp`, session start).
- The builder keeps using the old shared file.

## Not part of a slot
Settings, and the Battle Royale level, challenges and locker. Erasing a slot leaves them.

## Shared files changed
`Renderer.cpp` (loading, saving, erasing, session start), `LootSave`, `VehicleSystem`, `CMakeLists.txt` (the test).
