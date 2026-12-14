# Map Format and Loading

OUTLAND uses a versioned text-based
world map format.

## Published World

The repository world map is:

    maps/verda_world.map

The local authored map is normally:

    ~/.local/share/outland/maps/verda_creator.map

Local maps are separate from the
published repository world.

OUTLAND_SAVE_DIR can override the
user storage root.

## Startup Map Priority

CreatorMapIO searches for maps in
the following order:

1. Writable user map.
2. Working directory verda_world.map.
3. Application directory verda_world.map.
4. Working directory verda_creator.map.
5. Application directory verda_creator.map.

The first existing regular file
is selected.

If no map is found, the runtime
initializes generated regional content.

## File Header

The map begins with a magic identifier
and a format version.

Example:

    OUTLAND_CREATOR_MAP 7
    GEOGRAPHY 1

The geography flag identifies the
coastal layout configuration.

## Format History

| Version | Feature |
| --- | --- |
| 3 | Additions-based maps |
| 4 | Full-world snapshots |
| 5 | Geography configuration |
| 6 | Vehicle state |
| 7 | Building purposes |
| 8 | Terrain edits |

At the December 2026 source audit,
the published world map uses V7.

The current serializer writes V8
and accepts versions 3 through 8.

## Serialization

CreatorMapIO writes map data with
floating-point precision preserved.

The writer uses a temporary file
before renaming it to the destination.

Published maps distinguish authored
world content from runtime vehicles
created through spawn markers.

## Development Rules

Do not change the map format without
reviewing existing loader compatibility.

Do not confuse local authored maps
with the published repository world.

Map format changes should include
serialization and loading tests.

Preserve existing world asset IDs
and established geographic canon.

## Source References

- [CreatorMapIO](https://github.com/kayakcrasher/OUTLAND/blob/main/src/creator/CreatorMapIO.cpp)
- [Published World Map](https://github.com/kayakcrasher/OUTLAND/blob/main/maps/verda_world.map)
- [World Architecture](World-Architecture)
