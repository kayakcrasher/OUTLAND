#!/usr/bin/env python3
"""Generate fishing's models (assets/verda/fishing/): the fish of Verda's waters - the shore's
(skombro, haringo, moruo, angilo, sardino, marlupo, orbremo, polpo), the open sea's (barakudo,
diablofiŝo) and the deep's (bluŝarko, tinuso, glavfiŝo, sunfiŝo) - low-poly PSX style - a lofted body in a few rings, dark back and pale belly,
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


def fish(length, profile, back, belly, fin, pattern=None, tail="fork", sides=8, dorsal=(.35, .6), seed=1, fin_height=1.0,
         anal=None, bill=0.0, pectoral=1.0):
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
    elif tail == "crescent":
        # Tuna and swordfish: a stiff sickle, tall and swept back.
        tri(m, root_hi, (0, .26 * length, -.12 * length), (0, .03 * length, -.05 * length), fin)
        tri(m, root_lo, (0, -.03 * length, -.05 * length), (0, -.26 * length, -.12 * length), fin)
        tri(m, root_hi, (0, .03 * length, -.05 * length), (0, -.03 * length, -.05 * length), fin)
        tri(m, root_hi, (0, -.03 * length, -.05 * length), root_lo, fin)
    elif tail == "shark":
        # A shark's: the upper lobe long, the lower short.
        tri(m, root_hi, (0, .2 * length, -.2 * length), (0, .0, -.06 * length), fin)
        tri(m, root_lo, (0, .0, -.06 * length), (0, -.1 * length, -.07 * length), fin)
        tri(m, root_hi, (0, .0, -.06 * length), root_lo, fin)
    elif tail == "clavus":
        # The sunfish has no tail: a scalloped rudder along its cut-off back end.
        for k in range(5):
            y0 = hh0 * length * (1 - 2 * k / 5)
            y1 = hh0 * length * (1 - 2 * (k + 1) / 5)
            tri(m, (0, y0, 0), (0, (y0 + y1) * .5, -.06 * length), (0, y1, 0), fin)
    else:
        tri(m, root_hi, (0, .03 * length, -.05 * length), (0, -.03 * length, -.05 * length), fin)
        tri(m, root_hi, (0, -.03 * length, -.05 * length), root_lo, fin)
    if bill > 0:
        # The swordfish's sword: a flat blade from the upper jaw.
        _, hwn, hhn = profile[-1]
        base_y = hhn * length * .3
        tri(m, (-hwn * length * .6, base_y, length), (hwn * length * .6, base_y, length), (0, base_y * .4, length * (1 + bill)), fin)
        tri(m, (-hwn * length * .6, base_y, length), (0, base_y * .4, length * (1 + bill)), (0, base_y * 1.4, length * .98), fin)
    # The dorsal fin along the back, a small one under the belly; the pectoral fins.
    d0, d1 = dorsal
    top = max(hh for _, _, hh in profile) * length * .95
    tri(m, (0, top * .9, d0 * length), (0, top * (1 + .6 * fin_height), (d0 + (d1 - d0) * .3) * length), (0, top * .9, d1 * length), fin)
    a0, a1 = anal if anal else (.3, .45)
    tri(m, (0, -top * .85, a0 * length), (0, -top * (1 + .3 * (fin_height if anal else 1)), (a0 + (a1 - a0) * .4) * length), (0, -top * .85, a1 * length), fin)
    for side in (-1, 1):
        t, hw, hh = profile[-3]
        z = t * length
        tri(m, (side * hw * length, -hh * length * .2, z), (side * hw * length * (1 + 1.2 * pectoral), -hh * length * (.2 + .5 * pectoral), z - .08 * length * pectoral),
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


# ---- the new fish (docs/fishing.md): more of the shore's, and the open sea's and the deep's.

def sardino():
    """Sardine: little and silver, a blue-green back with a row of dark spots."""
    profile = [(0, .015, .025), (.14, .03, .05), (.4, .06, .1), (.66, .062, .105), (.86, .05, .08), (.96, .03, .045), (1, .014, .02)]
    spots = lambda t, a: 1.0 if .45 < t < .8 and int(t * 30) % 3 == 0 and a > .9 and a < 1.4 else 0.0
    return fish(.18, profile, (40, 104, 112), (230, 234, 236), (90, 120, 126, 255), spots, "fork", dorsal=(.45, .6))


def marlupo():
    """Sea bass ("sea wolf"): silver-grey, a darker back, two spiny back fins, a dark gill spot."""
    profile = [(0, .016, .03), (.12, .03, .06), (.36, .07, .11), (.62, .078, .118), (.84, .068, .1), (.95, .045, .06), (1, .02, .03)]
    return fish(.65, profile, (88, 98, 108), (226, 230, 232), (110, 116, 124, 255), None, "fork", dorsal=(.32, .72), fin_height=1.3)


def orbremo():
    """Gilt-head bream ("gold bream"): deep and oval, silver-grey, a gold bar between the eyes."""
    profile = [(0, .015, .03), (.12, .03, .07), (.35, .07, .17), (.6, .075, .19), (.82, .065, .15), (.94, .045, .08), (1, .02, .03)]
    gold = lambda t, a: 1.0 if t > .9 else 0.0
    m = fish(.42, profile, (120, 128, 136), (226, 228, 230), (110, 116, 120, 255), None, "fork", dorsal=(.3, .8))
    L = .42
    for side in (-1, 1):   # the golden brow
        m.box(side * .02 - .012, side * .02 + .012, .028, .04, L * .9, L * .95, (230, 186, 60, 255))
    return m


def polpo():
    """Octopus: a mantle, a head with two eyes, eight curling arms (lying along +Z, arms trailing)."""
    m = Mesh()
    colour, under = (176, 82, 64, 255), (220, 170, 150, 255)
    sides = 8
    # The mantle: a bag from the head (z .2) to the rounded end (z .55).
    rings = [(.18, .07, .06), (.26, .1, .09), (.38, .11, .1), (.48, .09, .085), (.55, .04, .04)]
    pts = []
    for z, rx, ry in rings:
        ring = []
        for i in range(sides):
            a = 2 * math.pi * i / sides
            ring.append((math.cos(a) * rx, math.sin(a) * ry, z))
        pts.append(ring)
    for r0, r1 in zip(pts, pts[1:]):
        for i in range(sides):
            j = (i + 1) % sides
            tri(m, r0[i], r0[j], r1[j], colour, both=False)
            tri(m, r0[i], r1[j], r1[i], colour, both=False)
    for i in range(sides):
        tri(m, pts[-1][i], pts[-1][(i + 1) % sides], (0, 0, .58), colour, both=False)
        tri(m, pts[0][(i + 1) % sides], pts[0][i], (0, 0, .15), under, both=False)
    for side in (-1, 1):
        m.box(side * .07 - .012, side * .07 + .012, .02, .045, .2, .23, (236, 220, 140, 255))
        m.box(side * .075 - .005, side * .075 + .005, .028, .04, .205, .225, (16, 16, 18, 255))
    # The arms: tapering, curling out and back.
    for k in range(8):
        a = 2 * math.pi * (k + .5) / 8
        prev = (math.cos(a) * .05, math.sin(a) * .04, .16)
        width = .022
        for n in range(1, 8):
            t = n / 7
            r = .05 + .1 * t + .05 * math.sin(t * 3 + k)
            z = .16 - .34 * t
            curl = a + .5 * math.sin(t * 4 + k * 1.3)
            cur = (math.cos(curl) * r, math.sin(curl) * r * .8, z)
            w = width * (1 - .8 * t)
            m.box(min(prev[0], cur[0]) - w, max(prev[0], cur[0]) + w, min(prev[1], cur[1]) - w * .6,
                  max(prev[1], cur[1]) + w * .6, min(prev[2], cur[2]), max(prev[2], cur[2]), colour if n % 2 else under)
            prev = cur
    return m


def barakudo():
    """Barracuda: long and lean, a pointed jaw, grey-blue with dark bars, two small back fins."""
    profile = [(0, .01, .016), (.12, .018, .03), (.4, .035, .05), (.7, .04, .055), (.88, .033, .042), (.97, .02, .022), (1, .008, .01)]
    bars = lambda t, a: 1.0 if .2 < t < .85 and math.sin(t * 60) > .55 else 0.0
    return fish(1.1, profile, (70, 92, 110), (220, 226, 228), (70, 86, 96, 255), bars, "fork", dorsal=(.3, .4), anal=(.25, .32))


def diablofiso():
    """Monkfish ("devil fish"): a huge flat head and wide mouth, a little body and tail, mottled
    brown, a fishing lure on its head."""
    profile = [(0, .02, .02), (.15, .04, .035), (.4, .09, .06), (.65, .2, .08), (.85, .25, .085), (.96, .22, .06), (1, .16, .03)]
    def mottle(t, a):
        return 1.0 if (int(t * 40) * 5 + int((a + 4) * 4) * 11) % 4 == 0 else .3
    m = fish(1.0, profile, (104, 82, 58), (190, 170, 140), (90, 70, 50, 255), mottle, "square", dorsal=(.2, .4), pectoral=2.0)
    m.box(-.004, .004, .085, .26, .9, .908, (90, 70, 50, 255))          # the rod on its head
    m.box(-.014, .014, .25, .28, .9, .93, (230, 210, 160, 255))          # its lure
    for side in (-1, 1):                                                  # teeth along the jaw
        for k in range(5):
            x = side * (.04 + k * .035)
            m.box(x - .005, x + .005, -.015, .01, .995, 1.005, (236, 232, 220, 255))
    return m


def blusarko():
    """Blue shark: long and slender, deep blue back, white belly, a tall dorsal, long pectorals,
    the upper tail lobe long."""
    profile = [(0, .01, .016), (.1, .02, .03), (.35, .05, .065), (.6, .058, .07), (.82, .048, .055), (.95, .03, .03), (1, .01, .012)]
    return fish(2.4, profile, (40, 74, 160), (236, 238, 240), (40, 70, 150, 255), None, "shark", dorsal=(.5, .62), fin_height=2.6,
                pectoral=2.6, anal=(.24, .3))


def tinuso():
    """Bluefin tuna: a torpedo, steel-blue back, silver belly, yellow finlets, a stiff crescent tail."""
    profile = [(0, .012, .016), (.1, .03, .04), (.3, .085, .11), (.55, .1, .13), (.78, .085, .11), (.93, .055, .065), (1, .02, .025)]
    m = fish(2.2, profile, (30, 48, 92), (220, 226, 232), (40, 56, 90, 255), None, "crescent", dorsal=(.5, .62), fin_height=1.6,
             anal=(.32, .4))
    L = 2.2
    for k in range(6):   # the yellow finlets, top and bottom, before the tail
        z = (.08 + k * .028) * L
        h = (.04 + .012 * k) * L
        m.box(-.008, .008, h, h + .035, z, z + .03, (236, 200, 40, 255))
        m.box(-.008, .008, -h - .035, -h, z, z + .03, (236, 200, 40, 255))
    return m


def glavfiso():
    """Swordfish: a long body, the flat sword out front, dark bronze-purple back, a tall sickle
    dorsal, a crescent tail."""
    profile = [(0, .01, .014), (.1, .022, .03), (.35, .06, .08), (.6, .066, .088), (.82, .055, .07), (.95, .035, .04), (1, .015, .018)]
    return fish(2.4, profile, (66, 54, 80), (200, 196, 200), (60, 50, 74, 255), None, "crescent", dorsal=(.62, .74), fin_height=2.4,
                anal=(.3, .36), bill=.42)


def sunfiso():
    """Ocean sunfish: a great grey disc, short and tall, the tall back and belly fins at its back
    end, no tail - a rudder along the cut-off end. A small mouth, a big eye."""
    profile = [(0, .1, .28), (.08, .14, .38), (.3, .16, .45), (.55, .15, .42), (.8, .1, .3), (.94, .06, .16), (1, .03, .06)]
    m = fish(1.8, profile, (128, 132, 136), (206, 208, 210), (110, 114, 120, 255), None, "clavus", dorsal=(.05, .18), fin_height=1.6,
             anal=(.05, .18), pectoral=.6)
    return m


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
          "fish_sardino": sardino, "fish_marlupo": marlupo, "fish_orbremo": orbremo, "fish_polpo": polpo,
          "fish_barakudo": barakudo, "fish_diablofiso": diablofiso, "fish_blusarko": blusarko, "fish_tinuso": tinuso,
          "fish_glavfiso": glavfiso, "fish_sunfiso": sunfiso,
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
