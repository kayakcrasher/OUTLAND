#!/usr/bin/env python3
"""Fora Haveno's own pieces, built from OUTLAND's city kit materials (standard library only).

Writes assets/fora-haveno/city/*.glb and ground/*.glb (shops are told by the /city/ model round them,
so a paving a doorstep lies on is kept out of there): the quay, the mole, the lighthouse (you can climb it), the
square and its steps, the flags before the terraces, a fourth terrace, the boat repair shed, the towboat and
the lighthouse keepers' house. Every texture is drawn here or by
tools/generate_city_kit.py; nothing is downloaded. Units: metres, Y up.

One frame for all of them, the town's (include/outland/world/fora_haveno/Town.hpp): x along the quay,
z inland from its face, so the sea is at -Z. y = 0 is the level of the quay street, 3 m over the sea.

Run: python3 tools/fora_haveno_models.py [--check]
"""
import argparse
import math
from pathlib import Path
import random
import sys

import generate_boat_models as boats
import generate_city_kit as kit
from roka_models import limb, beam, sheet

OUT = Path(__file__).resolve().parents[1] / "assets/fora-haveno"
SEA = -3.0

# The town's plan (as Town.hpp has it).
QUAY_HALF, QUAY_DEEP, QUAY_TOP = 98.0, 24.0, .12
TOWBOAT_BOW, TOWBOAT_DECK = -81.2 + 6.75, 1.62    # Town.hpp's towboat: her stem, and her foredeck over the water
STAGE_END = -47.0          # the landing stage runs along the quay from the water stair to here
MOLE = ((-94.0, 0.0), (-94.0, -84.0), (-26.0, -106.0))     # root, elbow, head
MOLE_HALF, HEAD = 4.0, 9.5
SQUARE_HALF, SQUARE_Z0, SQUARE_STEP, SQUARE_Z1 = 25.0, 34.5, 52.0, 80.0
SQUARE_RISE = 2.6                                          # the upper town over the quay

GRANITE = (170, 168, 160)
GREEN = (34, 104, 66)


# ------------------------------------------------------------------ helpers
def strip(b, material, p0, p1, half, y0, y1, faces="top both"):
    """A straight wall or pavement from p0 to p1 (x, z), `half` either side of the line."""
    dx, dz = p1[0] - p0[0], p1[1] - p0[1]
    length = math.hypot(dx, dz)
    dx, dz = dx / length, dz / length
    nx, nz = -dz * half, dx * half
    a, c = (p0[0] + nx, p0[1] + nz), (p1[0] + nx, p1[1] + nz)
    d, e = (p0[0] - nx, p0[1] - nz), (p1[0] - nx, p1[1] - nz)
    out = lambda q: q if kit.facing(q[0], q[1]) else (q[0][::-1], q[1])
    quads = []
    if "top" in faces:
        quads.append(([(a[0], y1, a[1]), (c[0], y1, c[1]), (e[0], y1, e[1]), (d[0], y1, d[1])], (0, 1, 0)))
    if "both" in faces:
        quads.append(([(a[0], y0, a[1]), (c[0], y0, c[1]), (c[0], y1, c[1]), (a[0], y1, a[1])], (-dz, 0, dx)))
        quads.append(([(d[0], y0, d[1]), (e[0], y0, e[1]), (e[0], y1, e[1]), (d[0], y1, d[1])], (dz, 0, -dx)))
    if "ends" in faces:
        quads.append(([(a[0], y0, a[1]), (d[0], y0, d[1]), (d[0], y1, d[1]), (a[0], y1, a[1])], (-dx, 0, -dz)))
        quads.append(([(c[0], y0, c[1]), (e[0], y0, e[1]), (e[0], y1, e[1]), (c[0], y1, c[1])], (dx, 0, dz)))
    _, tu, tv = b.materials[material]
    for q in quads:
        corners, n = out(q)
        if n[1]:
            uv = [((p[0] * dx + p[2] * dz) / tu, (p[0] * -dz + p[2] * dx) / tv) for p in corners]
        else:
            ux, uz = -n[2], n[0]
            uv = [((p[0] * ux + p[2] * uz) / tu, (y1 - p[1]) / tv) for p in corners]
        b.raw(material, corners, n, uv)


def rock(b, material, x, y, z, size, rng):
    """A rough block: a box with its corners knocked about."""
    turn = rng.random() * math.pi
    c, s = math.cos(turn), math.sin(turn)
    def corner(i, j, k):
        px = (i * .5 + rng.uniform(-.14, .14)) * size
        py = (j * .4 + rng.uniform(-.1, .1)) * size
        pz = (k * .5 + rng.uniform(-.14, .14)) * size
        return (x + px * c + pz * s, y + py, z - px * s + pz * c)
    p = {(i, j, k): corner(i, j, k) for i in (-1, 1) for j in (-1, 1) for k in (-1, 1)}
    middle = (x, y, z)
    for face in ([(-1, 1, -1), (1, 1, -1), (1, 1, 1), (-1, 1, 1)], [(-1, -1, -1), (1, -1, -1), (1, 1, -1), (-1, 1, -1)],
                 [(-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)], [(-1, -1, -1), (-1, -1, 1), (-1, 1, 1), (-1, 1, -1)],
                 [(1, -1, -1), (1, -1, 1), (1, 1, 1), (1, 1, -1)]):
        q = [p[f] for f in face]
        u, v = [tuple(q[k][i] - q[0][i] for i in range(3)) for k in (1, 3)]
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        l = math.sqrt(sum(t * t for t in n))
        n = tuple(t / l for t in n)
        if sum(n[i] * (q[0][i] - middle[i]) for i in range(3)) < 0:
            q, n = q[::-1], tuple(-t for t in n)
        b.raw(material, q, n, [(0, 0), (size / 2, 0), (size / 2, size / 2), (0, size / 2)])


def bollard(b, x, z, y):
    b.ring("iron", x, z, .24, .2, y, y + .58, 8)
    b.ring("iron", x, z, .32, .32, y + .58, y + .7, 8, True)


def bench(b, x, z, y, facing=-1):
    """A bench 1.8 m long on iron legs; its back to +Z (facing -1) or -Z."""
    b.solid((x - .9, y + .42, z - .25), (x + .9, y + .5, z + .25), "bench")
    back = z + .23 if facing < 0 else z - .3
    b.solid((x - .9, y + .55, back), (x + .9, y + .95, back + .07), "bench")
    for dx in (-.75, .65):
        b.solid((x + dx, y, z - .22), (x + dx + .1, y + .42, z + .22), "iron")
        b.solid((x + dx, y + .5, back), (x + dx + .1, y + .95, back + .07), "iron")


def common(b):
    b.material("setts", kit.setts(), 1.2, 1.2)
    b.material("wall", kit.ashlar(1011), 2.4, 2.4)
    b.material("coping", kit.limestone(GRANITE, 1013), 1.2, 1.2)
    b.material("iron", kit.flat((34, 36, 38), 3), 1, 1)
    b.material("bench", kit.wood(), 1, 1)


# ------------------------------------------------------------------ the quay
def harbour_apron():
    """Fora Haveno's quay: 196 x 24 m of granite setts, a coping along the edge, bollards, rings and
    ladders, timber fenders, a stair down to a landing
    stage, a hand crane, net racks, pots, fish boxes and
    benches. The street behind it is flush with its back edge but for a low kerb."""
    b = kit.Builder()
    common(b)
    b.material("timber", kit.flat((92, 70, 50), 8), 1, 2)
    b.material("timber_dark", kit.flat((48, 36, 27), 6), 1, 2)
    b.material("net", kit.flat((70, 96, 88), 12), 1, 1)
    b.material("net_brown", kit.flat((122, 92, 60), 12), 1, 1)
    b.material("pot", kit.flat((150, 118, 76), 10), 1, 1)
    b.material("fishbox", kit.flat((214, 110, 40), 4), 1, 1)
    b.material("fishbox_blue", kit.flat((40, 96, 160), 4), 1, 1)
    b.material("paint", kit.flat(GREEN, 4), 1, 1)
    h, d, top = QUAY_HALF, QUAY_DEEP, QUAY_TOP
    b.box((-h, top - .5, 0), (h, top, d), {'+y': "setts", '+z': "coping"})
    b.box((-h, -11, 0), (h, top, 1.4), {'-z': "wall"})
    for x, side in ((-h, '-x'), (h, '+x')):
        b.box((x if x < 0 else x - 1.2, -11, 0), (x + 1.2 if x < 0 else x, top, d), {side: "wall"})
    b.solid((-h, top - .3, -.1), (h, top + .1, 1.1), "coping")
    x = -h + 6
    while x < h - 2:                                          # fenders
        if not -71 < x < -61:                                 # (none in the stair)
            b.solid((x - .18, -4.6, -.42), (x + .18, top - .3, -.1), "timber")
        x += 6
    for k in range(16):                                      # bollards, a mooring ring between
        x = -h + 9 + k * 12
        bollard(b, x, .75, top + .1)
        if k != 1:                                            # (nor a ring to trip on at its head)
            b.solid((x + 5.6, top - .05, .1), (x + 6.4, top + .14, .18), "iron")
    for x in (-38.0, 6.0, 50.0):                             # ladders
        for side in (-.3, .3):
            b.solid((x + side - .04, -4.5, -.2), (x + side + .04, top + .1, -.1), "iron")
        for y in range(-4, 0):
            b.solid((x - .3, y + .1, -.26), (x + .3, y + .16, -.1), "iron")
    # The stair down along the face, 14 steps, and the timber landing stage at its foot, where the
    # rowing boats lie. A rail guards the drop, open at the stair's head; another runs down the steps.
    x0, count, foot = -70.0, 14, SEA + .4
    for k in range(count):
        y = top - (k + 1) * (top - foot) / count
        b.box((x0 + k * .36, -6, -2.0), (x0 + (k + 1) * .36, y, .02), {'+y': "coping", '-z': "wall", '+x': "coping"})
    end = x0 + count * .36
    b.box((end, -6, -2.0), (end + 3, foot, .02), {'+y': "coping", '-z': "wall", '+x': "wall"})
    for k in range(int((STAGE_END - end - 3) / .4)):
        x = end + 3 + k * .4
        b.solid((x + .015, foot - .08, -2.6), (x + .385, foot, -.45), "timber")
    # (Under the gaps between the boards, a floor: feet are points, and would go through.)
    b.solid((end + 2.95, foot - .1, -2.6), (STAGE_END, foot - .03, -.45), "timber_dark")
    for z in (-2.45, -.7):
        b.solid((end + 3, foot - .3, z - .1), (STAGE_END, foot - .08, z + .1), "timber")
    x = end + 4
    while x < STAGE_END + .1:                                 # its piles, those on the outside to tie up to
        b.solid((x - .13, -8, -2.86), (x + .13, foot + .85, -2.6), "timber")
        b.solid((x - .15, foot + .5, -2.88), (x + .15, foot + .6, -2.58), "coping")
        b.solid((x - .1, -8, -.65), (x + .1, foot - .08, -.45), "timber")
        x += 3.6
    for q0, q1, y0, y1, z in ((x0 + 1.5, end + 3, top + .1, top + .1, .05), (x0 + .2, end, top - .2, foot, -1.9)):
        for up in (.5, 1.0):
            rail(b, (q0, y0 + up, z), (q1, y1 + up, z), .035)
        for k in range(5):
            t = k / 4
            y = y0 + (y1 - y0) * t
            rail(b, (q0 + (q1 - q0) * t, y - .1, z), (q0 + (q1 - q0) * t, y + 1.0, z), .04)
    b.box((x0 - .3, -6, -2.0), (x0 + .02, top, -.06), {'-x': "wall", '-z': "wall", '+y': "coping"})
    # From the stair's head a timber stage at the quay's own level runs across to the towboat's bow, and
    # three steps go down from it to her foredeck: quay, stair and boat are one walk.
    s0, s1, deck, out = TOWBOAT_BOW - .25, x0 - .3, top + .1, -3.9
    n = int((s1 - s0) / .4)
    w = (s1 - s0) / n
    for k in range(n):
        b.solid((s0 + k * w + .012, deck - .1, out), (s0 + (k + 1) * w - .012, deck - .004, -.06), "timber")
    b.solid((s0, deck - .11, out), (s1 + .05, deck - .03, -.06), "timber_dark")
    for z in (out + .15, -1.9, -.55):
        b.solid((s0, deck - .32, z - .1), (s1, deck - .1, z + .1), "timber")
    for x in (s0 + .8, s1 - .15):
        b.solid((x - .15, -9, out - .02), (x + .15, deck - .1, out + .28), "timber")
    aisle, half = -3.2, .47                                   # the towboat's middle line; half the steps' width
    rise = (deck - (SEA + TOWBOAT_DECK)) / 4
    for k in range(3):
        y = deck - (k + 1) * rise
        b.solid((s0 - (k + 1) * .5, y - .07, aisle - half), (s0 - k * .5 + .03, y, aisle + half), "timber")
    for side in (-1, 1):
        z = aisle + side * (half + .04)
        beam(b, "timber", (s0, deck - .2, z), (s0 - 1.55, deck - .2 - 3.1 * rise, z), .09)
        for up in (.5, 1.0):
            rail(b, (s0, deck + up, z), (s0 - 1.45, deck + up - 2.9 * rise, z), .035)
        rail(b, (s0 - 1.45, deck - 3.1 * rise, z), (s0 - 1.45, deck + 1.0 - 2.9 * rise, z), .04)
    for q0, q1 in (((s0 + .05, out + .06), (s1 - .05, out + .06)), ((s1 - .05, out + .06), (s1 - .05, -2.1)), ((s0 + .05, aisle + half + .04), (s0 + .05, -.2)),
                   ((s0 + .05, out + .06), (s0 + .05, aisle - half - .04))):
        for up in (.5, 1.0):
            rail(b, (q0[0], deck + up, q0[1]), (q1[0], deck + up, q1[1]), .035)
        n = max(1, round(math.dist(q0, q1) / 1.3))
        for k in range(n + 1):
            x, z = q0[0] + (q1[0] - q0[0]) * k / n, q0[1] + (q1[1] - q0[1]) * k / n
            rail(b, (x, deck - .1, z), (x, deck + 1.0, z), .04)
    # The hand crane that lands the catch.
    cx, cz = 14.0, 3.4
    b.ring("coping", cx, cz, 1.3, 1.2, top, top + .5, 8, True)
    limb(b, "paint", (cx, top + .5, cz), (cx, top + 5.2, cz), .22, .16, 8)
    limb(b, "paint", (cx, top + 1.5, cz), (cx, top + 5.6, cz - 4.8), .13, .1, 6)
    beam(b, "iron", (cx, top + 5.1, cz), (cx, top + 5.55, cz - 4.7), .06)
    beam(b, "iron", (cx, top + 5.5, cz - 4.75), (cx, top + 2.6, cz - 4.75), .04)
    b.solid((cx - .12, top + 2.3, cz - 4.87), (cx + .12, top + 2.6, cz - 4.63), "iron")
    b.solid((cx - .35, top + 1.0, cz + .15), (cx + .35, top + 1.6, cz + .6), "iron")
    for a in range(8):
        t = math.pi * a / 4
        beam(b, "iron", (cx + .45, top + 1.3, cz + .38), (cx + .45, top + 1.3 + .45 * math.sin(t), cz + .38 + .45 * math.cos(t)), .05)
    # Net racks and heaps of net at the west end; pots and boxes about the crane and the market.
    for k in range(3):
        x = -58 + k * 7.0
        for xx in (x, x + 5.6):
            for zz in (8.0, 11.0):
                b.solid((xx, top, zz), (xx + .14, top + 2.4, zz + .14), "timber")
        net = "net" if k % 2 else "net_brown"
        for zz in (8.0, 11.0):
            b.solid((x, top + 2.3, zz), (x + 5.74, top + 2.42, zz + .14), "timber")
            b.box((x + .2, top + (.5 if zz < 9 else .9), zz + .05), (x + 5.5, top + 2.3, zz + .09), {'-z': net, '+z': net})
        b.solid((x + .5, top, 9.0), (x + 2.5, top + .35, 10.4), net)
    rng = random.Random(1017)
    for k in range(16):
        x, z = rng.uniform(-30, 6) if k < 9 else rng.uniform(19, 26), rng.uniform(4.5, 9)
        for j in range(rng.randint(1, 3)):
            if k % 2:
                b.solid((x, top + j * .6, z), (x + .7, top + j * .6 + .55, z + .9), "pot")
            else:
                b.solid((x, top + j * .32, z), (x + .8, top + j * .32 + .3, z + .55), "fishbox" if j % 2 else "fishbox_blue")
    for x in (-84.0, -20.0, -8.0, 4.0, 62.0, 86.0):
        bench(b, x, 14.5, top)
    return b


# ------------------------------------------------------------------ the mole
def mole():
    """The mole: 84 m out from the quay's west end, then 71 m across the harbour's mouth to a round
    head where the lighthouse stands. Level with the quay; a parapet on the weather side and rough
    stone heaped against it, bollards, lamp standards and ladders on the harbour side."""
    b = kit.Builder()
    common(b)
    b.material("rock", kit.flat((112, 110, 104), 14), 2, 2)
    b.material("rock_dark", kit.flat((84, 84, 80), 14), 2, 2)
    root, elbow, head = MOLE
    top, deep, half = QUAY_TOP, -13.0, MOLE_HALF
    for p0, p1 in ((root, elbow), (elbow, head)):
        strip(b, "setts", p0, p1, half, deep, top, "top")
        strip(b, "wall", p0, p1, half, deep, top, "both")
    for (x, z), r, sides in ((elbow, half / math.cos(math.pi / 16), 16), (head, HEAD, 16)):
        b.ring("wall", x, z, r, r, deep, top - .01, sides)
        b.ring("setts", x, z, r, r, top - .02, top - .01 if r < 5 else top + .02, sides, True)
    b.ring("coping", head[0], head[1], HEAD + .15, HEAD + .15, top - .4, top + .06, 16)
    # The weather side is to the left going out: west along the first leg, north along the second.
    def weather(p0, p1, off):
        dx, dz = p1[0] - p0[0], p1[1] - p0[1]
        l = math.hypot(dx, dz)
        return (dz / l * off, -dx / l * off)
    ox, oz = weather(root, elbow, half - .4)
    px, pz = weather(elbow, head, half - .4)
    corner = (elbow[0] + ox + .0, elbow[1] + pz + .2)
    strip(b, "coping", (root[0] + ox, root[1] + 1.4), corner, .4, top, top + 1.25, "top both ends")
    strip(b, "coping", corner, (head[0] + px - 7.6, head[1] + pz + 7.6 * (106 - 84) / 68), .4, top, top + 1.25, "top both ends")
    # (Round the head: a parapet on its seaward half, with a gap behind the tower to walk through.)
    for k in range(10):
        a0, a1 = math.radians(-66 + k * 17 - 90), math.radians(-66 + (k + 1) * 17 - 90)
        q0 = (head[0] + (HEAD - .45) * math.cos(a0), head[1] + (HEAD - .45) * math.sin(a0))
        q1 = (head[0] + (HEAD - .45) * math.cos(a1), head[1] + (HEAD - .45) * math.sin(a1))
        strip(b, "coping", q0, q1, .4, top, top + 1.25, "top both ends")
    rng = random.Random(1021)
    def heap(p0, p1, n):
        wx, wz = weather(p0, p1, 1)
        for _ in range(n):
            t, out = rng.random(), rng.uniform(half + .6, half + 4.6)
            x, z = p0[0] + (p1[0] - p0[0]) * t + wx * out, p0[1] + (p1[1] - p0[1]) * t + wz * out
            rock(b, "rock" if rng.random() < .6 else "rock_dark", x, SEA + 1.6 - (out - half) * .75 + rng.uniform(-.6, .6), z, rng.uniform(1.7, 3.2), rng)
    heap((root[0], root[1] - 1), elbow, 58)
    heap(elbow, head, 44)
    for k in range(26):
        a = math.radians(rng.uniform(-170, 20))
        r = rng.uniform(HEAD + .8, HEAD + 4)
        rock(b, "rock" if k % 3 else "rock_dark", head[0] + r * math.cos(a), SEA + 1.2 - (r - HEAD) * .7, head[1] + r * math.sin(a), rng.uniform(1.7, 3.0), rng)
    for k in range(6):
        rock(b, "rock", elbow[0] - 4 + rng.uniform(-3, 2), SEA + rng.uniform(-.6, 1), elbow[1] - 4 + rng.uniform(-3, 2), rng.uniform(2, 3.2), rng)
    # The harbour side: bollards, ladders, iron lamp standards along the parapet.
    for k in range(6):
        bollard(b, root[0] + half - .7, -9 - 13.0 * k, top)
    ux, uz = weather(elbow, head, -1)
    l2 = math.hypot(head[0] - elbow[0], head[1] - elbow[1])
    vx, vz = (head[0] - elbow[0]) / l2, (head[1] - elbow[1]) / l2
    for s in range(12, 40, 13):                              # (past them the keepers' yard opens off it)
        bollard(b, elbow[0] + vx * s + ux * (half - .7), elbow[1] + vz * s + uz * (half - .7), top)
    for z in (-28.0, -62.0):
        x = root[0] + half
        for side in (-.3, .3):
            b.solid((x, -4.5, z + side - .04), (x + .1, top + .1, z + side + .04), "iron")
        for y in range(-4, 0):
            b.solid((x, y + .1, z - .3), (x + .16, y + .16, z + .3), "iron")
    return b


# ------------------------------------------------------------------ the lighthouse
LIGHT_SIDES = 16
LIGHT_FLOOR, LIGHT_GALLERY = .4, 19.8
LIGHT_INNER = 2.35
STAIR_RISE, STAIR_TURN = .2, math.radians(17)
WATCH_FLOOR = .14                                           # thin, for the headroom under it


def around(a, r, y):
    return (r * math.cos(a), y, r * math.sin(a))


def curved(b, material, a0, a1, r0, r1, y0, y1, inward=False):
    """One face of a round wall between two bearings; r0 at y0, r1 at y1."""
    _, tu, tv = b.materials[material]
    q = [around(a0, r0, y0), around(a1, r0, y0), around(a1, r1, y1), around(a0, r1, y1)]
    m = (a0 + a1) / 2
    n = (-math.cos(m), 0, -math.sin(m)) if inward else (math.cos(m), 0, math.sin(m))
    u0, u1 = a0 * r0 / tu, a1 * r0 / tu
    uv = [(u0, -y0 / tv), (u1, -y0 / tv), (u1, -y1 / tv), (u0, -y1 / tv)]
    if not kit.facing(q, n):
        q, uv = q[::-1], uv[::-1]
    b.raw(material, q, n, uv)


def sector(b, material, a0, a1, r0, r1, y, up=1):
    """A flat piece of floor between two bearings and two radii."""
    _, tu, tv = b.materials[material]
    r0 = max(r0, .002)
    q = [around(a0, r0, y), around(a1, r0, y), around(a1, r1, y), around(a0, r1, y)]
    if not kit.facing(q, (0, up, 0)):
        q = q[::-1]
    b.raw(material, q, (0, up, 0), [(p[0] / tu, p[2] / tv) for p in q])


def rail(b, p0, p1, r):
    """A round rail. (Six-sided, its faces steep enough that the game stops a walker at it.)"""
    limb(b, "iron", p0, p1, r, sides=6, caps=False)


def lighthouse():
    """Fora Lumturo: a round tower 28 m tall in white and Verda green on a granite plinth, at the end
    of the mole. The door faces along the mole (-X); inside, 97 steps wind up to the watch room, and
    a door there opens on the gallery. Above it the lantern, its lens, the green cap and a gilt ball."""
    b = kit.Builder()
    b.material("stone", kit.limestone(GRANITE, 1027), 1.2, 1.2)
    b.material("white", kit.flat((238, 236, 230), 3), 2, 2)
    b.material("green", kit.flat(GREEN, 4), 2, 2)
    b.material("inside", kit.flat((206, 204, 190), 4), 2, 2)
    b.material("iron", kit.flat((34, 36, 38), 3), 1, 1)
    b.material("glass", kit.flat((250, 236, 170), 6), 1, 1)
    b.material("window", kit.flat((40, 48, 56), 3), 1, 1)
    b.material("brass", kit.flat((206, 164, 72), 8), 1, 1)
    step = 2 * math.pi / LIGHT_SIDES
    face = lambda k: (math.pi + (k - .5) * step, math.pi + (k + .5) * step)     # face 0 looks to -X
    F, G, inner = LIGHT_FLOOR, LIGHT_GALLERY, LIGHT_INNER
    outer = lambda y: 3.55 - (3.55 - 2.85) * (y - F) / (G - F)
    # The plinth, and a step up to it at the door.
    b.ring("stone", 0, 0, 5.0, 5.0, 0, F, 16)
    for k in range(LIGHT_SIDES):
        sector(b, "stone", *face(k), 0, 5.0, F)
    b.solid((-5.7, 0, -1.2), (-4.85, F / 2, 1.2), "stone")
    # The tower in five bands, white and green; the doorway through face 0.
    door_top = F + 2.35
    levels = [F, door_top] + [F + (G - F) * k / 5 for k in range(1, 6)]
    levels = sorted(levels)
    for y0, y1 in zip(levels, levels[1:]):
        band = int((y0 - F + .01) / ((G - F) / 5))
        for k in range(LIGHT_SIDES):
            if k == 0 and y1 <= door_top + .01:
                continue
            curved(b, "green" if band % 2 else "white", *face(k), outer(y0), outer(y1), y0, y1)
            curved(b, "inside", *face(k), inner, inner, y0, y1, True)
    a0, a1 = face(0)
    for a, n in ((a0, 1), (a1, -1)):                         # the doorway's sides and head
        p, q = around(a, inner, F), around(a, outer(F), F)
        r = around(a, outer(door_top), door_top)
        t = around(a, inner, door_top)
        m = (-math.sin(a) * n, 0, math.cos(a) * n)
        c = [p, q, r, t]
        b.raw("stone", c if kit.facing(c, m) else c[::-1], m, [(0, 0), (1, 0), (1, 2), (0, 2)])
    sector(b, "stone", a0, a1, inner, outer(door_top), door_top, -1)
    for a in (a0, a1):                                       # a stone frame round it
        x, _, z = around(a, outer(F) + .02, 0)
        b.solid((x - .12, F, z - .12), (x + .12, door_top + .1, z + .12), "stone")
    x = -outer(door_top)
    b.solid((x - .2, door_top, -.85), (x + .12, door_top + .3, .85), "stone")
    # Little windows up the stair, over the harbour and out to sea.
    for bearing, y in ((-60, 5.2), (100, 8.8), (-120, 12.4), (40, 15.6)):
        a = math.radians(bearing)
        k = round((a - math.pi) / step)
        m = math.pi + k * step
        cut = math.cos(step / 2)
        for r, inward in ((outer(y) * cut + .05, False), (inner * cut - .05, True)):
            w = .3 / r
            curved(b, "window", m - w, m + w, r, r, y, y + 1.1, inward)
        for w0, w1, y0, y1 in ((-.42, .42, y - .16, y), (-.42, .42, y + 1.1, y + 1.24)):
            r = outer(y) * cut + .09
            curved(b, "stone", m + w0 / r, m + w1 / r, r, r, y0, y1)
    # The stair: 97 steps round an iron post.
    count = round((G - F) / STAIR_RISE)
    start = math.pi + step * 1.2
    b.ring("iron", 0, 0, .22, .22, F, G + 1.0, 8, True)
    for k in range(count):
        s0, s1 = start + k * STAIR_TURN, start + (k + 1) * STAIR_TURN
        y = F + (k + 1) * STAIR_RISE
        sector(b, "stone", s0, s1, .2, inner + .02, y)
        sector(b, "stone", s0, s1, .2, inner + .02, y - .24, -1)
        q = [around(s0, .2, y - .24), around(s0, inner + .02, y - .24), around(s0, inner + .02, y), around(s0, .2, y)]
        n = (math.sin(s0), 0, -math.cos(s0))
        b.raw("stone", q if kit.facing(q, n) else q[::-1], n, [(0, 0), (1.8, 0), (1.8, .2), (0, .2)])
    end = start + count * STAIR_TURN
    # The watch room's floor: all of it but the well the stair comes up through (the last 12 steps).
    well = 12 * STAIR_TURN
    pieces = 8
    span = 2 * math.pi - well
    for k in range(pieces):
        s0, s1 = end + span * k / pieces, end + span * (k + 1) / pieces
        sector(b, "stone", s0, s1, .2, inner + .02, G)
        sector(b, "inside", s0, s1, .2, inner + .02, G - WATCH_FLOOR, -1)
    s = end + span
    q = [around(s, .2, G - WATCH_FLOOR), around(s, inner, G - WATCH_FLOOR), around(s, inner, G), around(s, .2, G)]
    n = (-math.sin(s), 0, math.cos(s))
    b.raw("stone", q if kit.facing(q, n) else q[::-1], n, [(0, 0), (1.8, 0), (1.8, .2), (0, .2)])
    for r0 in (.95, .5):                                     # a rail along the edge of the well
        rail(b, around(s + .04, .25, G + r0), around(s + .04, inner, G + r0), .03)
    # The watch room, its door to the gallery opposite the well.
    way = round((end + span * .5 - math.pi) / step) % LIGHT_SIDES
    head, room = G + 2.15, G + 2.6
    for k in range(LIGHT_SIDES):
        for y0, y1 in ((G, head), (head, room)):
            if k == way and y0 == G:
                continue
            curved(b, "white", *face(k), 2.62, 2.62, y0, y1)
            curved(b, "inside", *face(k), inner, inner, y0, y1, True)
    for a in face(way):
        n = 1 if a == face(way)[0] else -1
        m = (-math.sin(a) * n, 0, math.cos(a) * n)
        c = [around(a, inner, G), around(a, 2.62, G), around(a, 2.62, head), around(a, inner, head)]
        b.raw("stone", c if kit.facing(c, m) else c[::-1], m, [(0, 0), (.3, 0), (.3, 2), (0, 2)])
    sector(b, "stone", *face(way), inner, 2.62, head, -1)
    for k in range(LIGHT_SIDES):
        sector(b, "inside", *face(k), 0, inner, room - .02, -1)
        # The gallery, on a moulding out from the tower.
        sector(b, "stone", *face(k), inner - .02, 4.05, G)
        curved(b, "stone", *face(k), 4.05, 4.05, G - .28, G)
        q0, q1 = face(k)
        c = [around(q0, 2.84, G - 1.0), around(q1, 2.84, G - 1.0), around(q1, 4.05, G - .28), around(q0, 4.05, G - .28)]
        m = (math.cos((q0 + q1) / 2) * .5, -.86, math.sin((q0 + q1) / 2) * .5)
        b.raw("stone", c if kit.facing(c, m) else c[::-1], m, [(0, 0), (1, 0), (1, 1), (0, 1)])
        # Its railing.
        beam(b, "iron", around(q0, 3.92, G), around(q0, 3.92, G + 1.08), .06)
        for up in (1.06, .7, .36):
            rail(b, around(q0, 3.92, G + up), around(q1, 3.92, G + up), .04 if up > 1 else .025)
    # The lantern: a green sill, the glazing with its bars, the lens, the cap, the ball.
    for k in range(LIGHT_SIDES):
        sector(b, "green", *face(k), 0, 2.75, room + .16)
        curved(b, "green", *face(k), 2.75, 2.75, room - .1, room + .16)
        sector(b, "green", *face(k), 2.6, 2.75, room - .1, -1)
    b.ring("white", 0, 0, 1.95, 1.95, room + .16, room + .7, 12)
    b.ring("glass", 0, 0, 1.8, 1.8, room + .7, room + 2.9, 12)
    for k in range(12):
        a = 2 * math.pi * k / 12
        x, z = 1.84 * math.sin(a), 1.84 * math.cos(a)
        b.solid((x - .045, room + .7, z - .045), (x + .045, room + 2.9, z + .045), "iron")
    b.ring("iron", 0, 0, 1.9, 1.9, room + 1.75, room + 1.83, 12)
    b.ring("green", 0, 0, 2.2, 2.2, room + 2.9, room + 3.1, 12)
    b.ring("green", 0, 0, 2.2, .9, room + 3.1, room + 4.0, 12)
    b.ring("green", 0, 0, .9, .28, room + 4.0, room + 4.7, 12, True)
    b.ring("brass", 0, 0, .3, .3, room + 4.7, room + 5.2, 8, True)
    b.ring("iron", 0, 0, .04, .04, room + 5.2, room + 6.4, 4)
    return b


# ------------------------------------------------------------------ the family's boat repair shed and towboat
def merge(b, part, move=(0, 0, 0), turn=0):
    """Puts what another builder drew into this one, turned `turn` degrees about Y (as the game turns
    things) and moved."""
    a = math.radians(turn)
    c, s = math.cos(a), math.sin(a)
    spin = lambda q: (q[0] * c + q[2] * s, q[1], q[2] * c - q[0] * s)
    b.materials.update({k: v for k, v in part.materials.items() if k not in b.materials})
    for m, (pos, nor, uvs, idx) in part.prims.items():
        P, N, U, I = b.prims.setdefault(m, ([], [], [], []))
        base = len(P)
        P += [tuple(spin(q)[i] + move[i] for i in range(3)) for q in pos]
        N += [spin(n) for n in nor]
        U += uvs
        I += [base + i for i in idx]


def gable_ends(b, wall, x0, x1, y0, height, z0, z1):
    """The wall under a kit gable's two slopes, seen from outside (the kit's own faces inward)."""
    xm = (x0 + x1) / 2
    _, tu, tv = b.materials[wall]
    for z, n in ((z0, -1), (z1, 1)):
        q = [(x0, y0, z), (x1, y0, z), (xm, y0 + height, z), (xm, y0 + height, z)]
        if n < 0:
            q = [q[1], q[0], q[2], q[3]]
        b.raw(wall, q, (0, 0, n), [(c[0] / tu, -c[1] / tv) for c in q])


def wheel(b, material, x, y, z, r, w, sides=8):
    """A tyre or a hoop standing across X: a ring in the YZ plane."""
    for k in range(sides):
        a, c = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
        limb(b, material, (x, y + r * math.sin(a), z + r * math.cos(a)), (x, y + r * math.sin(c), z + r * math.cos(c)), w, sides=5, caps=False)


def screw(b, material, x, y, z, r):
    """A four-bladed propeller lying on its back."""
    b.ring(material, x, z, r * .22, r * .16, y, y + r * .4, 8, True)
    for k in range(4):
        a = math.pi / 2 * k + .4
        at = lambda d, t, up: (x + math.cos(a + t) * d, y + up, z + math.sin(a + t) * d)
        sheet(b, material, [at(r * .2, -.5, .05), at(r, -.32, .02), at(r, .3, r * .3), at(r * .2, .5, r * .28)])


def boat_shed():
    """The marine repair shed (front -Z, to the water; 13 x 10 m): tarred boards and white trim under a
    tin roof, wide doors standing open. A boat is up on the cradle with planks off her side; about her
    the bench, an engine on the hoist, propellers, timber, paint and rope. A door to the street behind."""
    b = kit.Builder()
    kit.north_glass(b)
    b.material("boards", kit.clapboard((52, 74, 70), (36, 52, 50), 1041), 3, 3)
    b.material("inner", kit.clapboard((134, 112, 84), (104, 84, 60), 1043), 3, 3)
    b.material("tin", kit.corrugated((128, 136, 138), (146, 84, 46), 1045), 1.2, 1.2)
    b.material("floor", kit.flat((142, 138, 130), 8), 3, 3)
    b.material("trim", kit.flat((236, 234, 226), 3), 1, 1)
    b.material("timber", kit.wood(), 1, 1)
    b.material("iron", kit.flat((40, 42, 44), 3), 1, 1)
    b.material("bronze", kit.flat((182, 134, 62), 8), 1, 1)
    b.material("engine", kit.flat((58, 104, 74), 5), 1, 1)
    b.material("rope", kit.flat((186, 160, 112), 10), 1, 1)
    b.material("tin_red", kit.flat((176, 48, 38), 4), 1, 1)
    b.material("tin_blue", kit.flat((44, 92, 148), 4), 1, 1)
    w, d, h, f = 6.5, 5.0, 4.6, .06
    front = [(-4.9, 4.4, f, 4.1)]
    back = [(3.6, 4.7, f, 2.2), (-3.6, -1.4, 1.3, 2.5), (.2, 2.4, 1.3, 2.5)]
    sides = [(-2.6, -.8, 1.4, 2.6, -1), (1.0, 2.8, 1.4, 2.6, -1), (-2.6, -.8, 1.4, 2.6, 1), (1.0, 2.8, 1.4, 2.6, 1)]
    kit.country_room(b, w, d, h, "boards", "inner", f, front, back, sides)
    kit.glass_in(b, back, 'x', d, 1)
    kit.glass_in(b, [o for o in sides if o[4] < 0], 'z', -w, -1)
    kit.glass_in(b, [o for o in sides if o[4] > 0], 'z', w, 1)
    kit.gable(b, "boards", "tin", -w - .02, w + .02, h, 2.5, -d - .02, d + .02, overhang=.4)
    gable_ends(b, "boards", -w - .02, w + .02, h, 2.5, -d - .03, d + .03)
    for x in (-w, w):                                        # corner boards, the door's frame
        for z in (-d, d):
            b.solid((x - .1, 0, z - .1), (x + .1, h, z + .1), "trim")
    b.solid((-5.05, 4.1, -d - .08), (4.55, 4.3, -d + .05), "trim")
    for x in (-5.05, 4.4):
        b.solid((x, 0, -d - .08), (x + .15, 4.1, -d + .05), "trim")
    for x0, x1 in ((3.45, 3.6), (4.7, 4.85)):
        b.solid((x0, 0, d - .05), (x1, 2.2, d + .08), "trim")
    b.solid((3.45, 2.2, d - .05), (4.85, 2.35, d + .08), "trim")
    b.solid((-.12, h + 1.35, -d - 1.5), (.12, h + 1.6, -d + .1), "timber")        # the hoist beam, over the name board
    # The boat on her cradle, stern to the back wall, the bow out toward the doors.
    part = kit.Builder()
    boats.materials(part, (238, 236, 228), (196, 154, 52), (44, 84, 132), seed=1047)
    hull = boats.Hull(6.6, 2.3, .8, .85, .5, transom=.75, fine=.5, rake=.6, band=.16, stations=18)
    hull.build(part, "paint", "band", "bottom", inside="inside")
    hull.cap(part, "wood", .07)
    for z in (-1.9, -.2, 1.5):
        boats.thwart(part, "wood", z, hull, .5)
    merge(b, part, (-2.9, 1.35, .2), 180)
    for z in (-1.9, .2, 2.3):
        b.solid((-3.9, f, z - .12), (-1.9, f + .22, z + .12), "timber")
        b.solid((-3.0, f + .22, z - .12), (-2.8, .6, z + .12), "timber")
        for side in (-1, 1):
            beam(b, "timber", (-2.9 + side * .95, f + .1, z), (-2.9 + side * .98, 1.5, z), .12)
    for k, (z0, z1, y) in enumerate(((-.9, 1.2, 1.62), (-.5, 1.7, 1.8), (-1.1, .7, 1.98))):   # new planks going on, still bare
        x = -2.9 + 1.13 + .012 * k
        b.solid((x, y, z0), (x + .05, y + .16, z1), "timber")
    # The bench along the +X wall, its vice and tools; an engine hangs from the hoist before it.
    b.solid((5.4, f + .82, -2.4), (6.25, f + .92, 1.6), "timber")
    for z in (-2.3, -.5, 1.4):
        b.solid((5.5, f, z), (5.6, f + .82, z + .1), "timber")
        b.solid((6.1, f, z), (6.2, f + .82, z + .1), "timber")
    b.solid((5.4, f + .3, -2.3), (6.2, f + .36, 1.5), "timber")
    b.solid((5.45, f + .92, -1.9), (5.75, f + 1.15, -1.6), "iron")
    for k, colour in enumerate(("tin_red", "tin_blue", "trim", "tin_red", "bronze")):
        b.ring(colour, 6.0, -1.0 + k * .32, .11, .11, f + .92, f + 1.14, 8, True)
    b.solid((6.22, 1.35, -.6), (6.3, 1.4, .8), "timber")
    for k in range(6):
        b.solid((6.2, 2.75, -2.2 + k * .5), (6.29, 3.15 + .1 * (k % 3), -2.12 + k * .5), "iron")
    ex, ez = 3.9, 3.0
    for side in (-.8, .8):
        for lean in (-.6, .6):
            beam(b, "iron", (ex + side, f, ez + lean), (ex + side, 2.7, ez), .07)
    beam(b, "iron", (ex - .85, 2.7, ez), (ex + .85, 2.7, ez), .1)
    beam(b, "iron", (ex, 2.7, ez), (ex, 1.75, ez), .03)
    b.solid((ex - .3, 1.0, ez - .5), (ex + .3, 1.55, ez + .5), "engine")
    for k in range(3):
        b.ring("engine", ex, ez - .32 + k * .32, .12, .12, 1.55, 1.75, 8, True)
    b.ring("iron", ex, ez - .62, .28, .28, 1.05, 1.5, 10, True)
    # Along the back and the -X wall: timber on brackets, propellers, rope, drums, a rudder.
    for k in range(3):
        b.solid((-6.25, 2.75, -4.2 + .1 * k), (-5.7 - .12 * k, 2.85 + .12 * k, 3.6 - .3 * k), "timber")
    for z in (-3.6, 0, 3.2):
        b.solid((-6.3, 2.62, z), (-5.6, 2.72, z + .1), "iron")
    screw(b, "bronze", -5.5, f, 3.9, .55)
    screw(b, "bronze", -.4, f, 4.2, .42)
    for x, z in ((-5.7, -3.9), (-5.65, 2.4)):
        for k in range(3):
            b.ring("rope", x, z, .42 - .04 * k, .42 - .04 * k, f + k * .1, f + .1 + k * .1, 10, True)
    for x, z, colour in ((.9, 4.4, "tin_blue"), (1.6, 4.45, "tin_red"), (5.9, 4.3, "tin_blue")):
        b.ring(colour, x, z, .3, .3, f, f + .88, 10, True)
    # Outside, by the doors: a spare rudder, an anchor's worth of chain, a drum of oil.
    b.solid((5.55, 0, -5.6), (6.2, .75, -5.5), "tin_red")
    b.solid((5.8, .75, -5.6), (6.2, 1.3, -5.5), "tin_red")
    b.solid((6.2, 0, -5.62), (6.32, 1.9, -5.48), "iron")
    b.ring("tin_blue", -5.9, -5.6, .3, .3, 0, .88, 10, True)
    return b


def towboat():
    """The towboat, 13.5 m: a black hull under a green band with a red bottom, a high white wheelhouse
    with a green roof, a buff funnel with a green ring, the towing hook and bow over a long clear
    after deck, side decks wide enough to walk, tyres down her sides and a rope fender on the stem. Along z, the bow at +Z, the
    waterline at y = 0."""
    b = kit.Builder()
    boats.materials(b, (34, 38, 42), GREEN, (142, 44, 36), seed=1051)
    b.material("glass", kit.flat((52, 72, 90), 2), 1, 1)
    b.material("green", kit.flat(GREEN, 4), 1, 1)
    b.material("buff", kit.flat((222, 176, 104), 4), 1, 1)
    b.material("tyre", kit.flat((24, 24, 26), 3), 1, 1)
    b.material("rope", kit.flat((186, 160, 112), 10), 1, 1)
    b.material("brass", kit.flat((206, 164, 72), 8), 1, 1)
    b.material("orange", kit.flat((232, 104, 36), 4), 1, 1)
    hull = boats.Hull(13.5, 4.7, 1.7, 1.35, 1.25, stern_rise=.1, transom=.82, fine=.45, rake=.7, band=.3, stations=26)
    hull.build(b, "paint", "band", "bottom", inside="white")
    hull.cap(b, "black", .1)
    hull.strake(b, "white", .95)
    hull.deck(b, "floor", .6)
    deck = hull.at(0)[1] - .6
    # The deckhouse, and the wheelhouse on its fore end.
    b.solid((-1.0, deck, -1.6), (1.0, deck + 1.5, 3.4), "white")
    b.solid((-1.06, deck + 1.5, -1.68), (1.06, deck + 1.62, 3.48), "green")
    up = deck + 1.62
    b.solid((-.92, up, .9), (.92, up + 2.05, 3.0), "white")
    b.solid((-1.15, up + 2.05, .65), (1.15, up + 2.2, 3.35), "green")
    for k in range(3):
        x = -.83 + k * .57
        b.solid((x, up + .95, 2.98), (x + .52, up + 1.75, 3.03), "glass")
        b.solid((x, up + .95, .87), (x + .52, up + 1.75, .92), "glass")
    for side in (-1, 1):
        for z in (1.05, 2.0):
            b.solid((side * .92 - .03, up + .95, z), (side * .92 + .03, up + 1.75, z + .8), "glass")
        for z in (-1.0, .4, 1.8):                            # portholes, square enough
            b.solid((side * 1.0 - .03, deck + .75, z), (side * 1.0 + .03, deck + 1.1, z + .36), "glass")
        b.solid((side * .95 - .06, up + .2, 1.3), (side * .95 + .06, up + .75, 1.85), "orange")      # life rings
        b.solid((side * 1.15 - .1, up + 1.95, 2.7), (side * 1.15 + .1, up + 2.2, 2.9), "brass")
    b.solid((-.4, deck, -1.63), (.4, deck + 1.35, -1.58), "wood")                    # the door aft
    # The funnel, the mast with its towing lights, the searchlight, the horn.
    b.ring("buff", 0, -.5, .48, .44, up, up + 1.7, 12)
    b.ring("green", 0, -.5, .47, .46, up + .9, up + 1.25, 12)
    b.ring("black", 0, -.5, .47, .47, up + 1.7, up + 2.05, 12, True)
    top = up + 2.2
    limb(b, "white", (0, top, 1.1), (0, top + 2.6, .9), .07, .05, 6)
    beam(b, "white", (-.7, top + 1.7, .97), (.7, top + 1.7, .97), .05)
    for y in (1.0, 1.4, 2.2):
        b.solid((-.1, top + y, 1.02), (.1, top + y + .2, 1.18), "brass")
    b.ring("brass", .6, 2.8, .16, .2, top, top + .32, 8, True)
    # The towing gear: the hook on its post, the bow the line rides over, the bitts, a coil of hawser.
    b.solid((-.28, deck, -2.6), (.28, deck + .8, -2.2), "steel")
    b.solid((-.1, deck + .6, -2.95), (.1, deck + .78, -2.5), "black")
    q = [(-2.05, deck, -3.7), (-1.95, deck + 1.55, -3.7), (-1.2, deck + 2.15, -3.7), (1.2, deck + 2.15, -3.7), (1.95, deck + 1.55, -3.7), (2.05, deck, -3.7)]
    for p0, p1 in zip(q, q[1:]):
        limb(b, "steel", p0, p1, .07, sides=6)
    for x in (-.55, .55):
        b.ring("steel", x, -5.6, .13, .13, deck, deck + .75, 8, True)
        b.ring("steel", x * 1.95, 4.75, .1, .1, hull.at(4.75)[1] - .6, hull.at(4.75)[1] + .1, 8, True)
    beam(b, "steel", (-.8, deck + .5, -5.6), (.8, deck + .5, -5.6), .09)
    for k in range(3):
        b.ring("rope", -.95, -4.6, .55 - .05 * k, .55 - .05 * k, deck + k * .12, deck + .12 + k * .12, 12, True)
    # Tyres down either side; the fender on the stem.
    for z in (-5.2, -3.4, -1.6, .2, 2.0, 3.7):
        x, y, _ = hull.at(z)
        for side in (-1, 1):
            wheel(b, "tyre", side * (x + .1), y - .55, z, .36, .13)
            beam(b, "rope", (side * (x + .06), y + .05, z), (side * (x + .1), y - .2, z), .03)
    bow = hull.L * .5
    y = hull.at(bow)[1]
    limb(b, "rope", (0, y + .05, bow + .05), (0, y - .9, bow - .15), .2, .12, 8)
    for side in (-1, 1):
        x, sheer, _ = hull.at(bow - .9)
        limb(b, "rope", (0, y - .1, bow + .05), (side * (x + .08), sheer - .15, bow - .9), .17, .12, 7)
    return b


# ------------------------------------------------------------------ the lighthouse keepers' house
def keepers_house():
    """The lighthouse keepers' house, on a stone yard built out from the mole's harbour side: a white
    cottage 8 x 6 m, green shutters, slate roof, a brick chimney at each end. You can walk
    in: a stove, a table, the log on its desk, bunks behind a partition. Round it the oil store, the
    washing line, tubs of vegetables, a bench over the harbour. The frame: x along the mole toward the
    head, z out from the mole's middle line; y = 0 as everywhere here."""
    b = kit.Builder()
    common(b)
    kit.north_glass(b)
    top, z0, z1, x0, x1 = QUAY_TOP, MOLE_HALF - .05, 16.0, -9.0, 9.0
    b.box((x0, -13, z0), (x1, top, z1), {'+y': "setts", '-x': "wall", '+x': "wall", '+z': "wall"})
    for lo, hi in (((x0 - .1, z0), (x0 + .5, z1 + .1)), ((x1 - .5, z0), (x1 + .1, z1 + .1)), ((x0 + .5, z1 - .5), (x1 - .5, z1 + .1))):
        b.solid((lo[0], top - .3, lo[1]), (hi[0], top + .06, hi[1]), "coping")
    for p0, p1 in (((x0 + .2, z0 + .3), (x0 + .2, z1 - .2)), ((x0 + .2, z1 - .2), (x1 - .2, z1 - .2)), ((x1 - .2, z1 - .2), (x1 - .2, z0 + .3))):
        a, c = (p0[0], top + .06, p0[1]), (p1[0], top + .06, p1[1])
        n = round(math.dist(a, c) / 2.2)
        for k in range(n + 1):
            q = tuple(a[i] + (c[i] - a[i]) * k / n for i in range(3))
            beam(b, "iron", q, (q[0], q[1] + 1.05, q[2]), .06)
        for up in (1.03, .56):
            rail(b, (a[0], a[1] + up, a[2]), (c[0], c[1] + up, c[2]), .035)
    # The house, drawn about its own middle (front -Z) and set down on the yard.
    h = kit.Builder()
    kit.north_glass(h)
    h.material("render", kit.flat((240, 238, 230), 4), 2, 2)
    h.material("plaster", kit.flat((226, 218, 198), 4), 3, 3)
    h.material("floor", kit.wood(), 2, 2)
    h.material("slate", kit.shingles((78, 86, 94), 1061), 1.5, 1.5)
    h.material("green", kit.flat(GREEN, 4), 1, 1)
    h.material("plinth", kit.fieldstone(1063), 1.2, 1.2)
    h.material("brick", kit.brick((140, 74, 56), seed=1065), 1.2, 1.2)
    h.material("shutter", kit.louvres(GREEN, 1067), .6, .6)
    h.material("wood", kit.wood(), 1, 1)
    h.material("iron", kit.flat((34, 36, 38), 3), 1, 1)
    h.material("brass", kit.flat((206, 164, 72), 8), 1, 1)
    h.material("linen", kit.flat((232, 228, 216), 4), 1, 1)
    h.material("blanket", kit.flat((52, 92, 134), 8), 1, 1)
    h.material("blanket_red", kit.flat((160, 56, 48), 8), 1, 1)
    h.material("paper", kit.flat((240, 232, 204), 5), 1, 1)
    w, d, height, f = 4.0, 3.0, 2.8, .3
    front = [(-.55, .55, f, f + 2.1), (-3.1, -1.9, f + .8, f + 1.95), (1.9, 3.1, f + .8, f + 1.95)]
    back = [(-2.6, -1.4, f + .8, f + 1.95), (2.0, 3.0, f + .8, f + 1.95)]
    sides = [(-.6, .6, f + .8, f + 1.95, -1)]
    kit.country_room(h, w, d, height, "render", "plaster", f, front, back, sides)
    for axis, openings, face, out in (('x', front, -d, -1), ('x', back, d, 1), ('z', [o[:4] for o in sides], -w, -1)):
        kit.glass_in(h, openings, axis, face, out)
        for o in openings:
            if o[2] > .5:
                kit.shutters(h, axis, face, out, *o[:4])
    h.solid((-w - .06, 0, -d - .06), (w + .06, f - .02, d + .06), "plinth")
    roof = kit.Builder()                                     # (the ridge along X: built along Z, then turned)
    roof.materials = h.materials
    kit.gable(roof, "render", "slate", -d - .02, d + .02, height, 2.3, -w - .02, w + .02, overhang=.35)
    gable_ends(roof, "render", -d - .02, d + .02, height, 2.3, -w - .03, w + .03)
    merge(h, roof, turn=90)
    for x in (-w + .1, w - .8):
        h.solid((x, height + 1.0, -.4), (x + .7, height + 3.1, .4), "brick")
        h.solid((x - .08, height + 3.1, -.48), (x + .78, height + 3.22, .48), "plinth")
        h.ring("brick", x + .35, 0, .16, .14, height + 3.22, height + 3.6, 8, True)
    h.solid((-.95, 0, -d - .9), (.95, f / 2, -d - .06), "plinth")
    h.solid((-.75, 0, -d - .5), (.75, f - .02, -d - .06), "plinth")
    for x in (-.7, .55):                                     # the door's frame, its hood, the lamp by it
        h.solid((x, f, -d - .06), (x + .15, f + 2.1, -d + .04), "green")
    h.solid((-.95, f + 2.1, -d - .75), (.95, f + 2.22, -d + .02), "green")
    h.solid((-.52, f, -d + .22), (-.47, f + 2.05, -d + 1.2), "green")               # the door, standing open
    h.solid((.8, f + 1.6, -d - .2), (.98, f + 1.9, -d - .02), "brass")
    # Indoors. The kitchen end: stove, table and stools, dresser; the desk with the log and the glass.
    h.solid((-3.75, f, .9), (-2.95, f + .85, 1.7), "iron")
    h.solid((-3.8, f + .85, .85), (-2.9, f + .92, 1.75), "iron")
    h.ring("iron", -3.45, 1.3, .08, .08, f + .92, height - .1, 8)
    h.ring("brass", -3.15, 1.15, .14, .1, f + .92, f + 1.12, 8, True)
    h.solid((-2.7, f + .7, -1.5), (-1.3, f + .77, -.6), "wood")
    for x in (-2.62, -1.46):
        for z in (-1.42, -.76):
            h.solid((x, f, z), (x + .08, f + .7, z + .08), "wood")
    for x, z in ((-3.1, -1.05), (-2.0, -.2), (-1.0, -1.7)):
        h.ring("wood", x, z, .18, .18, f + .4, f + .46, 8, True)
        h.ring("wood", x, z, .06, .1, f, f + .4, 6)
    h.ring("linen", -2.2, -1.1, .13, .13, f + .77, f + .8, 8, True)
    h.ring("brass", -1.7, -.95, .07, .05, f + .77, f + 1.02, 8, True)
    h.solid((-1.2, f, 2.35), (.3, f + .95, 2.78), "wood")
    h.solid((-1.2, f + .95, 2.6), (.3, f + 1.9, 2.78), "wood")
    for k in range(4):
        h.ring("linen", -1.0 + k * .35, 2.52, .12, .12, f + 1.0, f + 1.12, 8, True)
    h.solid((.68, f, -.1), (.78, height - .13, 2.78), "plaster")                    # the partition, a gap at the front
    h.solid((.68, f + 2.1, -2.78), (.78, height - .13, -.1), "plaster")
    h.solid((-.05, f + .72, .6), (.66, f + .78, 1.7), "wood")
    for z in (.65, 1.57):
        h.solid((0, f, z), (.62, f + .72, z + .06), "wood")
    h.solid((.1, f + .78, .95), (.5, f + .82, 1.35), "paper")
    h.solid((.64, f + 1.3, .95), (.68, f + 1.62, 1.27), "brass")                    # the glass (a barometer)
    # Behind it, two pairs of bunks and a chest.
    for z, colour in ((.75, "blanket"), (-1.55, "blanket_red")):
        for up in (.35, 1.4):
            h.solid((2.0, f + up, z), (3.78, f + up + .1, z + .85), "wood")
            h.solid((2.05, f + up + .1, z + .04), (3.72, f + up + .22, z + .81), "linen")
            h.solid((2.05, f + up + .2, z + .02), (3.2, f + up + .26, z + .83), colour)
        for x in (1.95, 3.72):
            for zz in (z - .02, z + .8):
                h.solid((x, f, zz), (x + .07, f + 1.85, zz + .07), "wood")
    h.solid((2.2, f, 2.2), (3.4, f + .55, 2.75), "green")
    # Out in the yard: x, z of the house's middle.
    hx, hz = -2.2, 10.4
    merge(b, h, (hx, top, hz))
    m = b.materials                                          # (the house's own, now the yard's too)
    assert "slate" in m
    b.material("oil", kit.flat((176, 48, 38), 4), 1, 1)
    b.material("soil", kit.flat((78, 58, 42), 10), 1, 1)
    b.material("leaf", kit.flat((66, 122, 58), 12), 1, 1)
    b.material("shirt", kit.flat((92, 140, 178), 6), 1, 1)
    b.solid((4.6, top, 12.4), (7.8, top + 2.2, 14.8), "render")                      # the oil store
    b.raw("slate", [(4.4, top + 2.2, 12.1), (4.4, top + 2.8, 15.0), (8.0, top + 2.8, 15.0), (8.0, top + 2.2, 12.1)], (0, .98, -.2), [(0, 0), (0, 2), (2.4, 2), (2.4, 0)])
    b.solid((4.4, top + 2.08, 12.1), (8.0, top + 2.2, 12.4), "green")
    b.box((4.6, top + 2.2, 14.6), (7.8, top + 2.74, 14.8), {'+z': "render"})
    b.solid((5.7, top, 12.34), (6.7, top + 1.9, 12.42), "green")
    for x in (4.95, 7.35):
        b.ring("oil", x, 11.95, .28, .28, top, top + .85, 10, True)
    for x in (4.2, 8.0):                                     # the washing line
        beam(b, "iron", (x, top, 9.4), (x, top + 2.1, 9.4), .07)
        beam(b, "iron", (x, top + 2.05, 9.0), (x, top + 2.05, 9.8), .05)
    beam(b, "linen", (4.2, top + 2.05, 9.4), (8.0, top + 2.05, 9.4), .02)
    for x, wide, long, cloth in ((4.5, .9, 1.2, "linen"), (5.6, .6, .75, "shirt"), (6.4, .5, .7, "blanket_red"), (7.05, .7, 1.1, "linen")):
        sheet(b, cloth, [(x, top + 2.04, 9.4), (x + wide, top + 2.04, 9.4), (x + wide, top + 2.04 - long, 9.46), (x, top + 2.04 - long, 9.46)])
    for x in (-8.0, 3.2):                                    # vegetables in tubs under the walls
        b.solid((x, top, 8.6), (x + .8, top + .5, 11.8), "bench")
        b.solid((x + .06, top + .5, 8.66), (x + .74, top + .54, 11.74), "soil")
        for k in range(6):
            b.ring("leaf", x + .4, 8.95 + k * .52, .2, .05, top + .54, top + .82, 6, True)
    bench(b, 1.0, 15.2, top, 1)
    return b


# ------------------------------------------------------------------ the square
def placo_apron():
    """The square: a paved court open to the quay street, an old anchor on a granite block in the
    middle of it, and at its head a broad flight of steps between stone walls up to the church's
    terrace, on the level of the upper town. Benches, tubs of flowers, two iron lamps by the steps."""
    b = kit.Builder()
    common(b)
    b.material("fieldstone", kit.fieldstone(1031), 1.6, 1.6)
    b.material("flowers", kit.flat((206, 62, 84), 20), 1, 1)
    b.material("flowers_pale", kit.flat((244, 206, 92), 18), 1, 1)
    b.material("leaf", kit.flat((58, 114, 54), 10), 1, 1)
    b.material("grass", kit.grass(), 2, 2)
    h, z0, zs, z1 = SQUARE_HALF, SQUARE_Z0, SQUARE_STEP, SQUARE_Z1
    low, high = .15, SQUARE_RISE + .15
    b.box((-h, -.5, z0), (h, low, zs), {'+y': "setts", '-z': "coping", '-x': "coping", '+x': "coping"})
    # The terrace: its front wall either side of the steps, its sides standing out of the hill.
    way = 5.0
    b.box((-h, -.5, zs), (h, high, z1), {'+y': "setts", '-x': "fieldstone", '+x': "fieldstone", '+z': "coping"})
    for x0, x1 in ((-h, -way), (way, h)):
        b.box((x0, low, zs - .02), (x1, high, zs + .4), {'-z': "fieldstone"})
        b.solid((x0, high, zs - .12), (x1, high + .14, zs + .5), "coping")
        b.solid((x0, high + .14, zs), (x1, high + .62, zs + .36), "fieldstone")
        b.solid((x0, high + .62, zs - .06), (x1, high + .74, zs + .42), "coping")
    for x in (-h, h - .4):                                   # a low wall down each side, open at the back
        b.solid((x, high, zs + .36), (x + .4, high + .6, z1 - 9), "fieldstone")
        b.solid((x - .05, high + .6, zs + .36), (x + .45, high + .72, z1 - 9), "coping")
    # The steps: 13 of 20 cm, coming forward into the square.
    count, tread = 13, .4
    for k in range(count):
        y = low + (k + 1) * SQUARE_RISE / count
        z = zs - (count - k - 1) * tread
        b.box((-way, low, z - tread), (way, y, zs), {'-z': "coping", '+y': "coping"} if k < count - 1 else {'-z': "coping"})
    foot = zs - (count - 1) * tread
    b.box((-way, high - .02, zs - tread), (way, high, zs + .1), {'+y': "coping"})
    for x0, x1 in ((-way - .5, -way), (way, way + .5)):      # the walls beside them, stepping down
        for lo, hi, up in ((zs - 1.8, zs + .4, high + .6), (zs - 3.6, zs - 1.8, high - .3), (foot - .4, zs - 3.6, high - 1.2)):
            b.solid((x0, low, lo), (x1, up, hi), "fieldstone")
            b.solid((x0 - .06, up, lo - .06), (x1 + .06, up + .12, hi + .06), "coping")
    # The anchor: stock, shank and flukes, leaning on its block.
    cx, cz = 0.0, 40.6
    b.solid((cx - 1.6, low, cz - 1.1), (cx + 1.6, low + .3, cz + 1.1), "coping")
    b.solid((cx - 1.15, low + .3, cz - .7), (cx + 1.15, low + 1.0, cz + .7), "coping")
    y = low + 1.0
    crown, ring = (cx, y + .25, cz + .15), (cx, y + 3.0, cz - .5)
    limb(b, "iron", crown, ring, .15, .1, 8)
    for side in (-1, 1):
        elbow = (cx + side * .75, y + .5, cz + .1)
        tip = (cx + side * 1.15, y + 1.15, cz - .05)
        limb(b, "iron", crown, elbow, .14, .12, 6)
        limb(b, "iron", elbow, tip, .12, .05, 6)
        sheet(b, "iron", [(cx + side * .86, y + .95, cz + .24), (cx + side * 1.2, y + .78, cz + .24), (cx + side * 1.2, y + 1.3, cz - .16), (cx + side * .86, y + 1.0, cz - .2)])
    limb(b, "iron", (cx - .95, y + 2.6, cz - .4), (cx + .95, y + 2.6, cz - .4), .07, .07, 6)
    for k in range(8):
        a, c = 2 * math.pi * k / 8, 2 * math.pi * (k + 1) / 8
        beam(b, "iron", (cx + .25 * math.sin(a), y + 3.2 + .25 * math.cos(a), cz - .55), (cx + .25 * math.sin(c), y + 3.2 + .25 * math.cos(c), cz - .55), .06)
    for x, z, turn in ((-13.0, 44.4, -1), (13.0, 44.4, -1), (-19.0, 38.0, -1), (19.0, 38.0, -1)):
        bench(b, x, z, low, turn)
    rng = random.Random(1033)
    for x, z in ((-9.5, 45.2), (9.5, 45.2), (-16.4, 45.2), (16.4, 45.2), (-22.6, 45.0), (22.6, 45.0)):   # tubs of flowers
        b.solid((x - .7, low, z - .7), (x + .7, low + .6, z + .7), "coping")
        b.solid((x - .6, low + .6, z - .6), (x + .6, low + .8, z + .6), "leaf")
        for _ in range(9):
            fx, fz = x + rng.uniform(-.5, .4), z + rng.uniform(-.5, .4)
            b.solid((fx, low + .8, fz), (fx + .16, low + rng.uniform(.9, 1.05), fz + .16), "flowers" if rng.random() < .6 else "flowers_pale")
    for x0, x1 in ((-h + 1.2, -7.6), (7.6, h - 1.2)):        # a lawn either side of the church
        b.solid((x0, high, zs + 4), (x1, high + .1, z1 - 3), "coping")
        b.box((x0 + .3, high, zs + 4.3), (x1 - .3, high + .13, z1 - 3.3), {'+y': "grass"})
    return b


def front_apron():
    """Granite flags between the quay street's pavement and a pair of terraces' doorsteps."""
    b = kit.Builder()
    common(b)
    b.box((-25.2, -.5, 34.51), (25.2, .15, 36.2), {'+y': "coping", '-x': "coping", '+x': "coping"})
    return b


def harbour_row_d():
    """A fourth terrace for the quay street, in the kit's own pattern: slate blue, cream, sea, ochre."""
    return kit.harbour_row(1037, ("slate", "cream", "sea", "ochre"), ((36, 96, 70), None, None, (170, 52, 40)))


PIECES = {
    "city/harbour_apron": harbour_apron,
    "city/mole": mole,
    "city/fora_lighthouse": lighthouse,
    "city/placo_apron": placo_apron,
    "ground/front_apron": front_apron,
    "city/harbour_row_d": harbour_row_d,
    "city/boat_shed": boat_shed,
    "city/towboat": towboat,
    "city/keepers_house": keepers_house,
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="verify the committed files instead of writing")
    check = parser.parse_args().check
    stale = 0
    for name, build in PIECES.items():
        b = build()
        data = b.glb(name.split("/")[1])
        points = [p for prim in b.prims.values() for p in prim[0]]
        lo = [min(p[i] for p in points) for i in range(3)]
        hi = [max(p[i] for p in points) for i in range(3)]
        path = OUT / f"{name}.glb"
        if check:
            same = path.is_file() and path.read_bytes() == data
            stale += not same
            if not same:
                print(f"{path.name}: out of date")
            continue
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        triangles = sum(len(prim[3]) // 3 for prim in b.prims.values())
        print(f"{name:21} x {lo[0]:7.2f}..{hi[0]:7.2f}  y {lo[1]:6.2f}..{hi[1]:6.2f}  z {lo[2]:7.2f}..{hi[2]:7.2f}  {triangles:5} tris  {len(b.prims):2} materials  {len(data) // 1024:4} KB")
    if check:
        print("Fora Haveno models:", "stale" if stale else "up to date")
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main())
