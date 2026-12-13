# Zombie Survival (retired)

A lost artifact. Zombie Survival was OUTLAND's third mode: Verda City as ground zero of an
outbreak, the infected nesting and moving in hordes toward noise, and a story (the outbreak) of
the family, Uncle Ron's farm, the holdouts, the black tower and a hideout to hold.

It was retired so the game can focus on the Campaign and Battle Royale. Nothing here is built or
tested any more; it is kept as it was when it left, for reference or for parts.

| What | Was |
| --- | --- |
| `src/game/zombies`, `include/outland/game/zombies` | `game::zombies::ZombieEcology`: nests, hordes, noise attraction, bodies near the player (through `NpcSystem`) |
| `src/game/outbreak`, `include/outland/game/outbreak` | `game::outbreak`: the story, its cast and scenes, holdouts, the tower, station fuel, the save (`zombie.loot.outbreak`) |
| `tests/integration/zombies`, `tests/integration/outbreak` | their tests |
| `docs/zombie-ecology.md`, `docs/outbreak.md` | their design notes |

What stayed behind in the game, still used or harmless: the zombie body style and gait
(`characters::BodyStyle::Zombie`), the loot tables' `zombie` column (`LootMode::Zombie`, now
unused), the creator's `zombie_spawn` marker, and the map's red "danger" overlay
(`MapScreen::View::danger`).

To bring it back you would need to: add the sources and tests back to `CMakeLists.txt`, give
`game::GameMode` its `ZombieSurvival = 2` again (the number is left free so old saves still read),
restore `ModeRules::survivor_factions` and `zombie_ecology`, the home screen and LAN lobby
entries, the `.zombie` loot profile path, and the Renderer's wiring (see git history: the commit
that added this folder removed it).
