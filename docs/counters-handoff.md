# Shop counters — BUG-009

Every shop has its own attendant, and you buy by walking up to them and pressing USE. Behind
`OUTLAND_COUNTERS` (default ON). Prices, stock, the shop menu and saves are the shops' own.

**Status:** implemented. 89 shops on the finished island, 78 served inside at the counter and 11 at a window.

## How it works
- `game::counters::assign` gives each shop a `Station`: where its attendant stands and which way they face.
  Known buildings have a place in `Staff.cpp`'s table (the model's own frame, unrotated); a Main Street pub's
  comes from the bar it is furnished with (`interiors::pub_bar`), so the two can't drift apart.
- `game::counters::serve` picks the attendant within 3.4 m on your floor whom you can see over the counter.
- `game::counters::desks`: buildings with no counter of their own get one with the attendant
  (`shop_counter.glb`, `bar_counter.glb`, both our own, from `tools/generate_furniture.py`). `furnish_island`
  in `Renderer.cpp` lays them with the rest of the furniture. 15 in all: the ten shops built from wall
  pieces, the four country sheds, and Fora Haveno's boat shed.
- The quay terraces (`harbour_row`) are solid buildings: their attendant stands outside the display window.
- Attendants stand still, take no population slots and have no combat or schedule. Picolando, Freŝa, Armilejo
  and La Ringo keep the staff they already had (`existing`).

## 2026-12-24 (Claude)
Codex built the service (2026-12-21); its open checks are done here. Found on the finished island and fixed:
- 18 shops had no place of their own, so their attendant stood just inside the door or, in the Main Street
  pubs (the one reported, at Espera Strando), in the middle of the floor, metres from the bar.
- The five city clinics' attendants stood inside their desk.
- Fora Haveno's fish market couldn't be used: its way in was marked inside the front stalls. Its marker is now
  where Lumkabo's and Marŝtono's are.

Shared files changed: `Renderer.cpp` (a hook in `furnish_island`), `Furnishing.cpp`/`.hpp` (the bar's position made
a function, the same numbers), `ForaHaveno.cpp` (that marker), `CMakeLists.txt` (the test below).

## Tests
`ctest --test-dir build/dev -R counters --output-on-failure`
- `outland_counters_tests`: every shop on the map has a station of its own, serves there, and not through a
  wall, from another floor or (the taverns) from the door.
- `outland_shop_counters_tests`: the finished island, furniture and all. Each added counter lands on open
  floor, each attendant stands clear, and a customer walking in from each door reaches where they are served,
  more than 1.5 m in (the windows excepted). Run it with any argument to list every shop.

A new shop building needs a line in `Staff.cpp`'s table, or the second test fails on it.

## Known limitations
- Not yet tried on a phone.
- The quay terraces can't be entered: BUG-018, waiting for Codex's fronts.
- The optional pier booth at Espera Strando is added by the game after the population is built, so the second
  test doesn't cover it.
- A store robbery's "till" is still the shop's own marker, not the new counter.
