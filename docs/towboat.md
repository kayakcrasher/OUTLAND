# The towboat's rescues

**Status:** implemented. Tried in the game on Linux (at a wreck's helm and swimming); not tried on a phone.

The towboat moored in Fora Haveno (docs/fora-haveno.md) comes out for players in trouble at sea, anywhere round the island.

- **When:** in Explore, at the helm of a boat that is wrecked, has no engine left or is out of fuel; or swimming well away from any shore or quay.
- **Calling her:** RELOAD (R) at the helm, USE (E) in the water, or VOKU LA TRENŜIPON in the pause menu (which also works close to the shore).
- **What happens:** she steams in from open water (up to 300 m off, some 20 to 35 seconds), sounds her horn and lies close by. RELOAD or USE again and you are on her after deck, your boat on a line behind her. After 20 seconds, or at once with USE, you are ashore at the nearest harbour: Fora Haveno or one of the three marinas.
- **Your boat** is moored there, patched up to 60% with a 30% tank. A wreck you swam away from comes too if it is within 90 m.
- **Price:** saving people is free. Towing a boat is 150 kr, or nothing if you haven't got it.
- She waits two minutes, then goes home; also if you get ashore by yourself. While she is out her berth is empty.

A boat merely aground is still pulled off with RELOAD as before (docs/boats.md).

## Files

- `include/outland/game/towboat/Towboat.hpp`, `src/game/towboat/Towboat.cpp`: the rules (finding a clear lane of deep water, coming alongside, the tow, harbours and berths). `Draw.cpp`: her, the line and the wake.
- `tests/unit/towboat/test_towboat.cpp`: rescues on open sea, off a beach and off every coast of the real island (never over land or through a moored boat), and a berth for every kind of boat at every harbour.
- Behind `OUTLAND_TOWBOAT` (on; needs `OUTLAND_FORA_HAVENO`).

## Shared files changed

- `CMakeLists.txt`: the option, sources and test.
- `src/engine/render/Renderer.cpp`: guarded hooks (prompt and call, riding aboard, camera, drawing, the pause menu's call). At a boat's helm the prompt line stands above the speedometer.
- `src/engine/render/GeometryRecorder`: recorded shapes keep their vertices near their own origin. Far from the middle of the map, rounding made signs' letters flicker into their boards.

## Trying it

`OUTLAND_DEV_BOAT=boat_dinghy OUTLAND_DEV_BOAT_AT="-2690,-2675,200" OUTLAND_DEV_WRECK=1` (dev tools) puts you at the helm of a wreck off Fora Haveno after 90 seconds; `OUTLAND_DEV_WRECK=2` only empties the tank.

## Known limitations

- Nobody is seen aboard her.
- She goes only where there is a straight lane of deep water at least 40 m long: in a closed-in creek the game tells you to make for open water.
- She does not sail the whole way from Fora Haveno: she appears in the offing and the trip to harbour is cut short.
- Boats still do not sink.
