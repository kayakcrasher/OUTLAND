#!/usr/bin/env python3
"""Fora Haveno's own pieces, built from OUTLAND's city kit materials (standard library only).

Writes assets/fora-haveno/city/*.glb and ground/*.glb (shops are told by the /city/ model round them,
so a paving a doorstep lies on is kept out of there): the quay, the mole, the lighthouse (you can climb it), the
square and its steps, the flags before the terraces, and a fourth terrace. Every texture is drawn here or by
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

import generate_city_kit as kit
from roka_models import limb, beam, sheet

OUT = Path(__file__).resolve().parents[1] / "assets/fora-haveno"
SEA = -3.0

# The town's plan (as Town.hpp has it).
QUAY_HALF, QUAY_DEEP, QUAY_TOP = 98.0, 24.0, .12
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
    ladders, timber fenders, a stair down to the water, a hand crane, net racks, pots, fish boxes and
    benches. The street behind it is flush with its back edge but for a low kerb."""
    b = kit.Builder()
    common(b)
    b.material("timber", kit.flat((92, 70, 50), 8), 1, 2)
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
        b.solid((x - .18, -4.6, -.42), (x + .18, top - .3, -.1), "timber")
        x += 6
    for k in range(16):                                      # bollards, a mooring ring between
        x = -h + 9 + k * 12
        bollard(b, x, .75, top + .1)
        b.solid((x + 5.6, top - .05, .1), (x + 6.4, top + .14, .18), "iron")
    for x in (-38.0, 6.0, 50.0):                             # ladders
        for side in (-.3, .3):
            b.solid((x + side - .04, -4.5, -.2), (x + side + .04, top + .1, -.1), "iron")
        for y in range(-4, 0):
            b.solid((x - .3, y + .1, -.26), (x + .3, y + .16, -.1), "iron")
    # The stair down to the water, along the face: 14 steps of 21 cm to a landing just over it.
    x0, count = -70.0, 14
    for k in range(count):
        y = top - (k + 1) * (top - SEA - .15) / count
        b.box((x0 + k * .36, -6, -2.0), (x0 + (k + 1) * .36, y, -.1), {'+y': "coping", '-z': "wall", '+x': "coping"})
    end = x0 + count * .36
    b.box((end, -6, -2.0), (end + 3, SEA + .15, -.1), {'+y': "coping", '-z': "wall", '+x': "wall"})
    b.box((x0 - .3, -6, -2.0), (x0, top, -.1), {'-x': "wall", '-z': "wall", '+y': "coping"})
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
    for s in range(12, 58, 13):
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
