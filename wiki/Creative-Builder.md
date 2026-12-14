# Creative Builder

Creative Builder is OUTLAND's integrated
world-authoring environment.

It is enabled through the development
build option:

    -DOUTLAND_DEV_TOOLS=ON

The builder edits the same regional world
data used by the interactive game.

## Editing Tools

### Build

Place, select, move, rotate, duplicate
and remove world objects.

The asset browser provides categories,
search, previews and hotbar selection.

### Terrain

Shape and paint the generated landscape.

Available operations include raising,
lowering, flattening, smoothing,
restoring and surface painting.

Terrain edits are stored on a 2 metre
grid over the generated landscape.

### Roads

Construct connected road segments.

Road editing supports surface selection,
width adjustment, snapping and grading.

Authored roads participate in the road
network used by gameplay systems.

## Architecture

| Component | Responsibility |
| --- | --- |
| CreatorController | Editing operations |
| CreatorTouchUI | Editor interaction |
| CreatorAssetRegistry | Placeable assets |
| CreatorSession | Edit history and saves |
| CreatorMapIO | Map serialization |
| TerrainEdits | Landscape modifications |
| VerdaRegion | Live regional world |

## Edit History

CreatorSession stores snapshots of
settlements and terrain modifications.

Undo history retains up to 16 edits.

A terrain brush stroke is treated
as a single undo operation.

New edits invalidate redo history.

## Autosave

Successful edits mark the world dirty.

Autosave runs after one second of
quiet time.

Failed saves retain edits in memory
and retry after five seconds.

Loading first attempts to preserve
pending unsaved changes.

## Save and Publish

SAVE writes the personal world map.

On desktop, F6 exports the world.

Export first saves the personal map,
then writes the export snapshot.

When a source checkout is detected,
the builder can also write:

    maps/verda_world.map

Publishing inside the builder does
not automatically commit to GitHub.

A developer must review, commit and
push the published map separately.

Runtime vehicles created by spawn
markers are excluded from the
published world snapshot.

## Desktop and Mobile

The builder provides desktop controls
and a touchscreen editing interface.

Consult the current source documentation
for platform-specific controls.

## Source References

- [Builder Guide](https://github.com/kayakcrasher/OUTLAND/blob/main/docs/creative-builder.md)
- [Creator Source](https://github.com/kayakcrasher/OUTLAND/tree/main/src/creator)
- [Creator Headers](https://github.com/kayakcrasher/OUTLAND/tree/main/include/outland/creator)
- [[World Architecture|World-Architecture]]
- [[Map Format and Loading|Map-Format-and-Loading]]
