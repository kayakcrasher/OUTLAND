#!/usr/bin/env python3
"""Roka's industrial landmarks, built from OUTLAND's own city kit materials (standard library only).

Writes assets/roka/*.glb. Every texture is drawn here or by tools/generate_city_kit.py; nothing is
downloaded. Units: metres, Y up, a building's front faces -Z.

ModelCache and MeshCollision both recentre a model on its bounds with its lowest point at y = 0. So
each piece is authored with symmetric bounds and finish() refuses one that is not: what is written
here is where it stands in the game.

Run: python3 tools/roka_models.py [--check]
"""
import argparse
import math
from pathlib import Path
import sys

import generate_city_kit as kit

OUT = Path(__file__).resolve().parents[1] / "assets/roka"
SIDES = ('+x', '-x', '+z', '-z')

SOOT = (62, 58, 56)
IRON = (74, 80, 84)
RUST = (126, 74, 50)
SAFETY = (222, 172, 40)
BRICK = (134, 62, 46)
BRICK_DARK = (104, 54, 44)
STONE = (188, 178, 158)
GLOW = (255, 150, 44)


# ------------------------------------------------------------------ helpers
def sub(a, b):
    return tuple(a[i] - b[i] for i in range(3))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def unit(v):
    n = math.sqrt(sum(c * c for c in v)) or 1
    return tuple(c / n for c in v)


def along(p, d, k):
    return tuple(p[i] + d[i] * k for i in range(3))


def limb(b, material, p0, p1, r0, r1=None, sides=6, caps=True):
    """A straight member from p0 to p1: a pipe, a strut, an arm. Radius r0 at p0, r1 at p1."""
    r1 = r0 if r1 is None else r1
    axis = unit(sub(p1, p0))
    side = unit(cross(axis, (0, 1, 0) if abs(axis[1]) < .9 else (1, 0, 0)))
    up = cross(side, axis)
    _, tu, tv = b.materials[material]
    length = math.dist(p0, p1)

    def point(p, r, a):
        return tuple(p[i] + r * (math.cos(a) * side[i] + math.sin(a) * up[i]) for i in range(3))
    for k in range(sides):
        a0, a1 = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
        mid = (a0 + a1) / 2
        n = tuple(math.cos(mid) * side[i] + math.sin(mid) * up[i] for i in range(3))
        corners = [point(p0, r0, a0), point(p0, r0, a1), point(p1, r1, a1), point(p1, r1, a0)]
        u0, u1 = 2 * math.pi * r0 * k / sides / tu, 2 * math.pi * r0 * (k + 1) / sides / tu
        uvs = [(u0, 0), (u1, 0), (u1, length / tv), (u0, length / tv)]
        if not kit.facing(corners, n):
            corners, uvs = corners[::-1], uvs[::-1]
        b.raw(material, corners, n, uvs)
    if caps:
        for p, r, n in ((p0, r0, tuple(-c for c in axis)), (p1, r1, axis)):
            if r < .01:
                continue
            for k in range(0, sides, 2):
                q = [p] + [point(p, r, 2 * math.pi * (k + j) / sides) for j in range(3)]
                if not kit.facing(q, n):
                    q = q[::-1]
                b.raw(material, q, n, [(0, 0)] * 4)


def beam(b, material, p0, p1, w):
    limb(b, material, p0, p1, w * .7071, sides=4, caps=False)


def pipe(b, material, points, r, sides=8):
    for p0, p1 in zip(points, points[1:]):
        limb(b, material, p0, p1, r, sides=sides)


def sheet(b, material, corners, both=True):
    """A flat quad in world-sized UVs, seen from both sides (a roof you also walk under)."""
    _, tu, tv = b.materials[material]
    n = unit(cross(sub(corners[1], corners[0]), sub(corners[2], corners[0])))
    d = unit(sub(corners[1], corners[0]))
    e = cross(n, d)
    uvs = [(sum(sub(c, corners[0])[i] * d[i] for i in range(3)) / tu,
            sum(sub(c, corners[0])[i] * e[i] for i in range(3)) / tv) for c in corners]
    b.raw(material, list(corners), n, uvs)
    if both:
        b.raw(material, list(corners)[::-1], tuple(-c for c in n), uvs[::-1])


def triangle(b, material, p, q, r):
    sheet(b, material, [p, q, r, r])


def drum(b, material, cx, cz, r0, r1, y0, y1, sides=14, cap=False):
    b.ring(material, cx, cz, r0, r1, y0, y1, sides, cap)


def rail(b, material, p0, p1, height=1.05, posts=2.0):
    """A guard rail between two points at foot level (sloping with them on a stair)."""
    n = max(1, int(round(math.dist(p0, p1) / posts)))
    for h in (height, height * .55):
        beam(b, material, along(p0, (0, 1, 0), h), along(p1, (0, 1, 0), h), .06)
    for k in range(n + 1):
        p = tuple(p0[i] + (p1[i] - p0[i]) * k / n for i in range(3))
        beam(b, material, p, along(p, (0, 1, 0), height), .06)


def steel_stair(b, tread, guard, x0, x1, z0, y0, height, forward=1, guards=(True, True)):
    """An open steel flight climbing `height` along Z from z0: 0.2 m risers, 0.28 m treads.
    Returns the z where the top tread ends."""
    count = int(round(height / .2))
    rise = height / count
    for k in range(count):
        za = z0 + forward * k * .28
        zb = za + forward * .28
        y = y0 + (k + 1) * rise
        b.box((x0, y - .2, min(za, zb)), (x1, y, max(za, zb)),
              {'+y': tread, '-y': tread, ('-z' if forward > 0 else '+z'): tread, '+x': guard, '-x': guard})
    end = z0 + forward * count * .28
    for x, wanted in ((x0 + .04, guards[0]), (x1 - .04, guards[1])):
        if wanted:
            rail(b, guard, (x, y0 + rise, z0), (x, y0 + height, end - forward * .14), 1.0)
    return end


def canvas(w, h, colour, seed=1):
    return kit.Canvas(w, h, colour, seed)


# Block capitals as strokes on a 4 x 6 grid (y down), drawn thick: enough to paint ROKA on a tank.
LETTERS = {
    'R': [((0, 6), (0, 0)), ((0, 0), (3, 0)), ((3, 0), (4, 1)), ((4, 1), (4, 2)), ((4, 2), (3, 3)), ((3, 3), (0, 3)), ((2, 3), (4, 6))],
    'O': [((1, 0), (3, 0)), ((3, 0), (4, 1)), ((4, 1), (4, 5)), ((4, 5), (3, 6)), ((3, 6), (1, 6)), ((1, 6), (0, 5)), ((0, 5), (0, 1)), ((0, 1), (1, 0))],
    'K': [((0, 0), (0, 6)), ((4, 0), (0, 3.5)), ((1.2, 2.6), (4, 6))],
    'A': [((0, 6), (2, 0)), ((2, 0), (4, 6)), ((.8, 4), (3.2, 4))],
}


def lettering(word, ground, ink, w=256, h=64, seed=901):
    c = canvas(w, h, ground, seed)
    c.noise(4)
    unit_px = (h - 22) / 6
    advance = 5.7 * unit_px
    start = (w - advance * len(word) + 1.7 * unit_px) / 2
    for i, letter in enumerate(word):
        ox = start + i * advance
        for (xa, ya), (xb, yb) in LETTERS[letter]:
            ax, ay, bx, by = ox + xa * unit_px, 11 + ya * unit_px, ox + xb * unit_px, 11 + yb * unit_px
            run = (bx - ax) ** 2 + (by - ay) ** 2
            for y in range(max(0, int(min(ay, by)) - 5), min(h, int(max(ay, by)) + 6)):
                for x in range(max(0, int(min(ax, bx)) - 5), min(w, int(max(ax, bx)) + 6)):
                    t = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / run))
                    if math.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay)) < 4.1:
                        c.px[y * w + x] = kit.shade(ink, c.rng.randint(-5, 5))
    return c


def plate(base, seed=905):
    """Riveted steel plate: a lapped seam and a row of rivets on every sheet."""
    c = canvas(64, 64, base, seed)
    c.noise(6)
    for k in (0, 32):
        c.rect(0, k, 64, k + 2, kit.shade(base, -26))
        c.rect(k, 0, k + 1, 64, kit.shade(base, -20))
        for x in range(3, 64, 8):
            c.rect(x, k + 4, x + 2, k + 6, kit.shade(base, 26))
    for _ in range(7):   # rust weeping from the seams
        x, y = c.rng.randint(0, 60), c.rng.choice((2, 34))
        c.rect(x, y, x + c.rng.randint(1, 3), y + c.rng.randint(6, 24), kit.shade(RUST, c.rng.randint(-12, 12)), 6)
    return c


def molten(seed=907):
    c = canvas(64, 64, GLOW, seed)
    for y in range(64):
        for x in range(64):
            v = math.sin(x * .29 + 2 * math.sin(y * .19)) + math.sin(y * .37 + x * .11)
            c.px[y * 64 + x] = (255, 236, 150) if v > 1.1 else (255, 176, 60) if v > -.4 else (226, 88, 24)
    return c


def slab_concrete(seed=909):
    """Yard concrete: 4 m bays with tarred joints, oil and tyre marks."""
    c = canvas(128, 128, (142, 138, 130), seed)
    c.noise(6)
    for _ in range(9):
        x, y, r = c.rng.randint(0, 127), c.rng.randint(0, 127), c.rng.randint(3, 11)
        for j in range(-r, r + 1):
            for i in range(-r, r + 1):
                if i * i + j * j < r * r * c.rng.uniform(.5, 1):
                    k = ((y + j) % 128) * 128 + (x + i) % 128
                    c.px[k] = kit.shade(c.px[k], -14)
    for k in (0, 64):
        c.rect(0, k, 128, k + 1, (86, 82, 78))
        c.rect(k, 0, k + 1, 128, (86, 82, 78))
    return c


def grating(seed=911):
    c = canvas(64, 64, (96, 102, 104), seed)
    for y in range(64):
        for x in range(64):
            if x % 8 < 2 or y % 16 < 2:
                c.px[y * 64 + x] = (134, 140, 142)
    return c


def factory_glass(seed=913):
    """Steel-framed works glazing, a few panes painted over or patched."""
    c = canvas(64, 64, (54, 62, 60), seed)
    for y in range(0, 64, 16):
        for x in range(0, 64, 16):
            tone = c.rng.choice([(126, 156, 158), (112, 146, 150), (142, 168, 162), (96, 124, 128), (150, 150, 126)])
            c.rect(x + 1, y + 1, x + 15, y + 15, tone, 5)
    return c


def materials(b, *names):
    table = {
        "brick": (kit.brick(BRICK, seed=921), 1.2, 1.2),
        "soot_brick": (kit.brick(BRICK_DARK, (120, 110, 100), seed=923), 1.2, 1.2),
        "liner": (kit.brick((150, 140, 126), (120, 112, 102), seed=925), 1.2, 1.2),
        "stone": (kit.flat(STONE, 5, 927), 2, 2),
        "concrete": (slab_concrete(), 8, 8),
        "tin": (kit.corrugated((116, 122, 122), (134, 84, 54), 929), 2, 3),
        "glazing": (factory_glass(), 3.2, 3.2),
        "iron": (kit.flat(IRON, 5, 931), 1, 1),
        "dark": (kit.flat((40, 42, 44), 4, 933), 1, 1),
        "plate": (plate(IRON), 3, 3),
        "rust": (plate((118, 78, 58), 935), 3, 3),
        "yellow": (kit.flat(SAFETY, 5, 937), 1, 1),
        "red": (kit.flat((168, 44, 34), 5, 939), 1, 1),
        "white": (kit.flat((226, 222, 208), 4, 941), 1, 1),
        "green": (kit.flat((30, 112, 66), 4, 943), 1, 1),
        "lathe": (kit.flat((70, 112, 92), 5, 945), 1, 1),
        "molten": (molten(), 1.6, 1.6),
        "grate": (grating(), 1, 1),
        "timber": (kit.wood(), 2, 2),
        "canvas": (kit.flat((186, 170, 132), 8, 947), 1, 1),
        "bronze": (kit.flat((112, 92, 56), 7, 949), 1, 1),
        "granite": (kit.limestone((132, 64, 56), 951), 1.6, 1.6),
        "roof": (kit.gravel_roof(), 3, 3),
        "coal": (kit.gravel_roof(), 1.5, 1.5),
    }
    for name in names:
        b.material(name, *table[name])
    return b


def plinth(b, hw, hd, material="concrete", top=.15):
    b.box((-hw, 0, -hd), (hw, top, hd), {'+y': material, **{s: material for s in SIDES}})


def sash(b, openings, axis, fixed, material="dark"):
    """Glazing bars across tall works windows: open to see and shoot through, too narrow to walk."""
    for a0, a1, y0, y1 in openings:
        for k in (1, 2):
            a = a0 + (a1 - a0) * k / 3
            lo, hi = ((a - .05, y0, fixed - .05), (a + .05, y1, fixed + .05)) if axis == 'x' else ((fixed - .05, y0, a - .05), (fixed + .05, y1, a + .05))
            b.box(lo, hi, {s: material for s in SIDES})
        y = y0
        while y < y1 - .4:
            y += 1.45
            if y < y1 - .2:
                lo, hi = ((a0, y - .05, fixed - .05), (a1, y + .05, fixed + .05)) if axis == 'x' else ((fixed - .05, y - .05, a0), (fixed + .05, y + .05, a1))
                b.solid(lo, hi, material)


def lintels(b, openings, axis, face, outward, material="stone"):
    for a0, a1, y0, y1 in openings:
        for lo_y, hi_y in ((y1, y1 + .3), (y0 - .18, y0)):
            t0, t1 = sorted((face, face + outward * .12))
            lo, hi = ((a0 - .2, lo_y, t0), (a1 + .2, hi_y, t1)) if axis == 'x' else ((t0, lo_y, a0 - .2), (t1, hi_y, a1 + .2))
            if lo_y > .3:
                b.solid(lo, hi, material)


# ------------------------------------------------------------------ the steelworks
def steelworks():
    """The melting shop (44 x 24 m, 18 m to the monitor): open hearths along the back wall, a casting
    bay with a teeming crane over it, a control gallery up a steel stair. Trucks drive in at the front."""
    b = materials(kit.Builder(), "concrete", "brick", "liner", "stone", "tin", "glazing", "iron", "dark", "yellow",
                  "molten", "soot_brick", "grate", "green")
    w, d, h, t = 22.0, 12.0, 12.0, .4
    plinth(b, w + 1.5, d + 2.0)
    tall = [(x - 1.5, x + 1.5, 3.2, 9.4) for x in (-18.4, -13.0, -7.6, 7.6, 13.0, 18.4)]
    front = tall + [(-3.4, 3.4, .15, 6.4), (-10.95, -9.65, .15, 2.55), (9.65, 10.95, .15, 2.55)]
    back = [(x - 1.5, x + 1.5, 7.4, 10.4) for x in (-18.4, -13.0, -7.6, 7.6, 13.0, 18.4)] + [(16.0, 17.4, .15, 2.55)]
    west = [(-3.0, 3.0, .15, 6.0), (6.2, 9.2, 3.2, 9.4), (-9.2, -6.2, 3.2, 9.4)]
    east = [(-9.2, -6.2, 6.6, 9.4), (-1.5, 1.5, 6.6, 9.4), (6.2, 9.2, 3.2, 9.4)]
    kit.wall_with_openings(b, 'x', -d, (-w, w), h, t, front, "brick", "liner", -1, .15)
    kit.wall_with_openings(b, 'x', d, (-w, w), h, t, back, "brick", "liner", +1, .15)
    kit.wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, west, "brick", "liner", -1, .15)
    kit.wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, east, "brick", "liner", +1, .15)
    for group, axis, face, out in ((front, 'x', -d, -1), (back, 'x', d, 1), (west, 'z', -w, -1), (east, 'z', w, 1)):
        lintels(b, group, axis, face, out)
        sash(b, [o for o in group if o[2] > 1], axis, face - out * t / 2)
    # Brick piers between the bays, a stone cornice, and the island's green star over the way in.
    for x in (-21.7, -15.7, -5.0, 5.0, 15.7, 21.7):
        for z, out in ((-d, -1), (d, 1)):
            b.solid((x - .4, .15, min(z, z + out * .45)), (x + .4, h, max(z, z + out * .45)), "soot_brick")
    for z0, z1 in ((-d - .6, -d + .05), (d - .05, d + .6)):
        b.solid((-w - .3, h, z0), (w + .3, h + .5, z1), "stone")
    kit.star(b, "green", 0, 10.0, -d - .06, 1.25, .5)
    # The roof: two slopes up to a raised monitor that lets the heat out.
    eave, ridge, mx = h + .3, 15.2, 3.4
    for s in (-1, 1):
        sheet(b, "tin", [(-w - .3, eave, s * (d + .5)), (w + .3, eave, s * (d + .5)), (w + .3, ridge, s * mx), (-w - .3, ridge, s * mx)])
        b.box((-w + 2, ridge, s * mx - .05), (w - 2, ridge + 1.8, s * mx + .05), {'+z': "glazing", '-z': "glazing"})
        sheet(b, "tin", [(-w + 1.6, ridge + 1.8, s * (mx + .5)), (w - 1.6, ridge + 1.8, s * (mx + .5)), (w - 1.6, ridge + 2.9, 0), (-w + 1.6, ridge + 2.9, 0)])
        x = s * w
        sheet(b, "brick", [(x, h, -d), (x, h, d), (x, ridge, mx), (x, ridge, -mx)])
        x = s * (w - 2)
        sheet(b, "tin", [(x, ridge, -mx), (x, ridge, mx), (x, ridge + 1.8, mx), (x, ridge + 1.8, -mx)])
        triangle(b, "tin", (x, ridge + 1.8, -mx), (x, ridge + 1.8, mx), (x, ridge + 2.9, 0))
    # Steel frame: columns, crane rails, trusses.
    for x in (-16.0, -5.4, 5.4, 16.0):
        for z in (-11.2, 11.2):
            b.box((x - .22, .15, z - .3), (x + .22, h, z + .3), {s: "iron" for s in SIDES})
        b.solid((x - .15, 11.4, -11.6), (x + .15, 11.8, 11.6), "iron")
        for s in (-1, 1):
            beam(b, "iron", (x, 11.8, s * 11.2), (x, 15.0, s * 3.4), .22)
            beam(b, "iron", (x, 11.6, s * 6.0), (x, 15.0, s * 3.4), .16)
    for z in (-10.7, 10.7):
        b.solid((-w + t, 9.7, z - .25), (w - t, 10.2, z + .25), "iron")
    # The teeming crane and its ladle over the casting bay.
    for x in (-10.2, -7.4):
        b.solid((x - .3, 10.2, -10.9), (x + .3, 11.1, 10.9), "yellow")
    b.solid((-10.6, 11.1, -3.8), (-7.0, 12.2, -.4), "dark")
    for z in (-3.0, -1.2):
        beam(b, "dark", (-8.8, 6.6, z), (-8.8, 11.1, z), .1)
    b.solid((-9.0, 6.4, -3.5), (-8.6, 6.8, -.7), "yellow")
    drum(b, "iron", -8.8, -2.1, 1.0, 1.3, 4.0, 6.2, 12)
    drum(b, "iron", -8.8, -2.1, .1, 1.0, 3.9, 4.0, 12)
    b.ring("molten", -8.8, -2.1, 1.15, 1.15, 5.8, 5.9, 12, True)
    # Three open hearths along the back wall: brick boxes on iron, their charging doors aglow.
    for x in (-14.4, -5.6, 3.2):
        b.box((x - 3.4, .15, 6.6), (x + 3.4, 4.6, 11.4), {**{s: "soot_brick" for s in SIDES}, '+y': "soot_brick"})
        for dx in (-3.4, -1.1, 1.1, 3.4):
            b.solid((x + dx - .14, .15, 6.42), (x + dx + .14, 4.9, 6.6), "iron")
        b.solid((x - 3.6, 4.6, 6.4), (x + 3.6, 4.9, 11.5), "iron")
        for dx in (-2.25, 0, 2.25):
            b.box((x + dx - .6, 1.3, 6.54), (x + dx + .6, 2.4, 6.6), {'-z': "molten"})
            b.solid((x + dx - .75, 2.4, 6.4), (x + dx + .75, 2.65, 6.6), "iron")
        pipe(b, "iron", [(x, 4.9, 9.2), (x, 9.0, 9.2), (x, 9.0, 11.4)], .55)
        # The runner from the tap hole out to the moulds.
        b.solid((x - .55, .15, 2.4), (x - .35, .42, 6.5), "soot_brick")
        b.solid((x + .35, .15, 2.4), (x + .55, .42, 6.5), "soot_brick")
        b.box((x - .35, .15, 2.4), (x + .35, .28, 6.5), {'+y': "molten"})
    # Ingot moulds on a bogie line down the casting bay.
    for z in (.9, 1.9):
        b.solid((-18.6, .15, z - .06), (8.0, .25, z + .06), "iron")
    for k in range(9):
        x = -17.8 + k * 3.0
        b.box((x - .55, .3, .75), (x + .55, 1.85, 2.05), {s: "dark" for s in SIDES})
        b.box((x - .55, 1.7, .75), (x + .55, 1.72, 2.05), {'+y': "molten" if k % 3 != 2 else "dark"})
    # The control gallery in the +X corner: a stair up the front, a grated floor, desks and a rail.
    top = steel_stair(b, "grate", "yellow", 12.4, 13.8, -10.6, .15, 4.0, 1, (True, False))
    b.solid((13.8, 3.95, -11.6), (w - t, 4.15, -1.2), "grate")
    b.solid((12.4, 3.95, top), (13.8, 4.15, -1.2), "grate")
    rail(b, "yellow", (13.86, 4.15, -11.4), (13.86, 4.15, top - .3))
    rail(b, "yellow", (12.46, 4.15, top + .1), (12.46, 4.15, -1.26))
    rail(b, "yellow", (12.46, 4.15, -1.26), (w - t, 4.15, -1.26))
    for x, z in ((14.2, -1.6), (18.0, -1.6)):
        b.box((x - .15, .15, z - .15), (x + .15, 3.95, z + .15), {s: "iron" for s in SIDES})
    b.solid((16.0, 4.15, -2.7), (20.6, 5.05, -2.0), "iron")
    b.solid((16.2, 5.05, -2.3), (20.4, 5.45, -2.1), "green")
    b.solid((21.0, 4.15, -10.6), (21.6, 6.1, -6.0), "dark")
    # Billets stacked by the front wall, clear of the doors.
    for k in range(3):
        for j in range(4 - k):
            b.solid((-20.6 + j * .75 + k * .37, .15 + k * .55, -10.6), (-20.0 + j * .75 + k * .37, .65 + k * .55, -6.4), "iron")
    return b


def blast_furnace():
    """Roka's skyline: a 27 m blast furnace in its steel frame, three hot-blast stoves, the skip
    incline, and a stair tower you can climb to the charging platform at 25 m."""
    b = materials(kit.Builder(), "concrete", "plate", "rust", "iron", "yellow", "grate", "soot_brick", "molten", "dark", "red", "white")
    plinth(b, 11.5, 13.0)
    fx, fz = 1.0, -1.0
    # Hearth, bosh, shaft and throat.
    drum(b, "soot_brick", fx, fz, 4.1, 4.0, .15, 4.2, 16, True)
    for y in (1.2, 2.6, 3.9):
        drum(b, "iron", fx, fz, 4.2, 4.2, y, y + .22, 16)
    drum(b, "rust", fx, fz, 3.2, 4.0, 4.2, 7.6, 16)
    drum(b, "plate", fx, fz, 4.0, 3.9, 7.6, 9.2, 16)
    drum(b, "plate", fx, fz, 3.9, 2.5, 9.2, 21.6, 16)
    drum(b, "rust", fx, fz, 2.5, 2.5, 21.6, 25.0, 16)
    for y in (11.0, 14.0, 17.0, 20.0):
        r = 3.9 - 1.4 * (y - 9.2) / 12.4
        drum(b, "iron", fx, fz, r + .1, r + .1, y, y + .2, 16)
    # The tap hole and the iron runner out to the front.
    b.box((fx - .5, .5, fz - 4.12), (fx + .5, 1.5, fz - 4.0), {'-z': "molten", '+x': "iron", '-x': "iron", '+y': "iron"})
    for s in (-1, 1):
        b.solid((fx + s * .5 - .12, .15, -11.6), (fx + s * .5 + .12, .45, fz - 4.0), "soot_brick")
    b.box((fx - .38, .15, -11.6), (fx + .38, .3, fz - 4.0), {'+y': "molten"})
    # The bustle pipe round the bosh and its tuyeres.
    ring = [(fx + 5.0 * math.sin(a * math.pi / 5), 6.6, fz + 5.0 * math.cos(a * math.pi / 5)) for a in range(11)]
    pipe(b, "rust", ring, .5, 7)
    for a in range(10):
        x, _, z = ring[a]
        beam(b, "iron", (x, 6.3, z), (fx + (x - fx) * .74, 4.8, fz + (z - fz) * .74), .22)
    # The four-legged frame, cross-braced, and the platforms.
    q = 5.6
    legs = [(fx + sx * q, fz + sz * q) for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    levels = [.15, 9.0, 17.0, 25.0]
    for x, z in legs:
        b.box((x - .28, .15, z - .28), (x + .28, 25.0, z + .28), {s: "iron" for s in SIDES})
    for k in range(4):
        (xa, za), (xb, zb) = legs[k], legs[(k + 1) % 4]
        for y0, y1 in zip(levels[1:], levels[2:]):
            beam(b, "iron", (xa, y0, za), (xb, y1, zb), .16)
            beam(b, "iron", (xb, y0, zb), (xa, y1, za), .16)
        for y in levels[1:3]:
            beam(b, "iron", (xa, y, za), (xb, y, zb), .3)
    # The charging platform: a grated floor round the throat, railed but for the stair's bridge.
    p = 6.0
    for lo, hi in (((fx - p, 24.8, fz - p), (fx + p, 25.0, fz - 2.4)), ((fx - p, 24.8, fz + 2.4), (fx + p, 25.0, fz + p)),
                   ((fx - p, 24.8, fz - 2.4), (fx - 2.4, 25.0, fz + 2.4)), ((fx + 2.4, 24.8, fz - 2.4), (fx + p, 25.0, fz + 2.4))):
        b.solid(lo, hi, "grate")
    e = p - .08
    rail(b, "yellow", (fx - e, 25.0, fz - e), (fx + e, 25.0, fz - e))
    rail(b, "yellow", (fx - e, 25.0, fz + e), (fx - 1.6, 25.0, fz + e))
    rail(b, "yellow", (fx + 1.6, 25.0, fz + e), (fx + e, 25.0, fz + e))
    rail(b, "yellow", (fx - e, 25.0, fz - e), (fx - e, 25.0, fz + e))
    rail(b, "yellow", (fx + e, 25.0, fz - e), (fx + e, 25.0, fz + 2.0))
    # The top gear: bell, uptakes, and the downcomer to the dust catcher.
    drum(b, "plate", fx, fz, 2.5, 1.2, 25.0, 27.0, 14, True)
    for s in (-1, 1):
        pipe(b, "rust", [(fx + s * 1.7, 25.6, fz), (fx + s * 1.7, 30.0, fz), (fx, 32.0, fz)], .42, 7)
    pipe(b, "rust", [(fx, 32.0, fz), (fx - 1.0, 31.2, -8.8), (fx - 1.0, 13.6, -8.8)], .55, 7)
    drum(b, "rust", fx - 1.0, -8.8, .55, 2.0, 13.0, 11.2, 12)
    drum(b, "rust", fx - 1.0, -8.8, 2.0, 2.0, 6.6, 11.2, 12)
    drum(b, "rust", fx - 1.0, -8.8, .5, 2.0, 4.4, 6.6, 12)
    for sx in (-1, 1):
        for sz in (-1, 1):
            b.box((fx - 1 + sx * 1.6 - .12, .15, -8.8 + sz * 1.6 - .12), (fx - 1 + sx * 1.6 + .12, 7.0, -8.8 + sz * 1.6 + .12), {s: "iron" for s in SIDES})
    # The skip incline up the back, its truss and its car.
    lo_end, hi_end = (0, .6, 12.4), (0, 26.6, fz + 3.2)
    for x in (fx - 1.1, fx + 1.1):
        beam(b, "iron", (x, lo_end[1], lo_end[2]), (x, hi_end[1], hi_end[2]), .3)
        beam(b, "iron", (x, lo_end[1] + 1.5, lo_end[2]), (x, hi_end[1] + 1.2, hi_end[2]), .2)
    for k in range(11):
        f0, f1 = k / 11, (k + 1) / 11
        for x in (fx - 1.1, fx + 1.1):
            y0, z0 = lo_end[1] + f0 * 26, lo_end[2] + f0 * (hi_end[2] - lo_end[2])
            y1, z1 = lo_end[1] + f1 * 26, lo_end[2] + f1 * (hi_end[2] - lo_end[2])
            beam(b, "iron", (x, y0, z0), (x, y1 + 1.4, z1), .12)
        beam(b, "iron", (fx - 1.1, y0, z0), (fx + 1.1, y0, z0), .16)
    b.solid((fx - .8, 12.0, 6.9), (fx + .8, 13.6, 8.6), "red")
    # Three hot-blast stoves in a row, domed, on the cold side; the main over to the bustle.
    for z in (-8.6, -1.6, 5.4):
        drum(b, "plate", -8.0, z, 2.6, 2.6, .15, 18.0, 14)
        for y in (6.0, 12.0, 17.8):
            drum(b, "iron", -8.0, z, 2.7, 2.7, y, y + .2, 14)
        b.dome("rust", -8.0, z, 2.6, 18.0, 4, 14, .85)
        pipe(b, "rust", [(-5.5, 6.6, z), (-4.7, 6.6, z)], .45, 7)
    pipe(b, "rust", [(-4.7, 6.6, -8.6), (-4.7, 6.6, 5.4)], .55, 7)
    # The stair tower: five flights of 5 m in two lanes, a landing at each turn.
    xa, xb, xc = 8.5, 9.85, 11.2
    z0, z1 = -5.9, 1.1
    y = .15
    for f in range(5):
        lane = (xa, xb) if f % 2 == 0 else (xb, xc)
        forward = 1 if f % 2 == 0 else -1
        climb = 4.97
        steel_stair(b, "grate", "yellow", lane[0], lane[1], z0 if forward > 0 else z1, y, climb, forward)
        y += climb
        run = int(round(climb / .2)) * .28
        end = (z0 + run) if forward > 0 else (z1 - run)
        near, far = (end, 2.6) if forward > 0 else (-7.4, end)
        last = f == 4
        b.solid((fx + p if last else xa, y - .2, near), (xc, y, far), "grate")
        edge = far - .06 if forward > 0 else near + .06
        rail(b, "yellow", (xa, y, edge) if not last else (fx + p, y, edge), (xc - .06, y, edge))
        rail(b, "yellow", (xc - .06, y, near), (xc - .06, y, far))
        if not last:
            rail(b, "yellow", (xa + .06, y, near), (xa + .06, y, far))
    for x in (xa - .1, xc + .05):
        for z in (-7.2, 2.4):
            b.box((x - .12, .15, z - .12), (x + .12, 25.0, z + .12), {s: "iron" for s in SIDES})
    return b


def smokestack():
    """A 42 m brick chimney: a stone foot, iron bands, red and white rings at the head."""
    b = materials(kit.Builder(), "stone", "soot_brick", "iron", "red", "white", "dark")
    b.solid((-2.8, 0, -2.8), (2.8, .5, 2.8), "stone")
    drum(b, "stone", 0, 0, 2.5, 2.3, .5, 2.2, 14, True)
    rows = [(2.2, 14.0), (14.0, 25.0), (25.0, 33.0)]
    radius = lambda y: 2.1 - .85 * (y - 2.2) / 39.8
    for y0, y1 in rows:
        drum(b, "soot_brick", 0, 0, radius(y0), radius(y1), y0, y1, 14)
    for k in range(4):
        y0 = 33.0 + 2.1 * k
        drum(b, "white" if k % 2 else "red", 0, 0, radius(y0), radius(y0 + 2.1), y0, y0 + 2.1, 14)
    drum(b, "soot_brick", 0, 0, 1.5, 1.62, 41.4, 42.0, 14)
    b.ring("dark", 0, 0, 1.62, 1.62, 41.9, 42.0, 14, True)
    for y in (8, 14, 20, 26, 32):
        drum(b, "iron", 0, 0, radius(y) + .05, radius(y) + .05, y, y + .18, 14)
    for k in range(34):   # climbing irons up one side
        y = 3.0 + k * 1.1
        b.box((-.22, y, -radius(y) - .18), (.22, y + .05, -radius(y) + .05), {'+y': "iron", '-z': "iron", '-y': "iron"})
    return b


# ------------------------------------------------------------------ the machine works
def machine_works():
    """The machine shop (48 x 24 m): six saw-teeth of north light over two lines of lathes, an
    overhead shaft, a foreman's office and three roller doors onto the yard."""
    b = materials(kit.Builder(), "concrete", "brick", "liner", "stone", "tin", "glazing", "iron", "dark", "yellow", "lathe",
                  "timber", "red", "soot_brick")
    w, d, h, t = 24.0, 12.0, 6.6, .35
    plinth(b, w + 1.0, d + 1.6)
    windows = [(x - 1.6, x + 1.6, 1.3, 4.8) for x in (-20.0, -12.0, -4.0, 4.0, 12.0, 20.0)]
    front = [(x - 2.2, x + 2.2, .15, 4.7) for x in (-16.0, 0.0, 16.0)] + [(x - 1.2, x + 1.2, 1.3, 4.8) for x in (-21.2, -10.8, -5.2, 5.2, 21.2)] + [(9.5, 10.8, .15, 2.55)]
    back = [o for o in windows if o[0] < 18] + [(19.3, 20.7, .15, 2.55)]
    side = [(-8.6, -5.4, 1.3, 4.8), (-1.6, 1.6, 1.3, 4.8), (5.4, 8.6, 1.3, 4.8)]
    kit.wall_with_openings(b, 'x', -d, (-w, w), h, t, front, "brick", "liner", -1, .15)
    kit.wall_with_openings(b, 'x', d, (-w, w), h, t, back, "brick", "liner", +1, .15)
    kit.wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, side, "brick", "liner", -1, .15)
    kit.wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, side, "brick", "liner", +1, .15)
    for group, axis, face, out in ((front, 'x', -d, -1), (back, 'x', d, 1), (side, 'z', -w, -1), (side, 'z', w, 1)):
        lintels(b, group, axis, face, out)
        sash(b, [o for o in group if o[2] > 1], axis, face - out * t / 2)
    for x in (-24.0, -8.0, 8.0, 24.0):
        for z, out in ((-d, -1), (d, 1)):
            b.solid((max(-w, x - .4), .15, min(z, z + out * .4)), (min(w, x + .4), h, max(z, z + out * .4)), "soot_brick")
    for z0, z1 in ((-d - .5, -d + .05), (d - .05, d + .5)):
        b.solid((-w - .1, h - .1, z0), (w + .1, h + .25, z1), "stone")
    # The saw-teeth: glass standing on the valley, tin sloping back down to the next.
    tooth, rise = 8.0, 2.9
    for k in range(6):
        x0 = -w + k * tooth
        x1 = x0 + tooth
        b.box((x0, h, -d), (x0 + .12, h + rise, d), {'-x': "glazing", '+x': "glazing"})
        b.solid((x0 - .06, h + rise, -d - .3), (x0 + .3, h + rise + .2, d + .3), "iron")
        sheet(b, "tin", [(x0 + .1, h + rise + .1, -d - .3), (x0 + .1, h + rise + .1, d + .3), (x1, h + .15, d + .3), (x1, h + .15, -d - .3)])
        for z in (-d, d):
            triangle(b, "brick", (x0, h, z), (x1, h, z), (x0, h + rise, z))
        if k:
            b.solid((x0 - .15, h - .5, -d + t), (x0 + .15, h, d - t), "iron")
            for z in (-4.0, 4.0):
                if z < 0 and k % 2:   # no post behind a roller door: the girder below spans it
                    continue
                b.box((x0 - .14, .15, z - .14), (x0 + .14, h - .5, z + .14), {s: "iron" for s in SIDES})
    b.solid((-w + t, h - .9, -4.14), (w - t, h - .5, -3.86), "iron")
    # The line shaft and its pulleys, then the lathes: bed, headstock, chuck, tray.
    for z in (-4.0, 4.0):
        limb(b, "iron", (-20.0, 5.4, z), (12.0, 5.4, z), .07, sides=5)
    for row, z in enumerate((-4.0, 4.0)):
        for k in range(5):
            x = -20.0 + k * 8.0 + 4.0 * (row == 1 and k < 4)
            if x > 11 and z > 0:   # the office stands here
                continue
            if (abs(x) < 3.4 and z < 0) or (abs(x + 16) < 3.0 and z < 0):
                x += 3.6
            b.solid((x - 1.5, .15, z - .35), (x + 1.5, .85, z + .35), "lathe")
            b.solid((x - 1.5, .85, z - .3), (x - .7, 1.55, z + .3), "lathe")
            limb(b, "iron", (x - .7, 1.2, z), (x - .4, 1.2, z), .24, sides=8)
            limb(b, "iron", (x - .4, 1.2, z), (x + .9, 1.2, z), .07, sides=6)
            b.solid((x + .8, .85, z - .22), (x + 1.3, 1.4, z + .22), "lathe")
            b.solid((x - 1.62, .15, z - .5), (x + 1.62, .3, z - .35), "yellow")
            limb(b, "dark", (x - 1.1, 5.4, z - .12), (x - 1.1, 5.4, z + .12), .38, sides=10)
            for s in (-.2, .2):
                beam(b, "dark", (x - 1.1 + s, 1.5, z), (x - 1.1 + s, 5.4, z), .05)
    # Benches and stock along the back wall, lockers by the back door, the foreman's office.
    for x in (-19.0, -12.5, -6.0, .5):
        b.solid((x - 2.2, .95, 10.2), (x + 2.2, 1.05, 11.4), "timber")
        for dx in (-2.0, 2.0):
            b.solid((x + dx - .08, .15, 10.4), (x + dx + .08, .95, 11.3), "iron")
        b.solid((x - 1.5, 1.05, 10.7), (x - 1.1, 1.35, 11.1), "red")
        b.solid((x + .4, 1.05, 10.6), (x + 1.4, 1.2, 11.0), "iron")
    for k in range(5):
        b.solid((22.9, .15, -5.0 + k * .62), (23.6, 2.0, -4.44 + k * .62), "lathe" if k % 2 else "iron")
    office = [(16.9, 18.1, .15, 2.35), (18.9, 21.8, 1.1, 2.4)]
    kit.wall_with_openings(b, 'x', 4.6, (14.0, w - t), 3.0, .12, office, "timber", "liner", -1, .15)
    kit.wall_with_openings(b, 'z', 14.0, (4.72, 9.2), 3.0, .12, [(5.6, 8.2, 1.1, 2.4)], "timber", "liner", -1, .15)
    kit.wall_with_openings(b, 'x', 9.2, (14.0, w - t), 3.0, .12, [(16.9, 18.1, .15, 2.35)], "timber", "liner", +1, .15)
    b.solid((13.9, 3.0, 4.5), (w - t, 3.12, 9.3), "timber")
    b.solid((18.4, .85, 7.6), (20.8, .95, 8.7), "timber")
    for dx in (18.5, 20.6):
        b.solid((dx, .15, 7.7), (dx + .1, .85, 8.6), "timber")
    return b


# ------------------------------------------------------------------ the east yards
WAREHOUSE_FLOOR = 1.1


def warehouse():
    """The goods warehouse (44 x 20 m) on a 1.1 m loading dock (dock_steps() climbs to it): five doors
    onto the dock under a long canopy, racking inside, and ROKA painted on the gables."""
    b = materials(kit.Builder(), "concrete", "brick", "liner", "stone", "tin", "iron", "dark", "timber", "yellow", "canvas",
                  "soot_brick", "red")
    b.material("painted", lettering("ROKA", (126, 60, 46), (226, 216, 192)), 1, 1)
    w, d, t, f = 22.0, 10.0, .4, WAREHOUSE_FLOOR
    h = 8.4
    # Floor and dock in one slab; the dock runs 3.4 m out in front.
    b.box((-w, 0, -d - 3.4), (w, f, d + 3.4), {**{s: "concrete" for s in SIDES}, '+y': "concrete"})
    doors = [(x - 1.7, x + 1.7, f, f + 3.5) for x in (-16.8, -8.4, 0.0, 8.4, 16.8)]
    upper = [(x - .9, x + .9, 5.9, 7.3) for x in (-19.0, -12.6, -4.2, 4.2, 12.6, 19.0)]
    back_doors = [(-12.0, -10.6, f, f + 2.4), (10.6, 12.0, f, f + 2.4)]
    kit.wall_with_openings(b, 'x', -d, (-w, w), h, t, doors + upper, "brick", "liner", -1, f)
    kit.wall_with_openings(b, 'x', d, (-w, w), h, t, upper + back_doors, "brick", "liner", +1, f)
    for s, out in ((-1, -1), (1, 1)):
        kit.wall_with_openings(b, 'z', s * w, (-d + t, d - t), h, t, [], "brick", "liner", out, f)
    for group, face, out in ((doors + upper, -d, -1), (upper + back_doors, d, 1)):
        lintels(b, group, 'x', face, out)
        sash(b, [o for o in group if o[2] > 5], 'x', face - out * t / 2)
    for x in (-21.6, -12.6, -4.2, 4.2, 12.6, 21.6):
        b.solid((x - .4, f, d), (x + .4, h, d + .35), "soot_brick")
    # Stepped gables with the city's name, and a low tin roof between them.
    for s in (-1, 1):
        x0, x1 = sorted((s * w, s * (w - t)))
        for half, y0, y1 in ((d, h, h + .9), (6.4, h + .9, h + 2.0), (2.8, h + 2.0, h + 3.0)):
            b.box((x0, y0, -half), (x1, y1, half), {**{q: "brick" for q in SIDES}, '+y': "stone"})
            b.solid((x0 - .08 if s < 0 else x0, y1, -half - .1), (x1 if s < 0 else x1 + .08, y1 + .16, half + .1), "stone")
        x = s * (w + .02)
        z = -5.6 * s   # (left to right for whoever faces the gable)
        kit.panel(b, "painted", (x, 7.9, -z), (x, 7.9, z), (x, 5.1, z), (x, 5.1, -z), (s, 0, 0))
        sheet(b, "tin", [(-w + t, h, s * (d + .3)), (w - t, h, s * (d + .3)), (w - t, h + 2.2, 0), (-w + t, h + 2.2, 0)])
    for x in (-12.6, -4.2, 4.2, 12.6):
        b.solid((x - .12, h - .5, -d + t), (x + .12, h - .2, d - t), "iron")
        for s in (-1, 1):
            beam(b, "iron", (x, h - .2, s * 9.4), (x, h + 2.0, 0), .16)
        for z in (-3.2, 3.2):
            b.box((x - .14, f, z - .14), (x + .14, h - .5, z + .14), {q: "iron" for q in SIDES})
    # The canopy over the dock, hung on rods; bumpers and bollards at the edge.
    sheet(b, "tin", [(-w, 5.3, -d), (w, 5.3, -d), (w, 4.9, -d - 3.3), (-w, 4.9, -d - 3.3)])
    b.solid((-w, 4.7, -d - 3.38), (w, 4.95, -d - 3.24), "iron")
    for x in (-21.0, -12.6, -4.2, 4.2, 12.6, 21.0):
        beam(b, "iron", (x, 4.9, -d - 3.1), (x, 7.6, -d), .07)
    for x in (-16.8, -8.4, 0.0, 8.4, 16.8):
        for s in (-1.4, 1.4):
            b.solid((x + s - .18, .35, -d - 3.4), (x + s + .18, .95, -d - 3.39), "dark")
        b.solid((x - 1.7, f, -d - 3.35), (x + 1.7, f + .01, -d - 3.1), "yellow")
    # Racking down the middle, crates and sacks; three clear aisles, and nothing before a door.
    for x in (-12.6, -4.2, 4.2, 12.6):
        for lx in (-2.0, 0.0, 2.0):
            for z in (-.6, .6):
                b.box((x + lx - .06, f, z - .06), (x + lx + .06, f + 4.2, z + .06), {q: "yellow" for q in SIDES})
        for level in (.12, 1.5, 2.9):
            b.solid((x - 2.1, f + level, -.7), (x + 2.1, f + level + .08, .7), "timber")
        for j, level in enumerate((.2, 1.58, 2.98)):
            for k in range(3):
                if (j + k + int(x)) % 4 == 0:
                    continue
                cx = x - 1.35 + k * 1.35
                b.solid((cx - .5, f + level, -.55), (cx + .5, f + level + .85, .55), ("timber", "canvas", "red")[(j * 2 + k + int(abs(x))) % 3])
    for x, z in ((-19.6, 7.6), (-6.0, 8.2), (5.2, 8.0), (18.8, 7.4), (19.8, -7.6), (-20.2, -7.4)):
        for k, (dx, dz, dy) in enumerate(((0, 0, 0), (1.1, .1, 0), (.5, 0, .95))):
            b.solid((x + dx - .5, f + dy, z + dz - .5), (x + dx + .5, f + dy + .95, z + dz + .5), "timber" if k != 1 else "canvas")
    return b


def dock_steps():
    """Six steps up to the warehouse dock, 2.4 m wide, climbing toward +Z, railed."""
    b = materials(kit.Builder(), "concrete", "yellow")
    for k in range(5):
        y = WAREHOUSE_FLOOR * (k + 1) / 6
        b.solid((-1.25, 0, -.8 + k * .32), (1.25, y, -.8 + (k + 1) * .32), "concrete")
    for x in (-1.2, 1.2):
        rail(b, "yellow", (x, .12, -.76), (x, .92, .76), .95, 1.6)
    return b


def water_tower():
    """The yards' riveted water tower: 26 m, ROKA round the tank in cream on green."""
    b = materials(kit.Builder(), "concrete", "iron", "plate", "green", "yellow", "grate", "red")
    b.material("name", lettering("ROKA", (28, 88, 60), (238, 228, 198), 256, 64), 1, 1)
    plinth(b, 5.0, 5.0, top=.4)
    legs = 6
    r_foot, r_top, deck = 4.3, 3.1, 17.0
    foot = [(r_foot * math.sin(2 * math.pi * k / legs), .4, r_foot * math.cos(2 * math.pi * k / legs)) for k in range(legs)]
    head = [(r_top * math.sin(2 * math.pi * k / legs), deck, r_top * math.cos(2 * math.pi * k / legs)) for k in range(legs)]
    at = lambda k, f: tuple(foot[k % legs][i] + (head[k % legs][i] - foot[k % legs][i]) * f for i in range(3))
    for k in range(legs):
        beam(b, "iron", foot[k], head[k], .3)
        for f0, f1 in ((0, .33), (.33, .66), (.66, 1)):
            beam(b, "iron", at(k, f0), at(k + 1, f1), .09)
            beam(b, "iron", at(k + 1, f0), at(k, f1), .09)
            beam(b, "iron", at(k, f1), at(k + 1, f1), .16)
    limb(b, "plate", (0, .4, 0), (0, deck, 0), .5, sides=8)
    drum(b, "green", 0, 0, .6, 3.6, 16.6, 18.2, 18)
    drum(b, "green", 0, 0, 3.6, 3.6, 18.2, 19.4, 18)
    # The name, twice round: a band with its own UVs so the letters read left to right from outside.
    sides, y0, y1 = 24, 19.4, 21.8
    for k in range(sides):
        a0, a1 = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
        mid = (a0 + a1) / 2
        corners = [(3.62 * math.sin(a0), y0, 3.62 * math.cos(a0)), (3.62 * math.sin(a1), y0, 3.62 * math.cos(a1)),
                   (3.62 * math.sin(a1), y1, 3.62 * math.cos(a1)), (3.62 * math.sin(a0), y1, 3.62 * math.cos(a0))]
        u0, u1 = 2 * k / sides, 2 * (k + 1) / sides
        b.raw("name", corners, (math.sin(mid), 0, math.cos(mid)), [(u0, 1), (u1, 1), (u1, 0), (u0, 0)])
    drum(b, "green", 0, 0, 3.6, 3.6, 21.8, 23.0, 18)
    drum(b, "plate", 0, 0, 3.8, .3, 23.0, 25.2, 18)
    drum(b, "red", 0, 0, .18, .18, 25.2, 26.0, 6, True)
    drum(b, "grate", 0, 0, 3.55, 4.5, 18.15, 18.2, 18)
    ring = [(4.45 * math.sin(2 * math.pi * k / 12), 18.2, 4.45 * math.cos(2 * math.pi * k / 12)) for k in range(13)]
    for p0, p1 in zip(ring, ring[1:]):
        rail(b, "yellow", p0, p1, 1.0, 3)
    return b


def stock_crane():
    """A goliath crane astride a steel stockyard: 16 m of span over coils, plate and girders."""
    b = materials(kit.Builder(), "concrete", "yellow", "dark", "iron", "rust", "plate", "red", "timber")
    plinth(b, 9.0, 14.0, top=.1)
    for x in (-8.2, 8.2):
        b.solid((x - .1, .1, -13.8), (x + .1, .2, 13.8), "iron")
        for z in (-5.6, -.6):
            beam(b, "yellow", (x, .9, z), (x, 10.4, -3.1 + (z + 3.1) * .35), .55)
        b.solid((x - .35, .2, -6.4), (x + .35, .95, .2), "dark")
        b.solid((x - .2, 5.0, -4.9), (x + .2, 5.4, -1.3), "yellow")
    for z in (-4.0, -2.2):
        b.solid((-8.9, 10.2, z - .35), (8.9, 11.5, z + .35), "yellow")
    b.solid((-8.9, 11.5, -4.4), (-6.4, 13.2, -1.8), "red")
    b.solid((1.4, 11.5, -4.3), (4.2, 12.4, -1.9), "dark")
    b.solid((7.0, 7.6, -4.3), (8.6, 10.1, -1.9), "red")
    for z in (-3.6, -2.6):
        beam(b, "dark", (2.8, 5.4, z), (2.8, 11.5, z), .09)
    b.solid((-.2, 5.1, -3.3), (5.8, 5.5, -2.9), "yellow")
    # Coils in cradles, plate in stacks, girders on sleepers: rows with aisles to walk.
    for k in range(4):
        for j in range(3):
            limb(b, "plate" if (k + j) % 3 else "rust", (-6.4 + j * 2.1, 1.0, 3.2 + k * 2.6), (-4.8 + j * 2.1, 1.0, 3.2 + k * 2.6), .9, sides=10)
    for j in range(2):
        limb(b, "plate", (-5.3 + j * 2.1, 2.55, 4.5), (-3.7 + j * 2.1, 2.55, 4.5), .9, sides=10)
    for k, (z, n) in enumerate(((-11.6, 5), (-8.8, 3))):
        for j in range(n):
            b.solid((-6.0 + .1 * (j % 2), .1 + j * .24, z - 1.0), (-.8 + .1 * (j % 2), .28 + j * .24, z + 1.0), "rust" if j % 2 else "plate")
    for j in range(5):
        for k in range(3 if j < 4 else 1):
            x, y = 2.4 + j * .75, .25 + k * .5
            b.solid((x - .25, y, -12.4), (x + .25, y + .07, 12.4 - 14.6), "rust")
            b.solid((x - .04, y + .07, -12.4), (x + .04, y + .38, 12.4 - 14.6), "rust")
            b.solid((x - .25, y + .38, -12.4), (x + .25, y + .45, 12.4 - 14.6), "rust")
    for z in (3.6, 8.6):
        b.solid((1.6, .1, z - 1.5), (6.4, .3, z + 1.5), "timber")
        b.solid((2.2, .3, z - 1.1), (5.8, 1.5, z + 1.1), "dark" if z < 5 else "plate")
    return b


def ore_siding():
    """A works siding: 40 m of track, a buffer stop at each end, and three hoppers of ore and coal."""
    b = materials(kit.Builder(), "timber", "iron", "rust", "dark", "coal", "red")
    b.material("ballast", kit.gravel_roof(), 2, 2)
    b.box((-2.0, 0, -20.0), (2.0, .12, 20.0), {'+y': "ballast", **{s: "ballast" for s in SIDES}})
    for k in range(50):
        z = -19.6 + k * .8
        b.box((-1.25, .1, z - .12), (1.25, .2, z + .12), {'+y': "timber", '+z': "timber", '-z': "timber"})
    for x in (-.75, .75):
        b.solid((x - .05, .2, -19.6), (x + .05, .34, 19.6), "iron")
    for z in (-19.4, 19.4):
        for x in (-.75, .75):
            b.solid((x - .15, .2, z - .3), (x + .15, 1.2, z + .3), "iron")
        b.solid((-1.4, .95, z - .2), (1.4, 1.35, z + .2), "red")
    for k, zc in enumerate((-11.6, -2.6, 6.4)):
        b.solid((-1.2, .95, zc - 3.9), (1.2, 1.2, zc + 3.9), "dark")
        for z in (zc - 2.7, zc + 2.7):
            for x in (-.75, .75):
                limb(b, "iron", (x - .07, .76, z), (x + .07, .76, z), .42, sides=10)
        for s in (-1, 1):   # sloping hopper sides
            sheet(b, "rust", [(s * .8, 1.2, zc - 3.6), (s * .8, 1.2, zc + 3.6), (s * 1.55, 2.9, zc + 3.6), (s * 1.55, 2.9, zc - 3.6)])
            sheet(b, "rust", [(-.8, 1.2, zc + s * 3.6), (.8, 1.2, zc + s * 3.6), (1.55, 2.9, zc + s * 3.6), (-1.55, 2.9, zc + s * 3.6)])
        for s in (-1, 1):
            sheet(b, "coal" if k == 1 else "rust", [(s * 1.5, 2.7, zc - 3.55), (s * 1.5, 2.7, zc + 3.55), (0, 3.35, zc + 2.6), (0, 3.35, zc - 2.6)])
    return b


def works_gate():
    """The gate over the works road: brick piers, a riveted girder for the name, a gear and the
    green star above it, low walls either side. Authored along X; the road runs along Z, 13 m clear."""
    b = materials(kit.Builder(), "brick", "stone", "iron", "green", "plate", "red", "dark")
    for s in (-1, 1):
        x = s * 7.6
        b.box((x - 1.0, 0, -.8), (x + 1.0, 7.2, .8), {q: "brick" for q in SIDES})
        b.solid((x - 1.15, 7.2, -.95), (x + 1.15, 7.6, .95), "stone")
        b.solid((x - 1.15, 0, -.95), (x + 1.15, .7, .95), "stone")
        b.solid((x - .3, 7.6, -.3), (x + .3, 8.5, .3), "red")
        x0, x1 = sorted((s * 8.6, s * 20.0))
        b.box((x0, 0, -.25), (x1, 1.9, .25), {q: "brick" for q in SIDES})
        b.solid((x0, 1.9, -.35), (x1, 2.1, .35), "stone")
    b.solid((-6.6, 5.6, -.3), (6.6, 6.9, .3), "plate")
    for y in (5.45, 6.9):
        b.solid((-6.6, y, -.42), (6.6, y + .15, .42), "iron")
    # The gear, a star at its hub, readable from both sides.
    cy, r = 8.3, 1.15
    for k in range(12):
        a0, a1 = 2 * math.pi * k / 12, 2 * math.pi * (k + 1) / 12
        beam(b, "iron", (r * math.cos(a0), cy + r * math.sin(a0), 0), (r * math.cos(a1), cy + r * math.sin(a1), 0), .24)
        m = (a0 + a1) / 2
        beam(b, "iron", (r * math.cos(m), cy + r * math.sin(m), 0), (1.45 * math.cos(m), cy + 1.45 * math.sin(m), 0), .26)
    for out in (-1, 1):
        kit.star(b, "green", 0, cy, out * .1, .95, .38, out)
    return b


# ------------------------------------------------------------------ the square and the flats
def figure(b, x, y, z, scale, pose):
    """A bronze figure in a few chunky limbs, facing -Z. pose: joints for the arms and legs."""
    m = "bronze"
    q = lambda px, py, pz: (x + px * scale, y + py * scale, z + pz * scale)
    limb(b, m, q(0, .92, 0), q(0, 1.48, -.02), .17 * scale, .25 * scale, 7)
    limb(b, m, q(0, 1.48, -.02), q(0, 1.6, -.02), .23 * scale, .08 * scale, 7)
    limb(b, m, q(0, 1.58, -.02), q(0, 1.7, -.04), .07 * scale, sides=6)
    limb(b, m, q(0, 1.66, -.04), q(0, 1.93, -.05), .12 * scale, .1 * scale, 8)
    if pose.get("cap"):
        limb(b, m, q(0, 1.88, -.05), q(0, 1.97, -.06), .16 * scale, .13 * scale, 8)
        limb(b, m, q(0, 1.89, -.1), q(0, 1.88, -.26), .1 * scale, .08 * scale, 6)
    if pose.get("skirt"):
        limb(b, m, q(0, 1.02, 0), q(0, .42, .02), .18 * scale, .33 * scale, 8)
    for hip, knee, foot in pose["legs"]:
        limb(b, m, q(*hip), q(*knee), .11 * scale, .085 * scale)
        limb(b, m, q(*knee), q(*foot), .085 * scale, .065 * scale)
        limb(b, m, q(foot[0], foot[1] + .04, foot[2] + .05), q(foot[0], foot[1] + .03, foot[2] - .2), .07 * scale, .05 * scale)
    for shoulder, elbow, hand in pose["arms"]:
        limb(b, m, q(*shoulder), q(*elbow), .085 * scale, .07 * scale)
        limb(b, m, q(*elbow), q(*hand), .07 * scale, .05 * scale)
        limb(b, m, q(*hand), along(q(*hand), unit(sub(q(*hand), q(*elbow))), .1 * scale), .065 * scale, .05 * scale)


def workers_monument():
    """Placo de la Laboristoj's monument, built round the square's own plinth and pillar: red granite
    facing, steps and flower beds, and two bronze workers under the green star."""
    b = materials(kit.Builder(), "granite", "stone", "bronze", "green", "iron")
    b.material("soil", kit.flat((74, 56, 42), 6, 961), 1, 1)
    b.material("leaf", kit.flat((58, 112, 56), 12, 963), .5, .5)
    b.material("bloom", kit.flat((196, 44, 40), 14, 965), .5, .5)
    # A kerbed bed round the plinth (which is 7 m square), open on the four paths.
    for sx in (-1, 1):
        for sz in (-1, 1):
            x0, x1 = sorted((sx * 1.6, sx * 5.2))
            z0, z1 = sorted((sz * 3.55, sz * 5.2))
            beds = [((x0, z0), (x1, z1))]
            x0, x1 = sorted((sx * 3.55, sx * 5.2))
            z0, z1 = sorted((sz * 1.6, sz * 3.55))
            beds.append(((x0, z0), (x1, z1)))
            for (xa, za), (xb, zb) in beds:
                b.box((xa, 0, za), (xb, .4, zb), {**{s: "stone" for s in SIDES}, '+y': "stone"})
                b.box((xa + .15, .4, za + .15), (xb - .15, .44, zb - .15), {'+y': "soil"})
                nx, nz = max(1, int((xb - xa - .3) / .6)), max(1, int((zb - za - .3) / .6))
                for i in range(nx):
                    for j in range(nz):
                        px, pz = xa + .15 + (xb - xa - .3) * (i + .5) / nx, za + .15 + (zb - za - .3) * (j + .5) / nz
                        b.box((px - .2, .42, pz - .2), (px + .2, .66, pz + .2), {**{s: "leaf" for s in SIDES}, '+y': "bloom" if (i + j) % 2 else "leaf"})
    # Granite round the pillar (2 m square, its top 4.5 m above the paving).
    b.box((-1.7, .6, -1.7), (1.7, 1.2, 1.7), {**{s: "granite" for s in SIDES}, '+y': "granite"})
    b.box((-1.25, 1.2, -1.25), (1.25, 4.3, 1.25), {s: "granite" for s in SIDES})
    b.solid((-1.6, 4.3, -1.6), (1.6, 4.75, 1.6), "granite")
    for s in (-1, 1):   # a bronze gear on the front and the back
        for k in range(10):
            a0, a1 = 2 * math.pi * k / 10, 2 * math.pi * (k + 1) / 10
            beam(b, "bronze", (.62 * math.cos(a0), 2.9 + .62 * math.sin(a0), s * 1.29), (.62 * math.cos(a1), 2.9 + .62 * math.sin(a1), s * 1.29), .16)
        kit.star(b, "green", 0, 2.9, s * 1.29, .46, .18, s)
    # The smith, hammer on his shoulder; the machinist, lifting the star.
    figure(b, -.62, 4.7, .05, 1.55, {
        "cap": True,
        "legs": [((-.11, .95, 0), (-.15, .5, -.12), (-.16, .02, -.08)), ((.11, .95, 0), (.15, .5, .08), (.18, .02, .22))],
        "arms": [((-.27, 1.46, 0), (-.42, 1.2, -.1), (-.3, 1.36, -.3)), ((.27, 1.46, 0), (.36, 1.18, .02), (.3, .92, -.12))]})
    hx, hy, hz = -.62 - .3 * 1.55, 4.7 + 1.36 * 1.55, .05 - .3 * 1.55
    limb(b, "bronze", (hx + .06, hy - .35, hz - .16), (hx - .3, hy + .82, hz + .62), .045, sides=5)
    limb(b, "bronze", (hx - .62, hy + .8, hz + .6), (hx + .02, hy + .86, hz + .64), .17, sides=4)
    figure(b, .66, 4.7, .05, 1.48, {
        "skirt": True,
        "legs": [((-.1, .6, 0), (-.11, .36, -.06), (-.12, .02, -.06)), ((.1, .6, 0), (.12, .36, .06), (.13, .02, .14))],
        "arms": [((.25, 1.46, 0), (.36, 1.78, -.04), (.26, 2.12, -.06)), ((-.25, 1.46, 0), (-.36, 1.2, .02), (-.3, .96, -.1))]})
    sx, sy = .66 + .26 * 1.48, 4.7 + 2.3 * 1.48
    limb(b, "bronze", (sx, sy - .3, -.04), (sx, sy + .1, -.04), .05, sides=5)
    for out in (-1, 1):
        kit.star(b, "green", sx, sy + .62, -.04 + out * .05, .62, .25, out)
    return b


def courtyard():
    """The worker flats' yard: washing on two lines, a carpet-beating frame, a bench each side."""
    b = materials(kit.Builder(), "iron", "timber", "stone", "red", "white", "green", "canvas")
    b.material("blue", kit.flat((70, 104, 150), 6, 967), 1, 1)
    # A planter at each corner holds the bounds: the yard is 5 x 11 m.
    for x in (-1.95, 1.95):
        for z in (-5.2, 5.2):
            b.solid((x - .55, 0, z - .3), (x + .55, .38, z + .3), "stone")
            b.solid((x - .45, .38, z - .2), (x + .45, .62, z + .2), "green")
    for z in (-4.4, .9):
        b.box((-.06, 0, z - .06), (.06, 2.2, z + .06), {s: "iron" for s in SIDES})
        b.solid((-1.1, 2.1, z - .04), (1.1, 2.2, z + .04), "iron")
    washing = ["white", "blue", "red", "white", "canvas", "green"]
    for i, x in enumerate((-.95, .95)):
        beam(b, "white", (x, 2.16, -4.4), (x, 2.16, .9), .025)
        for k in range(5):
            z = -3.95 + k * 1.0
            drop = (.95, .7, 1.15, .8, 1.0)[(k + i * 2) % 5]
            sheet(b, washing[(k + i * 3) % 6], [(x, 2.14, z), (x, 2.14, z + .72), (x + .05, 2.14 - drop, z + .7), (x + .05, 2.14 - drop, z + .02)])
    # The carpet frame every Slavic courtyard has, a rug over it.
    for x in (-1.2, 1.2):
        b.box((x - .06, 0, 3.24), (x + .06, 1.9, 3.36), {s: "iron" for s in SIDES})
    b.solid((-1.3, 1.85, 3.25), (1.3, 1.95, 3.35), "iron")
    for s in (-1, 1):
        sheet(b, "red", [(-.8, 1.97, 3.3), (.5, 1.97, 3.3), (.5, .8, 3.3 + s * .1), (-.8, .8, 3.3 + s * .1)])
    for x in (-2.1, 2.1):
        b.solid((x - .22, .4, -1.8), (x + .22, .48, .2), "timber")
        for z in (-1.6, 0.0):
            b.solid((x - .18, 0, z - .06), (x + .18, .4, z + .06), "stone")
    return b


def works_apron(half_x, half_z):
    """The works yard's concrete: a slab 6 cm proud with a skirt for the land that falls away."""
    b = materials(kit.Builder(), "concrete")
    b.box((-half_x, -.5, -half_z), (half_x, .06, half_z), {'+y': "concrete", **{s: "concrete" for s in SIDES}})
    return b


PIECES = {
    "steelworks": steelworks,
    "blast_furnace": blast_furnace,
    "smokestack": smokestack,
    "machine_works": machine_works,
    "warehouse": warehouse,
    "dock_steps": dock_steps,
    "water_tower": water_tower,
    "stock_crane": stock_crane,
    "ore_siding": ore_siding,
    "works_gate": works_gate,
    "workers_monument": workers_monument,
    "courtyard": courtyard,
    "works_apron": lambda: works_apron(36.5, 50.5),
}


def finish(name, b):
    points = [p for prim in b.prims.values() for p in prim[0]]
    lo = [min(p[i] for p in points) for i in range(3)]
    hi = [max(p[i] for p in points) for i in range(3)]
    for i in (0, 2):
        if abs(lo[i] + hi[i]) > .002:
            raise SystemExit(f"{name}: bounds not centred on axis {'xyz'[i]}: {lo[i]:.3f}..{hi[i]:.3f}")
    triangles = sum(len(prim[3]) // 3 for prim in b.prims.values())
    return b.glb(name), [hi[i] - lo[i] for i in range(3)], triangles


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="verify the committed files instead of writing")
    check = parser.parse_args().check
    OUT.mkdir(parents=True, exist_ok=True)
    stale = 0
    for name, build in PIECES.items():
        data, size, triangles = finish(name, build())
        path = OUT / f"{name}.glb"
        if check:
            same = path.is_file() and path.read_bytes() == data
            stale += not same
            if not same:
                print(f"{path.name}: out of date")
        else:
            path.write_bytes(data)
            print(f"{name:18} {size[0]:7.3f} x {size[1]:7.3f} x {size[2]:7.3f} m  {triangles:6} tris  {len(data) // 1024:5} KB")
    if check:
        print("roka models:", "stale" if stale else "up to date")
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main())
