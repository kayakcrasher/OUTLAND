# Creative builder (DEV) on a PC

Choose **CREATIVE BUILDER (DEV)** on the home screen (a DEV build: `-DOUTLAND_DEV_TOOLS=ON`, or
the **OUTLAND-Dev-windows-x64** download, built by `tools/build_windows.sh --dev`).
On a PC it plays like a creative mode: you fly, the mouse looks round, and a green ghost of what's
in your hand sits wherever the crosshair lands. On a phone the touch toolbar described in
[creative-builder-handoff.md](creative-builder-handoff.md) is unchanged.

## Controls

| Do | Key |
|---|---|
| Fly | W A S D, SPACE up, SHIFT down, hold CTRL for speed |
| Walk instead of fly (and back) | F |
| Place what's in hand | RIGHT CLICK |
| Remove what the crosshair is on (outlined yellow) | LEFT CLICK (or DELETE) |
| Take what the crosshair is on into your hand | MIDDLE CLICK |
| Hotbar | MOUSE WHEEL or 1 - 8 |
| Tool: build, terrain, roads | T |
| All assets | E (or TAB / B) |
| Turn the ghost | R (SHIFT+R the other way) |
| Grid: off, 1 m, 1.5 m (wall modules: turns a quarter, storeys) | G |
| Ghost higher / lower / back to the ground | ] / [ / \ |
| A building's purpose (home, shop, pub...) | U (SHIFT+U back) |
| Undo / redo | CTRL+Z / CTRL+Y |
| Save (it also saves itself) | CTRL+S or F5 |
| Publish to the game's map | F6 |
| DEV tools (travel, drive, spawn a car) | F1 |
| Inspector: what the crosshair is on (model, id, town, place, turn, size, who made it) | I |
| With the inspector open: slide it 0.1 m the way you face / sideways | ARROWS (ALT: 1 m) |
| Lift / lower it 0.1 m | PAGE UP / PAGE DOWN (ALT: 1 m) |
| Turn it 5° | , and . (ALT: 45°) |

The inspector stays on the thing it shows until you move the mouse, so you can slide one of two
things that stand in the same place. While it holds something, the arrow keys don't move you.

**F6 also writes your map edits** (`verda_edits.txt`, next to the game in the Windows Dev build):
see [map-edits.md](map-edits.md).

**T** changes the tool: **BUILD** (models, above), **TERRAIN** (shape and paint the land) and
**ROAD** (draw roads). The three chips over the bottom of the screen show which is in hand.

### Terrain

| Do | Key |
|---|---|
| Use the brush (hold) | LEFT CLICK |
| Raise / Lower the other way (hold) | RIGHT CLICK |
| Choose a brush | MOUSE WHEEL or 1 - 9 |
| Brush size (1 - 40 m) | [ ] |
| Undo the last stroke | CTRL+Z |

Brushes: **Raise**, **Lower**, **Flatten** (to the height where the stroke began), **Smooth**,
**Restore** (back to the island as generated, paint and all), and paint: grass, meadow, dirt,
sand, rock, gravel, snow, mud. The ring on the ground is the brush; the inner ring is where it
works at full strength. Grass doesn't grow on ground painted bare. One press-and-hold is one
undo step.

The land changes for everything: you walk and drive on it, roads and trees follow it, and models
placed later sit on it (ones already placed keep their height). It saves with the map (format 8),
on a 2 m grid laid over the generated island, so only what you touch is stored.

### Roads

| Do | Key |
|---|---|
| Set a point, then the next: each pair is a road, and the chain goes on from the last | LEFT CLICK |
| Stop drawing | RIGHT CLICK |
| Dirt, gravel or asphalt | MOUSE WHEEL |
| Width (3 - 16 m) | [ ] |
| Level the land under it, or let it follow the land | G |

Points snap onto an existing road within 6 m (its end first, else its nearest point), so new
streets join the network; away from roads they follow the grid when it's on. A yellow outline
shows the next piece before you click. With levelling on (the default) the land under each piece
is cut and filled to a straight grade between its ends, easing back into the hills over 5 m
either side. Each piece is one undo step. LEFT CLICK in BUILD removes a road like anything else.

Your roads are real roads. When a game starts (Explore or the campaign), everything that drives
builds its road network from the map, yours included: residents drive along them to and from
their homes and work, and the police, ambulances, pizza drivers and Battle Royale bots route
over them. A street only gets traffic when it's on somebody's way, so give it something at
the end. A house built beside it becomes a home with a family whose car parks at its kerb.
For the bus, put a **Bus Shelter (transit)** within 15 m of the road (search "bus" under E):
Linio 1 calls at every shelter by a road, in order round the island. The builder itself has no
traffic, so you see this the next time you play.
(`tests/integration/creator/test_builder_roads.cpp` draws a street on the real island, puts a
house and a shelter on it, and sees a bus call there and the house's kerb on the new street.)

### Build

The ghost goes on the ground, on top of a building or model the crosshair hits, or beside it when
you aim at a wall, so pieces stack and line up like blocks. It turns red when something is in the
way. The line above the hotbar names what's in hand, its turn, the grid and the height.

**E** opens every asset (961) as pictures, 32 to a page. Type to search, ENTER takes the first
match, the wheel turns pages, clicking a card puts it in the current hotbar slot, and E or TAB
closes it. The tabs (BUILDINGS ... GAMEPLAY), ALL TYPES and the pack button narrow it.

## Making the map

Everything you build edits the real island, the world the campaign and Explore play in, and it
saves to your own copy (`~/.local/share/outland/maps/verda_creator.map`). Your copy is what
your game starts from, so your work shows up in your campaign straight away.

When you update the game, its world can be newer than your copy. Your copy then no longer loads,
because it was saved from an older Verda: its roads would lie over the new land and none of the
new buildings would be there. The new world loads instead, and the log says so. Your copy stays
where it was (on Windows that's `%APPDATA%\OUTLAND\maps\verda_creator.map`). The next time you
build, a fresh copy is saved from the new world.

To put your work into the game for everybody, press **F6** while running the game from the
project folder (or its build folder). It writes the project's `maps/verda_world.map`, the
world every fresh install starts from. The status line says **PUBLISHED**. Then commit and push
that file, or ask Claude to. The cars the game parks at its spawn markers aren't published (each
game spawns its own), and cars you place yourself are. It also adds your new edits to
`maps/verda_edits.txt`, so they survive the next time the world is regenerated.

Away from a checkout (the Windows Dev download), F6 writes `verda_edits.txt` next to the game.
That small text file is what to send in; see [map-edits.md](map-edits.md). F6 still writes the
whole map to `exports/verda_world.map` beside your save, but a whole map is overwritten the next
time the world is regenerated, so the edits file is the one that counts.

Your own copy always wins over the published map on your machine. To see the published world
after pulling someone else's map changes, publish your own first (F6), or move your copy aside.
