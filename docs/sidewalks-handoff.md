# Sidewalks and front walks

Partial fix for BUG-015 on c20f87e. The latest inspected Claude tip a5a6607 is
in this base. No map bake, save migration, or changes to the kit generator.

## Implementation

CMakeLists.txt registers OUTLAND_SIDEWALKS (default OFF) and the map test.
Renderer.cpp runs world::sidewalks::install after the initial map loads.
Paving.hpp and Paving.cpp implement the layout. The original city kit can
reject a whole strip where the lawn fence occupies the kerb. Its fixed lengths
also miss the space between perpendicular runs. On the standard 72-house
layout, the installer replaces the level kit strips on both sides of the four
East Verda residential roads at z ±84 and ±168, including the joins along the
Levita. It sets the fences back onto the lawns and connects each actual doorway
beside the garage. Selected gaps on the southern boulevard, by the bus stop,
at the fishers' parking lot, in Suda Haveno and on the port approach use
existing tiles. Model bottoms include a 50 cm buried skirt.

The four assets in assets/sidewalks are dimensional variants of OUTLAND's
own assets/verda/city/ground/sidewalk_strip_4.glb. Run
`python3 tools/sidewalks_pieces.py` to reproduce them with the original
materials. Include these assets when packaging.

## Testing

```sh
cmake -S . -B build/sidewalks -G Ninja -DOUTLAND_DEV_TOOLS=ON -DOUTLAND_BUILD_TESTS=ON -DOUTLAND_SIDEWALKS=ON
cmake --build build/sidewalks -j3 --target outland_sidewalks_tests outland_vehicle_tests outland_road_conflict_tests outland_harbour_tests
ctest --test-dir build/sidewalks -R '^outland_(sidewalks|vehicle|road_conflict|harbour)_tests$' --output-on-failure
```

Linux CTest reported 100% tests passed, 0 tests failed out of 4 in 29.47 s.
A launcher copied binaries off the noexec build volume. The original road test
passed before changes. A separate run of that test with the installer called
after map load reported zero conflicts. The disabled renderer passed syntax
checking. tests/unit/sidewalks/test_paving.cpp checks the actual map, no
duplicate installation, slab widths, collision mesh heights, overlap, 72 paths
and 69 lamp footprints. 508 pieces placed including replacements. Preview
renders use the map assets and simplified road, terrain and lighting.

## Follow-up

Walk from the blue house near (221,63) to the crossing under La Levita.
Check the curb and bus stop near (-39,262) and the lamp at (2236,-345).
No Android playthrough or frame-time measurement yet. Sloping approaches east
of the flat blocks and other neighbourhoods still need work. Placement uses
the shipped layout and is not a general solver for edited maps. In particular,
the east pass skips maps missing a porch house. Creator edits saved after
startup can persist these runtime pieces. Test on a copy when editing.
