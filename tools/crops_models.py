#!/usr/bin/env python3
"""The ranches' crops: a 12 m tile of standing corn and one of ripe wheat (standard library only).

Writes assets/crops/*.glb. Everything is drawn here with vertex colours; nothing is downloaded.
Units: metres, Y up, rows along Z. Both tiles fill x and z -6..6 exactly, so they stand edge to
edge, and look right turned half round too (which the game does to every other one).

A leaf is one flat patch of four corners seen from both sides, its normals leaning up: soft light
through the whole field for the price of four triangles.

Run: python3 tools/crops_models.py
"""
import json
import math
from pathlib import Path
import random
import struct

OUT = Path(__file__).resolve().parents[1] / "assets/crops"
S = 6.0


def mix(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def shade(c, k):
    return tuple(min(255, v * k) for v in c)


class Tile:
    def __init__(self):
        self.p, self.n, self.c, self.i = [], [], [], []

    def vertex(self, p, n, c):
        l = math.sqrt(sum(v * v for v in n))
        self.p.append(p)
        self.n.append(tuple(v / l for v in n))
        self.c.append(tuple(int(round(v)) for v in c) + (255,))
        return len(self.p) - 1

    def face(self, *corners, both=False):
        for k in range(1, len(corners) - 1):
            a, b, c = corners[0], corners[k], corners[k + 1]
            self.i += [a, b, c]
            if both:
                self.i += [a, c, b]

    def save(self, name):
        lo = [min(p[k] for p in self.p) for k in range(3)]
        hi = [max(p[k] for p in self.p) for k in range(3)]
        assert len(self.p) < 65536 and all(abs(lo[k] + S) < 1e-6 and abs(hi[k] - S) < 1e-6 for k in (0, 2)), (name, lo, hi)
        blobs = [b''.join(struct.pack('<3f', *p) for p in self.p), b''.join(struct.pack('<3f', *n) for n in self.n),
                 b''.join(struct.pack('<4B', *c) for c in self.c), struct.pack(f'<{len(self.i)}H', *self.i)]
        views, at = [], 0
        for k, b in enumerate(blobs):
            views.append({'buffer': 0, 'byteOffset': at, 'byteLength': len(b), 'target': 34963 if k == 3 else 34962})
            blobs[k] = b + b'\0' * (-len(b) % 4)
            at += len(blobs[k])
        n = len(self.p)
        doc = {'asset': {'version': '2.0', 'generator': 'OUTLAND tools/crops_models.py'}, 'scene': 0, 'scenes': [{'nodes': [0]}],
               'nodes': [{'mesh': 0, 'name': name}],
               'meshes': [{'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1, 'COLOR_0': 2}, 'indices': 3, 'material': 0}]}],
               'materials': [{'name': name, 'pbrMetallicRoughness': {'baseColorFactor': [1, 1, 1, 1], 'metallicFactor': 0, 'roughnessFactor': 1}}],
               'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': n, 'type': 'VEC3', 'min': lo, 'max': hi},
                             {'bufferView': 1, 'componentType': 5126, 'count': n, 'type': 'VEC3'},
                             {'bufferView': 2, 'componentType': 5121, 'normalized': True, 'count': n, 'type': 'VEC4'},
                             {'bufferView': 3, 'componentType': 5123, 'count': len(self.i), 'type': 'SCALAR'}],
               'bufferViews': views, 'buffers': [{'byteLength': at}]}
        text = json.dumps(doc, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        OUT.mkdir(parents=True, exist_ok=True)
        (OUT / f'{name}.glb').write_bytes(struct.pack('<4sII', b'glTF', 2, 28 + len(text) + at) + struct.pack('<I4s', len(text), b'JSON') + text +
                                          struct.pack('<I4s', at, b'BIN\0') + b''.join(blobs))
        print(f'{name}: {n} vertices, {len(self.i) // 3} triangles, height {hi[1]:.2f}, {(OUT / (name + ".glb")).stat().st_size // 1024} KB')


def soil(t, rows, ridge, crest, furrow):
    """Ploughed ground: a ridge under every row, a furrow between, the edges turned down."""
    step = 2 * S / rows
    xs = [(-S, 0)] + [(-S + (r + h) * step, ridge if h == .5 else 0) for r in range(rows) for h in (.5, 1)]
    for (x0, y0), (x1, y1) in zip(xs, xs[1:]):
        n = (y0 - y1, step / 2, 0)
        c0, c1 = (crest if y else furrow for y in (y0, y1))
        t.face(t.vertex((x0, y0, -S), n, c0), t.vertex((x0, y0, S), n, c0), t.vertex((x1, y1, S), n, c1), t.vertex((x1, y1, -S), n, c1))
        for z, out in ((-S, -1), (S, 1)):
            q = [t.vertex(p, (0, .3, out), furrow) for p in ((x0, 0, z), (x1, 0, z), (x1, y1, z), (x0, y0, z))]
            t.face(*(q if out > 0 else q[::-1]))


def leaf(t, foot, yaw, length, rise, droop, width, dark, light):
    """An arching blade: off the stalk at `foot`, widest a little way out, its tip hanging."""
    dx, dz = math.cos(yaw), math.sin(yaw)
    x, y, z = foot
    m = length * .45
    n = (dx * .35, 1, dz * .35)
    a = t.vertex(foot, n, dark)
    b = t.vertex((x + dx * m - dz * width / 2, y + rise - .03, z + dz * m + dx * width / 2), n, light)
    c = t.vertex((x + dx * length, y + rise - droop, z + dz * length), n, mix(light, (196, 190, 96), .35))
    d = t.vertex((x + dx * m + dz * width / 2, y + rise + .03, z + dz * m - dx * width / 2), n, shade(light, .86))
    t.face(a, b, d, both=True)
    t.face(b, c, d, both=True)


def spike(t, foot, top, radius, low, high):
    """A three-sided spike: a stalk, a tassel."""
    a = t.vertex(top, (0, 1, 0), high)
    ring = []
    for k in range(3):
        w = 2 * math.pi * k / 3 + foot[0] * 7
        ring.append(t.vertex((foot[0] + math.cos(w) * radius, foot[1], foot[2] + math.sin(w) * radius), (math.cos(w), .35, math.sin(w)), low))
    for k in range(3):
        t.face(ring[(k + 1) % 3], ring[k], a)


def corn():
    rng = random.Random(4101)
    t = Tile()
    rows, plants = 8, 16
    soil(t, rows, .08, (112, 84, 56), (74, 55, 38))
    for r in range(rows):
        x0 = -S + (r + .5) * 2 * S / rows
        for k in range(plants):
            x, z = x0 + rng.uniform(-.06, .06), -S + (k + .5) * 2 * S / plants + rng.uniform(-.08, .08)
            tall = rng.uniform(2.05, 2.4)
            tone = rng.uniform(.9, 1.12)
            spike(t, (x, .06, z), (x + rng.uniform(-.05, .05), tall, z + rng.uniform(-.05, .05)), .034, shade((84, 104, 44), .62), shade((142, 164, 72), tone))
            # Leaves two and two about the stalk, turning a little on the way up.
            turn = rng.uniform(0, math.pi)
            count = 6
            for n in range(count):
                up = n / (count - 1)
                y = .3 + up * (tall - .75)
                reach = (.70 + .32 * math.sin(math.pi * min(1, up * 1.15))) * rng.uniform(.9, 1.1) * (1 - .25 * up)
                yaw = turn + n * math.pi + rng.uniform(-.45, .45)
                # (Kept inside the tile.)
                ex, ez = x + math.cos(yaw) * reach, z + math.sin(yaw) * reach
                if abs(ex) > S - .02: reach *= max(.2, (S - .02 - abs(x)) / abs(ex - x))
                ez = z + math.sin(yaw) * reach
                if abs(ez) > S - .02: reach *= max(.2, (S - .02 - abs(z)) / abs(ez - z))
                green = mix((58, 96, 34), (104, 152, 52), up)
                if n == 0: green = (150, 138, 74)    # (the lowest leaf has dried)
                light = shade(green, tone * (.7 + .4 * up))
                leaf(t, (x, y, z), yaw, reach, .30 - .1 * up, .34 + rng.uniform(-.08, .12), .19, shade(light, .62), light)
            # The ear, its silk, and the tassel's two sprays.
            w = turn + rng.uniform(-.4, .4)
            ex, ez = x + math.cos(w) * .06, z + math.sin(w) * .06
            spike(t, (ex, .98, ez), (ex + math.cos(w) * .07, 1.3, ez + math.sin(w) * .07), .05, shade((132, 158, 70), tone), (206, 178, 96))
            for n in range(2):
                w = turn + n * 2.6
                spike(t, (x, tall - .16, z), (x + math.cos(w) * .13, tall + rng.uniform(.1, .22), z + math.sin(w) * .13), .022, (168, 158, 84), (226, 198, 118))
    t.save('corn')


def wheat():
    rng = random.Random(4102)
    t = Tile()
    deep, mid, gold, pale = (112, 84, 38), (176, 136, 58), (222, 182, 84), (244, 216, 134)

    def lie(x, z):   # the field's surface: the same along every edge, so that tiles meet
        edge = min(1, (S - max(abs(x), abs(z))) / 1.5)
        return .60 + edge * (.045 * math.sin(x * 1.7 + z * .9) + .035 * math.sin(z * 2.3 - x * .6))
    # The body of the crop: a dark mat of stalks, its edges a wall of straw.
    n = 12
    grid = [[t.vertex((-S + 2 * S * i / n, lie(-S + 2 * S * i / n, -S + 2 * S * j / n), -S + 2 * S * j / n), (0, 1, 0), shade(mid, rng.uniform(.78, .98)))
             for j in range(n + 1)] for i in range(n + 1)]
    for i in range(n):
        for j in range(n):
            t.face(grid[i][j], grid[i][j + 1], grid[i + 1][j + 1], grid[i + 1][j])
    for side in range(4):
        w = side * math.pi / 2
        c, s = round(math.cos(w)), round(math.sin(w))
        columns = []
        for k in range(49):
            v, tone = -S + 2 * S * k / 48, rng.uniform(.84, 1.06)
            columns.append([t.vertex((S * c - v * s, y, S * s + v * c), (c, .8, s), shade(col, tone)) for y, col in ((0, deep), (.6, mid))])
        for (a0, a1), (b0, b1) in zip(columns, columns[1:]):
            t.face(a1, b1, b0, a0)
    # The ears standing out of it, leaning with the wind, drilled in rows.
    rows, along = 27, 38
    for r in range(rows):
        for k in range(along):
            x = -S + (r + .5) * 2 * S / rows + rng.uniform(-.09, .09)
            z = -S + (k + .5) * 2 * S / along + rng.uniform(-.1, .1)
            y, h = lie(x, z) - .08, rng.uniform(.34, .46)
            w, tone = rng.uniform(0, math.pi), rng.uniform(.88, 1.08)
            wide = rng.uniform(.045, .07)
            ax, az = math.cos(w) * wide, math.sin(w) * wide
            lx, lz = .05 + rng.uniform(-.05, .05), .09 + rng.uniform(-.05, .05)
            hold = lambda v: max(-S, min(S, v))
            up = (-math.sin(w) * .4, 1, math.cos(w) * .4)
            foot = t.vertex((x, y, z), up, shade(mid, tone * .8))
            left = t.vertex((hold(x + lx * .5 - ax), y + h * .62, hold(z + lz * .5 - az)), up, shade(gold, tone))
            right = t.vertex((hold(x + lx * .5 + ax), y + h * .62, hold(z + lz * .5 + az)), up, shade(gold, tone * .9))
            tip = t.vertex((hold(x + lx), y + h, hold(z + lz)), up, shade(pale, tone))
            t.face(foot, left, right, both=True)
            t.face(left, tip, right, both=True)
    t.save('wheat')


if __name__ == '__main__':
    corn()
    wheat()
