#!/usr/bin/env python3
"""Generate green_hand_gt bodywork. Pass --check to verify committed assets."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_truck_model import glb
from vehicle_coachwork import body

ROOT = Path(__file__).resolve().parents[1]
BODY = ROOT / "assets/verda/vehicles/runtime/green_hand_gt_body.glb"


def build():
    return glb(body("green_hand_gt"), "verda_mano_gt", True)


if __name__ == "__main__":
    data = build()
    if "--check" in sys.argv:
        if not BODY.exists() or BODY.read_bytes() != data:
            raise SystemExit(f"Stale model {BODY.name}: run {Path(__file__).name}")
    else:
        BODY.write_bytes(data)
        print(f"wrote {BODY.relative_to(ROOT)}: {len(data)} bytes")
