# Verda patrol station and street grading

Implemented for the shipped coastal map at 462eb7c. The former plot touched the ballpark embankment. Its office and parking heights were 9.179 and 4.235 m. Rejecting that corner in the existing clearance callback selects the opposite shoulder at (509.797, -36.408). Both sample 1.72 m. The other four posts retain their original locations.

## Integration

- CMakeLists.txt registers OUTLAND_GRADE (default OFF), street source and unit test. Renderer.cpp installs street pieces after sidewalks, checks the ballpark corner during planning and adds the apron when the post opens.
- TerrainHeight.cpp applies Grade.hpp after highway grading and before player edits. The pad tapers out before the shoulder. Street.hpp and Street.cpp add the new surfaces, replace kit strips on the eastern rise and seat lamps by their pole positions.
- assets/grade contains original procedural GLBs using the existing Verda sidewalk_strip_4 materials. To regenerate, link tools/grade_heights.cpp with the enabled outland_render and its dependencies. Pipe its output into python3 tools/grade_mesh.py at the repo root. This writes the meshes and include/outland/world/grade/Pieces.hpp together.
- tests/unit/grade/test_grade.cpp checks the shipped map, repeated installation, site selection, carport, grade boundary and collision surface heights.
- Latest checked Claude tip a5a6607 is already in main. No outstanding overlap.

## Build and check

Configure with cmake -S . -B build -DOUTLAND_GRADE=ON -DOUTLAND_SIDEWALKS=ON -DOUTLAND_BUILD_TESTS=ON. Run cmake --build build, then ctest --test-dir build -R 'outland_(grade|sidewalks|highway_patrol|vehicle|road_conflict|harbour)_tests' --output-on-failure.

Linux render library built and six focused tests passed. Inspected isolated raylib renders. In civilian play check the first post after opening, drive out under the canopy, walk the eastern bend at (470.75,84) and cross under the tracks at (330,84).

Scope covers one station, one hillside junction, 72 driveways and 16 marked crossings. Crossings are visual markings. No traffic AI changes. Street installation expects the original housing count and eastern kit anchor. Custom terrain edits can change the fit. Android, existing saves and a complete in-game drive remain unverified.
