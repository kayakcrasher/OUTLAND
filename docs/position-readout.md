# Position readout: the exact spot in a screenshot

The maintainer asked for this on 2026-12-30, so a screenshot of a bug shows exactly where it is.

- **Top right, under MENU:** `1703.5 m E  1250.4 m N   alt 743.7 m   facing NE 45   Bovbazaro de Porto Luma 587 m`.
  - The first two numbers are the grid position from the centre of the island, to a tenth of a metre. North is -z, east is +x.
  - Then the altitude, the compass bearing the camera faces, and the nearest town with its distance.
  - When you drive, it shows the car's position. In the builder, it shows the camera's position.
  - It hides while the map or the pause menu is open.
- **On:** always in Dev builds. In other builds, turn on **SETTINGS > Position**, saved as `show_position`.
- **Map (M):**
  - The side panel shows `YOU 207.0 m E  1357.5 m S`.
  - The bar along the top of the map shows the point under the mouse (`CURSOR`) and the waypoint (`PIN`).
- Every place uses one format, `game::MapScreen::grid(x, z)`, so the HUD and the map read the same.
- **From a screenshot to the world:** E is +x and W is -x; S is +z and N is -z. For example, `610.5 m W  915.7 m S` is x -610.5, z 915.7.

Not lore: the format reads like a GPS grid, but nothing in the canon says what Verda's navigation is. The maintainer joked about "GPS coordinates for compass lore"; any in-world name for it would go in a lore proposal first.

Files:
- `Settings.hpp/.cpp` (`show_position`)
- `PauseMenu.hpp/.cpp` (the Position row)
- `MapScreen.hpp/.cpp` (`grid`, YOU, CURSOR, PIN)
- `Renderer.cpp` (the top-right line)
- `tests/integration/world/test_pause_menu.cpp` (the setting saves and reads back)
