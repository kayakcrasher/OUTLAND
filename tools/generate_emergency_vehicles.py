#!/usr/bin/env python3
"""Generate police, interceptor, highway_patrol, ambulance bodywork. Pass --check to verify committed assets."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_truck_model import glb
from vehicle_coachwork import body

ROOT = Path(__file__).resolve().parents[1]
POLICE = ROOT / "assets/verda/vehicles/runtime/police_body.glb"
AMBULANCE = ROOT / "assets/verda/vehicles/runtime/ambulance_body.glb"
INTERCEPTOR = ROOT / "assets/verda/vehicles/runtime/interceptor_body.glb"
HIGHWAY = ROOT / "assets/verda/vehicles/runtime/highway_patrol_body.glb"


def police():
    return glb(body("police"), "verda_police_car", True)


def interceptor():
    return glb(body("interceptor"), "verda_police_interceptor", True)


def highway():
    return glb(body("highway_patrol"), "verda_highway_patrol", True)


def ambulance():
    return glb(body("ambulance"), "verda_ambulance", True)


if __name__ == "__main__":
    outputs = {POLICE: police(), AMBULANCE: ambulance(), INTERCEPTOR: interceptor(), HIGHWAY: highway()}
    for path, data in outputs.items():
        if "--check" in sys.argv:
            if not path.exists() or path.read_bytes() != data:
                raise SystemExit(f"Stale emergency vehicle model {path.name}: run {Path(__file__).name}")
        else:
            path.write_bytes(data)
            print(f"wrote {path.relative_to(ROOT)}: {len(data)} bytes")
