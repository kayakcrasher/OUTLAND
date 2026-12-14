# World Architecture

Verda is represented through persistent
map data, regional world structures,
terrain generation and runtime systems.

## Core Components

| Component | Responsibility |
| --- | --- |
| World | Basic world initialization |
| VerdaRegion | Regional world content |
| Settlement | Settlement data |
| TerrainWorld | Terrain chunk streaming |
| TerrainHeight | Elevation sampling |
| TerrainChunk | Individual terrain chunks |
| CreatorMapIO | Map loading and serialization |
| CreatorSession | Editing and persistence |
| VerdaLayout | Geographic definitions |
| Highways | Highway network |
| MountainRoad | Mountain infrastructure |
| Zones | World zones |

## Regional World Data

VerdaRegion maintains a collection of
settlements.

The same regional data is used by the
interactive runtime and development
map editing tools.

World content includes buildings,
roads, assets and gameplay markers.

Creator Mode edits the live region
when development tools are enabled.

## Terrain Streaming

TerrainWorld maintains terrain chunks
around the current camera position.

Chunks are generated nearest first,
with a bounded generation budget.

Chunks outside the active radius
are removed.

Distant terrain can use lower
resolution than nearby terrain.

Coastal highway and mountain road
areas receive specialized resolution
selection.

View-frustum culling avoids drawing
terrain outside the visible area.

Terrain edits can rebuild affected
chunks without rebuilding the entire
world.

## Geography

TerrainHeight provides elevation
sampling for world systems.

The coastal geography configuration
also affects terrain and ocean drawing.

## Runtime Integration

Renderer::run() initializes regional
world data through CreatorMapIO.

During rendering, TerrainWorld updates
using the camera position and draws
the visible terrain.

Terrain, foliage, regional objects,
characters and other runtime systems
contribute to the playable world.

## Architectural Boundaries

Terrain streaming is implemented.

This does not establish that every
NPC, settlement or gameplay subsystem
uses complete chunk-based simulation.

Terrain geometry and regional world
data have distinct responsibilities.

## Source References

- [World Source](https://github.com/kayakcrasher/OUTLAND/tree/main/src/world)
- [TerrainWorld](https://github.com/kayakcrasher/OUTLAND/blob/main/src/world/terrain/TerrainWorld.cpp)
- [VerdaRegion](https://github.com/kayakcrasher/OUTLAND/blob/main/include/outland/world/VerdaRegion.hpp)
- [Renderer](https://github.com/kayakcrasher/OUTLAND/blob/main/src/engine/render/Renderer.cpp)
