#!/usr/bin/env python3
"""Generate Verda's pickup truck (assets/verda/vehicles/runtime/truck_body.glb, truck_wheel.glb).

The shaped body and the wheel share the runtime vertex-colour format.
The wheel is a 1 m tyre and hub (scaled to the manifest's radius by the game) with its tread on
Y = 0 and the axle along X.

    python3 tools/generate_truck_model.py            # write the models
    python3 tools/generate_truck_model.py --check    # fail if the committed models are stale
"""
import json
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from vehicle_coachwork import body

ROOT = Path(__file__).resolve().parents[1]
BODY = ROOT / "assets/verda/vehicles/runtime/truck_body.glb"
WHEEL = ROOT / "assets/verda/vehicles/runtime/truck_wheel.glb"


def wheel(classic=False):
    """A 1 m tyre (x -0.25..0.25) with a hub, tread at y = 0, axle along X through y = 0.5."""
    positions, normals, colours, indices = [], [], [], []
    segments = 32 if classic else 24

    def ring(radius, x, colour, outward):
        start = len(positions)
        for i in range(segments):
            a = 2 * math.pi * i / segments
            positions.append((x, .5 + radius * math.cos(a), radius * math.sin(a)))
            normals.append((0, math.cos(a), math.sin(a)) if outward else (1 if x > 0 else -1, 0, 0))
            colours.append(colour + (255,))
        return start

    def strip(a, b):
        for i in range(segments):
            j = (i + 1) % segments
            indices.extend([a + i, b + i, b + j, a + i, b + j, a + j])

    tyre = (26, 26, 28)
    # Separate vertices at material boundaries keep rubber off the alloy face.
    alloy, lip, recess = (165, 174, 181), (216, 222, 226), (39, 43, 48)
    strip(ring(.5, .20, tyre, True), ring(.5, -.20, tyre, True))
    for sign in (-1, 1):
        def band(r0, x0, c0, r1, x1, c1):
            a, b = ring(r0, sign*x0, c0, False), ring(r1, sign*x1, c1, False)
            strip(b, a) if sign > 0 else strip(a, b)
        band(.5, .20, tyre, .465, .245, (47, 48, 51))
        band(.465, .245, (47, 48, 51), .335, .25, tyre)
        band(.335, .25, lip, .292, .253, alloy)
        band(.292, .253, recess, .105, .246, recess)
        if classic:
            # Recessed steel rim and a convex chrome hubcap on the compact and city bus.
            band(.29, .255, lip, .24, .253, alloy)
            band(.24, .253, alloy, .20, .261, (94, 104, 121))
            band(.20, .261, lip, .16, .280, alloy)
            band(.16, .280, alloy, .075, .292, lip)
            cap = ring(.075, sign*.292, lip, False)
            centre = len(positions)
            positions.append((sign*.296, .5, 0))
            normals.append((sign, 0, 0))
            colours.append(alloy + (255,))
            for i in range(segments):
                a, b = cap+i, cap+(i+1)%segments
                indices.extend([centre, a, b] if sign > 0 else [centre, b, a])
            continue
        # Six tapered spokes, a dark centre boss and a bright axle cap.
        inner = ring(.095, sign*.255, alloy, False)
        outer = ring(.30, sign*.255, lip, False)
        for i in range(0, segments, 4):
            a, b = (inner, outer) if sign > 0 else (outer, inner)
            indices.extend([a+i, b+i, b+i+1, a+i, b+i+1, a+i+1])
        band(.115, .257, alloy, .078, .258, (86, 93, 104))
        cap = ring(.078, sign*.258, lip, False)
        centre = len(positions)
        positions.append((sign*.26, .5, 0))
        normals.append((sign, 0, 0))
        colours.append(alloy + (255,))
        for i in range(segments):
            a, b = cap+i, cap+(i+1)%segments
            indices.extend([centre, a, b] if sign > 0 else [centre, b, a])
    if classic:
        positions = [(x*.74, y, z) for x, y, z in positions]
    return positions, normals, colours, indices


def glb(mesh_data, name, blend):
    positions, normals, colours, indices = mesh_data
    blob = bytearray()

    def view(data, target):
        while len(blob) % 4:
            blob.append(0)
        offset = len(blob)
        blob.extend(data)
        return {"buffer": 0, "byteOffset": offset, "byteLength": len(data), "target": target}

    views = [view(b"".join(struct.pack("<3f", *p) for p in positions), 34962),
             view(b"".join(struct.pack("<3f", *n) for n in normals), 34962),
             view(b"".join(struct.pack("<4B", *c) for c in colours), 34962),
             view(b"".join(struct.pack("<H", i) for i in indices), 34963)]
    lo = [min(p[i] for p in positions) for i in range(3)]
    hi = [max(p[i] for p in positions) for i in range(3)]
    material = {"name": name + "_paint", "pbrMetallicRoughness": {"baseColorFactor": [1, 1, 1, 1], "metallicFactor": 0, "roughnessFactor": 1}}
    if blend:
        material["alphaMode"] = "BLEND"
    document = {
        "asset": {"version": "2.0", "generator": "OUTLAND tools/generate_truck_model.py"},
        "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": name}],
        "meshes": [{"name": name, "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "COLOR_0": 2}, "indices": 3, "material": 0}]}],
        "materials": [material],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": len(positions), "type": "VEC3", "min": lo, "max": hi},
            {"bufferView": 1, "componentType": 5126, "count": len(normals), "type": "VEC3"},
            {"bufferView": 2, "componentType": 5121, "normalized": True, "count": len(colours), "type": "VEC4"},
            {"bufferView": 3, "componentType": 5123, "count": len(indices), "type": "SCALAR"},
        ],
        "bufferViews": views,
        "buffers": [{"byteLength": len(blob)}],
    }
    text = json.dumps(document, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    blob += b"\0" * (-len(blob) % 4)
    out = struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(text) + 8 + len(blob))
    out += struct.pack("<II", len(text), 0x4E4F534A) + text
    out += struct.pack("<II", len(blob), 0x004E4942) + bytes(blob)
    return out


if __name__ == "__main__":
    outputs = {BODY: glb(body("truck"), "verda_pickup", True), WHEEL: glb(wheel(), "verda_pickup_wheel", False)}
    for path, data in outputs.items():
        if "--check" in sys.argv:
            if not path.exists() or path.read_bytes() != data:
                raise SystemExit(f"Stale truck model {path.name}: run {Path(__file__).name}")
        else:
            path.write_bytes(data)
            print(f"wrote {path.relative_to(ROOT)}: {len(data)} bytes")
