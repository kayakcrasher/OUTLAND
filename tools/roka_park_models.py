#!/usr/bin/env python3
"""What Roka's ballpark has that the other four have not (world::roka::Park): built round the city
kit's own park, in the ironworks' materials and the club's charcoal and red. Standard library only.

Writes assets/roka/park_*.glb. The conventions are tools/roka_models.py's: metres, Y up, bounds
centred on x and z, the lowest point at y = 0. The terrace faces +Z; everything else faces -Z.

Run: python3 tools/roka_park_models.py [--check]
"""
import math
import sys

import generate_city_kit as kit
import roka_models as roka
from roka_models import SIDES, beam, limb, sheet, triangle, drum

CHARCOAL, RED = kit.BALL_TEAMS[4]


def crest(seed=981):
    """The club's badge: a baseball in the works' gear, on charcoal."""
    n = 64
    c = kit.Canvas(n, n, CHARCOAL, seed)
    for y in range(n):
        for x in range(n):
            u, v = (x + .5) / n * 2 - 1, (y + .5) / n * 2 - 1
            r, a = math.hypot(u, v), math.atan2(v, u)
            ink = CHARCOAL
            if r < (.9 if math.cos(a * 12) > 0 else .76):
                ink = RED
            if r < .6:
                ink = CHARCOAL
            if r < .54:
                ink = (236, 232, 220)
                for s in (-1, 1):   # the seams
                    d = abs(math.hypot(u - s * .66, v) - .44)
                    if d < .035 or (d < .09 and int((v + 1) * 18) % 2 == 0):
                        ink = (190, 44, 36)
            c.px[y * n + x] = ink
    c.noise(3)
    return c


def park_materials(b, *names):
    roka.materials(b, *names)
    b.material("charcoal", kit.flat(CHARCOAL, 4, 983), 1, 1)
    b.material("club", kit.flat(RED, 5, 985), 1, 1)
    return b


def badge(b, x, y, z, r, out):
    """The crest on a wall facing -Z (out -1) or +Z (out 1)."""
    kit.panel(b, "crest", (x - r, y + r, z), (x + r, y + r, z), (x + r, y - r, z), (x - r, y - r, z), (0, 0, out))


def gear(b, cy, r, z=0, material="iron"):
    for k in range(12):
        a0, a1 = 2 * math.pi * k / 12, 2 * math.pi * (k + 1) / 12
        beam(b, material, (r * math.cos(a0), cy + r * math.sin(a0), z), (r * math.cos(a1), cy + r * math.sin(a1), z), .2 * r)
        m = (a0 + a1) / 2
        beam(b, material, (r * math.cos(m), cy + r * math.sin(m), z), (1.26 * r * math.cos(m), cy + 1.26 * r * math.sin(m), z), .22 * r)
    for out in (-1, 1):
        kit.star(b, "green", 0, cy, z + out * .13 * r, .8 * r, .32 * r, out)


def lattice(b, x, z, w0, w1, y0, y1, sections, material="iron"):
    """A square steel tower tapering from w0 to w1, braced on every face."""
    def corner(k, sx, sz):
        t = k / sections
        h = (w0 + (w1 - w0) * t) / 2
        return (x + sx * h, y0 + (y1 - y0) * t, z + sz * h)
    ring = [(-1, -1), (1, -1), (1, 1), (-1, 1)]
    for sx, sz in ring:
        beam(b, material, corner(0, sx, sz), corner(sections, sx, sz), .16)
    for k in range(sections):
        for i in range(4):
            a, c = ring[i], ring[(i + 1) % 4]
            beam(b, material, corner(k + 1, *a), corner(k + 1, *c), .09)
            lo, hi = (a, c) if (k + i) % 2 else (c, a)
            beam(b, material, corner(k, *lo), corner(k + 1, *hi), .08)


# ------------------------------------------------------------------ the front
FRONT_PIERS = (8.0, 12.7, 17.4, 22.1, 26.65)


def park_front():
    """The front on the car park: a foundry's brick wall behind the grandstand, tall windows between
    its piers, and over the way in two towers, a riveted girder for the name, the gear and the star
    of the works gate. 54 m wide; the way in is 9 m clear and the park's own gate stands in it."""
    b = park_materials(kit.Builder(), "brick", "soot_brick", "stone", "iron", "plate", "dark", "green", "concrete")
    b.material("crest", crest(), 1, 1)
    top = 6.8
    for s in (-1, 1):
        # A tower: its own plinth, stone bands, the badge, a stone cap with a lantern on it.
        x0, x1 = sorted((s * 4.5, s * 7.8))
        b.box((x0, 0, -1.5), (x1, 11.2, 1.5), {q: "brick" for q in SIDES})
        for y0, y1, out in ((0, .9, .14), (7.7, 8.0, .1), (11.2, 11.7, .22)):
            b.solid((x0 - out, y0, -1.5 - out), (x1 + out, y1, 1.5 + out), "stone")
        cx = (x0 + x1) / 2
        b.solid((cx - .9, 11.7, -.9), (cx + .9, 12.5, .9), "soot_brick")
        b.solid((cx - .55, 12.5, -.55), (cx + .55, 13.3, .55), "club")
        b.solid((cx - .75, 13.3, -.75), (cx + .75, 13.45, .75), "iron")
        badge(b, cx, 9.6, -1.53, 1.15, -1)
        b.box((cx - .75, 1.7, -1.6), (cx + .75, 7.3, -1.5), {'-z': "club", '+x': "club", '-x': "club", '+y': "club", '-y': "club"})   # a long banner
        b.solid((cx - .95, 7.3, -1.72), (cx + .95, 7.42, -1.5), "iron")
        kit.star(b, "green", cx, 5.9, -1.62, .5, .2)
        # The wing: brick, five bays of works windows.
        lo, hi = sorted((s * 7.8, s * 26.9))
        windows = []
        for p, q in zip(FRONT_PIERS, FRONT_PIERS[1:]):
            m = s * (p + q) / 2
            windows.append((m - 1.35, m + 1.35, 1.5, 5.4))
        windows.sort()
        kit.wall_with_openings(b, 'x', .3, (lo, hi), top, .4, windows, "brick", "soot_brick", -1, 0)
        roka.sash(b, windows, 'x', .5)
        roka.lintels(b, windows, 'x', .3, -1)
        for p in FRONT_PIERS[1:]:
            b.solid((s * p - .35, 0, -.1), (s * p + .35, top + .5, .3), "soot_brick")
            b.solid((s * p - .45, top + .5, -.2), (s * p + .45, top + .75, .8), "stone")
        lo2, hi2 = sorted((s * 7.8, s * 27.0))
        b.solid((lo2, top, .12), (hi2, top + .3, .82), "stone")
        b.solid((lo2, 0, .16), (hi2, .7, .3), "stone")
        b.solid((min(s * 26.9, s * 27.0), 0, .2), (max(s * 26.9, s * 27.0), top, .75), "soot_brick")
    # The girder and its board, clear above the park's own gate.
    b.solid((-4.5, 5.95, -.28), (4.5, 7.35, .28), "plate")
    for y in (5.8, 7.35):
        b.solid((-4.5, y, -.42), (4.5, y + .15, .42), "iron")
    gear(b, 8.75, 1.0)
    return b


# ------------------------------------------------------------------ the terraces
TERRACE = dict(half=17.0, steps=7, rise=.36, depth=.85, bays=5)


def park_terrace():
    """A standing terrace under a works roof: seven concrete steps with crush barriers, a tin back
    wall, and five saw-tooth bays on steel posts. Faces +Z. 35 x 7.4 m."""
    b = park_materials(kit.Builder(), "concrete", "brick", "stone", "tin", "glazing", "iron", "dark", "yellow")
    b.material("crest", crest(), 1, 1)
    w, n, rise, depth = TERRACE["half"], TERRACE["steps"], TERRACE["rise"], TERRACE["depth"]
    front = 3.0
    back = front - n * depth
    for k in range(n):
        z1, z0 = front - k * depth, front - (k + 1) * depth
        b.box((-w, 0, z0), (w, (k + 1) * rise, z1), {'+y': "concrete", '+z': "yellow" if k == 0 else "concrete", '+x': "brick", '-x': "brick"})
    top = n * rise
    # A brick wall along the front with four ways in, and the barriers to lean on.
    gaps = (-12.75, -4.25, 4.25, 12.75)
    edges = [-w] + [e for g in gaps for e in (g - .8, g + .8)] + [w]
    for x0, x1 in zip(edges[::2], edges[1::2]):
        b.solid((x0, 0, front + .35), (x1, 1.0, front + .6), "brick")
        b.solid((x0 - .05, 1.0, front + .3), (x1 + .05, 1.12, front + .65), "club")
    for row, xs in ((2, (-14.9, -8.5, 0, 8.5, 14.9)), (4, (-10.6, -2.6, 2.6, 10.6))):
        y, z = row * rise, front - row * depth + .1
        for x in xs:
            for dx in (-1.1, 1.1):
                b.solid((x + dx - .04, y - .1, z - .04), (x + dx + .04, y + 1.05, z + .04), "club")
            b.solid((x - 1.25, y + 1.02, z - .05), (x + 1.25, y + 1.12, z + .05), "club")
    # The back: brick to the top step, tin above it.
    b.box((-w - .15, 0, back - .3), (w + .15, top + .9, back), {'+z': "brick", '-z': "brick", '+x': "brick", '-x': "brick", '+y': "stone"})
    sheet(b, "tin", [(-w - .15, top + .9, back - .15), (w + .15, top + .9, back - .15), (w + .15, 6.3, back - .15), (-w - .15, 6.3, back - .15)])
    # The saw-tooth roof on its posts.
    eave, crown, lip = 6.3, 8.2, front + .8
    bay = 2 * (w + .15) / TERRACE["bays"]
    for i in range(TERRACE["bays"] + 1):
        x = -w - .15 + i * bay
        px = max(-w + .1, min(w - .1, x))
        b.solid((px - .1, rise, front - .55), (px + .1, eave, front - .35), "iron")
        b.solid((px - .1, top, back + .02), (px + .1, eave, back + .22), "iron")
        b.solid((px - .08, eave - .3, back - .1), (px + .08, eave, lip), "iron")
    for i in range(TERRACE["bays"]):
        x0, x1 = -w - .15 + i * bay, -w - .15 + (i + 1) * bay
        sheet(b, "tin", [(x0, eave, back - .15), (x0, eave, lip), (x1, crown, lip), (x1, crown, back - .15)])
        sheet(b, "glazing", [(x1, eave, back - .15), (x1, eave, lip), (x1, crown, lip), (x1, crown, back - .15)])
        for z in (back - .15, lip):
            triangle(b, "tin", (x0, eave, z), (x1, eave, z), (x1, crown, z))
            triangle(b, "tin", (x1, eave, z), (x0, eave, z), (x1, crown, z))
    b.box((-w - .15, eave - .75, lip - .02), (w + .15, eave + .05, lip + .12), {s: "charcoal" for s in SIDES} | {'+y': "charcoal", '-y': "charcoal"})
    for x in (-w + 1.2, w - 1.2):
        b.solid((x - .95, eave - 1.15, lip + .02), (x + .95, eave + .75, lip + .14), "charcoal")
        badge(b, x, eave - .2, lip + .15, .85, 1)
    return b


# ------------------------------------------------------------------ the scoreboard
def park_boiler():
    """Round the scoreboard: a brick boiler house under it, two chimneys that blow off when Roka
    score, and a steel gantry carrying the city's saying, the gear and the star. Faces -Z (home)."""
    b = park_materials(kit.Builder(), "brick", "soot_brick", "stone", "iron", "plate", "glazing", "tin", "white", "green", "rust", "dark")
    b.material("crest", crest(), 1, 1)
    # The boiler house, behind the board's posts.
    x, z0, z1, h = 11.8, -.6, 2.2, 4.3
    panes = [(m - 1.1, m + 1.1, 1.3, 3.6) for m in (-9.9, -3.3, 0, 3.3, 9.9)]
    b.box((-x, 0, z0), (x, h, z1), {s: "brick" for s in SIDES})
    b.solid((-x - .15, h, z0 - .15), (x + .15, h + .25, z1 + .15), "stone")
    b.solid((-x - .1, 0, z0 - .1), (x + .1, .6, z1 + .1), "stone")
    for a0, a1, y0, y1 in panes:
        b.box((a0, y0, z0 - .03), (a1, y1, z0), {'-z': "glazing"})
    roka.lintels(b, panes, 'x', z0, -1)
    for px in (-11.4, -6.6, 6.6, 11.4):
        b.solid((px - .3, 0, z0 - .25), (px + .3, h, z0), "soot_brick")
    # The chimneys, and a pipe to each from the boilers.
    for s in (-1, 1):
        cx, cz = s * 14.6, .4
        b.solid((cx - 1.9, 0, cz - 1.9), (cx + 1.9, 2.4, cz + 1.9), "soot_brick")
        b.solid((cx - 2.05, 2.4, cz - 2.05), (cx + 2.05, 2.7, cz + 2.05), "stone")
        drum(b, "brick", cx, cz, 1.5, 1.22, 2.7, 17.0, 14)
        for k, (y0, y1) in enumerate(((17.0, 18.6), (18.6, 20.2), (20.2, 21.8), (21.8, 23.4))):
            drum(b, "white" if k % 2 else "club", cx, cz, 1.22 - .03 * k, 1.19 - .03 * k, y0, y1, 14)
        drum(b, "stone", cx, cz, 1.3, 1.3, 23.4, 24.0, 14, cap=True)
        drum(b, "dark", cx, cz, .9, .9, 24.0, 24.02, 14, cap=True)
        for y in (6.5, 11.5):
            drum(b, "iron", cx, cz, 1.5 - (y - 2.7) * .0196 + .06, 1.5 - (y - 2.5) * .0196 + .06, y, y + .2, 14, cap=True)
        roka.pipe(b, "rust", [(s * 9.4, h + .2, .9), (s * 9.4, h + 1.3, .9), (s * 13.3, h + 1.3, .6)], .32)
    # The gantry.
    for s in (-1, 1):
        lattice(b, s * 9.6, -.3, 1.3, 1.1, 0, 13.2, 5)
    b.solid((-10.3, 10.75, -.75), (10.3, 12.35, .05), "plate")
    for y in (10.6, 12.35):
        b.solid((-10.4, y, -.88), (10.4, y + .15, .18), "iron")
    for k in range(8):
        x0, x1 = -10.3 + k * 2.575, -10.3 + (k + 1) * 2.575
        beam(b, "iron", (x0, 12.5, -.35), (x1, 13.2, -.35) if k % 2 == 0 else (x1, 12.5, -.35), .09)
        if k % 2:
            beam(b, "iron", (x0, 13.2, -.35), (x1, 12.5, -.35), .09)
    b.solid((-10.3, 13.2, -.45), (10.3, 13.35, -.25), "iron")
    gear(b, 14.95, 1.35, -.35)
    for s in (-1, 1):
        b.solid((s * 6.6 - 1.15, 13.3, -.42), (s * 6.6 + 1.15, 15.6, -.3), "charcoal")
        badge(b, s * 6.6, 14.45, -.44, 1.05, -1)
    return b


# ------------------------------------------------------------------ the light towers
def park_tower():
    """A braced steel tower round one of the park's four light masts, with a lamp-man's platform."""
    b = park_materials(kit.Builder(), "iron", "concrete", "grate", "yellow")
    b.solid((-1.7, 0, -1.7), (1.7, .35, 1.7), "concrete")
    lattice(b, 0, 0, 2.7, 1.5, .35, 17.1, 6, "charcoal")
    b.solid((-1.7, 17.1, -1.2), (1.7, 17.2, 1.2), "grate")
    for z in (-1.15, 1.15):
        for y in (17.7, 18.2):
            b.solid((-1.7, y, z - .03), (1.7, y + .06, z + .03), "club")
        for x in (-1.65, 0, 1.65):
            b.solid((x - .04, 17.2, z - .04), (x + .04, 18.25, z + .04), "club")
    b.solid((-1.75, 19.6, -.55), (1.75, 19.75, .55), "club")
    return b


# ------------------------------------------------------------------ before the gate
def park_batter():
    """An ironworker at bat, in bronze, on a stack of cast ingots."""
    b = park_materials(kit.Builder(), "granite", "stone", "bronze", "iron", "rust")
    b.solid((-1.7, 0, -1.7), (1.7, .3, 1.7), "stone")
    b.solid((-1.35, .3, -1.35), (1.35, .55, 1.35), "granite")
    for i in range(3):      # the ingots, crossed
        b.solid((-1.05 + i * .75, .55, -1.05), (-.45 + i * .75, 1.1, 1.05), "iron")
        b.solid((-1.05, 1.1, -1.05 + i * .75), (1.05, 1.65, -.45 + i * .75), "rust")
    b.solid((-.95, 1.65, -.95), (.95, 1.8, .95), "granite")
    k = 1.5
    roka.figure(b, 0, 1.8, 0, k, {
        "cap": True,
        "legs": [((-.12, .95, 0), (-.3, .52, -.12), (-.36, .02, 0)), ((.12, .95, 0), (.3, .52, -.1), (.38, .02, .04))],
        "arms": [((-.26, 1.44, 0), (-.12, 1.2, -.3), (.2, 1.36, -.3)), ((.26, 1.44, 0), (.5, 1.24, -.12), (.3, 1.44, -.24))]})
    # The bat, up over his shoulder.
    g = (.25 * k, 1.8 + 1.36 * k, -.28 * k)
    limb(b, "bronze", (g[0] - .1, g[1] - .18, g[2] - .03), (g[0] + .16, g[1] + .5, g[2] + .14), .04, .05, 7)
    limb(b, "bronze", (g[0] + .16, g[1] + .5, g[2] + .14), (g[0] + .42, g[1] + 1.2, g[2] + .34), .05, .1, 7)
    return b


def park_ladle():
    """A retired teeming ladle on its cradle, planted with red flowers."""
    b = park_materials(kit.Builder(), "granite", "stone", "iron", "rust", "yellow")
    b.material("soil", kit.flat((74, 56, 42), 6, 961), 1, 1)
    b.material("leaf", kit.flat((58, 112, 56), 12, 963), .5, .5)
    b.material("bloom", kit.flat((196, 44, 40), 14, 965), .5, .5)
    b.solid((-1.7, 0, -1.7), (1.7, .3, 1.7), "stone")
    for s in (-1, 1):
        b.solid((s * 1.42 - .16, .3, -.5), (s * 1.42 + .16, 1.9, .5), "iron")
        limb(b, "yellow", (s * 1.0, 1.9, 0), (s * 1.66, 1.9, 0), .16, sides=8)
    drum(b, "rust", 0, 0, .82, 1.12, .55, 2.35, 14)
    drum(b, "iron", 0, 0, 1.0, 1.02, 1.75, 2.0, 14, cap=True)
    drum(b, "iron", 0, 0, 1.2, 1.2, 2.3, 2.5, 14)
    drum(b, "soil", 0, 0, 1.19, 1.19, 2.42, 2.44, 14, cap=True)
    for i in range(12):
        a, r = i * 2.4, .28 + .062 * i
        x, z = r * math.cos(a), r * math.sin(a)
        b.box((x - .2, 2.4, z - .2), (x + .2, 2.72 + .05 * (i % 3), z + .2), {**{s: "leaf" for s in SIDES}, '+y': "bloom"})
    return b


def centred(build):
    """Moves a piece along z so that its bounds are centred; says how far (Park.cpp's numbers are
    where the centres go)."""
    def made():
        b = build()
        zs = [p[2] for prim in b.prims.values() for p in prim[0]]
        shift = -(min(zs) + max(zs)) / 2
        for prim in b.prims.values():
            prim[0][:] = [(x, y, z + shift) for x, y, z in prim[0]]
        if shift and "--check" not in sys.argv:
            print(f"{build.__name__}: moved {shift:+.3f} m along z")
        return b
    return made


PIECES = {
    "park_front": centred(park_front),
    "park_terrace": centred(park_terrace),
    "park_boiler": centred(park_boiler),
    "park_tower": centred(park_tower),
    "park_batter": centred(park_batter),
    "park_ladle": centred(park_ladle),
}

if __name__ == "__main__":
    roka.PIECES = PIECES
    sys.exit(roka.main())
