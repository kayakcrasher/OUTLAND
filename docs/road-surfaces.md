# Roads over the land

**Status:** implemented. Checked by `outland_road_surface_tests`
(`tests/integration/world/test_road_surfaces.cpp`).

Every road is a surface drawn a few centimetres over the land. Town streets, village lanes,
Altverdo's backroads, Sovaĝejo's tracks and the mountain road are ribbons 6 cm up
(`world::geometry::road`). Highways, slip roads and roundabouts are 10 cm up (`HighwayRender`,
see [highways](highways.md)). The land is drawn as a grid of triangles in 128 m chunks
(`TerrainChunk`). Where a triangle stands higher than the road over it, grass shows through the
asphalt. Four things keep it under every road:

1. **Ribbons follow the land across as well as along.** A ribbon has a vertex every 2 m along the
   road *and* across it (`geometry::road_columns`). Before, it had only its two edges, so a 12 m
   street was one flat strip from kerb to kerb. Where the land rose between the edges, it came up
   through the middle. Joint discs, which round off the bends, are drawn in 2 m rings for the same
   reason.
2. **The fine grid under the graded tracks.** Altverdo's backroads and Sovaĝejo's country tracks
   are cut and filled to a level bed, like the highways and the mountain road. Their chunks, and
   their homes' pads and Fajrejo's lot, are now drawn on the 2 m grid
   (`TerrainWorld::kRoadResolution`) instead of the usual 5.3 m. On the coarse grid the banks
   beside a track reached in over it by up to a metre.
3. **The land drawn a little lower under the roads.** Once the map is loaded, the ribbons are
   handed to the terrain (`TerrainChunk::pave`). Under them, the
   land is drawn 20 cm lower, fading out over 2 m past their edges
   (`TerrainChunk::sink`; `paving_sink`, `paving_fade`). This is only how the land is drawn:
   the ground you walk, drive and build on is unchanged. The highways have their own verges and
   are left out.
4. **A 24-bit depth buffer.** The world is drawn into an off-screen target. raylib asks the driver
   for a depth buffer without saying how deep, and some drivers (laptop GPUs among them) give
   16 bits. At 16 bits, a road 6 cm over the land loses to it from about ten metres away. On
   desktop GL the target's depth buffer is now replaced with a 24-bit one
   (`render::deepen_depth`), and the log says what the scene got (`RENDER: scene depth buffer N
   bits`). Phones and the browser already ask for a sized buffer. Road surfaces also keep the small
   depth pull that grows with distance (`render::shading_surface_begin`).

## The check

The test loads the published map and samples every ribbon road every 0.7 m along and an eighth
of its width across. At each point it compares the road's height as drawn
(`geometry::road_surface`) with the land's height as drawn (`TerrainChunk::drawn_height`, the
chunk's own triangles at the grid it is built at).

| | Samples with the land over the road | Worst |
| --- | --- | --- |
| Before | 3,685 of 447,102 | 1.02 m (a backroad's bank) |
| Ribbons across, fine grid under the tracks | 379 | 0.26 m |
| And the land drawn lower | 8 | 0.06 m |

The few left are where a backroad's edge runs onto its bank. They are a few centimetres, well
inside the depth pull. The test fails if more than one sample in 10,000 shows the land, or if any
sample is more than 8 cm over the road.

The highways were checked the same way: the 2 m grid under them follows their roadbed to within
9 cm everywhere except under the interchanges' bridge decks, where the road is the deck above.

## Joins, and the land that must always be there
- **Every join is filled.** Where one plain road's end meets another's, a joint disc fills the
  wedge the bend leaves open. Before, a join that bent by less than 3.6° was left alone, and on
  Sovaĝejo's tracks (many short pieces) each one left a hairline of grass across the dirt. Now only
  a join that runs exactly straight on is skipped (`road_joints` in `StaticWorld.cpp`).
- **Chunks culled by their real height.** A chunk is kept in view by a sphere round the land it
  actually holds (`TerrainChunk::min_height` / `max_height`), not one at sea level.
- **A chunk the driver refuses is built again.** If its mesh does not reach the GPU, the chunk
  logs `OUTLAND terrain: chunk (x, z) at n cells did not upload` to outland.log, stays out of the
  scene, and is built again a few seconds later (`TerrainWorld::update`). A land height that could
  not be worked out lies at sea level instead of taking the chunk's triangles with it.

**Fixed: the missing land on Windows.**

- **The report (Dec 2026):** on Windows, whole 128 m squares of land were missing near Sovaĝejo's tracks. The pale sky colour showed through, with the roads floating over it.
- **The cause:** most terrain chunks and many models carry no vertex colours of their own.
  - For those, raylib gives the shader's `vertexColor` a "default" white instead. Its own source warns this can be undefined behaviour on some GPUs.
  - Some Windows drivers read that default as transparent black. The lit shader takes its alpha from the vertex colour, so the mesh is drawn fully transparent.
- **The fix:** `shade_model` now gives every mesh without colours a real white colour buffer, on the GPU only (`engine::render::ensure_vertex_colours`). `mesh.colors` stays empty, so a car's repaint still treats a textured body as textured.
- **Testing it:** `OUTLAND_DEV_ZERO_COLOUR=1` (dev builds) acts like such a driver.
  - Before the fix, the land and the trailer homes vanished at the reported spot, as in the report.
  - After it, everything draws.
