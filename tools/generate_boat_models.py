#!/usr/bin/env python3
"""Generate the drivable boats (assets/verda/vehicles/runtime/boat_*.glb): a rowing boat, a motor
dinghy and a Suda Haveno trawler. Lofted hulls (a transom aft, the stem drawn in to a point, the
sheer rising to the bow, a red bottom under the waterline), in the city kit's flat textures.
Each lies along +Z (bow forward), centred on the origin, the waterline at y = 0 - the game floats
that line on the sea and normalises the length to the vehicle manifest's.

    python3 tools/generate_boat_models.py            # write the models
    python3 tools/generate_boat_models.py --check    # fail if the committed models are stale
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_city_kit import Builder, flat, wood  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/verda/vehicles/runtime"


def _sub(a, b):
    return tuple(a[i] - b[i] for i in range(3))


def _cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _unit(v):
    n = math.sqrt(sum(c * c for c in v)) or 1
    return tuple(c / n for c in v)


def face(b, material, pts, outward=None, both=False):
    """A quad (or a triangle: give three points) facing `outward` (the winding is put right for
    it); `both` adds the back face too (a thin open hull is seen from inside)."""
    if len(pts) == 3:
        pts = [pts[0], pts[1], pts[2], pts[2]]
    n = _unit(_cross(_sub(pts[1], pts[0]), _sub(pts[2], pts[0])))
    if n == (0, 0, 0) or not any(n):
        n = _unit(_cross(_sub(pts[2], pts[0]), _sub(pts[3], pts[0])))
    if outward is not None and sum(n[i] * outward[i] for i in range(3)) < 0:
        pts = [pts[0], pts[3], pts[2], pts[1]]
        n = tuple(-c for c in n)
    tu, tv = b.materials[material][1], b.materials[material][2]
    # UVs from the two longest axes of the face.
    axes = sorted(range(3), key=lambda i: abs(n[i]))[:2]
    uvs = [(p[axes[0]] / tu, p[axes[1]] / tv) for p in pts]
    b.raw(material, list(pts), n, uvs)
    if both:
        back = [pts[0], pts[3], pts[2], pts[1]]
        b.raw(material, back, tuple(-c for c in n), [uvs[0], uvs[3], uvs[2], uvs[1]])


def loft_hull(b, length, beam, draft, freeboard, paint, bottom="antifoul", open_boat=True, stations=12, sheer_rise=.25,
              transom=.78, fine=.45):
    """The hull: stations from the transom (z = -L/2) to the stem (+L/2). Each station's half
    section runs keel -> chine (at the waterline) -> gunwale. Returns the gunwale's half-width and
    height at a z (for fitting seats and decks)."""
    def half_width(t):
        # Full over the after part, drawn in to the stem over the fore `fine` of her length.
        bow = max(0.0, (t - (1 - fine)) / fine)
        stern = transom + (1 - transom) * min(1.0, t / .25)
        return beam * .5 * stern * (1 - bow ** 1.7)

    def keel(t):
        bow = max(0.0, (t - .72) / .28)
        return -draft * (1 - bow ** 2 * .85)

    def sheer(t):
        return freeboard + sheer_rise * t * t

    rows = []
    for k in range(stations + 1):
        t = k / stations
        z = -length * .5 + length * t
        w = half_width(t)
        rows.append((z, w, keel(t), sheer(t)))
    for (za, wa, ka, sa), (zb, wb, kb, sb) in zip(rows, rows[1:]):
        for side in (-1, 1):
            chine_a, chine_b = (side * wa * .82, 0.0, za), (side * wb * .82, 0.0, zb)
            keel_a, keel_b = (0.0, ka, za), (0.0, kb, zb)
            top_a, top_b = (side * wa, sa, za), (side * wb, sb, zb)
            face(b, bottom, [keel_a, keel_b, chine_b, chine_a], (side, -.6, 0), both=open_boat)
            face(b, paint, [chine_a, chine_b, top_b, top_a], (side, .2, 0), both=open_boat)
    # The transom: a flat board across the stern.
    z, w, k, s = rows[0]
    for side in (-1, 1):
        face(b, bottom, [(0, k, z), (side * w * .82, 0, z), (0, 0, z)], (0, 0, -1), both=open_boat)
        face(b, paint, [(0, 0, z), (side * w * .82, 0, z), (side * w, s, z), (0, s, z)], (0, 0, -1), both=open_boat)

    def at(zq):
        t = min(1.0, max(0.0, (zq + length * .5) / length))
        return half_width(t), sheer(t), keel(t)
    return at


def gunwale(b, material, length, at, width=.07, stations=24):
    """A rubbing strake along the top of the topsides."""
    for k in range(stations):
        za, zb = -length * .5 + length * k / stations, -length * .5 + length * (k + 1) / stations
        wa, sa, _ = at(za)
        wb, sb, _ = at(zb)
        for side in (-1, 1):
            face(b, material, [(side * wa, sa, za), (side * wb, sb, zb), (side * (wb + width), sb - .06, zb), (side * (wa + width), sa - .06, za)], (side, .3, 0))
            face(b, material, [(side * (wa - .04), sa + .02, za), (side * (wb - .04), sb + .02, zb), (side * (wb + width), sb + .02, zb), (side * (wa + width), sa + .02, za)], (0, 1, 0))


def thwart(b, material, z, at, height, depth=.24):
    w, _, _ = at(z)
    b.solid((-w + .04, height - .04, z - depth * .5), (w - .04, height, z + depth * .5), material)


def materials(b, paint_name, paint):
    b.material(paint_name, flat(paint, 4, 7), 2, 2)
    b.material("antifoul", flat((150, 40, 32), 3, 8), 2, 2)
    b.material("wood", wood(), 1, 1)
    b.material("strake", flat((236, 234, 226), 2, 9), 1, 1)
    b.material("steel", flat((96, 100, 106), 3, 10), 1, 1)
    b.material("black", flat((30, 32, 34), 2, 11), 1, 1)
    b.material("floor", flat((120, 98, 72), 6, 12), 1, 1)


def rowing_boat():
    """A clinker-looking rowing boat, 4.2 m: white, a red bottom, three thwarts, oars in the
    rowlocks (shipped along the gunwales when nobody rows)."""
    b = Builder()
    materials(b, "white", (232, 230, 222))
    length, beam = 4.2, 1.55
    at = loft_hull(b, length, beam, .3, .42, "white", sheer_rise=.18, transom=.7)
    gunwale(b, "wood", length, at)
    b.solid((-.45, -.12, -1.6), (.45, -.08, 1.2), "floor")                           # bottom boards
    for z, h in ((-1.55, .28), (-.2, .3), (.9, .32)):
        thwart(b, "wood", z, at, h)
    for side in (-1, 1):                                                             # rowlocks and oars
        w, s, _ = at(-.05)
        b.solid((side * w - .03, s, -.08), (side * w + .03, s + .12, .0), "steel")
        x = side * (w + .05)
        b.solid((x - .03, s + .08, -1.6), (x + .03, s + .13, 1.15), "wood")
        b.solid((x - .09, s + .07, -1.75), (x + .09, s + .14, -1.45), "wood")    # the blade
    return b


def motor_dinghy():
    """A motor dinghy, 4.6 m: Verda green, a red bottom, a seat aft by the tiller of a grey
    outboard on the transom, a fore seat and a bow cleat."""
    b = Builder()
    materials(b, "green", (0, 120, 60))
    length, beam = 4.3, 1.75
    at = loft_hull(b, length, beam, .32, .5, "green", sheer_rise=.22, transom=.86, fine=.4)
    gunwale(b, "strake", length, at)
    b.solid((-.55, -.12, -1.9), (.55, -.08, 1.3), "floor")
    thwart(b, "wood", -1.5, at, .34, .4)                                             # the helm seat
    thwart(b, "wood", .5, at, .36)
    b.solid((-.06, .62, 1.75), (.06, .7, 1.95), "steel")                             # bow cleat
    # The outboard: a bracket on the transom, the leg into the water, the cowling, the tiller.
    z = -length * .5
    b.solid((-.12, .2, z - .1), (.12, .5, z + .02), "black")
    b.solid((-.07, -.55, z - .28), (.07, .25, z - .14), "black")                     # leg
    b.solid((-.1, -.6, z - .4), (.1, -.5, z - .08), "black")                         # cavitation plate
    b.solid((-.18, .45, z - .5), (.18, .9, z - .05), "steel")                        # cowling
    b.solid((-.16, .88, z - .46), (.16, .95, z - .09), "black")
    b.solid((-.03, .62, z - .05), (.03, .67, z + .55), "black")                      # tiller
    return b


def trawler():
    """A Suda Haveno trawler, 12.5 m: a decked hull (blue, a red bottom, a white strake), the
    wheelhouse forward with its windows, a mast, the gantry and net drum aft, fish boxes, the
    outriggers raised."""
    b = Builder()
    materials(b, "blue", (44, 84, 132))
    b.material("glass", flat((50, 70, 88), 2, 13), 1, 1)
    b.material("net", flat((70, 96, 88), 10, 14), 1, 1)
    b.material("fishbox", flat((214, 110, 40), 4, 15), 1, 1)
    b.material("house", flat((228, 228, 222), 2, 16), 2, 2)
    length, beam = 12.5, 4.2
    at = loft_hull(b, length, beam, 1.5, 1.4, "blue", open_boat=False, stations=16, sheer_rise=.6, transom=.84, fine=.42)
    gunwale(b, "strake", length, at, .09, 32)
    # The deck: strips between the topsides.
    steps = 24
    for k in range(steps):
        za, zb = -length * .5 + length * k / steps, -length * .5 + length * (k + 1) / steps
        wa, sa, _ = at(za)
        wb, sb, _ = at(zb)
        face(b, "floor", [(-wa, sa - .25, za), (-wb, sb - .25, zb), (wb, sb - .25, zb), (wa, sa - .25, za)], (0, 1, 0))
    deck = 1.15
    # Wheelhouse, forward of amidships.
    b.box((-1.3, deck, .4), (1.3, deck + 2.3, 3.2), {s: "house" for s in ('+x', '-x', '+z', '-z')})
    b.solid((-1.4, deck + 2.3, .3), (1.4, deck + 2.45, 3.3), "antifoul")
    for x0, x1, z0, z1 in ((-1.32, 1.32, 3.18, 3.22), (-1.32, 1.32, .38, .42)):
        b.solid((x0 + .2, deck + 1.4, z0), (x1 - .2, deck + 2.0, z1), "glass")
    for side in (-1, 1):
        b.solid((side * 1.3 - .02, deck + 1.4, .8), (side * 1.3 + .02, deck + 2.0, 2.8), "glass")
    b.solid((-.08, deck + 2.45, 1.7), (.08, deck + 6.2, 1.86), "steel")             # mast
    b.solid((-.6, deck + 5.2, 1.72), (.6, deck + 5.3, 1.84), "steel")               # yard
    # The gantry, net drum and fish boxes aft.
    for side in (-1, 1):
        b.solid((side * 1.55 - .1, deck, -5.6), (side * 1.55 + .1, deck + 3.4, -5.4), "steel")
        b.solid((side * 1.85 - .08, deck + .3, -.4), (side * 1.85 + .08, deck + 6.0, -.24), "steel")   # outriggers, up
    b.solid((-1.65, deck + 3.2, -5.6), (1.65, deck + 3.4, -5.4), "steel")
    b.ring("net", 0, -4.3, .55, .55, deck, deck + 1.1, 12, True)
    for k in range(3):
        b.solid((-1.3 + k * .9, deck, -2.6), (-.55 + k * .9, deck + .4, -1.9), "fishbox")
    return b


MODELS = {
    "boat_rowing": rowing_boat,
    "boat_dinghy": motor_dinghy,
    "boat_trawler": trawler,
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="fail if the committed models are stale")
    args = parser.parse_args()
    stale = []
    for name, make in MODELS.items():
        blob = make().glb(name)
        path = OUT / f"{name}.glb"
        if args.check:
            if not path.exists() or path.read_bytes() != blob:
                stale.append(path)
        else:
            path.write_bytes(blob)
    if stale:
        print("stale boat models (run tools/generate_boat_models.py):", *stale, sep="\n  ")
        return 1
    print("boat models", "up to date" if args.check else "written")
    return 0


if __name__ == "__main__":
    sys.exit(main())
