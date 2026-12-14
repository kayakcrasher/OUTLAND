# Creative builder (DEV) on a PC

Choose **CREATIVE BUILDER (DEV)** on the home screen (a DEV build: `-DOUTLAND_DEV_TOOLS=ON`).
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
| All assets | E (or TAB / B) |
| Turn the ghost | R (SHIFT+R the other way) |
| Grid: off, 1 m, 1.5 m (wall modules: turns a quarter, storeys) | G |
| Ghost higher / lower / back to the ground | ] / [ / \ |
| A building's purpose (home, shop, pub...) | U (SHIFT+U back) |
| Undo / redo | CTRL+Z / CTRL+Y |
| Save (it also saves itself) | CTRL+S or F5 |
| Publish to the game's map | F6 |
| DEV tools (travel, drive, spawn a car) | F1 |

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

To put your work into the game for everybody, press **F6** while running the game from the
project folder (or its build folder). It writes the project's `maps/verda_world.map`, the
world every fresh install starts from. The status line says **PUBLISHED**. Then commit and push
that file, or ask Claude to. The cars the game parks at its spawn markers aren't published (each
game spawns its own), and cars you place yourself are. Away from a checkout, F6 writes
`exports/verda_world.map` beside your save, for copying into `maps/` by hand.

Your own copy always wins over the published map on your machine. To see the published world
after pulling someone else's map changes, publish your own first (F6), or move your copy aside.
