# Cab interiors: handoff

BUG-013. The vehicle bodies (Codex's designs: `tools/vehicle_coachwork.py`, `tools/vehicle_panels.py`, the
`tools/generate_*` vehicle scripts) are shells with two dark seat blocks inside. A player saw "nearly
empty" cabs. This fits an interior into every cab **without changing a body**: it is drawn inside them.

## Status

Implemented, behind `OUTLAND_CAB_INTERIOR` (ON). Checked in the running game on Linux (the van and the
sedan, from outside and from the cab). Not yet seen on a phone.

## What it is

- **Parts:** carpet, a footwell bulkhead, a dashboard with a sloped top, an instrument binnacle and gauges,
  a small screen, a three-spoke steering wheel on its column, two front seats (pedestal, cushion with
  bolsters, a back leaning 12 degrees, headrest), a centre console with a gear lever, door cards with
  armrests. The bus has only a driver's seat and a nearly flat wheel. The side-by-side (open sides) has no
  door cards. Boats and two-wheelers get nothing.
- **Fitted per vehicle type, measured from its own body.** `interior::measure()` casts rays at the body's
  collision mesh (`MeshCollisionLibrary`, the same glTF the renderer draws) from the driver's seat:
  - the doors' inner faces at elbow height (and at the sill, to tell an open side);
  - the windscreen: the first wall 0.55 to 1.6 m ahead, looking up from the dash's top. These shells are
    hollow under the windscreen, so a ray lower down runs out through the nose; some cabs have a sill
    across them, which the 0.55 m skips.
  - Heights come from `Cabin.hpp` (floor, roof) and the manifest's seat point: the cushion's top is 0.37 m
    under it (where `draw_driver` puts a seated driver's hips).
- **Cheap:** one mesh per vehicle type (46 boxes, 552 triangles, vertex colours, no texture), built once,
  one draw call per vehicle, only within 35 m, not in wrecks or behind a limo's tint.
- **Drawn before the body** in `VehicleRenderer::draw`, because the body's window glass writes depth and
  would hide anything drawn after it (the drivers are drawn first for the same reason).

## Files

- Added: `include/outland/game/vehicles/Interior.hpp`, `src/game/vehicles/interior/Interior.cpp`,
  `tests/unit/cab-interior/test_interior.cpp`, this file, `bug-reports/pics/bug-013-after-*.png` and
  `bug-013-kit-cutaways.png`.
- Shared, changed: `src/game/vehicles/VehicleRenderer.cpp` and `.hpp` (the draw, guarded by the option, and
  the per-type mesh cache); `CMakeLists.txt` (the option, its source and test).

## Test

`outland_cab_interior_tests`, headless: every road vehicle on the manifest gets a kit; the dash is ahead
of the driver with knee room and meets the windscreen within 5 cm; the doors are outside the seats and
inside the body; every part is between floor and roof and inside the body's width; at most 600 triangles;
a passenger seat except in the bus; door cards except in the side-by-side.

## Not done / open

- From the cab view the new dash sits just under the bottom of the screen (the camera is 0.35 m ahead of
  the seat point, 0.6 m up), so that view is unchanged.
- The seated driver's hands don't hold the wheel (the seated pose in `SeatFit.hpp` / `draw_driver`).
- The shells' own seat blocks are still there, mostly inside the new seats.
- Codex's vehicle work wins conflicts (`AGENTS.md`): if Codex gives the bodies interiors of their own, turn
  this off for those types (`interior::fitted`).
