#!/usr/bin/env python3
"""Generate shore fishing's models (assets/verda/fishing/): the four fish of Verda's shore (skombro,
haringo, moruo, angilo), low-poly PSX style - a lofted body in a few rings, dark back and pale belly,
fins and a forked or rounded tail - and the tackle: the rod (with its reel), a bait tin and a cool
box. Vertex colours, metres. Fish lie along +Z (head forward), the rod from its butt at the origin
along +Z. In the hands the game draws the rod and line itself (it bends); these are the pickups,
the shop shelf and the fish held up when landed.

    python3 tools/generate_fishing_models.py            # write the models
    python3 tools/generate_fishing_models.py --check    # fail if the committed models are stale
"""
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import generate_truck_model as truck  # noqa: E402  (glb writer)
from generate_sight_models import Mesh  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/verda/fishing"


def mix(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3)) + (255,)


def tri(m, a, b, c, colour, both=True):
    """One flat triangle (both sides: fins are paper thin)."""
    ux, uy, uz = (b[i] - a[i] for i in range(3))
    vx, vy, vz = (c[i] - a[i] for i in range(3))
    n = (uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx)
    length = math.sqrt(sum(v * v for v in n)) or 1
    n = tuple(v / length for v in n)
    for corners, normal in (((a, b, c), n), ((a, c, b), tuple(-v for v in n))) if both else (((a, b, c), n),):
        base = len(m.positions)
        m.positions.extend(corners)
        m.normals.extend([normal] * 3)
        m.colours.extend([colour] * 3)
        m.indices.extend([base, base + 1, base + 2])


def fish(length, profile, back, belly, fin, pattern=None, tail="fork", sides=8, dorsal=(.35, .6), seed=1):
    """A fish `length` long along +Z (the tail's tip at z = 0, the nose at z = length), centred on
    y = 0. profile: [(t, half width, half height)] from the tail (t = 0) to the nose (t = 1).
    pattern(t, angle) -> 0..1 darkens the back (stripes, speckles)."""
    m = Mesh()
    rings = []
    for t, hw, hh in profile:
        z = t * length
        ring = []
        for i in range(sides):
            a = 2 * math.pi * i / sides
            x, y = math.cos(a) * hw * length, math.sin(a) * hh * length
            ring.append(((x, y, z), (math.cos(a) * hh, math.sin(a) * hw, 0)))
        rings.append((t, ring))
    for (t0, r0), (t1, r1) in zip(rings, rings[1:]):
        for i in range(sides):
            j = (i + 1) % sides
            base = len(m.positions)
            for t, (p, n) in ((t0, r0[i]), (t0, r0[j]), (t1, r1[j]), (t1, r1[i])):
                ln = math.sqrt(sum(v * v for v in n)) or 1
                m.positions.append(p)
                m.normals.append(tuple(v / ln for v in n))
                up = max(0.0, min(1.0, .5 + p[1] / (2 * max(1e-6, max(hh for _, _, hh in profile) * length))))
                colour = mix(belly, back, up ** 1.6)
                if pattern and up > .55:
                    colour = mix(colour, (20, 24, 28), pattern(t, math.atan2(p[1], p[0])) * .7)
                m.colours.append(colour)
            m.indices.extend([base, base + 2, base + 1, base, base + 3, base + 2])
    # The nose: a cap.
    t_end, last = rings[-1]
    tip = (0, 0, length * 1.03)
    for i in range(sides):
        j = (i + 1) % sides
        tri(m, last[i][0], tip, last[j][0], mix(belly, back, .6), both=False)
    # The eye, a dark dot each side.
    for side in (-1, 1):
        t, hw, hh = profile[-2]
        e = (side * hw * length * 1.02, hh * length * .35, t * length + .02 * length)
        m.box(e[0] - .006, e[0] + .006, e[1] - .006, e[1] + .006, e[2] - .006, e[2] + .006, (18, 18, 20, 255))
    # The tail: forked (mackerel, herring), square-ish (cod), or a long fin round the tip (eel).
    _, hw0, hh0 = profile[0]
    root_hi, root_lo = (0, hh0 * length, 0), (0, -hh0 * length, 0)
    if tail == "fork":
        tri(m, root_hi, (0, .16 * length, -.14 * length), (0, .02 * length, -.07 * length), fin)
        tri(m, root_lo, (0, -.02 * length, -.07 * length), (0, -.16 * length, -.14 * length), fin)
        tri(m, root_hi, (0, -.02 * length, -.07 * length), root_lo, fin)
        tri(m, root_hi, (0, .02 * length, -.07 * length), (0, -.02 * length, -.07 * length), fin)
    elif tail == "square":
        tri(m, root_hi, (0, .13 * length, -.12 * length), (0, -.13 * length, -.12 * length), fin)
        tri(m, root_hi, (0, -.13 * length, -.12 * length), root_lo, fin)
    else:
        tri(m, root_hi, (0, .03 * length, -.05 * length), (0, -.03 * length, -.05 * length), fin)
        tri(m, root_hi, (0, -.03 * length, -.05 * length), root_lo, fin)
    # The dorsal fin along the back, a small one under the belly; the pectoral fins.
    d0, d1 = dorsal
    top = max(hh for _, _, hh in profile) * length * .95
    tri(m, (0, top * .9, d0 * length), (0, top * 1.6, (d0 + (d1 - d0) * .3) * length), (0, top * .9, d1 * length), fin)
    tri(m, (0, -top * .85, .3 * length), (0, -top * 1.3, .36 * length), (0, -top * .85, .45 * length), fin)
    for side in (-1, 1):
        t, hw, hh = profile[-3]
        z = t * length
        tri(m, (side * hw * length, -hh * length * .2, z), (side * hw * length * 2.2, -hh * length * .7, z - .08 * length),
            (side * hw * length, -hh * length * .5, z - .05 * length), fin)
    return m


def skombro():
    """Mackerel: slim and fast, blue-green back with dark wavy bars, silver belly, a deep fork."""
    profile = [(0, .015, .025), (.12, .03, .05), (.35, .07, .09), (.6, .08, .1), (.82, .07, .085), (.94, .045, .055), (1, .02, .025)]
    bars = lambda t, a: 1.0 if math.sin(t * 46 + math.sin(a * 3) * 1.4) > .35 else 0.0
    return fish(.36, profile, (40, 110, 120), (220, 226, 228), (60, 90, 96, 255), bars, "fork", dorsal=(.45, .65))


def haringo():
    """Herring: small, deep blue back, bright silver sides, a forked tail."""
    profile = [(0, .015, .03), (.14, .03, .06), (.4, .06, .12), (.66, .065, .125), (.86, .055, .095), (.96, .035, .055), (1, .015, .025)]
    return fish(.26, profile, (36, 70, 120), (232, 236, 240), (90, 110, 130, 255), None, "fork", dorsal=(.45, .6))


def moruo():
    """Cod: big and heavy-headed, olive-brown back speckled dark, a pale lateral belly, a square
    tail, three back fins (one drawn: PSX)."""
    profile = [(0, .02, .03), (.12, .035, .06), (.35, .085, .11), (.6, .1, .125), (.82, .095, .115), (.94, .07, .08), (1, .035, .04)]
    def speckle(t, a):
        return 1.0 if (int(t * 60) * 7 + int((a + 4) * 5) * 13) % 5 == 0 else .25
    return fish(.72, profile, (110, 104, 66), (226, 220, 196), (100, 92, 60, 255), speckle, "square", dorsal=(.3, .75))


def angilo():
    """Eel: long and snake-thin, dark olive above, yellowish below, the fin running round the tail."""
    profile = [(0, .006, .012), (.15, .012, .018), (.4, .018, .025), (.7, .02, .027), (.9, .017, .022), (1, .009, .012)]
    return fish(.8, profile, (58, 62, 36), (196, 180, 110), (70, 72, 44, 255), None, "eel", sides=6, dorsal=(.3, .95))


def fishing_rod():
    """The rod: a cork handle at the butt, the reel under the rod above the handle, the blank
    tapering to the tip (2.4 m) with its rings."""
    m = Mesh()
    m.tube(0, .42, .016, 0, (196, 160, 112, 255))                       # cork handle
    m.tube(.42, 1.2, .009, 0, (30, 70, 52, 255), segments=8)            # blank (Verda green)
    m.tube(1.2, 2.4, .005, 0, (30, 70, 52, 255), segments=6)
    m.box(-.006, .006, -.05, 0, .46, .5, (60, 62, 66, 255))             # reel foot
    m.tube(.44, .52, .032, -.075, (170, 172, 176, 255), (90, 92, 96, 255))  # reel spool
    m.box(.034, .044, -.09, -.06, .47, .49, (60, 62, 66, 255))          # handle arm
    m.box(.044, .07, -.1, -.09, .47, .49, (24, 24, 26, 255))            # knob
    for z in (.7, 1.1, 1.5, 1.9, 2.3):                                  # the rings
        m.box(-.004, .004, -.03, -.006, z - .004, z + .004, (190, 192, 196, 255))
    return m


def bait_tin():
    """A tin of bait (worms): a round tin, a green label, the lid ajar."""
    m = Mesh()
    m.tube(0, .07, .045, 0, (170, 174, 178, 255), (120, 84, 70, 255))
    m.tube(.02, .05, .0455, 0, (30, 120, 66, 255))
    m.tube(.07, .078, .048, .01, (150, 154, 158, 255))
    return m


def cool_box():
    """The cool box: white body, a Verda green lid with a carry handle."""
    m = Mesh()
    m.box(-.24, .24, 0, .3, -.16, .16, (236, 238, 236, 255))
    m.box(-.25, .25, .3, .36, -.17, .17, (0, 128, 72, 255))
    m.box(-.15, -.13, .36, .42, -.02, .02, (40, 42, 44, 255))
    m.box(.13, .15, .36, .42, -.02, .02, (40, 42, 44, 255))
    m.box(-.15, .15, .42, .44, -.02, .02, (40, 42, 44, 255))
    return m


MODELS = {"fish_skombro": skombro, "fish_haringo": haringo, "fish_moruo": moruo, "fish_angilo": angilo,
          "fishing_rod": fishing_rod, "bait_tin": bait_tin, "cool_box": cool_box}

if __name__ == "__main__":
    stale = []
    OUT.mkdir(parents=True, exist_ok=True)
    for name, build in MODELS.items():
        data = truck.glb(build().data(), name, False)
        path = OUT / f"{name}.glb"
        if "--check" in sys.argv:
            if not path.exists() or path.read_bytes() != data:
                stale.append(path.name)
        else:
            path.write_bytes(data)
            print(f"wrote {path.relative_to(ROOT)}: {len(data)} bytes")
    if stale:
        raise SystemExit("Stale fishing models: " + ", ".join(stale) + f" (run {Path(__file__).name})")
