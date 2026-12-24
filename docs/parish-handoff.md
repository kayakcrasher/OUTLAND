# Parish churches and BUG-011

Based on e382c3d. Codex added game/parish, its map test and the
OUTLAND_PARISH option (off by default). Signage.cpp replaces the generic
shop board for model churches with a plaque beside the portico. Renderer.cpp
connects USE, the furnishings, sermon placement and porch guests.

The asset loader centres the full model footprint. The parish helpers
convert the generator's local coordinates using the measured GLB bounds.
Keep these offsets in sync if either church is re-exported.
The blue Orthodox plaque fits between the window and portico. The green
Baptist board is on the clapboard wall beside the posts. Both use the
saint from Faith.cpp. The existing notice still gives the feast calendar.

Build with OUTLAND_PARISH and OUTLAND_BUILD_TESTS enabled. Build
outland_parish_tests, outland_faith_tests, outland_life_tests and
outland_signage_tests. Run CTest with -R '^outland_(parish|faith|life|signage)_tests$'.
Linux CTest used temporary executable copies because the build volume
is mounted noexec. Baseline faith and signage passed.

Check outside at a feast around 16:47. Guests use two groups off the aisle
and disperse by despawning at the leaving phase. Other pedestrians and
traffic keep their routes. The player can light the left local candle stand
at x -2.5, z -3 or read Matthew 5:9 at the chapel pulpit. Candle state
resets on world load. Check touch prompts, moving crowds, sitting positions
and performance on Android. No map, lore, service timing or save changes.

Final Linux CTest result — 100% tests passed out of 4. No church
reported off-wall with OUTLAND_SIGN_DEBUG=1.
