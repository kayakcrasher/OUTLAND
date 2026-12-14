# Asset Pipeline

OUTLAND separates authoring resources,
production assets, creator metadata
and runtime model loading.

## Production Assets

Production resources are stored under:

    assets/

Supported model formats used by the
project include GLB, glTF and OBJ.

Source modeling files are distinct
from production runtime resources.

Offline conversion and generation tools
are maintained under tools/.

## Creator Asset Registry

CreatorAssetRegistry defines the
assets available for world placement.

Each definition can contain:

- Stable asset ID
- Display name
- Category
- Model path
- Thumbnail path
- Placement footprint
- Placement rules
- Default scale
- Search tags

Procedural assets may have an empty
model path.

## Asset Categories

- Buildings
- Building parts
- Nature
- Roads
- Props
- Vehicles
- Gameplay

Specialized catalogs register urban,
industrial, residential, character,
transit, furniture and other assets.

## Adding New Assets

1. Prepare the production model.
2. Verify geometry and textures.
3. Place resources under assets/.
4. Register a stable asset ID.
5. Define footprint and placement rules.
6. Validate catalog and resource paths.
7. Test placement in Creative Builder.
8. Test persistence and runtime loading.

Preserve existing IDs when updating
models referenced by published maps.

## Runtime Model Cache

ModelCache loads and retains models
using a bounded cache.

It resolves packaged and local paths.

Per-frame loading budgets can defer
new model loads.

When capacity is reached, the least
recently used model is evicted.

Model geometry is normalized around
a ground-centered origin.

The cache releases model textures,
animation resources and models when
entries are removed.

## Runtime Packaging

tools/stage_runtime_assets.py stages
production resources for Android and
web runtime packages.

The staging process:

- Collects supported runtime files.
- Excludes source and staging folders.
- Preserves relative resource paths.
- Generates a SHA-256 package version.
- Writes runtime.manifest.
- Writes runtime-report.json.

The report records package version,
file count and total source bytes.

## Developer Rules

Do not register assets by scattering
individual filenames throughout
Renderer.cpp.

Use existing catalogs and registries.

Do not rename stable asset IDs without
reviewing existing map references.

Validate new assets on target devices.

## Source References

- [Asset Source](https://github.com/kayakcrasher/OUTLAND/tree/main/src/assets)
- [Creator Catalogs](https://github.com/kayakcrasher/OUTLAND/tree/main/include/outland/creator)
- [Asset Tools](https://github.com/kayakcrasher/OUTLAND/tree/main/tools)
- [Runtime Staging](https://github.com/kayakcrasher/OUTLAND/blob/main/tools/stage_runtime_assets.py)
- [[Creative Builder|Creative-Builder]]
