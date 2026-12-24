# Shop counters — BUG-009

Based on main 3668d86. Codex implemented service and idle attendants in
game/counters. CMakeLists.txt gates the renderer hooks for assignment,
interaction and drawing behind OUTLAND_COUNTERS (default OFF). The existing
shop menu, prices, stock and saves are unchanged. No population slots
are consumed. New attendants are stationary and have no combat or schedule AI.

Build with OUTLAND_COUNTERS and OUTLAND_BUILD_TESTS enabled. Run
`ctest -R '^outland_(counters|repairs|shopping|economy|life)_tests$' --output-on-failure`
after building those five targets. Linux CTest ran copies of the executables
in /tmp because the build volume is noexec. 100% tests passed out of 5.
The baseline economy test passed before changes.

The map test checks 79 assignments. 62 use known layouts including 14
existing staff and 12 quay windows. The remaining 17 use marker-relative
positions. Verify clearance and adjust them individually. The optional pier
booth is additional. The test simulates a blocked sightline and checks
height rejection. It does not run real collision traces or render characters.

Android and full scene checks remain open. At Espera Strando enter the corner
tavern, walk up to the back bar, use the bartender and buy an item. Check
the upstairs room, Picolando job priority, La Ringo's moving bartenders,
the pier stall and harbour shopfronts. No changes to their mission logic.
