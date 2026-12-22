# The Verda Popolo (our own hatchback)

**Status: implemented.** The game's everyday small car is now OUTLAND's own model.

## Why

The old hatchback was a downloaded model. Its licence covered use by whoever bought it and forbade
passing the file on, and its shape was a real maker's car. It had to go before the game is sold.

## What it is

- An original design made by a script, `tools/generate_hatchback_model.py`, from numbers in that file.
  No downloaded model, picture, maker's badge or maker's name went into it.
- A small, rounded people's car: arched cream roof, sloping back with a glass hatch, soft wings, round
  lamps, bright bumpers and Verda's green star on the grille.
- About 3,500 triangles in one draw call, with no texture. (The old one was 494 triangles and a texture;
  our other cars are 2,000 to 2,700.)
- The name "Verda Popolo" (*popolo*: the people) is a working name in the style of the other cars. It is
  set in `vehicle_manifest.tsv`, `tools/prepare_vehicle_assets.py` and `Autos.hpp`.

## What stayed the same

The id is still `hatchback`, so maps, saves and missions find it. Length, width, height, wheelbase, seat,
price, speed and handling are unchanged. The wheels sit 3.6 cm further in on each side (`track` 1.412 to 1.34).

## Files

- Added: `tools/generate_hatchback_model.py`, this note.
- Rewritten by the script: `assets/verda/vehicles/runtime/hatchback_body.glb` and `hatchback_preview.glb`.
- Removed: `assets/verda/vehicles/hatchback/` (the downloaded model and its licence).
- Shared: `CMakeLists.txt` (what the catalogue step depends on), `tools/prepare_vehicle_assets.py`,
  `vehicle_manifest.tsv`, `VehicleAssetCatalog.hpp` (generated), `Autos.hpp` (the name).

## Change it

Edit the numbers in the generator, then:

```sh
python3 tools/prepare_vehicle_assets.py
```

The test `outland_vehicle_asset_validation` fails if the models and the script disagree.

## Still open

- The downloaded file is still in the repository's history and in the published downloads up to 0.4.5.
