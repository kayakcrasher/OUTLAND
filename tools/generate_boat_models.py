#!/usr/bin/env python3
"""Generate the drivable boats (assets/verda/vehicles/runtime/boat_*.glb): a rowing boat, a motor
dinghy and a Suda Haveno trawler. Lofted hulls (Hull: a transom aft, a raked stem, the sheer
sweeping up to a flared bow), painted in bands like a real boat - a bottom under the waterline,
a white boot-top, the topsides, a band under the sheer - in the city kit's flat textures.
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


def lerp(a, b, t):
    return a + (b - a) * t


def rod(b, material, p0, p1, r):
    """A square spar from p0 to p1 (a mast, a boom, a stay)."""
    d = _unit(_sub(p1, p0))
    up = (0, 1, 0) if abs(d[1]) < .9 else (1, 0, 0)
    u = _unit(_cross(d, up))
    v = _unit(_cross(d, u))
    corners = []
    for su, sv in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        off = tuple((su * u[i] + sv * v[i]) * r for i in range(3))
        corners.append((tuple(p0[i] + off[i] for i in range(3)), tuple(p1[i] + off[i] for i in range(3))))
    for k in range(4):
        (a0, a1), (b0, b1) = corners[k], corners[(k + 1) % 4]
        mid = tuple((a0[i] + b0[i]) * .5 - p0[i] for i in range(3))
        face(b, material, [a0, a1, b1, b0], mid)


class Hull:
    """A lofted hull from the transom (t = 0, z = -L/2) to the stem (t = 1, z = +L/2): each
    section runs keel -> turn of the bilge -> waterline -> boot-top -> topsides -> sheer band ->
    sheer. The sheer sweeps up to a high bow, the bow flares (the sheer is drawn in later than the
    waterline), and the stem rakes forward. Painted in bands: the bottom under the waterline, a
    white boot-top, the topsides, a band under the sheer."""

    def __init__(self, length, beam, draft, freeboard, bow_rise, stern_rise=.1, transom=.8, fine=.5, rake=.5,
                 band=.22, stations=28):
        self.L, self.B, self.draft, self.fb = length, beam, draft, freeboard
        self.bow_rise, self.stern_rise, self.transom, self.fine, self.rake, self.band = bow_rise, stern_rise, transom, fine, rake, band
        self.stations = stations

    def _width(self, t, fine):
        bow = max(0.0, (t - (1 - fine)) / fine)
        stern = self.transom + (1 - self.transom) * min(1.0, t / .3) ** .7
        return self.B * .5 * stern * max(0.0, 1 - bow ** 1.8) ** .75

    def waterline(self, t):
        return self._width(t, self.fine)

    def sheer_width(self, t):
        return self._width(t, self.fine * .82)

    def keel(self, t):
        fore = max(0.0, (t - .7) / .3)
        return -self.draft * (1 - .8 * fore ** 2)

    def sheer(self, t):
        return self.fb + self.bow_rise * t ** 2.4 + self.stern_rise * (1 - t) ** 3

    def z(self, t, frac):
        """The station's z for a point `frac` of the way up from keel to sheer (the stem rakes)."""
        bow = max(0.0, (t - .78) / .22) ** 2
        return -self.L * .5 + self.L * t - self.rake * bow * (1 - frac)

    def section(self, t):
        """(x, y, material) up one side: keel to sheer."""
        k, sh = self.keel(t), self.sheer(t)
        ww, ws = self.waterline(t), self.sheer_width(t)
        pts = [(0.0, k), (ww * .55, k * .55), (ww * .88, k * .2), (ww, 0.0), (lerp(ww, ws, .08), .1),
               (lerp(ww, ws, .8), sh - self.band), (ws, sh)]
        out = []
        for x, y in pts:
            frac = (y - k) / max(.01, sh - k)
            out.append((x, y, self.z(t, frac)))
        return out

    BANDS = ("bottom", "bottom", "bottom", "boot", "paint", "band")

    def build(self, b, paint, band, bottom, boot="boot", inside=None):
        mats = {"bottom": bottom, "boot": boot, "paint": paint, "band": band}
        rows = [self.section(k / self.stations) for k in range(self.stations + 1)]
        for ra, rb in zip(rows, rows[1:]):
            for side in (-1, 1):
                for i in range(len(ra) - 1):
                    p = [(side * ra[i][0], ra[i][1], ra[i][2]), (side * rb[i][0], rb[i][1], rb[i][2]),
                         (side * rb[i + 1][0], rb[i + 1][1], rb[i + 1][2]), (side * ra[i + 1][0], ra[i + 1][1], ra[i + 1][2])]
                    m = mats[self.BANDS[i]]
                    face(b, m, p, (side, -.5 if i < 3 else .1, 0))
                    if inside and i >= 4:
                        face(b, inside, p, (-side, .1, 0))
        # The transom: strips across the stern between the two sides.
        r = rows[0]
        for i in range(len(r) - 1):
            m = mats[self.BANDS[i]]
            face(b, m, [(-r[i][0], r[i][1], r[i][2]), (r[i][0], r[i][1], r[i][2]), (r[i + 1][0], r[i + 1][1], r[i + 1][2]),
                        (-r[i + 1][0], r[i + 1][1], r[i + 1][2])], (0, 0, -1))
            if inside and i >= 4:
                face(b, inside, [(-r[i][0], r[i][1], r[i][2]), (r[i][0], r[i][1], r[i][2]), (r[i + 1][0], r[i + 1][1], r[i + 1][2]),
                                 (-r[i + 1][0], r[i + 1][1], r[i + 1][2])], (0, 0, 1))

    def at(self, z):
        """The sheer's half-width and height at z (and the keel's depth)."""
        t = min(1.0, max(0.0, (z + self.L * .5) / self.L))
        return self.sheer_width(t), self.sheer(t), self.keel(t)

    def cap(self, b, material, width=.08, steps=48):
        """The gunwale's cap rail along the sheer."""
        for k in range(steps):
            ta, tb = k / steps, (k + 1) / steps
            za, zb = self.z(ta, 1), self.z(tb, 1)
            wa, wb = self.sheer_width(ta), self.sheer_width(tb)
            sa, sb = self.sheer(ta), self.sheer(tb)
            for side in (-1, 1):
                face(b, material, [(side * (wa - width), sa + .05, za), (side * (wb - width), sb + .05, zb),
                                   (side * (wb + width * .6), sb + .05, zb), (side * (wa + width * .6), sa + .05, za)], (0, 1, 0))
                face(b, material, [(side * (wa + width * .6), sa + .05, za), (side * (wb + width * .6), sb + .05, zb),
                                   (side * (wb + width * .6), sb - .07, zb), (side * (wa + width * .6), sa - .07, za)], (side, 0, 0))

    def strake(self, b, material, y, steps=40):
        """A thin plank line along the topsides at height y (a clinker look, a rubbing strake)."""
        for k in range(steps):
            ta, tb = k / steps, (k + 1) / steps
            for side in (-1, 1):
                pa, pb = [], []
                for t, out in ((ta, pa), (tb, pb)):
                    sh = self.sheer(t)
                    if y > sh - .02:
                        break
                    f = max(0.0, min(1.0, y / max(.01, sh)))
                    w = lerp(self.waterline(t), self.sheer_width(t), f) + .015
                    zz = self.z(t, (y - self.keel(t)) / max(.01, sh - self.keel(t)))
                    out.extend([(side * w, y + .025, zz), (side * w, y - .025, zz)])
                if len(pa) == 2 and len(pb) == 2:
                    face(b, material, [pa[0], pb[0], pb[1], pa[1]], (side, 0, 0))

    def deck(self, b, material, below, steps=32):
        """A deck `below` the sheer, between the bulwarks."""
        for k in range(steps):
            ta, tb = k / steps, (k + 1) / steps
            za, zb = self.z(ta, 1), self.z(tb, 1)
            wa, wb = self.sheer_width(ta) - .06, self.sheer_width(tb) - .06
            ya, yb = self.sheer(ta) - below, self.sheer(tb) - below
            face(b, material, [(-wa, ya, za), (-wb, yb, zb), (wb, yb, zb), (wa, ya, za)], (0, 1, 0))


def thwart(b, material, z, hull, height, depth=.24):
    w, _, _ = hull.at(z)
    f = max(0.0, min(1.0, height / max(.01, hull.at(z)[1])))
    t = min(1.0, max(0.0, (z + hull.L * .5) / hull.L))
    w = lerp(hull.waterline(t), w, f) - .05
    b.solid((-w, height - .05, z - depth * .5), (w, height, z + depth * .5), material)


def materials(b, paint, band, bottom, seed=7):
    b.material("paint", flat(paint, 4, seed), 2, 2)
    b.material("band", flat(band, 3, seed + 1), 2, 2)
    b.material("bottom", flat(bottom, 3, seed + 2), 2, 2)
    b.material("boot", flat((238, 236, 228), 2, seed + 3), 2, 2)
    b.material("inside", flat((214, 208, 194), 3, seed + 4), 2, 2)
    b.material("wood", wood(), 1, 1)
    b.material("strake", flat((44, 40, 38), 2, seed + 5), 1, 1)
    b.material("steel", flat((96, 100, 106), 3, seed + 6), 1, 1)
    b.material("white", flat((240, 240, 236), 2, seed + 7), 1, 1)
    b.material("black", flat((30, 32, 34), 2, seed + 8), 1, 1)
    b.material("floor", flat((150, 118, 82), 6, seed + 9), 1, 1)
    b.material("red", flat((196, 42, 36), 3, seed + 10), 1, 1)
    b.material("glass", flat((44, 62, 80), 2, seed + 11), 1, 1)
    b.material("orange", flat((238, 120, 30), 2, seed + 12), 1, 1)


def rowing_boat():
    """A clinker rowing boat, 4.2 m: sea-blue planking with plank lines, a white sheer band and a
    varnished cap, a red bottom; three thwarts, bottom boards, oars shipped in the rowlocks."""
    b = Builder()
    materials(b, (40, 104, 150), (240, 238, 230), (160, 44, 36))
    hull = Hull(4.2, 1.6, .3, .42, .24, stern_rise=.06, transom=.62, fine=.5, rake=.25, band=.1, stations=24)
    hull.build(b, "paint", "band", "bottom", inside="inside")
    for y in (.12, .22, .32):
        hull.strake(b, "strake", y)
    hull.cap(b, "wood", .06)
    b.solid((-.42, -.16, -1.6), (.42, -.12, 1.2), "floor")                            # bottom boards
    for z, h in ((-1.55, .26), (-.2, .3), (.9, .32)):
        thwart(b, "wood", z, hull, h)
    for side in (-1, 1):                                                             # rowlocks and oars
        w, s, _ = hull.at(-.05)
        b.solid((side * w - .03, s, -.08), (side * w + .03, s + .12, .0), "steel")
        x = side * (w + .05)
        rod(b, "wood", (x, s + .1, 1.15), (x, s + .1, -1.55), .025)
        b.solid((x - .09, s + .07, -1.8), (x + .09, s + .13, -1.5), "wood")          # the blade
    b.solid((-.05, .6, 1.95), (.05, .68, 2.05), "steel")                              # the painter's ring
    return b


def motor_dinghy():
    """A motor dinghy, 4.8 m: a little workboat in the trawlers' colours - red topsides, a white
    sheer band, a dark bottom - with a varnished cap, a helm seat aft by the tiller of a grey
    outboard on the transom, a fore seat, a bow cleat and fenders."""
    b = Builder()
    materials(b, (190, 44, 38), (240, 238, 230), (52, 62, 66), seed=21)
    hull = Hull(4.3, 1.8, .32, .52, .3, stern_rise=.04, transom=.86, fine=.46, rake=.3, band=.14, stations=24)
    hull.build(b, "paint", "band", "bottom", inside="inside")
    hull.strake(b, "strake", .3)
    hull.cap(b, "wood", .07)
    b.solid((-.55, -.16, -1.9), (.55, -.12, 1.3), "floor")
    thwart(b, "wood", -1.5, hull, .36, .45)                                          # the helm seat
    thwart(b, "wood", .45, hull, .38)
    b.solid((-.06, .82, 1.85), (.06, .9, 2.0), "steel")                              # bow cleat
    for z in (-.8, .6):                                                              # fenders over the side
        for side in (-1, 1):
            w, s, _ = hull.at(z)
            b.ring("white", side * (w + .1), z, .09, .09, s - .55, s - .1, 8, True)
    # The outboard: a bracket on the transom, the leg into the water, the cowling, the tiller.
    z = -hull.L * .5
    b.solid((-.12, .2, z - .1), (.12, .5, z + .02), "black")
    b.solid((-.07, -.55, z - .28), (.07, .25, z - .14), "black")                     # leg
    b.solid((-.1, -.6, z - .4), (.1, -.5, z - .08), "black")                         # cavitation plate
    b.solid((-.18, .45, z - .5), (.18, .9, z - .05), "white")                        # cowling
    b.solid((-.19, .7, z - .51), (.19, .78, z - .04), "red")                         # its stripe
    b.solid((-.16, .88, z - .46), (.16, .95, z - .09), "black")
    rod(b, "black", (0, .64, z - .05), (0, .66, z + .6), .03)                         # tiller
    return b


def trawler():
    """A Suda Haveno trawler, 12.5 m, after the classic Mediterranean boat: red topsides under a
    white sheer band, a white boot-top and a dark bottom, the sheer sweeping up to a high flared
    bow. Bulwarks round a planked deck; the white wheelhouse aft of amidships with square windows
    and a red roof, a radar and a light; the mast forward with crosstrees, two outrigger booms
    raised in a V with their stays, a derrick; the gallows and net drum aft; fish boxes, a life
    ring, a buoy on the foredeck."""
    b = Builder()
    materials(b, (196, 40, 34), (244, 242, 236), (46, 54, 60), seed=31)
    b.material("net", flat((70, 96, 88), 10, 44), 1, 1)
    b.material("fishbox", flat((90, 140, 190), 4, 45), 1, 1)
    hull = Hull(12.5, 4.2, 1.5, 1.45, 1.05, stern_rise=.15, transom=.8, fine=.5, rake=1.1, band=.38, stations=32)
    hull.build(b, "paint", "band", "bottom", inside="white")
    hull.strake(b, "strake", .75)
    hull.cap(b, "red", .1)
    below = .7                                                                       # the bulwark over the deck
    hull.deck(b, "floor", below)
    deck = hull.at(0)[1] - below                                                     # amidships
    # Wheelhouse, aft of amidships: white, square windows round it, a red roof.
    hx, z0, z1, h = 1.25, -2.6, .4, 2.1
    b.solid((-hx, deck, z0), (hx, deck + h, z1), "white")
    for side in (-1, 1):
        for k in range(3):
            zz = z0 + .45 + k * .9
            b.solid((side * hx - .02, deck + 1.15, zz), (side * hx + .02, deck + 1.75, zz + .6), "glass")
    for k in range(4):
        xx = -hx + .2 + k * .6
        b.solid((xx, deck + 1.1, z1 - .02), (xx + .45, deck + 1.8, z1 + .02), "glass")     # the front windows
    b.solid((-.4, deck, z0 - .02), (.4, deck + 1.9, z0 + .02), "glass")             # the door aft
    b.solid((-hx - .15, deck + h, z0 - .15), (hx + .15, deck + h + .18, z1 + .25), "red")
    b.solid((-.6, deck + h + .18, -1.6), (.6, deck + h + .3, -.6), "white")         # the radar's plinth
    b.solid((-.55, deck + h + .45, -1.15), (.55, deck + h + .52, -1.05), "black")   # the radar
    rod(b, "steel", (0, deck + h + .3, -1.1), (0, deck + h + .45, -1.1), .04)
    rod(b, "steel", (.9, deck + h + .18, -.2), (.9, deck + h + 1.2, -.2), .03)       # a light mast
    b.solid((-.15 + hx, deck + 1.0, -1.4), (hx + .06, deck + 1.6, -.8), "orange")  # the life ring
    # The mast forward, crosstrees, and the booms.
    mz = 2.2
    m0, m1 = (0, deck, mz), (0, deck + 7.0, mz)
    rod(b, "white", m0, m1, .08)
    rod(b, "white", (-.9, deck + 5.4, mz), (.9, deck + 5.4, mz), .04)               # crosstrees
    rod(b, "white", (0, deck + 6.9, mz), (0, deck + 6.9, mz + .4), .03)
    for side in (-1, 1):
        w, s, _ = hull.at(mz)
        foot = (side * (w - .2), deck + .4, mz - .4)
        tip = (side * (w + 2.6), deck + 6.4, mz - 1.6)                              # the outrigger, raised
        rod(b, "white", foot, tip, .06)
        rod(b, "black", tip, (0, deck + 6.6, mz), .012)                              # its topping lift
        rod(b, "black", (side * (w - .1), s, mz + 2.8), (side * .9, deck + 5.4, mz), .012)   # shrouds
        rod(b, "black", (side * (w - .1), s, mz - 1.6), (side * .9, deck + 5.4, mz), .012)
    bz = hull.at(hull.L * .5 - .3)
    rod(b, "black", (0, bz[1] + .1, hull.L * .5 - .2), (0, deck + 6.9, mz), .012)    # the forestay
    rod(b, "white", (0, deck + 1.6, mz - .2), (0, deck + 4.6, mz - 3.2), .05)         # the derrick, aft over the deck
    # The gallows over the transom, the net drum, the fish boxes.
    gz = -hull.L * .5 + .9
    for side in (-1, 1):
        rod(b, "steel", (side * 1.4, deck, gz), (side * 1.4, deck + 3.0, gz), .08)
    rod(b, "steel", (-1.4, deck + 3.0, gz), (1.4, deck + 3.0, gz), .08)
    b.ring("net", 0, -4.1, .6, .6, deck + .2, deck + 1.3, 14, True)
    b.solid((-.7, deck, -4.3), (.7, deck + .2, -3.9), "steel")
    for k in range(3):
        b.solid((-1.3 + k * .9, deck, -3.3), (-.55 + k * .9, deck + .38, -2.8), "fishbox")
    b.ring("red", .9, 4.0, .28, .28, deck, deck + .5, 10, True)                     # a buoy on the foredeck
    b.ring("white", .9, 4.0, .29, .29, deck + .2, deck + .3, 10)
    rod(b, "black", (.9, deck + .5, 4.0), (.9, deck + 1.3, 4.0), .02)               # its flag pole
    b.solid((.9, deck + 1.05, 4.0), (1.25, deck + 1.3, 4.02), "black")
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
