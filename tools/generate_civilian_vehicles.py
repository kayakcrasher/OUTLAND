#!/usr/bin/env python3
"""Generate wagon, muscle, van, flatbed bodywork. Pass --check to verify committed assets."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_truck_model import glb
from vehicle_coachwork import body

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/verda/vehicles/runtime"


def wagon():
    return glb(body("wagon"), "verda_familio", True)


def muscle():
    return glb(body("muscle"), "verda_tempesto", True)


def van():
    return glb(body("van"), "verda_furgono", True)


def flatbed():
    return glb(body("flatbed"), "verda_platformo", True)


MODELS = {"wagon": wagon, "muscle": muscle, "van": van, "flatbed": flatbed}

if __name__ == "__main__":
    stale = []
    for ident, build in MODELS.items():
        path = OUT / f"{ident}_body.glb"
        data = build()
        if "--check" in sys.argv:
            if not path.exists() or path.read_bytes() != data:
                stale.append(path.name)
        else:
            path.write_bytes(data)
            print(f"wrote {path.relative_to(ROOT)}: {len(data)} bytes")
    if stale:
        raise SystemExit("Stale models: " + ", ".join(stale) + f" - run {Path(__file__).name}")
