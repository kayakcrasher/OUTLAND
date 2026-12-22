#!/usr/bin/env python3
"""Write our own hatchback's parts and maintain the TSV/Creator catalog.

Existing TSV tuning and manually added variants are preserved. Newly supplied GGBot
GLBs get initial approximate tuning which must be verified on device.
"""
import argparse
import csv
import hashlib
import json
import math
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIELDS = """id name body wheel length width height wheel_radius front_z rear_z track
acceleration brake reverse drag top_speed steer health engine_health tire_health fuel
seat_x seat_y seat_z exit_x exit_z camera_distance camera_height max_slope body_offset""".split()


def generate(check=False):
    import generate_hatchback_model as popolo
    from generate_truck_model import glb as vehicle_glb, wheel
    classic_wheel = vehicle_glb(wheel(classic=True), "classic_wheel", False)
    rows = [["hatchback", "Verda Popolo", "assets/verda/vehicles/runtime/hatchback_body.glb",
             "assets/verda/vehicles/runtime/hatchback_wheel.glb", 4.2, 1.64, 1.58, .352,
             1.356, -1.126, 1.34, 7.5, 14, 8, .45, 36, 32, 100, 100, 100, 1,
             -.35, 1.05, .1, 1.65, 0, 6.5, 3, 28, .255]]
    ggbot = ROOT / "assets/verda/vehicles/ggbot"
    models = sorted(ggbot.rglob("*.glb"))
    wheels = [path for path in models if any(word in path.stem.lower()
              for word in ("wheel", "tire", "tyre"))]
    for path in models:
        if path in wheels:
            continue
        relative = path.relative_to(ggbot).with_suffix("").as_posix()
        ident = "ggbot_" + re.sub("[^a-z0-9]+", "_", relative.lower()).strip("_")
        if len(ident) > 80:
            ident = ident[:70] + "_" + hashlib.sha256(relative.encode()).hexdigest()[:8]
        rows.append([ident, path.stem, path.relative_to(ROOT).as_posix(),
                     wheels[0].relative_to(ROOT).as_posix() if wheels else "",
                     4.5, 1.8, 1.6, .35, 1.3, -1.3, 1.5, 6.5, 13, 7, .5, 33, 30,
                     100, 100, 100, 1, -.4, 1.1, 0, 1.8, 0, 7, 3.2, 25, .25])
    manifest = ROOT / "assets/verda/vehicles/vehicle_manifest.tsv"
    if manifest.exists():
        with manifest.open(newline="") as stream:
            existing = list(csv.reader(stream, delimiter="\t"))
        if not existing or existing[0] != FIELDS:
            raise ValueError("Unexpected vehicle manifest schema; existing data was preserved")
        overrides = {}
        for row in existing[1:]:
            if len(row) != len(FIELDS) or row[0] in overrides:
                raise ValueError("Invalid or duplicate vehicle manifest row")
            if not all(math.isfinite(float(value)) for value in row[4:]):
                raise ValueError("Non-finite vehicle tuning")
            overrides[row[0]] = row
        rows = [overrides.pop(str(row[0]), row) for row in rows]
        rows.extend(overrides.values())  # Explicit, data-driven variants are valid definitions too.
    for row in rows:
        for asset in row[2:4]:
            if asset and (not str(asset).startswith("assets/verda/vehicles/") or ".." in asset):
                raise ValueError(f"Invalid vehicle asset path: {asset}")
    hatchback = next(row for row in rows if row[0] == "hatchback")
    sizes = dict(zip(FIELDS, hatchback))
    catalog = ["#pragma once", "#ifdef OUTLAND_DEV_TOOLS",
               '#include "outland/creator/CreatorAssetRegistry.hpp"',
               "namespace outland::creator {",
               "inline void register_vehicle_assets(CreatorAssetRegistry& registry) {"]
    for row in rows:
        ident, name, model, _, length, width, height = row[:7]
        if ident == "hatchback":
            model = "assets/verda/vehicles/runtime/hatchback_preview.glb"
        footprint = ",".join(f"{float(value)}F" for value in (width, length, height))
        catalog.append('(void)registry.add({.id=' + json.dumps("vehicle_" + ident)
                       + ',.name=' + json.dumps(name)
                       + ',.category=CreatorAssetCategory::Vehicle,.model_path=' + json.dumps(model)
                       + ',.thumbnail_path="",.footprint={' + footprint
                       + '},.placement={},.default_scale=1,.tags={"vehicles","vehicle_definition:'
                       + ident + '"}});')
    catalog.extend(["}", "}", "#endif"])
    outputs = {
        "assets/verda/vehicles/runtime/hatchback_body.glb": popolo.build(sizes),
        "assets/verda/vehicles/runtime/hatchback_wheel.glb": classic_wheel,
        "assets/verda/vehicles/runtime/hatchback_preview.glb": popolo.preview(sizes),
        "assets/verda/vehicles/vehicle_manifest.tsv": ("\t".join(FIELDS) + "\n" + "\n".join(
            "\t".join(map(str, row)) for row in rows) + "\n").encode(),
        "include/outland/creator/VehicleAssetCatalog.hpp": ("\n".join(catalog) + "\n").encode(),
    }
    stale = []
    for relative, data in outputs.items():
        path = ROOT / relative
        if check:
            if not path.exists() or path.read_bytes() != data:
                stale.append(relative)
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    if stale:
        raise SystemExit("Stale derived vehicle data: " + ", ".join(stale))
    print(f"Vehicle catalog: {len(rows)} definitions; committed GGBot bodies: {len(models)-len(wheels)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    generate(parser.parse_args().check)
