#!/usr/bin/env python3
"""Generate the Verda downtown city kit: textured GLB buildings and streetscape (standard library only).

Modelled on mid-sized American downtowns: a grid of ~80 m blocks with 12 m roadways and 4 m
sidewalks, a core of glass and stone towers around a courthouse square, and blocks of attached
2-3 storey brick "Main Street" buildings with storefronts, cornices and awnings.

  towers/*.glb      exterior shells (solid cover): office towers and mid-rises, 5 facade styles
  main_street/*.glb enterable: storefront and window openings (no glass), floors, stairs, roof
  ground/*.glb      68 m sidewalk block, courthouse-square park, parking lot, crosswalk intersection

Every texture is drawn procedurally here; walls tile with REPEAT so windows line up with floors.
Units: metres, Y up, front of a building faces -Z, origin at the ground centre.
Also writes include/outland/creator/CityAssetCatalog.hpp so the Creator catalog lists every piece.

Run: python3 tools/generate_city_kit.py [--check]
"""
import argparse
import json
import math
from pathlib import Path
import random
import struct
import sys
import zlib

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "verda" / "city"
CATALOG = ROOT / "include" / "outland" / "creator" / "CityAssetCatalog.hpp"
FLOOR = 3.6          # storey height
BAY = 3.0            # facade bay width
TEX = 64
GAS_ISLANDS = (-3.5, 3.5)       # gas_station(): the pump islands' x
GAS_PUMPS_Z = (-5.0, -3.0)      # ...and each pump's z on them
MECH_BAYS = (-5.0, 1.0)         # mechanic_shop(): the bays' x (door centres)
DEPOT_DOORS = (-15.0, 9.0)     # Verda Transporto's depot: the drive-in doorways' west edges (world::motor::depot_bays)
MECH_DOOR = 4.6                 # ...and the door openings' width
CAR_LOT_ROWS = (-6.0, 3.0)      # car_lot(): the display rows' z
CAR_LOT_SPOTS_X = (-14.0, -8.0, -2.0, 4.0, 10.0)
# parking_garage() (world::garage): 38 x 32 m, decks' tops, the ramp lanes, the rooftop mansion
GARAGE_W, GARAGE_D = 19.0, 16.0
GARAGE_DECKS = (0.1, 3.3, 6.5, 9.7)
GARAGE_LANE_A = (12.0, 18.4)    # ground -> deck 1 and deck 2 -> roof, climbing +z
GARAGE_LANE_B = (4.0, 11.4)     # deck 1 -> deck 2, climbing -z (7.4 m: room to swing in off the aisle)
GARAGE_VALET_BAY = (5.2, 10.8, -14.2, -8.2)     # x0, x1, z0, z1: the valet's bay inside the entrance (world::garage::valet_*)
GARAGE_VALET_BOOTH = (0.6, 3.4, -15.7, -13.2)   # the valet's booth, west of the entrance, its window to +z
GARAGE_RAMP_Z = (-6.0, 6.0)    # 12 m ramps (15%), leaving ~10 m turning aisles at both ends
MANSION_X, MANSION_Z = (-18.0, -3.2), (-3.0, 15.2)
MANSION_STOREY = 3.2
MANSION_DOOR_X = (-11.4, -9.8)
PRIVATE_BAY = (-12.2, -9.0, -10.8, -5.2)   # x0, x1, z0, z1 on the roof
# ballpark() (world::ballpark): the five county clubs' colours (game::sports::teams) and the diamond
BALL_TEAMS = [((18, 118, 58), (228, 182, 40)), ((104, 66, 38), (240, 122, 24)), ((26, 46, 108), (118, 190, 240)),
              ((0, 124, 126), (236, 236, 226)), ((40, 40, 44), (196, 42, 30))]
BALL_PLATE_Z = -36.0
BALL_FENCE = 88.0
BALL_GRANDSTAND = (-49.6, 3.4, 25.6, 27.0, .45, .8, 8)   # front z; a wing's seats from x, to; the end aisle to; row rise, row depth, rows
BALL_DUGOUT = (16.0, 28.0)                         # the dugouts along each line: from, to (m from the plate)
BALL_LOCKER = (-44.0, -30.0, -62.0, -52.0)


# ---------------------------------------------------------------- textures
def png(width, height, pixels):
    raw = b"".join(b"\x00" + bytes(c for px in pixels[y * width:(y + 1) * width] for c in px) for y in range(height))
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def clamp(c):
    return max(0, min(255, int(c)))


def shade(color, amount):
    return tuple(clamp(c + amount) for c in color)


class Canvas:
    def __init__(self, w=TEX, h=TEX, color=(128, 128, 128), seed=1):
        self.w, self.h, self.rng = w, h, random.Random(seed)
        self.px = [color] * (w * h)

    def rect(self, x0, y0, x1, y1, color, noise=0):
        for y in range(max(0, y0), min(self.h, y1)):
            for x in range(max(0, x0), min(self.w, x1)):
                self.px[y * self.w + x] = shade(color, self.rng.randint(-noise, noise)) if noise else color

    def noise(self, amount):
        self.px = [shade(c, self.rng.randint(-amount, amount)) for c in self.px]

    def encode(self):
        return png(self.w, self.h, self.px)


def brick(base, mortar=(196, 188, 172), seed=3):
    c = Canvas(color=mortar, seed=seed)
    for row in range(0, TEX, 8):
        offset = 8 if (row // 8) % 2 else 0
        for col in range(-16, TEX, 16):
            tone = c.rng.randint(-14, 14)
            c.rect(col + offset + 1, row + 1, col + offset + 15, row + 7, shade(base, tone), 6)
    return c


def flat(color, noise=6, seed=5):
    c = Canvas(color=color, seed=seed)
    c.noise(noise)
    return c


def wood():
    c = Canvas(color=(132, 96, 60), seed=7)
    for y in range(TEX):
        plank = (y // 8) % 2
        for x in range(TEX):
            seam = 30 if y % 8 == 0 or (x + plank * 23) % 48 == 0 else 0
            c.px[y * TEX + x] = shade((140, 102, 64) if plank else (126, 90, 57), c.rng.randint(-8, 8) - seam)
    return c


def gravel_roof():
    c = Canvas(color=(84, 82, 78), seed=11)
    for i in range(len(c.px)):
        c.px[i] = shade(c.px[i], c.rng.choice((0, 0, 14, -12, 22)) + c.rng.randint(-6, 6))
    return c


def pavers():
    c = Canvas(color=(178, 174, 164), seed=13)
    c.noise(7)
    for i in range(0, TEX, 32):  # 1.5 m slabs on a 3 m tile
        c.rect(i, 0, i + 1, TEX, (138, 134, 126))
        c.rect(0, i, TEX, i + 1, (138, 134, 126))
    return c


def grass():
    c = Canvas(color=(92, 138, 62), seed=17)
    for i in range(len(c.px)):
        c.px[i] = shade(c.px[i], c.rng.randint(-16, 16))
    return c


def asphalt(lines=None):
    c = Canvas(color=(70, 72, 71), seed=19)
    c.noise(6)
    for (x0, y0, x1, y1, color) in lines or []:
        c.rect(x0, y0, x1, y1, color, 6)
    return c


def window_tile(wall, frame, glass, sill_ratio=.25, head_ratio=.85, width_ratio=.56, seed=23):
    """One bay x one storey: punched window in a wall (image top = top of the storey)."""
    c = Canvas(color=wall, seed=seed)
    c.noise(5)
    x0, x1 = int(TEX * (1 - width_ratio) / 2), int(TEX * (1 + width_ratio) / 2)
    y0, y1 = int(TEX * (1 - head_ratio)), int(TEX * (1 - sill_ratio))
    c.rect(x0 - 2, y0 - 2, x1 + 2, y1 + 3, frame)
    c.rect(x0, y0, x1, y1, glass, 4)
    c.rect(x0, y0 + (y1 - y0) // 3, x1, y0 + (y1 - y0) // 3 + 1, frame)  # transom
    c.rect((x0 + x1) // 2, y0, (x0 + x1) // 2 + 1, y1, frame)            # mullion
    c.rect(x0 - 4, y1 + 1, x1 + 4, y1 + 4, shade(wall, 30))               # stone sill
    return c


def curtain_wall(glass, mullion, spandrel, seed=29):
    """Glass curtain wall: full-height glazing, slim mullions, a spandrel band at each floor."""
    c = Canvas(color=glass, seed=seed)
    for y in range(TEX):
        for x in range(TEX):
            # Vertical sky reflection gradient across each pane.
            lift = int(26 * (1 - y / TEX)) + (8 if (x // 16) % 2 else 0)
            c.px[y * TEX + x] = shade(glass, lift + c.rng.randint(-3, 3))
    c.rect(0, TEX - 9, TEX, TEX, spandrel, 3)
    for x in (0, 31, 32, 63):
        c.rect(x, 0, x + 1, TEX, mullion)
    c.rect(0, 0, TEX, 1, mullion)
    return c


def ribbon(concrete, glass, seed=31):
    c = Canvas(color=concrete, seed=seed)
    c.noise(5)
    c.rect(0, 14, TEX, 44, glass, 3)
    for x in range(0, TEX, 16):
        c.rect(x, 14, x + 1, 44, shade(concrete, -40))
    return c


def storefront(frame, glass, sign, seed=37):
    """Ground-floor bay of a tower: sign band, tall glazing, kick plate."""
    c = Canvas(color=frame, seed=seed)
    c.rect(0, 0, TEX, 12, sign, 4)
    c.rect(3, 15, TEX - 3, 56, glass, 4)
    c.rect(TEX // 2, 15, TEX // 2 + 2, 56, frame)
    c.rect(0, 56, TEX, TEX, shade(frame, -20), 3)
    return c


def stripes(a, b, width=8, seed=41):
    c = Canvas(color=a, seed=seed)
    for x in range(0, TEX, width * 2):
        c.rect(x, 0, x + width, TEX, b, 4)
    c.noise(3)
    return c


def chevrons(base, line, seed=43):
    """Art deco spandrel: stacked chevrons in bronze, a fine border."""
    c = Canvas(color=base, seed=seed)
    c.noise(3)
    for y in range(TEX):
        for x in range(TEX):
            v = (y + abs(x - TEX // 2)) % 16
            if v < 3:
                c.px[y * TEX + x] = shade(line, c.rng.randint(-6, 6))
    c.rect(0, 0, TEX, 2, line)
    c.rect(0, TEX - 2, TEX, TEX, line)
    return c


def limestone(color, seed=47):
    """Dressed limestone: faint coursing every 0.6 m on a 1.2 m tile."""
    c = Canvas(color=color, seed=seed)
    c.noise(4)
    for y in (0, TEX // 2):
        c.rect(0, y, TEX, y + 1, shade(color, -22))
    for x, y0 in ((0, 0), (TEX // 2, TEX // 2)):
        c.rect(x, y0, x + 1, y0 + TEX // 2, shade(color, -18))
    return c


def checker(a, b, cells=4, seed=53):
    """Terrazzo / marble floor: a checkerboard of two stones with a brass strip between."""
    c = Canvas(color=a, seed=seed)
    size = TEX // cells
    for j in range(cells):
        for i in range(cells):
            if (i + j) % 2:
                c.rect(i * size, j * size, (i + 1) * size, (j + 1) * size, b, 5)
    c.noise(3)
    for k in range(0, TEX, size):
        c.rect(k, 0, k + 1, TEX, (176, 140, 70))
        c.rect(0, k, TEX, k + 1, (176, 140, 70))
    return c


def vinyl_tiles(a, b, cells=4, seed=59):
    """A shop's vinyl tile floor: two close greys in a checkerboard, thin pale joints."""
    c = Canvas(color=a, seed=seed)
    size = TEX // cells
    for j in range(cells):
        for i in range(cells):
            if (i + j) % 2:
                c.rect(i * size, j * size, (i + 1) * size, (j + 1) * size, b, 3)
    c.noise(2)
    for k in range(0, TEX, size):
        c.rect(k, 0, k + 1, TEX, (206, 208, 204))
        c.rect(0, k, TEX, k + 1, (206, 208, 204))
    return c


# ---------------------------------------------------------------- mesh builder
class Builder:
    """Boxes with per-face materials. UVs are in tile units (REPEAT), so textures stay 1:1 with metres."""
    def __init__(self):
        self.materials = {}   # name -> (canvas, tile_u, tile_v)
        self.prims = {}       # name -> (positions, normals, uvs, indices)

    def material(self, name, canvas, tile_u=BAY, tile_v=FLOOR):
        self.materials.setdefault(name, (canvas, tile_u, tile_v))
        return name

    def quad(self, material, corners, normal, uv_axes):
        canvas, tu, tv = self.materials[material]
        positions, normals, uvs, indices = self.prims.setdefault(material, ([], [], [], []))
        base = len(positions)
        (ua, uo), (va, vo) = uv_axes  # (axis index, origin) for u and v; v grows downward
        for p in corners:
            positions.append(p)
            normals.append(normal)
            u = (p[ua] - uo) / tu if ua >= 0 else 0
            v = (vo - p[va]) / tv if va == 1 else (p[va] - vo) / tv
            uvs.append((u, v))
        indices += [base, base + 1, base + 2, base, base + 2, base + 3]

    def box(self, lo, hi, faces, v_origin=None):
        """faces: dict side->material for sides '+x','-x','+y','-y','+z','-z' (missing sides skipped).
        Vertical faces use v measured down from v_origin (default: box top) so storeys line up."""
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        top = hi[1] if v_origin is None else v_origin
        if '+y' in faces:
            self.quad(faces['+y'], [(x0, y1, z0), (x0, y1, z1), (x1, y1, z1), (x1, y1, z0)], (0, 1, 0), ((0, 0), (2, 0)))
        if '-y' in faces:
            self.quad(faces['-y'], [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], (0, -1, 0), ((0, 0), (2, 0)))
        if '-z' in faces:
            self.quad(faces['-z'], [(x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)], (0, 0, -1), ((0, x1 * 0), (1, top)))
        if '+z' in faces:
            self.quad(faces['+z'], [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], (0, 0, 1), ((0, 0), (1, top)))
        if '+x' in faces:
            self.quad(faces['+x'], [(x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1)], (1, 0, 0), ((2, 0), (1, top)))
        if '-x' in faces:
            self.quad(faces['-x'], [(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)], (-1, 0, 0), ((2, 0), (1, top)))

    def solid(self, lo, hi, material, v_origin=None):
        self.box(lo, hi, {s: material for s in ('+x', '-x', '+y', '-y', '+z', '-z')}, v_origin)

    def raw(self, material, corners, normal, uvs):
        """One quad with explicit UVs (curved surfaces: columns, drums, domes, pediments)."""
        positions, normals, out_uvs, indices = self.prims.setdefault(material, ([], [], [], []))
        base = len(positions)
        positions += corners
        normals += [normal] * 4
        out_uvs += uvs
        indices += [base, base + 1, base + 2, base, base + 2, base + 3]

    def ring(self, material, cx, cz, r0, r1, y0, y1, sides=16, top_cap=False):
        """A vertical band of a round thing: a column or drum (r0 == r1), or a cone/dome course."""
        tu, tv = self.materials[material][1], self.materials[material][2]
        circumference = 2 * math.pi * max(r0, r1, .01)
        for k in range(sides):
            a0, a1 = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
            p = [(cx + r0 * math.sin(a0), y0, cz + r0 * math.cos(a0)), (cx + r0 * math.sin(a1), y0, cz + r0 * math.cos(a1)),
                 (cx + r1 * math.sin(a1), y1, cz + r1 * math.cos(a1)), (cx + r1 * math.sin(a0), y1, cz + r1 * math.cos(a0))]
            mid = (a0 + a1) / 2
            slope = (r0 - r1) / max(.001, abs(y1 - y0)) if y1 != y0 else 0
            n = (math.sin(mid), slope, math.cos(mid))
            length = math.sqrt(sum(c * c for c in n))
            n = tuple(c / length for c in n)
            u0, u1 = circumference * k / sides / tu, circumference * (k + 1) / sides / tu
            self.raw(material, p, n, [(u0, y0 / tv), (u1, y0 / tv), (u1, y1 / tv), (u0, y1 / tv)])
        if top_cap:
            for k in range(sides):
                a0, a1 = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
                p = [(cx, y1, cz), (cx, y1, cz), (cx + r1 * math.sin(a0), y1, cz + r1 * math.cos(a0)), (cx + r1 * math.sin(a1), y1, cz + r1 * math.cos(a1))]
                self.raw(material, p, (0, 1, 0), [(0, 0), (0, 0), (0, r1 / tv), (r1 / tu, 0)])

    def dome(self, material, cx, cz, r, y0, courses=7, sides=24, rise=1.0):
        """A hemispherical dome (rise scales its height) in stacked courses."""
        for c in range(courses):
            t0, t1 = math.pi / 2 * c / courses, math.pi / 2 * (c + 1) / courses
            self.ring(material, cx, cz, r * math.cos(t0), max(.001, r * math.cos(t1)),
                      y0 + rise * r * math.sin(t0), y0 + rise * r * math.sin(t1), sides)

    def pediment(self, material, x0, x1, y0, height, z, depth):
        """A triangular gable over a portico: front and back triangles and two roof slopes."""
        xm = (x0 + x1) / 2
        tu, tv = self.materials[material][1], self.materials[material][2]
        for zz, nz in ((z, -1), (z + depth, 1)):
            tri = [(x0, y0, zz), (x1, y0, zz), (xm, y0 + height, zz), (xm, y0 + height, zz)]
            if nz > 0:
                tri = [tri[1], tri[0], tri[2], tri[3]]
            self.raw(material, tri, (0, 0, nz), [(p[0] / tu, p[1] / tv) for p in tri])
        run = (x1 - x0) / 2
        length = math.hypot(run, height)
        for side in (-1, 1):
            edge = x0 if side < 0 else x1
            n = (side * height / length, run / length, 0)
            quad = [(edge, y0, z), (xm, y0 + height, z), (xm, y0 + height, z + depth), (edge, y0, z + depth)]
            if side > 0:
                quad = [quad[1], quad[0], quad[3], quad[2]]
            self.raw(material, quad, n, [(0, 0), (length / tu, 0), (length / tu, depth / tv), (0, depth / tv)])

    def glb(self, name):
        names = [m for m in self.materials if m in self.prims]
        blobs, views, accessors, primitives, images, textures, materials = [], [], [], [], [], [], []
        def add(blob, target=None):
            views.append({"buffer": 0, "byteLength": len(blob), **({"target": target} if target else {})})
            blobs.append(blob)
            return len(views) - 1
        for index, m in enumerate(names):
            positions, normals, uvs, indices = self.prims[m]
            assert len(positions) < 65536, (name, m)
            lo = [min(p[i] for p in positions) for i in range(3)]
            hi = [max(p[i] for p in positions) for i in range(3)]
            a = len(accessors)
            accessors += [
                {"bufferView": add(b"".join(struct.pack("<3f", *p) for p in positions), 34962), "componentType": 5126,
                 "count": len(positions), "type": "VEC3", "min": lo, "max": hi},
                {"bufferView": add(b"".join(struct.pack("<3f", *n) for n in normals), 34962), "componentType": 5126,
                 "count": len(normals), "type": "VEC3"},
                {"bufferView": add(b"".join(struct.pack("<2f", *t) for t in uvs), 34962), "componentType": 5126,
                 "count": len(uvs), "type": "VEC2"},
                {"bufferView": add(b"".join(struct.pack("<H", i) for i in indices), 34963), "componentType": 5123,
                 "count": len(indices), "type": "SCALAR"},
            ]
            images.append({"bufferView": add(self.materials[m][0].encode()), "mimeType": "image/png"})
            textures.append({"sampler": 0, "source": index})
            materials.append({"name": m, "pbrMetallicRoughness": {"baseColorTexture": {"index": index},
                                                                   "metallicFactor": 0, "roughnessFactor": 1}})
            primitives.append({"attributes": {"POSITION": a, "NORMAL": a + 1, "TEXCOORD_0": a + 2},
                               "indices": a + 3, "material": index})
        binary = b""
        for view, blob in zip(views, blobs):
            binary += b"\x00" * ((-len(binary)) % 4)
            view["byteOffset"] = len(binary)
            binary += blob
        binary += b"\x00" * ((-len(binary)) % 4)
        document = {
            "asset": {"version": "2.0", "generator": "OUTLAND generate_city_kit.py"},
            "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"name": name, "mesh": 0}],
            "meshes": [{"name": name, "primitives": primitives}], "materials": materials, "textures": textures,
            "samplers": [{"magFilter": 9728, "minFilter": 9728, "wrapS": 10497, "wrapT": 10497}],
            "images": images, "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(binary)}],
        }
        text = json.dumps(document, separators=(",", ":")).encode()
        text += b" " * ((-len(text)) % 4)
        return (struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(binary))
                + struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(binary), b"BIN\x00") + binary)


ALL_SIDES = ('+x', '-x', '+y', '-y', '+z', '-z')


def wall_with_openings(b, axis, fixed, span, height, thickness, openings, outer, inner, outward, base=0.0):
    """A wall along `axis` ('x' or 'z') at coordinate `fixed`, from span[0] to span[1] and base..height,
    split into boxes around rectangular openings [(a0, a1, y0, y1)]. `outward` is +1/-1 (outer face)."""
    cuts = sorted({span[0], span[1], *[c for o in openings for c in (o[0], o[1])]})
    t0, t1 = (fixed, fixed + thickness) if outward < 0 else (fixed - thickness, fixed)
    for a0, a1 in zip(cuts, cuts[1:]):
        if a1 - a0 < 1e-4:
            continue
        holes = sorted((o[2], o[3]) for o in openings if o[0] <= a0 + 1e-4 and o[1] >= a1 - 1e-4)
        y = base
        for h0, h1 in holes + [(height, height)]:
            if h0 - y > 1e-4:
                lo = (a0, y, t0) if axis == 'x' else (t0, y, a0)
                hi = (a1, h0, t1) if axis == 'x' else (t1, h0, a1)
                out_face = ('-z' if outward < 0 else '+z') if axis == 'x' else ('-x' if outward < 0 else '+x')
                in_face = ('+z' if outward < 0 else '-z') if axis == 'x' else ('+x' if outward < 0 else '-x')
                faces = {s: outer for s in ALL_SIDES}
                faces[in_face] = inner
                b.box(lo, hi, faces, v_origin=height)
            y = max(y, h1)


# ---------------------------------------------------------------- buildings
def tower(style, width, depth, floors, setback=0, setback_at=0, crown=True):
    styles = {
        "glass_blue": (curtain_wall((70, 116, 148), (46, 52, 58), (38, 44, 52)), (52, 58, 66)),
        "glass_dark": (curtain_wall((44, 52, 60), (24, 26, 28), (30, 32, 34), seed=43), (34, 36, 38)),
        "stone": (window_tile((196, 182, 150), (120, 104, 82), (60, 78, 96), width_ratio=.5), (210, 198, 168)),
        "brick": (window_tile((150, 68, 50), (232, 226, 210), (54, 70, 84)), (226, 218, 198)),
        "concrete": (ribbon((168, 166, 160), (58, 74, 90)), (186, 184, 178)),
    }
    facade, trim_color = styles[style]
    b = Builder()
    b.material("facade", facade)
    b.material("storefront", storefront((40, 42, 44), (70, 92, 104), shade(trim_color, -30)), BAY, 4.5)
    b.material("trim", flat(trim_color, 5), BAY, 1)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("mech", flat((150, 150, 146), 4), 3, 3)
    w, d = width / 2, depth / 2
    ground = 4.5
    top = ground + floors * FLOOR
    b.box((-w, 0, -d), (w, ground, d), {s: "storefront" for s in ('+x', '-x', '+z', '-z')}, v_origin=ground)
    b.solid((-w - .25, ground, -d - .25), (w + .25, ground + .5, d + .25), "trim")  # podium cornice
    if setback and setback_at:
        mid = ground + setback_at * FLOOR
        b.box((-w, ground + .5, -d), (w, mid, d), {s: "facade" for s in ('+x', '-x', '+z', '-z')}, v_origin=mid)
        b.box((-w, mid, -d), (w, mid + .4, d), {'+y': "roof", '+x': "trim", '-x': "trim", '+z': "trim", '-z': "trim"})
        w2, d2 = w - setback, d - setback
        b.box((-w2, mid + .4, -d2), (w2, top, d2), {s: "facade" for s in ('+x', '-x', '+z', '-z')}, v_origin=top)
        w, d = w2, d2
    else:
        b.box((-w, ground + .5, -d), (w, top, d), {s: "facade" for s in ('+x', '-x', '+z', '-z')}, v_origin=top)
    # Parapet, roof and rooftop mechanical penthouse.
    b.box((-w, top, -d), (w, top + .05, d), {'+y': "roof"})
    for lo, hi in (((-w - .2, top, -d - .2), (w + .2, top + 1.0, -d + .2)), ((-w - .2, top, d - .2), (w + .2, top + 1.0, d + .2)),
                   ((-w - .2, top, -d), (-w + .2, top + 1.0, d)), ((w - .2, top, -d), (w + .2, top + 1.0, d))):
        b.solid(lo, hi, "trim")
    if crown:
        b.solid((-w * .45, top, -d * .4), (w * .35, top + 3.2, d * .3), "mech")
    return b


def stair_flight(b, x0, x1, start, foot, height, count, reverse, tread_mat, riser_mat,
                 *, free_span=False, wall=True):
    """Use finished floor heights. The last tread meets the landing, including on descent."""
    pitch = .28
    rise = height / count
    end = start + count * pitch
    direction = -1 if reverse else 1
    low, high = (end, start) if reverse else (start, end)
    landing = foot + height
    if "stair_iron" not in b.materials:
        b.material("stair_iron", flat((47, 54, 57), 3), 1, 1)
        b.material("stair_oak", flat((143, 82, 42), 7), 1, 1)
        b.material("stair_edge", flat((211, 172, 101), 4), 1, 1)
    for k in range(count):
        z = start + (count - 1 - k if reverse else k) * pitch
        y = foot + (k + 1) * rise
        # Keep the tower's underside clear. Other buildings have enclosed space beneath.
        bottom = y - rise if free_span else foot
        front = "+z" if reverse else "-z"
        faces = {"+x": riser_mat, "-x": riser_mat, front: riser_mat}
        if free_span:
            faces["-y"] = riser_mat
        if k == count - 1 or free_span:
            faces["-z" if reverse else "+z"] = riser_mat
        b.box((x0, bottom, z), (x1, y, z + pitch), faces)
        nose = z + pitch - .036 if reverse else z
        deck = z if reverse else z + .036
        b.box((x0, bottom, deck), (x1, y, deck + pitch - .036), {"+y": tread_mat})
        b.box((x0, bottom, nose), (x1, y, nose + .036), {"+y": "stair_edge"})

    def rail(x, h, slope, material):
        # Shear the beam in Y so it follows the treads, transforming face normals too.
        first = len(b.prims[material][0]) if material in b.prims else 0
        b.solid((x - .036, h, start), (x + .036, h + .066, end), material)
        pos, normals, _, _ = b.prims[material]
        for i in range(first, len(pos)):
            px, py, pz = pos[i]
            pos[i] = (px, py + slope * (pz - low), pz)
            nx, ny, nz = normals[i]
            nz -= slope * ny
            length = math.hypot(nx, ny, nz)
            normals[i] = (nx / length, ny / length, nz / length)

    # Posts terminate inside the rail and step. Skip both hidden caps, keeping
    # the tower under the 16-bit mesh index limit.
    sides = {side: "stair_iron" for side in ("+x", "-x", "+z", "-z")}
    # Keep both landings open to the next flight. The guard on the floor above
    # follows the long edge of the opening and returns only across the low end.
    for x in ([x0 + .055] if wall else [x0 + .055, x1 - .055]):
        # A continuous stringer ties the uprights to the tread ends. The upper
        # guard sits on a return fixed to the slab, not over the empty shaft.
        rail(x, foot + .135, direction * rise / pitch, "stair_oak")
        b.solid((x - .065, landing - .14, start), (x + .065, landing + .015, end), "stair_oak")
        rail(x, foot + .96, direction * rise / pitch, "stair_oak")
        rail(x, foot + .54, direction * rise / pitch, "stair_iron")
        rail(x, landing + .96, 0, "stair_oak")
        rail(x, landing + .51, 0, "stair_iron")
        for k in range(count):
            z = low + direction * (k + .5) * pitch
            y = foot + (k + 1) * rise
            b.box((x - .019, y, z - .019), (x + .019, y + .87, z + .019), sides)
            b.box((x - .019, landing, z - .019), (x + .019, landing + .96, z + .019), sides)
        b.solid((x - .039, landing, high - .039), (x + .039, landing + 1.05, high + .039), "stair_iron")
    b.solid((x0, landing - .14, low - .05), (x1, landing + .015, low + .05), "stair_oak")
    for offset, material in ((.51, "stair_iron"), (.96, "stair_oak")):
        b.solid((x0, landing + offset, low - .036), (x1, landing + offset + .066, low + .036), material)
    for i in range(6):
        x = x0 + .055 + i * (x1 - x0 - .11) / 5
        b.solid((x - .024, landing, low - .024), (x + .024, landing + .96, low + .024), "stair_iron")


def party_wall_trim(b, half_width, half_depth, levels):
    """Low timber panels on the two solid side walls. Keep storefronts and doors clear."""
    b.material("wainscot", flat((109, 77, 57), 5), 1, 1)
    b.material("moulding", flat((70, 49, 40), 4), 1, 1)
    bays = round(half_depth * 2 / 1.25)
    for y in levels:
        for side in (-1, 1):
            def strip(lo, hi, depth, z0, z1, material):
                x0, x1 = sorted((side * half_width, side * (half_width - depth)))
                b.solid((x0, y + lo, z0), (x1, y + hi, z1), material)
            strip(0, .83, .012, -half_depth, half_depth, "wainscot")
            strip(0, .105, .033, -half_depth, half_depth, "moulding")
            strip(.82, .875, .045, -half_depth, half_depth, "moulding")
            for i in range(1, bays):
                z = half_depth * (2 * i / bays - 1)
                strip(.105, .82, .024, z - .023, z + .023, "moulding")


def main_street(width, depth, storeys, brick_color, trim_color, awning, seed):
    """Enterable attached commercial building. Front (storefront) faces -Z; party walls on +-X."""
    b = Builder()
    rng = random.Random(seed)
    b.material("brick", brick(brick_color, seed=seed), 1.2, 1.2)
    # Interiors are kept dim so openings read as windows from the street.
    b.material("plaster", flat((128, 120, 108), 4), 3, 3)
    b.material("trim", flat(trim_color, 5), 3, 1)
    b.material("floor", wood(), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("frame", flat((44, 46, 48), 3), 3, 3)
    if awning:
        b.material("awning", stripes(awning, (236, 230, 216)), 1.5, 1.5)
    w, d = width / 2, depth / 2
    t = .3
    slab = .2
    height = storeys * FLOOR + .9  # parapet
    bays = int(round(width / BAY))
    # Front: ground-floor storefront (doors walkable, display windows on a low sill), upper windows.
    front, back, lintels = [], [], []
    for i in range(bays):
        x0 = -w + i * width / bays
        x1 = x0 + width / bays
        door = i % 2 == (bays // 2) % 2
        front.append((x0 + .35, x1 - .35, slab, 3.0) if door else (x0 + .35, x1 - .35, .75, 3.0))
        for s in range(1, storeys):
            base = s * FLOOR
            front.append(((x0 + x1) / 2 - .65, (x0 + x1) / 2 + .65, base + .95, base + 2.75))
            lintels.append(((x0 + x1) / 2, base))
            if rng.random() < .7:
                back.append(((x0 + x1) / 2 - .6, (x0 + x1) / 2 + .6, base + .95, base + 2.6))
    back.append((-w + 1.2, -w + 2.6, slab, 2.6))  # rear door to the alley / parking
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front, "brick", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, back, "brick", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, [], "brick", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, [], "brick", "plaster", +1)
    # Switchback stairs along the +X party wall: flight s climbs from floor s to s+1 in lane s % 2,
    # alternating direction, so every flight has open headroom (the next flight is in the other lane).
    # 0.2 m risers, 0.28 m treads; each floor has a hole over the flight that arrives at it.
    steps = int(round(FLOOR / .2))
    run = steps * .28
    sz0 = -d + 2.5
    lane = lambda s: (w - t - 1.3 * (1 + s % 2), w - t - 1.3 * (s % 2))
    for s in range(storeys + 1):
        y = s * FLOOR
        faces = {'+y': "roof" if s == storeys else "floor", '-y': "plaster", '+x': "plaster", '-x': "plaster", '+z': "plaster", '-z': "plaster"}
        if s == 0:
            b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
            continue
        if s == storeys:
            b.box((-w + t, y, -d + t), (w - t, y + slab, d - t), {'+y': "roof", '-y': "plaster"})
            continue
        hx0, hx1 = lane(s - 1)
        hz0, hz1 = sz0, sz0 + run
        for lo, hi in (((-w + t, y, -d + t), (hx0, y + slab, d - t)), ((hx1, y, -d + t), (w - t, y + slab, d - t)),
                       ((hx0, y, -d + t), (hx1, y + slab, hz0)), ((hx0, y, hz1), (hx1, y + slab, d - t))):
            if hi[0] - lo[0] > 1e-3 and hi[2] - lo[2] > 1e-3:
                b.box(lo, hi, faces)
    for s in range(storeys - 1):
        base = s * FLOOR + slab
        x0, x1 = lane(s)
        stair_flight(b, x0, x1, sz0, base, FLOOR, steps, s % 2, "floor", "frame", wall=s % 2 == 0)
    party_wall_trim(b, w - t, d - t, [s * FLOOR + slab for s in range(storeys)])
    # Stone lintels and sills frame every upper window.
    for cx, base in lintels:
        b.solid((cx - .8, base + 2.75, -d - .08), (cx + .8, base + 2.98, -d), "trim")
        b.solid((cx - .75, base + .83, -d - .1), (cx + .75, base + .95, -d), "trim")
    # Facade dressing: storefront frame band, sign band, cornice, awning over the doors.
    b.solid((-w, 3.0, -d - .12), (w, 3.55, -d), "trim")
    b.solid((-w - .1, height - .55, -d - .45), (w + .1, height, -d), "trim")
    b.solid((-w, storeys * FLOOR - .2, -d - .2), (w, storeys * FLOOR, -d), "trim")
    b.solid((-w + .2, 0, -d - .1), (-w + .45, 3.0, -d), "frame")
    b.solid((w - .45, 0, -d - .1), (w - .2, 3.0, -d), "frame")
    if awning:
        b.solid((-w + .5, 3.0, -d - 1.6), (w - .5, 3.12, -d), "awning")
    return b


# ---------------------------------------------------------------- Stela Turo
STELA_FLOORS = 17
STELA_TIERS = [  # (first floor, end floor, half width, half depth): the art deco setbacks
    (0, 11, 15.0, 12.0),
    (11, 15, 12.5, 10.0),
    (15, 17, 10.5, 8.5),
]
STELA_STAIR_LANE = 1.3          # each stair core is two 1.3 m lanes (switchback flights)
STELA_STAIR_Z0 = -6.5           # flights run along Z from here (18 risers of 0.2 m, 0.28 m treads)
STELA_SLAB = .25
STELA_WALL = .35
STELA_DOOR = 3.0     # half the lobby doorway's width (inside the gold frame)


def stela_tier(floor):
    for first, end, hw, hd in STELA_TIERS:
        if first <= floor < end:
            return first, end, hw, hd
    return STELA_TIERS[-1]


def slab_with_holes(b, x0, x1, z0, z1, y, thick, holes, top, bottom):
    """A floor slab over the rectangle, cut round rectangular holes [(x0, x1, z0, z1)]."""
    xs = sorted({x0, x1, *[c for h in holes for c in (h[0], h[1]) if x0 < c < x1]})
    zs = sorted({z0, z1, *[c for h in holes for c in (h[2], h[3]) if z0 < c < z1]})
    for a0, a1 in zip(xs, xs[1:]):
        for c0, c1 in zip(zs, zs[1:]):
            mx, mz = (a0 + a1) / 2, (c0 + c1) / 2
            if any(h[0] < mx < h[1] and h[2] < mz < h[3] for h in holes):
                continue
            b.box((a0, y, c0), (a1, y + thick, c1), {'+y': top, '-y': bottom, '+x': bottom, '-x': bottom, '+z': bottom, '-z': bottom})


def stela_lane(core, flight):
    """X span of the lane flight `flight` climbs in, in stair core 'L' or 'R' (inside the top tier)."""
    inner = STELA_TIERS[-1][2] - STELA_WALL
    k = flight % 2
    if core == 'R':
        return inner - STELA_STAIR_LANE * (1 + k), inner - STELA_STAIR_LANE * k
    return -inner + STELA_STAIR_LANE * k, -inner + STELA_STAIR_LANE * (1 + k)


def stela_flights(core):
    """Flights in a core: flight s climbs from floor s to floor s + 1. The right core goes on up to
    the roof from the penthouse; the left one stops at the penthouse."""
    return range(STELA_FLOORS if core == 'R' else STELA_FLOORS - 1)


def stela_turo():
    """Stela Turo, Verda City's art deco skyscraper (front faces -Z). Seventeen storeys of dressed
    limestone in three setbacks (30 x 24 m to the 11th floor, 25 x 20 m to the 15th, 21 x 17 m to the
    top), piers running up between the windows, bronze chevron spandrels, gold trim, a stepped crown
    and a gold spire (top 86 m). Every window is open (no glass). Every floor is open plan round a
    few columns, with two switchback stair cores, one at each side; the left core climbs to the
    penthouse (the 17th floor: a furnished suite on a marble floor), the right one on up to a stair
    house on the roof. The setback roofs are terraces, reached through doors on the 12th and 16th
    floors."""
    b = Builder()
    stone = limestone((228, 216, 186))
    for tier in ("a", "b", "c", "crown"):
        b.material("stone_" + tier, stone, 1.2, 1.2)
    b.material("granite", flat((52, 50, 54), 4), 3, 3)
    b.material("bronze", chevrons((84, 66, 44), (196, 156, 72)), 2.5, 1.5)
    b.material("gold", flat((214, 172, 74), 3), 1, 1)
    b.material("sill", flat((150, 118, 62), 4), 1, 1)
    # Interiors kept dimmer than the stone so the open windows read as windows from the street.
    b.material("plaster", flat((132, 124, 110), 3), 3, 3)
    b.material("partition", flat((214, 206, 188), 3), 3, 3)
    b.material("terrazzo", checker((196, 190, 176), (150, 144, 132)), 2.4, 2.4)
    b.material("marble", checker((236, 232, 224), (34, 34, 38), 4), 1.6, 1.6)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("frame", flat((44, 46, 48), 3), 3, 3)
    b.material("wood", wood(), 3, 3)
    b.material("velvet", flat((26, 96, 92), 6), 1, 1)
    b.material("linen", flat((232, 228, 216), 3), 1, 1)
    b.material("black", flat((22, 22, 24), 2), 1, 1)
    b.material("white", flat((242, 242, 238), 2), 1, 1)
    b.material("rug", stripes((120, 30, 40), (196, 156, 72), 4), 1, 1)
    t, slab = STELA_WALL, STELA_SLAB
    roof_y = STELA_FLOORS * FLOOR
    bay = 2.5
    # ---- exterior walls, tier by tier, with every window open
    for index, (first, end, hw, hd) in enumerate(STELA_TIERS):
        mat = "stone_" + "abc"[index]
        y0, y1 = first * FLOOR, end * FLOOR
        for axis, fixed, half, outward in (('x', -hd, hw, -1), ('x', hd, hw, 1), ('z', -hw, hd, -1), ('z', hw, hd, 1)):
            span = (-half, half) if axis == 'x' else (-half + t, half - t)
            bays = max(1, int(round((span[1] - span[0]) / bay)))
            width = (span[1] - span[0]) / bays
            openings = []
            for i in range(bays):
                a0 = span[0] + i * width + .55
                a1 = span[0] + (i + 1) * width - .55
                centre = (a0 + a1) / 2
                for floor in range(first, end):
                    base = floor * FLOOR + slab
                    if floor == 0:
                        # The lobby: one wide doorway in the middle of the front and back (added
                        # below, inside the gold frame), shop windows elsewhere.
                        if not (abs(centre) < width * .8 and axis == 'x'):
                            openings.append((a0, a1, .9, 3.2))
                    elif floor == first and axis == 'x' and outward < 0 and abs(centre) < width * 1.2 and first > 0:
                        openings.append((a0, a1, base, base + 2.6))   # french doors onto the terrace
                    elif floor == STELA_FLOORS - 1:
                        openings.append((a0, a1, base + .45, base + 3.05))  # the penthouse: tall windows
                    else:
                        openings.append((a0, a1, base + .85, base + 2.85))
            if first == 0 and axis == 'x':
                openings.append((-STELA_DOOR, STELA_DOOR, 0, 3.2))
                openings.sort()
            wall_with_openings(b, axis, fixed, span, y1, t, openings, mat, "plaster", outward, base=y0)
            # A gold-edged bronze sill under every window, so the openings read from the street.
            for a0, a1, o0, o1 in openings:
                if o0 < .5:
                    continue
                if axis == 'x':
                    z0, z1 = (fixed - .14, fixed + .02) if outward < 0 else (fixed - .02, fixed + .14)
                    b.solid((a0 - .1, o0 - .14, z0), (a1 + .1, o0, z1), "sill")
                else:
                    x0, x1 = (fixed - .14, fixed + .02) if outward < 0 else (fixed - .02, fixed + .14)
                    b.solid((x0, o0 - .14, a0 - .1), (x1, o0, a1 + .1), "sill")
            # Bronze chevron spandrels between the windows of one floor and the next; piers between bays.
            for i in range(bays):
                a0 = span[0] + i * width + .55
                a1 = span[0] + (i + 1) * width - .55
                for floor in range(max(first, 1), end - 1):
                    lo_y, hi_y = floor * FLOOR + slab + 2.95, (floor + 1) * FLOOR + slab + .75
                    if axis == 'x':
                        z = fixed + outward * .02
                        b.box((a0 + .1, lo_y, min(z, fixed)), (a1 - .1, hi_y, max(z, fixed)), {'+z' if outward > 0 else '-z': "bronze"})
                    else:
                        x = fixed + outward * .02
                        b.box((min(x, fixed), lo_y, a0 + .1), (max(x, fixed), hi_y, a1 - .1), {'+x' if outward > 0 else '-x': "bronze"})
            for i in range(bays + 1):
                a = span[0] + i * width
                top_extra = 1.6 if i % 2 == 0 else .9     # piers rise past the parapet, alternate heights
                bottom = max(y0, 4.0)
                if axis == 'x':
                    lo = (a - .3, bottom, fixed - .22 if outward < 0 else fixed)
                    hi = (a + .3, y1 + top_extra, fixed if outward < 0 else fixed + .22)
                else:
                    lo = (fixed - .22 if outward < 0 else fixed, bottom, a - .3)
                    hi = (fixed if outward < 0 else fixed + .22, y1 + top_extra, a + .3)
                b.solid(lo, hi, mat)
                cap_lo, cap_hi = list(lo), list(hi)
                cap_lo[1], cap_hi[1] = hi[1] - .25, hi[1]
                b.solid(tuple(cap_lo), tuple(cap_hi), "gold")
        # Parapet round the roof of this tier (a terrace, or the roof itself on the top tier).
        py = y1
        for lo, hi in (((-hw, py, -hd), (hw, py + 1.1, -hd + .25)), ((-hw, py, hd - .25), (hw, py + 1.1, hd)),
                       ((-hw, py, -hd), (-hw + .25, py + 1.1, hd)), ((hw - .25, py, -hd), (hw, py + 1.1, hd))):
            b.solid(lo, hi, mat)
        b.solid((-hw - .15, py + 1.1, -hd - .15), (hw + .15, py + 1.25, -hd + .25), "gold")
    # ---- the base: a dark granite plinth and a gold entrance with a sunburst
    hw0, hd0 = STELA_TIERS[0][2], STELA_TIERS[0][3]
    # (broken at the doorways: walk straight in off the pavement)
    for lo, hi in (((-hw0 - .1, 0, -hd0 - .1), (-STELA_DOOR, .9, -hd0)), ((STELA_DOOR, 0, -hd0 - .1), (hw0 + .1, .9, -hd0)),
                   ((-hw0 - .1, 0, hd0), (-STELA_DOOR, .9, hd0 + .1)), ((STELA_DOOR, 0, hd0), (hw0 + .1, .9, hd0 + .1)),
                   ((-hw0 - .1, 0, -hd0), (-hw0, .9, hd0)), ((hw0, 0, -hd0), (hw0 + .1, .9, hd0))):
        b.solid(lo, hi, "granite")
    # A shallow granite step up to the lobby floor in each doorway.
    for face in (-1, 1):
        wall = face * hd0
        b.solid((-STELA_DOOR, 0, min(wall - face * .9, wall + face * .2)), (STELA_DOOR, slab * .5, max(wall - face * .9, wall + face * .2)), "granite")
    # The entrances, front and back alike (the model stays symmetric, so its origin is its centre).
    for face in (-1, 1):
        wall = face * hd0
        out = face * .35
        b.solid((-3.4, 3.2, min(wall, wall + out)), (3.4, 3.6, max(wall, wall + out)), "gold")          # lintel
        for side in (-1, 1):
            b.solid((side * 3.4 - .25, 0, min(wall, wall + out)), (side * 3.4 + .25, 3.6, max(wall, wall + out)), "gold")
        z = wall + face * .36
        for k in range(9):                                                        # sunburst rays
            a0, a1 = math.pi * (k + .15) / 9, math.pi * (k + .85) / 9
            p = [(0, 3.6, z), (0, 3.6, z), (-math.cos(a1) * 3.0, 3.6 + math.sin(a1) * 2.2, z), (-math.cos(a0) * 3.0, 3.6 + math.sin(a0) * 2.2, z)]
            if face > 0:
                p = [p[1], p[0], p[3], p[2]]
            b.raw("gold", p, (0, 0, face), [(0, 0), (0, 0), (1, 1), (0, 1)])
        b.solid((-4.2, 3.9, min(wall, wall + face * 2.6)), (4.2, 4.15, max(wall, wall + face * 2.6)), "bronze")  # marquee canopy
    # ---- floors with the stair holes; columns
    for level in range(STELA_FLOORS + 1):
        y = level * FLOOR
        _, _, hw, hd = stela_tier(level - 1 if level > 0 else 0)
        holes = []
        for core in ('L', 'R'):
            if level >= 1 and level - 1 in stela_flights(core):
                x0, x1 = stela_lane(core, level - 1)
                holes.append((x0, x1, STELA_STAIR_Z0, STELA_STAIR_Z0 + 18 * .28))
        top = "roof" if level == STELA_FLOORS else "marble" if level == STELA_FLOORS - 1 else "terrazzo"
        inset = 0 if level in {first for first, *_ in STELA_TIERS[1:]} or level == STELA_FLOORS else t
        slab_with_holes(b, -hw + inset, hw - inset, -hd + inset, hd - inset, y, slab, holes, top, "plaster")
    for floor in range(STELA_FLOORS - 1):
        for x in (-4.5, 4.5):
            for z in (-3.5, 3.5):
                b.solid((x - .35, floor * FLOOR + slab, z - .35), (x + .35, (floor + 1) * FLOOR, z + .35), "plaster")
    # ---- the stairs
    steps, tread = 18, .28
    for core in ('L', 'R'):
        for s in stela_flights(core):
            base = s * FLOOR + slab
            x0, x1 = stela_lane(core, s)
            stair_flight(b, x0, x1, STELA_STAIR_Z0, base, FLOOR, steps, s % 2, "terrazzo", "frame",
                         free_span=True, wall=False)
    # ---- the roof: stair house over the right core, a stepped crown and the spire
    rx0, rx1 = stela_lane('R', STELA_FLOORS - 1)
    zs0, zs1 = STELA_STAIR_Z0, STELA_STAIR_Z0 + steps * tread
    house = [((rx0 - .3, roof_y, zs0 - .3), (rx0, roof_y + 2.8, zs1 + .3)),       # inner wall
             ((rx1, roof_y, zs0 - .3), (rx1 + .3, roof_y + 2.8, zs1 + .3)),       # outer wall
             ((rx0 - .3, roof_y, zs0 - .3), (rx1 + .3, roof_y + 2.8, zs0))]       # end wall; the door faces +Z
    for lo, hi in house:
        b.solid(lo, hi, "stone_crown")
    b.solid((rx0 - .4, roof_y + 2.8, zs0 - .4), (rx1 + .4, roof_y + 3.1, zs1 + .4), "gold")
    crown = [((-6.5, 0.5, 7.6), 6.0), ((-4.5, 1.5, 6.6), 5.0), ((-2.8, 2.4, 5.6), 4.5)]
    y = roof_y
    for (hx, z0, z1), height in crown:
        b.box((hx, y, z0), (-hx, y + height, z1), {s: "stone_crown" for s in ALL_SIDES})
        for i in range(5):                         # gold fins up each step's face
            x = hx + (-2 * hx) * (i + .5) / 5
            b.solid((x - .12, y + .4, z0 - .25), (x + .12, y + height + .4, z0), "gold")
        b.solid((hx - .1, y + height - .3, z0 - .1), (-hx + .1, y + height, z1 + .1), "gold")
        y += height
    cz = (crown[-1][0][1] + crown[-1][0][2]) / 2
    b.ring("gold", 0, cz, .9, .08, y, y + 9.5, 8)                              # the spire
    b.ring("gold", 0, cz, 1.4, 1.4, y, y + .6, 12, top_cap=True)
    # ---- the penthouse (17th floor): a suite on a marble floor
    py = (STELA_FLOORS - 1) * FLOOR + slab
    hwc, hdc = STELA_TIERS[-1][2] - t, STELA_TIERS[-1][3] - t
    # Bedroom and bath at the back, behind a wall with two doorways; the living room in front.
    wall_with_openings(b, 'x', 1.6, (-7.4, 7.4), py + 3.1, .15, [(-5.8, -4.6, py, py + 2.3), (2.6, 3.8, py, py + 2.3)],
                       "partition", "partition", -1, base=py)
    wall_with_openings(b, 'z', .6, (1.6, hdc), py + 3.1, .15, [], "partition", "partition", 1, base=py)
    b.solid((-6.6, py, 4.2), (-2.4, py + .55, 6.9), "linen")                    # bed
    b.solid((-6.8, py, 6.9), (-2.2, py + 1.5, 7.2), "gold")                     # headboard
    b.solid((-7.2, py, 5.0), (-6.7, py + .55, 6.0), "wood")                     # night tables
    b.solid((-2.3, py, 5.0), (-1.8, py + .55, 6.0), "wood")
    b.solid((2.0, py, 6.4), (5.6, py + .6, 7.9), "white")                       # bathtub
    b.solid((5.0, py, 2.2), (6.8, py + .9, 3.0), "white")                       # basin counter
    b.solid((-6.0, py, -6.0), (-1.0, py + .02, -1.5), "rug")                    # living room: rug,
    b.solid((-6.0, py, -6.6), (-1.0, py + .8, -5.8), "velvet")                  # sofa,
    b.solid((-6.6, py, -6.6), (-5.8, py + .8, -2.0), "velvet")
    b.solid((-4.2, py, -4.4), (-2.6, py + .42, -3.2), "black")                  # coffee table,
    b.solid((1.5, py, -4.8), (4.7, py + .75, -3.4), "wood")                     # dining table
    for x in (2.0, 3.0, 4.0):
        for z in (-5.4, -2.8):
            b.solid((x - .22, py, z - .22), (x + .22, py + .45, z + .22), "velvet")
    b.solid((-1.0, py, .3), (3.8, py + .95, 1.0), "granite")                    # kitchen bar
    b.solid((4.6, py, -1.6), (6.4, py + .95, -.2), "black")                     # grand piano
    b.solid((4.6, py + .95, -1.6), (6.4, py + 1.0, .5), "black")
    return b


# ---------------------------------------------------------------- civic buildings
def plinth_skirt(b, w, d, height, material, front_doors=(), back_doors=(), side_doors=()):
    """A plinth round a one-storey building: a band skirting the outside of its walls, `height`
    high, broken at the doorways (door spans along the wall: (lo, hi)). Not a solid block under
    the whole floor: that left a step at every door too high to walk up."""
    e = .05
    def run(lo, hi, gaps):
        cuts = sorted(gaps)
        x = lo
        for g0, g1 in cuts:
            if g0 > x: yield x, g0
            x = max(x, g1)
        if hi > x: yield x, hi
    for x0, x1 in run(-w - e, w + e, front_doors): b.solid((x0, 0, -d - e), (x1, height, -d), material)
    for x0, x1 in run(-w - e, w + e, back_doors): b.solid((x0, 0, d), (x1, height, d + e), material)
    for z0, z1 in run(-d, d, side_doors):
        b.solid((-w - e, 0, z0), (-w, height, z1), material)
        b.solid((w, 0, z0), (w + e, height, z1), material)


# ---------------------------------------------------------------- the Policio: headquarters and stations
POLICE_FLOOR = 4.0       # storey height in the police buildings, slab to slab
POLICE_SLAB = .25
POLICE_RISE, POLICE_TREAD = .2, .28
POLICE_HALF = 10         # risers in each half-storey flight (2 m)


def open_window(b, axis, fixed, outward, a0, a1, y0, y1, t=.3, frame="frame"):
    """An open window, no glass (look, climb and shoot through it): a slim steel frame round the
    opening in the middle of the wall, one mullion and a transom two-thirds up."""
    m = fixed - outward * t / 2
    bar, deep = .05, .05
    def piece(p0, p1, q0, q1):
        if axis == 'x':
            b.solid((p0, q0, m - deep), (p1, q1, m + deep), frame)
        else:
            b.solid((m - deep, q0, p0), (m + deep, q1, p1), frame)
    piece(a0, a1, y0, y0 + bar)
    piece(a0, a1, y1 - bar, y1)
    piece(a0, a0 + bar, y0, y1)
    piece(a1 - bar, a1, y0, y1)
    c = (a0 + a1) / 2
    piece(c - bar / 2, c + bar / 2, y0, y1)
    tr = y0 + (y1 - y0) * .68
    piece(a0, a1, tr - bar / 2, tr + bar / 2)


def walls_with_windows(b, axis, fixed, span, top, openings, outer, inner, outward, base=0.0, t=.3):
    """wall_with_openings plus an open window frame in every opening that is not a door (a door
    starts at a floor; a window starts higher than a step)."""
    wall_with_openings(b, axis, fixed, span, top, t, openings, outer, inner, outward, base=base)
    for a0, a1, y0, y1, *door in openings:
        if not door:
            open_window(b, axis, fixed, outward, a0, a1, y0, y1, t)


def police_balustrade(b, axis, fixed, a0, a1, y, rail="rail"):
    """A guard rail round a stair well: posts every metre or so, a handrail at 1 m and a mid rail."""
    n = max(1, int(math.ceil((a1 - a0) / 1.1)))
    for i in range(n + 1):
        a = a0 + (a1 - a0) * i / n
        lo, hi = (a - .03, y, fixed - .03), (a + .03, y + 1.0, fixed + .03)
        if axis == 'z':
            lo, hi = (fixed - .03, y, a - .03), (fixed + .03, y + 1.0, a + .03)
        b.solid(lo, hi, rail)
    for h, s in ((.95, .05), (.5, .02)):
        if axis == 'x':
            b.solid((a0, y + h, fixed - s), (a1, y + h + .05, fixed + s), rail)
        else:
            b.solid((fixed - s, y + h, a0), (fixed + s, y + h + .05, a1), rail)


def police_stair(b, x0, x1, z0, level, tread="stair", rail="rail", nosing="dark"):
    """One storey of a switchback stair, as in any real stairwell: the first flight climbs +Z in the
    lane x0..mid from `level` to a half landing across both lanes, the second climbs back -Z in
    mid..x1 and steps off at z0 one storey up. 0.2 m risers, 0.28 m treads, each step solid to 0.42 m
    under its tread (a stepped soffit), a dark nosing on each tread, and along the spine between the
    flights a balustrade: a post on every step and a handrail following the pitch."""
    mid = (x0 + x1) / 2
    n = POLICE_HALF - 1                       # treads in a flight: its last riser steps onto the landing
    run = n * POLICE_TREAD
    landing = level + POLICE_HALF * POLICE_RISE
    zl = z0 + run
    for k in range(n):                        # flight one, up +Z
        top = level + (k + 1) * POLICE_RISE
        za = z0 + k * POLICE_TREAD
        b.solid((x0, max(level, top - .42), za), (mid, top, za + POLICE_TREAD), tread)
        b.solid((x0, top - .02, za), (mid, top + .005, za + .05), nosing)
    b.solid((x0, landing - POLICE_SLAB, zl), (x1, landing, zl + 1.4), tread)
    for k in range(n):                        # flight two, up -Z
        top = landing + (k + 1) * POLICE_RISE
        za = zl - (k + 1) * POLICE_TREAD
        b.solid((mid, top - .42, za), (x1, top, za + POLICE_TREAD), tread)
        b.solid((mid, top - .02, za + POLICE_TREAD - .05), (x1, top + .005, za + POLICE_TREAD), nosing)
    # The spine balustrade: one rail for each flight, either side of the spine.
    for k in range(n):
        za = z0 + k * POLICE_TREAD
        for side, top in ((-1, level + (k + 1) * POLICE_RISE), (1, landing + (n - k) * POLICE_RISE)):
            x = mid + side * .06
            b.solid((x - .025, top, za + .11), (x + .025, top + .9, za + .17), rail)
            b.solid((x - .04, top + .88, za), (x + .04, top + .96, za + POLICE_TREAD), rail)
    b.solid((mid - .08, level, z0 - .1), (mid + .08, level + 1.1, z0 + .06), rail)                       # the newel
    b.solid((mid - .1, landing, zl - .1), (mid + .1, landing + 1.0, zl), rail)                      # and at the landing
    return zl + 1.4


def police_chair(b, x, z, y, facing=+1, mat="chair"):
    """An office chair facing +Z (facing=+1) or -Z: a seat, its back, a stem."""
    b.solid((x - .23, y + .42, z - .23), (x + .23, y + .5, z + .23), mat)
    zb = z - facing * .23
    b.solid((x - .23, y + .5, min(zb, zb - facing * .06)), (x + .23, y + 1.0, max(zb, zb - facing * .06)), mat)
    b.solid((x - .03, y, z - .03), (x + .03, y + .42, z + .03), "dark")


def police_desk(b, x, z, y, facing=+1, screen=True, w=1.5, d=.75):
    """An office desk on two pedestals, its occupant on the -facing side looking +facing: a chair,
    a monitor and keyboard."""
    b.solid((x - w / 2, y + .72, z - d / 2), (x + w / 2, y + .76, z + d / 2), "desk")
    for sx in (-1, 1):
        px = x + sx * (w / 2 - .2)
        b.solid((px - .2, y, z - d / 2 + .05), (px + .2, y + .72, z + d / 2 - .05), "desk")
    if screen:
        zs = z + facing * .2
        b.solid((x - .26, y + .78, zs - .02), (x + .26, y + 1.1, zs + .02), "screen")
        b.solid((x - .04, y + .76, zs - .05), (x + .04, y + .8, zs + .05), "dark")
        b.solid((x - .22, y + .76, z - facing * .12 - .07), (x + .22, y + .78, z - facing * .12 + .07), "dark")
    police_chair(b, x, z - facing * (d / 2 + .35), y, facing)


def police_partition(b, axis, fixed, a0, a1, y, doors=(), mat="plaster", h=None, t=.12):
    """An inside wall from floor level y to the slab above, with doorways (a0, a1) 2.2 m high."""
    h = h or POLICE_FLOOR - POLICE_SLAB
    wall_with_openings(b, axis, fixed + t / 2, (a0, a1), y + h, t, [(d0, d1, y, y + 2.2) for d0, d1 in doors],
                       mat, mat, +1, base=y)


def police_flag(b, x, z, y, colour, face=+1):
    """A flag on a gold pole, as stood in an office: the cloth hangs toward +X."""
    b.solid((x - .15, y, z - .15), (x + .15, y + .06, z + .15), "gold")
    b.solid((x - .025, y, z - .025), (x + .025, y + 2.5, z + .025), "gold")
    b.solid((x + .025, y + 1.6, z - .01), (x + .95, y + 2.4, z + .01), colour)
    b.solid((x - .05, y + 2.5, z - .05), (x + .05, y + 2.6, z + .05), "gold")


POLICE_HQ_W, POLICE_HQ_D = 13.0, 10.0          # half width (x) and half depth (z)
POLICE_HQ_STAIR = (-12.7, -9.9, 2.0)           # the stairwell's lanes (x0, x1) and its flights' foot (z)
POLICE_HQ_RANGE = (-7.0, 11.1, -9.7, -.4)      # the range: firing line x, backstop face x, lanes z0..z1
POLICE_HQ_CHIEF = (0.0, -6.75, 180.0)          # where the Ĉefo stands, behind his desk (x, z, yaw)


def police_hq():
    """Ĉefejo de la Policio, Verda City's police headquarters (front -Z; 26 x 20 m; three storeys and
    a basement). Art Deco: pale limestone over a black granite plinth, a tall bay of open window
    between every pair of fluted pilasters, bronze chevron spandrels between the storeys, a gold
    band under a stepped parapet. Over the doors a frontispiece - stone piers, bronze fins and
    spandrels in front of three storeys of window - rises past the roof into a tower that sets back
    twice to a gold lantern and a flagstaff, 22 m up. Every window is open (no glass).
    The forecourt: granite steps up to a bronze canopy and the blue lamps, a paved plaza with planters,
    benches, Art Deco lamp standards and the flag, bollards along the kerb.
    One stairwell, in the back left corner, climbs basement to second floor the way real ones do: two
    flights a storey and a half landing, a balustrade up the spine, guard rails round each well.
      basement  the range (five lanes, booths, 18 m to a sloped steel backstop, baffles overhead,
                a range officer's booth, the ear defenders and the score board); the armoury
                (gun racks, an ammunition cabinet); a gym (mats, a punch bag)
      ground    the lobby (a marble floor, the bronze front desk, the Policio seal, flags, benches),
                the report room, dispatch (radio consoles, the map of the island), booking (the
                counter, the height chart, the camera) and three barred cells; a back door
      first     the squad room (desks in rows, a whiteboard, the wanted board), the locker room, the
                break room, two interview rooms with one-way mirrors
      second    the Ĉefo's office behind the great window over the doors (his desk, the flags,
                bookcases, a conference table, the island in gold), the detectives' office,
                records, the briefing room, the evidence cage"""
    b = Builder()
    b.material("stone", limestone((226, 218, 196), seed=871), 1.2, 1.2)
    b.material("granite", flat((34, 34, 38), 4, seed=876), 2, 2)
    b.material("bronze", chevrons((72, 56, 40), (190, 150, 70), seed=877), 2.0, 1.2)
    b.material("gold", flat((206, 166, 72), 3, seed=878), 1, 1)
    b.material("navy", flat((24, 38, 88), 4, seed=879), 2, 2)
    b.material("plaster", flat((206, 202, 190), 3, seed=880), 3, 3)
    b.material("concrete", flat((150, 150, 146), 6, seed=881), 3, 3)
    b.material("floor", checker((176, 172, 160), (150, 146, 136), 4, 872), 2.4, 2.4)
    b.material("marble", checker((232, 228, 218), (40, 40, 44), 4, 873), 1.6, 1.6)
    b.material("carpet", flat((40, 52, 86), 5, seed=882), 2, 2)
    b.material("rubber", flat((62, 64, 66), 8, seed=883), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("frame", flat((40, 42, 46), 3, seed=884), 1, 1)
    b.material("rail", flat((70, 56, 40), 3, seed=885), 1, 1)
    b.material("stair", flat((178, 170, 156), 5, seed=886), 1, 1)
    b.material("desk", wood(), 2, 2)
    b.material("chair", flat((30, 32, 36), 4, seed=887), 1, 1)
    b.material("dark", flat((22, 22, 24), 2, seed=888), 1, 1)
    b.material("screen", flat((40, 70, 110), 2, seed=889), 1, 1)
    b.material("steel", flat((128, 132, 138), 3, seed=890), 1, 1)
    b.material("locker", stripes((70, 88, 120), (54, 68, 96), 10, 874), 1, 1)
    b.material("white", flat((238, 238, 232), 2, seed=891), 1, 1)
    b.material("leather", flat((92, 46, 28), 5, seed=892), 1, 1)
    b.material("green", flat((0, 120, 48), 3, seed=893), 1, 1)
    b.material("red", flat((178, 40, 34), 3, seed=894), 1, 1)
    b.material("yellow", flat((230, 196, 40), 3, seed=895), 1, 1)
    b.material("paving", pavers(), 2.4, 2.4)
    b.material("hedge", flat((52, 96, 44), 10, seed=896), 1, 1)
    b.material("lamp", flat((255, 236, 180), 0, seed=897), 1, 1)
    b.material("blue", flat((70, 130, 255), 0, seed=898), 1, 1)
    b.material("books", stripes((120, 40, 36), (40, 60, 96), 6, 875), .6, .6)
    b.material("cork", flat((170, 128, 80), 8, seed=899), 1, 1)
    F, S, t = POLICE_FLOOR, POLICE_SLAB, .3
    W, D, storeys = POLICE_HQ_W, POLICE_HQ_D, 3
    roof = storeys * F
    iw, idz = W - t, D - t
    sx0, sx1, sz0 = POLICE_HQ_STAIR
    smid = (sx0 + sx1) / 2
    zl = sz0 + (POLICE_HALF - 1) * POLICE_TREAD          # the flights' top / the landing's front
    zend = zl + 1.4                                       # the landing's back
    level = [s * F + S for s in range(-1, storeys + 1)]   # floor tops: basement, ground, first, second, (roof)

    # ---- the outer walls: a bay of open window between pilasters, every storey; the basement blind
    bay = 2.6
    def bays(half):
        n = int(round(2 * half / bay))
        w = 2 * half / n
        return [(-half + i * w, -half + (i + 1) * w) for i in range(n)]
    for axis, fixed, half, outward in (('x', -D, W, -1), ('x', D, W, 1), ('z', -W, idz, -1), ('z', W, idz, 1)):
        openings = []
        for a0, a1 in bays(half):
            c = (a0 + a1) / 2
            for s in range(storeys):
                y0, y1 = s * F + 1.15, s * F + 3.55
                if axis == 'x' and outward < 0 and abs(c) < 4.2:
                    continue                                          # the frontispiece's own, below
                if axis == 'x' and outward > 0 and s == 0 and abs(c + 1.3) < .1:
                    openings.append((-2.0, -.6, S, 2.5, "door"))      # the back door (booking: the van)
                    continue
                if axis == 'z' and outward < 0 and a1 > sz0 - .3 and a0 < zend + .3:
                    if s < storeys - 1:                               # the stairwell: a light at the landing
                        openings.append((max(a0, sz0) + .2, min(a1, zend) - .2, level[s + 1] + 2.95, level[s + 1] + 3.45))
                    continue
                openings.append((a0 + .45, a1 - .45, y0, y1))
        if axis == 'x' and outward < 0:
            openings.append((-1.6, 1.6, S, 3.2, "door"))                # the main doors
            for a0, a1 in ((-3.6, -1.9), (1.9, 3.6)):
                openings.append((a0, a1, 1.15, 3.2))
            for s in range(1, storeys):                                 # three tall lights a storey
                for a0, a1 in ((-3.6, -1.9), (-1.6, 1.6), (1.9, 3.6)):
                    openings.append((a0, a1, s * F + 1.0, s * F + 3.7))
        walls_with_windows(b, axis, fixed, (-half, half), roof, openings, "stone", "plaster", outward, base=-F, t=t)
    # Below ground the walls are concrete inside: the range's own lining.
    for lo, hi in (((-iw, -F, -idz), (iw, 0, -idz + .02)), ((-iw, -F, idz - .02), (iw, 0, idz)),
                   ((-iw, -F, -idz), (-iw + .02, 0, idz)), ((iw - .02, -F, -idz), (iw, 0, idz))):
        b.solid(lo, hi, "concrete")
    plinth_skirt(b, W, D, 1.0, "granite", front_doors=[(-1.6, 1.6)], back_doors=[(-2.0, -.6)])
    # Pilasters at every bay line (fluted: a narrower strip proud of each), bronze chevron spandrels.
    for a0, a1 in bays(W)[1:]:
        if abs(a0) < 4.3:
            continue
        for z0, z1, zf0, zf1 in ((-D - .25, -D, -D - .32, -D - .25), (D, D + .25, D + .25, D + .32)):
            b.solid((a0 - .22, 1.0, z0), (a0 + .22, roof + .6, z1), "stone")
            b.solid((a0 - .06, 1.0, zf0), (a0 + .06, roof + .35, zf1), "stone")
    for a0, a1 in bays(idz)[1:]:
        for x0, x1 in ((-W - .25, -W), (W, W + .25)):
            b.solid((x0, 1.0, a0 - .22), (x1, roof + .6, a0 + .22), "stone")
    for s in range(1, storeys):
        y = s * F
        for a0, a1 in bays(W):
            if abs((a0 + a1) / 2) < 4.2:
                continue
            b.solid((a0 + .45, y - .45, -D - .05), (a1 - .45, y + 1.15, -D), "bronze")
            b.solid((a0 + .45, y - .45, D), (a1 - .45, y + 1.15, D + .05), "bronze")
        for a0, a1 in bays(idz):
            if a1 > sz0 - .3 and a0 < zend + .3:
                continue
            b.solid((-W - .05, y - .45, a0 + .45), (-W, y + 1.15, a1 - .45), "bronze")
            b.solid((W, y - .45, a0 + .45), (W + .05, y + 1.15, a1 - .45), "bronze")
    # The parapet, a gold band under it, and a stepped cresting along the front.
    for lo, hi in (((-W - .1, roof, -D - .1), (W + .1, roof + 1.0, -D + .25)), ((-W - .1, roof, D - .25), (W + .1, roof + 1.0, D + .1)),
                   ((-W - .1, roof, -D), (-W + .25, roof + 1.0, D)), ((W - .25, roof, -D), (W + .1, roof + 1.0, D))):
        b.solid(lo, hi, "stone")
    b.solid((-W - .14, roof - .3, -D - .32), (W + .14, roof, -D - .1), "gold")
    b.solid((-W - .14, roof - .3, D + .1), (W + .14, roof, D + .32), "gold")
    for x in [-W + 1.3 + 2.6 * k for k in range(10)]:
        if abs(x) > 4.4:
            b.solid((x - .5, roof + 1.0, -D - .1), (x + .5, roof + 1.4, -D + .25), "stone")
            b.solid((x - .22, roof + 1.4, -D - .1), (x + .22, roof + 1.8, -D + .25), "stone")
    # ---- the frontispiece and the tower
    fz0, fz1 = -D - 1.2, -D            # the piers stand proud of the front by 1.2 m
    for x in (-4.2, 4.2):
        b.solid((x - .5, 0, fz0), (x + .5, roof + 3.6, fz1), "stone")
        b.solid((x - .12, 1.0, fz0 - .08), (x + .12, roof + 3.4, fz0), "stone")      # its flute
    b.solid((-3.7, roof - .4, fz0), (3.7, roof + 1.2, fz1), "stone")                 # the head over the bays
    for x in (-1.75, 1.75):                                                           # fins between the lights
        b.solid((x - .12, 4.0, fz0 - .05), (x + .12, roof - .4, fz0 + .3), "bronze")
    for x in (-3.65, 3.65):
        b.solid((x - .05, 4.0, fz0), (x + .05, roof - .4, fz0 + .3), "bronze")
    for s in range(1, storeys):                                                       # spandrels on the screen
        b.solid((-3.7, s * F + .2, fz0), (3.7, s * F + .95, fz0 + .25), "bronze")
    b.solid((-3.7, 3.4, fz0), (3.7, 4.2, fz1), "stone")                               # the lintel over the doors
    b.solid((-3.2, 3.55, fz0 - .03), (3.2, 4.05, fz0), "gold")                        # (the name goes on it)
    tz0, tz1 = fz0, -D + 4.0
    b.solid((-4.7, roof - S, tz0), (4.7, roof + 3.6, tz1), "stone")                   # the tower rises
    b.solid((-4.75, roof + 3.6, tz0 - .05), (4.75, roof + 3.85, tz1 + .05), "gold")
    b.solid((-3.8, roof + 3.85, tz0 + .7), (3.8, roof + 6.9, tz1 - .7), "stone")       # first setback
    for x in (-2.2, -.75, .75, 2.2):
        b.solid((x - .25, roof + 4.3, tz0 + .62), (x + .25, roof + 6.5, tz0 + .7), "dark")
        b.solid((x - .3, roof + 4.15, tz0 + .55), (x + .3, roof + 4.3, tz0 + .7), "gold")
    b.solid((-2.6, roof + 6.9, tz0 + 1.4), (2.6, roof + 8.7, tz1 - 1.4), "stone")      # second setback
    b.solid((-2.7, roof + 8.7, tz0 + 1.3), (2.7, roof + 8.85, tz1 - 1.3), "gold")
    b.solid((-1.1, roof + 8.85, tz0 + 2.0), (1.1, roof + 10.0, tz1 - 2.0), "gold")     # the lantern
    cz = (tz0 + tz1) / 2
    b.solid((-.07, roof + 10.0, cz - .07), (.07, roof + 14.5, cz + .07), "steel")       # the flagstaff
    b.solid((.07, roof + 12.8, cz - .02), (2.4, roof + 14.3, cz + .02), "green")
    # The doors: a bronze frame, the canopy, the blue lamps.
    b.solid((-1.8, S, -D - .35), (-1.6, 3.4, -D + .02), "bronze")
    b.solid((1.6, S, -D - .35), (1.8, 3.4, -D + .02), "bronze")
    b.solid((-2.8, 3.3, -D - 3.2), (2.8, 3.5, fz0), "bronze")
    b.solid((-2.8, 3.5, -D - 3.2), (2.8, 3.62, -D - 3.05), "gold")
    for x in (-2.4, 2.4):
        b.solid((x - .05, 3.0, -D - 3.0), (x + .05, 3.3, -D - 2.9), "bronze")
        b.solid((x - .16, 2.55, -D - 3.12), (x + .16, 3.0, -D - 2.78), "blue")
    # ---- the roof slab, the floors (each cut round the stairwell), the stair well's walls
    b.box((-iw, roof - S, -idz), (iw, roof, idz), {'+y': "roof", '-y': "plaster"})
    b.box((-iw, -F, -idz), (iw, -F + S, idz), {'+y': "rubber", '-y': "concrete"})
    mats = {0: "marble", 1: "floor", 2: "carpet"}
    for s in range(storeys):
        y = s * F
        well = [(smid, sx1, sz0, zl), (sx0, sx1, zl, zend)]
        slab_with_holes(b, -iw, iw, -idz, idz, y, S, well, mats[s], "plaster")
        top = y + S
        police_balustrade(b, 'x', zend + .03, sx0, sx1, top)
        if s == storeys - 1:                              # no flight on up: rail the flight below too
            police_balustrade(b, 'z', smid - .03, sz0, zl, top)
            police_balustrade(b, 'x', zl - .03, sx0, smid, top)
    for s in range(-1, storeys - 1):
        police_stair(b, sx0, sx1, sz0, level[s + 1])
    for s in range(-1, storeys):                          # the well's wall on the rooms' side
        y = level[s + 1]
        police_partition(b, "z", sx1 + .06, 1.2, idz, y)
        b.solid((sx0, y, zend + .1), (sx1, y + .02, idz), "concrete")

    # ================= BASEMENT: the range, the armoury, the gym =================
    y = level[0]
    fire_x, back_x, rz0, rz1 = POLICE_HQ_RANGE
    police_partition(b, 'x', rz1, -iw, iw, y, doors=[(-9.6, -8.4)], mat="concrete")
    lanes = 5
    lane = (rz1 - rz0) / lanes
    for k in range(lanes + 1):                                                   # booths
        z = rz0 + k * lane
        b.solid((fire_x - 1.1, y, z - .04), (fire_x, y + 1.9, z + .04), "concrete")
    b.solid((fire_x - .05, y + .95, rz0), (fire_x + .35, y + 1.0, rz1), "desk")    # the counter
    for k in range(lanes):
        z = rz0 + (k + .5) * lane
        b.solid((fire_x + .12, y + 1.0, z - .12), (fire_x + .28, y + 1.04, z + .12), "yellow")
        b.solid((fire_x, y + F - .75, z - .02), (back_x, y + F - .7, z + .02), "steel")     # target carriers
        b.solid((fire_x + .4, y + .001, z - .02), (back_x, y + .005, z + .02), "white")       # lane lines
        for dist in (5.0, 10.0, 15.0):
            b.solid((fire_x + dist - .03, y + .001, z - .5), (fire_x + dist + .03, y + .006, z + .5), "yellow")
    for x in (fire_x + 2.5, fire_x + 7.0, fire_x + 11.5, fire_x + 16.0):              # baffles
        b.solid((x - .7, y + F - 1.2, rz0), (x + .7, y + F - 1.0, rz1), "dark")
    b.solid((fire_x - 1.1, y + 2.2, rz0), (fire_x + .6, y + F - S, rz1), "concrete")   # the booths' hood
    b.solid((back_x, y, rz0), (iw, y + 1.2, rz1), "dark")                              # the backstop
    b.solid((back_x + .5, y + 1.2, rz0), (iw, y + 2.4, rz1), "steel")
    b.solid((back_x + 1.0, y + 2.4, rz0), (iw, y + F - S, rz1), "dark")
    for x in (fire_x + 4.5, fire_x + 9.0, fire_x + 13.5):
        for z in (rz0 + 1.0, rz1 - 1.0):
            b.solid((x - .6, y + F - S - .06, z - .12), (x + .6, y + F - S, z + .12), "lamp")
    police_partition(b, 'z', fire_x - 3.6, rz0, rz0 + 3.0, y, doors=[(rz0 + 2.0, rz0 + 2.9)], mat="concrete")
    b.solid((fire_x - 3.6, y + 1.1, rz0 + .3), (fire_x - 3.48, y + 2.1, rz0 + 1.7), "frame")   # booth's window (open)
    b.solid((-iw + .1, y, rz0 + .2), (fire_x - 3.7, y + .78, rz0 + .8), "desk")             # range officer's desk
    police_chair(b, -iw + 1.4, rz0 + 1.25, y, facing=-1)
    police_partition(b, 'x', rz0 + 3.0, -iw, fire_x - 3.6, y, mat="concrete")
    b.solid((-iw + .1, y, -5.2), (-iw + .55, y + .45, -1.0), "desk")                       # the bench
    for k in range(7):                                                                      # ear defenders
        z = -5.0 + k * .55
        b.solid((-iw, y + 1.55, z - .12), (-iw + .14, y + 1.8, z + .12), "red")
    b.solid((fire_x - 3.5, y + 1.2, rz1 - .1), (fire_x - 1.4, y + 2.4, rz1 - .02), "cork")   # the scores
    for k in range(4):
        b.solid((fire_x - 3.3, y + 1.4 + k * .25, rz1 - .12), (fire_x - 1.6, y + 1.45 + k * .25, rz1 - .1), "white")
    # The armoury (right): racks along the back wall, a cage, the ammunition cabinet.
    police_partition(b, 'z', 2.0, rz1, idz, y, doors=[(.6, 1.8)], mat="concrete")
    for k in range(4):
        x = 3.0 + k * 2.4
        b.solid((x, y, idz - .5), (x + 2.0, y + .1, idz - .05), "steel")
        b.solid((x, y + 1.7, idz - .5), (x + 2.0, y + 1.8, idz - .05), "steel")
        for g in range(6):
            b.solid((x + .15 + g * .3, y + .1, idz - .4), (x + .21 + g * .3, y + 1.6, idz - .3), "dark")
    b.solid((10.0, y, 3.0), (12.5, y + 1.1, 3.9), "steel")
    b.solid((10.0, y + 1.1, 3.0), (12.5, y + 1.14, 3.9), "yellow")
    b.solid((3.0, y + .75, .6), (8.0, y + .8, 1.6), "desk")                              # the cleaning bench
    # The gym (left): mats, a punch bag, benches.
    b.solid((-8.6, y, 2.6), (-.6, y + .04, 8.8), "navy")
    b.solid((-2.0, y + 1.0, 7.8), (-1.5, y + 2.2, 8.3), "red")
    b.solid((-1.77, y + 2.2, 8.03), (-1.73, y + F - S, 8.07), "steel")
    for x in (-7.5, -5.5):
        b.solid((x - .2, y + .04, 4.0), (x + .2, y + .45, 5.4), "dark")
        b.solid((x - .5, y + 1.0, 4.9), (x + .5, y + 1.05, 4.95), "steel")
    # ================= GROUND: lobby, report room, dispatch, booking, cells =================
    y = level[1]
    police_partition(b, 'x', -1.2, -iw, iw, y, doors=[(-1.0, 1.0), (-8.6, -7.6), (7.6, 8.6)])
    police_partition(b, 'z', -5.0, -idz, -1.2, y, doors=[(-8.4, -7.3)])
    police_partition(b, 'z', 5.0, -idz, -1.2, y)
    police_partition(b, 'x', 1.2, sx1, iw, y, doors=[(-6.0, -5.0), (4.0, 5.0)])
    # The lobby: the bronze front desk (gaps either side for staff), the seal, flags, benches.
    b.solid((-3.2, y, -4.2), (3.2, y + 1.1, -3.6), "bronze")
    b.solid((-3.3, y + 1.1, -4.3), (3.3, y + 1.16, -3.5), "granite")
    for x in (-2.0, 0.0, 2.0):
        police_chair(b, x, -3.0, y, facing=-1)
        b.solid((x - .25, y + 1.16, -3.72), (x + .25, y + 1.48, -3.68), "screen")
    b.solid((-1.3, y + 1.7, -1.32), (1.3, y + 3.5, -1.26), "navy")
    b.solid((-.8, y + 2.1, -1.34), (.8, y + 3.1, -1.32), "gold")
    for x in (-4.3, 3.9):
        b.solid((x, y, -9.3), (x + .45, y + .45, -6.2), "desk")
    police_flag(b, -3.4, -1.75, y, "green")
    police_flag(b, 2.5, -1.75, y, "navy")
    # The report room: desks where the public give a statement.
    for x, z in ((-10.6, -7.2), (-7.2, -7.2), (-10.6, -4.0), (-7.2, -4.0)):
        police_desk(b, x, z, y, facing=-1)
        police_chair(b, x, z - .75, y, facing=+1)
    # Dispatch: consoles along the front wall, the map of Verda, the sergeant's table.
    b.solid((6.0, y, -idz), (iw, y + .8, -idz + .8), "dark")
    for x in (6.9, 8.8, 10.7):
        b.solid((x - .4, y + .8, -idz + .1), (x + .4, y + 1.35, -idz + .16), "screen")
        police_chair(b, x, -idz + 1.3, y, facing=-1)
    b.solid((iw - .05, y + 1.1, -7.0), (iw, y + 3.0, -2.4), "green")
    b.solid((iw - .06, y + 1.5, -5.6), (iw - .05, y + 2.5, -4.0), "white")
    b.solid((7.0, y + .72, -4.8), (10.5, y + .76, -3.4), "desk")
    for x in (7.2, 10.3):
        b.solid((x - .1, y, -4.7), (x + .1, y + .72, -3.5), "desk")
    # Booking: the counter, the fingerprint pad, the height chart, the camera.
    b.solid((-6.5, y, 3.0), (-3.0, y + 1.05, 3.6), "desk")
    b.solid((-6.4, y + 1.05, 3.1), (-6.0, y + 1.09, 3.5), "dark")
    b.solid((-9.0, y, idz - .04), (-6.4, y + 2.6, idz), "white")
    for k in range(7):
        b.solid((-9.0, y + 1.3 + k * .2, idz - .06), (-6.4, y + 1.32 + k * .2, idz - .04), "dark")
    b.solid((-5.2, y + 1.2, idz - 3.0), (-4.8, y + 1.55, idz - 2.7), "dark")
    b.solid((-5.02, y, idz - 2.88), (-4.98, y + 1.2, idz - 2.82), "steel")
    b.solid((-1.0, y, 6.0), (2.8, y + .45, 6.5), "desk")                                 # the waiting bench
    # The cells: three, barred fronts each with an open door, a bunk in each.
    police_partition(b, 'z', 3.4, 1.2, idz, y)
    for k in range(3):
        x0 = 3.52 + k * 3.06
        if k:
            police_partition(b, 'z', x0, 2.7, idz, y)
        for j in range(9):
            if j in (6, 7):
                continue                                                             # the door, open
            x = x0 + .25 + j * .32
            b.solid((x, y, 2.6), (x + .05, y + 2.4, 2.66), "steel")
        b.solid((x0, y + 2.4, 2.6), (x0 + 3.06, y + 2.52, 2.66), "steel")
        b.solid((x0 + .3, y + .4, idz - 2.0), (x0 + 1.1, y + .55, idz - .05), "steel")
        b.solid((x0 + .33, y + .55, idz - 1.95), (x0 + 1.07, y + .62, idz - .1), "white")
    # ================= FIRST: squad room, locker room, break room, interview rooms =================
    y = level[2]
    police_partition(b, 'x', 1.2, sx1, iw, y, doors=[(-6.0, -5.0), (2.0, 3.0), (9.0, 10.0)])
    for x in (-7.6, -4.2, 4.2, 7.6):
        for z in (-7.6, -4.8, -2.0):
            police_desk(b, x, z, y)
    b.solid((-2.0, y + 1.0, -idz), (2.0, y + 2.3, -idz + .04), "white")
    b.solid((-1.6, y + 1.5, -idz + .04), (-.3, y + 1.55, -idz + .05), "red")
    b.solid((-1.6, y + 1.2, -idz + .04), (1.0, y + 1.25, -idz + .05), "navy")
    b.solid((iw - .04, y + 1.1, -8.0), (iw, y + 2.4, -3.0), "cork")
    for k in range(6):
        b.solid((iw - .06, y + 1.5, -7.6 + k * .8), (iw - .04, y + 2.0, -7.2 + k * .8), "white")
    police_partition(b, 'z', -1.0, 1.2, idz, y, doors=[(5.0, 6.0)])
    for z in (3.0, 6.4):                                                              # the locker room
        for k in range(10):
            x = -9.6 + k * .6
            b.solid((x, y, z - .25), (x + .56, y + 1.9, z + .25), "locker")
    b.solid((-9.0, y, 4.5), (-3.0, y + .45, 4.9), "desk")
    b.solid((-.8, y, idz - .7), (3.8, y + .9, idz), "desk")                         # the break room
    b.solid((.1, y + .9, idz - .5), (.5, y + 1.35, idz - .15), "dark")
    b.solid((1.4, y + .9, idz - .5), (1.9, y + 1.2, idz - .2), "white")
    b.solid((4.3, y, idz - .7), (5.1, y + 1.9, idz), "white")                         # fridge
    b.solid((1.2, y + .72, 3.6), (3.2, y + .76, 5.0), "desk")
    for x, z, f in ((1.6, 3.1, 1), (2.8, 3.1, 1), (1.6, 5.5, -1), (2.8, 5.5, -1)):
        police_chair(b, x, z, y, facing=f)
    police_partition(b, 'z', 7.8, 1.2, idz, y, doors=[(7.2, 8.2)])
    police_partition(b, 'x', 5.5, 7.8, iw, y)
    for z in (3.35, 7.6):
        b.solid((9.3, y + .72, z - .45), (11.3, y + .76, z + .45), "steel")
        b.solid((9.4, y, z - .35), (11.2, y + .72, z - .3), "steel")
        police_chair(b, 10.3, z - .85, y, facing=+1)
        police_chair(b, 10.3, z + .85, y, facing=-1)
        b.solid((7.86, y + 1.0, z - .9), (7.9, y + 2.1, z + .9), "dark")             # the one-way mirror
    # ================= SECOND: the Ĉefo, detectives, records, briefing, evidence =================
    y = level[3]
    police_partition(b, 'x', -1.2, -iw, iw, y, doors=[(3.4, 4.4), (-8.6, -7.6), (7.6, 8.6)])
    police_partition(b, 'z', -5.0, -idz, -1.2, y)
    police_partition(b, 'z', 5.0, -idz, -1.2, y)
    police_partition(b, 'x', 1.2, sx1, iw, y, doors=[(-5.0, -4.0), (6.0, 7.0)])
    # The Ĉefo's office: a rug, his desk before the great window, the flags behind him.
    b.solid((-3.4, y, -8.6), (3.4, y + .015, -2.6), "red")
    b.solid((-3.2, y + .015, -8.4), (3.2, y + .02, -2.8), "navy")
    cx, cz, _ = POLICE_HQ_CHIEF
    b.solid((-1.7, y + .74, -6.1), (1.7, y + .8, -5.0), "desk")
    b.solid((-1.6, y, -6.0), (-.9, y + .74, -5.1), "desk")
    b.solid((.9, y, -6.0), (1.6, y + .74, -5.1), "desk")
    b.solid((-1.2, y + .8, -5.95), (1.2, y + .805, -5.15), "leather")
    b.solid((-.26, y + .8, -5.8), (.26, y + 1.1, -5.76), "screen")
    b.solid((.6, y + .8, -5.2), (1.1, y + .9, -5.12), "gold")                          # his name plate
    b.solid((-1.3, y + .8, -5.6), (-1.0, y + .95, -5.3), "dark")                        # the telephone
    b.solid((-.4, y, -7.3), (.4, y + .5, -6.5), "leather")                              # his chair
    b.solid((-.42, y + .5, -7.42), (.42, y + 1.5, -7.28), "leather")
    for x in (-.9, .9):
        police_chair(b, x, -4.2, y, facing=-1, mat="leather")
    police_flag(b, -2.8, -8.9, y, "green")
    police_flag(b, 1.9, -8.9, y, "navy")
    for wall, room in ((-4.88, 1), (4.88, -1)):                                         # bookcases
        x0, x1 = sorted((wall, wall + room * .42))
        b.solid((x0, y, -8.8), (x1, y + .1, -5.2), "desk")
        b.solid((x0, y + 2.4, -8.8), (x1, y + 2.5, -5.2), "desk")
        for z in (-8.8, -7.0, -5.3):
            b.solid((x0, y, z), (x1, y + 2.4, z + .1), "desk")
        for k in range(4):
            yk = y + .1 + k * .58
            b.solid((x0, yk, -8.8), (x1, yk + .04, -5.2), "desk")
            b.solid((x0, yk + .04, -8.7), (x1 - .06 if room > 0 else x1, yk + .36 + (k % 2) * .06, -5.3), "books") if room > 0 else \
                b.solid((x0 + .06, yk + .04, -8.7), (x1, yk + .36 + (k % 2) * .06, -5.3), "books")
    b.solid((4.45, y, -4.6), (4.88, y + 1.8, -2.8), "desk")                              # the trophy cabinet
    for k in range(3):
        b.solid((4.5, y + .9 + k * .3, -4.2 + k * .5), (4.6, y + 1.1 + k * .3, -4.0 + k * .5), "gold")
    b.solid((-1.8, y + .72, -3.0), (1.8, y + .76, -2.0), "desk")                       # conference table
    b.solid((-1.6, y, -2.6), (-1.4, y + .72, -2.4), "desk")
    b.solid((1.4, y, -2.6), (1.6, y + .72, -2.4), "desk")
    for x in (-1.2, 0.0, 1.2):
        police_chair(b, x, -3.35, y, facing=+1)
    b.solid((-1.4, y + 1.5, -1.32), (1.4, y + 2.7, -1.26), "gold")
    # The detectives (right): desks, the case board.
    for x, z in ((7.2, -7.4), (10.6, -7.4), (7.2, -3.8), (10.6, -3.8)):
        police_desk(b, x, z, y)
    b.solid((iw - .04, y + 1.0, -8.4), (iw, y + 2.5, -2.4), "cork")
    for k in range(5):
        b.solid((iw - .06, y + 1.3 + (k % 2) * .5, -8.0 + k * 1.1), (iw - .04, y + 1.7 + (k % 2) * .5, -7.6 + k * 1.1), "white")
    b.solid((iw - .07, y + 1.55, -7.8), (iw - .06, y + 1.58, -3.2), "red")
    # Records (left): filing shelves.
    for z in (-8.6, -6.6, -4.6, -2.8):
        b.solid((-iw + .3, y, z - .25), (-5.6, y + 2.2, z + .25), "steel")
        for k in range(4):
            b.solid((-iw + .35, y + .25 + k * .5, z - .27), (-5.65, y + .52 + k * .5, z + .27), "books")
    # The briefing room (back left): rows of chairs facing a screen.
    b.solid((-8.0, y + .9, idz - .06), (-1.0, y + 2.6, idz), "white")
    for z in (3.4, 4.8, 6.2):
        for x in (-8.0, -7.0, -6.0, -3.6, -2.6, -1.6):
            police_chair(b, x, z, y, facing=+1)
    b.solid((-9.4, y, 7.6), (-8.6, y + 1.1, 8.2), "desk")                               # the lectern
    # Evidence (back right): a mesh cage across the room, shelves of boxes.
    police_partition(b, 'z', 3.0, 1.2, idz, y)
    for k in range(25):
        x = 3.2 + k * .38
        if 6.0 < x < 7.0:
            continue
        b.solid((x, y, 3.0), (x + .04, y + 2.6, 3.04), "steel")
    b.solid((3.1, y + 2.6, 2.98), (iw, y + 2.66, 3.06), "steel")
    b.solid((3.1, y + 1.3, 2.99), (iw, y + 1.34, 3.05), "steel")
    for z in (5.0, 7.0, 9.0):
        b.solid((4.0, y, z - .3), (12.0, y + .04, z + .3), "steel")
        for k in range(3):
            b.solid((4.0, y + .55 + k * .6, z - .3), (12.0, y + .6 + k * .6, z + .3), "steel")
            for j in range(8):
                b.solid((4.1 + j * 1.0, y + .6 + k * .6, z - .25), (4.8 + j * 1.0, y + .95 + k * .6, z + .2), "cork")
        for x in (4.0, 8.0, 11.96):
            b.solid((x, y, z - .3), (x + .04, y + 2.1, z + .3), "steel")
    # ================= THE FORECOURT (to the kerb, 12 m out) =================
    kz = -D - 12.0
    b.solid((-W - 1.0, -.6, kz), (W + 1.0, .02, -D), "paving")
    b.solid((-4.6, .02, -D - 3.6), (4.6, .1, -D), "granite")                           # two broad steps
    b.solid((-4.1, .1, -D - 3.3), (4.1, .18, -D), "granite")
    b.solid((-3.6, .18, -D - 3.0), (3.6, S, -D), "granite")
    for x in (-9.6, 9.6):                                                              # planters, hedges, benches
        b.solid((x - 3.0, .02, -D - 7.0), (x + 3.0, .6, -D - 3.4), "granite")
        b.solid((x - 2.8, .6, -D - 6.8), (x + 2.8, 1.3, -D - 3.6), "hedge")
        b.solid((x - 2.4, .02, -D - 8.3), (x + 2.4, .46, -D - 7.8), "desk")
        for dx in (-2.0, 2.0):
            b.solid((x + dx - .1, .02, -D - 8.25), (x + dx + .1, .42, -D - 7.85), "dark")
    for x in (-5.6, 5.6):                                                              # lamp standards
        b.solid((x - .3, .02, -D - 5.3), (x + .3, .6, -D - 4.7), "granite")
        b.solid((x - .09, .6, -D - 5.09), (x + .09, 4.1, -D - 4.91), "bronze")
        for h in (1.6, 2.6):
            b.solid((x - .14, h, -D - 5.14), (x + .14, h + .1, -D - 4.86), "gold")
        b.solid((x - .26, 4.1, -D - 5.26), (x + .26, 4.8, -D - 4.74), "lamp")
        b.solid((x - .34, 4.8, -D - 5.34), (x + .34, 4.92, -D - 4.66), "bronze")
        b.solid((x - .12, 4.92, -D - 5.12), (x + .12, 5.1, -D - 4.88), "bronze")
    fx = -W + 1.2                                                                      # the flag, at the corner
    b.solid((fx - .45, .02, -D - 9.2), (fx + .45, .45, -D - 8.3), "granite")
    b.solid((fx - .06, .45, -D - 8.81), (fx + .06, 11.0, -D - 8.69), "steel")
    b.solid((fx + .06, 9.3, -D - 8.77), (fx + 2.3, 10.8, -D - 8.73), "green")
    b.solid((fx + .06, 10.0, -D - 8.78), (fx + 2.3, 10.1, -D - 8.72), "white")
    for x in [-W + .8 + 2.2 * k for k in range(12)]:                                   # bollards
        if abs(x) > 2.5:
            b.solid((x - .14, .02, kz + .5), (x + .14, .9, kz + .78), "granite")
            b.solid((x - .16, .9, kz + .48), (x + .16, .96, kz + .8), "bronze")
    return b


def police_garage():
    """Garaĝo de la Policio, the headquarters' motor pool (front -Z; 22 x 16 m, one tall storey):
    Art Deco to match the headquarters round the corner - pale limestone over a granite plinth, four
    tall bays between fluted piers, each with a bronze frame and a chevron spandrel over it, a band of
    open clerestory windows along the sides, a stepped parapet and over the middle a pylon with bronze
    fins and a gold crown, the Policio's name on it. Open bays (no doors): the city's patrol cars park
    nose out, one a bay, on a concrete floor with painted bay lines. Inside along the back: the
    workbench and tool wall, a tyre rack, a parts shelf, fuel drums, a hose reel, a light bar on its
    crate, and the sergeant's booth in the back corner with a door out to the yard. A concrete apron
    out front to the street."""
    b = Builder()
    b.material("stone", limestone((226, 218, 196), seed=871), 1.2, 1.2)
    b.material("granite", flat((34, 34, 38), 4, seed=876), 2, 2)
    b.material("bronze", chevrons((72, 56, 40), (190, 150, 70), seed=877), 2.0, 1.2)
    b.material("gold", flat((206, 166, 72), 3, seed=878), 1, 1)
    b.material("navy", flat((24, 38, 88), 4, seed=879), 2, 2)
    b.material("plaster", flat((196, 196, 190), 3, seed=930), 3, 3)
    b.material("concrete", flat((150, 150, 146), 6, seed=931), 3, 3)
    b.material("apron", flat((138, 138, 134), 8, seed=932), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("frame", flat((40, 42, 46), 3, seed=933), 1, 1)
    b.material("steel", flat((128, 132, 138), 3, seed=934), 1, 1)
    b.material("dark", flat((22, 22, 24), 2, seed=935), 1, 1)
    b.material("desk", wood(), 2, 2)
    b.material("yellow", flat((230, 196, 40), 3, seed=936), 1, 1)
    b.material("red", flat((178, 40, 34), 3, seed=937), 1, 1)
    b.material("blue", flat((70, 130, 255), 0, seed=938), 1, 1)
    b.material("tyre", flat((30, 30, 32), 6, seed=939), 1, 1)
    b.material("lamp", flat((255, 236, 180), 0, seed=940), 1, 1)
    W, D, H, t, S = 11.0, 8.0, 6.0, .3, .25
    iw, idz = W - t, D - t
    bays = [(-9.5, -5.5), (-4.5, -.5), (.5, 4.5), (5.5, 9.5)]
    door_h = 4.4
    # ---- walls: the four bays in front; clerestory lights along the sides and back; a back door
    front = [(a0, a1, 0, door_h, "door") for a0, a1 in bays]
    high = [(z0, z1, 4.5, 5.5) for z0, z1 in ((-6.6, -3.6), (-2.6, .4), (1.4, 4.4))]
    back = [(8.6, 9.6, 0, 2.3, "door")] + [(x0, x1, 4.5, 5.5) for x0, x1 in ((-9.6, -6.6), (-5.6, -2.6), (-1.6, 1.4), (2.4, 5.4))]
    walls_with_windows(b, 'x', -D, (-W, W), H, front, "stone", "plaster", -1, t=t)
    walls_with_windows(b, 'x', D, (-W, W), H, back, "stone", "plaster", +1, t=t)
    walls_with_windows(b, 'z', -W, (-idz, idz), H, high, "stone", "plaster", -1, t=t)
    walls_with_windows(b, 'z', W, (-idz, idz), H, high, "stone", "plaster", +1, t=t)
    plinth_skirt(b, W, D, .8, "granite", front_doors=bays, back_doors=[(8.6, 9.6)])
    b.box((-iw, H - S, -idz), (iw, H, idz), {'+y': "roof", '-y': "plaster"})
    b.solid((-iw, 0, -idz), (iw, .04, idz), "concrete")
    # The bays' bronze frames, chevron spandrels over them, fluted piers between.
    for a0, a1 in bays:
        b.solid((a0 - .12, 0, -D - .12), (a0, door_h, -D + .02), "bronze")
        b.solid((a1, 0, -D - .12), (a1 + .12, door_h, -D + .02), "bronze")
        b.solid((a0 - .12, door_h, -D - .12), (a1 + .12, door_h + .14, -D + .02), "bronze")
        b.solid((a0 + .2, door_h + .3, -D - .05), (a1 - .2, H - .5, -D), "bronze")
        b.solid((a0 + .3, .04, -D + .3), (a0 + .4, .05, D - 1.2), "yellow")          # the bay's lines
        b.solid((a1 - .4, .04, -D + .3), (a1 - .3, .05, D - 1.2), "yellow")
    for x in (-10.25, -5.0, 0.0, 5.0, 10.25):
        b.solid((x - .4, .8, -D - .3), (x + .4, H + .7, -D), "stone")
        b.solid((x - .1, .8, -D - .38), (x + .1, H + .5, -D - .3), "stone")
    # Parapet, gold band, the stepped cresting; the pylon over the middle with the name.
    for lo, hi in (((-W - .1, H, -D - .1), (W + .1, H + .9, -D + .25)), ((-W - .1, H, D - .25), (W + .1, H + .9, D + .1)),
                   ((-W - .1, H, -D), (-W + .25, H + .9, D)), ((W - .25, H, -D), (W + .1, H + .9, D))):
        b.solid(lo, hi, "stone")
    b.solid((-W - .14, H - .3, -D - .32), (W + .14, H, -D - .1), "gold")
    for x in (-7.5, 7.5):
        b.solid((x - 1.4, H + .9, -D - .1), (x + 1.4, H + 1.3, -D + .25), "stone")
        b.solid((x - .6, H + 1.3, -D - .1), (x + .6, H + 1.7, -D + .25), "stone")
    b.solid((-2.6, H - .5, -D - .5), (2.6, H + 3.4, -D + 1.0), "stone")
    b.solid((-1.9, H + 3.4, -D - .3), (1.9, H + 4.4, -D + .8), "stone")
    b.solid((-1.0, H + 4.4, -D - .1), (1.0, H + 5.0, -D + .6), "gold")
    for x in (-1.6, -.8, 0, .8, 1.6):
        b.solid((x - .08, H + .2, -D - .62), (x + .08, H + 3.2, -D - .5), "bronze")
    b.solid((-2.3, H + 2.4, -D - .56), (2.3, H + 3.1, -D - .5), "navy")               # the name board
    b.solid((-2.1, H + 2.55, -D - .58), (2.1, H + 2.95, -D - .56), "gold")
    for x in (-2.5, 2.5):                                                            # blue lamps on the pylon
        b.solid((x - .16, H - .2, -D - .7), (x + .16, H + .3, -D - .5), "blue")
    # ---- inside: along the back wall, the sergeant's booth in the corner
    b.solid((-iw + .2, 0, idz - .8), (-iw + 3.4, .9, idz - .1), "desk")              # the workbench
    b.solid((-iw + .2, 1.2, idz - .06), (-iw + 3.4, 2.4, idz), "dark")               # the tool wall
    for k in range(6):
        b.solid((-iw + .4 + k * .5, 1.4, idz - .12), (-iw + .5 + k * .5, 2.1, idz - .06), "steel")
    for k in range(3):                                                               # the tyre rack
        for j in range(4):
            b.solid((-6.4 + j * .75, .1 + k * .8, idz - .8), (-5.75 + j * .75, .75 + k * .8, idz - .55), "tyre")
        b.solid((-6.5, k * .8, idz - .9), (-3.4, k * .8 + .06, idz - .4), "steel")
    b.solid((-2.6, 0, idz - .6), (.6, 2.2, idz - .1), "steel")                       # the parts shelf
    for k in range(3):
        b.solid((-2.5, .5 + k * .6, idz - .55), (.5, .55 + k * .6, idz - .15), "dark")
    for x in (1.4, 2.1):                                                             # fuel drums
        b.solid((x - .3, 0, idz - .7), (x + .3, .9, idz - .1), "red")
    b.solid((3.0, 1.0, idz - .25), (3.5, 1.5, idz - .05), "yellow")                  # the hose reel
    b.solid((3.9, 0, idz - .7), (5.3, .5, idz - .2), "desk")                         # a light bar on its crate
    b.solid((4.0, .5, idz - .6), (5.2, .62, idz - .3), "blue")
    b.solid((4.4, .5, idz - .6), (4.8, .62, idz - .3), "red")
    # The sergeant's booth: two walls, an open window onto the bays, a desk, the key board.
    wall_with_openings(b, 'x', idz - 2.6, (6.4, iw), 3.0, .15, [(7.4, 8.4, 0, 2.2), (9.0, 10.2, 1.0, 2.1)], "plaster", "plaster", -1)
    wall_with_openings(b, 'z', 6.4, (idz - 2.6, idz), 3.0, .15, [], "plaster", "plaster", -1)
    b.box((6.4, 3.0, idz - 2.6), (iw, 3.1, idz), {s: "plaster" for s in ALL_SIDES})
    b.solid((9.0, 1.0, idz - 2.5), (10.2, 1.05, idz - 2.42), "frame")
    b.solid((8.6, 0, idz - 1.0), (10.4, .76, idz - .2), "desk")
    b.solid((iw - .05, 1.2, idz - 2.2), (iw, 2.0, idz - 1.2), "dark")                # the key board
    for k in range(4):
        b.solid((iw - .08, 1.5, idz - 2.1 + k * .25), (iw - .05, 1.62, idz - 2.0 + k * .25), "gold")
    for x in (-7.5, -2.5, 2.5, 7.5):                                                 # the lights over the bays
        b.solid((x - .8, H - S - .08, -1.0), (x + .8, H - S, -.6), "lamp")
        b.solid((x - .8, H - S - .08, 3.0), (x + .8, H - S, 3.4), "lamp")
    # ---- the apron out to the street
    b.solid((-W, -.5, -D - 4.5), (W, .03, -D + .3), "apron")
    for x in (-10.6, 10.6):
        b.solid((x - .15, .03, -D - 4.3), (x + .15, .9, -D - 4.0), "yellow")         # bollards at the corners
    return b


def police_station():
    """A town's Policio station (front -Z; 14 x 12 m, two storeys, enterable), modest beside the
    headquarters: white render over a navy plinth, a navy band between the storeys and a navy
    fascia for the sign, a canopy and the blue lamp over the doors, every window open (no glass),
    a radio mast on the roof. On the +X side an open garage, 6 m wide: a flat roof on the station's
    wall, a back wall and a pier at the corner, open to the street for the patrol car, a door through
    to the office. Inside, a switchback stair (two flights and a half landing) in the back left corner.
      ground  the lobby and the public counter, the office behind it (two desks, the radio, a
              gun locker), two barred cells at the back; a back door
      upstairs  the squad room (desks, the whiteboard), the sergeant's office, lockers and a
              kitchenette
    The bounds (x -7.1..13, z -7.2..6.05) are the old one-storey station's: the towns' map lines
    place it unchanged."""
    b = Builder()
    b.material("render", flat((232, 232, 228), 4, seed=901), 3, 3)
    b.material("navy", flat((26, 40, 92), 4, seed=902), 3, 1)
    b.material("plaster", flat((200, 200, 196), 3, seed=903), 3, 3)
    b.material("floor", checker((150, 154, 160), (128, 132, 138), 4, 904), 2.4, 2.4)
    b.material("lino", flat((120, 136, 150), 5, seed=905), 2, 2)
    b.material("concrete", flat((150, 150, 146), 6, seed=906), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("frame", flat((44, 46, 48), 3, seed=907), 1, 1)
    b.material("rail", flat((60, 64, 72), 3, seed=908), 1, 1)
    b.material("stair", flat((168, 166, 160), 5, seed=909), 1, 1)
    b.material("dark", flat((22, 22, 24), 2, seed=910), 1, 1)
    b.material("steel", flat((120, 124, 130), 3, seed=911), 1, 1)
    b.material("desk", wood(), 2, 2)
    b.material("chair", flat((30, 32, 36), 4, seed=912), 1, 1)
    b.material("screen", flat((40, 70, 110), 2, seed=913), 1, 1)
    b.material("white", flat((238, 238, 232), 2, seed=914), 1, 1)
    b.material("locker", stripes((70, 88, 120), (54, 68, 96), 10, 915), 1, 1)
    b.material("cork", flat((170, 128, 80), 8, seed=916), 1, 1)
    b.material("red", flat((178, 40, 34), 3, seed=917), 1, 1)
    b.material("yellow", flat((230, 196, 40), 3, seed=918), 1, 1)
    b.material("lamp", flat((70, 130, 255), 0, seed=919), 1, 1)
    F, S, t = POLICE_FLOOR, POLICE_SLAB, .3
    w, d, storeys = 7.0, 6.0, 2
    top = storeys * F
    iw, idz = w - t, d - t
    sx0, sx1, sz0 = -iw, -iw + 2.8, 0.0
    smid = (sx0 + sx1) / 2
    zl = sz0 + (POLICE_HALF - 1) * POLICE_TREAD
    zend = zl + 1.4
    level = [s * F + S for s in range(storeys + 1)]
    garage_roof = 3.4
    # ---- the walls
    def storey_windows(spans, s, low=1.15, high=3.2):
        return [(a0, a1, s * F + low, s * F + high) for a0, a1 in spans]
    front = [(-1.1, 1.1, S, 2.7, "door")] + storey_windows([(-5.6, -3.2), (3.2, 5.6)], 0) + \
        storey_windows([(-5.6, -3.6), (-2.4, -.4), (.4, 2.4), (3.6, 5.6)], 1)
    back = [(-3.0, -1.9, S, 2.5, "door")] + storey_windows([(-.8, .8)], 0, 1.6) + \
        storey_windows([(-5.6, -4.4), (-2.4, -.4), (.4, 2.4), (3.6, 5.6)], 1)
    left = storey_windows([(-4.6, -2.6), (4.2, 5.2)], 0) + storey_windows([(-4.6, -2.6), (4.2, 5.2)], 1) + \
        [(sz0 + .4, zend - .4, level[0] + 2.95, level[0] + 3.45)]                       # the stair's light
    right = [(-1.4, -.4, S, 2.5, "door")] + storey_windows([(-4.6, -2.6), (1.0, 3.0)], 1)
    walls_with_windows(b, 'x', -d, (-w, w), top, front, "render", "plaster", -1, t=t)
    walls_with_windows(b, 'x', d, (-w, w), top, back, "render", "plaster", +1, t=t)
    walls_with_windows(b, 'z', -w, (-idz, idz), top, left, "render", "plaster", -1, t=t)
    walls_with_windows(b, 'z', w, (-idz, idz), top, right, "render", "plaster", +1, t=t)
    plinth_skirt(b, w, d, .6, "navy", front_doors=[(-1.1, 1.1)], back_doors=[(-3.0, -1.9)], side_doors=[(-1.4, -.4)])
    for lo, hi in (((-w - .05, F - .3, -d - .05), (w + .05, F + .5, -d)), ((-w - .05, F - .3, d), (w + .05, F + .5, d + .05)),
                   ((-w - .05, F - .3, -d), (-w, F + .5, d))):
        b.solid(lo, hi, "navy")                                                        # the band between storeys
    b.solid((-w - .1, top - .9, -d - .15), (w + .1, top - .2, -d), "navy")            # the fascia (the sign)
    for lo, hi in (((-w, top, -d), (w, top + .6, -d + .2)), ((-w, top, d - .2), (w, top + .6, d)),
                   ((-w, top, -d), (-w + .2, top + .6, d)), ((w - .2, top, -d), (w, top + .6, d))):
        b.solid(lo, hi, "render")
    b.box((-iw, top - S, -idz), (iw, top, idz), {'+y': "roof", '-y': "plaster"})
    # The doors: a canopy, the blue lamp, the mast on the roof.
    b.solid((-1.6, 2.85, -d - 1.2), (1.6, 3.0, -d), "navy")
    b.solid((-.18, 3.05, -d - .5), (.18, 3.4, -d - .14), "lamp")
    b.solid((-w + 1.0, top, d - 2.0), (-w + 1.2, top + 6.0, d - 1.8), "steel")
    b.solid((-w + .7, top + 5.0, d - 2.1), (-w + 1.5, top + 5.1, d - 1.7), "steel")
    b.solid((-w + .7, top + 3.4, d - 2.1), (-w + 1.5, top + 3.5, d - 1.7), "steel")
    # ---- the floors and the stair
    b.box((-iw, 0, -idz), (iw, S, idz), {'+y': "floor", '-y': "plaster"})
    slab_with_holes(b, -iw, iw, -idz, idz, F, S, [(smid, sx1, sz0, zl), (sx0, sx1, zl, zend)], "lino", "plaster")
    police_stair(b, sx0, sx1, sz0, level[0])
    police_balustrade(b, 'x', zend + .03, sx0, sx1, level[1])
    police_balustrade(b, 'z', smid - .03, sz0, zl, level[1])
    police_balustrade(b, 'x', zl - .03, sx0, smid, level[1])
    police_balustrade(b, 'z', sx1 + .03, sz0, zend, level[1])
    # ================= GROUND =================
    y = level[0]
    police_partition(b, 'x', -2.2, -iw, -3.5, y, doors=[(-6.0, -5.0)])
    police_partition(b, 'z', sx1 + .06, sz0, idz, y)                                  # the stairwell's wall
    b.solid((-3.5, y, -2.6), (iw, y + 1.05, -2.1), "navy")                            # the public counter
    b.solid((-3.6, y + 1.05, -2.7), (iw, y + 1.1, -2.0), "desk")
    b.solid((2.5, y + 1.1, -2.5), (3.0, y + 1.45, -2.45), "screen")
    police_chair(b, 2.75, -1.6, y, facing=-1)
    b.solid((-6.4, y, -5.5), (-4.4, y + .45, -5.1), "desk")                           # the bench by the door
    b.solid((5.0, y, -5.6), (6.5, y + .45, -5.2), "desk")
    b.solid((-2.6, y + 1.2, -idz), (-1.5, y + 2.0, -idz + .04), "cork")                # notices
    police_desk(b, -1.2, -.4, y, facing=+1)                                           # the office
    police_desk(b, 1.6, -.4, y, facing=+1)
    b.solid((5.6, y, .2), (iw, y + 1.9, 1.6), "steel")                                # the gun locker
    b.solid((5.58, y + .9, .8), (5.6, y + 1.2, 1.0), "yellow")
    b.solid((-3.2, y, 1.4), (-2.0, y + .8, 1.9), "dark")                             # the radio set
    b.solid((-3.0, y + .8, 1.5), (-2.2, y + 1.2, 1.8), "screen")
    # The cells (back right): two, bars at the front each with an open door, a bunk in each.
    police_partition(b, 'z', 1.6, 2.0, idz, y)
    police_partition(b, 'z', 4.2, 2.0, idz, y)
    for x0, x1 in ((1.7, 4.15), (4.25, iw)):
        n = int((x1 - x0) / .3)
        for j in range(n):
            if j in (n - 3, n - 2):
                continue
            x = x0 + .12 + j * .3
            b.solid((x, y, 1.95), (x + .05, y + 2.4, 2.01), "steel")
        b.solid((x0, y + 2.4, 1.95), (x1, y + 2.5, 2.01), "steel")
        b.solid((x0 + .2, y + .4, idz - 2.0), (x0 + 1.0, y + .55, idz - .05), "steel")
        b.solid((x0 + .23, y + .55, idz - 1.95), (x0 + .97, y + .62, idz - .1), "white")
    # ================= UPSTAIRS =================
    y = level[1]
    police_partition(b, 'x', 1.2, sx1 + .2, iw, y, doors=[(-2.4, -1.4), (3.4, 4.4)])
    police_partition(b, 'z', 2.0, 1.2, idz, y)
    for x in (-4.4, -1.0, 2.4, 5.2):                                                  # the squad room
        for z in (-4.0, -1.4):
            if x < -3 and z > -2:
                continue                                                               # (by the stair)
            police_desk(b, x, z, y)
    b.solid((-2.0, y + 1.0, -idz), (2.0, y + 2.2, -idz + .04), "white")
    b.solid((-1.6, y + 1.4, -idz + .04), (-.2, y + 1.45, -idz + .05), "red")
    b.solid((iw - .04, y + 1.1, -4.6), (iw, y + 2.2, -1.6), "cork")
    for k in range(4):
        b.solid((iw - .06, y + 1.4, -4.3 + k * .7), (iw - .04, y + 1.9, -3.9 + k * .7), "white")
    police_desk(b, 4.4, 4.0, y, facing=-1)                                            # the sergeant
    police_chair(b, 4.4, 2.9, y, facing=+1)
    b.solid((iw - .5, y, 4.8), (iw, y + 1.4, idz), "steel")                            # his filing cabinet
    for k in range(6):                                                                 # lockers
        b.solid((-3.6 + k * .6, y, idz - .5), (-3.06 + k * .6, y + 1.9, idz), "locker")
    b.solid((-.2, y, idz - .6), (1.9, y + .9, idz), "desk")                          # the kitchenette
    b.solid((.1, y + .9, idz - .45), (.45, y + 1.3, idz - .15), "dark")
    b.solid((-1.0, y + .72, 2.6), (.6, y + .76, 3.6), "desk")
    for x, z, f in ((-.6, 2.1, 1), (.2, 2.1, 1), (-.6, 4.1, -1), (.2, 4.1, -1)):
        police_chair(b, x, z, y, facing=f)
    # ================= THE GARAGE (+X), open to the street =================
    gx0, gx1 = w, 13.0
    b.solid((gx0, 0, -d), (gx1, .05, d), "concrete")
    b.solid((gx0, garage_roof, -d - .2), (gx1, garage_roof + .3, d), "navy")         # the roof
    b.solid((gx0, garage_roof + .3, -d - .2), (gx1, garage_roof + .34, d), "roof")
    b.solid((gx1 - .4, 0, -d), (gx1, garage_roof, -d + .4), "render")                # the corner pier
    b.solid((gx0, 0, d - .25), (gx1, garage_roof, d + .05), "render")                # the back wall
    b.solid((gx1 - .25, 0, d - 4.0), (gx1, garage_roof, d - .25), "render")           # a stub of side wall
    b.solid((gx1 - .3, garage_roof - .5, -d), (gx1, garage_roof, d), "render")        # the side's lintel
    for xx in (gx0 + .3, gx1 - .3):                                                    # the bay's lines
        b.solid((xx - .05, .05, -d + .2), (xx + .05, .06, d - .6), "yellow")
    b.solid((gx0 + .2, 0, d - 1.0), (gx0 + 2.4, 1.6, d - .25), "steel")              # a workbench and shelves
    b.solid((gx1 - 1.2, 0, d - 2.8), (gx1 - .25, 2.2, d - .9), "steel")
    b.solid((gx0 + 1.0, .05, d - 2.0), (gx0 + 1.6, .9, d - 1.4), "red")              # a fuel can or two
    return b


def patrol_outpost():
    """A Ŝosea Patrolo outpost (modular, one storey, enterable): a small block in tan render over a
    brown plinth, an orange fascia band for the star sign, a glass door and front window, a counter
    and a desk inside, and a carport on the +X side for the cruiser. Front faces -Z; 8 x 6 m plus
    the 6 m carport."""
    b = Builder()
    b.material("render", flat((206, 178, 128), 4), 3, 3)
    b.material("brown", flat((104, 72, 40), 4), 3, 1)
    b.material("orange", flat((232, 118, 28), 2), 3, 1)
    b.material("plaster", flat((214, 200, 170), 3), 3, 3)
    b.material("floor", flat((128, 120, 108), 6), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((120, 124, 130), 3), 3, 3)
    b.material("wood", wood(), 2, 2)
    w, d, height, t, slab = 4.0, 3.0, 3.4, .25, .2
    front = [(-3.4, -2.2, slab, 2.4), (-1.6, 3.2, .9, 2.4)]          # the door, the long front window
    back = [(-1.0, 1.0, 1.2, 2.2)]
    sides = [(-1.0, 1.0, 1.0, 2.2)]
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front, "render", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, back, "render", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, sides, "render", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, [(-1.2, 1.2, slab, 2.3)], "render", "plaster", +1)  # door to the carport
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, height - .2, -d), (w, height, d), {'+y': "roof", '-y': "plaster", '+x': "brown", '-x': "brown", '+z': "brown", '-z': "brown"})
    plinth_skirt(b, w, d, .45, "brown", front_doors=[(-3.4, -2.2)])
    b.solid((-w - .1, height - .75, -d - .15), (w + .1, height - .2, -d), "orange")       # the fascia (sign band)
    for lo, hi in (((-w, height, -d), (w, height + .35, -d + .15)), ((-w, height, d - .15), (w, height + .35, d)),
                   ((-w, height, -d), (-w + .15, height + .35, d)), ((w - .15, height, -d), (w, height + .35, d))):
        b.solid(lo, hi, "render")
    # A canopy over the door, the counter by the window, a desk at the back, a radio mast.
    b.solid((-3.7, 2.55, -d - .9), (-1.9, 2.68, -d), "brown")
    b.solid((-1.4, slab, -d + .5), (3.0, 1.05, -d + .9), "wood")
    b.solid((-.8, slab, d - 1.1), (1.6, .8, d - .4), "wood")
    b.solid((-w + .6, height, d - .8), (-w + .75, height + 4, d - .65), "steel")
    # The carport on +X: two posts and a flat brown roof with an orange edge.
    for z in (-d + .2, d - .4):
        b.solid((w + 5.6, 0, z), (w + 5.8, 2.8, z + .2), "steel")
    b.solid((w, 2.8, -d), (w + 6, 2.95, d), "brown")
    b.solid((w, 2.95, -d - .02), (w + 6, 3.05, -d + .1), "orange")
    return b


# Ŝtata Malliberejo's cell block (local metres; the game's prison frame matches: x across, z from
# the gate to the back): the yard door is +-PRISON_YARD_DOOR in x at z 8, twelve cells from
# PRISON_CELL_X0 in steps of PRISON_CELL_W with barred fronts at z PRISON_CELL_FRONT, and the SHU's
# two cells (doors at z PRISON_SHU_FRONT) east of the last one.
# Mirrors include/outland/world/StatePrison.hpp (world::prison).
PRISON_WALL_HALF, PRISON_WALL_H, PRISON_WALL_T = 44.0, 6.5, .6
PRISON_FENCE_HALF, PRISON_FENCE_H = 47.5, 4.2
PRISON_GATE_HALF = 5.0
PRISON_TOWER_AT, PRISON_TOWER_FLOOR = 41.2, 10.2
PRISON_INNER_FENCE, PRISON_INNER_GATE_HALF = -25.0, 3.0
PRISON_BOOTH = (-5.0, -26.4)
PRISON_COURT = (-22.0, -2.0, -20.0, -6.0)
PRISON_WEIGHTS = (4.0, 18.0, -20.0, -8.0)
PRISON_BENCHES = ((6.0, -17.0), (6.0, -13.0), (11.0, -17.0), (11.0, -13.0))
PRISON_PULLUP_BARS = ((16.0, -17.5), (16.0, -12.5))
PRISON_BLEACHERS = (-22.0, -8.0, 2.0, 6.5)
PRISON_TABLES = ((6.0, 2.0), (12.0, 2.0), (18.0, 2.0), (6.0, 9.0), (12.0, 9.0), (18.0, 9.0))
PRISON_DRAIN = (-24.5, 16.0)
PRISON_CULVERT_OUT = (-24.5, 46.0)
PRISON_LAUNDRY = (-43.4, -28.0, -22.0, -2.0)
PRISON_LAUNDRY_DOOR = (-28.0, -12.0)
PRISON_LAUNDRY_HAMPER = (-31.5, -18.5)
PRISON_MESS = (30.0, 43.4, -22.0, 14.0)
PRISON_MESS_DOOR = (30.0, -4.8)
PRISON_MESS_TABLES = ((33.5, -17.0), (33.5, -10.0), (33.5, 3.0), (33.5, 10.0), (37.0, -17.0), (37.0, 10.0))
PRISON_BLOCK = (-40.0, 40.0, 20.0, 43.4)
PRISON_YARD_DOOR = 1.6
PRISON_CELL_X0, PRISON_CELL_W, PRISON_CELLS = -38.0, 4.0, 16
PRISON_CELL_FRONT, PRISON_CELL_BACK = 37.4, 43.0
PRISON_SHU_FRONT = 34.4
PRISON_DESK = (4.1, 21.8)


def chain_link(seed=931):
    """Chain-link mesh: a fine diamond lattice of galvanised wire over the light behind it."""
    c = Canvas(color=(150, 160, 150), seed=seed)
    wire = (196, 200, 204)
    for y in range(TEX):
        for x in range(TEX):
            if (x + y) % 16 in (0, 1) or (x - y) % 16 in (0, 1):
                c.px[y * TEX + x] = shade(wire, c.rng.randint(-6, 6))
    return c


def state_prison():
    """Ŝtata Malliberejo, Verda's only state prison: an 88 x 88 m compound on its own pad (front -Z).
    - The perimeter: a 6.5 m concrete wall with razor wire, inside an outer chain-link fence (a
      patrol strip between), the gate in the front of both, a gatehouse and a guard booth outside.
    - Four 11 m corner towers with glazed cabins and searchlights; floodlights round the yard.
    - The front strip, behind an inner security fence: the admin block, the intake canopy, the
      infirmary (a red cross) and the laundry truck's bay.
    - The yard: a basketball court, a weights pit (benches, a squat rack, pull-up bars), a running
      track, bleachers, picnic tables, and a storm drain in the back corner.
    - The laundry (enterable: washers, dryers, folding tables, the dirty-laundry carts) and the mess
      hall (enterable: tables, the serving counter, the kitchen behind it).
    - The cell block across the back (two storeys, the ground floor enterable): a day room, sixteen
      cells along the back wall and the SHU walled off at the east end.
    The PRISON_* constants mirror world::prison (include/outland/world/StatePrison.hpp)."""
    b = Builder()
    b.material("wall", concrete_panel(931), 4, PRISON_WALL_H)
    b.material("inner", flat((176, 172, 162), 6), 3, 3)
    b.material("slab", flat((128, 126, 120), 8), 4, 4)
    b.material("yard", flat((150, 150, 144), 9, 932), 4, 4)
    b.material("gravel", gravel_roof(), 2, 2)
    b.material("cells", window_tile((196, 188, 168), (60, 62, 66), (34, 38, 44), .3, .75, .3), 3, FLOOR)
    b.material("admin", window_tile((206, 200, 186), (70, 84, 104), (70, 96, 116)), BAY, FLOOR)
    b.material("clinic", window_tile((236, 236, 230), (90, 100, 110), (96, 140, 170)), BAY, FLOOR)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((96, 100, 106), 3), 3, 3)
    b.material("dark", flat((52, 56, 62), 3), 2, 2)
    b.material("wire", flat((176, 180, 186), 2), 1, 1)
    b.material("mesh", chain_link(), 2, 2)
    b.material("orange", flat((222, 112, 30), 2), 1, 1)
    b.material("yellow", flat((232, 196, 40), 2), 1, 1)
    b.material("blue", flat((52, 86, 130), 3), 1, 1)
    b.material("tower", flat((156, 152, 142), 5), 3, 3)
    b.material("glass", flat((60, 80, 96), 2), 1, 1)
    b.material("lamp", flat((250, 244, 200), 1), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("red", flat((196, 32, 36), 1), 1, 1)
    b.material("white", flat((236, 236, 230), 2), 1, 1)
    b.material("court", flat((58, 104, 146), 4, 933), 3, 3)
    b.material("track", flat((150, 70, 52), 6, 934), 3, 3)
    b.material("mat", flat((44, 46, 48), 5, 935), 2, 2)
    b.material("floor", flat((140, 138, 130), 6), 3, 3)
    b.material("paint", flat((206, 200, 184), 5), 3, 3)
    b.material("mattress", flat((214, 210, 196), 3), 1, 1)
    b.material("porcelain", flat((236, 236, 232), 2), 1, 1)
    b.material("shu", flat((150, 70, 52), 3), 1, 1)
    b.material("tile", checker((214, 214, 206), (186, 190, 184), 8, 936), 2, 2)
    W, H, T = PRISON_WALL_HALF, PRISON_WALL_H, PRISON_WALL_T
    I = W - T
    F, FH = PRISON_FENCE_HALF, PRISON_FENCE_H
    gate = PRISON_GATE_HALF
    y0 = .12   # the yard slab's top

    # The pad: the slab inside the wall, gravel out to the fence.
    b.box((-W, 0, -W), (W, y0, W), {'+y': "yard", '-y': "slab", '+x': "slab", '-x': "slab", '+z': "slab", '-z': "slab"})
    for lo, hi in (((-F, 0, -F), (F, .06, -W)), ((-F, 0, W), (F, .06, F)), ((-F, 0, -W), (-W, .06, W)), ((W, 0, -W), (F, .06, W))):
        b.box(lo, hi, {'+y': "gravel"})

    # The perimeter wall, the gate in the front; razor wire along the top.
    wall_with_openings(b, 'x', -W, (-W, W), H, T, [(-gate, gate, 0, 5.4)], "wall", "inner", -1)
    wall_with_openings(b, 'x', W, (-W, W), H, T, [], "wall", "inner", +1)
    wall_with_openings(b, 'z', -W, (-W + T, W - T), H, T, [], "wall", "inner", -1)
    wall_with_openings(b, 'z', W, (-W + T, W - T), H, T, [], "wall", "inner", +1)
    for lo, hi in (((-W, H, -W), (W, H + .1, -W + T)), ((-W, H, W - T), (W, H + .1, W)),
                   ((-W, H, -W), (-W + T, H + .1, W)), ((W - T, H, -W), (W, H + .1, W))):
        b.solid(lo, hi, "inner")
    coil = .3
    for lo, hi in (((-W, H + .1, -W + .1), (W, H + .1 + 2 * coil, -W + .5)), ((-W, H + .1, W - .5), (W, H + .1 + 2 * coil, W - .1)),
                   ((-W + .1, H + .1, -W), (-W + .5, H + .1 + 2 * coil, W)), ((W - .5, H + .1, -W), (W - .1, H + .1 + 2 * coil, W))):
        b.solid(lo, hi, "wire")
    # The gatehouse: piers either side, a lintel with the orange band (the sign), a guard booth.
    for x in (-gate - 2.4, gate):
        b.solid((x, 0, -W - .8), (x + 2.4, H + 2.0, -W + 1.8), "tower")
    b.solid((-gate - 2.4, 5.4, -W - .8), (gate + 2.4, H + 2.0, -W + 1.8), "tower")
    b.solid((-gate, 5.8, -W - .85), (gate, 7.3, -W - .8), "orange")
    for x in (-gate - 2.4, gate + 2.3):
        b.solid((x, H + 2.0, -W - .8), (x + .1, H + 2.6, -W + 1.8), "steel")

    # The outer fence: steel posts every 3 m, chain-link mesh, rails, a razor coil on top; the gate open.
    def fence_run(axis, fixed, a0, a1):
        n = max(1, round((a1 - a0) / 3.0))
        for k in range(n + 1):
            a = a0 + (a1 - a0) * k / n
            lo = (a - .07, 0, fixed - .07) if axis == 'x' else (fixed - .07, 0, a - .07)
            hi = (a + .07, FH + .4, fixed + .07) if axis == 'x' else (fixed + .07, FH + .4, a + .07)
            b.solid(lo, hi, "steel")
        for y in (.1, FH * .5, FH - .1):
            lo = (a0, y, fixed - .03) if axis == 'x' else (fixed - .03, y, a0)
            hi = (a1, y + .06, fixed + .03) if axis == 'x' else (fixed + .03, y + .06, a1)
            b.solid(lo, hi, "steel")
        lo = (a0, .1, fixed - .015) if axis == 'x' else (fixed - .015, .1, a0)
        hi = (a1, FH, fixed + .015) if axis == 'x' else (fixed + .015, FH, a1)
        b.solid(lo, hi, "mesh")
        lo = (a0, FH, fixed - .25) if axis == 'x' else (fixed - .25, FH, a0)
        hi = (a1, FH + .5, fixed + .25) if axis == 'x' else (fixed + .25, FH + .5, a1)
        b.solid(lo, hi, "wire")
    fence_run('x', -F, -F, -gate - 1)
    fence_run('x', -F, gate + 1, F)
    fence_run('x', F, -F, F)
    fence_run('z', -F, -F, F)
    fence_run('z', F, -F, F)
    for x in (-gate - 1, gate + 1):          # the gate's posts, its leaves rolled back along the fence
        b.solid((x - .15, 0, -F - .15), (x + .15, FH + .8, -F + .15), "dark")
    for x0 in (-gate - 7.5, gate + 1.5):
        b.solid((x0, .2, -F - .45), (x0 + 6, FH - .2, -F - .4), "mesh")
        b.solid((x0, FH - .2, -F - .45), (x0 + 6, FH - .1, -F - .4), "steel")
    # The guard booth outside the gate: a glazed box with a roof.
    bx, bz = gate + 3.0, -F - 3.4
    b.box((bx, 0, bz), (bx + 2.4, 2.6, bz + 2.4), {'+x': "glass", '-x': "glass", '-z': "glass", '+z': "tower"})
    b.solid((bx - .2, 2.6, bz - .2), (bx + 2.6, 2.8, bz + 2.6), "roof")
    b.solid((bx - .1, 0, bz - .1), (bx + 2.5, .9, bz + 2.5), "tower")

    # The corner towers: a concrete shaft with a ladder, a glazed cabin, a gallery and a searchlight.
    for sx in (-1, 1):
        for sz in (-1, 1):
            cx, cz = sx * PRISON_TOWER_AT, sz * PRISON_TOWER_AT
            fl = PRISON_TOWER_FLOOR
            b.solid((cx - 1.0, 0, cz - 1.0), (cx + 1.0, fl, cz + 1.0), "tower")
            b.solid((cx - 2.1, fl - .3, cz - 2.1), (cx + 2.1, fl, cz + 2.1), "tower")
            for lo, hi in (((cx - 2.1, fl, cz - 2.1), (cx + 2.1, fl + 1.0, cz - 2.0)), ((cx - 2.1, fl, cz + 2.0), (cx + 2.1, fl + 1.0, cz + 2.1)),
                           ((cx - 2.1, fl, cz - 2.0), (cx - 2.0, fl + 1.0, cz + 2.0)), ((cx + 2.0, fl, cz - 2.0), (cx + 2.1, fl + 1.0, cz + 2.0))):
                b.solid(lo, hi, "steel")
            b.box((cx - 1.6, fl, cz - 1.6), (cx + 1.6, fl + 1.0, cz + 1.6), {s: "tower" for s in ('+x', '-x', '+z', '-z')})
            b.box((cx - 1.6, fl + 1.0, cz - 1.6), (cx + 1.6, fl + 2.2, cz + 1.6), {s: "glass" for s in ('+x', '-x', '+z', '-z')})
            b.solid((cx - 2.0, fl + 2.2, cz - 2.0), (cx + 2.0, fl + 2.5, cz + 2.0), "roof")
            # The searchlight on the roof, turned to the yard.
            b.solid((cx - .2, fl + 2.5, cz - .2), (cx + .2, fl + 2.9, cz + .2), "dark")
            hx, hz = cx - sx * .35, cz - sz * .35
            b.solid((hx - .4, fl + 2.9, hz - .4), (hx + .4, fl + 3.5, hz + .4), "dark")
            b.solid((hx - sx * .42 - .3, fl + 3.0, hz - sz * .42 - .3), (hx - sx * .42 + .3, fl + 3.4, hz - sz * .42 + .3), "lamp")
            for y in range(1, int(fl), 1):                       # rungs up the shaft, on the yard side
                rx, rz = cx - sx * 1.05, cz
                b.solid((rx - .02, y, rz - .3), (rx + .02, y + .05, rz + .3), "steel")

    # The front strip: the admin block (left), the infirmary (right), the intake canopy by the gate.
    b.box((-I, 0, -I), (-12, 2 * FLOOR + .8, -34), {'+y': "roof", '-y': "slab", '+x': "admin", '-x': "admin", '+z': "admin", '-z': "admin"}, v_origin=0)
    b.solid((-I, 2 * FLOOR + .8, -I), (-12, 2 * FLOOR + 1.2, -I + .3), "inner")
    b.solid((-26, 0, -34), (-22, 2.8, -33.9), "blue")                     # the staff door
    b.box((14, 0, -I), (I, FLOOR + .8, -32), {'+y': "roof", '-y': "slab", '+x': "clinic", '-x': "clinic", '+z': "clinic", '-z': "clinic"}, v_origin=0)
    b.solid((27.5, 1.6, -31.95), (29.9, 2.4, -31.9), "red")
    b.solid((28.3, .8, -31.95), (29.1, 3.2, -31.9), "red")
    b.solid((6, 3.8, -42), (13, 4.0, -33), "steel")
    for x in (6.1, 12.7):
        for z in (-41.8, -33.3):
            b.solid((x, 0, z), (x + .2, 3.8, z + .2), "steel")
    for z in (-41, -38, -35):                                             # yellow bay lines under the canopy
        b.solid((6.2, y0, z), (12.8, y0 + .02, z + .12), "yellow")
    # The laundry truck's bay in front of its loading door.
    for x in (-39.6, -33.4):
        b.solid((x, y0, -33.6), (x + .12, y0 + .02, -25.4), "yellow")
    # The inner security fence across the yard's front, its gate open, the guard booth by it.
    IF = PRISON_INNER_FENCE
    def inner_run(x0, x1):
        n = max(1, round((x1 - x0) / 3.0))
        for k in range(n + 1):
            x = x0 + (x1 - x0) * k / n
            b.solid((x - .06, 0, IF - .06), (x + .06, 3.8, IF + .06), "steel")
        b.solid((x0, .1, IF - .015), (x1, 3.6, IF + .015), "mesh")
        b.solid((x0, 3.6, IF - .2), (x1, 4.0, IF + .2), "wire")
    ig = PRISON_INNER_GATE_HALF
    inner_run(-I, -42.0 + 2.4)          # (the laundry dock's gate: shut, a mesh panel)
    inner_run(-42.0 + 2.4, -ig)
    inner_run(ig, I)
    bx, bz = PRISON_BOOTH
    b.box((bx - 1.2, 0, bz - 1.2), (bx + 1.2, 2.6, bz + 1.2), {'+x': "glass", '-x': "glass", '+z': "glass", '-z': "tower"})
    b.solid((bx - 1.4, 2.6, bz - 1.4), (bx + 1.4, 2.8, bz + 1.4), "roof")
    b.solid((bx - 1.3, 0, bz - 1.3), (bx + 1.3, .9, bz + 1.3), "tower")

    # The yard: the running track round it, the court, the weights pit, bleachers, tables, the drain.
    tx0, tx1, tz0, tz1, lane = -25.6, 27.6, -23.6, 17.6, 1.6
    for lo, hi in (((tx0, y0, tz0), (tx1, y0 + .015, tz0 + lane)), ((tx0, y0, tz1 - lane), (tx1, y0 + .015, tz1)),
                   ((tx0, y0, tz0 + lane), (tx0 + lane, y0 + .015, tz1 - lane)), ((tx1 - lane, y0, tz0 + lane), (tx1, y0 + .015, tz1 - lane))):
        b.box(lo, hi, {'+y': "track"})
    for k in (1,):
        for lo, hi in (((tx0 + .78, y0 + .015, tz0 + .78), (tx1 - .78, y0 + .02, tz0 + .82)),
                       ((tx0 + .78, y0 + .015, tz1 - .82), (tx1 - .78, y0 + .02, tz1 - .78))):
            b.box(lo, hi, {'+y': "white"})
    cx0, cx1, cz0, cz1 = PRISON_COURT
    b.box((cx0, y0, cz0), (cx1, y0 + .02, cz1), {'+y': "court"})
    line_y = y0 + .025
    def line(x0, z0, x1, z1):
        b.box((x0, y0 + .02, z0), (x1, line_y, z1), {'+y': "white"})
    line(cx0, cz0, cx1, cz0 + .1); line(cx0, cz1 - .1, cx1, cz1); line(cx0, cz0, cx0 + .1, cz1); line(cx1 - .1, cz0, cx1, cz1)
    mx = (cx0 + cx1) / 2
    line(mx - .05, cz0, mx + .05, cz1)
    mz = (cz0 + cz1) / 2
    for x, s in ((cx0, 1), (cx1, -1)):
        k0, k1 = (x, x + s * 5.8) if s > 0 else (x + s * 5.8, x)
        line(k0, mz - 2.4, k1, mz - 2.3); line(k0, mz + 2.3, k1, mz + 2.4)
        kx = x + s * 5.8
        line(min(kx, kx + s * .1), mz - 2.4, max(kx, kx + s * .1), mz + 2.4)
        # The hoop: a post just outside the end line, the board, the rim.
        px = x - s * .9
        b.solid((px - .1, 0, mz - .1), (px + .1, 3.3, mz + .1), "dark")
        b.solid((px, 3.0, mz - .1), (px + s * .9, 3.1, mz + .1), "dark")
        bx0 = x - s * .05
        b.solid((min(bx0, bx0 + s * .06), 2.85, mz - .9), (max(bx0, bx0 + s * .06), 3.9, mz + .9), "white")
        rx = x + s * .4
        for lo, hi in (((rx - .25, 3.05, mz - .25), (rx + .25, 3.08, mz - .21)), ((rx - .25, 3.05, mz + .21), (rx + .25, 3.08, mz + .25)),
                       ((rx - .25, 3.05, mz - .25), (rx - .21, 3.08, mz + .25)), ((rx + .21, 3.05, mz - .25), (rx + .25, 3.08, mz + .25))):
            b.solid(lo, hi, "orange")
    wx0, wx1, wz0, wz1 = PRISON_WEIGHTS
    b.box((wx0, y0, wz0), (wx1, y0 + .04, wz1), {'+y': "mat", '+x': "mat", '-x': "mat", '+z': "mat", '-z': "mat"})
    for k, (x, z) in enumerate(PRISON_BENCHES):
        if k == 3:   # the squat rack: two uprights, the bar racked across, plates
            for dz in (-1.0, .9):
                b.solid((x + .6, y0, z + dz), (x + .72, 2.2, z + dz + .1), "dark")
            b.solid((x + .55, 1.45, z - 1.3), (x + .65, 1.5, z + 1.3), "steel")
            for dz in (-1.15, 1.05):
                b.solid((x + .35, 1.1, z + dz), (x + .85, 1.85, z + dz + .1), "dark")
            continue
        # A bench along x (you lie on it facing up, head to +x), its rack, the bar, the plates.
        b.solid((x + .3, y0, z - .15), (x + 1.7, .45, z + .15), "dark")
        b.solid((x + .3, .45, z - .17), (x + 1.7, .5, z + .17), "red")
        for dz in (-.5, .45):
            b.solid((x + 1.55, y0, z + dz), (x + 1.65, 1.1, z + dz + .05), "steel")
        b.solid((x + 1.55, 1.05, z - 1.0), (x + 1.65, 1.1, z + 1.0), "steel")
        for dz in (-.95, .85):
            b.solid((x + 1.35, .78, z + dz), (x + 1.85, 1.38, z + dz + .1), "dark")
    for x, z in PRISON_PULLUP_BARS:
        for dz in (-1.1, 1.0):
            b.solid((x - .06, y0, z + dz), (x + .06, 2.5, z + dz + .1), "dark")
        b.solid((x - .04, 2.4, z - 1.1), (x + .04, 2.46, z + 1.1), "steel")
    # A dumbbell rack along the pit's back.
    b.solid((wx0 + 1, y0, wz1 - .9), (wx0 + 5, .7, wz1 - .4), "steel")
    for k in range(6):
        x = wx0 + 1.3 + k * .6
        b.solid((x, .7, wz1 - .8), (x + .3, .85, wz1 - .5), "dark")
    # The bleachers: three steps of planks on steel, facing the court.
    bx0, bx1, bz0, bz1 = PRISON_BLEACHERS
    for k in range(3):
        z = bz0 + k * 1.5
        b.solid((bx0, y0, z), (bx1, .45 + k * .45, z + 1.5), "steel")
        b.solid((bx0, .45 + k * .45, z), (bx1, .5 + k * .45, z + 1.0), "wood")
    # Picnic tables (steel, fixed benches).
    for x, z in PRISON_TABLES:
        b.solid((x - 1.2, .74, z - .45), (x + 1.2, .8, z + .45), "steel")
        b.solid((x - .08, y0, z - .08), (x + .08, .74, z + .08), "steel")
        for dz in (-.9, .9):
            b.solid((x - 1.2, .42, z + dz - .17), (x + 1.2, .46, z + dz + .17), "steel")
            b.solid((x - .06, y0, z + dz - .06), (x + .06, .42, z + dz + .06), "steel")
    # The storm drain: an iron grate set in the slab, a frame round it.
    dx, dz = PRISON_DRAIN
    b.box((dx - .7, y0, dz - .7), (dx + .7, y0 + .02, dz + .7), {'+y': "dark"})
    for k in range(7):
        x = dx - .6 + k * .2
        b.solid((x, y0 + .02, dz - .6), (x + .06, y0 + .04, dz + .6), "steel")
    # The culvert's outlet beyond the back wall: a concrete headwall and a grille.
    ox, oz = PRISON_CULVERT_OUT
    b.solid((ox - 1.2, 0, oz - .3), (ox + 1.2, 1.2, oz + .3), "inner")
    b.solid((ox - .5, .1, oz + .3), (ox + .5, .8, oz + .34), "dark")
    # Floodlights at the yard's corners.
    for x, z in ((-26.4, -24.0), (28.4, -24.0), (-26.4, 18.6), (28.4, 18.6)):
        b.solid((x - .12, y0, z - .12), (x + .12, 12.0, z + .12), "steel")
        b.solid((x - .8, 12.0, z - .3), (x + .8, 12.5, z + .3), "dark")
        b.solid((x - .7, 11.9, z - .25), (x + .7, 12.0, z + .25), "lamp")

    # The laundry (enterable): its yard door on the east, the loading door to the front.
    lx0, lx1, lz0, lz1 = PRISON_LAUNDRY
    lh, wt = 4.2, .3
    ldz = PRISON_LAUNDRY_DOOR[1]
    wall_with_openings(b, 'z', lx1, (lz0, lz1), lh, wt, [(ldz - 1.0, ldz + 1.0, y0, 2.5), (lz0 + 3, lz0 + 6, 1.4, 2.6), (lz1 - 6, lz1 - 3, 1.4, 2.6)], "paint", "tile", +1)
    wall_with_openings(b, 'x', lz0, (lx0, lx1), lh, wt, [(-38.4, -34.6, y0, 3.4)], "paint", "tile", -1)
    wall_with_openings(b, 'x', lz1, (lx0, lx1), lh, wt, [(-38, -35, 1.4, 2.6), (-33, -30, 1.4, 2.6)], "paint", "tile", +1)
    b.solid((lx0, y0, lz0 + wt), (lx1 - wt, y0 + .04, lz1 - wt), "tile")
    b.box((lx0, lh - .2, lz0), (lx1, lh, lz1), {'+y': "roof", '-y': "paint", '+x': "paint", '-z': "paint", '+z': "paint"})
    b.solid((-38.4, 3.4, lz0 - .1), (-34.6, 3.5, lz0 + .1), "blue")          # the loading door's header
    b.solid((-38.4, 3.0, lz0 + .1), (-34.6, 3.4, lz0 + .35), "steel")         # its shutter, rolled up
    b.solid((lx1 + .02, 2.8, ldz - 1.6), (lx1 + .06, 3.4, ldz + 1.6), "blue")  # a blue band over the yard door
    for k in range(5):                                                         # washers along the back wall
        z = lz0 + 2.0 + k * 1.6
        b.solid((lx0 + .5, y0, z), (lx0 + 1.5, 1.3, z + 1.3), "white")
        b.solid((lx0 + 1.5, .5, z + .3), (lx0 + 1.52, 1.1, z + 1.0), "dark")
    for k in range(4):                                                         # dryers, stacked, along the north wall
        x = lx0 + 1.0 + k * 1.5
        b.solid((x, y0, lz1 - 1.5), (x + 1.3, 2.4, lz1 - .4), "steel")
        b.solid((x + .3, .6, lz1 - 1.52), (x + 1.0, 1.0, lz1 - 1.5), "dark")
        b.solid((x + .3, 1.6, lz1 - 1.52), (x + 1.0, 2.0, lz1 - 1.5), "dark")
    for z in (-13.0, -8.0):                                                    # folding tables
        b.solid((-36.5, .85, z), (-31.5, .92, z + 1.4), "steel")
        for x in (-36.3, -31.8):
            b.solid((x, y0, z + .6), (x + .1, .85, z + .8), "steel")
    hx, hz = PRISON_LAUNDRY_HAMPER
    for k, dx in enumerate((-1.3, 0.0, 1.3)):                                  # the dirty-laundry carts
        b.solid((hx + dx - .55, .25, hz - .7), (hx + dx + .55, 1.05, hz + .7), "blue")
        b.solid((hx + dx - .5, 1.05, hz - .65), (hx + dx + .5, 1.15, hz + .65), "white")
        for ex in (-.45, .4):
            b.solid((hx + dx + ex, y0, hz - .6), (hx + dx + ex + .05, .25, hz + .6), "dark")

    # The mess hall (enterable): the yard door on the west, windows, the counter and the kitchen.
    mx0, mx1, mz0, mz1 = PRISON_MESS
    mh = 4.6
    mdz = PRISON_MESS_DOOR[1]
    wall_with_openings(b, 'z', mx0, (mz0, mz1), mh, wt, [(mdz - 1.3, mdz + 1.3, y0, 2.7), (mz0 + 3, mz0 + 7, 1.3, 2.8), (mz0 + 10, mz0 + 14, 1.3, 2.8),
                                                         (mz1 - 14, mz1 - 10, 1.3, 2.8), (mz1 - 7, mz1 - 3, 1.3, 2.8)], "paint", "tile", -1)
    wall_with_openings(b, 'x', mz0, (mx0, mx1), mh, wt, [(33, 37, 1.3, 2.8)], "paint", "tile", -1)
    wall_with_openings(b, 'x', mz1, (mx0, mx1), mh, wt, [(33, 37, 1.3, 2.8)], "paint", "tile", +1)
    b.solid((mx0 + wt, y0, mz0 + wt), (mx1, y0 + .04, mz1 - wt), "tile")
    b.box((mx0, mh - .2, mz0), (mx1, mh, mz1), {'+y': "roof", '-y': "paint", '-x': "paint", '-z': "paint", '+z': "paint"})
    b.solid((mx0 - .06, 3.0, mdz - 2.0), (mx0 - .02, 3.6, mdz + 2.0), "orange")
    for x, z in PRISON_MESS_TABLES:
        b.solid((x - .5, .74, z - 2.2), (x + .5, .8, z + 2.2), "steel")
        b.solid((x - .08, y0, z - .08), (x + .08, .74, z + .08), "steel")
        for dx in (-.9, .9):
            b.solid((x + dx - .17, .42, z - 2.2), (x + dx + .17, .46, z + 2.2), "steel")
            b.solid((x + dx - .06, y0, z - .06), (x + dx + .06, .42, z + .06), "steel")
    cx = PRISON_MESS_COUNTER = 40.8
    b.solid((cx, y0, -12), (cx + .7, 1.0, 4), "steel")                         # the serving counter, trays on it
    b.solid((cx - .05, 1.0, -12), (cx + .75, 1.05, 4), "dark")
    b.solid((cx + .9, y0, -12), (cx + 1.0, 3.0, 4), "tile")                    # the kitchen's partition, a hatch above the counter
    for z in (-10.0, -6.0, -2.0, 2.0):
        b.solid((cx + 1.2, y0, z), (mx1 - .2, .95, z + 1.4), "steel")         # ranges
        b.solid((cx + 1.3, .95, z + .2), (cx + 1.9, 1.25, z + .8), "dark")

    # The cell block across the back: two storeys, barred windows, a flat roof. Its ground floor is
    # open inside: the day room behind the yard door, the cells along the back wall, the SHU.
    kx0, kx1, kz0, kz1 = PRISON_BLOCK
    ch, wt2, inside = 2 * FLOOR + .8, .4, FLOOR
    door0, door1 = -PRISON_YARD_DOOR, PRISON_YARD_DOOR
    wall_with_openings(b, 'x', kz0, (kx0, kx1), inside, wt2, [(door0, door1, 0, 2.6)], "cells", "paint", -1)
    wall_with_openings(b, 'z', kx0, (kz0 + wt2, kz1), inside, wt2, [], "cells", "paint", -1)
    wall_with_openings(b, 'z', kx1, (kz0 + wt2, kz1), inside, wt2, [], "cells", "paint", +1)
    b.box((kx0, inside, kz0), (kx1, ch, kz1), {'+y': "roof", '-y': "paint", '+x': "cells", '-x': "cells", '-z': "cells"}, v_origin=0)
    b.solid((kx0 + wt2, y0, kz0 + wt2), (kx1 - wt2, y0 + .04, kz1 - .4), "floor")
    b.solid((kx0, ch, kz0), (kx1, ch + .3, kz0 + .25), "inner")
    b.solid((-3.4, 2.9, kz0 - 2.0), (3.4, 3.2, kz0), "inner")                 # the yard door's porch roof
    for x in (-3.4, 3.1):
        b.solid((x, 0, kz0 - 2.0), (x + .3, 2.9, kz0 - 1.7), "inner")
    b.solid((-2.6, 3.25, kz0 - .1), (2.6, 3.7, kz0 - .02), "orange")           # the block's band over the door
    # The cells: partitions, barred fronts with an open doorway, a bunk, a toilet, a shelf.
    z0, z1 = PRISON_CELL_FRONT, PRISON_CELL_BACK
    for k in range(PRISON_CELLS + 1):
        x = PRISON_CELL_X0 + k * PRISON_CELL_W
        b.solid((x - .1, 0, z0), (x + .1, inside, z1), "paint")
    for k in range(PRISON_CELLS):
        x0 = PRISON_CELL_X0 + k * PRISON_CELL_W
        x1 = x0 + PRISON_CELL_W
        gap0, gap1 = x0 + .25, x0 + 1.35
        b.solid((x0, 2.4, z0 - .06), (x1, inside, z0 + .06), "paint")
        b.solid((x0, 2.3, z0 - .05), (x1, 2.4, z0 + .05), "steel")
        bx = gap1 + .12
        while bx < x1 - .12:
            b.solid((bx - .03, 0, z0 - .03), (bx + .03, 2.3, z0 + .03), "steel")
            bx += .3
        for px in (gap0, gap1):
            b.solid((px - .05, 0, z0 - .05), (px + .05, 2.3, z0 + .05), "steel")
        b.solid((x1 - 1.05, .14, z1 - 3.9), (x1 - .15, .5, z1 - .15), "steel")
        b.solid((x1 - 1.0, .5, z1 - 3.85), (x1 - .2, .64, z1 - .2), "mattress")
        b.solid((x0 + .25, .14, z1 - .75), (x0 + .75, .55, z1 - .15), "porcelain")
        b.solid((x0 + .2, 1.5, z1 - .35), (x0 + 1.2, 1.56, z1 - .1), "wood")
        b.solid((x0 + .4, 2.45, z0 - .08), (x0 + .9, 2.7, z0 - .06), "white")  # its number plate
    # The SHU, walled off at the east end: a red band, two cells behind steel doors.
    sx0 = PRISON_CELL_X0 + PRISON_CELLS * PRISON_CELL_W
    sx1 = kx1 - wt2
    b.solid((sx0 - .1, 0, kz0 + wt2), (sx0 + .1, inside, z1), "paint")
    b.solid((sx0 + .1, 2.2, kz0 + wt2), (sx1, 2.5, kz0 + wt2 + .1), "shu")
    shu_mid = (sx0 + sx1) / 2
    b.solid((shu_mid - .1, 0, PRISON_SHU_FRONT), (shu_mid + .1, inside, z1), "paint")
    for a0, a1 in ((sx0 + .1, shu_mid - .1), (shu_mid + .1, sx1)):
        dmid = (a0 + a1) / 2
        b.solid((a0, 0, PRISON_SHU_FRONT - .1), (dmid - .55, inside, PRISON_SHU_FRONT + .1), "paint")
        b.solid((dmid + .55, 0, PRISON_SHU_FRONT - .1), (a1, inside, PRISON_SHU_FRONT + .1), "paint")
        b.solid((dmid - .55, 2.2, PRISON_SHU_FRONT - .1), (dmid + .55, inside, PRISON_SHU_FRONT + .1), "paint")
        b.solid((dmid - .55, 0, PRISON_SHU_FRONT - .08), (dmid + .55, 2.2, PRISON_SHU_FRONT + .08), "steel")
        b.solid((dmid - .25, 1.5, PRISON_SHU_FRONT - .12), (dmid + .25, 1.62, PRISON_SHU_FRONT - .08), "shu")
        b.solid((a1 - 1.0, .14, z1 - 3.6), (a1 - .15, .45, z1 - .15), "inner")
        b.solid((a1 - .95, .45, z1 - 3.55), (a1 - .2, .55, z1 - .2), "mattress")
        b.solid((a0 + .2, .14, z1 - .7), (a0 + .7, .5, z1 - .15), "steel")
    # The day room: steel tables with fixed stools, a TV on the wall, phones, the guard's desk.
    for tx in (-30.0, -22.0, -14.0, -6.0, 10.0, 18.0):
        for tz in (25.0, 30.5):
            b.solid((tx - 1.2, .7, tz - .7), (tx + 1.2, .78, tz + .7), "steel")
            b.solid((tx - .1, .14, tz - .1), (tx + .1, .7, tz + .1), "steel")
            for sz in (tz - 1.4, tz + 1.4):
                b.solid((tx - .3, .14, sz - .2), (tx + .3, .45, sz + .2), "steel")
    b.solid((-36.0, 2.0, kz0 + wt2), (-33.0, 3.6, kz0 + wt2 + .15), "dark")    # the TV
    for k in range(3):                                                         # phones on the west wall
        z = 24.0 + k * 1.4
        b.solid((kx0 + wt2, 1.2, z), (kx0 + wt2 + .2, 1.8, z + .5), "steel")
    dx, dz = PRISON_DESK
    b.solid((dx - 1.1, .14, dz - .4), (dx + 1.1, .9, dz + .4), "wood")
    # The stairs up to the (shut) upper tier, along the west end.
    for k in range(12):
        b.solid((kx0 + wt2, .14, 33.0 - k * .3), (kx0 + wt2 + 1.4, .14 + (k + 1) * .3, 33.3 - k * .3), "steel")
    return b


def highway_gantry():
    """An overhead sign gantry spanning the highway (25 m between the posts, over the 18.8 m paved
    width and the verges): two galvanised lattice posts on concrete footings, a box truss across at
    6.4 m, and a maintenance walkway with a rail. The game hangs the green direction boards on it
    (runtime signs) at y 7.7 on both faces. Across is X; traffic passes along Z."""
    b = Builder()
    b.material("steel", flat((150, 156, 160), 3), 2, 2)
    b.material("dark", flat((90, 96, 100), 3), 2, 2)
    b.material("concrete", flat((176, 172, 164), 5), 2, 2)
    half = 12.5
    for x in (-half, half):
        b.solid((x - .9, 0, -.9), (x + .9, .6, .9), "concrete")
        for dx in (-.35, .35):
            for dz in (-.35, .35):
                b.solid((x + dx - .08, .6, dz - .08), (x + dx + .08, 7.6, dz + .08), "steel")
        for y in (1.8, 3.4, 5.0):
            b.solid((x - .43, y, -.43), (x + .43, y + .08, .43), "dark")
    for y in (6.4, 7.5):
        for z in (-.5, .5):
            b.solid((-half - .43, y, z - .07), (half + .43, y + .14, z + .07), "steel")
    for k in range(26):
        x = -half + k * (2 * half / 25)
        b.solid((x - .05, 6.4, -.5), (x + .05, 7.64, .5), "dark")
    b.solid((-half, 6.3, -1.2), (half, 6.38, -.5), "dark")          # walkway
    b.solid((-half, 6.38, -1.2), (half, 7.3, -1.14), "steel")       # rail
    return b


def smugglers_jetty():
    """A timber jetty on the open shore - where contraband comes ashore. A 6 m wide deck on piles
    44 m out from the beach (its land end at -Z), the piles standing from y = 0 (the sea bed) so
    the deck is 10 m up and stands 2.2 m over the water when placed. A small coaster lies along
    the +X side (dark hull, white wheelhouse, a mast and boom), a tender with crates on the -X
    side, lamp posts, mooring bollards, and stacked crates and barrels at the land end."""
    b = Builder()
    b.material("deck", wood(), 2, 2)
    b.material("pile", flat((84, 66, 48), 6), 1, 3)
    b.material("hull", flat((40, 52, 64), 4), 3, 3)
    b.material("hull_red", flat((150, 40, 32), 3), 3, 1)
    b.material("white", flat((228, 228, 222), 2), 3, 3)
    b.material("glass", flat((50, 70, 88), 2), 1, 1)
    b.material("crate", flat((156, 118, 70), 8), 1, 1)
    b.material("tarp", flat((52, 92, 60), 4), 1, 1)
    b.material("steel", flat((96, 100, 106), 3), 1, 1)
    b.material("barrel", flat((40, 70, 120), 4), 1, 1)
    top, z0, z1, w = 10.0, -22.0, 22.0, 3.0
    water = top - 2.2
    b.box((-w, top - .25, z0), (w, top, z1), {s: "deck" for s in ('+y', '-y', '+x', '-x', '+z', '-z')})
    for z in range(int(z0) + 1, int(z1), 4):
        for x in (-w + .3, w - .6):
            b.solid((x, 0, z), (x + .3, top - .25, z + .3), "pile")
    for z in (z0 + 4, 0.0, z1 - 4):
        for x in (-w - .1, w - .2):
            b.solid((x, top, z), (x + .3, top + .5, z + .3), "steel")       # bollards
    for z in (z0 + 2, z1 - 2):
        b.solid((-w + .2, top, z), (-w + .35, top + 4, z + .15), "steel")   # lamp posts
        b.solid((-w + .2, top + 3.8, z - .2), (-w + .8, top + 4, z + .35), "white")
    # The coaster along the +X side.
    hx0, hx1, hz0, hz1 = w + .4, w + 5.4, -14.0, 16.0
    b.solid((hx0, water - 1.2, hz0), (hx1, water - .2, hz1), "hull_red")
    b.solid((hx0, water - .2, hz0), (hx1, water + 1.8, hz1), "hull")
    b.solid((hx0 + .6, water + 1.8, hz1 - 1.5), (hx1 - .6, water + 2.6, hz1 + 2.2), "hull")   # the bow
    b.solid((hx0 + .8, water + 1.8, hz0 + 1.0), (hx1 - .8, water + 4.4, hz0 + 6.0), "white")  # wheelhouse
    b.solid((hx0 + .9, water + 3.2, hz0 + .95), (hx1 - .9, water + 4.0, hz0 + 6.05), "glass")
    b.solid((hx0 + 2.3, water + 1.8, hz0 + 9.5), (hx0 + 2.6, water + 9.0, hz0 + 9.8), "steel")  # mast
    b.solid((hx0 + 2.4, water + 6.0, hz0 + 9.6), (hx0 + 2.5, water + 6.1, hz1 - 2.0), "steel")  # boom
    for k in range(3):
        z = hz0 + 9.0 + k * 4.0
        b.solid((hx0 + .8, water + 1.8, z), (hx1 - .8, water + 3.0, z + 3.0), "tarp")      # cargo under tarps
    # The tender on the -X side, with crates.
    b.solid((-w - 5.4, water - .5, -6.0), (-w - 2.2, water + .6, 6.0), "white")
    for z in (-4.0, -1.5, 1.0):
        b.solid((-w - 4.8, water + .6, z), (-w - 2.8, water + 1.6, z + 2.0), "crate")
    # Crates and barrels stacked at the land end.
    for i, (x, z, h) in enumerate(((-2.4, z0 + 1.0, 1.0), (-1.2, z0 + 1.0, 2.0), (1.2, z0 + 1.2, 1.0), (-2.4, z0 + 2.4, 1.0))):
        b.solid((x, top, z), (x + 1.1, top + h, z + 1.1), "crate")
    for x, z in ((2.0, z0 + 3.0), (2.0, z0 + 4.2), (1.0, z0 + 3.6)):
        b.solid((x, top, z), (x + .6, top + .9, z + .6), "barrel")
    return b



def fishing_boat(b, x0, z0, water, length=13.0, beam=4.2, hull="hull_blue"):
    """A small trawler moored along z, its port side at x0 (lying +X of it), stern at z0: a hull
    with a red boot-top, a wheelhouse forward, a gantry and net drum aft, outrigger poles raised
    and fish boxes on deck."""
    x1, z1 = x0 + beam, z0 + length
    deck = water + 1.3
    b.solid((x0, water - .9, z0), (x1, water - .1, z1), "hull_red")
    b.solid((x0, water - .1, z0), (x1, deck, z1), hull)
    b.solid((x0 + .5, deck, z1 - 1.0), (x1 - .5, deck + .7, z1 + 1.2), hull)                 # the bow
    b.solid((x0 + .6, deck, z1 - 5.0), (x1 - .6, deck + 2.4, z1 - 2.0), "white")             # wheelhouse
    b.solid((x0 + .7, deck + 1.5, z1 - 5.05), (x1 - .7, deck + 2.1, z1 - 1.95), "glass")
    b.solid((x0 + .5, deck + 2.4, z1 - 5.2), (x1 - .5, deck + 2.55, z1 - 1.8), "hull_red")    # wheelhouse roof
    mid = (x0 + x1) * .5
    b.solid((mid - .1, deck + 2.5, z1 - 3.6), (mid + .1, deck + 6.5, z1 - 3.4), "steel")     # mast
    for x in (x0 + .3, x1 - .5):                                                              # the gantry aft
        b.solid((x, deck, z0 + .6), (x + .2, deck + 3.4, z0 + .8), "steel")
    b.solid((x0 + .3, deck + 3.2, z0 + .6), (x1 - .3, deck + 3.4, z0 + .8), "steel")
    b.solid((x0 + 1.0, deck, z0 + 2.0), (x1 - 1.0, deck + 1.0, z0 + 3.4), "net")              # net drum
    for side in (-1, 1):                                                                       # outriggers, raised
        x = x0 - .1 if side < 0 else x1 - .1
        b.solid((x, deck + 2.4, z1 - 6.0), (x + .2, deck + 7.5, z1 - 5.8), "steel")
    for k in range(3):                                                                         # fish boxes
        b.solid((x0 + .7 + k * .9, deck, z0 + 4.2), (x0 + 1.5 + k * .9, deck + .4, z0 + 5.0), "fishbox")


def fishers_jetty():
    """Porto Luma's fishers' jetty (Fiŝista Kajo): the timber jetty of smugglers_jetty, its deck
    level with the quay (4 m over the water) so a cart or a car rolls straight on from the quay,
    44 m out from the quay face (its land end at -Z; the piles from y = 0, the deck 10 m up). Two
    trawlers lie along the +X side and a third at the end, a rowing boat on the -X side, fish
    boxes, nets and lobster pots on the deck, a fish stall at the land end - where the locals buy.
    (The smugglers land here too, after dark.)"""
    b = Builder()
    b.material("deck", wood(), 2, 2)
    b.material("pile", flat((84, 66, 48), 6), 1, 3)
    b.material("hull_blue", flat((44, 84, 132), 4), 3, 3)
    b.material("hull_green", flat((48, 104, 72), 4), 3, 3)
    b.material("hull_red", flat((150, 40, 32), 3), 3, 1)
    b.material("white", flat((228, 228, 222), 2), 3, 3)
    b.material("glass", flat((50, 70, 88), 2), 1, 1)
    b.material("steel", flat((96, 100, 106), 3), 1, 1)
    b.material("net", flat((70, 96, 88), 10), 1, 1)
    b.material("fishbox", flat((214, 110, 40), 4), 1, 1)
    b.material("crate", flat((156, 118, 70), 8), 1, 1)
    b.material("awning", stripes((40, 92, 150), (230, 230, 226), 6, 77), 1, 1)
    top, z0, z1, w = 10.0, -22.0, 22.0, 3.0
    water = top - 4.0
    b.box((-w, top - .25, z0), (w, top, z1), {s: "deck" for s in ('+y', '-y', '+x', '-x', '+z', '-z')})
    for z in range(int(z0) + 1, int(z1), 4):
        for x in (-w + .3, w - .6):
            b.solid((x, 0, z), (x + .3, top - .25, z + .3), "pile")
    for z in (z0 + 6, 0.0, z1 - 4):
        for x in (-w - .1, w - .2):
            b.solid((x, top, z), (x + .3, top + .5, z + .3), "steel")       # bollards
    for z in (z0 + 2, z1 - 2):
        b.solid((-w + .2, top, z), (-w + .35, top + 4, z + .15), "steel")   # lamp posts
        b.solid((-w + .2, top + 3.8, z - .2), (-w + .8, top + 4, z + .35), "white")
    # Trawlers along +X, and one across the end.
    fishing_boat(b, w + .4, -16.0, water, 13.0, 4.2, "hull_blue")
    fishing_boat(b, w + .4, 0.0, water, 12.0, 4.0, "hull_green")
    fishing_boat(b, -2.4, z1 + .4, water, 11.0, 4.0, "hull_blue")
    # A rowing boat on the -X side.
    b.solid((-w - 3.0, water - .3, -4.0), (-w - 1.2, water + .5, 1.0), "white")
    # On the deck: fish boxes, nets, lobster pots.
    for i, (x, z) in enumerate(((1.2, -8.0), (1.2, -7.0), (2.0, -7.5), (1.6, 6.0), (1.6, 7.0))):
        b.solid((x, top, z), (x + .8, top + .35 + .35 * (i % 2), z + .8), "fishbox")
    b.solid((-2.6, top, 2.0), (-1.0, top + .5, 5.0), "net")
    for z in (10.0, 11.0, 12.0):
        b.solid((-2.6, top, z), (-1.9, top + .6, z + .7), "net")             # lobster pots
    # The fish stall at the land end: a counter under a striped awning.
    b.solid((-2.6, top, z0 + 1.0), (2.6, top + 1.0, z0 + 2.0), "crate")
    for x in (-2.6, 2.4):
        b.solid((x, top, z0 + .4), (x + .2, top + 2.6, z0 + .6), "steel")
        b.solid((x, top, z0 + 2.6), (x + .2, top + 2.3, z0 + 2.8), "steel")
    b.solid((-2.8, top + 2.3, z0 + .2), (2.8, top + 2.6, z0 + 3.0), "awning")
    for x in (-2.0, -.6, .8):
        b.solid((x, top + 1.0, z0 + 1.1), (x + 1.0, top + 1.25, z0 + 1.9), "fishbox")
    return b

def sloped_slab(b, x0, x1, z0, z1, y0, y1, thick, top, side):
    """A thin plank from (z0, y0) to (z1, y1) across x0..x1, `thick` deep: a gangway's deck, a rail."""
    s = (y1 - y0) / (z1 - z0)
    n = (0.0, 1.0 / math.hypot(1, s), -s / math.hypot(1, s))
    tu, tv = b.materials[top][1], b.materials[top][2]
    b.raw(top, [(x0, y0, z0), (x0, y1, z1), (x1, y1, z1), (x1, y0, z0)], n,
          [(x0 / tu, z0 / tv), (x0 / tu, z1 / tv), (x1 / tu, z1 / tv), (x1 / tu, z0 / tv)])
    b.raw(side, [(x1, y0 - thick, z0), (x1, y1 - thick, z1), (x0, y1 - thick, z1), (x0, y0 - thick, z0)], (0, -n[1], -n[2]),
          [(0, 0), (0, 1), (1, 1), (1, 0)])
    b.raw(side, [(x0, y0 - thick, z0), (x0, y1 - thick, z1), (x0, y1, z1), (x0, y0, z0)], (-1, 0, 0), [(0, 0), (1, 0), (1, 1), (0, 1)])
    b.raw(side, [(x1, y1 - thick, z1), (x1, y0 - thick, z0), (x1, y0, z0), (x1, y1, z1)], (1, 0, 0), [(0, 0), (1, 0), (1, 1), (0, 1)])


def marina(drop, gangway, per_side, finger, pitch, seed, boatyard=False):
    """A marina (docs/storage.md; world::marina): a floating pontoon with numbered slips. The origin
    is at sea level on the quay's face (or a pier's edge), +Z out to sea. A gangway runs down from
    the quay's height (`drop` over the pontoon's deck) to the head, a platform with the
    harbourmaster's kiosk on its +X side (its counter window to -X: the storage desk; at Suda
    Haveno the boatyard too, a boat on a stand beside it) and a fuel pump. Then the spine, with a
    finger `finger` long either side every `pitch` metres: the slips between them, `per_side` a
    side, bow to the spine. Floats under a timber deck 0.5 m over the water, guide piles at the
    fingers' ends, cleats, lamps along the spine, a life ring. Keep in step with world/Marina.hpp."""
    b = Builder()
    b.material("deck", wood(), 1.5, 1.5)
    b.material("float", flat((58, 66, 74), 4, seed), 2, 2)
    b.material("steel", flat((120, 124, 130), 3, seed + 1), 1, 1)
    b.material("white", flat((236, 236, 230), 2, seed + 2), 2, 2)
    b.material("blue", flat((36, 92, 150), 3, seed + 3), 1, 1)
    b.material("roof", flat((180, 60, 48), 4, seed + 4), 1, 1)
    b.material("glass", flat((70, 110, 140), 2), 1, 1)
    b.material("lamp", flat((250, 240, 200), 1), 1, 1)
    b.material("red", flat((200, 40, 36), 3, seed + 5), 1, 1)
    b.material("orange", flat((236, 120, 30), 2, seed + 6), 1, 1)
    b.material("dark", flat((40, 40, 44), 2), 1, 1)
    top, under = .5, -.6
    G = gangway
    S = G + 6.0
    E = S + per_side * pitch + 1.0

    def pontoon(x0, x1, z0, z1):
        b.solid((x0, under, z0), (x1, top - .12, z1), "float")
        b.solid((x0 - .05, top - .12, z0 - .05), (x1 + .05, top, z1 + .05), "deck")

    # ---- the gangway: a lip on the quay, then a plank down to the head, rails both sides
    high = top + drop
    b.solid((-1.0, high - .12, -1.4), (1.0, high, 0.0), "steel")
    sloped_slab(b, -1.0, 1.0, 0.0, G, high, top, .2, "deck", "steel")
    for x in (-1.0, .94):
        sloped_slab(b, x, x + .06, 0.0, G, high + 1.0, top + 1.0, .06, "white", "white")
        sloped_slab(b, x, x + .06, 0.0, G, high + .5, top + .5, .05, "white", "white")
        z = 0.0
        while z <= G + 1e-3:
            y = high + (top - high) * z / G
            b.solid((x, y - .1, z - .04), (x + .06, y + 1.0, z + .04), "white")
            z += 1.5
    # ---- the head, the kiosk and the pump
    pontoon(-1.0, 7.0, G, S)
    kx0, kx1, kz0, kz1 = 3.5, 6.5, G + 1.5, G + 4.5
    # Hollow, so the harbourmaster (world::marina::Marina::keeper) stands inside at an open hatch:
    # a blue dado under white walls, the hatch over the counter on the -X face.
    t = .12
    b.solid((kx0, top, kz0), (kx0 + t, top + 1.0, kz1), "blue")                             # under the counter
    b.solid((kx0, top + 2.2, kz0), (kx0 + t, top + 2.6, kz1), "white")                      # over the hatch
    for z0, z1 in ((kz0, kz0 + .3), (kz1 - .3, kz1)):
        b.solid((kx0, top + 1.0, z0), (kx0 + t, top + 2.2, z1), "white")                    # the hatch's posts
    for z0, z1 in ((kz0, kz0 + t), (kz1 - t, kz1)):                                         # the side walls
        b.solid((kx0, top, z0), (kx1, top + 1.0, z1), "blue")
        b.solid((kx0, top + 1.0, z0), (kx1, top + 2.6, z1), "white")
    b.solid((kx1 - t, top, kz0), (kx1, top + 1.0, kz1), "blue")                             # the back wall
    b.solid((kx1 - t, top + 1.0, kz0), (kx1, top + 2.6, kz1), "white")
    b.solid((kx1 - t - .02, top + 1.3, kz0 + .5), (kx1 - t, top + 2.0, kz0 + 1.4), "glass")  # a chart on the back wall
    b.solid((kx1 - .7, top, kz1 - 1.1), (kx1 - t, top + .9, kz1 - t), "dark")                # a cabinet
    b.solid((kx0 + t, top + .9, kz0 + .4), (kx0 + .55, top + .96, kz1 - .4), "white")        # the inside of the counter
    b.solid((kx0 - .3, top + 1.0, kz0 + .2), (kx0 + .3, top + 1.07, kz1 - .2), "white")     # the counter
    b.solid((kx0 - .4, top + 2.6, kz0 - .4), (kx1 + .4, top + 2.8, kz1 + .4), "roof")       # the roof
    b.solid((kx0 + .5, top + 2.8, kz0 + .6), (kx0 + .62, top + 3.5, kz1 - .6), "blue")      # a sign board over the window
    b.solid((kx1, top + 1.1, kz1 - .9), (kx1 + .08, top + 1.8, kz1 - .2), "orange")          # a life ring on the wall
    b.solid((5.9, top, S - .9), (6.5, top + 1.3, S - .4), "red")                            # the fuel pump
    b.solid((5.85, top + 1.3, S - .95), (6.55, top + 1.42, S - .35), "white")
    b.solid((6.5, top + .7, S - .7), (6.62, top + .9, S - .6), "dark")                     # its nozzle
    if boatyard:
        # The boatyard's sign of the trade: a dinghy hull up on the kiosk's roof, on two chocks.
        r = top + 2.8
        for z in (kz0 + .5, kz1 - .7):
            b.solid((4.6, r, z), (5.9, r + .25, z + .2), "steel")
        b.solid((4.5, r + .25, kz0 + .1), (6.0, r + .85, kz1 - .1), "white")
        b.solid((4.6, r + .65, kz0 + .2), (5.9, r + .9, kz1 - .2), "blue")
    # ---- the spine and the fingers, both sides
    pontoon(-1.25, 1.25, S, E)
    for k in range(per_side + 1):
        z0 = S + k * pitch
        for sgn in (1, -1):
            x0, x1 = (1.25, 1.25 + finger) if sgn > 0 else (-1.25 - finger, -1.25)
            pontoon(x0, x1, z0, z0 + 1.0)
            px = sgn * (1.25 + finger - .35)
            b.ring("steel", px, z0 + .5, .16, .16, under - 6.0, top + 2.2, 10, top_cap=True)   # the guide pile
            x = 1.25 + 1.5
            while x < 1.25 + finger - 1:
                for zz in (z0 + .08, z0 + .92):
                    b.solid((sgn * x - .15, top, zz - .05), (sgn * x + .15, top + .12, zz + .05), "steel")   # cleats
                x += 3.0
    # Lamps along the spine's edges, alternating sides.
    z, sgn = S + 2.0, 1
    while z < E - 1:
        x = sgn * 1.05
        b.solid((x - .06, top, z - .06), (x + .06, top + 3.2, z + .06), "steel")
        b.solid((x - .18, top + 3.0, z - .18), (x + .18, top + 3.3, z + .18), "lamp")
        z, sgn = z + 2 * pitch, -sgn
    return b


CONTAINER_COLOURS = ((176, 52, 40), (40, 92, 150), (40, 120, 76), (210, 150, 40), (120, 124, 130), (150, 70, 40), (60, 60, 66))


def containers(b, x0, z0, rows, cols, tiers, seed, along_z=True, y0=0.0):
    """Stacked 40 ft boxes (12.2 x 2.44 x 2.6 m), corrugated, in mixed liveries: `rows` side by side
    (x), `cols` end to end (z, or x when not along_z), up to `tiers` high (some stacks lower)."""
    rng = random.Random(seed)
    for k, colour in enumerate(CONTAINER_COLOURS):
        b.material(f"box{k}", stripes(colour, shade(colour, -26), 4, 60 + k), 1.2, 1.2)
    L, W, H = 12.2, 2.44, 2.6
    for r in range(rows):
        for c in range(cols):
            high = tiers if rng.random() < .7 else rng.randint(1, tiers)
            for t in range(high):
                m = f"box{rng.randrange(len(CONTAINER_COLOURS))}"
                if along_z:
                    lo = (x0 + r * (W + .1), y0 + t * H, z0 + c * (L + .3))
                    hi = (lo[0] + W, lo[1] + H - .02, lo[2] + L)
                else:
                    lo = (x0 + c * (L + .3), y0 + t * H, z0 + r * (W + .1))
                    hi = (lo[0] + L, lo[1] + H - .02, lo[2] + W)
                b.solid(lo, hi, m)


def container_stack():
    """A block of 40 ft containers on the quay: four rows of three end to end, up to three high
    (24 x 37 m footprint centred on the origin, long side along Z)."""
    b = Builder()
    containers(b, -5.1, -18.6, 4, 3, 3, 7)
    return b


def quay_apron():
    """The cargo terminal's quay: a 60 x 112 m concrete apron (top at y = 0, the seaward face at
    +X) with lane markings, the crane rails along the edge, a yellow safety line, and the quay wall
    going down 14 m into the water with black rubber fenders and bollards along the top."""
    b = Builder()
    b.material("concrete", flat((170, 168, 160), 7), 4, 4)
    b.material("wall", flat((128, 126, 118), 8), 3, 3)
    b.material("yellow", flat((230, 190, 40), 2), 1, 1)
    b.material("white", flat((236, 236, 230), 2), 1, 1)
    b.material("rail", flat((90, 92, 96), 3), 1, 1)
    b.material("fender", flat((26, 26, 28), 3), 1, 1)
    hx, hz = 30.0, 56.0
    b.box((-hx, -.4, -hz), (hx, 0, hz), {'+y': "concrete", '-x': "wall", '+z': "wall", '-z': "wall"})
    b.box((hx - 1.5, -14, -hz), (hx, 0, hz), {'+x': "wall", '+z': "wall", '-z': "wall"})
    b.solid((hx - 2.2, 0, -hz), (hx - 1.9, .01, hz), "yellow")
    for x in (14.5, 28.5):                                # crane rails (under the cranes' legs)
        b.solid((x - .15, 0, -hz), (x + .15, .03, hz), "rail")
    for z in range(-50, 51, 8):                          # the lane's dashes (x = 6 local)
        b.solid((5.85, 0, z), (6.15, .01, z + 4), "white")
    for z in range(-52, 53, 8):
        b.solid((hx, -6, z - .6), (hx + .5, -1, z + .6), "fender")
    return b


def cargo_ship():
    """Stella Maris, a feeder container ship (96 x 16 m, along Z, bow at -Z). Keel at y = 0, the
    waterline at 5 m and the main deck at 11 m (placed with the keel 5 m under the sea). A red
    bottom and a dark blue hull with a white sheer line, a raked bow, containers in four bays on
    deck, the white accommodation block aft with the bridge and its wings, a funnel in the line's
    green with a white band, masts, and a gangway hatch on the quay (-X) side."""
    b = Builder()
    b.material("bottom", flat((150, 44, 36), 4), 3, 3)
    b.material("hull", flat((28, 40, 64), 4), 3, 3)
    b.material("sheer", flat((236, 236, 230), 2), 3, 1)
    b.material("deck", flat((96, 110, 96), 6), 3, 3)
    b.material("white", window_tile((236, 236, 230), (200, 200, 196), (40, 60, 80), .45, .8, .5), 2.4, 2.8)
    b.material("plain", flat((236, 236, 230), 2), 3, 3)
    b.material("glass", flat((40, 60, 80), 2), 1, 1)
    b.material("funnel", flat((16, 128, 70), 2), 1, 1)
    b.material("black", flat((30, 30, 32), 2), 1, 1)
    b.material("steel", flat((150, 154, 160), 3), 2, 2)
    b.material("hatch", flat((140, 130, 60), 5), 3, 3)
    hw, z0, z1, water, deck = 8.0, -48.0, 48.0, 5.0, 11.0
    # The hull: a parallel body, then the bow narrowing in steps to the stem, and a square stern.
    body0 = z0 + 16
    b.box((-hw, 0, body0), (hw, water, z1), {'+x': "bottom", '-x': "bottom", '+z': "bottom", '-y': "bottom", '-z': "bottom"})
    b.box((-hw, water, body0), (hw, deck, z1), {'+x': "hull", '-x': "hull", '+z': "hull", '+y': "deck", '-z': "hull"})
    b.solid((-hw - .02, deck - .5, body0), (hw + .02, deck - .2, z1 + .02), "sheer")
    steps = 8
    for k in range(steps):
        t0, t1 = k / steps, (k + 1) / steps
        za, zb = body0 - t0 * 16, body0 - t1 * 16
        w = hw * (1 - (t1 ** 1.6) * .85)
        lift = t1 * 2.2       # the sheer rises toward the bow
        b.box((-w, t1 * 3, zb), (w, water, za), {'+x': "bottom", '-x': "bottom", '-y': "bottom", '-z': "bottom"})
        b.box((-w, water, zb), (w, deck + lift, za), {'+x': "hull", '-x': "hull", '+y': "deck", '-z': "hull"})
    b.solid((-1.4, deck + 2.2, z0 + .2), (1.4, deck + 3.2, z0 + 4), "hull")       # the forecastle
    b.solid((-.1, deck + 3.2, z0 + 1), (.1, deck + 10, z0 + 1.2), "steel")        # foremast
    # Hatch covers and four bays of containers forward of the house.
    for bay in range(4):
        zc = -24 + bay * 13.2
        b.solid((-hw + .8, deck, zc), (hw - .8, deck + .6, zc + 12.6), "hatch")
        containers(b, -6.1 + .02, zc + .2, 5, 1, 2 + (bay % 2), 40 + bay, True, deck + .6)
    # The accommodation block aft: five decks, the bridge on top with wings, the funnel behind.
    a0, a1 = 30.0, 44.0
    b.box((-6.5, deck, a0), (6.5, deck + 12.5, a1), {'+x': "white", '-x': "white", '-z': "white", '+z': "white", '+y': "plain"}, v_origin=deck + 12.5)
    b.solid((-hw, deck + 12.5, a0 + .5), (hw, deck + 15.0, a0 + 5.5), "plain")    # the bridge, full beam
    b.solid((-hw + .2, deck + 13.4, a0 + .45), (hw - .2, deck + 14.6, a0 + .5), "glass")
    b.solid((-4.0, deck + 15.0, a0 + 1.5), (4.0, deck + 15.2, a0 + 4.5), "steel")
    b.solid((-.1, deck + 15.2, a0 + 3), (.1, deck + 21, a0 + 3.2), "steel")      # the mast and radar
    b.solid((-1.6, deck + 19.5, a0 + 2.9), (1.6, deck + 19.7, a0 + 3.3), "steel")
    b.solid((-2.2, deck + 12.5, a1 - 3.5), (2.2, deck + 19.0, a1 - .5), "funnel")
    b.solid((-2.25, deck + 16.4, a1 - 3.55), (2.25, deck + 17.2, a1 - .45), "plain")
    b.solid((-2.25, deck + 19.0, a1 - 3.55), (2.25, deck + 19.4, a1 - .45), "black")
    # Bulwark rails, and the hatch on the quay side where the gangway comes aboard (aft).
    for x in (-hw + .1, hw - .3):
        b.solid((x, deck, body0), (x + .2, deck + 1.1, a0), "steel")
    b.solid((-hw - .05, deck - 2.8, 20), (-hw + .1, deck - .2, 26), "black")
    # The passenger door in the house's quay side, where the brow comes aboard (world::harbour).
    b.solid((-6.55, deck, 36.4), (-6.45, deck + 2.1, 37.6), "black")
    return b


def harbour_crane():
    """A ship-to-shore container crane on rails along the quay: two portal frames 14 m apart
    (across the quay, X) and 12 m between them along it (Z), a machinery house, and the boom at
    32 m - out 40 m over the water (+X) and back 18 m over the quay - with its trolley and
    spreader. Red and white."""
    b = Builder()
    b.material("red", flat((196, 50, 36), 3), 2, 2)
    b.material("white", flat((232, 232, 226), 3), 2, 2)
    b.material("dark", flat((70, 74, 80), 3), 2, 2)
    b.material("glass", flat((50, 70, 88), 2), 1, 1)
    g, s, top = 7.0, 6.0, 30.0
    b.material("wheel", flat((30, 30, 32), 3), 1, 1)
    for x in (-g, g):
        for z in (-s, s):
            b.solid((x - .7, 1.0, z - .7), (x + .7, top, z + .7), "red")
            b.solid((x - .8, .25, z - 1.4), (x + .8, 1.0, z + 1.4), "dark")         # its bogie on the rail
            for w in (-.9, 0, .9):
                b.solid((x - .35, 0, z + w - .3), (x + .35, .5, z + w + .3), "wheel")
        b.solid((x - .6, 12, -s), (x + .6, 13.2, s), "red")                         # portal ties
    for z in (-s, s):
        b.solid((-g - .7, top - 1.4, z - .7), (g + .7, top, z + .7), "red")
    b.solid((-g - 2, top, -s - 1), (-g + 6, top + 4, s + 1), "white")            # machinery house
    for z in (-1.4, 1.4):
        b.solid((-18, top + 1.2, z - .5), (40, top + 2.6, z + .5), "white")       # the boom
    b.solid((-18, top + 2.6, -1.9), (-14, top + 3.4, 1.9), "dark")
    b.solid((-3, top + 2.6, -.3), (-2.4, top + 12, .3), "red")                    # the A-frame
    for zz in (-1.4, 1.4):
        b.solid((-2.7, top + 11.4, zz - .2), (34, top + 11.7, zz + .2), "dark")   # stays (simplified)
    b.solid((20, top - 1.2, -2.2), (24, top + 1.2, 2.2), "white")                 # the trolley and cab
    b.solid((20.2, top - 1.0, -2.25), (23.8, top - .2, 2.25), "glass")
    for zz in (-1.6, 1.6):
        b.solid((21.9, top - 14, zz - .05), (22.1, top - 1.2, zz + .05), "dark")  # hoist ropes
    b.solid((19, top - 15, -6), (25, top - 14, 6), "dark")                        # the spreader
    return b


def cattle_gangway():
    """The cattle gangway up to a livestock ship's side: an 18 m ramp along +X rising 2.4 m, 2.4 m
    wide with high slatted sides, on two trestles; the foot at x = 0, the top at x = 18."""
    b = Builder()
    b.material("steel", flat((120, 126, 130), 3), 2, 2)
    b.material("deck", flat((96, 90, 80), 8), 1, 1)
    run, rise, w = 18.0, 2.4, 1.2
    n = 18
    for k in range(n):
        x0, x1 = run * k / n, run * (k + 1) / n
        y = rise * (k + .5) / n
        b.solid((x0, y, -w), (x1, y + .15, w), "deck")
        for z in (-w - .1, w):
            for h in (.6, 1.1, 1.6):
                b.solid((x0, y + h, z), (x1, y + h + .1, z + .1), "steel")
            b.solid((x0, y, z), (x0 + .1, y + 1.7, z + .1), "steel")
    for x in (6.0, 13.0):
        b.solid((x - .2, 0, -w), (x + .2, rise * x / run, w), "steel")
    return b


def truck_depot():
    """Verda Transporto's depot: a steel-clad truck shed (36 x 22 m, 9 m to the eaves) you can
    drive into. Two wide doorways in the front (-Z, x -15..-9 and 9..15, their roller doors rolled
    up) open on a lit hall: a service bay behind each (a yellow-edged inspection pit, a gantry
    beam), tool boards and benches on the back wall, tyre stacks, drums. The two-storey office
    stands across the middle of the front with its door, windows and a canopy (the game hangs the
    company's sign over it). A rig stopped in a bay gets the company's mechanics (game::autos)."""
    b = Builder()
    b.material("clad", stripes((176, 184, 190), (150, 158, 166), 6, 71), 1.0, 1.0)
    b.material("inside", stripes((198, 202, 204), (184, 188, 192), 6, 73), 1.0, 1.0)
    b.material("office", window_tile((214, 208, 196), (110, 114, 120), (60, 86, 110)), BAY, FLOOR)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("ceiling", flat((150, 154, 158), 3), 3, 3)
    b.material("door", stripes((120, 130, 140), (100, 108, 118), 3, 72), 1.0, 1.0)
    b.material("slab", flat((150, 148, 142), 6), 3, 3)
    b.material("floor", flat((118, 118, 114), 8), 3, 3)
    b.material("pit", flat((40, 40, 42), 2), 1, 1)
    b.material("green", flat((16, 128, 70), 2), 1, 1)
    b.material("steel", flat((90, 96, 100), 3), 2, 2)
    b.material("glass", flat((60, 86, 110), 2), 1, 1)
    b.material("yellow", flat((230, 190, 40), 2), 1, 1)
    b.material("hazard", stripes((222, 182, 30), (30, 30, 30), 6, 219), 1, 1)
    b.material("lamp", flat((250, 246, 220), 1), 1, 1)
    b.material("tyre", flat((28, 28, 30), 2), 1, 1)
    b.material("drum", flat((200, 90, 30), 3), 1, 1)
    b.material("wood", wood(), 2, 2)
    w, d, h, t, slab = 18.0, 11.0, 9.0, .3, .08
    doors = [(x0, x0 + 6.0, 0, 5.5) for x0 in DEPOT_DOORS]
    wall_with_openings(b, 'x', -d, (-w, w), h, t, doors, "clad", "inside", -1)
    wall_with_openings(b, 'x', d, (-w, w), h, t, [], "clad", "inside", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, [], "clad", "inside", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, [], "clad", "inside", +1)
    b.box((-w, h - .3, -d), (w, h, d), {'+y': "roof", '-y': "ceiling", '+x': "clad", '-x': "clad", '+z': "clad", '-z': "clad"})
    b.solid((-w - .1, h - .6, -d - .1), (w + .1, h, -d), "green")                 # the eaves band (front)
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor"})
    for x0 in DEPOT_DOORS:
        b.solid((x0, 5.5, -d - .4), (x0 + 6, 6.1, -d), "door")                      # the roller doors, rolled up
        b.solid((x0 - .2, 0, -d - .3), (x0, 1.0, -d), "yellow")                     # bollards
        b.solid((x0 + 6, 0, -d - .3), (x0 + 6.2, 1.0, -d), "yellow")
        b.solid((x0 - .14, 0, -d - .05), (x0, 5.5, -d + t), "hazard")               # door jambs
        b.solid((x0 + 6, 0, -d - .05), (x0 + 6.14, 5.5, -d + t), "hazard")
        c = x0 + 3.0
        # The service bay: a pit edged in yellow, a gantry beam over it, lamps.
        b.solid((c - .9, slab, -d + 3), (c + .9, slab + .01, d - 3), "pit")
        for sx in (-1, 1):
            b.solid((c + sx * .95 - .08, slab, -d + 3), (c + sx * .95 + .08, slab + .02, d - 3), "yellow")
        for z in (-4.0, 4.0):
            b.solid((c - 3.6, 7.2, z - .15), (c + 3.6, 7.5, z + .15), "steel")
        for z in (-6.0, 0.0, 6.0):
            b.solid((c - .6, h - .5, z - .2), (c + .6, h - .4, z + .2), "lamp")
    # The back wall: benches and tool boards; tyre stacks and drums by the side walls.
    for x0 in (-16.0, -6.0, 4.0):
        b.solid((x0, slab, d - t - .9), (x0 + 4.0, 1.0, d - t - .05), "wood")
        b.solid((x0, 1.5, d - t - .06), (x0 + 4.0, 2.8, d - t - .02), "steel")
    for k in range(6):
        x = -w + t + .6 + (k % 2) * .9
        z = -6.0 + (k // 2) * 1.0
        for level in range(4):
            b.solid((x - .4, slab + level * .3, z - .4), (x + .4, slab + level * .3 + .28, z + .4), "tyre")
    for k in range(4):
        b.solid((w - t - 1.0, slab, -5.0 + k * .8), (w - t - .4, 1.0, -4.4 + k * .8), "drum")
    # The office: two storeys across the middle of the front.
    b.box((-6, 0, -d - 5), (6, 7.0, -d), {'+x': "office", '-x': "office", '-z': "office", '+y': "roof"}, v_origin=7.0)
    b.solid((-1.2, 0, -d - 5.06), (1.2, 2.4, -d - 5.0), "glass")                  # the door
    b.solid((-3, 2.9, -d - 7), (3, 3.1, -d - 5), "steel")                          # canopy
    for x in (-2.9, 2.7):
        b.solid((x, 0, -d - 6.9), (x + .2, 2.9, -d - 6.7), "steel")
    b.solid((-6.1, 6.6, -d - 5.1), (6.1, 7.0, -d), "green")
    b.box((-w - 1, 0, -d - 9), (w + 1, .1, -d), {'+y': "slab"})                     # the apron
    return b


# The player's garage in Verda City (world::home_garage; keep the numbers in step).
HOME_W, HOME_D, HOME_H = 13.0, 17.0, 9.0          # half width, half depth, eaves
HOME_DOOR, HOME_DOOR_H = 6.0, 6.6                 # the roller door: half width, height


def home_garage():
    """Garaĝo Okcidenta: the big private garage west of downtown (26 x 34 m, 9 m to the eaves),
    room inside for the biggest thing on the island's roads - a big rig and its 53 ft trailer,
    nose to tail - or a pickup and a boat on its trailer and a car or two besides. One wide
    roller doorway in the front (-Z, 12 x 6.6 m; the door itself is civic/home_garage_door.glb,
    which the game raises and lowers). Inside: a polished floor with painted bays, lamps under
    the trusses, a workbench and tool wall, a tyre rack, a fuel bowser. Out front: a concrete
    apron to the street and, by the door, the keypad post (the sale sign until it's bought)."""
    b = Builder()
    b.material("clad", stripes((86, 110, 96), (70, 92, 80), 6, 301), 1.0, 1.0)
    b.material("inside", stripes((206, 208, 204), (190, 194, 190), 6, 303), 1.0, 1.0)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("ceiling", flat((160, 164, 166), 3), 3, 3)
    b.material("floor", flat((126, 128, 126), 6), 3, 3)
    b.material("slab", flat((156, 154, 148), 6), 3, 3)
    b.material("line", flat((236, 236, 228), 2), 1, 1)
    b.material("yellow", flat((232, 192, 40), 2), 1, 1)
    b.material("hazard", stripes((222, 182, 30), (30, 30, 30), 6, 305), 1, 1)
    b.material("steel", flat((84, 90, 96), 3), 2, 2)
    b.material("trim", flat((214, 216, 210), 2), 1, 1)
    b.material("lamp", flat((250, 246, 220), 1), 1, 1)
    b.material("tyre", flat((28, 28, 30), 2), 1, 1)
    b.material("red", flat((178, 34, 30), 3), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("sign", flat((16, 128, 70), 2), 1, 1)
    b.material("glass", flat((60, 86, 110), 2), 1, 1)
    w, d, h, t, slab = HOME_W, HOME_D, HOME_H, .3, .06
    wall_with_openings(b, 'x', -d, (-w, w), h, t, [(-HOME_DOOR, HOME_DOOR, 0, HOME_DOOR_H), (8.6, 9.8, 0, 2.2)], "clad", "inside", -1)
    wall_with_openings(b, 'x', d, (-w, w), h, t, [], "clad", "inside", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, [(-8.0, -2.0, 4.6, 6.2), (2.0, 8.0, 4.6, 6.2)], "clad", "inside", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, [(-8.0, -2.0, 4.6, 6.2), (2.0, 8.0, 4.6, 6.2)], "clad", "inside", +1)
    for x in (-w + .02, w - .02):
        for z0 in (-8.0, 2.0):
            b.solid((x - .02, 4.6, z0), (x + .02, 6.2, z0 + 6.0), "glass")             # high windows
    # The roof: a shallow pitch over trusses, the eaves band and the gable trim.
    b.box((-w - .3, h, -d - .3), (w + .3, h + .3, d + .3), {'+y': "roof", '-y': "ceiling", '+x': "trim", '-x': "trim", '+z': "trim", '-z': "trim"})
    b.solid((-w - .32, h - .5, -d - .32), (w + .32, h, -d), "sign")                  # the green band over the door
    for z in range(-15, 16, 5):
        b.solid((-w + t, h - .9, z - .12), (w - t, h - .7, z + .12), "steel")         # trusses
        for x in (-6.0, 0.0, 6.0):
            b.solid((x - .5, h - 1.0, z - .18), (x + .5, h - .92, z + .18), "lamp")
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor"})
    # Painted bays: a long one down the middle (a rig and trailer), two either side.
    for x in (-4.6, 4.6):
        b.solid((x - .06, slab, -d + 2), (x + .06, slab + .005, d - 2), "line")
    for x0, x1 in ((-w + t, -4.6), (4.6, w - t)):
        b.solid((x0, slab, -.06), (x1, slab + .005, .06), "line")
    b.solid((-HOME_DOOR - .15, 0, -d - .05), (-HOME_DOOR, HOME_DOOR_H, -d + t), "hazard")  # door jambs
    b.solid((HOME_DOOR, 0, -d - .05), (HOME_DOOR + .15, HOME_DOOR_H, -d + t), "hazard")
    b.solid((-HOME_DOOR - .2, HOME_DOOR_H, -d - .5), (HOME_DOOR + .2, HOME_DOOR_H + .7, -d), "steel")  # the door's drum box
    for x in (-HOME_DOOR - .6, HOME_DOOR + .4):
        b.solid((x, 0, -d - .6), (x + .2, 1.0, -d - .4), "yellow")                     # bollards
    b.solid((8.6, 0, -d - .02), (9.8, 2.2, -d + .02), "wood")                          # the side door
    # The back wall: a workbench, tool board and shelves; a tyre rack; a fuel bowser.
    for x0 in (-9.0, -3.0):
        b.solid((x0, slab, d - t - .9), (x0 + 5.0, 1.0, d - t - .05), "wood")
        b.solid((x0, 1.4, d - t - .06), (x0 + 5.0, 2.8, d - t - .02), "steel")
    for k in range(3):
        b.solid((3.0, .5 + k * .8, d - t - .6), (8.5, .56 + k * .8, d - t - .05), "steel")    # shelving
    for x in (3.0, 8.44):
        b.solid((x, slab, d - t - .6), (x + .06, 2.2, d - t - .05), "steel")
    for k in range(5):
        for level in range(3):
            y = slab + level * .32
            b.solid((w - t - .9, y, -10.0 + k * .9 - .4), (w - t - .1, y + .3, -10.0 + k * .9 + .4), "tyre")
    b.solid((w - t - 1.2, slab, 8.0), (w - t - .2, 1.6, 9.2), "red")                      # the bowser
    b.solid((w - t - 1.25, 1.0, 8.4), (w - t - 1.2, 1.3, 8.8), "steel")
    # Out front: the apron down to the street, and the keypad post by the door.
    b.box((-HOME_DOOR - 3, 0, -d - 19), (HOME_DOOR + 3, .05, -d), {'+y': "slab"})
    b.solid((HOME_DOOR + 1.0, 0, -d - 1.2), (HOME_DOOR + 1.2, 1.25, -d - 1.0), "steel")
    b.solid((HOME_DOOR + .9, 1.0, -d - 1.25), (HOME_DOOR + 1.3, 1.45, -d - 1.15), "sign")
    b.solid((-w + .5, h + .3, -d - .6), (-w + 7.5, h + 2.1, -d - .4), "sign")          # the board on the roof's edge
    for x in (-w + 1.0, -w + 7.0):
        b.solid((x, h + .3, -d - .45), (x + .12, h + .6, -d - .3), "steel")
    return b


def home_garage_door():
    """The roller door of Garaĝo Okcidenta, closed: slats across the doorway (12 x 6.6 m). Its
    origin is the doorway's foot at the middle; the game lowers it into place, or raises it."""
    b = Builder()
    b.material("door", stripes((150, 158, 160), (128, 136, 140), 3, 307), 1.0, 1.0)
    b.material("rail", flat((84, 90, 96), 3), 1, 1)
    b.solid((-HOME_DOOR, 0, -.06), (HOME_DOOR, HOME_DOOR_H, .06), "door")
    b.solid((-HOME_DOOR, 0, -.1), (HOME_DOOR, .15, .1), "rail")
    b.solid((-.5, .9, -.12), (.5, 1.0, -.06), "rail")                                   # the handle
    return b


# The boat ramps (world::boat_ramps; keep the numbers in step): a concrete slipway from the road
# down into the sea, `length` long and falling `drop`, with a wooden jetty along its +x side.
RAMP_HALF = 3.5


def boat_ramp(length, drop, seed):
    """A Lanĉejo: a ribbed concrete slipway 7 m wide from its top (the origin, on the land) down
    `length` metres to 1.4 m under the sea, filled down below the ground either side; a wooden
    jetty along the +x side from where the slipway meets the water out past its foot, on piles,
    with cleats; a sign by the top. Trailers back down it; boats come off and go back on."""
    b = Builder()
    b.material("concrete", flat((168, 166, 158), 8, seed), 2, 2)
    b.material("ribs", stripes((170, 168, 160), (138, 136, 130), 4, seed + 1), 1, 1)
    b.material("side", flat((142, 140, 134), 6, seed + 2), 2, 2)
    b.material("deck", wood(), 2, 2)
    b.material("pile", flat((86, 70, 52), 4, seed + 3), 1, 1)
    b.material("steel", flat((84, 90, 96), 3), 1, 1)
    b.material("sign", flat((16, 128, 70), 2), 1, 1)
    b.material("yellow", flat((232, 192, 40), 2), 1, 1)
    base = -drop - 2.5
    ramp(b, -RAMP_HALF, RAMP_HALF, length, 0.0, -drop, 0.0, base, "ribs", "side")
    b.solid((-RAMP_HALF - .25, -drop - .5, -.3), (RAMP_HALF + .25, .12, 0), "side")      # the top kerb
    for x in (-RAMP_HALF - .25, RAMP_HALF):
        sloped_slab(b, x, x + .25, 0.0, length, .12, -drop + .12, .6, "concrete", "side")  # side kerbs
    # The jetty: from where the slipway meets the water (the sea at -(drop - 1.4) under the top)
    # out 8 m past its foot, its deck .7 m over the sea.
    sea = -(drop - 1.4)
    deck = sea + .7
    z0 = max(2.0, length * (-deck) / drop)
    z1 = length + 8.0
    x0, x1 = RAMP_HALF + .3, RAMP_HALF + 2.1
    b.box((x0, deck - .2, z0), (x1, deck, z1), {s: "deck" for s in ('+y', '-y', '+x', '-x', '+z', '-z')})
    z = z0 + .3
    while z < z1:
        for x in (x0 + .15, x1 - .25):
            b.solid((x, base, z - .1), (x + .2, deck + .25, z + .1), "pile")
        z += 3.0
    for zc in (z0 + 4, (z0 + z1) * .5, z1 - 1.5):
        b.solid((x1 - .45, deck, zc - .2), (x1 - .25, deck + .12, zc + .2), "steel")       # cleats
    # The sign by the top: a green board on two posts (and a yellow stripe), and two bollards.
    for x in (-RAMP_HALF - 2.4, -RAMP_HALF - .9):
        b.solid((x, 0, -2.2), (x + .12, 2.6, -2.08), "steel")
    b.solid((-RAMP_HALF - 2.6, 1.6, -2.3), (-RAMP_HALF - .6, 2.7, -2.22), "sign")
    b.solid((-RAMP_HALF - 2.6, 1.6, -2.31), (-RAMP_HALF - .6, 1.72, -2.3), "yellow")
    return b


def ramp(b, x0, x1, z_low, z_high, y_low, y_high, base, top, side):
    """A solid driving ramp across x0..x1: its surface rises from y_low at z_low to y_high at z_high
    (either way along z), filled down to `base`. Sides and the high end are walls."""
    za, zb = min(z_low, z_high), max(z_low, z_high)
    ya, yb = (y_low, y_high) if z_low < z_high else (y_high, y_low)
    s = (yb - ya) / (zb - za)
    n = (0.0, 1.0 / math.hypot(1, s), -s / math.hypot(1, s))
    tu, tv = b.materials[top][1], b.materials[top][2]
    b.raw(top, [(x0, ya, za), (x0, yb, zb), (x1, yb, zb), (x1, ya, za)], n,
          [(x0 / tu, za / tv), (x0 / tu, zb / tv), (x1 / tu, zb / tv), (x1 / tu, za / tv)])
    su, sv = b.materials[side][1], b.materials[side][2]
    b.raw(side, [(x0, base, za), (x0, base, zb), (x0, yb, zb), (x0, ya, za)], (-1, 0, 0),
          [(za / su, 0), (zb / su, 0), (zb / su, (yb - base) / sv), (za / su, (ya - base) / sv)])
    b.raw(side, [(x1, base, zb), (x1, base, za), (x1, ya, za), (x1, yb, zb)], (1, 0, 0),
          [(zb / su, 0), (za / su, 0), (za / su, (ya - base) / sv), (zb / su, (yb - base) / sv)])
    if yb >= ya:
        b.box((x0, base, zb - .001), (x1, yb, zb), {'+z': side})
    else:
        b.box((x0, base, za), (x1, ya, za + .001), {'-z': side})


def parking_garage():
    """Parkumejo Centra, downtown Verda City's multi-storey car park (front -Z, 38 x 32 m): a ground
    floor and two open decks, and the roof - four levels you drive up. Two ramp lanes on the east
    side zig-zag up (ground -> deck 1 and deck 2 -> roof climbing north in lane A, deck 1 -> deck 2
    climbing south in lane B), turning aisles at both ends, painted bays on the west side, open
    parapets between the columns, all in Art Deco dress: limestone with gold speed lines, stepped
    pylons with gold fins at the corners, and a stepped sign tower carrying the blue P. On the roof
    stands an Art Deco mansion of three storeys - dressed limestone on a granite plinth, piers rising
    past the roof with gold caps, bronze chevron spandrels, a gold sunburst over the door under a
    bronze marquee, a stepped crown with gold fins and a spire - for sale in Explore, with its own
    gold-lined parking bay at the door (game::economy::SkyMansion). Inside: a living room, a dining
    floor, the master bedroom on top, stairs up the east wall."""
    b = Builder()
    b.material("deck", flat((128, 128, 124), 7), 3, 3)
    b.material("ramp", stripes((120, 120, 116), (108, 108, 104), 4, 223), 1.0, 1.0)
    b.material("concrete", flat((178, 174, 166), 6), 3, 3)
    b.material("band", limestone((214, 202, 176), 229), 1.2, 1.2)
    b.material("stone", limestone((226, 214, 188), 231), 1.2, 1.2)
    b.material("granite", flat((52, 50, 54), 4), 3, 3)
    b.material("bronze", chevrons((84, 66, 44), (196, 156, 72), 233), 2.5, 1.5)
    b.material("under", flat((150, 148, 142), 4), 3, 3)
    b.material("line", flat((236, 236, 228), 1), 1, 1)
    b.material("gold", flat((214, 172, 74), 3), 1, 1)
    b.material("yellow", flat((230, 190, 40), 2), 1, 1)
    b.material("hazard", stripes((222, 182, 30), (30, 30, 30), 6, 219), 1, 1)
    b.material("lamp", flat((250, 246, 220), 1), 1, 1)
    b.material("sign", flat((30, 80, 170), 2), 1, 1)
    b.material("inside", flat((246, 242, 232), 3), 3, 3)
    b.material("glass", flat((70, 110, 140), 2), 1, 1)
    b.material("marble", checker((236, 232, 226), (40, 40, 44), 4), 2, 2)
    b.material("parquet", wood(), 2, 2)
    b.material("velvet", flat((26, 96, 92), 6), 1, 1)
    b.material("rug", stripes((120, 30, 40), (196, 156, 72), 4, 235), 1, 1)
    b.material("linen", flat((240, 236, 226), 2), 1, 1)
    b.material("dark", flat((40, 34, 30), 2), 1, 1)
    b.material("green", flat((60, 120, 60), 6), 1, 1)
    W, D = GARAGE_W, GARAGE_D
    decks, slab, wall = GARAGE_DECKS, .3, .3
    (ax0, ax1), (bx0, bx1), (rz0, rz1) = GARAGE_LANE_A, GARAGE_LANE_B, GARAGE_RAMP_Z
    roof = decks[-1]
    # ---- the decks: the ground slab, two decks and the roof, holed over the ramps that climb through
    b.box((-W, 0, -D), (W, decks[0], D), {'+y': "deck", '+x': "concrete", '-x': "concrete", '+z': "concrete", '-z': "concrete"})
    holes = {1: [(ax0, ax1, rz0, rz1)], 2: [(bx0, bx1, rz0, rz1)], 3: [(ax0, ax1, rz0, rz1)]}
    for k in (1, 2, 3):
        slab_with_holes(b, -W, W, -D, D, decks[k] - slab, slab, holes[k], "deck", "under")
    # ---- the ramps (solid, so nothing drives in under them) and the wall between the lanes
    ramp(b, ax0, ax1, rz0, rz1, decks[0], decks[1], decks[0], "ramp", "concrete")
    ramp(b, bx0, bx1, rz1, rz0, decks[1], decks[2], decks[1], "ramp", "concrete")
    ramp(b, ax0, ax1, rz0, rz1, decks[2], decks[3], decks[2], "ramp", "concrete")
    b.solid((bx1, decks[0], rz0), (ax0, roof + 1.0, rz1), "concrete")
    # Rails round the holes, except where a ramp arrives.
    for k, (x0, x1, z) in ((1, (ax0, ax1, rz0)), (3, (ax0, ax1, rz0))):
        b.solid((x0, decks[k], z - .25), (x1, decks[k] + 1.0, z), "concrete")
        b.solid((x0, decks[k] + 1.0, z - .25), (x1, decks[k] + 1.08, z), "yellow")
    b.solid((bx0, decks[2], rz1), (bx1, decks[2] + 1.0, rz1 + .25), "concrete")
    b.solid((bx0 - .25, decks[2], rz0), (bx0, decks[2] + 1.0, rz1 + .25), "concrete")
    # Lane B climbs out of deck 1 with nothing beside it: a wall along its open (west) side, so a
    # car can't drop off the ramp's edge onto the deck.
    b.solid((bx0 - .25, decks[1], rz0), (bx0, decks[2], rz1), "concrete")
    for x0, x1, k in ((ax0, ax1, 1), (bx0, bx1, 2), (ax0, ax1, 3)):     # a hazard edge where each ramp meets its deck
        z = rz1 if k != 2 else rz0
        b.solid((x0, decks[k], z - .15), (x1, decks[k] + .01, z + .15), "hazard")
    # ---- the outside: parapets between the columns on every level; the entrance on the ground floor
    for k, y in enumerate(decks):
        top = 1.1 if k == 3 else 1.0
        front_gap = [(bx0 - .3, W, y, y + 3.0)] if k == 0 else []
        wall_with_openings(b, 'x', -D, (-W, W), y + top, wall, front_gap, "band", "concrete", -1, base=y)
        wall_with_openings(b, 'x', D, (-W, W), y + top, wall, [], "band", "concrete", +1, base=y)
        wall_with_openings(b, 'z', -W, (-D + wall, D - wall), y + top, wall, [], "band", "concrete", -1, base=y)
        wall_with_openings(b, 'z', W, (-D + wall, D - wall), y + top, wall, [], "band", "concrete", +1, base=y)
    for x in (-W, -W / 2 + .25, 0.0, bx0 - .3, W - .6):
        for z in (-D, D - .6):
            b.solid((x, 0, z), (x + .6, roof, z + .6), "concrete")
    for z in (-D, -D / 3, D / 3, D - .6):
        for x in (-W, W - .6):
            b.solid((x, 0, z), (x + .6, roof, z + .6), "concrete")
    # Art Deco dress: gold speed lines along every parapet, stepped pylons with gold fins at the
    # corners, a granite plinth.
    for k, y in enumerate(decks):
        for dy in (.55, .75):
            yy = y + (1.1 if k == 3 else 1.0) - dy
            if k == 0:
                b.solid((-W - .04, yy, -D - .04), (bx0 - .3, yy + .06, -D), "gold")
            else:
                b.solid((-W - .04, yy, -D - .04), (W + .04, yy + .06, -D), "gold")
            b.solid((-W - .04, yy, D), (W + .04, yy + .06, D + .04), "gold")
            b.solid((-W - .04, yy, -D), (-W, yy + .06, D), "gold")
            b.solid((W, yy, -D), (W + .04, yy + .06, D), "gold")
    b.solid((-W - .1, 0, -D - .1), (bx0 - .3, .6, -D), "granite")
    b.solid((-W - .1, 0, D), (W + .1, .6, D + .1), "granite")
    for sx, sz in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
        # (Slender, and outside the walls: the turning aisles' corners stay clear for a car.)
        x0, x1 = (-W - .3, -W + .3) if sx < 0 else (W - .3, W + .3)
        z0, z1 = (-D - .3, -D + .3) if sz < 0 else (D - .3, D + .3)
        for step, (inset, top) in enumerate(((0, roof + 2.0), (.1, roof + 2.8), (.2, roof + 3.4))):
            b.solid((x0 + inset, 0 if step == 0 else roof + 2.0 + (step - 1) * .8, z0 + inset), (x1 - inset, top, z1 - inset), "stone")
            b.solid((x0 + inset - .05, top - .12, z0 + inset - .05), (x1 - inset + .05, top, z1 - inset + .05), "gold")
        fz = z0 - .02 if sz < 0 else z1
        for i in range(3):
            x = x0 + .12 + i * .18
            b.solid((x - .06, roof - 2.0, min(fz, fz + .1)), (x + .06, roof + 1.9, max(fz, fz + .1)), "gold")
    # The sign tower on the north-west corner: a stepped limestone pylon carrying the blue P.
    tx0, tx1 = -W + 1.4, -W + 4.4
    b.solid((tx0, 0, -D - .9), (tx1, roof + 4.2, -D), "stone")
    b.solid((tx0 + .3, roof + 4.2, -D - .7), (tx1 - .3, roof + 5.2, -D - .1), "stone")
    b.solid((tx0 + .6, roof + 5.2, -D - .55), (tx1 - .6, roof + 5.9, -D - .25), "gold")
    b.solid((tx0 + .2, roof - 1.2, -D - .95), (tx1 - .2, roof + 1.8, -D - .9), "sign")
    px = (tx0 + tx1) / 2 - .7
    # (Drawn mirrored in x: from the front, which faces -Z, the model's +X is on the viewer's left.)
    for lo, hi in (((px + 1.05, roof - .9), (px + 1.4, roof + 1.5)), ((px + .3, roof + 1.15), (px + 1.05, roof + 1.5)),
                   ((px + .3, roof + .4), (px + 1.05, roof + .75)), ((px, roof + .4), (px + .3, roof + 1.5))):
        b.solid((lo[0], lo[1], -D - 1.0), (hi[0], hi[1], -D - .95), "line")
    for i in range(4):                                                    # gold fins down the tower's face
        x = tx0 + .45 + i * .7
        b.solid((x - .06, 1.2, -D - .98), (x + .06, roof - 1.5, -D - .9), "gold")
    # Over the entrance: a height bar; lamps under every deck.
    b.solid((bx0, decks[0] + 2.8, -D - .5), (W - .6, decks[0] + 3.0, -D - .3), "hazard")
    for k in (1, 2, 3):
        for x in (-12.0, -2.0, 8.0):
            for z in (-12.0, 0.0, 12.0):
                # (None hanging in a ramp's hole: it would float in the lane, a bar across the ramp.)
                if any(hx0 - 1 < x < hx1 + 1 and hz0 - 1 < z < hz1 + 1 for hx0, hx1, hz0, hz1 in holes[k]):
                    continue
                b.solid((x - .8, decks[k] - slab - .06, z - .1), (x + .8, decks[k] - slab, z + .1), "lamp")
    # ---- painted bays on the west side of every level (on the roof: east of the mansion)
    def bays(y, x0, x1, z0, z1, width=2.6, paint="line"):
        z = z0
        while z <= z1 + 1e-3:
            b.solid((x0, y, z - .06), (x1, y + .01, z + .06), paint)
            z += width
    for k in (0, 1, 2):
        bays(decks[k], -W + wall, -W + 5.3, -D + 1.5, D - 1.5)
        bays(decks[k], -6.4, -1.4, -D + 1.5, D - 1.5)
    bays(roof, -1.0, 4.4, MANSION_Z[0] + 1, D - 1.5)
    bays(roof, -W + wall, -W + 5.3, -D + 1.5, MANSION_Z[0] - 1.5)
    # ---- the valet (docs/storage.md): a yellow hatched bay just inside the entrance, where a car
    # is left to be kept or brought round, and a booth beside it with a counter window
    vx0, vx1, vz0, vz1 = GARAGE_VALET_BAY
    y = decks[0]
    for x in (vx0, vx1):
        b.solid((x - .1, y, vz0), (x + .1, y + .012, vz1), "yellow")
    for z in (vz0, vz1):
        b.solid((vx0, y, z - .1), (vx1, y + .012, z + .1), "yellow")
    t = vx0 + .6
    while t < vx1 - .3:   # the hatching, corner to corner
        b.solid((t - .07, y, vz0 + .2), (t + .07, y + .01, vz1 - .2), "hazard")
        t += 1.4
    bx0_, bx1_, bz0_, bz1_ = GARAGE_VALET_BOOTH
    b.solid((bx0_, y, bz0_), (bx1_, y + 1.0, bz1_), "bronze")                      # the counter's base
    b.solid((bx0_ - .05, y + 1.0, bz1_ - .1), (bx1_ + .05, y + 1.08, bz1_ + .35), "gold")   # the counter top, out over the front
    b.solid((bx0_, y + 1.0, bz0_), (bx1_, y + 2.5, bz0_ + .15), "stone")            # back wall
    for x in (bx0_, bx1_ - .15):
        b.solid((x, y + 1.0, bz0_), (x + .15, y + 2.5, bz1_), "stone")             # side walls
    b.solid((bx0_ + .15, y + 1.08, bz1_ - .08), (bx1_ - .15, y + 2.3, bz1_ - .04), "glass")   # the window
    b.solid((bx0_ - .2, y + 2.5, bz0_ - .1), (bx1_ + .2, y + 2.7, bz1_ + .4), "granite")      # the roof
    b.solid((bx0_ + .4, y + 2.7, bz1_ + .3), (bx1_ - .4, y + 3.1, bz1_ + .4), "sign")         # a blue sign board over it
    for x in (bx0_ + .6, bx1_ - .9):
        b.solid((x, y + 2.84, bz1_ + .4), (x + .3, y + 2.96, bz1_ + .42), "gold")             # (the board's gold flashes)
    # The mansion's own bay: gold lines and a gold bollard at each front corner.
    px0, px1, pz0, pz1 = PRIVATE_BAY
    for x in (px0, px1):
        b.solid((x - .08, roof, pz0), (x + .08, roof + .015, pz1), "gold")
    b.solid((px0, roof, pz0 - .08), (px1, roof + .015, pz0 + .08), "gold")
    for x in (px0, px1):
        b.solid((x - .15, roof, pz0 - .15), (x + .15, roof + .9, pz0 + .15), "gold")
    # ---- the mansion: three storeys of white render on the roof's west side
    mx0, mx1 = MANSION_X
    mz0, mz1 = MANSION_Z
    st, mw = MANSION_STOREY, .25
    top = roof + 3 * st
    win = lambda a0, a1, k, low=.9, high=2.6: (a0, a1, roof + k * st + low, roof + k * st + high)
    front = [(MANSION_DOOR_X[0], MANSION_DOOR_X[1], roof, roof + 2.4), win(-16.6, -13.8, 0, .4), win(-7.6, -5.1, 0, .4)]
    front += [win(a, a + 2.6, k) for k in (1, 2) for a in (-16.4, -12.0, -7.6)]
    back = [win(a, a + 2.4, k) for k in (0, 1, 2) for a in (-16.0, -11.0)]
    sides = [win(a, a + 2.4, k) for k in (0, 1, 2) for a in (-.5, 5.5)]
    # The east face, over the roof's parking: windows too, clear of the stairs climbing inside it (z 9 - 13.5).
    east = [win(a, a + 2.4, k) for k in (0, 1, 2) for a in (-1.6, 2.8)]   # (between the piers at z 1.5 and 6)
    wall_with_openings(b, 'x', mz0, (mx0, mx1), top, mw, front, "stone", "inside", -1, base=roof)
    wall_with_openings(b, 'x', mz1, (mx0, mx1), top, mw, back, "stone", "inside", +1, base=roof)
    wall_with_openings(b, 'z', mx0, (mz0 + mw, mz1 - mw), top, mw, sides, "stone", "inside", -1, base=roof)
    wall_with_openings(b, 'z', mx1, (mz0 + mw, mz1 - mw), top, mw, east, "stone", "inside", +1, base=roof)
    for a0, a1, y0, y1 in east:                                                                     # gold sills, bronze under each
        b.solid((mx1, y0 - .1, a0 - .1), (mx1 + .14, y0, a1 + .1), "gold")
        if y0 > roof + 1:
            b.solid((mx1 + .01, y0 - .75, a0), (mx1 + .06, y0 - .1, a1), "bronze")
    # Tinted glass in the upper windows and the back and side ones (the ground floor's front stays open).
    for openings, axis, fixed, inward in ((front[3:], 'x', mz0, 1), (back, 'x', mz1, -1), (sides, 'z', mx0, 1), (east, 'z', mx1, -1)):
        for a0, a1, y0, y1 in openings:
            mid = fixed + inward * mw * .5
            lo = (a0, y0, mid - .02) if axis == 'x' else (mid - .02, y0, a0)
            hi = (a1, y1, mid + .02) if axis == 'x' else (mid + .02, y1, a1)
            b.solid(lo, hi, "glass")
    ix0, ix1, iz0, iz1 = mx0 + mw, mx1 - mw, mz0 + mw, mz1 - mw
    b.box((ix0, roof, iz0), (ix1, roof + .02, iz1), {'+y': "marble"})
    # Stairs up the east wall: 16 risers of 0.2 m, 0.28 m treads; flight 1 climbs north, flight 2 south.
    steps, tread, sz0 = 16, .28, 9.0
    lanes = ((ix1 - 1.4, ix1), (ix1 - 2.9, ix1 - 1.5))
    for floor, (lx0, lx1) in enumerate(lanes):
        base = roof + floor * st
        stair_flight(b, lx0, lx1, sz0, base, st, steps, floor % 2, "parquet", "dark", wall=floor == 0)
    for floor in (1, 2):
        lx0, lx1 = lanes[floor - 1]
        y = roof + floor * st
        slab_with_holes(b, ix0, ix1, iz0, iz1, y - .2, .2, [(lx0, lx1, sz0, sz0 + steps * tread)], "parquet", "inside")
    # ---- Art Deco dress: the roof and its parapet, piers, chevron spandrels, the entrance, the crown
    b.box((mx0 - .1, top - .2, mz0 - .1), (mx1 + .1, top, mz1 + .1), {'+y': "stone", '-y': "inside", '+x': "stone", '-x': "stone", '+z': "stone", '-z': "stone"})
    for lo, hi in (((mx0 - .1, top, mz0 - .1), (mx1 + .1, top + .9, mz0 + .15)), ((mx0 - .1, top, mz1 - .15), (mx1 + .1, top + .9, mz1 + .1)),
                   ((mx0 - .1, top, mz0 - .1), (mx0 + .15, top + .9, mz1 + .1)), ((mx1 - .15, top, mz0 - .1), (mx1 + .1, top + .9, mz1 + .1))):
        b.solid(lo, hi, "stone")
    b.solid((mx0 - .2, top + .9, mz0 - .2), (mx1 + .2, top + 1.02, mz0 + .15), "gold")            # gold coping, front
    b.solid((mx0 - .15, roof, mz0 - .15), (MANSION_DOOR_X[0] - .45, roof + .5, mz0), "granite")  # granite plinth (broken at the door)
    b.solid((MANSION_DOOR_X[1] + .45, roof, mz0 - .15), (mx1 + .15, roof + .5, mz0), "granite")
    b.solid((mx0 - .15, roof, mz0), (mx0, roof + .5, mz1 + .15), "granite")
    b.solid((mx1, roof, mz0), (mx1 + .15, roof + .5, mz1 + .15), "granite")
    b.solid((mx0 - .15, roof, mz1), (mx1 + .15, roof + .5, mz1 + .15), "granite")
    # Piers between the front's window bays, standing proud and rising past the parapet with gold caps.
    for x in (mx0, -13.7, -9.2, -5.0, mx1 - .5):
        b.solid((x, roof + .5, mz0 - .3), (x + .5, top + 1.8, mz0), "stone")
        b.solid((x - .05, top + 1.8, mz0 - .35), (x + .55, top + 2.0, mz0 + .05), "gold")
    for z in (mz0 + 4.5, mz0 + 9.0, mz0 + 13.5):                                                  # and down the sides
        for x0, x1 in ((mx0 - .3, mx0), (mx1, mx1 + .3)):
            b.solid((x0, roof + .5, z), (x1, top + 1.4, z + .5), "stone")
            b.solid((x0 - .05, top + 1.4, z - .05), (x1 + .05, top + 1.55, z + .55), "gold")
    # Bronze chevron spandrels between one floor's windows and the next; gold sills.
    for k in (1, 2):
        for a0 in (-16.4, -12.0, -7.6):
            b.solid((a0, roof + k * st - .6, mz0 - .06), (a0 + 2.6, roof + k * st + .85, mz0 - .01), "bronze")
            b.solid((a0 - .1, roof + k * st + .82, mz0 - .14), (a0 + 2.7, roof + k * st + .9, mz0), "gold")
    for a0 in (-16.4, -12.0, -7.6):
        b.solid((a0, top - .6, mz0 - .06), (a0 + 2.6, top - .2, mz0 - .01), "bronze")
    # The entrance: a gold surround, a sunburst fan over the door, a bronze marquee.
    d0, d1 = MANSION_DOOR_X
    dc = (d0 + d1) / 2
    b.solid((d0 - .45, roof, mz0 - .3), (d0, roof + 2.9, mz0), "gold")
    b.solid((d1, roof, mz0 - .3), (d1 + .45, roof + 2.9, mz0), "gold")
    b.solid((d0 - .45, roof + 2.6, mz0 - .3), (d1 + .45, roof + 2.9, mz0), "gold")
    zf = mz0 - .32
    for k in range(9):
        a0, a1 = math.pi * (k + .15) / 9, math.pi * (k + .85) / 9
        p = [(dc, roof + 2.9, zf), (dc, roof + 2.9, zf), (dc - math.cos(a1) * 1.6, roof + 2.9 + math.sin(a1) * 1.2, zf),
             (dc - math.cos(a0) * 1.6, roof + 2.9 + math.sin(a0) * 1.2, zf)]
        b.raw("gold", p, (0, 0, -1), [(0, 0), (0, 0), (1, 1), (0, 1)])
    b.solid((d0 - 1.2, roof + 2.95, mz0 - 1.8), (d1 + 1.2, roof + 3.15, mz0), "bronze")             # the marquee
    b.solid((d0 - 1.25, roof + 2.85, mz0 - 1.85), (d1 + 1.25, roof + 2.95, mz0 - 1.75), "gold")
    for x in (d0 - 1.15, d1 + 1.0):
        b.solid((x, roof, mz0 - 1.8), (x + .15, roof + 2.95, mz0 - 1.65), "gold")
    # The crown: a stepped tower over the entrance bay, gold fins up each step, a gold spire.
    cz0 = mz0 - .1
    y = top
    for (hx, depth), height in (((3.2, 4.0), 2.7), ((2.4, 3.0), 1.4), ((1.6, 2.0), 1.1)):
        b.box((dc - hx, y, cz0), (dc + hx, y + height, cz0 + depth), {s: "stone" for s in ALL_SIDES})
        for i in range(5):
            x = dc - hx + 2 * hx * (i + .5) / 5
            b.solid((x - .07, y + .2, cz0 - .12), (x + .07, y + height + .25, cz0), "gold")
        b.solid((dc - hx - .08, y + height - .18, cz0 - .08), (dc + hx + .08, y + height, cz0 + depth + .08), "gold")
        y += height
    b.ring("gold", dc, cz0 + 1.0, .45, .05, y, y + 3.2, 8)
    b.ring("gold", dc, cz0 + 1.0, .7, .7, y, y + .3, 12, top_cap=True)
    for x in (-17.6, -5.0):                                                                         # bay trees in gold urns
        b.solid((x - .4, roof, mz0 - 1.4), (x + .4, roof + .7, mz0 - .6), "gold")
        b.solid((x - .55, roof + .7, mz0 - 1.55), (x + .55, roof + 2.2, mz0 - .45), "green")
    # Ground floor: a velvet sofa round a rug and a coffee table, a kitchen bar along the back.
    f0 = roof + .02
    b.solid((-17.4, f0, 1.0), (-13.6, f0 + .45, 2.0), "velvet")
    b.solid((-17.4, f0, 2.0), (-13.6, f0 + .95, 2.3), "velvet")
    b.solid((-17.0, f0, -1.4), (-14.0, f0 + .01, .8), "rug")
    b.solid((-16.2, f0, -.8), (-14.8, f0 + .4, .2), "dark")
    b.solid((-15.0, f0, 13.2), (-7.0, f0 + 1.0, 14.6), "marble")
    # First floor: the dining table and chairs.
    f1 = roof + st
    b.solid((-15.5, f1, 4.0), (-10.5, f1 + .76, 6.0), "parquet")
    for x in (-15.0, -13.0, -11.0):
        for z in (3.2, 6.4):
            b.solid((x - .25, f1, z - .25), (x + .25, f1 + .45, z + .25), "dark")
    # Second floor: the master bedroom - a bed with a gold headboard.
    f2 = roof + 2 * st
    b.solid((-15.2, f2, 9.6), (-12.8, f2 + .55, 12.0), "linen")
    b.solid((-15.3, f2, 12.0), (-12.7, f2 + 1.4, 12.2), "gold")
    b.solid((-15.0, f2 + .55, 11.3), (-13.0, f2 + .7, 11.9), "linen")
    b.solid((-12.4, f2, 11.4), (-11.8, f2 + .5, 12.0), "dark")
    return b


def ballpark(team):
    """A high-school ballpark for one of La Verda Basballigo's clubs (world::ballpark), in its
    colours. Front -Z: the car park with two bus bays and the gate; home plate toward the front,
    centre field toward +Z (first base on the right seen from behind the plate, at -X). A grass
    field with a dirt infield, base paths, a raised mound, bases and the plate; an 88 m outfield
    fence padded in the team's colour with a yellow cap, foul poles, a backstop; dugouts either
    side of the plate (home on the first-base side); a covered grandstand behind the plate and the
    backstop (two wings of stepped seats, home and visitors, a roof on steel posts, the press box); the home team's locker room behind its stand
    (enterable: lockers in the club's colours, benches, a crest, the showers); a scoreboard beyond
    centre field and four light towers."""
    primary, secondary = BALL_TEAMS[team]
    b = Builder()
    b.material("grass", stripes((74, 140, 58), (66, 128, 52), 16, 301 + team), 4, 4)
    b.material("dirt", flat((164, 116, 74), 8), 2, 2)
    b.material("chalk", flat((246, 246, 240), 1), 1, 1)
    b.material("pad", flat(primary, 4), 1, 1)
    b.material("trim", flat(secondary, 3), 1, 1)
    b.material("yellow", flat((236, 200, 40), 2), 1, 1)
    b.material("mesh", stripes((70, 74, 78), (40, 42, 46), 4, 307), .5, .5)
    b.material("steel", flat((150, 156, 162), 3), 2, 2)
    b.material("alu", stripes((196, 200, 206), (170, 176, 182), 6, 311), 1, 1)
    b.material("concrete", flat((178, 174, 166), 6), 3, 3)
    b.material("block", brick((196, 190, 178), (160, 156, 148), 313), 2, 2)
    b.material("asphalt", asphalt(), 4, 4)
    b.material("dark", flat((30, 32, 34), 2), 1, 1)
    b.material("lamp", flat((250, 246, 220), 1), 1, 1)
    b.material("tile", checker((222, 228, 232), (196, 204, 210), 4, 317), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("inside", flat((232, 228, 216), 3), 3, 3)
    pz = BALL_PLATE_Z
    # ---- the ground: the pad, the outfield grass, the car park
    b.box((-68, -.3, -76), (68, .02, 64), {'+y': "grass", '+x': "concrete", '-x': "concrete", '+z': "concrete", '-z': "concrete"})
    b.box((-30, .02, -76), (30, .05, -52), {'+y': "asphalt"})
    for x in (-16.0, 16.0):                                                       # the bus bays, in the team's colour
        for dx in (-2.0, 2.0):
            b.solid((x + dx - .08, .05, -74), (x + dx + .08, .06, -62), "trim")
    # ---- the frame of the diamond: from the plate, t metres down a base line (side -1 first base,
    # +1 third) and d metres out from it into foul ground.
    S = math.sqrt(.5)
    # The ground's layers, far enough apart not to flicker: the pad's grass, the dirt, the infield
    # grass, the circle round the plate, then the chalk over everything.
    DIRT_Y, GRASS_Y, CIRCLE_Y, LINE_Y, LINE_W = .06, .09, .10, .13, .12

    def at(side, t, d):
        return (side * S * t + side * S * d, pz + S * t - S * d)

    def flat_quad(material, pts, y):
        """A flat quad on (or above) the ground, turned to face up."""
        q = [(x, y, z) for x, z in pts]
        e1, e2 = (q[1][0] - q[0][0], q[1][2] - q[0][2]), (q[2][0] - q[0][0], q[2][2] - q[0][2])
        if e1[1] * e2[0] - e1[0] * e2[1] < 0:
            q = [q[0], q[3], q[2], q[1]]
        tu, tv = b.materials[material][1], b.materials[material][2]
        b.raw(material, q, (0, 1, 0), [(x / tu, z / tv) for x, _, z in q])

    def wall(material, a, c, y0, y1, out):
        """A vertical quad from ground point a to c, facing `out`."""
        dx, dz = c[0] - a[0], c[1] - a[1]
        q = [(a[0], y0, a[1]), (c[0], y0, c[1]), (c[0], y1, c[1]), (a[0], y1, a[1])]
        if -dz * out[0] + dx * out[1] < 0:
            q = [q[1], q[0], q[3], q[2]]
        n = math.hypot(*out)
        length = math.hypot(dx, dz)
        tu, tv = b.materials[material][1], b.materials[material][2]
        b.raw(material, q, (out[0] / n, 0, out[1] / n), [(0, y0 / tv), (length / tu, y0 / tv), (length / tu, y1 / tv), (0, y1 / tv)])

    def obox(side, t0, t1, d0, d1, y0, y1, faces):
        """A box along a base line. Faces: top, bottom, field (the d0 side), back (d1), home (t0), far (t1)."""
        q = [at(side, t, d) for t, d in ((t0, d0), (t1, d0), (t1, d1), (t0, d1))]
        ux, uz, nx, nz = side * S, S, side * S, -S
        if 'top' in faces:
            flat_quad(faces['top'], q, y1)
        if 'bottom' in faces:
            pts = [(x, y0, z) for x, z in q]
            e1, e2 = (pts[1][0] - pts[0][0], pts[1][2] - pts[0][2]), (pts[2][0] - pts[0][0], pts[2][2] - pts[0][2])
            if e1[1] * e2[0] - e1[0] * e2[1] > 0:
                pts = [pts[0], pts[3], pts[2], pts[1]]
            b.raw(faces['bottom'], pts, (0, -1, 0), [(0, 0), (1, 0), (1, 1), (0, 1)])
        if 'field' in faces:
            wall(faces['field'], q[0], q[1], y0, y1, (-nx, -nz))
        if 'back' in faces:
            wall(faces['back'], q[3], q[2], y0, y1, (nx, nz))
        if 'home' in faces:
            wall(faces['home'], q[0], q[3], y0, y1, (-ux, -uz))
        if 'far' in faces:
            wall(faces['far'], q[1], q[2], y0, y1, (ux, uz))

    def osolid(side, t0, t1, d0, d1, y0, y1, material):
        obox(side, t0, t1, d0, d1, y0, y1, {f: material for f in ('top', 'bottom', 'field', 'back', 'home', 'far')})

    def stripe(a, c, w=.08, y=.05, material="chalk"):
        dx, dz = c[0] - a[0], c[1] - a[1]
        length = math.hypot(dx, dz)
        px, qz = -dz / length * w / 2, dx / length * w / 2
        flat_quad(material, [(a[0] + px, a[1] + qz), (c[0] + px, c[1] + qz), (c[0] - px, c[1] - qz), (a[0] - px, a[1] - qz)], y)

    def disc(material, cx, cz, r, y, steps=28):
        for k in range(steps):
            t0, t1 = 2 * math.pi * k / steps, 2 * math.pi * (k + 1) / steps
            q = [(cx, y, cz), (cx, y, cz), (cx + r * math.sin(t0), y, cz + r * math.cos(t0)), (cx + r * math.sin(t1), y, cz + r * math.cos(t1))]
            b.raw(material, q, (0, 1, 0), [(0, 0), (0, 0), (0, 1), (1, 1)])

    def circle_line(cx, cz, r, y=LINE_Y, steps=24):
        for k in range(steps):
            t0, t1 = 2 * math.pi * k / steps, 2 * math.pi * (k + 1) / steps
            stripe((cx + r * math.sin(t0), cz + r * math.cos(t0)), (cx + r * math.sin(t1), cz + r * math.cos(t1)), LINE_W, y)

    def fan(material, cx, cz, r, a0, a1, y, steps=18):
        for k in range(steps):
            t0, t1 = a0 + (a1 - a0) * k / steps, a0 + (a1 - a0) * (k + 1) / steps
            q = [(cx, y, cz), (cx, y, cz), (cx + r * math.sin(t0), y, cz + r * math.cos(t0)), (cx + r * math.sin(t1), y, cz + r * math.cos(t1))]
            b.raw(material, q, (0, 1, 0), [(0, 0), (0, 0), (0, 1), (1, 1)])

    # ---- the infield, to the rule book: 90 ft base paths, the rubber 60 ft 6 in from the plate,
    # the skin's grass line 95 ft round the mound, a 13 ft circle round the plate.
    mound_z = pz + 18.44
    skin = 28.96
    t_hit = 18.44 * S + math.sqrt((18.44 * S) ** 2 - 18.44 ** 2 + skin * skin)    # where the arc meets the lines
    hit = {side: at(side, t_hit, 0) for side in (-1, 1)}
    a_hit = math.atan2(hit[1][0], hit[1][1] - mound_z)
    fan("dirt", 0, mound_z, skin, -a_hit, a_hit, DIRT_Y, 40)
    for side in (-1, 1):                                                          # the skin back to the plate
        flat_quad("dirt", [(0, pz), hit[side], (0, mound_z), (0, mound_z)], DIRT_Y)
        flat_quad("dirt", [at(side, 0, 0), at(side, t_hit, 0), at(side, t_hit, .95), at(side, 0, .95)], DIRT_Y)   # the path's foul half
    d = 27.43 * S
    g = .95 * math.sqrt(2)                                                        # the infield grass, inside the paths
    flat_quad("grass", [(0, pz + g), (-d + g, pz + d), (0, pz + 2 * d - g), (d - g, pz + d)], GRASS_Y)
    disc("dirt", 0, pz, 3.96, CIRCLE_Y)                                           # the circle round the plate
    for k in range(10):                                                           # the mound, raised in steps
        r = 2.7 * (1 - k / 10)
        b.ring("dirt", 0, -17.56, r, r, CIRCLE_Y + k * .025, CIRCLE_Y + .025 + k * .025, 16, top_cap=True)
    b.solid((-.3, .35, -17.66), (.3, .37, -17.46), "chalk")                       # the rubber
    for bx, bz in ((-19.4, -16.6), (0, 2.8), (19.4, -16.6)):
        b.solid((bx - .2, DIRT_Y, bz - .2), (bx + .2, .16, bz + .2), "chalk")
    hp = .216                                                                     # home plate: 17 in, its point to the catcher
    flat_quad("chalk", [(-hp, pz + hp), (hp, pz + hp), (hp, pz), (-hp, pz)], LINE_Y + .01)
    flat_quad("chalk", [(-hp, pz), (hp, pz), (0, pz - hp), (0, pz - hp)], LINE_Y + .01)
    for side in (-1, 1):                                                          # the batter's boxes: 4 x 6 ft, 6 in off the plate
        x0, x1 = side * (hp + .152), side * (hp + .152 + 1.22)
        z0, z1 = pz - .915, pz + .915
        for a, c in (((x0, z0), (x1, z0)), ((x1, z0), (x1, z1)), ((x1, z1), (x0, z1)), ((x0, z1), (x0, z0))):
            stripe(a, c, LINE_W, LINE_Y)
        stripe((side * .546, z0), (side * .546, z0 - 2.44), LINE_W, LINE_Y)          # the catcher's box
    stripe((-.546, pz - 3.355), (.546, pz - 3.355), LINE_W, LINE_Y)
    stripe(at(-1, 13.7, .91), at(-1, 27.43, .91), LINE_W, LINE_Y)                     # the running lane to first
    stripe(at(-1, 13.7, 0), at(-1, 13.7, .91), LINE_W, LINE_Y)
    for side in (-1, 1):
        q = [at(side, 20.4, 4.57), at(side, 26.5, 4.57), at(side, 26.5, 7.62), at(side, 20.4, 7.62)]   # the coaches' boxes
        for k in range(4):
            stripe(q[k], q[(k + 1) % 4], LINE_W, LINE_Y)
        c = at(side, 5.5, 9.5)                                                    # the on-deck circles, in the club's colour
        disc("pad", c[0], c[1], .76, CIRCLE_Y, 20)
        circle_line(c[0], c[1], .76, LINE_Y, 20)
    for k in range(32):                                                           # the warning track inside the fence
        t0, t1 = -math.pi / 4 + math.pi / 2 * k / 32, -math.pi / 4 + math.pi / 2 * (k + 1) / 32
        flat_quad("dirt", [(r * math.sin(a), pz + r * math.cos(a)) for r, a in ((BALL_FENCE - 4.6, t0), (BALL_FENCE - 4.6, t1), (BALL_FENCE, t1), (BALL_FENCE, t0))], DIRT_Y)
    # Foul lines, out to the fence.
    for side in (-1, 1):
        L = BALL_FENCE
        dx, dz = side * math.sin(math.pi / 4), math.cos(math.pi / 4)
        w = LINE_W + .03                                                          # (the foul lines a little wider still)
        p = [(-side * w / 2, LINE_Y, pz), (side * w / 2, LINE_Y, pz), (L * dx + side * w / 2, LINE_Y, pz + L * dz), (L * dx - side * w / 2, LINE_Y, pz + L * dz)]
        if side > 0:
            p = [p[1], p[0], p[3], p[2]]
        b.raw("chalk", p, (0, 1, 0), [(0, 0), (1, 0), (1, 1), (0, 1)])
    # ---- the outfield fence: padded panels in the team's colour, a yellow cap; foul poles
    seg = 24
    for k in range(seg):
        t0, t1 = -math.pi / 4 + math.pi / 2 * k / seg, -math.pi / 4 + math.pi / 2 * (k + 1) / seg
        p0 = (BALL_FENCE * math.sin(t0), pz + BALL_FENCE * math.cos(t0))
        p1 = (BALL_FENCE * math.sin(t1), pz + BALL_FENCE * math.cos(t1))
        nx, nz = -(p0[0] + p1[0]) / 2, -((p0[1] + p1[1]) / 2 - pz)
        n = math.hypot(nx, nz)
        nx, nz = nx / n, nz / n
        quad = [(p1[0], 0, p1[1]), (p0[0], 0, p0[1]), (p0[0], 2.4, p0[1]), (p1[0], 2.4, p1[1])]
        b.raw("pad", quad, (nx, 0, nz), [(0, 0), (1, 0), (1, 1), (0, 1)])
        back = [(p0[0], 0, p0[1]), (p1[0], 0, p1[1]), (p1[0], 2.4, p1[1]), (p0[0], 2.4, p0[1])]
        b.raw("dark", back, (-nx, 0, -nz), [(0, 0), (1, 0), (1, 1), (0, 1)])
        cap = [(p0[0], 2.4, p0[1]), (p1[0], 2.4, p1[1]), (p1[0] - nx * .25, 2.4, p1[1] - nz * .25), (p0[0] - nx * .25, 2.4, p0[1] - nz * .25)]
        b.raw("yellow", cap, (0, 1, 0), [(0, 0), (1, 0), (1, 1), (0, 1)])
    for side in (-1, 1):
        x, z = side * BALL_FENCE * math.sin(math.pi / 4), pz + BALL_FENCE * math.cos(math.pi / 4)
        b.solid((x - .15, 0, z - .15), (x + .15, 12, z + .15), "yellow")
    # ---- the backstop behind the plate, angled in toward the lines: a padded wall waist high and a
    # see-through net above it (thin posts, a few light cables and a top rail - the grandstand
    # behind watches through it)
    runs = (((-8.0, pz - 12), (8.0, pz - 12)), ((-8.0, pz - 12), (-12.5, pz - 6.5)), ((8.0, pz - 12), (12.5, pz - 6.5)))
    for a, c in runs:
        mx, mz = (a[0] + c[0]) / 2, (a[1] + c[1]) / 2
        for out in ((-mx, pz - mz), (mx, mz - pz)):
            wall("pad", a, c, 0, 1.0, out)
        length = math.hypot(c[0] - a[0], c[1] - a[1])
        posts = max(1, round(length / 4))
        for k in range(posts + 1):
            x, z = a[0] + (c[0] - a[0]) * k / posts, a[1] + (c[1] - a[1]) * k / posts
            b.solid((x - .05, 0, z - .05), (x + .05, 6.0, z + .05), "steel")
        for y in (2.4, 3.8, 5.2):                                                 # the net's cables, thin and pale
            for out in ((-mx, pz - mz), (mx, mz - pz)):
                wall("steel", a, c, y, y + .03, out)
        for out in ((-mx, pz - mz), (mx, mz - pz)):
            wall("steel", a, c, 5.94, 6.0, out)
    for side in (-1, 1):
        # ---- the dugouts, along the lines in foul ground (the home club's by first): block walls,
        # a roof in the club's colour, the bench and the rail; open to the field.
        D0, D1 = BALL_DUGOUT                                                      # down the line, clear of the grandstand's view
        obox(side, D0, D1, 10.4, 10.6, 0, 2.5, {'field': "block", 'back': "block", 'top': "block"})
        osolid(side, D0 - .2, D0, 8, 10.6, 0, 2.5, "block")
        osolid(side, D1, D1 + .2, 8, 10.6, 0, 2.5, "block")
        obox(side, D0 - .2, D1 + .2, 7.8, 10.6, 2.5, 2.7, {'top': "pad", 'bottom': "concrete", 'field': "trim", 'back': "pad", 'home': "pad", 'far': "pad"})
        osolid(side, D0 + .3, D1 - .3, 9.85, 10.35, 0, .45, "wood")
        osolid(side, D0, D1, 7.85, 8.0, 0, .9, "pad")
        # ---- the bullpen down the line: a mound and a plate 60 ft 6 in apart, and a bench
        obox(side, 30.5, 52.5, 4.6, 8.2, .025, DIRT_Y, {'top': "dirt"})
        c = at(side, 50.5, 6.4)
        for k in range(5):
            r = 1.6 * (1 - k / 5)
            b.ring("dirt", c[0], c[1], r, r, DIRT_Y + k * .04, DIRT_Y + .04 + k * .04, 14, top_cap=True)
        p = at(side, 50.5 - 18.44, 6.4)
        disc("chalk", p[0], p[1], .2, LINE_Y, 5)
        osolid(side, 53.5, 58, 8.6, 9.1, 0, .45, "wood")
    # ---- the home team's locker room (Vestejo): block walls, a door to the car park, lockers inside
    lx0, lx1, lz0, lz1 = BALL_LOCKER
    h = 3.4
    wall_with_openings(b, 'x', lz0, (lx0, lx1), h, .25, [(-37.7, -36.3, 0, 2.3)], "block", "inside", -1)
    wall_with_openings(b, 'x', lz1, (lx0, lx1), h, .25, [], "block", "inside", +1)
    wall_with_openings(b, 'z', lx0, (lz0 + .25, lz1 - .25), h, .25, [(-60.0, -58.4, 1.4, 2.4)], "block", "inside", -1)
    wall_with_openings(b, 'z', lx1, (lz0 + .25, lz1 - .25), h, .25, [(-60.0, -58.4, 1.4, 2.4)], "block", "inside", +1)
    b.box((lx0 - .2, h, lz0 - .2), (lx1 + .2, h + .3, lz1 + .2), {'+y': "concrete", '-y': "inside", '+x': "pad", '-x': "pad", '+z': "pad", '-z': "pad"})
    b.box((lx0 + .25, .0, lz0 + .25), (lx1 - .25, .04, lz1 - .25), {'+y': "tile"})
    for k in range(10):                                                           # the lockers along the back wall
        x = lx0 + .6 + k * 1.0
        b.solid((x, .04, lz1 - .85), (x + .9, 2.1, lz1 - .25), "pad")
        b.solid((x + .05, 1.9, lz1 - .87), (x + .85, 2.0, lz1 - .85), "trim")
        b.solid((x + .7, 1.0, lz1 - .88), (x + .8, 1.2, lz1 - .85), "steel")
    for z in (-58.6, -55.8):                                                      # benches down the middle
        b.solid((lx0 + 1.2, .04, z), (lx1 - 4.2, .45, z + .45), "wood")
    b.solid((lx1 - 3.6, .04, lz0 + .3), (lx1 - .3, 2.4, lz0 + .32), "tile")       # the showers, tiled, in the corner
    b.solid((lx1 - 3.6, .04, lz0 + .3), (lx1 - 3.56, 2.4, lz0 + 3.4), "tile")
    for x in (lx1 - 2.8, lx1 - 1.4):
        b.solid((x - .05, 2.1, lz0 + 1.2), (x + .05, 2.3, lz0 + 1.4), "steel")
    b.ring("trim", lx0 + 7, lz1 - .2, .9, .9, 2.4, 2.45, 16)                       # the crest over the lockers
    b.solid((lx0 + 6.2, 2.1, lz1 - .3), (lx0 + 7.8, 2.9, lz1 - .26), "pad")
    # ---- the grandstand behind the plate, behind the backstop netting: two wings of stepped
    # aluminium seats (the home crowd on the first-base side, -X; the visitors on the third-base
    # side), a concrete aisle up the middle and one at each end, a low wall in front with a way in,
    # a rail along the back, a roof on steel posts over it all, and the press box at the top of the
    # middle aisle. Solid underneath: walk up the rows.
    gz, wx0, wx1, ex, rise, depth, rows = BALL_GRANDSTAND
    back = gz - rows * depth
    for k in range(rows):
        z1, z0 = gz - k * depth, gz - (k + 1) * depth
        y = (k + 1) * rise
        front = "trim" if k == 0 else "concrete"
        b.box((-wx0, 0, z0), (wx0, y, z1), {'+y': "concrete", '+z': front})                          # the middle aisle
        for sx in (-1, 1):
            lo, hi = sorted((sx * wx0, sx * wx1))
            b.box((lo, 0, z0), (hi, y, z1), {'+y': "alu", '+z': front})                               # a wing's seats
            lo, hi = sorted((sx * wx1, sx * ex))
            b.box((lo, 0, z0), (hi, y, z1), {'+y': "concrete", '+z': front, ('+x' if sx > 0 else '-x'): "concrete"})   # the end aisle
    b.box((-ex, 0, back - .15), (ex, rows * rise + 1.1, back), {'+z': "pad", '-z': "block", '+y': "trim", '+x': "block", '-x': "block"})
    for sx in (-1, 1):                                                            # the low wall in front, open at the middle aisle
        lo, hi = sorted((sx * 1.2, sx * ex))
        b.solid((lo, 0, gz), (hi, .95, gz + .15), "pad")
    roof_y = 7.4
    for x in (-ex, -17.0, -8.6, 8.6, 17.0, ex):                                     # the roof's posts, front and back
        for z, y0 in ((gz - .25, rise), (back - .3, 0)):
            b.solid((x - .14, y0, z - .14), (x + .14, roof_y, z + .14), "steel")
    b.box((-ex - 1.5, roof_y, back - 1.2), (ex + 1.5, roof_y + .3, gz + 1.4),
          {'+y': "steel", '-y': "dark", '+z': "trim", '-z': "trim", '+x': "trim", '-x': "trim"})
    pb_y0, pb_y1, pb_z0 = 4 * rise, 6.3, back + 2.9                                  # the press box
    b.box((-4.2, pb_y0, back), (4.2, pb_y1, pb_z0), {'+z': "pad", '+x': "pad", '-x': "pad", '+y': "concrete", '-y': "concrete"})
    b.solid((-3.8, 4.2, pb_z0), (3.8, 5.7, pb_z0 + .04), "dark")                     # its window on the field
    b.solid((-4.4, pb_y1 - .3, back - .05), (4.4, pb_y1, pb_z0 + .3), "trim")
    # ---- the gate (behind the grandstand, on the car park), the scoreboard, light towers
    for x in (-4.0, 4.0):
        b.solid((x - .3, 0, -60.3), (x + .3, 4.2, -59.7), "pad")
    b.solid((-4.3, 4.2, -60.4), (4.3, 5.2, -59.6), "trim")
    b.solid((-6, 0, 59.6), (-5.6, 5, 60), "steel")
    b.solid((5.6, 0, 59.6), (6, 5, 60), "steel")
    b.box((-8, 5, 59.4), (8, 10, 60.2), {'-z': "dark", '+z': "pad", '+x': "pad", '-x': "pad", '+y': "trim", '-y': "pad"})
    b.solid((-8.2, 9.8, 59.3), (8.2, 10.4, 60.3), "trim")
    # (Its face is dark: the game draws the line score on it - Renderer, ParkBoards.)
    for x, z in ((-50, -50), (50, -50), (-62, 36), (62, 36)):
        b.solid((x - .3, 0, z - .3), (x + .3, 18, z + .3), "steel")
        b.box((x - 1.6, 18, z - .4), (x + 1.6, 19.6, z + .4), {'+y': "steel", '-y': "lamp", '+z': "lamp", '-z': "lamp", '+x': "steel", '-x': "steel"})
    return b


RADIO_STYLES = {
    # walls, accent, mast height, porch (timber, country), dishes on the roof
    "popolko": dict(walls=("render", (236, 228, 206)), accent=(16, 128, 70), mast=30.0, porch=False, dishes=1),
    "kantrio": dict(walls=("wood", None), accent=(122, 74, 36), mast=24.0, porch=True, dishes=0),
    "roko": dict(walls=("render", (54, 54, 58)), accent=(176, 30, 34), mast=36.0, porch=False, dishes=2),
    # Luma Disko: white render, hot-pink trim, cyan neon tubes and a mirror ball on the roof.
    "disko": dict(walls=("render", (240, 238, 244)), accent=(226, 38, 146), mast=28.0, porch=False, dishes=1, neon=(46, 228, 238)),
}


def lattice_mast(b, x, z, height, width=1.4):
    """A square lattice transmitter mast in red and white bands, a whip on top and its warning lamp."""
    h = width / 2
    section = 4.0
    y = 0.0
    k = 0
    while y < height - 1e-3:
        top = min(height, y + section)
        paint = "mast_red" if k % 2 == 0 else "mast_white"
        for sx in (-1, 1):
            for sz in (-1, 1):
                b.solid((x + sx * h - .06, y, z + sz * h - .06), (x + sx * h + .06, top, z + sz * h + .06), paint)
        rung = y + 1.0
        while rung < top - .1:
            b.solid((x - h, rung, z - h - .03), (x + h, rung + .06, z - h + .03), paint)
            b.solid((x - h, rung, z + h - .03), (x + h, rung + .06, z + h + .03), paint)
            b.solid((x - h - .03, rung, z - h), (x - h + .03, rung + .06, z + h), paint)
            b.solid((x + h - .03, rung, z - h), (x + h + .03, rung + .06, z + h), paint)
            rung += 1.33
        y = top
        k += 1
    b.solid((x - .08, height, z - .08), (x + .08, height + 4, z + .08), "steel")
    b.solid((x - .2, height + 4, z - .2), (x + .2, height + 4.35, z + .2), "lamp_red")
    for side in (-1, 1):   # the feeder dishes half way up
        b.solid((x + side * (h + .1) - .05, height * .55, z - .5), (x + side * (h + .1) + .05, height * .55 + 1, z + .5), "steel")
    b.solid((x - h - .4, 0, z - h - .4), (x + h + .4, .4, z + h + .4), "concrete")


def radio_station(style):
    """A radio station (modular, one storey, enterable): the studio block - a glass door, a long
    studio window and a red ON AIR lamp at the front (-Z), the sign band in the station's colour,
    the mixing desk and the studio wall inside - beside a lattice transmitter mast in red and
    white. Modules per station: walls and colour, the mast's height, a timber porch (the
    country station) and the satellite dishes on the roof. 12 x 9 m, the mast on the +X side."""
    st = RADIO_STYLES[style]
    b = Builder()
    kind, colour = st["walls"]
    if kind == "wood":
        b.material("walls", wood(), 2, 2)
    else:
        b.material("walls", flat(colour, 4), 3, 3)
    b.material("accent", flat(st["accent"], 3), 3, 1)
    b.material("plaster", flat((214, 210, 200), 3), 3, 3)
    b.material("floor", flat((96, 92, 88), 6), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((120, 124, 130), 3), 3, 3)
    b.material("concrete", flat((150, 148, 142), 6), 3, 3)
    b.material("desk", flat((34, 36, 40), 3), 1, 1)
    b.material("panel", checker((70, 74, 80), (46, 48, 52), 6, 61), 1, 1)
    b.material("lamp_red", flat((235, 40, 40), 0), 1, 1)
    b.material("mast_red", flat((206, 52, 40), 2), 1, 1)
    b.material("mast_white", flat((236, 236, 232), 2), 1, 1)
    b.material("dish", flat((226, 228, 230), 2), 1, 1)
    b.material("timber", wood(), 2, 2)
    w, d, height, t, slab = 6.0, 4.5, 4.0, .25, .2
    front = [(-4.6, -3.2, slab, 2.5), (-2.2, 4.8, 1.0, 2.6)]           # the door, the long studio window
    back = [(-4.0, -2.0, 1.4, 2.5), (2.0, 4.0, 1.4, 2.5)]
    sides = [(-1.5, 1.5, 1.2, 2.5)]
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front, "walls", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, back, "walls", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, sides, "walls", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, sides, "walls", "plaster", +1)
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, height - .2, -d), (w, height, d), {'+y': "roof", '-y': "plaster", '+x': "accent", '-x': "accent", '+z': "accent", '-z': "accent"})
    plinth_skirt(b, w, d, .45, "accent", front_doors=[(-4.6, -3.2)])
    b.solid((-w - .1, height - .85, -d - .15), (w + .1, height - .2, -d), "accent")     # the sign band
    for lo, hi in (((-w, height, -d), (w, height + .4, -d + .15)), ((-w, height, d - .15), (w, height + .4, d)),
                   ((-w, height, -d), (-w + .15, height + .4, d)), ((w - .15, height, -d), (w, height + .4, d))):
        b.solid(lo, hi, "walls")
    # ON AIR over the door.
    b.solid((-4.4, 2.75, -d - .22), (-3.4, 3.05, -d), "lamp_red")
    # Inside: the studio wall with its window, the mixing desk facing the window, speakers.
    b.solid((-w + t, slab, .8), (-1.0, 2.8, .95), "plaster")
    b.solid((1.0, slab, .8), (w - t, 1.0, .95), "plaster")
    b.solid((1.0, 2.4, .8), (w - t, 2.8, .95), "plaster")
    b.solid((-1.4, slab, -1.6), (3.6, .85, -.7), "desk")
    b.solid((-1.3, .85, -1.0), (3.5, .95, -.75), "panel")
    for x in (-1.2, 3.1):
        b.solid((x, .95, -1.0), (x + .4, 1.5, -.7), "desk")
    if st["porch"]:
        # A timber porch along the front, on posts, with a step.
        b.solid((-w - .3, 2.9, -d - 2.2), (w + .3, 3.05, -d), "timber")
        for x in (-w, -1.0, 3.0, w - .2):
            b.solid((x, slab, -d - 2.1), (x + .2, 2.9, -d - 1.9), "timber")
        b.solid((-w - .3, 0, -d - 2.2), (w + .3, slab, -d), "timber")
    for k in range(st["dishes"]):
        cx, cz = -3.6 + k * 2.6, 2.4
        b.solid((cx - .1, height, cz - .1), (cx + .1, height + .9, cz + .1), "steel")
        b.dome("dish", cx, cz, 1.0 if k == 0 else .7, height + .9, courses=4, sides=16, rise=.35)
    if st.get("neon"):
        # Neon tubes: one under the sign band across the front, one round the roof's edge, and a
        # mirror ball on a post on the roof.
        b.material("neon", flat(st["neon"], 0), 1, 1)
        b.material("mirror", checker((214, 218, 226), (150, 156, 170), 8, 73), 1, 1)
        b.solid((-w - .05, height - 1.0, -d - .25), (w + .05, height - .9, -d - .15), "neon")
        for lo, hi in (((-w, height + .4, -d - .05), (w, height + .5, -d + .05)), ((-w, height + .4, d - .05), (w, height + .5, d + .05)),
                       ((-w - .05, height + .4, -d), (-w + .05, height + .5, d)), ((w - .05, height + .4, -d), (w + .05, height + .5, d))):
            b.solid(lo, hi, "neon")
        b.solid((2.9, height, -1.6), (3.1, height + 1.3, -1.4), "steel")
        b.dome("mirror", 3.0, -1.5, .55, height + 1.3, courses=4, sides=12)
        b.dome("mirror", 3.0, -1.5, .55, height + 1.3, courses=4, sides=12, rise=-1.0)
    lattice_mast(b, w + 2.2, 1.5, st["mast"])
    # The guy-line anchors and the fence round the mast's foot.
    b.solid((w + .6, 0, -.1), (w + 3.8, .9, -.04), "steel")
    b.solid((w + .6, 0, 3.04), (w + 3.8, .9, 3.1), "steel")
    b.solid((w + 3.74, 0, -.1), (w + 3.8, .9, 3.1), "steel")
    return b


def verda_flag(w=128, h=64, seed=211):
    """The Verdan flag (game::culture::flag_image): five stripes green-white-green-white-green, a
    white equilateral triangle at the hoist rimmed in green, a green five-pointed star in it."""
    green, white = (0, 153, 0), (246, 246, 240)
    c = Canvas(w, h, color=white, seed=seed)
    band = h / 5
    for k in (0, 2, 4):
        c.rect(0, round(k * band), w, round((k + 1) * band), green)
    tip = h * 3 ** .5 / 2
    def fill(poly, color):
        xs, ys = [p[0] for p in poly], [p[1] for p in poly]
        for y in range(max(0, int(min(ys))), min(h, int(max(ys)) + 1)):
            for x in range(max(0, int(min(xs))), min(w, int(max(xs)) + 1)):
                px, py, inside = x + .5, y + .5, False
                for i in range(len(poly)):
                    (x0, y0), (x1, y1) = poly[i], poly[i - 1]
                    if (y0 > py) != (y1 > py) and px < x0 + (py - y0) * (x1 - x0) / (y1 - y0):
                        inside = not inside
                if inside:
                    c.px[y * w + x] = color
    fill([(0, -2), (tip + 3, h / 2), (0, h + 2)], green)
    fill([(0, 1), (tip - 1, h / 2), (0, h - 1)], white)
    fill(star_points(tip / 3, h / 2, h * .16, h * .065), green)
    c.noise(2)
    return c


def star_points(cx, cy, outer, inner, points=5, turn=-math.pi / 2):
    out = []
    for k in range(points * 2):
        r = outer if k % 2 == 0 else inner
        a = turn + k * math.pi / points
        out.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return out


def facing(corners, normal):
    """Corners in the order that makes them face `normal` (counter-clockwise seen from there)."""
    a, b, c = corners[0], corners[1], corners[2]
    u = [b[i] - a[i] for i in range(3)]
    v = [c[i] - a[i] for i in range(3)]
    n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    return sum(n[i] * normal[i] for i in range(3)) > 0


def panel(b, material, tl, tr, br, bl, normal, both=False):
    """A picture on a flat quad: the whole texture once, its top edge tl-tr (a flag, a mural)."""
    corners, uvs = [tl, tr, br, bl], [(0, 0), (1, 0), (1, 1), (0, 1)]
    if not facing(corners, normal):
        corners, uvs = corners[::-1], uvs[::-1]
    b.raw(material, corners, normal, uvs)
    if both:
        b.raw(material, corners[::-1], tuple(-n for n in normal), uvs[::-1])


def star(b, material, cx, cy, z, outer, inner, outward=-1):
    """A five-pointed star standing on the wall at z (facing -z for outward -1, +z for +1)."""
    pts = star_points(cx, cy, outer, inner, turn=math.pi / 2)
    normal = (0, 0, outward)
    for k in range(10):
        p, q = pts[k], pts[(k + 1) % 10]
        tri = [(cx, cy, z), (p[0], p[1], z), (q[0], q[1], z), (q[0], q[1], z)]
        if not facing(tri, normal):
            tri = [tri[0], tri[2], tri[1], tri[1]]
        b.raw(material, tri, normal, [(.5, .5), (0, 0), (1, 0), (1, 0)])


def blob(b, materials, cx, cz, cy, rx, ry, courses=8, sides=12):
    """An upright ellipsoid in stacked courses (PSX-chunky); materials alternate course by course."""
    for c in range(courses):
        t0, t1 = -math.pi / 2 + math.pi * c / courses, -math.pi / 2 + math.pi * (c + 1) / courses
        b.ring(materials[c % len(materials)], cx, cz, max(.001, rx * math.cos(t0)), max(.001, rx * math.cos(t1)),
               cy + ry * math.sin(t0), cy + ry * math.sin(t1), sides)


def mascot_armadillo(b, cx, cz, y0):
    """Armo, Armilejo's mascot: a big cute armadillo (about 4.5 m) standing upright and facing -Z,
    banded shell, pale belly, big shiny eyes, pointy ears and blushing cheeks, a green bandana, a
    gold star on the chest, an AK at the hip with its muzzle to its right (+X), and a Verdan flag
    on a pole in its left paw (-X), flying out with the hoist at the pole."""
    for name, rgb in (("shell", (168, 132, 100)), ("shell_dark", (120, 90, 66)), ("belly", (236, 214, 184)),
                      ("eye", (250, 250, 250)), ("pupil", (16, 16, 20)), ("nose", (60, 36, 40)),
                      ("blush", (244, 150, 166)), ("bandana", (0, 140, 30)), ("ak_wood", (140, 70, 30)),
                      ("ak_metal", (34, 34, 38))):
        if name not in b.materials:
            b.material(name, flat(rgb, 2), 1, 1)
    if "flag" not in b.materials:
        b.material("flag", verda_flag(), 1, 1)
    for name, rgb in (("gold", (236, 190, 60)), ("steel", (60, 62, 66))):
        if name not in b.materials:
            b.material(name, flat(rgb, 2), 1, 1)
    shell = ["shell", "shell_dark"]
    # Feet, stubby legs, the tail.
    for sx in (-1, 1):
        b.solid((cx + sx * .45 - .3, y0, cz - .75), (cx + sx * .45 + .3, y0 + .28, cz + .25), "shell_dark")
        b.ring("shell", cx + sx * .45, cz, .3, .3, y0 + .25, y0 + .9, 10)
    b.solid((cx - .18, y0, cz + .7), (cx + .18, y0 + .5, cz + 1.6), "shell_dark")
    b.solid((cx - .1, y0, cz + 1.6), (cx + .1, y0 + .3, cz + 2.1), "shell")
    # The body: a banded shell with the pale belly bulging out of the front.
    body_y = y0 + 2.0
    blob(b, shell, cx, cz, body_y, 1.05, 1.25, courses=9)
    blob(b, ["belly"], cx, cz - .45, body_y - .05, .78, 1.0, courses=8)
    star(b, "gold", cx, body_y + .72, cz - 1.07, .2, .08)
    # A green bandana for a neck, then the head.
    b.ring("bandana", cx, cz, .62, .55, body_y + 1.12, body_y + 1.35, 12)
    hy, hz = body_y + 1.85, cz - .15
    blob(b, ["shell", "shell_dark"], cx, hz, hy, .62, .6, courses=6)
    b.solid((cx - .22, hy - .32, hz - 1.15), (cx + .22, hy + .05, hz - .45), "shell")    # snout
    b.solid((cx - .15, hy - .15, hz - 1.25), (cx + .15, hy + .08, hz - 1.13), "nose")
    for sx in (-1, 1):
        ex = cx + sx * .27
        b.solid((ex - .13, hy + .02, hz - .68), (ex + .13, hy + .34, hz - .5), "eye")
        b.solid((ex - .08, hy + .04, hz - .72), (ex + .08, hy + .26, hz - .66), "pupil")
        b.solid((ex - .05 + sx * -.02, hy + .18, hz - .75), (ex + .0 + sx * -.02, hy + .23, hz - .71), "eye")   # the shine
        b.solid((cx + sx * .44 - .08, hy - .2, hz - .58), (cx + sx * .44 + .08, hy - .1, hz - .46), "blush")
        b.solid((cx + sx * .42 - .1, hy + .45, hz - .1), (cx + sx * .42 + .1, hy + 1.1, hz + .06), "shell_dark")  # ears
        b.solid((cx + sx * .42 - .06, hy + .55, hz - .13), (cx + sx * .42 + .06, hy + 1.0, hz - .1), "blush")
    # Arms: the right one (+X) down at the hip on the rifle, the left (-X) raised to hold the flag.
    gy, gz0, gz1 = body_y - .3, cz - 1.45, cz - 1.27     # the rifle's centre height, its depth
    b.solid((cx + .85, gy + .1, cz - .5), (cx + 1.15, body_y + .7, cz - .2), "shell")      # upper arm
    b.solid((cx + .55, gy - .1, cz - 1.3), (cx + 1.15, gy + .2, cz - .5), "shell")        # forearm
    b.solid((cx + .05, gy - .38, gz0 - .06), (cx + .3, gy - .08, gz1 + .1), "belly")       # paw on the grip
    b.solid((cx - .9, gy - .05, cz - .5), (cx - .6, gy + .25, cz - .2), "shell")          # other paw on the handguard side
    b.solid((cx - 1.55, body_y + .5, cz - .75), (cx - .9, body_y + .85, cz - .35), "shell")
    px, pz = cx - 1.45, cz - .55
    b.solid((px - .14, body_y + .45, pz - .16), (px + .14, body_y + .9, pz + .16), "belly")
    # The AK, muzzle to +X: wooden stock, black receiver, curved magazine, wood handguard, barrel.
    b.solid((cx - 1.05, gy - .22, gz0 + .02), (cx - .55, gy + .08, gz1 - .02), "ak_wood")
    b.solid((cx - .55, gy - .1, gz0 + .03), (cx - .2, gy + .1, gz1 - .03), "ak_wood")
    b.solid((cx - .2, gy - .12, gz0), (cx + .9, gy + .14, gz1), "ak_metal")
    b.solid((cx + .05, gy - .4, gz0 + .03), (cx + .22, gy - .12, gz1 - .03), "ak_wood")    # pistol grip
    for k, (x0, y1) in enumerate(((.35, -.12), (.42, -.36), (.52, -.58))):
        b.solid((cx + x0, gy + y1 - .26, gz0 + .03), (cx + x0 + .2, gy + y1, gz1 - .03), "ak_metal")   # the curved magazine
    b.solid((cx + .9, gy - .1, gz0 + .01), (cx + 1.55, gy + .1, gz1 - .01), "ak_wood")    # handguard
    b.solid((cx + .9, gy + .1, gz0 + .05), (cx + 1.5, gy + .17, gz1 - .05), "ak_metal")   # gas tube
    b.solid((cx + 1.55, gy - .03, gz0 + .06), (cx + 2.35, gy + .05, gz1 - .06), "ak_metal")
    b.solid((cx + 2.05, gy + .05, gz0 + .06), (cx + 2.12, gy + .2, gz1 - .06), "ak_metal")   # front sight
    b.solid((cx + 2.3, gy - .05, gz0 + .04), (cx + 2.42, gy + .07, gz1 - .04), "ak_metal")   # muzzle
    # The flag: a pole through the raised paw, the flag flying out to -X (hoist at the pole).
    top = body_y + 2.75
    b.solid((px - .05, y0 + .3, pz - .05), (px + .05, top, pz + .05), "steel")
    b.solid((px - .1, top, pz - .1), (px + .1, top + .18, pz + .1), "gold")
    fw, fh = 2.3, 1.15
    panel(b, "flag", (px - .05, top - .05, pz), (px - .05 - fw, top - .05, pz), (px - .05 - fw, top - .05 - fh, pz),
          (px - .05, top - .05 - fh, pz), (0, 0, -1), both=True)


class Scaled:
    """A Builder seen through a uniform scale about `origin`: draw something at a different size
    (Armo on the roof, and Armo as a plush on the counter, from one drawing)."""
    def __init__(self, b, k, origin=(0, 0, 0)):
        self.b, self.k, self.o = b, k, origin
        self.materials = b.materials

    def p(self, q):
        return tuple(self.o[i] + q[i] * self.k for i in range(3))

    def material(self, *args):
        return self.b.material(*args)

    def solid(self, lo, hi, material):
        self.b.solid(self.p(lo), self.p(hi), material)

    def raw(self, material, corners, normal, uvs):
        self.b.raw(material, [self.p(c) for c in corners], normal, uvs)

    def ring(self, material, cx, cz, r0, r1, y0, y1, sides=16, top_cap=False):
        k, (ox, oy, oz) = self.k, self.o
        self.b.ring(material, ox + cx * k, oz + cz * k, r0 * k, r1 * k, oy + y0 * k, oy + y1 * k, sides, top_cap)


def armo_plush():
    """The Armo plush sold at Armilejo: the mascot as a soft toy (the inventory scales it to
    0.45 m), AK, flag and all."""
    b = Builder()
    mascot_armadillo(b, 0, 0, 0)
    return b


def armo_shirt_folded():
    """An Armo shirt folded on a shelf: Verdan green, Armo's face on the front."""
    b = Builder()
    b.material("shirt", flat((0, 128, 32), 3), 1, 1)
    b.material("shirt_fold", flat((0, 104, 26), 3), 1, 1)
    for name, rgb in (("shell", (176, 138, 104)), ("shell_dark", (112, 82, 60)), ("eye", (250, 250, 250)),
                      ("pupil", (16, 16, 20)), ("blush", (244, 150, 166))):
        b.material(name, flat(rgb, 2), 1, 1)
    b.solid((-.16, 0, -.12), (.16, .035, .12), "shirt")
    b.solid((-.16, .035, .07), (.16, .045, .12), "shirt_fold")          # the collar fold
    y = .045
    b.solid((-.06, y, -.06), (.06, y + .004, .04), "shell")                # Armo's face
    for sx in (-1, 1):
        b.solid((sx * .045 - .012, y, .03), (sx * .045 + .012, y + .006, .075), "shell_dark")   # ears
        b.solid((sx * .025 - .012, y + .004, -.02), (sx * .025 + .012, y + .007, .005), "eye")
        b.solid((sx * .025 - .006, y + .007, -.014), (sx * .025 + .006, y + .009, -.002), "pupil")
        b.solid((sx * .045 - .008, y + .004, -.045), (sx * .045 + .008, y + .006, -.035), "blush")
    b.solid((-.018, y + .004, -.075), (.018, y + .008, -.03), "shell_dark")   # snout
    return b


def gun_shop():
    """Armilejo, Verda's gun shop chain (modular, one storey, enterable), dressed as loudly
    patriotic as a shop can be: green-and-white striped walls, a Verdan flag painted the height of
    each side wall, a deep green front scattered with white stars, flag bunting under the gold sign
    band, striped banners between the windows, a gold star over the door and gold stars along the
    parapet; on the roof Armo the armadillo, the mascot, with an AK and a Verdan flag, a tall pole
    flying a big Verdan flag and two more on the front corners. Inside: the long counter with its glass case, rifles racked on
    the back wall under a great flag, shelves of ammunition along one side and a stand of vests.
    12 x 9 m (front -Z), 12.6 m to the top of the flagpole."""
    b = Builder()
    b.material("render", horizontal_stripes((0, 140, 30), (244, 244, 236), 211), 3, 2.0)
    b.material("front", star_field((0, 110, 28), (246, 246, 240), 212), 1.5, 1.5)
    b.material("flag", verda_flag(), 1, 1)
    b.material("banner", stripes((0, 140, 30), (244, 244, 236), 8, 213), .7, 1)
    b.material("plinth", flat((24, 60, 30), 4), 3, 1)
    b.material("brass", flat((214, 172, 60), 3), 3, 1)
    b.material("gold", flat((236, 190, 60), 2), 1, 1)
    b.material("plaster", flat((236, 234, 224), 3), 3, 3)
    b.material("floor", checker((0, 110, 28), (240, 238, 230), 8, 214), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((60, 62, 66), 3), 2, 2)
    b.material("white", flat((246, 246, 240), 2), 1, 1)
    b.material("green", flat((0, 140, 30), 2), 1, 1)
    b.material("glass", flat((70, 100, 120), 2), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("ammo", stripes((150, 120, 50), (60, 90, 50), 4, 81), 1, 1)
    b.material("vest", flat((70, 80, 60), 4), 1, 1)
    w, d, height, t, slab = 6.0, 4.5, 4.0, .25, .2
    front = [(-1.0, 1.0, slab, 2.5), (-5.2, -2.0, .9, 2.5), (2.0, 5.2, .9, 2.5)]   # door, two display windows
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front, "front", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, [], "render", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, [], "render", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, [(-.5, .5, slab, 2.3)], "render", "plaster", +1)   # the back door
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, height - .2, -d), (w, height, d), {'+y': "roof", '-y': "plaster", '+x': "plinth", '-x': "plinth", '+z': "plinth", '-z': "plinth"})
    plinth_skirt(b, w, d, .5, "plinth", front_doors=[(-1.0, 1.0)], side_doors=[(-.5, .5)])
    b.solid((-w - .1, height - .9, -d - .15), (w + .1, height - .2, -d), "brass")           # the sign band
    for lo, hi in (((-w, height, -d), (w, height + .4, -d + .15)), ((-w, height, d - .15), (w, height + .4, d)),
                   ((-w, height, -d), (-w + .15, height + .4, d)), ((w - .15, height, -d), (w, height + .4, d))):
        b.solid(lo, hi, "white")
    # A Verdan flag the height of each side wall (the back door's side keeps it clear of the door).
    for x, out in ((-w - .03, -1), (w + .03, 1)):
        z0, z1 = (-3.9, 3.9) if out < 0 else (-3.9, -.8)
        # (The hoist, the triangle, on the left as you look at it.)
        if out > 0:
            panel(b, "flag", (x, 3.5, z1), (x, 3.5, z0), (x, 1.9, z0), (x, 1.9, z1), (1, 0, 0))
            panel(b, "flag", (x, 3.5, 3.9), (x, 3.5, .8), (x, 1.9, .8), (x, 1.9, 3.9), (1, 0, 0))
        else:
            panel(b, "flag", (x, 3.6, z0), (x, 3.6, z1), (x, .8, z1), (x, .8, z0), (-1, 0, 0))
    panel(b, "flag", (-3.8, 3.6, d + .03), (3.8, 3.6, d + .03), (3.8, .8, d + .03), (-3.8, .8, d + .03), (0, 0, 1))   # and on the back
    # Bunting: green and white pennants along the front, under the sign band.
    x, k = -w + .1, 0
    while x + .5 < w:
        tri = [(x, 3.08, -d - .17), (x + .5, 3.08, -d - .17), (x + .25, 2.68, -d - .17), (x + .25, 2.68, -d - .17)]
        panel(b, "green" if k % 2 == 0 else "white", tri[0], tri[1], tri[2], tri[3], (0, 0, -1), both=True)
        x, k = x + .55, k + 1
    # Striped banners between the windows and at the ends, and a gold star over the door.
    for x0, x1 in ((-1.85, -1.15), (1.15, 1.85), (-5.85, -5.35), (5.35, 5.85)):
        panel(b, "banner", (x0, 2.55, -d - .05), (x1, 2.55, -d - .05), (x1, .7, -d - .05), (x0, .7, -d - .05), (0, 0, -1))
    star(b, "gold", 0, 2.82, -d - .2, .32, .13)
    # Gold stars along the parapet.
    for x in (-4.8, -2.4, 2.4, 4.8):
        star(b, "gold", x, height + .75, -d - .02, .38, .15)
        b.solid((x - .03, height + .3, -d + .02), (x + .03, height + .45, -d + .1), "gold")
    # Bars over the display windows, and a rifle or two on show behind each.
    for x0, x1 in ((-5.2, -2.0), (2.0, 5.2)):
        x = x0 + .2
        while x < x1:
            b.solid((x, .9, -d - .08), (x + .05, 2.5, -d - .03), "steel")
            x += .35
        # A stand for the gun on show (the game draws the real gun on it, ARMILEJO_WINDOW_GUNS).
        xm = (x0 + x1) / 2
        b.solid((xm - .9, slab, -d + .32), (xm + .9, 1.05, -d + .6), "green")
        b.solid((xm - .9, 1.05, -d + .32), (xm + .9, 1.1, -d + .6), "brass")
    # On the roof: Armo, the chain's mascot - a big, cute armadillo standing up at the front of the
    # roof, an AK at the hip pointing off to one side and a Verdan flag held high in the other paw.
    mascot_armadillo(b, 0, -1.6, height)
    # Flags: a tall pole at the back corner flying a big one, and two on the front corners.
    def flagpole(x, z, base, top, size):
        b.solid((x - .06, base, z - .06), (x + .06, top, z + .06), "steel")
        b.solid((x - .12, top, z - .12), (x + .12, top + .2, z + .12), "gold")
        fw, fh = size * 2, size
        # Flying toward -X: seen from the street, the pole and the hoist on the left.
        panel(b, "flag", (x - .06, top - .05, z), (x - .06 - fw, top - .05, z), (x - .06 - fw, top - .05 - fh, z), (x - .06, top - .05 - fh, z), (0, 0, -1), both=True)
    flagpole(5.5, 3.9, height, 12.4, 1.8)
    flagpole(5.6, -4.1, height + .4, 7.2, .8)
    flagpole(-4.0, -4.1, height + .4, 7.2, .8)
    # The counter with its glass case, the till.
    b.solid((-4.5, slab, .3), (3.5, 1.0, 1.0), "wood")
    b.solid((-4.4, 1.0, .35), (3.4, 1.05, .95), "glass")
    b.solid((2.6, 1.05, .5), (3.1, 1.3, .8), "steel")
    # Merchandise: a row of Armo plushes along the counter, a pile of Armo shirts beside them.
    for k, x in enumerate((-4.1, -3.6, -3.1)):
        mascot_armadillo(Scaled(b, .075, (x, 1.05, .62)), 0, 0, 0)
    for k in range(4):
        b.solid((-2.6, 1.05 + k * .04, .45), (-2.28, 1.085 + k * .04, .7), "green" if k % 2 == 0 else "shell")
    b.solid((-2.55, 1.21, .5), (-2.33, 1.215, .65), "shell")
    # The gun wall under a great flag: a green board with brass pegs, three rows of six. The game
    # hangs the real guns on the pegs, one of every gun Armilejo sells (ARMILEJO_WALL_GUNS in the
    # renderer: slot centres x = -4.75 + 1.9 k, rows y = 1.35, 1.95, 2.55).
    b.solid((-5.75, 1.0, d - t - .04), (5.75, 2.75, d - t), "green")
    for yy in (1.35, 1.95, 2.55):
        b.solid((-5.75, yy - .3, d - t - .07), (5.75, yy - .27, d - t - .04), "brass")   # a brass rail under each row
        for k in range(6):
            x = -4.75 + k * 1.9
            for px in (x - .35, x + .25):
                b.solid((px - .02, yy - .1, d - t - .16), (px + .02, yy - .06, d - t - .04), "brass")
    panel(b, "flag", (2.6, 3.75, d - t - .02), (-2.6, 3.75, d - t - .02), (-2.6, 2.75, d - t - .02), (2.6, 2.75, d - t - .02), (0, 0, -1))
    # Ammunition on shelves down the left wall; vests on a stand at the right.
    for yy in (.6, 1.2, 1.8):
        b.solid((-w + t, yy, -2.5), (-w + t + .45, yy + .05, 2.5), "wood")
        for k in range(10):
            z = -2.3 + k * .48
            b.solid((-w + t + .05, yy + .05, z), (-w + t + .4, yy + .3, z + .3), "ammo")
    for k in range(3):
        z = -2.0 + k * 1.1
        b.solid((w - t - .5, slab, z), (w - t - .45, 1.7, z + .05), "steel")
        b.solid((w - t - .75, 1.0, z - .25), (w - t - .2, 1.6, z + .3), "vest")
    return b


def horizontal_stripes(a, b, seed=215):
    """Two bands, one over the other (tile it to stripe a wall)."""
    c = Canvas(color=a, seed=seed)
    c.rect(0, TEX // 2, TEX, TEX, b, 3)
    c.noise(2)
    return c


def star_field(ground, star_colour, seed=216):
    """A ground colour scattered with small five-pointed stars (one tile, two stars)."""
    c = Canvas(color=ground, seed=seed)
    for cx, cy in ((16, 16), (48, 48)):
        pts = star_points(cx, cy, 9, 3.6)
        for y in range(TEX):
            for x in range(TEX):
                px, py, inside = x + .5, y + .5, False
                for i in range(len(pts)):
                    (x0, y0), (x1, y1) = pts[i], pts[i - 1]
                    if (y0 > py) != (y1 > py) and px < x0 + (py - y0) * (x1 - x0) / (y1 - y0):
                        inside = not inside
                if inside:
                    c.px[y * TEX + x] = star_colour
    c.noise(2)
    return c


def pizzeria():
    """Picolando, the island's pizza chain (modular, one storey, enterable): white stucco over a
    red-tiled plinth, a red-and-white chequer band under the eaves, green trim; at the front (-Z) a
    glass door between two big windows under red-and-white striped awnings, and on the roof the
    giant pizza - a two-metre round of cheese on its crust, pepperoni and basil on top - standing on
    two steel posts, facing the street. Inside: the counter with its till and the pick-up shelf of
    hot boxes, two brick ovens glowing at the back, the prep table, a few tables. 12 x 9 m."""
    b = Builder()
    b.material("stucco", flat((240, 236, 226), 3), 3, 3)
    b.material("tile", flat((176, 46, 36), 5), 3, 1)
    b.material("chequer", checker((214, 34, 30), (244, 242, 236), 8, 607), 1.2, 1.2)
    b.material("awning", stripes((214, 34, 30), (244, 242, 236), 16, 608), 1.5, 1.5)
    b.material("trim", flat((0, 132, 64), 3), 1, 1)
    b.material("plaster", flat((246, 230, 200), 3), 3, 3)
    b.material("floor", checker((30, 30, 32), (236, 234, 228), 6, 609), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((60, 62, 66), 3), 2, 2)
    b.material("brick", flat((150, 70, 44), 6), 1, 1)
    b.material("fire", flat((255, 150, 40), 2), 1, 1)
    b.material("soot", flat((24, 20, 18), 2), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("box", stripes((214, 34, 30), (244, 242, 236), 32, 610), .4, .4)
    b.material("cheese", flat((255, 210, 70), 4), 1, 1)
    b.material("crust", flat((196, 128, 52), 5), 1, 1)
    b.material("pepperoni", flat((168, 34, 28), 3), 1, 1)
    b.material("basil", flat((46, 140, 60), 3), 1, 1)
    w, d, height, t, slab = 6.0, 4.5, 4.2, .25, .2
    front = [(-1.0, 1.0, slab, 2.4), (-5.2, -1.8, .7, 2.2), (1.8, 5.2, .7, 2.2)]   # door, two windows
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front, "stucco", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, [], "stucco", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, [], "stucco", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, [(-.5, .5, slab, 2.3)], "stucco", "plaster", +1)   # the back door
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, height - .2, -d), (w, height, d), {'+y': "roof", '-y': "plaster", '+x': "tile", '-x': "tile", '+z': "tile", '-z': "tile"})
    plinth_skirt(b, w, d, .5, "tile", front_doors=[(-1.0, 1.0)], side_doors=[(-.5, .5)])
    # The chequer band under the eaves, all round; green trim over and under it.
    for lo, hi in (((-w - .06, height - .75, -d - .06), (w + .06, height - .2, -d)), ((-w - .06, height - .75, d), (w + .06, height - .2, d + .06)),
                   ((-w - .06, height - .75, -d), (-w, height - .2, d)), ((w, height - .75, -d), (w + .06, height - .2, d))):
        b.solid(lo, hi, "chequer")
    for y in (height - .8, height - .2):
        b.solid((-w - .1, y, -d - .1), (w + .1, y + .06, -d), "trim")
    # The parapet round the roof.
    for lo, hi in (((-w, height, -d), (w, height + .4, -d + .15)), ((-w, height, d - .15), (w, height + .4, d)),
                   ((-w, height, -d), (-w + .15, height + .4, d)), ((w - .15, height, -d), (w, height + .4, d))):
        b.solid(lo, hi, "stucco")
    # Striped awnings over the windows and the door, sloping out.
    for x0, x1 in ((-5.4, -1.6), (-1.2, 1.2), (1.6, 5.4)):
        for k in range(4):
            y = 2.95 - k * .08
            b.solid((x0, y, -d - .25 - k * .25), (x1, y + .08, -d - k * .25), "awning")
        b.solid((x0, 2.55, -d - 1.0), (x1, 2.71, -d - .97), "awning")   # the valance, clear over a head
    # The giant pizza on the roof, facing the street on two posts: horizontal strips of a disc.
    cy, cz, r = height + 2.6, -d + 1.2, 2.0
    for x in (-1.1, 1.1):
        b.solid((x - .08, height, cz + .1), (x + .08, cy, cz + .26), "steel")
    strips = 16
    for k in range(strips):
        y0 = -r + 2 * r * k / strips
        y1 = y0 + 2 * r / strips
        ym = (y0 + y1) / 2
        half = math.sqrt(max(0.0, r * r - ym * ym))
        b.solid((-half, cy + y0, cz), (half, cy + y1, cz + .12), "crust")
        inner = math.sqrt(max(0.0, (r - .22) ** 2 - ym * ym))
        if inner > 0:
            b.solid((-inner, cy + y0, cz - .04), (inner, cy + y1, cz), "cheese")
    for x, y in ((-.9, .7), (.6, 1.0), (0, .1), (-.5, -.7), (.9, -.4), (.2, -1.2), (-1.2, -.1), (.55, .45)):
        b.solid((x - .2, cy + y - .2, cz - .07), (x + .2, cy + y + .2, cz - .04), "pepperoni")
    for x, y in ((-.2, .8), (1.1, .3), (-.9, -.3), (.4, -.75)):
        b.solid((x - .12, cy + y - .06, cz - .06), (x + .12, cy + y + .06, cz - .04), "basil")
    # Inside: the counter with the till and the pick-up shelf of hot boxes, the ovens at the back,
    # the prep table, three little tables with stools.
    b.solid((-4.0, slab, -.2), (3.0, 1.05, .5), "wood")
    b.solid((-4.05, 1.05, -.25), (3.05, 1.1, .55), "trim")
    b.solid((2.2, 1.1, 0), (2.7, 1.35, .3), "steel")
    b.solid((-3.8, 1.1, .05), (-1.8, 1.14, .45), "steel")              # the pick-up shelf
    for k in range(5):
        b.solid((-3.7 + k * .38, 1.14, .08), (-3.38 + k * .38, 1.2 + (k % 3) * .06, .42), "box")
    for x in (-3.0, 1.0):
        b.solid((x - 1.1, slab, d - t - 1.6), (x + 1.1, 1.0, d - t), "brick")       # an oven's base
        b.dome("brick", x, d - t - .8, 1.0, 1.0, courses=5, sides=14, rise=.9)
        b.solid((x - .4, 1.05, d - t - 1.85), (x + .4, 1.5, d - t - 1.75), "soot")   # its mouth
        b.solid((x - .3, 1.07, d - t - 1.7), (x + .3, 1.25, d - t - 1.4), "fire")
        b.solid((x - .15, 1.9, d - t - 1.0), (x + .15, height - .2, d - t - .7), "steel")  # the flue
    b.solid((-1.0, slab, 2.0), (.5, .95, 2.6), "steel")                             # prep table
    for x, z in ((-4.2, -2.9), (-2.4, -3.2), (4.0, -2.9)):
        b.ring("wood", x, z, .45, .45, .7, .75, 10, top_cap=True)
        b.ring("steel", x, z, .05, .05, slab, .7, 6)
        for dx in (-.7, .7):
            b.ring("trim", x + dx, z, .18, .18, .4, .45, 8, top_cap=True)
            b.ring("steel", x + dx, z, .03, .03, slab, .4, 6)
    return b



def pizzeria_forecourt():
    """Picolando's front, laid in front of each pizzeria (same origin and front, -Z): a raised
    sidewalk along the shop front with a granite kerb, a red-brick walkway from the street
    straight to the door, and an asphalt lay-by with white bay lines where the Kurieroj stand
    nose out (bays at x = -4.6, 2.5, 5.1; their centres 8.4 m out). 17.2 x 7 m; the slabs go
    0.6 m down so a slope never shows under them. Not solid: kerbs are stepped over."""
    b = Builder()
    b.material("asphalt", asphalt(), 4, 4)
    b.material("pavers", pavers(), 3, 3)
    b.material("brick", checker((150, 62, 44), (166, 76, 54), 16, 611), 1.2, 1.2)
    b.material("kerb", flat((150, 150, 146), 4), 1, 1)
    b.material("line", flat((236, 236, 228), 1), 1, 1)
    hw, street, shop, walk = 8.6, -11.4, -4.4, -6.0
    b.solid((-hw, -.6, street), (hw, .05, walk), "asphalt")                   # the lay-by
    b.solid((-hw, -.6, walk), (hw, .16, shop), "pavers")                      # the sidewalk along the front
    b.solid((-hw, -.6, walk - .14), (hw, .17, walk), "kerb")                  # its kerb
    b.solid((-1.3, .05, street), (1.3, .07, walk - .14), "brick")             # the walkway to the door
    b.solid((-1.36, .05, street), (-1.3, .075, walk - .14), "kerb")
    b.solid((1.3, .05, street), (1.36, .075, walk - .14), "kerb")
    for x in (-5.9, -3.3, 1.2, 3.8, 6.4):                                     # the bays
        b.solid((x - .06, .05, -10.8), (x + .06, .06, walk - .3), "line")
    return b


def supermarket():
    """Freŝa, the island's supermarket chain (modular, one tall storey, enterable; front -Z):
    white cladding over a green plinth, a green fascia with an orange stripe, an open
    shopfront (real openings, no glass) with sliding doors on the left, open windows all round, and round the east side a driveway to the loading
    bay - a roller shutter over a raised concrete dock in an annex on the stockroom's back, facing
    the street, so a rig backs straight down the driveway onto it. On the roof the chain's mark, a big green apple with a leaf, facing the street. Out
    front a forecourt with parking bays and a trolley shelter. Inside: produce crates by the
    door, a bakery counter, four double-sided aisles of shelves, a wall of fridges at the back,
    three checkouts with belts and tills; behind a wall on the right, the stockroom off the
    loading bay (pallets of boxes, roll cages). 30 x 22 m, the forecourt 8 m more."""
    b = Builder()
    b.material("cladding", flat((236, 238, 234), 3), 3, 3)
    b.material("plaster", flat((244, 244, 240), 2), 3, 3)
    b.material("plinth", flat((24, 120, 62), 4), 3, 1)
    b.material("green", flat((30, 150, 74), 3), 2, 1)
    b.material("orange", flat((246, 146, 30), 3), 1, 1)
    b.material("floor", vinyl_tiles((232, 232, 228), (220, 222, 218), 4, 711), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((150, 154, 160), 3), 2, 2)
    b.material("dark", flat((40, 42, 46), 3), 1, 1)
    b.material("concrete", flat((176, 174, 168), 6), 2, 2)
    b.material("hazard", stripes((232, 196, 30), (30, 30, 30), 8, 712), .8, .8)
    b.material("shutter", stripes((170, 174, 176), (140, 144, 148), 24, 713), 1, 1)
    b.material("asphalt", flat((64, 66, 68), 5), 3, 3)
    b.material("line", flat((236, 236, 230), 2), 1, 1)
    b.material("light", flat((255, 252, 236), 1), 1, 1)
    b.material("fridge", flat((200, 226, 236), 2), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("card", flat((186, 150, 102), 6), 1, 1)
    b.material("bread", flat((200, 140, 64), 6), 1, 1)
    b.material("red", flat((206, 40, 36), 4), 1, 1)
    b.material("yellow", flat((240, 200, 40), 4), 1, 1)
    b.material("blue", flat((40, 96, 190), 4), 1, 1)
    b.material("leaf", flat((80, 170, 50), 4), 1, 1)
    b.material("purple", flat((120, 60, 140), 4), 1, 1)
    b.material("white", flat((246, 246, 244), 2), 1, 1)
    goods = ["red", "yellow", "blue", "leaf", "orange", "purple", "white", "card"]
    w, d, height, t, slab = 15.0, 11.0, 6.0, .25, .15
    store_x = 7.5                      # the stockroom wall: shop floor to its left, stockroom right
    # The walls: the shopfront (sliding doors, two tall windows), the loading bay's shutter, a
    # fire door at the back of the shop and one out of the stockroom.
    front = [(-13.6, -10.4, slab, 2.7),          # the sliding doors
             (-14.6, -13.8, .5, 4.4), (-10.2, 6.8, .5, 4.4),   # the glass
             (9.6, 13.4, 1.3, 3.4)]               # the stockroom's window
    # Every window is a real opening (no glass), to look out of and shoot out of, as at La Ringo:
    # the shopfront's, high ones along the west side over the produce and the bakery, clerestories
    # over the fridges at the back, and the stockroom's on the east side and at the back.
    west_w = [(z0, z1, 1.9, 4.4) for z0, z1 in ((-9.6, -6.6), (-5.0, -1.4), (.2, 3.8), (5.4, 9.6))]
    back_w = [(x0, x1, 2.9, 4.6) for x0, x1 in ((-12.4, -8.0), (-3.6, .4), (2.2, 6.4))]
    east_w = [(z0, z1, 1.3, 3.4) for z0, z1 in ((-7.6, -4.2), (-1.6, 1.6), (4.2, 7.6))]
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front, "cladding", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, [(-6.0, -4.8, slab, 2.3), (12.0, 14.2, slab, 2.6)] + back_w, "cladding", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, west_w, "cladding", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, east_w, "cladding", "plaster", +1)
    opening_trim(b, 'x', -d, -1, [o for o in front if o[3] < 4.5 and o[2] > .3], "green")
    opening_trim(b, 'x', d, 1, back_w, "green")
    opening_trim(b, 'z', -w, -1, west_w, "green")
    opening_trim(b, 'z', w, 1, east_w, "green")
    for x in (-8.0, -4.6, -1.2, 2.2, 5.0):                                        # slim posts in the open shopfront
        b.solid((x - .06, .5, -d - .02), (x + .06, 4.4, -d + t), "green")
    # The stockroom wall, a doorway through it at the back.
    wall_with_openings(b, 'z', store_x, (-d + t, d - t), height, .2, [(6.4, 8.2, slab, 2.4)], "plaster", "plaster", +1)
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w - .3, height - .25, -d - .3), (w + .3, height, d + .3), {'+y': "roof", '-y': "plaster", '+x': "green", '-x': "green", '+z': "green", '-z': "green"})
    plinth_skirt(b, w, d, .45, "plinth", front_doors=[(-13.6, -10.4)], back_doors=[(-6.0, -4.8), (12.0, 14.2)])
    # The fascia: green, an orange stripe along its foot, a parapet over it.
    b.solid((-w - .35, height - 1.3, -d - .35), (w + .35, height - .25, -d - .3), "green")
    b.solid((-w - .4, height - 1.45, -d - .42), (w + .4, height - 1.3, -d - .3), "orange")
    for lo, hi in (((-w, height, -d), (w, height + .6, -d + .2)), ((-w, height, d - .2), (w, height + .6, d)),
                   ((-w, height, -d), (-w + .2, height + .6, d)), ((w - .2, height, -d), (w, height + .6, d))):
        b.solid(lo, hi, "cladding")
    # A canopy over the doors.
    b.solid((-14.4, 3.0, -d - 2.2), (-9.6, 3.2, -d), "green")
    b.solid((-14.4, 2.9, -d - 2.25), (-9.6, 3.0, -d - 2.15), "orange")
    # The mark on the roof: a big green apple (horizontal strips of a disc, dimpled on top), a
    # stalk and a leaf, on two steel posts, facing the street.
    cy, cz, r = height + 3.0, -d + 1.4, 2.3
    for x in (-1.2, 1.2):
        b.solid((x - .09, height, cz + .1), (x + .09, cy, cz + .3), "steel")
    strips = 18
    for k in range(strips):
        y0 = -r + 2 * r * k / strips
        y1 = y0 + 2 * r / strips
        ym = (y0 + y1) / 2
        half = math.sqrt(max(0.0, r * r - ym * ym)) * (1.08 if ym > 0 else 1.0)
        if ym > r * .78:
            b.solid((-half, cy + y0, cz), (-.25, cy + y1, cz + .14), "green")
            b.solid((.25, cy + y0, cz), (half, cy + y1, cz + .14), "green")
        else:
            b.solid((-half, cy + y0, cz), (half, cy + y1, cz + .14), "green")
    b.solid((-.07, cy + r * .78, cz - .02), (.07, cy + r + .5, cz + .1), "card")      # the stalk
    b.solid((.1, cy + r + .2, cz - .02), (1.1, cy + r + .55, cz + .1), "leaf")       # the leaf
    b.solid((-1.3, cy + .6, cz - .03), (-.6, cy + 1.2, cz), "white")                 # the shine
    # The loading bay, round the side: a driveway down the east side from the street to a dock at
    # its far end, in a loading annex on the stockroom's back, its shutter facing the street - a
    # rig pulls past on the street and backs straight down the driveway onto the dock.
    ax0, ax1, az0, az1, ah = 9.0, 23.6, d, d + 6.0, 5.4
    wall_with_openings(b, 'x', az0, (w, ax1), ah, t, [(16.4, 22.4, 1.2, 5.0)], "cladding", "plaster", -1)
    wall_with_openings(b, 'z', ax1, (az0, az1), ah, t, [(13.2, 15.4, 1.4, 3.4)], "cladding", "plaster", +1)
    wall_with_openings(b, 'x', az1, (ax0, ax1), ah, t, [], "cladding", "plaster", +1)
    wall_with_openings(b, 'z', ax0, (az0 + t, az1), ah, t, [], "cladding", "plaster", -1)
    opening_trim(b, 'z', ax1, 1, [(13.2, 15.4, 1.4, 3.4)], "green")
    b.box((ax0, 0, az0), (ax1, slab, az1), {'+y': "concrete", '-y': "plaster"})
    b.box((ax0 - .2, ah - .25, az0 - .2), (ax1 + .2, ah, az1 + .2), {'+y': "roof", '-y': "plaster", '+x': "green", '-x': "green", '+z': "green", '-z': "green"})
    b.solid((w, ah - 1.0, az0 - .35), (ax1 + .2, ah - .25, az0 - .3), "green")          # its fascia
    b.solid((w, ah - 1.12, az0 - .42), (ax1 + .2, ah - 1.0, az0 - .3), "orange")
    b.solid((ax0, 0, az0), (ax1, .45, az0 + .05), "plinth")
    b.solid((16.4, 1.2, az0 + .1), (22.4, 5.0, az0 + .16), "shutter")               # the shutter, down
    b.solid((16.2, 1.2, az0 - .02), (16.4, 5.0, az0 + .02), "hazard")
    b.solid((22.4, 1.2, az0 - .02), (22.6, 5.0, az0 + .02), "hazard")
    b.solid((18.9, 5.05, az0 - .5), (19.9, 5.2, az0), "light")                      # the dock lamp
    b.box((16.4, 0, az0 + .3), (22.4, 1.2, az0 + 3.0), {'+y': "concrete", '-z': "concrete", '+x': "concrete", '-x': "concrete", '+z': "concrete", '-y': "concrete"})   # the loading floor inside
    dz0 = az0 - 2.4
    b.box((16.0, 0, dz0), (22.8, 1.2, az0), {'+y': "concrete", '-z': "hazard", '+x': "concrete", '-x': "concrete", '+z': "concrete", '-y': "concrete"})   # the dock
    b.solid((16.4, 1.2, dz0), (22.4, 1.23, dz0 + 1.2), "steel")                     # the leveller plate
    for x in (17.0, 21.8):                                                        # rubber bumpers
        b.solid((x - .3, .3, dz0 - .25), (x + .3, 1.05, dz0), "dark")
    for k in range(4):                                                            # steps up onto the dock
        b.solid((22.8, 0, dz0 + .2 + k * .45), (23.5, .3 * (k + 1), az0), "concrete")
    # The driveway: asphalt from the street to the dock, a white edge line, yellow guide lines to
    # back down between, and a hatched box in front of the dock.
    fz0 = -d - 8.0
    b.solid((w, 0, fz0), (ax1, .05, dz0), "asphalt")
    b.solid((ax1 - .3, .05, fz0 + .3), (ax1 - .18, .06, dz0), "line")
    for x in (16.2, 22.6):
        b.solid((x - .08, .05, fz0 + 4.0), (x + .08, .06, dz0 - .3), "yellow")
    b.solid((16.2, .05, dz0 - 4.0), (22.6, .055, dz0 - .3), "hazard")
    # The forecourt: asphalt, parking bays nose to the shop, a walk along the front.
    fz = -d - 8.0
    b.solid((-w, 0, fz), (w, .05, -d), "asphalt")
    b.solid((-w, .05, -d - 1.6), (8.4, .2, -d), "concrete")
    for x in [-14.6 + 2.6 * k for k in range(9)]:
        b.solid((x - .06, .05, fz + .4), (x + .06, .06, -d - 2.2), "line")
    b.solid((-14.6, .05, fz + .4), (6.2, .06, fz + .52), "line")
    # Its trolley shelter: a roof on posts, a row of trolleys.
    for x in (-14.6, -10.8):
        for z in (fz + .6, fz + 2.6):
            b.solid((x - .05, .05, z - .05), (x + .05, 2.3, z + .05), "steel")
    b.solid((-14.8, 2.3, fz + .4), (-10.6, 2.4, fz + 2.8), "green")
    def trolley(x, z):
        b.solid((x - .3, .25, z - .45), (x + .3, .32, z + .45), "steel")
        b.solid((x - .3, .32, z - .45), (x - .26, .95, z + .45), "steel")
        b.solid((x + .26, .32, z - .45), (x + .3, .95, z + .45), "steel")
        b.solid((x - .3, .32, z + .41), (x + .3, .95, z + .45), "steel")
        b.solid((x - .3, .95, z - .55), (x + .3, 1.0, z - .5), "red")           # the handle
        for dx in (-.24, .24):
            for dz in (-.38, .38):
                b.solid((x + dx - .04, .05, z + dz - .04), (x + dx + .04, .25, z + dz + .04), "dark")
    for k in range(5):
        trolley(-14.0 + k * .7, fz + 1.6)
    # Inside, along the ceiling: rows of strip lights.
    for x in (-12.0, -7.0, -2.0, 3.0):
        b.solid((x - .12, height - .55, -d + 1.0), (x + .12, height - .45, d - 1.0), "light")
    # Produce by the door: sloping crates of fruit and veg on wooden stands.
    for k, (z, fruit) in enumerate(((-3.5, "red"), (-1.3, "leaf"), (.9, "orange"), (3.1, "yellow"))):
        b.solid((-14.7, slab, z - 1.0), (-13.0, .8, z + 1.0), "wood")
        for j in range(3):
            y = .8 + j * .18
            x0 = -14.7 + j * .45
            b.solid((x0, y, z - .95), (x0 + .5, y + .16, z + .95), fruit)
    # The bakery counter at the back on the left: a glass case of loaves.
    b.solid((-14.7, slab, 5.0), (-13.2, 1.0, 9.8), "wood")
    b.solid((-14.6, 1.0, 5.1), (-13.3, 1.5, 9.7), "fridge")
    for z in (5.5, 6.5, 7.5, 8.5, 9.3):
        b.solid((-14.4, 1.0, z - .3), (-13.6, 1.25, z + .3), "bread")
    # Four double-sided aisles (gondolas) of shelves stocked in bands of colour.
    for gi, gx in enumerate((-9.6, -6.0, -2.4, 1.2)):
        z0, z1 = -2.6, 6.4
        b.solid((gx - .1, slab, z0), (gx + .1, 2.1, z1), "steel")                # the spine
        for level in range(4):
            y = .3 + level * .5
            for side in (-1, 1):
                b.solid((gx + side * .1 if side > 0 else gx - .55, y, z0), (gx + .55 if side > 0 else gx - .1, y + .04, z1), "steel")
                n = 6
                for k in range(n):
                    za = z0 + (z1 - z0) * k / n + .05
                    zb = z0 + (z1 - z0) * (k + 1) / n - .05
                    g = goods[(gi * 7 + level * 3 + k * 5 + (side > 0)) % len(goods)]
                    tall = .22 + ((gi + level + k) % 3) * .06
                    xa, xb = (gx + .14, gx + .5) if side > 0 else (gx - .5, gx - .14)
                    b.solid((xa, y + .04, za), (xb, y + .04 + tall, zb), g)
        b.solid((gx - .6, 2.1, z0 - .02), (gx + .6, 2.45, z0 + .02), "green")    # the aisle sign
    # The fridges along the back wall: glass fronts, lit, shelves of drinks and dairy.
    for k in range(7):
        x0 = -12.6 + k * 2.75
        x1 = x0 + 2.65
        b.solid((x0, slab, d - t - .9), (x1, 2.3, d - t), "white")
        b.solid((x0 + .08, .35, d - t - .92), (x1 - .08, 2.15, d - t - .88), "fridge")
        for level in range(3):
            y = .5 + level * .55
            b.solid((x0 + .15, y, d - t - .8), (x1 - .15, y + .3, d - t - .2), goods[(k + level * 2) % len(goods)])
        b.solid((x0, 2.3, d - t - .95), (x1, 2.6, d - t), "green")
    # Three checkouts in front of the aisles: a counter with a belt and a bagging well, the cashier's
    # side to the west (a screen facing her, a card reader facing the customer), the lane's number
    # on a slim post.
    b.material("screen", flat((30, 40, 52), 2), 1, 1)
    for n, cx in enumerate((-8.4, -4.8, -1.2)):
        b.solid((cx - .45, slab, -8.4), (cx + .45, .9, -5.4), "cladding")
        b.solid((cx - .46, .86, -8.42), (cx + .46, .9, -5.38), "green")              # its edge band
        b.solid((cx - .38, .9, -6.9), (cx + .38, .93, -5.5), "dark")                # the belt
        b.solid((cx - .38, .93, -7.0), (cx + .38, .97, -6.94), "steel")             # the divider bar
        b.solid((cx - .4, .9, -8.35), (cx + .4, .92, -7.6), "steel")                # the bagging well
        b.solid((cx - .42, .92, -8.35), (cx - .38, 1.02, -7.6), "steel")
        b.solid((cx + .38, .92, -8.35), (cx + .42, 1.02, -7.6), "steel")
        b.solid((cx - .3, .9, -7.55), (cx - .1, 1.0, -7.25), "steel")               # the till's base
        b.solid((cx - .22, 1.0, -7.42), (cx - .18, 1.18, -7.38), "steel")           # its stand
        b.solid((cx - .26, 1.12, -7.62), (cx - .22, 1.38, -7.18), "screen")         # the screen, to the cashier
        b.solid((cx + .12, .9, -7.5), (cx + .28, 1.02, -7.38), "dark")              # the card reader
        b.solid((cx + .14, 1.02, -7.48), (cx + .26, 1.04, -7.4), "screen")
        b.solid((cx + .36, .9, -5.48), (cx + .4, 2.0, -5.44), "steel")              # the lane's post
        b.solid((cx + .24, 2.0, -5.52), (cx + .52, 2.24, -5.4), "orange")           # its number
        b.solid((cx + .34, 2.06, -5.53), (cx + .42, 2.18, -5.52), "white")
    # The stockroom: pallets stacked with boxes, roll cages, a desk.
    for px, pz in ((9.4, -6.5), (12.2, -6.5), (9.4, -2.5), (12.2, -2.5), (12.6, 3.0)):
        b.solid((px - .6, slab, pz - .5), (px + .6, slab + .14, pz + .5), "wood")
        for layer in range(3):
            y = slab + .14 + layer * .4
            b.solid((px - .55, y, pz - .45), (px + .55, y + .38, pz + .45), "card")
    for cx2 in (9.0, 10.0):
        b.solid((cx2 - .35, slab + .1, 3.6), (cx2 + .35, 1.8, 4.4), "steel")
        b.solid((cx2 - .3, .5, 3.7), (cx2 + .3, 1.4, 4.3), goods[int(cx2) % len(goods)])
    b.solid((12.6, slab, 7.6), (14.4, .8, 8.6), "wood")
    return b


# ---------------------------------------------------------------- Ĝardenkvartalo
# The garden quarter (the world kit's garden_quarter()): Chicago's own small house, the brick
# bungalow, in Verda's pastel render; a round garden plaza with a fountain at the end of the
# street; a linear park under La Levita.
BUNGALOW_COLOURS = {
    "cream": ((236, 228, 206), (128, 66, 52)),
    "sky": ((176, 198, 214), (72, 74, 78)),
    "sage": ((184, 196, 160), (86, 70, 60)),
    "rose": ((232, 200, 190), (104, 78, 60)),
}


def bungalow(colour, seed):
    """A Chicago bungalow in Verda's colours (front -Z, 9 x 15 m, enterable): a storey and a half on
    a raised brick base, pastel stucco walls with brick quoins and a brick band under the eaves, a
    three-sided bay to the left of the door, wide eaves under a low hipped roof with a dormer, brick
    steps up to the porch, a stoop lamp, flower boxes under the windows. Its windows are open (no
    glass: look out, shoot out), and out the back door an open deck with a rail and steps down."""
    wall, roof_colour = BUNGALOW_COLOURS[colour]
    b = Builder()
    north_glass(b)
    w, d = 4.5, 7.5
    base, storey = .9, 3.3
    top = base + storey
    b.material("stucco", flat(wall, 4), 2, 2)
    b.material("brick", brick((150, 76, 52), seed=seed), 1.2, 1.2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("tiles", shingles(roof_colour, seed), 1.5, 1.5)
    b.material("trim", flat((240, 236, 226), 3), 1, 1)
    b.material("plaster", flat((220, 210, 190), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    b.material("bloom", flat((214, 70, 96), 10), 1, 1)
    b.material("leaf", flat((60, 120, 56), 8), 1, 1)
    b.material("lamp", flat((255, 236, 170), 2), 1, 1)
    b.material("deck", wood(), 2, 2)
    b.material("rail", flat((236, 232, 222), 3), 1, 1)
    # Real windows, open to look and shoot through: three down each side, two at the back, and
    # the bay's opening into the front room.
    bx0, bx1, bd = -3.6, -.6, .9
    sill, head = base + .8, base + 2.4
    sides = [(z0, z0 + 1.6, sill, head) for z0 in (-4.5, -.5, 3.5)]
    backs = [(-2.5, -1.0, sill, head), (1.5, 3.0, sill, head)]
    walk_in(b, w, d, [storey], base, ("stucco", "stucco", "stucco", "stucco"), "plaster", "floor", (.8, 2.0), (-.6, .6),
            openings=[(bx0 + .15, bx1 - .15, base + .2, top - .6)], back_openings=backs, side_openings=sides)
    for face in (-w, w):
        opening_trim(b, 'z', face, 1 if face > 0 else -1, sides, "trim")
    opening_trim(b, 'x', d, 1, backs, "trim")
    # The raised base in brick all round, quoins at the corners, the band under the eaves.
    for lo, hi in (((-w - .03, 0, -d - .03), (w + .03, base, -d)), ((-w - .03, 0, d), (w + .03, base, d + .03)),
                   ((-w - .03, 0, -d), (-w, base, d)), ((w, 0, -d), (w + .03, base, d))):
        b.solid(lo, hi, "brick")
    for x in (-w, w - .35):
        for z, dz in ((-d - .04, .04), (d, .04)):
            b.solid((x, base, z), (x + .35, top, z + dz), "brick")
    b.solid((-w - .04, top - .45, -d - .04), (w + .04, top - .1, d + .04), "brick")
    # The bay: three sides of stucco round open windows left of the door, its floor one with the
    # front room's, a little hipped roof of tiles.
    bt = .15
    b.box((bx0, 0, -d - bd), (bx1, base + .2, -d), {'+y': "floor", '-z': "brick", '+x': "brick", '-x': "brick"})
    bay_front = [(bx0 + .5, bx1 - .5, sill, head)]
    bay_side = [(-d - bd + .2, -d - .1, sill, head)]
    wall_with_openings(b, 'x', -d - bd, (bx0, bx1), top - .5, bt, bay_front, "stucco", "plaster", -1, base=base + .2)
    wall_with_openings(b, 'z', bx0, (-d - bd + bt, -d), top - .5, bt, bay_side, "stucco", "plaster", -1, base=base + .2)
    wall_with_openings(b, 'z', bx1, (-d - bd + bt, -d), top - .5, bt, bay_side, "stucco", "plaster", 1, base=base + .2)
    opening_trim(b, 'x', -d - bd, -1, bay_front, "trim")
    b.box((bx0 - .05, top - .5, -d - bd - .05), (bx1 + .05, top - .4, -d), {'+y': "tiles", '-y': "plaster", '-z': "trim", '+x': "trim", '-x': "trim"})
    b.solid((bx0 + .4, base + .55, -d - bd - .35), (bx1 - .4, base + .8, -d - bd), "brick")      # the flower box
    b.solid((bx0 + .45, base + .8, -d - bd - .3), (bx1 - .45, base + .95, -d - bd - .05), "leaf")
    for k in range(5):
        x = bx0 + .7 + k * .45
        b.solid((x, base + .9, -d - bd - .25), (x + .16, base + 1.02, -d - bd - .1), "bloom")
    # The back porch: an open deck off the back door (no roof), level with the floor, on posts,
    # a white rail round it, steps down to the back garden.
    fl = base + .2
    px0, px1, pd = -2.6, 2.6, 2.6
    b.box((px0, fl - .2, d), (px1, fl, d + pd), {'+y': "deck", '-y': "deck", '+x': "deck", '-x': "deck", '+z': "deck"})
    for x in (px0, px1 - .16):
        for z in (d + .1, d + pd - .16):
            b.solid((x, 0, z), (x + .16, fl - .2, z + .16), "deck")
    sw = .9   # the steps' half width, down the middle of the back
    for x0, x1 in ((px0, -sw), (sw, px1)):
        b.solid((x0, fl + .9, d + pd - .08), (x1, fl + .98, d + pd), "rail")
        x = x0 + .05
        while x < x1 - .02:
            b.solid((x, fl, d + pd - .06), (x + .05, fl + .9, d + pd - .02), "rail")
            x += .3
    for xs in (px0, px1 - .08):
        b.solid((xs, fl + .9, d + .05), (xs + .08, fl + .98, d + pd), "rail")
        z = d + .2
        while z < d + pd - .05:
            b.solid((xs + .02, fl, z), (xs + .06, fl + .9, z + .05), "rail")
            z += .3
    risers = 5
    for k in range(risers):
        b.solid((-sw, 0, d + pd + k * .28), (sw, fl - (k + 1) * fl / (risers + 1), d + pd + (k + 1) * .28), "deck")
    # The porch: brick steps up to the door, a slab, a lamp beside the door.
    b.solid((.4, base - .05, -d - 1.4), (2.4, base, -d), "brick")
    for k in range(4):
        b.solid((.55, 0, -d - 1.4 - (k + 1) * .3), (2.25, base - .05 - k * .22, -d - 1.4 - k * .3), "brick")
    b.solid((2.5, base + 1.9, -d - .2), (2.7, base + 2.25, -d), "lamp")
    b.box((.8, base + 2.45, -d - .05), (2.0, base + 2.75, -d), {'-z': "glass"})
    # The roof: wide eaves, a low hip in steps, a dormer facing the street.
    ov = .6
    steps = 6
    for k in range(steps):
        t = k / steps
        x = w + ov - t * (w + ov - 1.0)
        z = d + ov - t * (w + ov - 1.0)
        b.box((-x, top + k * .35, -z), (x, top + (k + 1) * .35, z), {'+y': "tiles", '-y': "trim", '+x': "tiles", '-x': "tiles", '+z': "tiles", '-z': "tiles"})
    b.box((-1.2, top + .7, -d - .2), (1.2, top + 2.0, -d + 1.6), {'-z': "stucco", '+x': "stucco", '-x': "stucco"})
    b.box((-1.3, top + 2.0, -d - .35), (1.3, top + 2.25, -d + 1.7), {'+y': "tiles", '-y': "trim", '-z': "tiles", '+x': "tiles", '-x': "tiles"})
    window_box(b, 'x', -d - .2, -1, -.7, .7, top + .9, top + 1.8)
    b.solid((-w + 1.0, top + .9, 2.5), (-w + 1.6, top + 2.6, 3.1), "brick")                          # the chimney
    return b


def ashlar(seed=741):
    """Grey dressed stone in courses: blocks of uneven length, pale mortar, a few warm and cool stones."""
    c = Canvas(color=(184, 180, 170), seed=seed)
    for y in range(0, TEX, 8):
        x = -c.rng.randint(0, 14)
        while x < TEX:
            w = c.rng.randint(11, 24)
            tone = c.rng.choice(((146, 144, 138), (136, 134, 130), (158, 154, 144), (128, 128, 126), (150, 140, 124)))
            c.rect(x + 1, y + 1, x + w, y + 8, shade(tone, c.rng.randint(-10, 10)), 5)
            c.rect(x + 1, y + 7, x + w, y + 8, shade(tone, -26), 3)   # (the shadow under each stone)
            x += w
    return c


def leaded_arch(frame, inside, mullions, seed=743):
    """An arched opening as one picture: stone round the arch's shoulders, a dressed surround, then
    `inside` (leaded diamonds, or a door's glazed leaves) below a round head."""
    c = Canvas(color=(146, 144, 138), seed=seed)
    c.noise(6)
    head = 18
    for y in range(TEX):
        for x in range(TEX):
            dx = (x + .5 - TEX / 2) / (TEX / 2)
            dy = (head - y - .5) / head if y < head else -1
            r = math.hypot(dx, max(0, dy))
            if r < .86:
                p = inside
                if mullions == "diamond":
                    if (x + y) % 10 == 0 or (x - y) % 10 == 0:
                        p = (104, 104, 98)
                elif mullions == "leaves":
                    if abs(x - TEX // 2) < 2 or (y - head) % 12 < 2 or abs(x - 8) < 2 or abs(x - TEX + 9) < 2:
                        p = frame
                c.px[y * TEX + x] = shade(p, c.rng.randint(-4, 4))
            elif r < 1.0:
                c.px[y * TEX + x] = shade((176, 172, 162), c.rng.randint(-6, 6))
    return c


def plank_door(seed=745):
    """Oak boards under two black iron strap hinges with round ends and studs."""
    c = Canvas(color=(118, 76, 44), seed=seed)
    for x in range(0, TEX, 8):
        c.rect(x, 0, x + 8, TEX, shade((118, 76, 44), c.rng.randint(-14, 14)), 6)
        c.rect(x + 7, 0, x + 8, TEX, (70, 44, 26))
    for y in (12, 46):
        c.rect(4, y, TEX - 10, y + 4, (34, 32, 30), 3)
        c.rect(TEX - 14, y - 2, TEX - 8, y + 6, (34, 32, 30), 3)
        for x in range(8, TEX - 14, 10):
            c.rect(x, y + 1, x + 2, y + 3, (90, 88, 84))
    c.rect(10, 30, 14, 34, (30, 28, 26))   # (the ring pull)
    return c


def arch_panel(b, material, cx, cz, normal, half, y0, y1, out=.05):
    """A picture of an arched window or door on a wall or round a tower: one quad facing `normal`
    (horizontal, unit), centred on (cx, cz), `out` proud of the face."""
    nx, nz = normal
    rx, rz = nz, -nx   # its right-hand side, seen from outside
    x, z = cx + nx * out, cz + nz * out
    corners = [(x - rx * half, y0, z - rz * half), (x + rx * half, y0, z + rz * half),
               (x + rx * half, y1, z + rz * half), (x - rx * half, y1, z - rz * half)]
    b.raw(material, corners, (nx, 0, nz), [(0, 1), (1, 1), (1, 0), (0, 0)])


def castle_house():
    """Kastela Domo: a little two-storey castle of a house in grey ashlar (front -Z, enterable).
    A crenellated parapet round a hipped slate roof; at the -X front corner a round turret with
    two rows of arched leaded windows under a slate witch's hat; at the +X front corner a square
    tower with merlons (from the street: the tower on the left, the turret on the right); a second
    crenellated chimney behind. The arched oak door with iron straps between
    two lanterns, French doors over it onto an iron balcony on stone corbels, tall arched windows,
    and in front a flagged terrace up two steps behind low stone walls with clipped shrubs."""
    b = Builder()
    b.material("ashlar", ashlar(), 2.4, 2.4)
    b.material("dressed", limestone((176, 172, 162), 747), 1.2, 1.2)
    b.material("slate", shingles((70, 76, 86), 749), 1.5, 1.5)
    b.material("roof", shingles((70, 76, 86), 749), 1.5, 1.5)
    b.material("plaster", flat((226, 218, 200), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    b.material("flags", pavers(), 2, 2)
    b.material("leaded", leaded_arch((60, 44, 32), (44, 58, 70), "diamond"), 1, 1)
    b.material("french", leaded_arch((70, 50, 36), (52, 66, 78), "leaves", 751), 1, 1)
    b.material("oak", plank_door(), 1.3, 2.4)
    b.material("iron", flat((30, 30, 32), 3), 1, 1)
    b.material("lamp", flat((255, 226, 150), 2), 1, 1)
    b.material("leaf", flat((52, 104, 50), 10), 1, 1)
    b.material("leaf_dark", flat((38, 82, 42), 10), 1, 1)
    w, d, base = 5.0, 5.5, .45
    heights = (3.3, 3.1)
    top = base + sum(heights)
    slab = NORTH_SLAB
    upper = base + heights[0] + slab
    # The tall arched windows are real openings (look out, shoot out), and the French doors open
    # onto the balcony: (axis, face, outward, centre, half) for each, both floors.
    rows = ((base + slab + .7, base + slab + 2.5), (upper + .6, upper + 2.3))
    arched = [('x', -d, -1, x, .32) for x in (-2.05, 2.3)] + [('z', -w, -1, z, .34) for z in (-1.2, 2.6)] + \
             [('z', w, 1, z, .34) for z in (-.6, 2.8)] + [('x', d, 1, x, .34) for x in (-3.0, 3.0)]
    cut = {key: [] for key in ('front', 'back', 'west', 'east')}
    for y0, y1 in rows:
        for axis, face, o, c, half in arched:
            key = 'front' if axis == 'x' and o < 0 else 'back' if axis == 'x' else 'west' if o < 0 else 'east'
            cut[key].append((c - half, c + half, y0, y1))
    cut['front'].append((-.75, .75, upper, upper + 2.35))
    walk_in(b, w, d, list(heights), base, ("ashlar",) * 4, "plaster", "floor", (-.65, .65), (-.55, .55), t=.3,
            openings=cut['front'], back_openings=cut['back'], side_openings=cut['west'], east_openings=cut['east'])

    def arch_head(axis, face, o, c, half, y1):
        """Fill the top of a square-cut opening in stone, stepped to a round head (PSX-chunky)."""
        lo, hi = sorted((face, face - o * .3))
        spring, n = y1 - half, 5
        for k in range(n):
            y = spring + k * half / n
            h = (y + half / n * .5) - spring
            inset = half - math.sqrt(max(0.0, half * half - h * h))
            for sx in (-1, 1):
                a0, a1 = sorted((c + sx * half, c + sx * (half - inset)))
                if a1 - a0 < .01:
                    continue
                if axis == 'x':
                    b.solid((a0, y, lo), (a1, y + half / n, hi), "ashlar")
                else:
                    b.solid((lo, y, a0), (hi, y + half / n, a1), "ashlar")
    for y0, y1 in rows:
        for axis, face, o, c, half in arched:
            arch_head(axis, face, o, c, half, y1)
    arch_head('x', -d, -1, 0, .75, upper + 2.35)
    # The arch over the front door: stone stepped in to a round head, the leaf standing open inside,
    # a dressed-stone surround and a lantern either side.
    door_top = base + slab + 2.4
    for k in range(6):
        y = door_top - .6 + k * .1
        rise = (y + .05 - (door_top - .6)) / .6
        inset = .65 * (1 - math.sqrt(max(0, 1 - rise * rise)))
        if inset > .01:
            for sx in (-1, 1):
                x0, x1 = sorted((sx * .65, sx * (.65 - inset)))
                b.solid((x0, y, -d), (x1, y + .1, -d + .3), "ashlar")
    for k in range(9):
        a = math.pi * k / 8
        x, y = -math.cos(a) * .82, door_top - .6 + math.sin(a) * .74
        b.solid((x - .14, y - .1, -d - .06), (x + .14, y + .1, -d), "dressed")
    for sx in (-1, 1):
        b.solid((sx * .82 - .12, base + slab, -d - .06), (sx * .82 + .12, door_top - .6, -d), "dressed")
    b.box((-.65, base + slab, -d + .3), (-.57, door_top - .05, -d + 1.6), {'+x': "oak", '-x': "oak", '-z': "iron", '+z': "iron"})
    for sx in (-1, 1):
        x = sx * 1.3
        b.solid((x - .04, base + 2.3, -d - .3), (x + .04, base + 2.36, -d), "iron")
        b.solid((x - .12, base + 1.95, -d - .38), (x + .12, base + 2.3, -d - .14), "lamp")
        b.solid((x - .15, base + 2.3, -d - .41), (x + .15, base + 2.38, -d - .11), "iron")
    # The French doors upstairs and the balcony on three stepped corbels.
    b.solid((-1.5, upper - .2, -d - 1.05), (1.5, upper, -d), "dressed")
    for x in (-1.15, 0, 1.15):
        b.solid((x - .14, upper - .45, -d - .9), (x + .14, upper - .2, -d), "dressed")
        b.solid((x - .12, upper - .7, -d - .55), (x + .12, upper - .45, -d), "dressed")
        b.solid((x - .1, upper - .9, -d - .25), (x + .1, upper - .7, -d), "dressed")
    rail = upper + .95
    b.solid((-1.45, rail, -d - 1.0), (1.45, rail + .05, -d - .92), "iron")
    for sx in (-1, 1):
        b.solid((sx * 1.45 - .04, rail, -d - 1.0), (sx * 1.45 + .04, rail + .05, -d), "iron")
    for k in range(17):
        x = -1.42 + k * 2.84 / 16
        b.solid((x - .015, upper, -d - .99), (x + .015, rail, -d - .95), "iron")
    for k in range(1, 6):
        z = -d - 1.0 + k * .19
        for sx in (-1, 1):
            b.solid((sx * 1.45 - .015, upper, z - .015), (sx * 1.45 + .015, rail, z + .015), "iron")
    # Tall arched windows: the front either side, both sides, the back.
    def window(cx, cz, normal, half, y0, y1):
        nx, nz = normal   # (the opening is cut; only its stone sill here)
        if nx:
            (x0, x1), (z0, z1) = sorted((cx, cx + nx * .18)), (cz - half - .1, cz + half + .1)
        else:
            (x0, x1), (z0, z1) = (cx - half - .1, cx + half + .1), sorted((cz, cz + nz * .18))
        b.solid((x0, y0 - .14, z0), (x1, y0, z1), "dressed")
    for y0, y1 in ((base + slab + .7, base + slab + 2.5), (upper + .6, upper + 2.3)):
        for x in (-2.05, 2.3):
            window(x, -d, (0, -1), .32, y0, y1)
        for z in (-1.2, 2.6):
            window(-w, z, (-1, 0), .34, y0, y1)
        for z in (-.6, 2.8):
            window(w, z, (1, 0), .34, y0, y1)
        for x in (-3.0, 3.0):
            window(x, d, (0, 1), .34, y0, y1)
    # The parapet: a band of wall above the roof slab on all four sides, merlons along its top.
    pt = .3
    for lo, hi in (((-w, top, -d), (w, top + .55, -d + pt)), ((-w, top, d - pt), (w, top + .55, d)),
                   ((-w, top, -d + pt), (-w + pt, top + .55, d - pt)), ((w - pt, top, -d + pt), (w, top + .55, d - pt))):
        b.solid(lo, hi, "ashlar")
    b.solid((-w - .08, top - .2, -d - .08), (w + .08, top, d + .08), "dressed")   # (the string course)
    n = 8
    for k in range(n + 1):
        x = -w + k * (2 * w - .55) / n
        for z0, z1 in ((-d, -d + pt), (d - pt, d)):
            b.solid((x, top + .55, z0), (x + .55, top + 1.0, z1), "ashlar")
    m = 9
    for k in range(m + 1):
        z = -d + k * (2 * d - .55) / m
        for x0, x1 in ((-w, -w + pt), (w - pt, w)):
            b.solid((x0, top + .55, z), (x1, top + 1.0, z + .55), "ashlar")
    # The hipped slate roof rising behind the parapet, in steps.
    steps = 7
    for k in range(steps):
        t = k / steps
        x = (w - .4) - t * (w - 1.6)
        z = (d - .4) - t * (w - 1.6)
        b.box((-x, top + .2 + k * .34, -z), (x, top + .2 + (k + 1) * .34, z), {'+y': "slate", '+x': "slate", '-x': "slate", '+z': "slate", '-z': "slate"})
    # The square tower at the +X front corner, its merlons, little arched windows.
    tx0, tx1, tz0, tz1 = w - 1.25, w + .6, -d - .6, -d + 1.25
    tt = top + 1.7
    b.solid((tx0, 0, tz0), (tx1, tt, tz1), "ashlar")
    b.solid((tx0 - .1, tt - .2, tz0 - .1), (tx1 + .1, tt, tz1 + .1), "dressed")
    for k in range(3):
        for sx in range(3):
            if k in (0, 2) or sx in (0, 2):
                x = tx0 - .1 + sx * (tx1 - tx0 + .2 - .55) / 2
                z = tz0 - .1 + k * (tz1 - tz0 + .2 - .55) / 2
                b.solid((x, tt, z), (x + .55, tt + .5, z + .55), "ashlar")
    for y0 in (base + 1.0, upper + .8, top + .3):
        arch_panel(b, "leaded", (tx0 + tx1) / 2, tz0, (0, -1), .24, y0, y0 + 1.0)
        arch_panel(b, "leaded", tx1, (tz0 + tz1) / 2, (1, 0), .24, y0, y0 + 1.0)
    # The chimney behind, crenellated like a little tower.
    cx0, cx1, cz0, cz1 = -w + 1.1, -w + 2.3, d - 1.9, d - .7
    b.solid((cx0, top, cz0), (cx1, top + 2.5, cz1), "ashlar")
    b.solid((cx0 - .1, top + 2.3, cz0 - .1), (cx1 + .1, top + 2.5, cz1 + .1), "dressed")
    for x, z in ((cx0 - .1, cz0 - .1), (cx1 - .25, cz0 - .1), (cx0 - .1, cz1 - .25), (cx1 - .25, cz1 - .25)):
        b.solid((x, top + 2.5, z), (x + .35, top + 2.85, z + .35), "ashlar")
    # The round turret at the -X front corner: two rows of arched leaded windows, a corbel band,
    # a flared slate cone, an iron finial.
    rx, rz, r = -w + .3, -d + .3, 1.9
    tr = top + .9
    b.ring("ashlar", rx, rz, r, r, 0, tr, 16)
    b.ring("dressed", rx, rz, r + .12, r + .12, tr - .3, tr, 16, top_cap=True)
    for a in (1.08, 1.25, 1.42):
        ang = math.pi * a
        nx, nz = math.sin(ang), math.cos(ang)
        for y0, y1 in ((base + slab + .8, base + slab + 2.3), (upper + .7, upper + 2.1)):
            arch_panel(b, "leaded", rx + nx * r, rz + nz * r, (nx, nz), .3, y0, y1, .03)
    profile = ((0, 1.0), (.2, .78), (.45, .52), (.75, .24), (1.0, .02))
    hat, cone = r + .4, 3.6
    for (t0, k0), (t1, k1) in zip(profile, profile[1:]):
        b.ring("slate", rx, rz, hat * k0, hat * k1, tr + cone * t0, tr + cone * t1, 16)
    b.solid((rx - .03, tr + cone - .05, rz - .03), (rx + .03, tr + cone + .6, rz + .03), "iron")
    b.solid((rx - .08, tr + cone + .25, rz - .08), (rx + .08, tr + cone + .35, rz + .08), "iron")
    # The terrace: stone flags up two steps, low walls along its edge, shrubs in the planters.
    px0, px1, pz0 = -w - 1.9, w + 1.1, -d - 4.2
    b.box((px0, 0, pz0), (px1, base, -d), {'+y': "flags", '-z': "ashlar", '+x': "ashlar", '-x': "ashlar"})
    for k, (y, z) in enumerate(((base - .15, pz0 - .35), (base - .3, pz0 - .7))):
        b.box((-1.5 - k * .2, 0, z), (1.5 + k * .2, y, z + .35), {'+y': "dressed", '-z': "dressed", '+x': "dressed", '-x': "dressed"})
    wall_h = base + .55
    for x0, x1 in ((px0, -1.5), (1.5, px1)):
        b.solid((x0, base, pz0), (x1, wall_h, pz0 + .3), "ashlar")
        b.solid((x0 - .05, wall_h, pz0 - .05), (x1 + .05, wall_h + .08, pz0 + .35), "dressed")
    for x0, x1 in ((px0, px0 + .3), (px1 - .3, px1)):
        b.solid((x0, base, pz0 + .3), (x1, wall_h, -d - 1.0), "ashlar")
        b.solid((x0 - .05, wall_h, pz0 + .3), (x1 + .05, wall_h + .08, -d - 1.0), "dressed")
    for x0, x1 in ((px0 + .3, -2.4), (2.4, px1 - .3)):
        b.solid((x0, base, pz0 + .3), (x1, base + .3, pz0 + 1.1), "dressed")       # the planter
        k = 0
        x = x0 + .1
        while x + .6 < x1:
            mat = "leaf" if k % 2 else "leaf_dark"
            b.solid((x, base + .3, pz0 + .4), (x + .6, base + .85, pz0 + 1.0), mat)
            b.solid((x + .1, base + .85, pz0 + .5), (x + .5, base + 1.05, pz0 + .9), mat)
            x += .75
            k += 1
    for x in (-1.75, 1.75):   # clipped balls either side of the steps
        b.solid((x - .25, base, pz0 + .35), (x + .25, base + .55, pz0 + .85), "leaf_dark")
        b.solid((x - .18, base + .55, pz0 + .42), (x + .18, base + .75, pz0 + .78), "leaf_dark")
    return b


def concrete_panel(seed=761):
    """Prefab concrete panels: one panel a tile, a dark joint round it, faint form marks."""
    c = Canvas(color=(196, 192, 182), seed=seed)
    c.noise(5)
    for y in range(8, TEX, 16):
        c.rect(2, y, TEX - 2, y + 1, (186, 182, 172))
    c.rect(0, 0, TEX, 2, (120, 118, 112))
    c.rect(0, 0, 2, TEX, (120, 118, 112))
    return c


def ribbed(colour, seed):
    """A balcony front: painted corrugated sheet, its ribs in light and shade."""
    c = Canvas(color=colour, seed=seed)
    for x in range(0, TEX, 8):
        c.rect(x, 0, x + 3, TEX, shade(colour, 18))
        c.rect(x + 6, 0, x + 8, TEX, shade(colour, -22))
    c.noise(3)
    return c


def glass_block(seed=763):
    """Glass bricks in a stairwell: pale green squares, a grey mortar grid."""
    c = Canvas(color=(150, 156, 150), seed=seed)
    for y in range(0, TEX, 16):
        for x in range(0, TEX, 16):
            c.rect(x + 1, y + 1, x + 15, y + 15, (176, 212, 200), 8)
            c.rect(x + 4, y + 4, x + 8, y + 8, (214, 236, 228), 4)
    return c


def island_mosaic(seed=765):
    """The domaro's end-wall mosaic, in 4-pixel tesserae with grout: the island of Verda, green
    on a blue sea under a yellow sun, the green star of Esperanto over it, a red and white border."""
    size = 192
    rng = random.Random(seed)
    star = star_points(.66 * size, .3 * size, .17 * size, .07 * size)
    def inside(poly, x, y):
        hit = False
        for (x0, y0), (x1, y1) in zip(poly, poly[1:] + poly[:1]):
            if (y0 > y) != (y1 > y) and x < x0 + (y - y0) * (x1 - x0) / (y1 - y0):
                hit = not hit
        return hit
    img = [(0, 0, 0)] * (size * size)
    def colour_at(x, y):
        cx, cy = x / size - .5, y / size - .5
        if min(x, y, size - 1 - x, size - 1 - y) < 8:
            return (196, 40, 40) if ((x + y) // 8) % 2 else (240, 236, 226)
        r = math.hypot(cx + .16, cy + .22)
        if r < .12:
            return (250, 204, 40)
        if r < .2 and int(math.degrees(math.atan2(cy + .22, cx + .16)) // 15) % 2 == 0:
            return (246, 184, 60)
        # the star: five points, up and to the right of the sun
        if inside(star, x, y):
            return (0, 150, 64)
        # the island and the sea
        coast = .62 + .05 * math.sin(cx * 9) + .03 * math.sin(cx * 23)
        half = .36 - 1.2 * (cx - .02) ** 2
        if y / size > coast - .1 and abs(cx) < half and y / size < coast + .08:
            return (56, 132, 60) if y / size > coast - .06 else (40, 104, 48)
        if y / size > coast - .02:
            return (28, 86, 160) if (y // 8 + x // 12) % 2 else (40, 110, 186)
        return (150, 200, 232)
    for ty in range(0, size, 4):
        for tx in range(0, size, 4):
            base = shade(colour_at(tx + 2, ty + 2), rng.randint(-14, 14))
            for y in range(ty, ty + 4):
                for x in range(tx, tx + 4):
                    img[y * size + x] = (176, 170, 160) if (x == tx or y == ty) else base
    c = Canvas(size, size)
    c.px = img
    return c


def domaro():
    """Domaro: Verda's housing project, the island's two halves in one block (front -Z, 35.2 x
    12 m, five storeys, enterable). Above, a Slavic panel block: concrete panels, a loggia on every
    flat in Verda green, cream and terracotta, a glass-block stairwell strip up the middle; below,
    an English council estate: a red-brick ground floor on a raised plinth, the door under a
    canopy up three steps. On the west end wall a tile mosaic of the island under the sun and the
    green star; on the flat roof the lift room, TV aerials and washing lines. In front a paved
    forecourt with benches, planters and a bike rack."""
    b = Builder()
    north_glass(b)
    b.material("panel", concrete_panel(), 3.2, 3.0)
    b.material("brick", brick((150, 70, 50), seed=767), 1.2, 1.2)
    b.material("concrete", flat((184, 180, 170), 5), 2, 2)
    b.material("trim", flat((224, 220, 210), 3), 1, 1)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("plaster", flat((222, 216, 200), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    b.material("pavers", pavers(), 2, 2)
    b.material("glassblock", glass_block(), 1.6, 1.6)
    b.material("mosaic", island_mosaic(), 1, 1)
    b.material("iron", flat((44, 46, 48), 3), 1, 1)
    b.material("wood", wood(), 1, 1)
    b.material("leaf", flat((56, 112, 52), 10), 1, 1)
    b.material("lamp", flat((255, 232, 160), 2), 1, 1)
    fronts = []
    for k, colour in enumerate(((0, 140, 60), (232, 220, 180), (190, 96, 60))):
        fronts.append(b.material(f"front_{k}", ribbed(colour, 770 + k), 1.2, 1.2))
    bays, bay = 11, 3.2
    w, d, base, storey = bays * bay / 2, 6.0, .6, 3.0
    storeys = 5
    top = base + storeys * storey
    slab = NORTH_SLAB
    walk_in(b, w, d, [storey] * storeys, base, ("panel",) * 4, "plaster", "floor", (-.9, .9), (-.7, .7))
    level = lambda f: base + f * storey
    centres = [-w + bay * (i + .5) for i in range(bays)]
    # The brick ground floor and plinth (just proud of the panels), round the doors.
    gt = level(1)
    for x0, x1 in ((-w - .05, -.9), (.9, w + .05)):
        b.box((x0, 0, -d - .05), (x1, gt, -d), {'-z': "brick", '+y': "trim", '-x': "brick", '+x': "brick"})
    b.box((-.9, base + slab + 2.4, -d - .05), (.9, gt, -d), {'-z': "brick", '+y': "trim"})
    b.box((-.9, 0, -d - .05), (.9, base, -d), {'-z': "brick"})
    for x0, x1 in ((-w - .05, -.7), (.7, w + .05)):
        b.box((x0, 0, d), (x1, gt, d + .05), {'+z': "brick", '+y': "trim"})
    b.box((-.7, base + slab + 2.3, d), (.7, gt, d + .05), {'+z': "brick"})
    b.box((-.7, 0, d), (.7, base, d + .05), {'+z': "brick"})
    for x in (-w - .05, w):
        b.box((x, 0, -d), (x + .05, gt, d), {'-x': "brick", '+x': "brick", '+y': "trim"})
    b.solid((-w - .12, gt - .05, -d - .12), (w + .12, gt + .15, d + .12), "trim")   # (the band over the brick)
    # The door: steps up to it, a canopy on two posts, a lamp.
    for k in range(3):
        b.solid((-1.6 + k * .1, 0, -d - 1.6 + k * .45), (1.6 - k * .1, (k + 1) * base / 3, -d), "concrete")
    b.solid((-2.0, base + 2.9, -d - 2.2), (2.0, base + 3.05, -d), "concrete")
    for x in (-1.85, 1.85):
        b.solid((x - .06, 0, -d - 2.1), (x + .06, base + 2.9, -d - 1.98), "iron")
    b.solid((-.15, base + 2.6, -d - .2), (.15, base + 2.8, -d), "lamp")
    # The ground floor's windows, front and back.
    for c in centres:
        if abs(c) > 1:
            window_box(b, 'x', -d - .05, -1, c - .8, c + .8, base + 1.1, base + 2.6)
        if abs(c) > .8:
            window_box(b, 'x', d + .05, 1, c - .8, c + .8, base + 1.1, base + 2.6)
    # Upstairs: a loggia on every flat, its front in one of the three colours; the stairwell's
    # glass blocks up the middle bay; plain windows at the back.
    for f in range(1, storeys):
        y = level(f)
        for i, c in enumerate(centres):
            window_box(b, 'x', d, 1, c - .8, c + .8, y + 1.0, y + 2.4)
            if abs(c) < 1:
                continue
            front = fronts[(i + f) % 3]
            b.solid((c - 1.45, y, -d - 1.3), (c + 1.45, y + slab, -d), "concrete")
            b.box((c - 1.45, y + slab, -d - 1.3), (c + 1.45, y + 1.25, -d - 1.2), {s: front for s in ALL_SIDES})
            for sx in (-1, 1):
                b.box((c + sx * 1.45 - .05, y + slab, -d - 1.2), (c + sx * 1.45 + .05, y + 1.25, -d), {s: front for s in ALL_SIDES})
            window_box(b, 'x', -d, -1, c - .55, c + .55, y + slab + .05, y + 2.5)         # the balcony door
            window_box(b, 'x', -d, -1, c + .75, c + 1.3, y + 1.0, y + 2.4)                # and its window
    b.box((-1.35, gt + .15, -d - .35), (1.35, top + .6, -d), {'-z': "glassblock", '+x': "panel", '-x': "panel", '+y': "trim"})
    # The end walls: the mosaic on the west, small windows on the east.
    arch_panel(b, "mosaic", -w - .05, 0, (-1, 0), d - .8, gt + .6, gt + .6 + 2 * (d - .8))
    for f in range(1, storeys):
        for z in (-2.5, 2.5):
            window_box(b, 'z', w, 1, z - .5, z + .5, level(f) + 1.0, level(f) + 2.2)
    # The roof: a parapet, the lift room, aerials, washing lines.
    for lo, hi in (((-w, top, -d), (w, top + .7, -d + .2)), ((-w, top, d - .2), (w, top + .7, d)),
                   ((-w, top, -d + .2), (-w + .2, top + .7, d - .2)), ((w - .2, top, -d + .2), (w, top + .7, d - .2))):
        b.solid(lo, hi, "concrete")
    b.solid((w - 5.5, top, -1.6), (w - 2.0, top + 2.8, 2.6), "panel")
    b.solid((w - 5.7, top + 2.8, -1.8), (w - 1.8, top + 2.95, 2.8), "trim")
    for k, x in enumerate((-12.0, -6.5, -1.0, 4.5)):
        z = -2.0 if k % 2 else 1.5
        b.solid((x - .03, top, z - .03), (x + .03, top + 2.6, z + .03), "iron")
        for j, half in enumerate((.9, .7, .5, .35)):
            yy = top + 1.6 + j * .25
            b.solid((x - .02, yy, z - half), (x + .02, yy + .03, z + half), "iron")
    for x0 in (-14.0, -9.0):
        for x in (x0, x0 + 4.0):
            for z in (-3.0, 3.0):
                b.solid((x - .04, top, z - .04), (x + .04, top + 1.8, z + .04), "iron")
        for z in (-3.0, -1.0, 1.0, 3.0):
            pass
        for zz in (-3.0, 3.0):
            b.solid((x0, top + 1.7, zz - .015), (x0 + 4.0, top + 1.73, zz + .015), "iron")
        b.solid((x0 - .04, top + 1.72, -3.0), (x0 + .04, top + 1.76, 3.0), "iron")
        b.solid((x0 + 3.96, top + 1.72, -3.0), (x0 + 4.04, top + 1.76, 3.0), "iron")
        for k, x in enumerate((x0 + .6, x0 + 1.5, x0 + 2.6, x0 + 3.3)):   # (the washing)
            b.solid((x - .3, top + 1.1, -3.02), (x + .3, top + 1.7, -2.98), fronts[k % 3])
    # The forecourt: paving, benches, planters, a bike rack.
    fz = -d - 7.0
    b.box((-w - 1.0, 0, fz), (w + 1.0, .08, -d), {'+y': "pavers", '-z': "concrete", '+x': "concrete", '-x': "concrete"})
    for x in (-11.0, -5.0, 5.0, 11.0):
        b.solid((x - 1.6, .08, fz + .8), (x + 1.6, .6, fz + 2.0), "concrete")       # the planter
        b.solid((x - 1.45, .6, fz + .95), (x + 1.45, 1.15, fz + 1.85), "leaf")
        b.solid((x - .9, .45, fz + 3.0), (x + .9, .52, fz + 3.5), "wood")            # the bench
        b.solid((x - .9, .52, fz + 3.45), (x + .9, 1.0, fz + 3.52), "wood")
        for sx in (-.8, .8):
            b.solid((x + sx - .04, .08, fz + 3.05), (x + sx + .04, .45, fz + 3.45), "iron")
    for k in range(6):
        x = 14.0 + k * .45
        b.solid((x - .02, .08, -d - 2.5), (x + .02, .85, -d - 2.46), "iron")
        b.solid((x - .02, .85, -d - 3.3), (x + .02, .89, -d - 2.46), "iron")
        b.solid((x - .02, .08, -d - 3.34), (x + .02, .85, -d - 3.3), "iron")
    return b


# ---------------------------------------------------------------- Verdan architecture
# Verda's own way of building, the one the island grew for itself between the imported styles:
# lime-washed render in island colours on a low plinth, a band of green star tiles (kaheloj) round
# a building's foot, louvred green shutters, round-arched loggias and arcades, roofs of canal tiles
# - terracotta, or the island's own green glaze - and the belvedere, a little lookout tower with
# arched windows and a green pyramid roof, that every Verdan house and block wants a view from.
VERDAN_GREEN = (0, 128, 72)


def verdan_tiles(seed=781):
    """Kaheloj: Verda's glazed wall tiles - green and white squares in a check, each with a little
    four-point star at its heart, in white grout (four tiles a side to a metre)."""
    c = Canvas(color=(232, 230, 222), seed=seed)
    for ty in range(0, TEX, 16):
        for tx in range(0, TEX, 16):
            green = ((tx + ty) // 16) % 2 == 0
            c.rect(tx + 1, ty + 1, tx + 15, ty + 15, VERDAN_GREEN if green else (238, 236, 226), 6)
            ink = (240, 214, 110) if green else (0, 116, 64)
            c.rect(tx + 7, ty + 3, tx + 9, ty + 13, ink)
            c.rect(tx + 3, ty + 7, tx + 13, ty + 9, ink)
            c.rect(tx + 6, ty + 6, tx + 10, ty + 10, ink)
    return c


def barrel_tiles(colour, seed):
    """Canal tiles in rolls down the slope: light along each roll's crown, dark in the channels
    between, a course line every 30 cm."""
    c = Canvas(color=shade(colour, -46), seed=seed)
    for x in range(0, TEX, 8):
        c.rect(x + 1, 0, x + 7, TEX, colour, 6)
        c.rect(x + 3, 0, x + 5, TEX, shade(colour, 24), 4)
    for y in range(0, TEX, 16):
        c.rect(0, y, TEX, y + 2, shade(colour, -34))
    return c


def louvres(colour, seed):
    """A louvred shutter's slats, in light and shade."""
    c = Canvas(color=colour, seed=seed)
    for y in range(0, TEX, 6):
        c.rect(0, y, TEX, y + 2, shade(colour, -32))
        c.rect(0, y + 2, TEX, y + 3, shade(colour, 26))
    c.noise(3)
    return c


def arch_window(wall, seed):
    """A round-arched window as a picture on the wall (32 x 64: the wall's own colour round it), a
    white frame and a glazing bar up the middle."""
    c = Canvas(32, 64, color=wall, seed=seed)
    for y in range(64):
        for x in range(32):
            dx = x - 15.5
            if y >= 16:
                outer, inner = abs(dx) <= 12.5 and y <= 62, abs(dx) <= 10.0 and y <= 59
            else:
                r = math.hypot(dx, y - 16)
                outer, inner = r <= 12.5, r <= 10.0
            if inner and abs(dx) > 1:
                c.px[y * 32 + x] = shade((44, 68, 82), 30 if x + y < 30 else 0)
            elif outer:
                c.px[y * 32 + x] = (244, 242, 236)
    c.noise(3)
    return c


def _vsub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _vdot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def _vcross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _vunit(a):
    n = math.sqrt(_vdot(a, a)) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)


def roof_face(b, material, pts, tile=1.2):
    """One sloping roof face: 3 or 4 points, the eave edge first (pts[0] to pts[1]). It faces up;
    its texture runs along the eave and down the slope."""
    pts = list(pts) + ([pts[2]] if len(pts) == 3 else [])
    e = _vunit(_vsub(pts[1], pts[0]))
    n = _vunit(_vcross(_vsub(pts[1], pts[0]), _vsub(pts[2], pts[0])))
    if n[1] < 0:
        n = tuple(-v for v in n)
    s = _vcross(n, e)
    if s[1] < 0:
        s = tuple(-v for v in s)
    uvs = [(_vdot(_vsub(p, pts[0]), e) / tile, -_vdot(_vsub(p, pts[0]), s) / tile) for p in pts]
    if not facing(pts, n):
        pts, uvs = pts[::-1], uvs[::-1]
    b.raw(material, pts, n, uvs)


def hip_roof(b, material, x0, x1, z0, z1, y, pitch, soffit="trim"):
    """A hipped roof over a rectangle, its eaves at y (a square makes a pyramid), the ridge along
    the longer side, rising `pitch` per metre; a soffit board under the eaves. Returns its top."""
    b.box((x0, y - .12, z0), (x1, y, z1), {'-y': soffit, '+x': soffit, '-x': soffit, '+z': soffit, '-z': soffit})
    hx, hz = (x1 - x0) / 2, (z1 - z0) / 2
    cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
    h = min(hx, hz)
    top = y + h * pitch
    if hx >= hz:
        r0, r1 = (cx - (hx - h), top, cz), (cx + (hx - h), top, cz)
        roof_face(b, material, [(x0, y, z0), (x1, y, z0), r1, r0])
        roof_face(b, material, [(x1, y, z1), (x0, y, z1), r0, r1])
        roof_face(b, material, [(x0, y, z1), (x0, y, z0), r0])
        roof_face(b, material, [(x1, y, z0), (x1, y, z1), r1])
    else:
        r0, r1 = (cx, top, cz - (hz - h)), (cx, top, cz + (hz - h))
        roof_face(b, material, [(x1, y, z0), (x1, y, z1), r1, r0])
        roof_face(b, material, [(x0, y, z1), (x0, y, z0), r0, r1])
        roof_face(b, material, [(x0, y, z0), (x1, y, z0), r0])
        roof_face(b, material, [(x1, y, z1), (x0, y, z1), r1])
    return top


def arcade(b, material, piers, z0, z1, y0, spring, top, pier_w=.6, steps=7):
    """A row of round arches along x between z0 and z1: square piers at the x's in `piers` from y0
    up to `top`, an arch between each two springing at `spring` (its curve in steps, PSX-chunky),
    solid wall over each arch's crown up to `top`."""
    for x in piers:
        b.solid((x - pier_w / 2, y0, z0), (x + pier_w / 2, top, z1), material)
    for a, c in zip(piers, piers[1:]):
        a, c = a + pier_w / 2, c - pier_w / 2
        r, m = (c - a) / 2, (a + c) / 2
        for k in range(steps):
            t0, t1 = k / steps * math.pi / 2, (k + 1) / steps * math.pi / 2
            half = r * math.cos((t0 + t1) / 2)
            for lo, hi in ((a, m - half), (m + half, c)):
                if hi - lo > 1e-3:
                    b.solid((lo, spring + r * math.sin(t0), z0), (hi, spring + r * math.sin(t1), z1), material)
        b.solid((a, spring + r, z0), (c, top, z1), material)


def shutters(b, axis, face, outward, a0, a1, y0, y1, material="shutter"):
    """Louvred shutters folded back flat against the wall either side of a window."""
    half = (a1 - a0) / 2
    lo, hi = sorted((face, face + outward * .07))
    for s0, s1 in ((a0 - .14 - half, a0 - .14), (a1 + .14, a1 + .14 + half)):
        if axis == 'x':
            b.solid((s0, y0, lo), (s1, y1, hi), material)
        else:
            b.solid((lo, y0, s0), (hi, y1, s1), material)


def belvedere(b, x0, x1, z0, z1, y0, height, walls, arch, roof="green_roof"):
    """The belvedere: a square lookout tower from y0 up `height`, an arched window in each face
    near its top, a cornice, a pyramid roof of green glazed tiles."""
    y1 = y0 + height
    b.box((x0, y0, z0), (x1, y1, z1), {s: walls for s in ('+x', '-x', '+z', '-z')})
    cx, cz, half = (x0 + x1) / 2, (z0 + z1) / 2, min(x1 - x0, z1 - z0) * .22
    for (px, pz), n in (((cx, z0), (0, -1)), ((cx, z1), (0, 1)), ((x0, cz), (-1, 0)), ((x1, cz), (1, 0))):
        arch_panel(b, arch, px, pz, n, half, y1 - 1.0 - half * 4, y1 - .9)
    b.solid((x0 - .12, y1 - .25, z0 - .12), (x1 + .12, y1, z1 + .12), "trim")
    return hip_roof(b, roof, x0 - .35, x1 + .35, z0 - .35, z1 + .35, y1, 1.0)


INSULA_COLOURS = {   # render, roof tiles
    "white": ((242, 240, 232), (184, 94, 58)),
    "ochre": ((228, 198, 136), (184, 94, 58)),
    "rose": ((236, 200, 188), (20, 140, 84)),
    "sky": ((192, 214, 226), (184, 94, 58)),
}


def insula_domo(colour, seed):
    """Insula Domo: the Verdan island house (front -Z, 11.5 x 10 m, one storey, enterable). Lime-
    washed render on a low plinth, a band of green star tiles round its foot, louvred green
    shutters at every window; across the front a loggia of three round arches up two steps, a
    terrace with a parapet on its roof, pots of geraniums either side of the steps and the green
    star over the door; a hipped roof of canal tiles (terracotta, or green on the rose house); a
    chimney; and at the back corner the belvedere, the lookout every Verdan house wants, its
    arched windows looking out over the roof."""
    wall, roof_colour = INSULA_COLOURS[colour]
    b = Builder()
    north_glass(b)
    w, d = 5.75, 5.0
    base, storey = .45, 3.4
    top = base + storey
    b.material("render", flat(wall, 4), 2, 2)
    b.material("plaster", flat((226, 220, 206), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("kaheloj", verdan_tiles(seed), 1.0, 1.0)
    b.material("canal", barrel_tiles(roof_colour, seed + 1), 1.2, 1.2)
    b.material("green_roof", barrel_tiles((20, 140, 84), seed + 2), 1.2, 1.2)
    b.material("shutter", louvres(VERDAN_GREEN, seed + 3), .6, .6)
    b.material("arch", arch_window(wall, seed + 4), 1, 1)
    b.material("trim", flat((246, 244, 238), 3), 1, 1)
    b.material("stone", flat((206, 196, 176), 6), 1, 1)
    b.material("terracotta", flat((176, 92, 60), 8), 1, 1)
    b.material("star", flat((0, 150, 64), 2), 1, 1)
    b.material("lamp", flat((255, 236, 170), 2), 1, 1)
    b.material("leaf", flat((60, 120, 56), 8), 1, 1)
    b.material("bloom", flat((214, 60, 70), 10), 1, 1)
    walk_in(b, w, d, [storey], base, ("render",) * 4, "plaster", "floor", (-.6, .6), (1.6, 2.6))
    # The tiles round the foot: whole under the doors' sills, round the doors above.
    band, sill = base + .75, base + NORTH_SLAB
    for z, side in ((-d - .03, '-z'), (d, '+z')):
        b.box((-w - .03, 0, z), (w + .03, sill, z + .03), {side: "kaheloj"})
        gaps = ((-.6, .6),) if side == '-z' else ((1.6, 2.6),)
        x = -w - .03
        for g0, g1 in gaps + ((w + .03, w + .03),):
            if g0 - x > 1e-3:
                b.box((x, sill, z), (g0, band, z + .03), {side: "kaheloj"})
            x = g1
    for x, side in ((-w - .03, '-x'), (w, '+x')):
        b.box((x, 0, -d), (x + .03, band, d), {side: "kaheloj"})
    # Windows with shutters: two at the front (behind the side arches), two each side, two at the back.
    wy0, wy1 = base + .95, base + 2.65
    for c in (-3.8, 3.8):
        window_box(b, 'x', -d, -1, c - .6, c + .6, wy0, wy1)
        shutters(b, 'x', -d, -1, c - .6, c + .6, wy0, wy1)
    for c in (-3.8, -.6):
        window_box(b, 'x', d, 1, c - .6, c + .6, wy0, wy1)
        shutters(b, 'x', d, 1, c - .6, c + .6, wy0, wy1)
    for face, o in ((-w, -1), (w, 1)):
        for c in (-2.4, 2.0):
            window_box(b, 'z', face, o, c - .55, c + .55, wy0, wy1)
            shutters(b, 'z', face, o, c - .55, c + .55, wy0, wy1)
    # The loggia: a tiled floor up two steps, three arches, a low wall at each end, the terrace on
    # its roof behind a parapet.
    lz = -d - 2.6
    b.box((-w, 0, lz), (w, base, -d), {'+y': "terracotta", '-z': "stone", '-x': "stone", '+x': "stone"})
    for k in range(2):
        b.solid((-1.4 - k * .1, 0, lz - .35 * (k + 1)), (1.4 + k * .1, base - (k + 1) * base / 3, lz - .35 * k), "stone")
    arcade(b, "render", (-w + .3, -1.9, 1.9, w - .3), lz, lz + .4, base, base + 1.75, top)
    for x in (-w + .3, -1.9, 1.9, w - .3):
        b.solid((x - .33, base, lz - .03), (x + .33, base + .7, lz + .43), "kaheloj")
    for x0, x1 in ((-w, -w + .3), (w - .3, w)):
        b.solid((x0, base, lz + .4), (x1, base + .9, -d), "render")
    b.box((-w, top, lz), (w, top + .2, -d), {'-y': "plaster", '+y': "terracotta", '-z': "trim", '-x': "trim", '+x': "trim"})
    for lo, hi in (((-w, top + .2, lz), (w, top + .85, lz + .2)), ((-w, top + .2, lz + .2), (-w + .2, top + .85, -d)),
                   ((w - .2, top + .2, lz + .2), (w, top + .85, -d))):
        b.solid(lo, hi, "render")
    b.solid((-w - .05, top + .85, lz - .05), (w + .05, top + .95, lz + .25), "trim")
    star(b, "star", 0, base + 3.0, -d - .02, .3, .12)
    b.solid((.95, base + 2.1, -d - .16), (1.15, base + 2.4, -d), "lamp")
    for x in (-2.0, 2.0):   # the pots of geraniums either side of the steps
        b.solid((x - .35, 0, lz - .75), (x + .35, .55, lz - .05), "terracotta")
        b.solid((x - .4, .55, lz - .8), (x + .4, .95, lz), "leaf")
        for k in range(3):
            b.solid((x - .3 + k * .22, .9, lz - .55), (x - .16 + k * .22, 1.02, lz - .25), "bloom")
    # The roof: canal tiles on a hip, eaves out over the sides and back (the loggia's terrace in
    # front), a chimney; the belvedere at the back +x corner, through the roof.
    hip_roof(b, "canal", -w - .45, w + .45, -d - .05, d + .45, top + .2, .45)
    b.solid((-w + 1.0, top, 1.6), (-w + 1.75, top + 3.1, 2.35), "render")
    b.solid((-w + .9, top + 3.1, 1.5), (-w + 1.85, top + 3.25, 2.45), "terracotta")
    belvedere(b, w - 3.6, w - .6, d - 3.6, d - .6, top, 4.4, "render", "arch")
    return b


ARKADA_SCHEMES = {   # the west stairwell's render, the east one's
    "a": ((228, 198, 136), (236, 200, 188)),   # ochre and rose
    "b": ((192, 214, 226), (242, 240, 232)),   # sea blue and white
}


ARKADA_DOOR = 6.8      # each family's front and back door, this far either side of the party wall
ARKADA_STAIR_Z0 = -3.5    # the flights run along Z from here, against the party wall


def arkada_lane(sx, flight):
    """X span of the lane flight `flight` climbs in, in the home on side sx (-1 west, +1 east):
    two 1.3 m lanes against the party wall, the first flight in the inner one."""
    inner = .125 + 1.3 * (flight % 2)
    return tuple(sorted((sx * inner, sx * (inner + 1.3))))


def arkada_flight_z(flight, heights):
    """Z span of a flight: 0.2 m risers, 0.28 m treads; even flights climb +Z, odd ones -Z."""
    run = int(round(heights[flight] / .2)) * .28
    return ARKADA_STAIR_Z0, ARKADA_STAIR_Z0 + run


LA_RINGO_W, LA_RINGO_D = 13.0, 8.0     # the bar's half width and half depth (front -Z); keep in step with world::highways
LA_RINGO_FLOOR = .3                    # the bar's floor (base 0.1 + the 0.2 m slab), a step up from the forecourt


def la_ringo(walls, seed):
    """La Ringo: the ring road's bar and grill, the truckers' brotherhood's home - Verdan Art Deco
    (front -Z, 26 x 16 m, one tall storey, enterable, its windows real openings). Lime-render walls on a plinth of
    green star tiles, rounded corner drums, fluted pilasters, three green speed lines and a stepped
    parapet; over the door a stepped tower with fins and the ring itself, and a deco canopy. Inside:
    the bar along the back with its stools and back bar, booths down the west wall, a pool table, a
    jukebox, the grill behind a half wall, and the brotherhood's long table. Out in front a paved
    forecourt (a sunburst of green tile from the door, planters, benches, deco lamps and the Ring on
    its plinth); off the east side an open terrace with picnic tables, a barbecue drum and lights on
    poles, for the rigs' drivers."""
    b = Builder()
    w, d, base, slab = LA_RINGO_W, LA_RINGO_D, .1, NORTH_SLAB
    floor_y, top = base + slab, 5.2
    b.material("render", flat(walls, 4), 2, 2)
    b.material("plaster", flat((228, 220, 204), 4), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("checker", deco_floor(seed), 1.2, 1.2)
    b.material("kaheloj", verdan_tiles(seed + 1), 1.0, 1.0)
    b.material("green", flat(VERDAN_GREEN, 3), 1, 1)
    b.material("trim", flat((246, 242, 230), 3), 1, 1)
    b.material("gold", flat((214, 172, 70), 4), 1, 1)
    b.material("neon", flat((255, 226, 120), 1), 1, 1)
    b.material("red_neon", flat((236, 60, 52), 1), 1, 1)
    b.material("pavers", pavers(), 2, 2)
    b.material("stone", flat((206, 196, 176), 6), 1, 1)
    b.material("dark_wood", flat((86, 54, 34), 6), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("leather", flat((150, 36, 40), 6), 1, 1)
    b.material("felt", flat((22, 110, 64), 6), 1, 1)
    b.material("steel", flat((150, 152, 150), 4), 1, 1)
    b.material("iron", flat((40, 44, 42), 3), 1, 1)
    b.material("soil", flat((92, 70, 50), 10), 1, 1)
    b.material("leaf", flat((60, 120, 56), 10), 1, 1)
    b.material("bottle_a", flat((60, 130, 70), 6), 1, 1)
    b.material("bottle_b", flat((150, 90, 40), 6), 1, 1)
    b.material("lamp", flat((255, 236, 170), 2), 1, 1)

    # ---- the walls: open windows (real openings, to look out of and shoot out of) between the
    # pilasters on the front and both sides; the back wall solid behind the bar and the grill.
    sill, head = floor_y + 1.1, floor_y + 3.0
    front_w = [(x0, x1, sill, head) for x0, x1 in ((-12.2, -10.2), (-9.0, -6.5), (6.5, 9.0), (10.2, 12.2))]
    west_w = [(z0, z1, sill, head) for z0, z1 in ((-7.0, -4.6), (-3.4, -.8), (.8, 3.4), (4.6, 7.0))]
    east_w = [(z0, z1, sill, head) for z0, z1 in ((-7.0, -4.6), (-3.4, -1.5), (1.5, 3.0), (4.6, 7.0))]
    walk_in(b, w, d, [top - floor_y], base, ("render",) * 4, "plaster", "checker", (-1.2, 1.2),
            back_door=(8.6, 10.0), openings=front_w, side_openings=west_w,
            east_openings=east_w + [(-1.0, 1.0, floor_y, floor_y + 2.4)])
    opening_trim(b, 'x', -d, -1, front_w, "green")
    opening_trim(b, 'z', -w, -1, west_w, "green")
    opening_trim(b, 'z', w, 1, east_w, "green")
    o = .26   # just proud of the walls
    # Plinth of star tiles to 1 m, round the walls, gapped at the doors.
    for x0, x1 in ((-w, -1.2), (1.2, w)):
        b.box((x0, 0, -d - o), (x1, 1.0, -d), {'-z': "kaheloj", '+y': "green"})
    for x0, x1 in ((-w, 8.6), (10.0, w)):
        b.box((x0, 0, d), (x1, 1.0, d + o), {'+z': "kaheloj", '+y': "green"})
    b.box((-w - o, 0, -d), (-w, 1.0, d), {'-x': "kaheloj", '+y': "green"})
    for z0, z1 in ((-d, -1.0), (1.0, d)):
        b.box((w, 0, z0), (w + o, 1.0, z1), {'+x': "kaheloj", '+y': "green"})
    # Three green speed lines round the front and the sides, a gold one under them.
    for k, y in enumerate((3.6, 3.95, 4.3)):
        m = "green"
        b.box((-w - .12, y, -d - .12), (w + .12, y + .16, -d), {'-z': m, '+y': m, '-y': m})
        b.box((-w - .12, y, -d), (-w, y + .16, d), {'-x': m, '+y': m, '-y': m})
        b.box((w, y, -d), (w + .12, y + .16, d), {'+x': m, '+y': m, '-y': m})
    b.box((-w - .08, 3.3, -d - .08), (w + .08, 3.4, -d), {'-z': "gold", '-y': "gold"})
    # Stepped parapet with a cream coping all round; higher over the corners.
    b.box((-w, top, -d), (w, top + .7, -d + .25), {'-z': "render", '+z': "render", '+y': "trim"})
    b.box((-w, top, d - .25), (w, top + .7, d), {'+z': "render", '-z': "render", '+y': "trim"})
    for x in (-w, w - .25):
        b.box((x, top, -d), (x + .25, top + .7, d), {'+x': "render", '-x': "render", '+y': "trim"})
    for sx in (-1, 1):
        for sz in (-1, 1):
            cx, cz = sx * w, sz * d
            # Rounded corner drums, a band of green near the top, a stepped cap.
            b.ring("render", cx, cz, .7, .7, 0, top + 1.2, 20)
            b.ring("kaheloj", cx, cz, .72, .72, 0, 1.0, 20)
            b.ring("green", cx, cz, .74, .74, 3.6, 4.46, 20)
            b.ring("trim", cx, cz, .78, .55, top + 1.2, top + 1.5, 20, top_cap=True)
    # Fluted pilasters down the front and the sides, each with a stepped cap over the parapet.
    def pilaster(x, z, axis, outward):
        for k, off in enumerate((-.22, 0, .22)):
            h = top + .9 + (.25 if k == 1 else 0)
            if axis == 'x':
                lo, hi = (x + off - .08, 1.0, z - (.18 if outward < 0 else 0)), (x + off + .08, h, z + (.18 if outward > 0 else 0))
            else:
                lo, hi = (x - (.18 if outward < 0 else 0), 1.0, z + off - .08), (x + (.18 if outward > 0 else 0), h, z + off + .08)
            b.solid(lo, hi, "trim")
    for x in (-9.5, -6.0, 6.0, 9.5):
        pilaster(x, -d, 'x', -1)
        pilaster(x, d, 'x', 1)
    for z in (-4.0, 4.0):
        pilaster(-w, z, 'z', -1)
        pilaster(w, z, 'z', 1) if abs(z) > 1.5 else None

    # ---- the entrance tower over the door: stepped, finned, the Ring on its face
    tw, tz0, tz1 = 3.2, -d - .6, -d + 3.0
    b.box((-tw, 3.3, tz0), (tw, top, -d), {'-z': "render", '+x': "render", '-x': "render", '-y': "render"})
    for k, (half, y0, y1) in enumerate(((tw, top, 10.2), (tw - .8, 10.2, 11.4), (tw - 1.6, 11.4, 12.5))):
        z0 = tz0 + k * .35
        b.box((-half, y0, z0), (half, y1, tz1 - k * .4), {s: "render" for s in ('-z', '+z', '+x', '-x')} | {'+y': "trim"})
    b.box((-.35, 12.5, tz0 + .7), (.35, 13.6, tz0 + 1.3), {s: "gold" for s in ALL_SIDES})   # the finial
    # Fins up the tower's face, either side of the Ring.
    for x in (-2.7, -2.25, 2.25, 2.7):
        b.box((x - .09, 3.3, tz0 - .28), (x + .09, 10.6, tz0), {'-z': "trim", '+x': "trim", '-x': "trim", '+y': "trim"})
    # Door jambs: stepped piers of star tiles and green.
    for sx in (-1, 1):
        b.box((sx * 1.2 if sx > 0 else -2.2, 0, tz0), (2.2 if sx > 0 else -1.2, 3.3, -d), {'-z': "kaheloj", '+x': "kaheloj", '-x': "kaheloj"})
        b.box((sx * 2.2 if sx > 0 else -tw, 0, tz0 + .2), (tw if sx > 0 else -2.2, 3.3, -d), {'-z': "green", '+x': "green", '-x': "green"})
    # The Ring: a green and gold hoop on the tower, neon inside it.
    cy, r0, r1, n = 7.5, 1.35, 1.75, 28
    for k in range(n):
        a0, a1 = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
        pts = lambda r, a: (r * math.cos(a), cy + r * math.sin(a))
        (x0, y0), (x1, y1), (x2, y2), (x3, y3) = pts(r0, a0), pts(r0, a1), pts(r1, a1), pts(r1, a0)
        zf = tz0 - .3
        b.raw("green" if k % 2 else "gold", [(x0, y0, zf), (x1, y1, zf), (x2, y2, zf), (x3, y3, zf)], (0, 0, -1), [(0, 0), (1, 0), (1, 1), (0, 1)])
        b.raw("neon", [(x0 * .8, cy + (y0 - cy) * .8, zf + .02), (x1 * .8, cy + (y1 - cy) * .8, zf + .02),
                       (x1 * .92, cy + (y1 - cy) * .92, zf + .02), (x0 * .92, cy + (y0 - cy) * .92, zf + .02)], (0, 0, -1), [(0, 0), (1, 0), (1, 1), (0, 1)])
    b.box((-1.6, 4.4, tz0 - .3), (1.6, 4.75, tz0), {'-z': "red_neon", '+y': "trim", '-y': "trim"})   # under the Ring: the name board (its words: Signage)
    # The canopy over the door: a deco slab with rounded ends, green fascia, lit underneath.
    cz0 = -d - 2.6
    b.box((-2.6, 3.0, cz0), (2.6, 3.22, tz0), {'+y': "trim", '-y': "lamp", '-z': "green", '+x': "green", '-x': "green"})
    for sx in (-1, 1):
        b.ring("green", sx * 2.6, (cz0 + tz0) / 2, 1.0, 1.0, 3.0, 3.22, 16, top_cap=True)
    for x in (-1.8, 0, 1.8):
        b.box((x - .5, 2.96, cz0 + .4), (x + .5, 3.0, cz0 + 1.2), {'-y': "neon"})

    # ---- inside
    fy = floor_y
    # The bar along the back: a dark wood counter with a gold rail and a cream top, stools before it.
    bx0, bx1, bz = -11.0, -1.0, 4.0
    b.box((bx0, fy, bz), (bx1, fy + 1.1, bz + .7), {'-z': "dark_wood", '+x': "dark_wood", '-x': "dark_wood", '+y': "trim"})
    b.box((bx0, fy + .2, bz - .12), (bx1, fy + .26, bz), {'-z': "gold", '+y': "gold"})
    for i in range(9):
        x = bx0 + .8 + i * 1.1
        b.ring("steel", x, bz - .55, .05, .05, fy, fy + .72, 8)
        b.ring("leather", x, bz - .55, .22, .22, fy + .72, fy + .82, 12, top_cap=True)
    # The back bar: shelves of bottles against the back wall, a mirror band of gold.
    b.box((bx0, fy, d - .75), (bx1, fy + .9, d - .25), {'-z': "dark_wood", '+y': "trim", '+x': "dark_wood", '-x': "dark_wood"})
    for k, y in enumerate((fy + 1.5, fy + 2.1)):
        b.box((bx0, y, d - .5), (bx1, y + .06, d - .25), {'+y': "dark_wood", '-z': "dark_wood", '-y': "dark_wood"})
        for i in range(24):
            x = bx0 + .25 + i * .41
            b.solid((x, y + .06, d - .44), (x + .12, y + .4 + (i % 3) * .04, d - .32), "bottle_a" if (i + k) % 3 else "bottle_b")
    b.box((bx0, fy + 2.7, d - .27), (bx1, fy + 3.1, d - .25), {'-z': "gold"})
    # Booths down the west wall: high red benches back to back, a table between.
    for zc in (-6.0, -3.0, 0.0):
        for zb in (zc - .85, zc + .85):
            b.box((-w + .25, fy, zb - .3), (-w + 2.3, fy + .48, zb + .3), {s: "leather" for s in ('+y', '-z', '+z', '+x')})
            back_z = zb - .3 if zb < zc else zb + .1
            b.box((-w + .25, fy, back_z), (-w + 2.3, fy + 1.3, back_z + .2), {s: "leather" for s in ('+y', '-z', '+z', '+x')})
        b.box((-w + .25, fy + .72, zc - .45), (-w + 1.9, fy + .78, zc + .45), {s: "dark_wood" for s in ALL_SIDES})
        b.ring("steel", -w + 1.2, zc, .05, .05, fy, fy + .72, 8)
    # The pool table, the lamp over it.
    px, pz = 1.0, -2.0
    b.box((px - 1.35, fy + .62, pz - .75), (px + 1.35, fy + .82, pz + .75), {'+y': "felt", '-z': "dark_wood", '+z': "dark_wood", '+x': "dark_wood", '-x': "dark_wood"})
    for sx in (-1, 1):
        for sz in (-1, 1):
            b.solid((px + sx * 1.15 - .09, fy, pz + sz * .55 - .09), (px + sx * 1.15 + .09, fy + .62, pz + sz * .55 + .09), "dark_wood")
    b.box((px - .9, top - 1.6, pz - .2), (px + .9, top - 1.45, pz + .2), {'-y': "lamp", '+y': "green", '-z': "green", '+z': "green"})
    # The jukebox by the door: a rounded top, the neon arch.
    jx, jz = -4.5, -d + .7
    b.box((jx - .5, fy, jz - .35), (jx + .5, fy + 1.3, jz + .35), {'+z': "dark_wood", '-z': "dark_wood", '+x': "dark_wood", '-x': "dark_wood"})
    b.box((jx - .42, fy + .6, jz + .35), (jx + .42, fy + 1.25, jz + .37), {'+z': "red_neon"})
    b.ring("gold", jx, jz, .5, .5, fy + 1.3, fy + 1.45, 14, top_cap=True)
    # The grill behind a half wall in the back corner (the back door out of it).
    b.box((1.0, fy, 3.2), (w - .25, fy + 1.15, 3.45), {s: "kaheloj" for s in ('-z', '+z', '-x')} | {'+y': "trim"})
    b.box((4.0, fy, d - 1.0), (8.0, fy + .95, d - .25), {'-z': "steel", '+y': "iron", '+x': "steel", '-x': "steel"})
    b.box((4.2, fy + 2.4, d - 1.1), (7.8, fy + 3.0, d - .25), {'-z': "steel", '-y': "steel", '+x': "steel", '-x': "steel"})
    b.box((11.0, fy, d - 1.0), (w - .25, fy + 1.9, d - .25), {'-z': "steel", '-x': "steel", '+y': "steel"})   # the fridge
    # The brotherhood's long table by the terrace door, benches both sides, their plates on the wall.
    tx0, tx1, tzc = 4.0, 11.0, -5.2
    b.box((tx0, fy + .72, tzc - .5), (tx1, fy + .8, tzc + .5), {s: "wood" for s in ALL_SIDES})
    for x in (tx0 + .3, tx1 - .3):
        b.solid((x - .1, fy, tzc - .4), (x + .1, fy + .72, tzc + .4), "dark_wood")
    for zb in (tzc - .95, tzc + .95):
        b.box((tx0, fy, zb - .2), (tx1, fy + .45, zb + .2), {s: "wood" for s in ('+y', '-z', '+z', '+x', '-x')})
    for i in range(10):
        x = 3.2 + i * .9
        b.box((x, fy + 3.3 + (i % 2) * .4, -d + .25), (x + .62, fy + 3.62 + (i % 2) * .4, -d + .27),
              {'+z': ("gold", "green", "red_neon", "trim")[i % 4]})
    # Deco lamps along the ceiling.
    for x in (-9.0, -4.5, 4.5, 9.0):
        for z in (-4.0, 1.5):
            b.box((x - .45, top - .35, z - .45), (x + .45, top - .25, z + .45), {'-y': "lamp", '-z': "gold", '+z': "gold", '+x': "gold", '-x': "gold"})

    # ---- the forecourt: paving from the bar to the car park's kerb
    fz0, fz1, fx0, fx1 = -16.0, -d, -w - .8, w + 8.0
    b.box((fx0, -.3, fz0), (fx1, .15, fz1 - .3), {'+y': "pavers", '-z': "stone", '+x': "stone", '-x': "stone"})
    b.box((fx0, -.3, fz1 - .3), (-w, .15, d), {'+y': "pavers", '-x': "stone", '+z': "stone"})   # round the west end
    # A sunburst of green tile from the door, a ring of it round the sunburst's foot.
    for k in range(9):
        a = math.pi * (k + .5) / 9
        ux, uz = math.cos(a), -math.sin(a)
        for r in range(4):
            rr = 2.4 + r * 1.3
            if rr * abs(uz) > 7.4:
                break
            cx, cz = ux * rr, -d - .6 + uz * rr
            b.box((cx - .18, .15, cz - .18), (cx + .18, .155, cz + .18), {'+y': "green"})
    for x0, x1 in ((fx0 + .4, -1.4), (1.4, fx1 - .4)):
        b.box((x0, .15, fz0 + .4), (x1, .155, fz0 + .7), {'+y': "kaheloj"})
    # Planters (green-tiled drums with shrubs), benches facing the door, deco lamp posts.
    for x in (-7.5, 7.5):
        b.ring("kaheloj", x, -12.0, 1.2, 1.2, .15, .75, 20)
        b.ring("trim", x, -12.0, 1.3, 1.3, .75, .85, 20, top_cap=False)
        b.box((x - 1.05, .7, -13.05), (x + 1.05, .8, -10.95), {'+y': "soil"})
        b.ring("leaf", x, -12.0, 1.0, .2, .8, 2.2, 12)
        for side in (-1, 1):
            bx = x + side * 2.4
            b.box((bx - .9, .15, -12.25), (bx + .9, .6, -11.75), {s: "wood" for s in ('+y', '-z', '+z', '+x', '-x')})
            b.solid((bx - .9, .6, -11.75), (bx + .9, 1.05, -11.65), "wood")
    for x in (-3.2, 3.2, -11.5, 11.5, 19.5):
        b.ring("iron", x, -15.3, .12, .09, .15, 3.8, 10)
        b.ring("gold", x, -15.3, .2, .2, 3.8, 3.9, 12)
        b.ring("lamp", x, -15.3, .28, .28, 3.9, 4.4, 12, top_cap=True)
        b.ring("gold", x, -15.3, .3, .05, 4.4, 4.7, 12)
    # The Ring on its plinth by the car park: the brotherhood's mark, three metres across.
    rx, rz = -10.0, -12.2
    b.box((rx - .9, .15, rz - .6), (rx + .9, 1.1, rz + .6), {s: "kaheloj" for s in ('-z', '+z', '+x', '-x')} | {'+y': "trim"})
    for k in range(32):
        a0, a1 = 2 * math.pi * k / 32, 2 * math.pi * (k + 1) / 32
        for zz, nz in ((rz - .2, -1), (rz + .2, 1)):
            q = [(1.5 * math.cos(a0) + rx, 2.65 + 1.5 * math.sin(a0), zz), (1.5 * math.cos(a1) + rx, 2.65 + 1.5 * math.sin(a1), zz),
                 (1.15 * math.cos(a1) + rx, 2.65 + 1.15 * math.sin(a1), zz), (1.15 * math.cos(a0) + rx, 2.65 + 1.15 * math.sin(a0), zz)]
            b.raw("steel" if k % 4 else "gold", q if nz > 0 else q[::-1], (0, 0, nz), [(0, 0), (1, 0), (1, 1), (0, 1)])

    # ---- the terrace off the east side: open, for the drivers off the rigs
    ex0, ex1, ez0, ez1 = w, w + 8.0, -d, d
    b.box((ex0, -.3, ez0), (ex1, floor_y, ez1), {'+y': "wood", '+x': "stone", '+z': "stone"})
    # A low deco balustrade round it, open to the forecourt in the middle.
    for z0, z1 in ((ez0 + 2.2, ez1 - .1),):
        b.box((ex1 - .2, floor_y, z0), (ex1, floor_y + .9, z1), {s: "trim" for s in ALL_SIDES})
    b.box((ex0 + .7, floor_y, ez1 - .2), (ex1, floor_y + .9, ez1), {s: "trim" for s in ALL_SIDES})
    b.box((ex0 + .7, floor_y, ez0), (ex0 + 2.8, floor_y + .9, ez0 + .2), {s: "trim" for s in ALL_SIDES})
    b.box((ex0 + 5.2, floor_y, ez0), (ex1, floor_y + .9, ez0 + .2), {s: "trim" for s in ALL_SIDES})
    for k in range(3):   # the steps down to the forecourt, in the gap
        b.box((ex0 + 2.8, floor_y - (k + 1) * .1 - .1, ez0 - .3 * (k + 1)), (ex0 + 5.2, floor_y - (k + 1) * .1, ez0 - .3 * k), {'+y': "stone", '-z': "stone"})
    # Picnic tables, a barbecue drum, lights strung on poles.
    for zc in (-4.5, -.5, 3.5):
        xc = ex0 + 4.6
        b.box((xc - 1.0, floor_y + .72, zc - .4), (xc + 1.0, floor_y + .78, zc + .4), {s: "wood" for s in ALL_SIDES})
        for zb in (zc - .75, zc + .75):
            b.box((xc - 1.0, floor_y + .42, zb - .15), (xc + 1.0, floor_y + .46, zb + .15), {s: "wood" for s in ALL_SIDES})
        for sx in (-1, 1):
            b.solid((xc + sx * .8 - .05, floor_y, zc - .9), (xc + sx * .8 + .05, floor_y + .74, zc + .9), "dark_wood")
    b.ring("iron", ex1 - 1.0, ez1 - 1.2, .45, .45, floor_y + .6, floor_y + 1.1, 14, top_cap=True)
    for sx in (-1, 1):
        b.solid((ex1 - 1.0 + sx * .3 - .03, floor_y, ez1 - 1.23), (ex1 - 1.0 + sx * .3 + .03, floor_y + .6, ez1 - 1.17), "iron")
    poles = [(ex1 - .3, ez0 + 2.4), (ex1 - .3, ez1 - .3), (ex0 + 1.0, ez1 - .3)]
    for x, z in poles:
        b.ring("iron", x, z, .07, .07, floor_y, floor_y + 3.6, 8)
    for (xa, za), (xb, zb) in zip(poles, poles[1:]):
        for t in range(1, 9):
            f = t / 9
            x, z = xa + (xb - xa) * f, za + (zb - za) * f
            y = floor_y + 3.5 - math.sin(f * math.pi) * .5
            b.solid((x - .07, y - .14, z - .07), (x + .07, y, z + .07), "lamp")
    return b


def deco_floor(seed):
    """The bar's floor: black and cream tiles in a check, a green border to each."""
    c = Canvas(color=(30, 32, 30), seed=seed)
    for ty in range(0, TEX, 32):
        for tx in range(0, TEX, 32):
            light = ((tx + ty) // 32) % 2 == 0
            c.rect(tx + 1, ty + 1, tx + 31, ty + 31, (232, 226, 206) if light else (34, 36, 34), 5)
    return c


def arkada_bloko(scheme, seed):
    """Arkada Bloko: the Verdan housing block (front -Z, 30.6 x 12 m, four storeys, enterable). Two
    stairwells' worth of flats, each half rendered in its own colour, over an arcade - ten square
    piers, nine round arches - that roofs the pavement and the ground-floor flats' windows, the
    piers' feet in green star tiles and the door in the middle arch under the green star. The
    arcade's roof is the first floor's long terrace behind an iron railing; above it tall windows
    with green louvred shutters, every other one a little iron balcony with geraniums. A frieze of
    star tiles under a deep cornice, a hipped roof of green glazed canal tiles, chimneys, and at
    each end a belvedere, the lookout towers that mark a Verdan street."""
    left, right = ARKADA_SCHEMES[scheme]
    b = Builder()
    north_glass(b)
    bays, bay = 9, 3.4
    w, d = bays * bay / 2, 6.0
    base, slab = .3, NORTH_SLAB
    heights = [3.6, 3.1, 3.1, 3.1]
    levels = [base]
    for h in heights:
        levels.append(levels[-1] + h)
    top = levels[-1]
    b.material("render_a", flat(left, 4), 2, 2)
    b.material("render_b", flat(right, 4), 2, 2)
    b.material("plaster", flat((226, 220, 206), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("kaheloj", verdan_tiles(seed), 1.0, 1.0)
    b.material("green_roof", barrel_tiles((20, 140, 84), seed + 2), 1.2, 1.2)
    b.material("shutter", louvres(VERDAN_GREEN, seed + 3), .6, .6)
    b.material("arch_a", arch_window(left, seed + 4), 1, 1)
    b.material("arch_b", arch_window(right, seed + 5), 1, 1)
    b.material("trim", flat((246, 244, 238), 3), 1, 1)
    b.material("stone", flat((206, 196, 176), 6), 1, 1)
    b.material("pavers", pavers(), 2, 2)
    b.material("terracotta", flat((176, 92, 60), 8), 1, 1)
    b.material("star", flat((0, 150, 64), 2), 1, 1)
    b.material("iron", flat((40, 44, 42), 3), 1, 1)
    b.material("lamp", flat((255, 236, 170), 2), 1, 1)
    b.material("leaf", flat((60, 120, 56), 8), 1, 1)
    b.material("bloom", flat((214, 60, 70), 10), 1, 1)
    b.material("dark_wood", flat((92, 62, 40), 6), 1, 1)
    b.material("linen", flat((232, 226, 210), 4), 1, 1)
    b.material("quilt_a", flat(left, 8), 1, 1)
    b.material("quilt_b", flat(right, 8), 1, 1)
    b.material("counter", flat((196, 190, 178), 4), 1, 1)
    b.material("stair", flat((96, 84, 72), 5), 1, 1)
    render = lambda x: "render_b" if x > 0 else "render_a"
    centres = [-w + bay * (i + .5) for i in range(bays)]
    t, door_c = .25, ARKADA_DOOR
    # Two family homes side by side, a party wall between them (x = 0): each its own front door
    # under an arch, its own back door, its own stairs up four floors. Every window is a real
    # opening (no glass) to look out of and shoot out of; the French windows open onto the
    # terrace over the arcade and onto the balconies.
    front, back, ends = {-1: [], 1: []}, {-1: [], 1: []}, []
    for sx in (-1, 1):
        dc = sx * door_c
        front[sx].append((dc - .9, dc + .9, base + slab, base + slab + 2.4))
        back[sx].append((dc - .7, dc + .7, base + slab, base + slab + 2.3))
    for i, c in enumerate(centres):
        if abs(c) < 1:
            continue
        sx = 1 if c > 0 else -1
        if abs(abs(c) - door_c) > 1:
            front[sx].append((c - .75, c + .75, base + 1.2, base + 2.9))
            back[sx].append((c - .6, c + .6, base + 1.2, base + 2.8))
        for f in (1, 2, 3):
            y = levels[f]
            back[sx].append((c - .6, c + .6, y + .95, y + 2.45))
            if f == 1 or (i + f) % 2 == 0:
                front[sx].append((c - .6, c + .6, y + slab + .05, y + 2.55))
            else:
                front[sx].append((c - .6, c + .6, y + .9, y + 2.5))
    for f in range(4):
        for zc in (-2.6, 2.6):
            ends.append((zc - .55, zc + .55, levels[f] + 1.0, levels[f] + 2.4))
    for sx in (-1, 1):
        span = (-w, -t / 2) if sx < 0 else (t / 2, w)
        wall_with_openings(b, 'x', -d, span, top, t, front[sx], render(sx), "plaster", -1)
        wall_with_openings(b, 'x', d, span, top, t, back[sx], render(sx), "plaster", 1)
        wall_with_openings(b, 'z', sx * w, (-d + t, d - t), top, t, ends, render(sx), "plaster", sx)
        opening_trim(b, 'x', -d, -1, [o for o in front[sx] if o[2] > base + .5], "trim")
        opening_trim(b, 'x', d, 1, [o for o in back[sx] if o[2] > base + .5], "trim")
        opening_trim(b, 'z', sx * w, sx, ends, "trim")
    b.solid((-t / 2, 0, -d), (t / 2, top, d), "render_a")   # the party wall, its ends in the facade
    b.box((-t / 2 - .01, base + slab, -d + t), (t / 2 + .01, top, d - t), {'-x': "plaster", '+x': "plaster"})
    # Floors: solid under the ground floor; each upper floor open over the flight that arrives at
    # it, an iron rail round the hole; the roof slab.
    b.box((-w + t, 0, -d + t), (w - t, base + slab, d - t), {'+y': "floor"})
    for f in range(1, 5):
        y = levels[f]
        for sx in (-1, 1):
            x0, x1 = (-w + t, -t / 2) if sx < 0 else (t / 2, w - t)
            if f == 4:
                b.box((x0, y, -d + t), (x1, y + slab, d - t), {'+y': "roof", '-y': "plaster"})
                continue
            hx0, hx1 = arkada_lane(sx, f - 1)
            hz0, hz1 = arkada_flight_z(f - 1, heights)
            slab_with_holes(b, x0, x1, -d + t, d - t, y, slab, [(hx0, hx1, hz0, hz1)], "floor", "plaster")
            # The rail: along the hole's room side, and across the end the flight below starts at.
            fy = y + slab
            room = hx1 if sx > 0 else hx0
            b.solid((room - .03, fy, hz0), (room + .03, fy + .95, hz1), "iron")
            start = hz0 if (f - 1) % 2 == 0 else hz1
            b.solid((hx0, fy, start - .03), (hx1, fy + .95, start + .03), "iron")
    # The stairs: three switchback flights in each home, against the party wall.
    for sx in (-1, 1):
        for f in range(3):
            x0, x1 = arkada_lane(sx, f)
            n = int(round(heights[f] / .2))
            rise = heights[f] / n
            foot = levels[f] + slab
            z0, z1 = arkada_flight_z(f, heights)
            for k in range(n):
                za = z0 + k * .28 if f % 2 == 0 else z1 - (k + 1) * .28
                b.solid((x0, foot, za), (x1, foot + (k + 1) * rise - (slab if k == n - 1 else 0), za + .28), "stair")
    # Three generations to a house: a long family table and the kitchen on the ground floor, beds
    # and a wardrobe on every floor upstairs.
    for sx in (-1, 1):
        def span(a, c):
            return min(sx * a, sx * c), max(sx * a, sx * c)
        fy = base + slab
        tx0, tx1 = span(4.5, 10.5)
        b.solid((tx0, fy + .7, -.6), (tx1, fy + .76, .6), "dark_wood")
        for xx in (tx0 + .1, tx1 - .18):
            for zz in (-.5, .42):
                b.solid((xx, fy, zz), (xx + .08, fy + .7, zz + .08), "dark_wood")
        for zz in (-1.35, 1.0):
            b.solid((tx0 + .3, fy + .42, zz), (tx1 - .3, fy + .47, zz + .35), "dark_wood")
            for xx in (tx0 + .4, tx1 - .5):
                b.solid((xx, fy, zz + .1), (xx + .1, fy + .42, zz + .25), "dark_wood")
        kx0, kx1 = span(9.5, 14.6)
        b.solid((kx0, fy, d - t - .65), (kx1, fy + .9, d - t), "counter")
        for f in (1, 2, 3):
            fy = levels[f] + slab
            for bx in (5.2, 10.4):
                x0, x1 = span(bx, bx + 1.9)
                b.solid((x0, fy, 3.4), (x1, fy + .42, d - t - .1), "dark_wood")
                b.solid((x0 + .05, fy + .42, 3.45), (x1 - .05, fy + .55, d - t - .6), "quilt_b" if sx > 0 else "quilt_a")
                b.solid((x0 + .1, fy + .42, d - t - .6), (x1 - .1, fy + .6, d - t - .15), "linen")
                b.solid((x0, fy, d - t - .1), (x1, fy + 1.0, d - t), "dark_wood")
            wx0, wx1 = span(13.4, w - t)
            b.solid((wx0, fy, -1.0), (wx1, fy + 2.0, 1.0), "dark_wood")
    # Star tiles round the foot (whole under the door sills, round the doors above).
    band, sill = base + 1.0, base + slab
    for z, side, half in ((-d - .03, '-z', .9), (d + .02, '+z', .7)):
        b.box((-w - .03, 0, z), (w + .03, sill, z + .03), {side: "kaheloj"})
        cuts = [-w - .03, -door_c - half, -door_c + half, door_c - half, door_c + half, w + .03]
        for k in (0, 2, 4):
            b.box((cuts[k], sill, z), (cuts[k + 1], band, z + .03), {side: "kaheloj"})
    for x, side in ((-w - .03, '-x'), (w, '+x')):
        b.box((x, 0, -d), (x + .03, band, d), {side: "kaheloj"})
    # The arcade: paving, ten piers and nine arches, tiles round the piers' feet, its ceiling,
    # and the first floor's terrace on top behind an iron railing.
    az = -d - 3.0
    b.box((-w, 0, az), (w, .12, -d), {'+y': "pavers", '-z': "stone", '-x': "stone", '+x': "stone"})
    piers = [-w + bay * k for k in range(bays + 1)]
    piers[0] += .35
    piers[-1] -= .35
    for k in range(bays):
        a, c = piers[k], piers[k + 1]
        arcade(b, render((a + c) / 2), (a, c), az, az + .4, .12, 2.2, levels[1], pier_w=.7)
    for x in piers:
        b.solid((x - .38, .12, az - .03), (x + .38, 1.1, az + .43), "kaheloj")
    b.box((-w, levels[1], az), (w, levels[1] + slab, -d), {'-y': "plaster", '+y': "terracotta", '-z': "trim", '-x': "trim", '+x': "trim"})
    rail = levels[1] + slab
    b.solid((-w, rail + .95, az + .02), (w, rail + 1.02, az + .1), "iron")
    for x0 in (-w, w - .08):
        b.solid((x0, rail + .95, az + .02), (x0 + .08, rail + 1.02, -d), "iron")
    x = -w + .1
    while x < w:
        b.solid((x - .02, rail, az + .04), (x + .02, rail + .95, az + .08), "iron")
        x += .5
    star(b, "star", 0, base + 3.0, -d - .04, .34, .14)
    for dc in (-door_c, door_c):   # a lamp beside each family's door
        b.solid((dc + 1.15, base + 2.0, -d - .16), (dc + 1.35, base + 2.3, -d), "lamp")
        b.solid((dc - 1.35, base + 2.0, -d - .16), (dc - 1.15, base + 2.3, -d), "lamp")
    # Shutters beside the front and end windows; the balconies' stone, iron and geraniums.
    for sx in (-1, 1):
        for a0, a1, y0, y1 in front[sx]:
            if y0 > base + .5:
                shutters(b, 'x', -d - .03, -1, a0, a1, y0, y1)
        for a0, a1, y0, y1 in ends:
            shutters(b, 'z', sx * w, sx, a0, a1, y0, y1)
    for f in (2, 3):
        y = levels[f]
        for i, c in enumerate(centres):
            if abs(c) < 1 or (i + f) % 2:
                continue
            b.solid((c - 1.05, y, -d - .9), (c + 1.05, y + .16, -d), "stone")
            b.solid((c - 1.05, y + 1.0, -d - .9), (c + 1.05, y + 1.06, -d - .84), "iron")
            for sx in (-1, 1):
                b.solid((c + sx * 1.05 - .03, y + .16, -d - .9), (c + sx * 1.05 + .03, y + 1.06, -d), "iron")
            for k in range(9):
                xx = c - .95 + k * .2375
                b.solid((xx - .015, y + .16, -d - .88), (xx + .015, y + 1.0, -d - .85), "iron")
            b.solid((c - .9, y + 1.06, -d - .95), (c + .9, y + 1.26, -d - .75), "terracotta")
            b.solid((c - .88, y + 1.26, -d - .93), (c + .88, y + 1.42, -d - .77), "leaf")
            for k in range(5):
                xx = c - .75 + k * .36
                b.solid((xx, y + 1.36, -d - .92), (xx + .14, y + 1.48, -d - .8), "bloom")
    # The frieze of star tiles under the cornice, front and back; the cornice; the green roof;
    # chimneys; a belvedere over each end.
    for z, side in ((-d - .04, '-z'), (d + .02, '+z')):
        b.box((-w, top - .75, z), (w, top - .2, z + .03), {side: "kaheloj"})
    b.solid((-w - .3, top - .2, -d - .3), (w + .3, top + .1, d + .3), "trim")
    hip_roof(b, "green_roof", -w - .45, w + .45, -d - .45, d + .45, top + .1, .5)
    for x in (-6.0, 6.0):
        for z in (-2.2, 2.2):
            b.solid((x - .4, top, z - .4), (x + .4, top + 4.0, z + .4), render(x))
            b.solid((x - .5, top + 4.0, z - .5), (x + .5, top + 4.15, z + .5), "terracotta")
    for sx in (-1, 1):
        cx = sx * (w - 2.4)
        belvedere(b, cx - 1.7, cx + 1.7, -1.7, 1.7, top, 5.2, render(cx), "arch_b" if sx > 0 else "arch_a")
    return b


def garden_plaza(seed=640):
    """The round garden at the end of the garden quarter's street (radius 13.5, inside the ring
    road): a lawn, a gravel walk round it and across it, a three-tier stone fountain in the middle
    with water in its basins, four flower beds in the quarters, clipped box hedges, four benches
    facing the fountain, a low kerb all round."""
    b = Builder()
    b.material("lawn", grass(), 3, 3)
    b.material("gravel", pavers(), 2, 2)
    b.material("kerb", flat((176, 172, 162), 4), 1, 1)
    b.material("stone", limestone((206, 198, 180), seed), 1.2, 1.2)
    b.material("water", flat((70, 150, 190), 3), 1, 1)
    b.material("soil", flat((92, 64, 44), 6), 1, 1)
    b.material("red", flat((206, 46, 52), 10), 1, 1)
    b.material("yellow", flat((240, 200, 60), 10), 1, 1)
    b.material("violet", flat((132, 84, 170), 10), 1, 1)
    b.material("hedge", flat((52, 104, 50), 8), 1, 1)
    b.material("wood", wood(), 1, 1)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    r = 13.5
    b.ring("kerb", 0, 0, r, r, 0, .15, 32, top_cap=False)
    b.ring("lawn", 0, 0, r - .2, r - .2, .14, .15, 32, top_cap=True)
    b.ring("gravel", 0, 0, r - .4, r - .4, .15, .16, 32, top_cap=True)
    b.ring("lawn", 0, 0, r - 2.2, r - 2.2, .16, .17, 32, top_cap=True)
    for a in (0, 90):   # the walks across
        if a == 0:
            b.solid((-1.1, .17, -r + .5), (1.1, .175, r - .5), "gravel")
        else:
            b.solid((-r + .5, .17, -1.1), (r - .5, .175, 1.1), "gravel")
    # The fountain: a wide basin, a column, two smaller bowls, a finial.
    b.ring("stone", 0, 0, 3.4, 3.4, .17, .75, 24, top_cap=False)
    b.ring("stone", 0, 0, 3.1, 3.1, .17, .75, 24, top_cap=False)
    b.ring("water", 0, 0, 3.1, 3.1, .17, .62, 24, top_cap=True)
    b.ring("stone", 0, 0, .45, .45, .62, 2.0, 12, top_cap=False)
    b.ring("stone", 0, 0, .6, 1.7, 1.6, 2.0, 16)
    b.ring("water", 0, 0, 1.5, 1.5, 1.98, 2.0, 16, top_cap=True)
    b.ring("stone", 0, 0, .3, .3, 2.0, 3.1, 10)
    b.ring("stone", 0, 0, .35, 1.0, 2.8, 3.1, 14)
    b.ring("water", 0, 0, .9, .9, 3.08, 3.1, 14, top_cap=True)
    b.ring("stone", 0, 0, .18, .05, 3.1, 3.6, 8)
    # Four flower beds in the quarters, rows of colour; box hedges round them.
    colours = ("red", "yellow", "violet", "red")
    for q, (sx, sz) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        x0, x1 = sorted((sx * 2.4, sx * 8.2))
        z0, z1 = sorted((sz * 2.4, sz * 8.2))
        b.solid((x0, .17, z0), (x1, .3, z1), "soil")
        for k in range(5):
            xa = x0 + .5 + k * (x1 - x0 - 1) / 5
            b.solid((xa, .3, z0 + .4), (xa + .5, .48, z1 - .4), colours[(q + k) % 4] if k % 2 == 0 else "hedge")
        for lo, hi in (((x0 - .3, .17, z0 - .3), (x1 + .3, .75, z0)), ((x0 - .3, .17, z1), (x1 + .3, .75, z1 + .3))):
            b.solid(lo, hi, "hedge")
    # Benches facing the fountain on the walks.
    for k in range(4):
        a = k * math.pi / 2 + math.pi / 4
        cx, cz = math.cos(a) * 6.6, math.sin(a) * 6.6
        ux, uz = -math.sin(a), math.cos(a)   # along the bench
        for t in (-.8, .8):
            px, pz = cx + ux * t, cz + uz * t
            b.solid((px - .05, .17, pz - .05), (px + .05, .62, pz + .05), "iron")
        for j in range(3):
            off = .12 * j
            px, pz = cx + math.cos(a) * off, cz + math.sin(a) * off
            b.solid((min(px - ux, px + ux) - .06, .45, min(pz - uz, pz + uz) - .06),
                    (max(px - ux, px + ux) + .06, .5, max(pz - uz, pz + uz) + .06), "wood")
    return b


def garden_walk(length=92.0, width=3.0):
    """A paved front walk along a street (length along X): pavers with a stone kerb on both sides."""
    b = Builder()
    b.material("walk", pavers(), 2, 2)
    b.material("kerb", flat((176, 172, 162), 4), 1, 1)
    h, w = length / 2, width / 2
    b.box((-h, 0, -w), (h, .12, w), {'+y': "walk", '-z': "kerb", '+z': "kerb", '-x': "kerb", '+x': "kerb"})
    return b


def linear_park(length=96.0, depth=18.0, seed=650):
    """A strip of park along a street (length along X, depth along Z, the street at -Z): a lawn
    with a kerb, a paved walk the length of it, flower beds along the walk, benches facing the
    street, a low clipped hedge along its back (the L's side)."""
    b = Builder()
    b.material("lawn", grass(), 3, 3)
    b.material("walk", pavers(), 2, 2)
    b.material("kerb", flat((176, 172, 162), 4), 1, 1)
    b.material("soil", flat((92, 64, 44), 6), 1, 1)
    b.material("bloom", flat((226, 90, 120), 10), 1, 1)
    b.material("gold", flat((240, 196, 64), 10), 1, 1)
    b.material("hedge", flat((52, 104, 50), 8), 1, 1)
    b.material("wood", wood(), 1, 1)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    h, dd = length / 2, depth / 2
    b.box((-h, 0, -dd), (h, .15, dd), {'+y': "lawn", '-z': "kerb", '+z': "kerb", '-x': "kerb", '+x': "kerb"})
    b.box((-h, .15, -dd + 2.5), (h, .16, -dd + 5.0), {'+y': "walk"})
    rng = random.Random(seed)
    x = -h + 4
    k = 0
    while x < h - 6:
        b.solid((x, .15, -dd + 5.4), (x + 4.5, .28, -dd + 6.6), "soil")
        for j in range(6):
            b.solid((x + .3 + j * .7, .28, -dd + 5.6), (x + .7 + j * .7, .45, -dd + 6.4), "bloom" if (j + k) % 2 else "gold")
        bx = x + 6.0
        if bx < h - 3:
            for t in (bx, bx + 1.6):
                b.solid((t - .05, .15, -dd + 5.2), (t + .05, .6, -dd + 5.6), "iron")
            for j in range(3):
                b.solid((bx - .1, .45 + (.25 if j == 2 else 0), -dd + 5.2 + j * .14), (bx + 1.7, .5 + (.25 if j == 2 else 0), -dd + 5.3 + j * .14), "wood")
        x += 12 + rng.random() * 2
        k += 1
    b.solid((-h + .5, .15, dd - 1.2), (h - .5, .95, dd - .4), "hedge")
    return b

# ---------------------------------------------------------------- the motor trade
# Marnafto (the island's oil company: its rigs out at sea, its stations on the roads), the
# Meĥanikejo workshops and Aŭtovendejo Verda's car lot. Keep the layout numbers in step with
# include/outland/world/MotorTrade.hpp (the game finds the pumps, bays and display spots by them).
MARNAFTO_BLUE, MARNAFTO_ORANGE = (18, 54, 112), (238, 122, 26)


def marnafto_logo(seed=211):
    """Marnafto's board: an orange drop on deep blue over a white rig on the sea line."""
    c = Canvas(color=MARNAFTO_BLUE, seed=seed)
    for y in range(TEX):
        for x in range(TEX):
            dx, dy = x - 32, y - 26
            # The drop: a circle with a point on top.
            if dx * dx + (dy - 4) * (dy - 4) < 15 * 15 or (dy < 0 and abs(dx) < (dy + 22) * .7 and dy > -22):
                c.px[y * TEX + x] = MARNAFTO_ORANGE
    c.rect(0, 52, TEX, 54, (240, 240, 236))             # the sea line
    c.rect(26, 40, 38, 44, (240, 240, 236))             # the rig: deck, legs, derrick
    for x in (27, 36):
        c.rect(x, 44, x + 2, 52, (240, 240, 236))
    c.rect(31, 32, 33, 40, (240, 240, 236))
    return c


def gas_station():
    """A Marnafto filling station (modular, front faces -Z): a concrete forecourt, a canopy on four
    columns over two pump islands (two pumps each), the kiosk shop at the back (glass front,
    counter, shelves; enterable), a price pylon with the drop-and-rig logo. 24 x 22 m. Cars drive
    under the canopy and pull up beside the pumps."""
    b = Builder()
    b.material("concrete", flat((176, 174, 166), 6), 3, 3)
    b.material("white", flat((236, 236, 232), 3), 3, 3)
    b.material("blue", flat(MARNAFTO_BLUE, 3), 3, 1)
    b.material("orange", flat(MARNAFTO_ORANGE, 3), 3, 1)
    b.material("logo", marnafto_logo(), 2.4, 2.4)
    b.material("steel", flat((150, 154, 160), 3), 2, 2)
    b.material("dark", flat((40, 42, 46), 3), 1, 1)
    b.material("glass", flat((70, 104, 124), 2), 1, 1)
    b.material("plaster", flat((214, 212, 204), 3), 3, 3)
    b.material("floor", checker((214, 214, 206), (180, 180, 172)), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("goods", stripes((200, 60, 40), (60, 120, 180), 6, 213), 1, 1)
    b.material("hose", flat((24, 24, 26), 2), 1, 1)
    # The forecourt.
    b.box((-12, 0, -11), (12, .06, 5), {'+y': "concrete", '-z': "concrete", '+x': "concrete", '-x': "concrete"})
    # The canopy: x -8..8, z -9..1, its underside 5 m up, a blue fascia with an orange stripe.
    b.box((-8, 5.0, -9), (8, 5.9, 1), {'-y': "white", '+y': "roof", '-z': "blue", '+z': "blue", '+x': "blue", '-x': "blue"})
    for z0, z1, side in ((-9.02, -9.0, '-z'), (1.0, 1.02, '+z')):
        b.box((-8, 5.3, z0), (8, 5.5, z1), {side: "orange"})
    for x in (-6.5, 6.5):
        for z in (-7.5, -.5):
            b.solid((x - .25, .06, z - .25), (x + .25, 5.0, z + .25), "white")
    # The pump islands (x = +-3.5, z -6..-2), two pumps each.
    for x in GAS_ISLANDS:
        b.solid((x - .6, .06, -6.2), (x + .6, .22, -1.8), "concrete")
        for z in GAS_PUMPS_Z:
            b.solid((x - .35, .22, z - .25), (x + .35, 1.75, z + .25), "white")
            b.box((x - .36, 1.2, z - .26), (x + .36, 1.7, z + .26), {'+x': "blue", '-x': "blue", '+z': "blue", '-z': "blue"})
            b.box((x - .37, 1.75, z - .27), (x + .37, 1.95, z + .27), {s: "orange" for s in ('+x', '-x', '+z', '-z', '+y')})
            for sx in (-1, 1):
                b.solid((x + sx * .36, .7, z - .05), (x + sx * .42, 1.3, z + .05), "hose")
        b.solid((x - .15, .22, -1.95), (x + .15, 1.0, -1.85), "steel")      # bollard
    # The kiosk shop: x -6..6, z 5..11, a glass front with a door in the middle.
    w0, w1, z0, z1, h, t, slab = -6.0, 6.0, 5.0, 11.0, 3.6, .25, .15
    front = [(-1.0, 1.0, slab, 2.4), (-5.4, -1.6, .9, 2.6), (1.6, 5.4, .9, 2.6)]
    wall_with_openings(b, 'x', z0, (w0, w1), h, t, front, "white", "plaster", -1)
    wall_with_openings(b, 'x', z1, (w0, w1), h, t, [], "white", "plaster", +1)
    wall_with_openings(b, 'z', w0, (z0 + t, z1 - t), h, t, [], "white", "plaster", -1)
    wall_with_openings(b, 'z', w1, (z0 + t, z1 - t), h, t, [], "white", "plaster", +1)
    b.box((w0 + t, 0, z0 + t), (w1 - t, slab, z1 - t), {'+y': "floor", '-y': "plaster"})
    b.box((w0, h - .2, z0), (w1, h, z1), {'+y': "roof", '-y': "plaster", '+x': "white", '-x': "white", '+z': "white", '-z': "white"})
    b.box((w0 - .05, h - .8, z0 - .12), (w1 + .05, h, z0), {'-z': "blue"})
    for x0, x1 in ((-5.4, -1.6), (1.6, 5.4)):
        b.solid((x0, .9, z0 + .1), (x1, 2.6, z0 + .13), "glass")
    b.solid((2.0, slab, 8.6), (5.4, 1.0, 9.4), "white")                     # the counter
    b.solid((2.0, 1.0, 8.6), (5.4, 1.05, 9.4), "dark")
    for x in (-4.6, -2.2):
        b.solid((x, slab, 6.4), (x + 1.4, 1.7, 9.6), "goods")                # shelves
    # The price pylon at the front corner: a pole and the board with the logo.
    px, pz = 10.6, -9.6
    b.solid((px - .2, .06, pz - .2), (px + .2, 3.2, pz + .2), "steel")
    b.box((px - 1.3, 3.2, pz - .25), (px + 1.3, 6.2, pz + .25), {'-z': "logo", '+z': "logo", '+x': "blue", '-x': "blue", '+y': "blue", '-y': "blue"})
    b.box((px - 1.3, 2.6, pz - .26), (px + 1.3, 3.2, pz + .26), {'-z': "orange", '+z': "orange"})
    return b



def diesel_island():
    """Marnafto's truck diesel lane (DIZELO): a long pump island along Z with two tall diesel
    pumps, crash bollards at both ends, and a high canopy on two columns over the island (x +-2,
    its underside 6.2 m up, clear of a rig's mirrors and its trailer) - it stands beside the road,
    and the rig pulls up alongside on the carriageway. A logo board stands on the canopy. The
    island's centre is the origin."""
    b = Builder()
    b.material("concrete", flat((176, 174, 166), 6), 3, 3)
    b.material("white", flat((236, 236, 232), 3), 3, 3)
    b.material("blue", flat(MARNAFTO_BLUE, 3), 3, 1)
    b.material("orange", flat(MARNAFTO_ORANGE, 3), 3, 1)
    b.material("logo", marnafto_logo(), 2.4, 2.4)
    b.material("steel", flat((150, 154, 160), 3), 2, 2)
    b.material("yellow", flat((226, 186, 40), 3), 1, 1)
    b.material("hose", flat((24, 24, 26), 2), 1, 1)
    b.material("roof", gravel_roof(), 3, 3)
    b.solid((-.8, 0, -5.4), (.8, .25, 5.4), "concrete")
    for z in (-2.4, 2.4):
        b.solid((-.4, .25, z - .35), (.4, 2.3, z + .35), "white")
        b.box((-.41, 1.5, z - .36), (.41, 2.1, z + .36), {'+x': "blue", '-x': "blue", '+z': "blue", '-z': "blue"})
        b.box((-.42, 2.3, z - .37), (.42, 2.55, z + .37), {s: "orange" for s in ('+x', '-x', '+z', '-z', '+y')})
        for sx in (-1, 1):
            b.solid((sx * .41, .9, z - .06), (sx * .48, 1.7, z + .06), "hose")
    for z in (-5.7, 5.7):                                                    # crash bollards
        b.solid((-.2, 0, z - .2), (.2, 1.1, z + .2), "yellow")
    for z in (-4.6, 4.6):                                                    # canopy columns, on the island
        b.solid((-.3, .25, z - .3), (.3, 6.2, z + .3), "white")
    b.box((-2.0, 6.2, -6.0), (2.0, 6.9, 6.0), {'-y': "white", '+y': "roof", '-z': "blue", '+z': "blue", '+x': "blue", '-x': "blue"})
    for x0, x1, side in ((-2.02, -2.0, '-x'), (2.0, 2.02, '+x')):
        b.box((x0, 6.4, -6.0), (x1, 6.6, 6.0), {side: "orange"})
    b.box((-.15, 6.9, -1.6), (.15, 8.6, 1.6), {'+x': "logo", '-x': "logo", '+z': "blue", '-z': "blue", '+y': "orange"})
    return b

def mechanic_shop():
    """A Meĥanikejo (modular workshop, front faces -Z): two drive-in bays behind wide door
    openings (x -5 and +1), lifts, benches and tyre stacks, an office on the +X side with its own
    door, a red sign band. 18 x 12 m, 5 m high. Drive in and the mechanic comes over."""
    b = Builder()
    b.material("render", flat((198, 190, 172), 4), 3, 3)
    b.material("red", flat((172, 32, 30), 3), 3, 1)
    b.material("plaster", flat((190, 188, 182), 3), 3, 3)
    b.material("floor", flat((110, 110, 106), 8), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((126, 130, 136), 3), 2, 2)
    b.material("yellow", stripes((222, 182, 30), (30, 30, 30), 6, 217), 1, 1)
    b.material("tyre", flat((28, 28, 30), 2), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("drum", flat((40, 90, 150), 3), 1, 1)
    w, d, h, t, slab = 9.0, 6.0, 5.0, .3, .1
    doors = [(c - MECH_DOOR / 2, c + MECH_DOOR / 2, 0, 4.0) for c in MECH_BAYS]
    front = doors + [(6.0, 7.2, slab, 2.4), (7.6, 8.6, 1.0, 2.4)]           # the office door and window
    wall_with_openings(b, 'x', -d, (-w, w), h, t, front, "render", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), h, t, [(-2.0, 0, 1.2, 2.6)], "render", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, [(-1.0, 1.0, 1.4, 2.6)], "render", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, [], "render", "plaster", +1)
    # The office partition (x = 4.5) with a door into the workshop.
    wall_with_openings(b, 'z', 4.5, (-d + t, d - t), 3.2, .15, [(1.5, 2.5, slab, 2.3)], "plaster", "plaster", -1)
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, h - .25, -d), (w, h, d), {'+y': "roof", '-y': "plaster", '+x': "render", '-x': "render", '+z': "render", '-z': "render"})
    b.box((-w - .05, 4.1, -d - .15), (w + .05, 4.9, -d), {'-z': "red", '-y': "red", '+x': "red", '-x': "red"})
    # Yellow-and-black edges on the door jambs; a lift in each bay (two posts and arms).
    for lo, hi in [((c - MECH_DOOR / 2 - .12, 0, -d - .05), (c - MECH_DOOR / 2, 4.0, -d + t)) for c in MECH_BAYS] + \
                  [((c + MECH_DOOR / 2, 0, -d - .05), (c + MECH_DOOR / 2 + .12, 4.0, -d + t)) for c in MECH_BAYS]:
        b.solid(lo, hi, "yellow")
    for c in MECH_BAYS:
        for sx in (-1, 1):
            b.solid((c + sx * 2.1 - .15, slab, -.3), (c + sx * 2.1 + .15, 3.4, .3), "steel")
            b.solid((c + sx * 2.1 - .1, .5, -1.4), (c + sx * 1.3, .6, 1.4), "steel")
    # Benches and tool boards on the back wall, tyre stacks, oil drums.
    for x0 in (-8.4, -2.4):
        b.solid((x0, slab, d - t - .8), (x0 + 3.0, .95, d - t - .05), "wood")
        b.solid((x0, 1.4, d - t - .06), (x0 + 3.0, 2.4, d - t - .02), "steel")
    for k in range(4):
        x = -8.4 + (k % 2) * .9
        z = -4.6 + (k // 2) * .9
        for level in range(3):
            b.solid((x - .35, slab + level * .26, z - .35), (x + .35, slab + level * .26 + .24, z + .35), "tyre")
    for k in range(3):
        b.solid((3.2 - k * .7, slab, 4.6), (3.8 - k * .7, 1.0, 5.2), "drum")
    # The office: a desk and a counter.
    b.solid((6.2, slab, 2.5), (8.2, .8, 3.5), "wood")
    b.solid((5.0, slab, -3.0), (5.6, 1.0, 1.0), "wood")
    return b


def car_lot():
    """Aŭtovendejo Verda (front faces -Z): a paved lot (36 x 26 m) with white bay lines, two
    rows of display bays, a glass sales office at the back on +X (desk, chairs; enterable),
    bunting on poles round the edge, and a tall sign. The cars on show are the game's own."""
    b = Builder()
    b.material("asphalt", flat((62, 64, 66), 6), 3, 3)
    b.material("line", flat((236, 236, 232), 2), 1, 1)
    b.material("white", flat((236, 236, 232), 3), 3, 3)
    b.material("plaster", flat((212, 212, 206), 3), 3, 3)
    b.material("glass", flat((76, 112, 136), 2), 1, 1)
    b.material("floor", checker((220, 220, 214), (190, 190, 184)), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("green", flat((22, 118, 64), 3), 3, 1)
    b.material("steel", flat((150, 154, 160), 3), 2, 2)
    b.material("flag_a", flat((220, 40, 40), 2), 1, 1)
    b.material("flag_b", flat((240, 200, 40), 2), 1, 1)
    b.material("flag_c", flat((30, 110, 200), 2), 1, 1)
    b.material("wood", wood(), 2, 2)
    hx, hz = 18.0, 13.0
    b.box((-hx, 0, -hz), (hx, .06, hz), {'+y': "asphalt", '-z': "asphalt", '+z': "asphalt", '+x': "asphalt", '-x': "asphalt"})
    # Bay lines between the display spots (rows at z = -6 and z = 3, cars 6 m apart).
    for z in CAR_LOT_ROWS:
        for x in [CAR_LOT_SPOTS_X[0] - 3] + [sx + 3 for sx in CAR_LOT_SPOTS_X]:
            b.solid((x - .06, .06, z - 2.6), (x + .06, .07, z + 2.6), "line")
    # The sales office: x 9..16, z 6..11.
    x0, x1, z0, z1, h, t, slab = 9.0, 16.0, 6.0, 11.0, 3.4, .2, .12
    wall_with_openings(b, 'x', z0, (x0, x1), h, t, [(9.6, 11.6, .8, 2.7), (12.2, 13.4, slab, 2.4), (14.0, 15.6, .8, 2.7)], "white", "plaster", -1)
    wall_with_openings(b, 'x', z1, (x0, x1), h, t, [], "white", "plaster", +1)
    wall_with_openings(b, 'z', x0, (z0 + t, z1 - t), h, t, [(7.0, 10.0, .8, 2.7)], "white", "plaster", -1)
    wall_with_openings(b, 'z', x1, (z0 + t, z1 - t), h, t, [], "white", "plaster", +1)
    b.box((x0 + t, 0, z0 + t), (x1 - t, slab, z1 - t), {'+y': "floor", '-y': "plaster"})
    b.box((x0 - .4, h - .2, z0 - .8), (x1 + .4, h, z1 + .4), {'+y': "roof", '-y': "plaster", '+x': "green", '-x': "green", '+z': "green", '-z': "green"})
    for xa, xb in ((9.6, 11.6), (14.0, 15.6)):
        b.solid((xa, .8, z0 + .08), (xb, 2.7, z0 + .1), "glass")
    b.solid((12.4, slab, 8.4), (14.8, .8, 9.2), "wood")                      # the salesman's desk
    # Bunting: poles round the front and sides, strings of pennants between them.
    poles = [(-hx + .4, -hz + .4), (-6.0, -hz + .4), (6.0, -hz + .4), (hx - .4, -hz + .4), (hx - .4, 0.0), (-hx + .4, 0.0), (-hx + .4, hz - .4)]
    for x, z in poles:
        b.solid((x - .08, .06, z - .08), (x + .08, 5.0, z + .08), "steel")
    for (xa, za), (xb, zb) in zip(poles, poles[1:]):
        n = max(2, int(math.hypot(xb - xa, zb - za) / .8))
        for k in range(n):
            u = (k + .5) / n
            x, z = xa + (xb - xa) * u, za + (zb - za) * u
            y = 4.8 - .9 * math.sin(math.pi * u)
            b.solid((x - .14, y - .4, z - .14), (x + .14, y, z + .14), ("flag_a", "flag_b", "flag_c")[k % 3])
    # The sign: two posts and a green board by the entrance.
    for x in (-17.2, -14.8):
        b.solid((x - .12, .06, -hz - .6), (x + .12, 6.0, -hz - .36), "steel")
    b.solid((-17.6, 4.2, -hz - .62), (-14.4, 6.4, -hz - .34), "green")
    return b


def oil_rig():
    """One of Marnafto's offshore rigs (Platformoj Marnafto): four legs out of the sea to a two-deck
    platform 30 x 30 m, a derrick, accommodation block, helideck, crane and flare boom, in the
    company's blue and orange. The model's y = 0 is the sea's surface; the legs go 14 m under."""
    b = Builder()
    b.material("steel", flat((120, 124, 130), 4), 2, 2)
    b.material("yellow", flat((222, 182, 30), 3), 2, 2)
    b.material("blue", flat(MARNAFTO_BLUE, 3), 3, 3)
    b.material("orange", flat(MARNAFTO_ORANGE, 3), 3, 3)
    b.material("white", flat((228, 228, 224), 3), 3, 3)
    b.material("deck", flat((70, 72, 74), 6), 3, 3)
    b.material("flame", flat((255, 170, 40), 0), 1, 1)
    for x in (-12, 12):
        for z in (-12, 12):
            b.ring("yellow", x, z, 1.6, 1.6, -14, 18, 12)
    for y in (18.0, 24.0):
        b.box((-15, y, -15), (15, y + 1.2, 15), {'+y': "deck", '-y': "steel", '+x': "steel", '-x': "steel", '+z': "steel", '-z': "steel"})
    for x in (-15, 15):
        for z in (-15, 15):
            b.solid((x - .3, 19.2, z - .3), (x + .3, 24, z + .3), "steel")
    # The derrick: a tapering lattice tower (four corner posts and rungs).
    for k in range(10):
        y0, y1 = 25.2 + k * 4, 25.2 + (k + 1) * 4
        r0, r1 = 3.2 - k * .26, 3.2 - (k + 1) * .26
        for sx in (-1, 1):
            for sz in (-1, 1):
                b.solid((4 + sx * r1 - .18, y0, -4 + sz * r1 - .18), (4 + sx * r1 + .18, y1, -4 + sz * r1 + .18), "white")
        b.solid((4 - r1, y1 - .2, -4 - r1), (4 + r1, y1, -4 - r1 + .3), "orange")
    # Accommodation block, helideck on top.
    b.box((-14, 25.2, 4), (-2, 33, 14), {s: "blue" for s in ('+x', '-x', '+z', '-z')} | {'+y': "deck"})
    b.box((-15, 33, 2), (-1, 33.4, 15), {'+y': "orange", '-y': "steel", '+x': "white", '-x': "white", '+z': "white", '-z': "white"})
    # The crane and the flare boom (with its flame) out over the sea.
    b.solid((10, 25.2, 8), (12, 32, 10), "yellow")
    b.solid((10.5, 31, 9), (24, 31.8, 9.8), "yellow")
    b.solid((-15, 26, -12), (-34, 27, -11), "steel")
    b.solid((-35.5, 25.5, -12.8), (-33, 30, -10.2), "flame")
    return b


def hospital():
    """Hospitalo de Verda: a three-storey hospital (36 x 20 m) in white render with blue ribbon
    windows, an enterable ground-floor hall (glass entrance, reception, beds), sealed wards
    above, red crosses on the front and roof, and a drive-under ambulance bay with a canopy on
    the -X side (room for three ambulances). Front faces -Z."""
    b = Builder()
    b.material("render", ribbon((236, 236, 232), (88, 128, 168)), BAY, FLOOR)
    b.material("white", flat((238, 238, 234), 3), 3, 3)
    b.material("ground", storefront((210, 212, 214), (96, 130, 156), (200, 30, 36)), BAY, 4.5)
    b.material("plaster", flat((210, 214, 218), 3), 3, 3)
    b.material("floor", flat((196, 200, 202), 4), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("red", flat((206, 28, 34), 0), 1, 1)
    b.material("green", flat((0, 140, 70), 2), 1, 1)
    b.material("steel", flat((150, 154, 160), 3), 3, 3)
    b.material("bed", flat((240, 240, 236), 2), 1, 1)
    w, d, t, slab = 18.0, 10.0, .3, .2
    ground_h = 4.5
    top = ground_h + 2 * FLOOR
    # Ground floor: an open, enterable hall. Doors at the front (middle) and to the bay (-X side).
    front = [(-2, 2, slab, 3.0)] + [(x, x + 2.4, .8, 3.4) for x in (-15, -11, -7, 4.6, 8.6, 12.6)]
    back = [(-1, 1, slab, 2.6)] + [(x, x + 2.4, 1.0, 3.2) for x in (-14, -8, 6, 12)]
    wall_with_openings(b, 'x', -d, (-w, w), ground_h, t, front, "white", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), ground_h, t, back, "white", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), ground_h, t, [(-6, -2, slab, 3.2)], "white", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), ground_h, t, [(-2, 2, 1.0, 3.2)], "white", "plaster", +1)
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, ground_h - .25, -d), (w, ground_h, d), {'-y': "plaster", '+x': "white", '-x': "white", '+z': "white", '-z': "white"})
    # The wards: sealed upper storeys with ribbon windows, a roof with a parapet.
    b.box((-w, ground_h, -d), (w, top, d), {s: "render" for s in ('+x', '-x', '+z', '-z')}, v_origin=top)
    b.box((-w, top, -d), (w, top + .05, d), {'+y': "roof"})
    for lo, hi in (((-w - .2, top, -d - .2), (w + .2, top + 1.0, -d + .2)), ((-w - .2, top, d - .2), (w + .2, top + 1.0, d + .2)),
                   ((-w - .2, top, -d), (-w + .2, top + 1.0, d)), ((w - .2, top, -d), (w + .2, top + 1.0, d))):
        b.solid(lo, hi, "white")
    # Green band over the hall, red crosses on the front and on the roof.
    b.solid((-w - .1, ground_h - .5, -d - .15), (w + .1, ground_h, -d), "green")
    for cx in (-12.0, 12.0):
        b.solid((cx - 1.5, top - 2.3, -d - .12), (cx + 1.5, top - 1.3, -d - .02), "red")
        b.solid((cx - .5, top - 3.3, -d - .12), (cx + .5, top - .3, -d - .02), "red")
    b.solid((-5, top + .05, -1.5), (5, top + .1, 1.5), "red")
    b.solid((-1.5, top + .05, -5), (1.5, top + .1, 5), "red")
    # Entrance canopy.
    b.solid((-4, 3.3, -d - 3), (4, 3.5, -d), "white")
    for x in (-3.8, 3.6):
        b.solid((x, 0, -d - 3), (x + .2, 3.3, -d - 2.8), "steel")
    # The ambulance bay on -X: a drive-under canopy 10 m out and 18 m deep, posts at the outer edge.
    b.solid((-w - 10, 4.2, -d - 1), (-w, 4.45, d - 1), "white")
    b.solid((-w - 10, 4.0, -d - 1), (-w, 4.2, -d - .8), "red")
    for z in (-d - 1, -1.0, d - 1.4):
        b.solid((-w - 10, 0, z), (-w - 9.6, 4.2, z + .4), "steel")
    # Inside the hall: reception desk, rows of beds with curtains, a partition.
    b.solid((-3, slab, -6.5), (3, 1.1, -5.8), "green")
    for row, z in enumerate((2.0, 6.0)):
        for k in range(7):
            x = -15 + k * 4.3
            if -3 < x < 3:
                continue
            b.solid((x, slab, z), (x + 1.0, .75, z + 2.1), "bed")
            b.solid((x - .4, slab, z - .2), (x - .35, 2.2, z + 2.3), "steel")
    b.solid((-w + t, slab, -.2), (-6, 2.8, .0), "plaster")
    b.solid((6, slab, -.2), (w - t, 2.8, .0), "plaster")
    return b


def clinic():
    """Kliniko: a town's two-storey clinic (13 x 11 m, the ground floor enterable) in white render
    with blue ribbon windows upstairs, a green band between the floors and a big red cross on a
    white panel over the entrance; a glazed entrance (its doors folded open) under a deep drop-off
    canopy with a green fascia and a red cross, posts, a bench and planters by the door, a lit
    cross sign and a plant box on the roof. Inside: a reception desk, a row of waiting chairs,
    three curtained beds behind a partition and a treatment couch. Front faces -Z."""
    b = Builder()
    b.material("render", ribbon((238, 238, 234), (92, 138, 178)), BAY, FLOOR)
    b.material("white", flat((240, 240, 236), 3), 3, 3)
    b.material("plaster", flat((214, 218, 220), 3), 3, 3)
    b.material("floor", flat((196, 204, 204), 4), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("red", flat((206, 28, 34), 0), 1, 1)
    b.material("green", flat((0, 140, 70), 2), 1, 1)
    b.material("steel", flat((150, 154, 160), 3), 3, 3)
    b.material("dark", flat((70, 74, 80), 3), 1, 1)
    b.material("glass", flat((120, 168, 196), 2), 1, 1)
    b.material("bed", flat((240, 240, 236), 2), 1, 1)
    b.material("curtain", flat((150, 196, 210), 3), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("leaves", flat((70, 128, 60), 8), 1, 1)
    w, d, gh, t, slab = 6.5, 5.5, 4.0, .3, .2
    top = gh + FLOOR
    front = [(-1.4, 1.4, slab, 2.8), (-5.8, -2.6, .9, 2.8), (2.6, 5.8, .9, 2.8)]
    back = [(-.5, .5, slab, 2.4), (-5.4, -3.0, 1.4, 2.7), (3.0, 5.4, 1.4, 2.7)]
    sides = [(-3.8, -1.4, 1.2, 2.8), (1.4, 3.8, 1.2, 2.8)]
    wall_with_openings(b, 'x', -d, (-w, w), gh, t, front, "white", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), gh, t, back, "white", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), gh, t, sides, "white", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), gh, t, sides, "white", "plaster", +1)
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, gh - .25, -d), (w, gh, d), {'-y': "plaster", '+x': "white", '-x': "white", '+z': "white", '-z': "white"})
    plinth_skirt(b, w, d, .4, "plaster", front_doors=[(-1.4, 1.4)], back_doors=[(-.5, .5)])
    # Glazing in the ground-floor windows (the doorways stay open), dark frames round the entrance
    # and its doors folded back against the jambs inside.
    for x0, x1 in ((-5.8, -2.6), (2.6, 5.8)):
        b.solid((x0, .9, -d + .12), (x1, 2.8, -d + .16), "glass")
        b.solid((x0, 2.8, -d - .04), (x1, 2.9, -d + .3), "dark")
    for z0, z1 in ((-3.8, -1.4), (1.4, 3.8)):
        b.solid((-w + .12, 1.2, z0), (-w + .16, 2.8, z1), "glass")
        b.solid((w - .16, 1.2, z0), (w - .12, 2.8, z1), "glass")
    for x0, x1 in ((-5.4, -3.0), (3.0, 5.4)):
        b.solid((x0, 1.4, d - .16), (x1, 2.7, d - .12), "glass")
    for x in (-1.5, 1.4):
        b.solid((x, slab, -d - .04), (x + .1, 2.9, -d + .3), "dark")
    b.solid((-1.5, 2.8, -d - .04), (1.5, 2.95, -d + .3), "dark")
    for x in (-1.35, 1.3):
        b.solid((x, slab, -d + .3), (x + .05, 2.7, -d + 1.5), "glass")
    # The upper storey: sealed, ribbon windows all round; a roof with a parapet.
    b.box((-w, gh, -d), (w, top, d), {s: "render" for s in ('+x', '-x', '+z', '-z')}, v_origin=top)
    b.box((-w, top, -d), (w, top + .05, d), {'+y': "roof"})
    for lo, hi in (((-w - .15, top, -d - .15), (w + .15, top + .6, -d + .15)), ((-w - .15, top, d - .15), (w + .15, top + .6, d + .15)),
                   ((-w - .15, top, -d), (-w + .15, top + .6, d)), ((w - .15, top, -d), (w + .15, top + .6, d))):
        b.solid(lo, hi, "white")
    # The green band between the floors, round all four sides; the big cross on its white panel.
    b.solid((-w - .12, gh - .1, -d - .15), (w + .12, gh + .45, -d), "green")
    b.solid((-w - .12, gh - .1, d), (w + .12, gh + .45, d + .15), "green")
    b.solid((-w - .12, gh - .1, -d), (-w, gh + .45, d), "green")
    b.solid((w, gh - .1, -d), (w + .12, gh + .45, d), "green")
    b.solid((-1.7, gh + .6, -d - .1), (1.7, top - .3, -d), "white")
    b.solid((-1.25, gh + 1.55, -d - .16), (1.25, gh + 2.35, -d - .1), "red")
    b.solid((-.4, gh + .75, -d - .16), (.4, top - .5, -d - .1), "red")
    # The drop-off canopy: 3 m deep, a green fascia with a red cross, on two posts.
    cz = -d - 3.0
    b.solid((-3.4, 3.2, cz), (3.4, 3.4, -d), "white")
    b.solid((-3.5, 3.0, cz - .1), (3.5, 3.5, cz + .1), "green")
    b.solid((-3.5, 3.0, cz), (-3.4, 3.5, -d), "green")
    b.solid((3.4, 3.0, cz), (3.5, 3.5, -d), "green")
    b.solid((-.45, 3.2, cz - .16), (.45, 3.3, cz - .1), "red")
    b.solid((-.1, 3.06, cz - .16), (.1, 3.44, cz - .1), "red")
    for x in (-3.3, 3.1):
        b.solid((x, 0, cz + .05), (x + .2, 3.2, cz + .25), "steel")
    # A bench and two planters along the front.
    b.solid((-5.6, .42, -d - .9), (-3.8, .48, -d - .45), "wood")
    for x in (-5.5, -3.95):
        b.solid((x, 0, -d - .85), (x + .1, .42, -d - .5), "steel")
    for x in (-6.2, 4.6):
        b.solid((x, 0, -d - 1.5), (x + 1.6, .6, -d - .7), "plaster")
        b.solid((x + .1, .6, -d - 1.4), (x + 1.5, 1.0, -d - .8), "leaves")
    # On the roof: the sign (a white board with a red cross both ways, on two legs) and a plant room.
    for x in (-.9, .7):
        b.solid((x, top, -.1), (x + .2, top + 1.0, .1), "steel")
    b.box((-1.3, top + 1.0, -.1), (1.3, top + 3.6, .1), {s: "white" for s in ('+x', '-x', '+z', '-z', '+y')})
    for z0, z1 in ((-.16, -.1), (.1, .16)):
        b.solid((-1.0, top + 2.0, z0), (1.0, top + 2.6, z1), "red")
        b.solid((-.3, top + 1.3, z0), (.3, top + 3.3, z1), "red")
    b.solid((2.4, top, 1.6), (5.0, top + 1.3, 4.2), "steel")
    b.solid((2.6, top + 1.3, 1.8), (4.8, top + 1.4, 4.0), "dark")
    # Inside: the reception desk by the door, waiting chairs opposite, a partition with the beds
    # behind it, a treatment couch.
    b.solid((-4.4, slab, -3.0), (-2.2, 1.05, -2.3), "green")
    b.solid((-4.4, 1.05, -3.05), (-2.2, 1.1, -2.25), "white")
    for k in range(4):
        x = 2.2 + k * .8
        b.solid((x, .45, -4.6), (x + .6, .5, -4.0), "green")
        b.solid((x, .5, -4.6), (x + .6, 1.0, -4.5), "green")
        b.solid((x + .25, slab, -4.4), (x + .35, .45, -4.2), "steel")
    b.solid((-w + t, slab, .9), (-1.2, 2.8, 1.05), "plaster")
    b.solid((1.2, slab, .9), (w - t, 2.8, 1.05), "plaster")
    for x in (-5.4, -3.0, 2.6):
        b.solid((x, slab, 2.4), (x + 1.0, .75, 4.6), "bed")
        b.solid((x - .35, slab, 2.2), (x - .3, 2.2, 4.9), "curtain")
    b.solid((3.6, slab, -1.2), (5.6, .7, -.4), "bed")
    return b


def paved_lot(w, d):
    """A store's paved lot: pavers 0.15 m up with a kerb round the edge, like the town blocks'
    sidewalks (w along x, d along z, origin at its centre)."""
    b = Builder()
    b.material("pavers", pavers(), 3, 3)
    b.material("curb", flat((150, 148, 142), 4), 3, 1)
    b.material("edge", flat((176, 174, 168), 4), 1, 3)
    hx, hz, top, e = w / 2, d / 2, .15, .3
    b.box((-hx + e, 0, -hz + e), (hx - e, top, hz - e), {'+y': "pavers", '-y': "curb"})
    for lo, hi in (((-hx, 0, -hz), (hx, top, -hz + e)), ((-hx, 0, hz - e), (hx, top, hz)),
                   ((-hx, 0, -hz + e), (-hx + e, top, hz - e)), ((hx - e, 0, -hz + e), (hx, top, hz - e))):
        b.box(lo, hi, {'+y': "edge", '+x': "curb", '-x': "curb", '+z': "curb", '-z': "curb", '-y': "curb"})
    return b


def clapboard(color=(244, 242, 236), line=(206, 204, 198), seed=59):
    """Painted weatherboard: horizontal boards, a shadow line under each."""
    c = Canvas(color=color, seed=seed)
    for y in range(0, TEX, 8):
        c.rect(0, y + 6, TEX, y + 8, line, 3)
    c.noise(2)
    return c


def stained_glass(seed=61):
    """Leaded panes in jewel colours."""
    c = Canvas(color=(30, 30, 40), seed=seed)
    colours = [(170, 30, 40), (30, 70, 160), (210, 170, 40), (40, 130, 70), (120, 40, 140)]
    for i in range(0, TEX, 16):
        for j in range(0, TEX, 16):
            c.rect(i + 1, j + 1, i + 15, j + 15, colours[(i // 16 * 3 + j // 16) % len(colours)], 10)
    return c


def gable(b, wall, roof, x0, x1, y0, height, z0, z1, overhang=.35):
    """A pitched roof along Z (ridge over x0..x1's middle): wall-faced gable ends and two slopes."""
    xm = (x0 + x1) / 2
    for zz, nz in ((z0, -1), (z1, 1)):
        tri = [(x0, y0, zz), (x1, y0, zz), (xm, y0 + height, zz), (xm, y0 + height, zz)]
        if nz > 0:
            tri = [tri[1], tri[0], tri[2], tri[3]]
        tu, tv = b.materials[wall][1], b.materials[wall][2]
        b.raw(wall, tri, (0, 0, nz), [(p[0] / tu, p[1] / tv) for p in tri])
    run = (x1 - x0) / 2 + overhang
    rise = height * run / ((x1 - x0) / 2)
    length = math.hypot(run, rise)
    tu, tv = b.materials[roof][1], b.materials[roof][2]
    for side in (-1, 1):
        edge = (x0 - overhang) if side < 0 else (x1 + overhang)
        n = (side * rise / length, run / length, 0)
        quad = [(edge, y0 + height - rise, z0 - overhang), (xm, y0 + height + .02, z0 - overhang),
                (xm, y0 + height + .02, z1 + overhang), (edge, y0 + height - rise, z1 + overhang)]
        if side > 0:
            quad = [quad[1], quad[0], quad[3], quad[2]]
        b.raw(roof, quad, n, [(0, 0), (length / tu, 0), (length / tu, (z1 - z0) / tv), (0, (z1 - z0) / tv)])
        # (the underside, seen from inside and under the eaves)
        under = [quad[1], quad[0], quad[3], quad[2]]
        b.raw(roof, under, (-n[0], -n[1], 0), [(0, 0), (length / tu, 0), (length / tu, (z1 - z0) / tv), (0, (z1 - z0) / tv)])


def onion(b, material, cx, cz, r, y0, height, sides=16):
    """An onion dome: swelling out from its drum, then drawn up to a point."""
    profile = [(0, .82), (.12, 1.0), (.3, 1.12), (.48, 1.0), (.64, .72), (.78, .42), (.9, .18), (1.0, .03)]
    for (t0, k0), (t1, k1) in zip(profile, profile[1:]):
        b.ring(material, cx, cz, r * k0, r * k1, y0 + height * t0, y0 + height * t1, sides)


def cross(b, x, y, z, size, material, along_x=True):
    """A cross standing on a point (a spire's or a dome's), its arms across X (or Z)."""
    s = size
    b.solid((x - .05 * s, y, z - .05 * s), (x + .05 * s, y + s, z + .05 * s), material)
    if along_x:
        b.solid((x - .32 * s, y + .62 * s, z - .05 * s), (x + .32 * s, y + .72 * s, z + .05 * s), material)
    else:
        b.solid((x - .05 * s, y + .62 * s, z - .32 * s), (x + .05 * s, y + .72 * s, z + .32 * s), material)


def baptist_chapel():
    """Baptista Preĝejo: the west's white clapboard chapel (10 x 18 m, enterable). A pitched
    shingle roof, a little portico with a pediment over the green door, tall stained-glass windows
    down both sides, and on the ridge at the front an open belfry under a white spire and a cross.
    Inside: two banks of pews, the pulpit, the baptistry pool behind it, and the Esperanto King
    James open on the lectern. Front faces -Z."""
    b = Builder()
    b.material("clapboard", clapboard(), 3, 3)
    b.material("plaster", flat((236, 232, 222), 3), 3, 3)
    b.material("floor", wood(), 2, 2)
    b.material("shingle", flat((58, 62, 70), 8), 2, 2)
    b.material("trim", flat((250, 250, 246), 2), 1, 1)
    b.material("door", flat((24, 92, 56), 3), 1, 1)
    b.material("pew", flat((112, 74, 44), 4), 1, 1)
    b.material("water", flat((70, 140, 190), 6), 1, 1)
    b.material("stained", stained_glass(), 1, 1)
    b.material("bell", flat((176, 140, 60), 4), 1, 1)
    w, d, height, t, slab = 5.0, 9.0, 5.2, .25, .2
    windows = [(z, z + 1.1, 1.3, 4.0) for z in (-6.5, -3.0, .5, 4.0)]
    wall_with_openings(b, 'x', -d, (-w, w), height, t, [(-.9, .9, slab, 2.8)], "clapboard", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, [], "clapboard", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, windows, "clapboard", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, windows, "clapboard", "plaster", +1)
    # Stained glass in the window openings, set back in the wall.
    for side in (-1, 1):
        for z0, z1, y0, y1 in windows:
            b.solid((side * w - .03, y0, z0), (side * w + .03, y1, z1), "stained")
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    plinth_skirt(b, w, d, .4, "plaster", front_doors=[(-.9, .9)])
    gable(b, "clapboard", "shingle", -w, w, height, 3.4, -d, d)
    # The ceiling under the roof (a flat plaster ceiling at the eaves, the roof space above it).
    b.box((-w + t, height - .05, -d + t), (w - t, height, d - t), {'-y': "plaster"})
    # Portico: a pediment on two square posts over the door, and the step.
    for x in (-1.6, 1.4):
        b.solid((x, 0, -d - 2.0), (x + .2, 3.4, -d - 1.8), "trim")
    b.solid((-1.8, 3.4, -d - 2.1), (1.8, 3.6, -d), "trim")
    gable(b, "trim", "shingle", -1.8, 1.8, 3.6, 1.1, -d - 2.1, -d, overhang=.1)
    b.solid((-1.4, 0, -d - 1.2), (1.4, .18, -d), "plaster")
    b.solid((-.9, slab, -d - .02), (-.05, 2.75, -d + .02), "door")      # the doors stand open
    # The belfry on the ridge at the front, the spire and the cross.
    bz0, bz1, bw = -d + .6, -d + 3.2, 1.3
    top = height + 3.4
    b.box((-bw, height + 1.2, bz0), (bw, top + .6, bz1), {s: "clapboard" for s in ('+x', '-x', '+z', '-z')})
    for x0 in (-bw, bw - .25):
        for z0 in (bz0, bz1 - .25):
            b.solid((x0, top + .6, z0), (x0 + .25, top + 2.6, z0 + .25), "trim")
    b.solid((-bw - .1, top + .6, bz0 - .1), (bw + .1, top + .75, bz1 + .1), "trim")
    b.solid((-bw - .1, top + 2.6, bz0 - .1), (bw + .1, top + 2.8, bz1 + .1), "trim")
    b.ring("bell", 0, (bz0 + bz1) / 2, .5, .25, top + .9, top + 1.9, 10, top_cap=True)
    b.ring("trim", 0, (bz0 + bz1) / 2, bw * 1.25, .05, top + 2.8, top + 8.0, 8)
    cross(b, 0, top + 8.0, (bz0 + bz1) / 2, 1.3, "trim")
    # Inside: two banks of pews with an aisle, the pulpit on a dais, the baptistry behind. The
    # pews face the pulpit (+Z): each seat's back stands on its door side (game::culture::pew_seat
    # sits the congregation on them).
    for k in range(7):
        z = -6.6 + k * 1.45
        for x0, x1 in ((-w + .5, -.8), (.8, w - .5)):
            b.solid((x0, slab, z), (x1, .65, z + .45), "pew")
            b.solid((x0, .65, z - .03), (x1, 1.05, z + .07), "pew")
    b.solid((-w + t, slab, 4.6), (w - t, .42, d - t), "floor")         # the dais, one low step up
    b.solid((-.6, .42, 4.9), (.6, 1.55, 5.5), "pew")                     # the pulpit
    b.solid((-.45, 1.55, 4.85), (.45, 1.61, 5.35), "trim")               # the open Bible
    b.solid((-2.2, .42, 7.0), (2.2, 1.0, d - t), "plaster")             # the baptistry's rim
    b.solid((-2.0, .8, 7.2), (2.0, .95, d - t - .2), "water")
    b.solid((-.08, 2.2, d - t - .05), (.08, 4.4, d - t), "pew")         # the plain cross on the back wall
    b.solid((-.7, 3.6, d - t - .05), (.7, 3.75, d - t), "pew")
    return b


def orthodox_church():
    """Ortodoksa Preĝejo: the east's Esperanto Orthodox church (14 x 16 m, enterable). White
    walls under a green tin roof, a gold onion dome on a tall drum over the crossing and four blue
    onions on the corners, each with its cross; a porch with an icon over the arched door, and
    round-headed windows. Inside it is open (the faithful stand): candle stands, benches along the
    walls for the old, and the iconostasis across the east end, gold and red, with the royal doors
    in the middle. Front faces -Z."""
    b = Builder()
    b.material("render", flat((242, 238, 226), 3), 3, 3)
    b.material("plaster", flat((232, 222, 200), 3), 3, 3)
    b.material("floor", flat((150, 120, 96), 5), 2, 2)
    b.material("tin", flat((52, 120, 92), 5), 2, 2)
    b.material("gold", flat((224, 180, 60), 6), 1, 1)
    b.material("blue", flat((40, 80, 168), 5), 1, 1)
    b.material("stone", flat((176, 170, 160), 5), 2, 2)
    b.material("icon", flat((168, 40, 36), 6), 1, 1)
    b.material("wood", flat((96, 60, 36), 4), 1, 1)
    b.material("window", flat((40, 52, 72), 3), 1, 1)
    w, d, height, t, slab = 7.0, 8.0, 7.0, .3, .25
    windows = [(z, z + 1.0, 2.0, 4.6) for z in (-5.0, -1.5, 2.0, 5.0)]
    wall_with_openings(b, 'x', -d, (-w, w), height, t, [(-1.0, 1.0, slab, 3.2), (-5.0, -4.0, 2.0, 4.6), (4.0, 5.0, 2.0, 4.6)], "render", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, [(-.5, .5, 3.0, 5.2)], "render", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, windows, "render", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, windows, "render", "plaster", +1)
    for side in (-1, 1):
        for z0, z1, y0, y1 in windows:
            b.solid((side * w - .03, y0, z0), (side * w + .03, y1, z1), "window")
            b.ring("render", side * w, (z0 + z1) / 2, .55, .3, y1, y1 + .4, 8)     # the round heads
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    plinth_skirt(b, w, d, .5, "stone", front_doors=[(-1.0, 1.0)])
    b.box((-w - .3, height, -d - .3), (w + .3, height + .3, d + .3), {'+y': "tin", '-y': "plaster", '+x': "tin", '-x': "tin", '+z': "tin", '-z': "tin"})
    # The cornice band in gold under the roof.
    b.solid((-w - .05, height - .45, -d - .05), (w + .05, height - .25, d + .05), "gold")
    # The crossing: a tall drum, the gold onion and its cross.
    b.ring("render", 0, 0, 2.6, 2.6, height + .3, height + 4.2, 16, top_cap=True)
    b.ring("tin", 0, 0, 2.8, 2.7, height + 4.2, height + 4.5, 16)
    onion(b, "gold", 0, 0, 2.6, height + 4.5, 5.2)
    cross(b, 0, height + 9.6, 0, 2.2, "gold")
    b.solid((-.6, height + 11.0, -.05), (.6, height + 11.07, .05), "gold")   # the slanted foot-bar, near enough
    # The four corner onions in blue.
    for x in (-w + 1.6, w - 1.6):
        for z in (-d + 1.6, d - 1.6):
            b.ring("render", x, z, 1.0, 1.0, height + .3, height + 2.0, 12, top_cap=True)
            onion(b, "blue", x, z, 1.05, height + 2.0, 2.4, 12)
            cross(b, x, height + 4.35, z, 1.0, "gold")
    # The porch: a little gabled roof on posts, the icon over the door.
    for x in (-1.8, 1.6):
        b.solid((x, 0, -d - 2.4), (x + .2, 3.6, -d - 2.2), "render")
    b.solid((-2.0, 3.6, -d - 2.5), (2.0, 3.8, -d), "render")
    gable(b, "render", "tin", -2.0, 2.0, 3.8, 1.2, -d - 2.5, -d, overhang=.1)
    b.solid((-.5, 3.5, -d - .06), (.5, 4.6, -d), "gold")
    b.solid((-.38, 3.62, -d - .08), (.38, 4.48, -d - .05), "icon")
    b.solid((-1.6, 0, -d - 1.4), (1.6, .2, -d), "stone")
    # Inside: the iconostasis across the east end with the royal doors, candle stands, benches.
    z = d - 2.6
    b.solid((-w + t, slab, z), (-1.0, 4.8, z + .25), "gold")
    b.solid((1.0, slab, z), (w - t, 4.8, z + .25), "gold")
    b.solid((-1.0, 3.0, z), (1.0, 4.8, z + .25), "gold")
    for x in (-5.4, -3.6, -2.2, 1.6, 3.0, 4.8):
        b.solid((x, 1.4, z - .03), (x + .9, 2.8, z), "icon")
        b.solid((x + .15, 3.3, z - .03), (x + .75, 4.3, z), "blue")
    for x in (-.95, .25):
        b.solid((x, slab, z + .05), (x + .7, 2.6, z + .15), "wood")        # the royal doors, half open
    for x, zz in ((-2.5, -3.0), (2.5, -3.0), (0, 1.0)):
        b.ring("gold", x, zz, .12, .12, slab, 1.1, 6)
        b.ring("gold", x, zz, .45, .4, 1.1, 1.2, 10, top_cap=True)
    for side in (-1, 1):
        b.solid((side * (w - t) - (.5 if side > 0 else 0), slab, -6.5), (side * (w - t) + (0 if side > 0 else .5), .65, 3.5), "wood")
    return b


def flag(b, x, z, height, cloth, pole="steel"):
    """A flagpole with its flag flying toward +X."""
    b.solid((x - .07, 0, z - .07), (x + .07, height, z + .07), pole)
    b.solid((x + .07, height - 1.6, z - .03), (x + 2.6, height - .1, z + .03), cloth)


def parliament():
    """Registaro de Verda: the island's parliament on the bay in Verda City. A neoclassical stone
    building (48 x 22 m, front faces -Z): a tall centre block with a six-column portico under a
    pediment and broad steps, lower wings either side, and over the centre a drum with a green
    copper dome and a lantern (top at 25.5 m). The raised ground floor (1.5 m) is one great
    enterable hall under the dome: the chamber's desk and benches, galleries of windows. Flags of
    Verda fly on two poles at the foot of the steps."""
    b = Builder()
    b.material("stone", window_tile((226, 218, 196), (180, 170, 146), (70, 92, 104), .3, .82, .42), BAY, FLOOR)
    b.material("ashlar", flat((222, 214, 192), 5), 3, 3)
    b.material("white", flat((240, 238, 230), 3), 3, 3)
    b.material("steps", flat((196, 192, 182), 5), 3, 3)
    b.material("floor", pavers(), 3, 3)
    b.material("plaster", flat((232, 226, 210), 3), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("copper", flat((88, 150, 128), 6), 3, 3)
    b.material("gold", flat((212, 172, 70), 2), 1, 1)
    b.material("wood", wood(), 3, 3)
    b.material("bench", flat((120, 40, 40), 4), 1, 1)
    b.material("green", flat((16, 128, 70), 2), 1, 1)
    b.material("steel", flat((150, 154, 160), 3), 3, 3)
    t, floor = .4, 1.5
    cw, cd, ch = 12.0, 11.0, 13.0     # centre block half-width, half-depth, height
    ww, wd, wh = 24.0, 9.0, 10.0      # wings out to x = +-24, half-depth 9
    # Plinth under everything (the raised floor), then the floor of the hall.
    b.solid((-ww, 0, -cd), (ww, floor, cd), "ashlar")
    b.box((-cw + t, floor, -cd + t), (cw - t, floor + .05, cd - t), {'+y': "floor"})
    # Centre block: front wall with the great doors and two tall windows, back and sides.
    front = [(-1.8, 1.8, floor, floor + 4.2), (-8.5, -6.0, floor + 1.2, floor + 6.5), (6.0, 8.5, floor + 1.2, floor + 6.5)]
    back = [(x, x + 2.4, floor + 1.2, floor + 6.5) for x in (-9.0, -4.0, 1.6, 6.6)]
    # The centre block's windows are real openings: plain ashlar round them, dressed in white
    # stone (the wings, sealed, keep their painted windows).
    wall_with_openings(b, 'x', -cd, (-cw, cw), ch, t, front, "ashlar", "plaster", -1)
    wall_with_openings(b, 'x', cd, (-cw, cw), ch, t, back, "ashlar", "plaster", +1)
    opening_trim(b, 'x', -cd, -1, front, "white", floor)
    opening_trim(b, 'x', cd, +1, back, "white", floor)
    b.material("glass", window_glass(), 1.2, 1.8)
    for a0, a1, _, _ in back:                    # the gallery level over the back windows
        window_box(b, 'x', cd, +1, a0, a1, floor + 8.2, floor + 10.2, "glass", "white")
    # Inner side walls open into the wings through wide arches.
    for x, out in ((-cw, -1), (cw, 1)):
        wall_with_openings(b, 'z', x, (-cd + t, cd - t), ch, t, [(-4, 4, floor, floor + 5)], "ashlar", "plaster", out)
    b.box((-cw, ch - .3, -cd), (cw, ch, cd), {'+y': "roof", '-y': "plaster"})
    b.solid((-cw - .3, ch - 1.2, -cd - .3), (cw + .3, ch - .3, cd + .3), "white")     # cornice
    # Wings: lower, sealed beyond the arches (offices), windowed all round.
    for sgn in (-1, 1):
        x0, x1 = sorted((sgn * cw, sgn * ww))
        b.box((x0, floor, -wd), (x1, wh, wd), {s: "stone" for s in ('+z', '-z', '+x' if sgn > 0 else '-x')}, v_origin=wh)
        b.box((x0, wh - .2, -wd), (x1, wh, wd), {'+y': "roof"})
        b.solid((x0 - (.3 if sgn < 0 else 0), wh - .9, -wd - .3), (x1 + (.3 if sgn > 0 else 0), wh - .2, wd + .3), "white")
    # The portico: steps, six columns, entablature and pediment.
    for k in range(5):
        z0 = -cd - 4.2 - 1.2 * k
        b.solid((-cw + .4 - .3 * k, 0, z0), (cw - .4 + .3 * k, floor - .3 * k, -cd), "steps")
    b.box((-cw + .4, floor - .05, -cd - 4.2), (cw - .4, floor, -cd), {'+y': "floor"})
    for x in (-10.0, -6.0, -2.0, 2.0, 6.0, 10.0):
        b.solid((x - .8, floor, -cd - 3.8), (x + .8, floor + .5, -cd - 2.2), "white")
        b.ring("white", x, -cd - 3.0, .6, .52, floor + .5, ch - 1.4, 12)
        b.solid((x - .8, ch - 1.4, -cd - 3.8), (x + .8, ch - 1.0, -cd - 2.2), "white")
    b.solid((-cw + .2, ch - 1.0, -cd - 4.2), (cw - .2, ch + .2, -cd), "white")
    b.pediment("white", -cw + .2, cw - .2, ch + .2, 3.4, -cd - 4.2, 4.2)
    b.solid((-1.4, ch + .9, -cd - 4.25), (1.4, ch + 1.7, -cd - 4.2), "gold")      # the arms of Verda
    # The drum, the dome and the lantern over the hall.
    b.ring("stone", 0, 0, 7.4, 7.4, ch, ch + 4.0, 24)
    b.ring("white", 0, 0, 7.8, 7.8, ch + 4.0, ch + 4.6, 24, top_cap=False)
    b.dome("copper", 0, 0, 7.6, ch + 4.6, 7, 24, 1.0)
    b.ring("white", 0, 0, 1.3, 1.3, ch + 12.0, ch + 14.2, 8)
    b.dome("copper", 0, 0, 1.5, ch + 14.2, 3, 8, 1.1)
    b.solid((-.08, ch + 15.6, -.08), (.08, ch + 16.6, .08), "gold")
    # Inside the hall: the president's desk on a dais, curved rows of red benches, a gallery rail.
    b.solid((-3.5, floor, 6.0), (3.5, floor + .4, 9.5), "wood")
    b.solid((-2.4, floor + .4, 7.0), (2.4, floor + 1.4, 7.8), "wood")
    for row, z in enumerate((-1.0, 1.4, 3.6)):
        span = 4.0 + row * 1.6
        b.solid((-span - 2.6, floor, z), (-1.4, floor + .5 + .2 * row, z + .7), "bench")
        b.solid((1.4, floor, z), (span + 2.6, floor + .5 + .2 * row, z + .7), "bench")
    # Flags at the foot of the steps.
    for x in (-cw - 1.5, cw + 1.5):
        flag(b, x, -cd - 9.5, 11.0, "green")
    return b


def town_hall():
    """Urbodomo: a county town's hall (20 x 14 m, two storeys, front faces -Z). Cream render with
    stone quoins, a four-column porch under a small pediment up three steps, a clock tower with a
    green cupola over the middle (top at 17 m) and a flag on the roof. The raised ground floor
    (0.6 m) is an enterable hall with the clerks' counter and benches for the public."""
    b = Builder()
    # Plain render: the walls' windows are real openings (dressed in stone below), not painted on.
    b.material("render", flat((232, 222, 196), 5), 3, 3)
    b.material("stone", flat((200, 192, 172), 5), 3, 3)
    b.material("white", flat((240, 238, 230), 3), 3, 3)
    b.material("floor", pavers(), 3, 3)
    b.material("plaster", flat((228, 222, 206), 3), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("copper", flat((88, 150, 128), 6), 3, 3)
    b.material("clock", flat((246, 244, 236), 1), 1, 1)
    b.material("hands", flat((30, 30, 32), 1), 1, 1)
    b.material("wood", wood(), 3, 3)
    b.material("green", flat((16, 128, 70), 2), 1, 1)
    b.material("steel", flat((150, 154, 160), 3), 3, 3)
    w, d, height, t, floor = 10.0, 7.0, 8.0, .3, .6
    b.solid((-w, 0, -d), (w, floor, d), "stone")
    b.box((-w + t, floor, -d + t), (w - t, floor + .05, d - t), {'+y': "floor"})
    front = [(-1.4, 1.4, floor, floor + 3.0), (-7.6, -5.4, floor + 1.0, floor + 2.8), (5.4, 7.6, floor + 1.0, floor + 2.8)]
    back = [(x, x + 2.0, floor + 1.0, floor + 2.8) for x in (-7.0, -3.0, 1.0, 5.0)]
    sides = [(-4.5, -2.5, floor + 1.0, floor + 2.8), (2.5, 4.5, floor + 1.0, floor + 2.8)]
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front, "render", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, back, "render", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, sides, "render", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, sides, "render", "plaster", +1)
    opening_trim(b, 'x', -d, -1, front, "stone", floor)
    opening_trim(b, 'x', d, +1, back, "stone", floor)
    opening_trim(b, 'z', -w, -1, sides, "stone", floor)
    opening_trim(b, 'z', w, +1, sides, "stone", floor)
    # The upper storey (the hall is open to the roof inside): glazed windows over the ones below.
    b.material("glass", window_glass(), 1.2, 1.8)
    up0, up1 = floor + 4.3, floor + 6.3
    for a0, a1, _, _ in front[1:]:
        window_box(b, 'x', -d, -1, a0, a1, up0, up1, "glass", "stone")
    for a0, a1, _, _ in back:
        window_box(b, 'x', d, +1, a0, a1, up0, up1, "glass", "stone")
    for a0, a1, _, _ in sides:
        window_box(b, 'z', -w, -1, a0, a1, up0, up1, "glass", "stone")
        window_box(b, 'z', w, +1, a0, a1, up0, up1, "glass", "stone")
    b.box((-w, height - .25, -d), (w, height, d), {'+y': "roof", '-y': "plaster"})
    b.solid((-w - .25, height - .8, -d - .25), (w + .25, height - .25, d + .25), "white")
    for x in (-w, w - .5):                                   # quoins at the corners
        for z in (-d - .05, d - .45):
            b.solid((x - .05, floor, z), (x + .55, height - .8, z + .5), "stone")
    # Porch: three steps, four columns, a small pediment.
    for k in range(3):
        b.solid((-5.2 - .3 * k, 0, -d - 3.0 - .9 * k), (5.2 + .3 * k, floor - .2 * k, -d), "stone")
    b.box((-5.0, floor - .05, -d - 3.0), (5.0, floor, -d), {'+y': "floor"})
    for x in (-4.2, -1.4, 1.4, 4.2):
        b.ring("white", x, -d - 2.4, .38, .33, floor, floor + 4.0, 10)
    b.solid((-5.0, floor + 4.0, -d - 3.0), (5.0, floor + 4.6, -d), "white")
    b.pediment("white", -5.0, 5.0, floor + 4.6, 1.6, -d - 3.0, 3.0)
    # The clock tower and its cupola, and a flag beside it.
    b.solid((-2.0, height, -2.0), (2.0, height + 5.0, 2.0), "render")
    b.solid((-2.2, height + 5.0, -2.2), (2.2, height + 5.4, 2.2), "white")
    for (nx, nz) in ((0, -1), (0, 1), (-1, 0), (1, 0)):
        cx, cz = nx * 2.02, nz * 2.02
        if nz:
            b.solid((cx - .9, height + 2.6, cz - .02), (cx + .9, height + 4.4, cz + .02), "clock")
            b.solid((cx - .05, height + 3.5, cz - .04 * nz), (cx + .05, height + 4.2, cz + .04 * nz), "hands")
            b.solid((cx, height + 3.45, cz - .04 * nz), (cx + .55, height + 3.55, cz + .04 * nz), "hands")
        else:
            b.solid((cx - .02, height + 2.6, cz - .9), (cx + .02, height + 4.4, cz + .9), "clock")
            b.solid((cx - .04 * nx, height + 3.5, cz - .05), (cx + .04 * nx, height + 4.2, cz + .05), "hands")
            b.solid((cx - .04 * nx, height + 3.45, cz), (cx + .04 * nx, height + 3.55, cz + .55), "hands")
    b.ring("white", 0, 0, 1.6, 1.6, height + 5.4, height + 6.4, 12)
    b.dome("copper", 0, 0, 1.8, height + 6.4, 4, 12, 1.1)
    b.solid((-.06, height + 8.3, -.06), (.06, height + 9.0, .06), "steel")
    flag(b, w - 1.5, -d + 1.5, height + 5.0, "green")
    # Inside: the clerks' counter, a partition, benches for the public.
    b.solid((-4.0, floor, 2.2), (4.0, floor + 1.1, 2.8), "wood")
    b.solid((-w + t, floor, 3.2), (-4.0, floor + 2.6, 3.4), "plaster")
    b.solid((4.0, floor, 3.2), (w - t, floor + 2.6, 3.4), "plaster")
    for x in (-6.5, -2.0, 2.0, 6.5):
        b.solid((x - 1.4, floor, -3.6), (x + 1.4, floor + .45, -3.1), "wood")
    return b


# ---------------------------------------------------------------- ground pieces
# ---------------------------------------------------------------- Norda Kvartalo
# The blocks north of downtown, built like a Chicago neighbourhood: greystone three-flats on raised
# basements with stoops and wooden back porches, red- and brown-brick walk-ups with black fire
# escapes and timber water tanks on the roof, corner taverns with neon in the windows and a blade
# sign, murals on the end walls, an alley down the middle of every block - and the "L", an
# elevated railway over the alley, its two trains running between three stations (world::north).
NORTH_STOREY = 3.4
L_DECK = 6.8                     # the deck's top: the rails stand on it (world::north::l_deck)
L_TRACKS = (-1.8, 1.8)           # the two tracks' centres across the deck
L_HALF = 3.8                     # the deck's half width
L_PLATFORM = 7.9                 # the stations' platform tops
L_PIECE = 20.0                   # a deck piece's length


def staves(seed=71):
    """A timber water tank's staves: weathered grey-brown boards, vertical."""
    c = Canvas(color=(118, 98, 80), seed=seed)
    for x in range(TEX):
        tone = c.rng.randint(-12, 12) if x % 8 else -34
        for y in range(TEX):
            c.px[y * TEX + x] = shade((118, 98, 80), tone + c.rng.randint(-5, 5))
    return c


def slats(color, gap, seed=73):
    """Porch railing / stair enclosure: vertical slats with dark gaps."""
    c = Canvas(color=color, seed=seed)
    c.noise(5)
    for x in range(0, TEX, 8):
        c.rect(x + 5, 6, x + 8, TEX, gap)
    c.rect(0, 0, TEX, 6, shade(color, 10))
    return c


def lattice(color, seed=79):
    """Riveted steel lattice girder: diagonal bracing in a frame, sky between."""
    c = Canvas(color=(0, 0, 0), seed=seed)
    c.px = [(150, 170, 186)] * (TEX * TEX)   # (sky behind: the girders read as open work)
    for y in range(TEX):
        for x in range(TEX):
            if (x + y) % 32 < 4 or (x - y) % 32 < 4 or y < 7 or y >= TEX - 7 or x % 32 < 3:
                c.px[y * TEX + x] = shade(color, c.rng.randint(-6, 6))
    return c


def ties():
    """The L's deck from above: timber ties across, a dark gap between."""
    c = Canvas(color=(44, 40, 36), seed=83)
    for y in range(0, TEX, 16):
        c.rect(0, y + 2, TEX, y + 12, (92, 74, 58), 8)
    return c


def mural(kind, seed=89):
    """A mural for an end wall (128 x 64, the whole wall): 'verda' - the island's green hills under
    a big sun, the sea, a green star; 'geometrio' - bold circles and bands in bright colours."""
    c = Canvas(128, 64, (238, 230, 210), seed)
    if kind == "verda":
        for y in range(64):
            c.rect(0, y, 128, y + 1, shade((96, 168, 220), int(40 * y / 64)))
        for y in range(64):
            for x in range(128):
                if (x - 92) ** 2 + (y - 18) ** 2 < 150:
                    c.px[y * 128 + x] = (252, 206, 64)
        for x in range(128):
            h1 = 34 + int(7 * math.sin(x / 13.0)) 
            h2 = 42 + int(5 * math.sin(x / 9.0 + 2))
            c.rect(x, h1, x + 1, 64, (34, 128, 66))
            c.rect(x, h2, x + 1, 64, (22, 98, 52))
            c.rect(x, 54 + int(1.5 * math.sin(x / 3.0)), x + 1, 64, (34, 92, 168))
        # the green star on a white disc, top left
        for y in range(64):
            for x in range(128):
                dx, dy = x - 22, y - 16
                if dx * dx + dy * dy < 140:
                    c.px[y * 128 + x] = (250, 250, 246)
                a = math.atan2(dy, dx)
                r = math.hypot(dx, dy)
                spike = 9 * (0.45 + 0.55 * abs(math.cos(2.5 * (a + math.pi / 2))))
                if r < spike:
                    c.px[y * 128 + x] = (0, 150, 64)
    else:
        colours = [(232, 64, 52), (248, 196, 40), (40, 120, 200), (24, 160, 96), (236, 110, 170)]
        for k in range(10):
            x0 = k * 13
            c.rect(x0, 0, x0 + 7, 64, colours[k % 5])
        rng = random.Random(seed)
        for k in range(7):
            cx, cy, r = rng.randint(10, 118), rng.randint(8, 56), rng.randint(6, 14)
            col = colours[(k + 2) % 5]
            for y in range(64):
                for x in range(128):
                    d = (x - cx) ** 2 + (y - cy) ** 2
                    if d < r * r:
                        c.px[y * 128 + x] = col if d > (r * .55) ** 2 else (250, 248, 240)
    c.noise(3)
    return c


def opening_trim(b, axis, face, outward, openings, trim, floor=0.0):
    """Stone dressings round real openings cut by wall_with_openings: a sill under each window (not
    a door, which starts at the floor) and a lintel over every one, standing proud of the outer
    face. For walls whose openings are real: a painted-window texture there would put fake windows
    beside and across the real ones."""
    o = outward
    for a0, a1, y0, y1 in openings:
        lo, hi = sorted((face, face + o * .16))
        spans = [(y1, y1 + .26)] + ([(y0 - .16, y0)] if y0 > floor + .05 else [])
        for h0, h1 in spans:
            if axis == 'x':
                b.solid((a0 - .14, h0, lo), (a1 + .14, h1, hi), trim)
            else:
                b.solid((lo, h0, a0 - .14), (hi, h1, a1 + .14), trim)


def window_box(b, axis, face, outward, a0, a1, y0, y1, glass="glass", trim="trim"):
    """A window on a wall: a glazed panel just proud of the face, a stone sill under it and a
    lintel over it. axis 'x': the wall runs along x at z = face (outward -1: facing -z)."""
    o = outward
    if axis == 'x':
        z0, z1 = sorted((face, face + o * .04))
        b.box((a0, y0, z0), (a1, y1, z1), {'-z' if o < 0 else '+z': glass})
        z0, z1 = sorted((face, face + o * .14))
        b.solid((a0 - .12, y0 - .14, z0), (a1 + .12, y0, z1), trim)
        b.solid((a0 - .12, y1, z0), (a1 + .12, y1 + .22, z1), trim)
    else:
        x0, x1 = sorted((face, face + o * .04))
        b.box((x0, y0, a0), (x1, y1, a1), {'-x' if o < 0 else '+x': glass})
        x0, x1 = sorted((face, face + o * .14))
        b.solid((x0, y0 - .14, a0 - .12), (x1, y0, a1 + .12), trim)
        b.solid((x0, y1, a0 - .12), (x1, y1 + .22, a1 + .12), trim)


def north_glass(b):
    b.material("glass", window_glass(), 1.2, 1.8)


def window_glass(seed=97):
    """A sash window: dark panes, a white frame, the bar between the sashes, a pale blind half down."""
    c = Canvas(color=(236, 232, 222), seed=seed)
    c.rect(4, 4, TEX - 4, TEX - 4, (46, 58, 70), 4)
    c.rect(4, 4, TEX - 4, 18, (204, 196, 172), 3)             # the blind
    c.rect(0, TEX // 2 - 2, TEX, TEX // 2 + 2, (236, 232, 222))  # meeting rail
    c.rect(TEX // 2 - 1, 0, TEX // 2 + 1, TEX, (236, 232, 222))
    return c


def water_tower(b, cx, cz, y0):
    """A rooftop water tank: a timber barrel on a steel stand under a conical cap."""
    b.material("staves", staves(), 1.2, 1.2)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    for dx in (-1.05, 1.05):
        for dz in (-1.05, 1.05):
            b.solid((cx + dx - .1, y0, cz + dz - .1), (cx + dx + .1, y0 + 3.0, cz + dz + .1), "iron")
    b.solid((cx - 1.15, y0 + 1.4, cz - .04), (cx + 1.15, y0 + 1.5, cz + .04), "iron")
    b.solid((cx - .04, y0 + 1.4, cz - 1.15), (cx + .04, y0 + 1.5, cz + 1.15), "iron")
    b.solid((cx - 1.55, y0 + 2.9, cz - 1.55), (cx + 1.55, y0 + 3.1, cz + 1.55), "iron")
    b.ring("staves", cx, cz, 1.45, 1.38, y0 + 3.1, y0 + 6.3, 14)
    b.ring("staves", cx, cz, 1.5, .06, y0 + 6.3, y0 + 7.4, 14)
    for y in (y0 + 3.5, y0 + 4.6, y0 + 5.7):
        b.ring("iron", cx, cz, 1.47, 1.46, y, y + .07, 14)


def fire_escape(b, x0, x1, face, first, last, base, storey):
    """Black steel fire escape on the front (-z) wall at z = face: a grated balcony at each floor
    from `first` to `last`, railings, stairs between them, a drop ladder under the lowest."""
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    depth = 1.0
    for s in range(first, last + 1):
        y = base + s * storey
        b.solid((x0, y - .08, face - depth), (x1, y, face), "iron")
        b.solid((x0, y + .92, face - depth), (x1, y + 1.0, face - depth + .05), "iron")
        b.solid((x0, y + .45, face - depth), (x1, y + .5, face - depth + .04), "iron")
        for xs in (x0, x1 - .05):
            b.solid((xs, y, face - depth), (xs + .05, y + 1.0, face), "iron")
        x = x0
        while x < x1:
            b.solid((x, y, face - depth), (x + .025, y + .92, face - depth + .025), "iron")
            x += .35
        if s > first:   # the stair down to the balcony below, along the rail
            steps = 12
            for k in range(steps):
                t = (k + .5) / steps
                yy = y - t * storey
                xx = x1 - .4 - t * (x1 - x0 - 1.2)
                b.solid((xx - .2, yy - .04, face - depth + .1), (xx + .2, yy, face - depth + .75), "iron")
    y = base + first * storey
    for xs in (x0 + .25, x0 + .7):   # the drop ladder, hooked up under the lowest balcony
        b.solid((xs, y - 2.2, face - .9), (xs + .04, y - .08, face - .86), "iron")
    for k in range(7):
        b.solid((x0 + .25, y - 2.1 + k * .3, face - .9), (x0 + .74, y - 2.06 + k * .3, face - .86), "iron")


def back_porch(b, w, back, base, storeys, storey):
    """Chicago's wooden back porches across the back wall (+z at `back`): a deck at each flat's
    floor on posts, slatted railings, a roof over the top one and a closed stair tower beside."""
    b.material("porch", wood(), 2, 2)
    b.material("slats", slats((196, 176, 140), (60, 50, 40)), 1, 1)
    depth = 2.6
    for s in range(storeys):
        y = base + s * storey
        b.solid((-w + .1, y - .2, back), (w - 1.5, y, back + depth), "porch")
        b.box((-w + .1, y, back + depth - .06), (w - 1.5, y + 1.0, back + depth), {'+z': "slats", '-z': "slats", '+y': "porch"})
        b.box((-w + .1, y, back), (-w + .16, y + 1.0, back + depth), {'-x': "slats", '+x': "slats", '+y': "porch"})
    top = base + storeys * storey - .4
    b.solid((-w, top, back), (w - 1.4, top + .15, back + depth + .2), "porch")
    for x in (-w + .1, w - 1.7):
        b.solid((x, 0, back + depth - .2), (x + .2, top, back + depth), "porch")
    b.box((w - 1.4, 0, back), (w, top + .15, back + depth + .2),
          {'+x': "slats", '-x': "slats", '+z': "slats", '-z': "slats", '+y': "porch"})


NORTH_SLAB = .2
NORTH_LANE = 1.3                 # each of a stair's two lanes (switchback flights)


def walk_in(b, w, d, heights, base, faces, inner, floor_mat, door, back_door=None, openings=(), t=.25, back_openings=(), side_openings=(),
            east_openings=None):
    """Make a Norda Kvartalo building enterable: hollow walls from the ground (front at -Z) with a
    front door and a back door on the bottom storey, a floor on each storey (the first at `base`,
    solid below it), switchback stairs up the +X wall - flight s from floor s to floor s + 1 in lane
    s % 2, 0.2 m risers and 0.28 m treads, each floor open over the flight that arrives at it - and
    the roof slab. heights: each storey's height, bottom up. faces: the walls' outer materials
    (front, back, -x side, +x side). openings: more front openings (x0, x1, y0, y1); back_openings
    the same on the back wall; side_openings (z0, z1, y0, y1) on both side walls, or on the -x one
    only when east_openings gives the +x wall's.
    Returns (the first flight's lane centre x, where it starts z, its run, the floors' tops)."""
    slab = NORTH_SLAB
    b.material("stair", flat((96, 84, 72), 5), 1, 1)
    levels = [base]
    for h in heights:
        levels.append(levels[-1] + h)
    top = levels[-1]
    front, back, west, east = faces
    fo = [(door[0], door[1], base + slab, base + slab + 2.4)] + list(openings)
    bo = ([(back_door[0], back_door[1], base + slab, base + slab + 2.3)] if back_door else []) + list(back_openings)
    wall_with_openings(b, 'x', -d, (-w, w), top, t, fo, front, inner, -1)
    wall_with_openings(b, 'x', d, (-w, w), top, t, bo, back, inner, +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), top, t, list(side_openings), west, inner, -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), top, t, list(side_openings if east_openings is None else east_openings), east, inner, +1)
    lane = lambda f: (w - t - NORTH_LANE * (1 + f % 2), w - t - NORTH_LANE * (f % 2))
    sz0 = -d + 2.5
    runs = [int(round(h / .2)) * .28 for h in heights]
    b.box((-w + t, 0, -d + t), (w - t, base + slab, d - t), {'+y': floor_mat})
    for f in range(1, len(levels)):
        y = levels[f]
        if f == len(levels) - 1:
            b.box((-w + t, y, -d + t), (w - t, y + slab, d - t), {'+y': "roof", '-y': inner})
            continue
        hx0, hx1 = lane(f - 1)
        hz0, hz1 = sz0, sz0 + runs[f - 1]
        faces_ = {'+y': floor_mat, '-y': inner, '+x': inner, '-x': inner, '+z': inner, '-z': inner}
        for lo, hi in (((-w + t, y, -d + t), (hx0, y + slab, d - t)), ((hx1, y, -d + t), (w - t, y + slab, d - t)),
                       ((hx0, y, -d + t), (hx1, y + slab, hz0)), ((hx0, y, hz1), (hx1, y + slab, d - t))):
            if hi[0] - lo[0] > 1e-3 and hi[2] - lo[2] > 1e-3:
                b.box(lo, hi, faces_)
    for f in range(len(heights) - 1):
        x0, x1 = lane(f)
        n = int(round(heights[f] / .2))
        stair_flight(b, x0, x1, sz0, levels[f] + slab, heights[f], n, f % 2, floor_mat, "stair",
                     wall=f % 2 == 0)
    if len(heights) > 1:
        party_wall_trim(b, w - t, d - t, [y + slab for y in levels[:-1]])
    return (sum(lane(0)) / 2, sz0, runs[0], [y + slab for y in levels[:-1]])


def three_flat(stone, side_brick, cornice, seed):
    """A greystone three-flat (front -Z, 7.6 x 18 m, enterable): a flat on each of three floors over
    a raised garden level, a limestone front with a three-sided bay, a stoop up to the door, a
    pressed-metal cornice; common brick sides and back, wooden porches on the back (a door out to
    the first floor's); the stairs up the +X wall inside."""
    b = Builder()
    north_glass(b)
    w, d = 3.8, 9.0
    base, storey = 1.2, NORTH_STOREY
    top = base + 3 * storey
    b.material("stone", limestone(stone, seed), 1.2, 1.2)
    b.material("rustic", limestone(shade(stone, -26), seed + 1), .6, .6)
    b.material("side", brick(side_brick, seed=seed), 1.2, 1.2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("cornice", flat(cornice, 4), 1, 1)
    b.material("trim", flat(shade(stone, 18), 4), 1, 1)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    b.material("plaster", flat((206, 196, 178), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    walk_in(b, w, d, [storey] * 3, base, ("stone", "side", "side", "side"), "plaster", "floor", (.9, 2.6), (-2.6, -1.4))
    b.box((-w, 0, -d - .02), (w, base, -d), {'-z': "rustic"})
    # The bay: three sides of stone, a window in each, the whole height of the flats.
    bx0, bx1, bd = -3.4, -.4, 1.0
    b.box((bx0, base, -d - bd), (bx1, top, -d), {'-z': "stone", '+x': "stone", '-x': "stone", '+y': "roof"})
    for s in range(3):
        y0 = base + s * storey + .85
        window_box(b, 'x', -d - bd, -1, bx0 + .55, bx1 - .55, y0, y0 + 1.9)
        window_box(b, 'z', bx0, -1, -d - bd + .2, -d - .2, y0, y0 + 1.9)
        window_box(b, 'z', bx1, 1, -d - bd + .2, -d - .2, y0, y0 + 1.9)
        if s:
            window_box(b, 'x', -d, -1, .8, 2.7, y0, y0 + 1.9)
        window_box(b, 'x', d, 1, .4, 1.8, y0, y0 + 1.7)
    for x0, x1 in ((-3.0, -1.6), (.8, 2.6)):   # the garden flat's low windows
        window_box(b, 'x', -d - (bd if x1 < 0 else 0), -1, x0, x1, .35, 1.0)
    # The doorway at the top of the stoop: a transom over it, a stone surround.
    b.box((.9, base + 2.65, -d - .05), (2.6, base + 3.0, -d), {'-z': "glass"})
    b.solid((.7, base + 3.0, -d - .2), (2.8, base + 3.3, -d), "trim")
    for k in range(6):
        b.solid((.75, 0, -d - (k + 1) * .3), (2.75, base - k * .2, -d - k * .3), "stone")
    for x in (.7, 2.75):
        b.solid((x, base - 1.2, -d - 1.8), (x + .05, base + .9, -d - 1.75), "iron")
        b.solid((x, base + .85, -d - 1.8), (x + .05, base + .9, -d), "iron")
    # The cornice: deep at the front, on brackets; a coping round the parapet.
    b.solid((-w - .1, top - .35, -d - bd - .45), (w + .1, top + .75, -d - bd + .1), "cornice")
    b.solid((-w - .1, top - .35, -d - bd + .1), (w + .1, top + .75, -d), "cornice")
    for x in (-3.2, -1.9, -.6, .7, 2.0, 3.3):
        b.solid((x - .1, top - .85, -d - bd - .35), (x + .1, top - .35, -d - bd), "cornice")
    for lo, hi in (((-w, top, -d), (-w + .25, top + .6, d)), ((w - .25, top, -d), (w, top + .6, d)), ((-w, top, d - .25), (w, top + .6, d))):
        b.solid(lo, hi, "side")
    back_porch(b, w, d, base, 3, storey)
    return b


def walkup(brick_color, trim, shop, mural_kind, seed):
    """A four-storey brick walk-up (front -Z, 16 x 18 m, enterable): six windows a floor with stone
    sills and lintels and a band at each floor, a pressed-metal cornice, a black fire escape across
    the right of the front, a timber water tank on the roof, the stairs up the +X wall inside; a
    shop on the ground floor if `shop` (a corner store: display windows, a counter, shelves); a
    mural over the -x end wall if `mural_kind`."""
    b = Builder()
    north_glass(b)
    w, d = 8.0, 9.0
    storey = NORTH_STOREY
    ground = 3.8 if shop else 3.4
    top = ground + 3 * storey
    b.material("brick", brick(brick_color, seed=seed), 1.2, 1.2)
    b.material("trim", flat(trim, 4), 1, 1)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("cornice", flat((52, 56, 54), 4), 1, 1)
    b.material("plaster", flat((210, 200, 182), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    b.material("frame", flat((30, 34, 32), 3), 1, 1)
    display = ((-7.2, -1.6, .6, 3.0), (1.6, 4.6, .6, 3.0)) if shop else ()
    walk_in(b, w, d, [ground, storey, storey, storey], 0, ("brick", "brick", "brick", "brick"), "plaster", "floor", (-1.0, 1.0), (-6.4, -5.2), display)
    cols = (-6.0, -3.6, -1.2, 1.2, 3.6, 6.0)
    for s in range(4):
        y0 = (0 if s == 0 else ground + (s - 1) * storey) + .9
        if s:
            for cx in cols:
                window_box(b, 'x', -d, -1, cx - .6, cx + .6, y0, y0 + 1.8)
                window_box(b, 'x', d, 1, cx - .6, cx + .6, y0, y0 + 1.7)
            b.solid((-w - .02, y0 - .9 - .1, -d - .1), (w + .02, y0 - .9 + .15, -d), "trim")   # the band at the floor
    if shop:
        b.material("goods", stripes((60, 110, 160), (214, 170, 60), width=6, seed=seed), .8, .8)
        b.material("shelf", wood(), 1, 1)
        for x0, x1, y0, y1 in display:
            b.box((x0, y0, -d + .1), (x1, y1, -d + .12), {'-z': "glass", '+z': "glass"})
            b.solid((x0 - .1, y1, -d - .12), (x1 + .1, y1 + .12, -d), "frame")
        b.solid((-w, 3.0, -d - .14), (w, 3.7, -d), "trim")             # the sign band
        b.solid((-6.0, NORTH_SLAB, -2.0), (-1.5, NORTH_SLAB + 1.0, -1.3), "shelf")   # the counter
        for z in (1.5, 4.5):
            b.solid((-7.6, NORTH_SLAB, z - .3), (-2.0, NORTH_SLAB + 1.8, z + .3), "shelf")
            b.box((-7.5, NORTH_SLAB + .3, z - .32), (-2.1, NORTH_SLAB + 1.7, z - .3), {'-z': "goods"})
    else:
        for cx in cols:
            if abs(cx) > 2:
                window_box(b, 'x', -d, -1, cx - .6, cx + .6, 1.0, 2.6)
        b.solid((-1.4, 2.7, -d - .3), (1.4, 3.05, -d), "trim")
    b.solid((-w - .15, top - .4, -d - .6), (w + .15, top + .8, -d), "cornice")
    for x in [-7.5 + k * 1.5 for k in range(11)]:
        b.solid((x - .1, top - .9, -d - .45), (x + .1, top - .4, -d), "cornice")
    for lo, hi in (((-w, top, -d), (-w + .3, top + .8, d)), ((w - .3, top, -d), (w, top + .8, d)), ((-w, top, d - .3), (w, top + .8, d))):
        b.solid(lo, hi, "brick")
    fire_escape(b, 2.3, 7.4, -d, 1, 3, ground - storey, storey)
    water_tower(b, -4.2, 4.0, top + NORTH_SLAB)
    b.solid((2.0, top, 2.0), (4.4, top + 2.4, 4.6), "brick")   # the stair's bulkhead
    if mural_kind:
        b.material("mural", mural(mural_kind, seed), 1, 1)
        x = -w - .03
        y0, y1, z0, z1 = 1.2, top - .6, -d + .6, d - .6
        b.raw("mural", [(x, y0, z1), (x, y0, z0), (x, y1, z0), (x, y1, z1)], (-1, 0, 0), [(1, 1), (0, 1), (0, 0), (1, 0)])
    return b


def corner_tavern(brick_color, seed):
    """A corner tavern (front -Z, 12 x 16 m, two storeys, enterable): a bar behind dark glass with
    neon in the windows, the counter and tables inside, a blade sign over the pavement, a canopy
    over the door; the stairs up the +X wall to the flat upstairs."""
    b = Builder()
    north_glass(b)
    w, d = 6.0, 8.0
    ground, storey = 4.0, NORTH_STOREY
    top = ground + storey
    b.material("brick", brick(brick_color, seed=seed), 1.2, 1.2)
    b.material("trim", flat((204, 194, 170), 4), 1, 1)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("frame", flat((30, 34, 32), 3), 1, 1)
    b.material("bar", flat((58, 34, 26), 5), 1, 1)
    b.material("pane", flat((40, 30, 26), 6), 1, 1)
    b.material("neon_red", flat((255, 70, 64), 3), 1, 1)
    b.material("neon_blue", flat((80, 200, 255), 3), 1, 1)
    b.material("neon_gold", flat((255, 210, 80), 3), 1, 1)
    b.material("blade", stripes((176, 28, 34), (246, 230, 190), width=10, seed=seed), .6, .6)
    b.material("canopy", flat((22, 82, 54), 4), 1, 1)
    b.material("plaster", flat((120, 90, 70), 4), 3, 3)
    b.material("floor", wood(), 3, 3)
    walk_in(b, w, d, [ground, storey], 0, ("brick", "brick", "brick", "brick"), "plaster", "floor", (-1.0, 1.0), (3.4, 4.6))
    # The bar's windows: dark glass in a black frame on both street sides, neon signs in them.
    neon = ("neon_red", "neon_blue", "neon_gold")
    for k, (a0, a1) in enumerate(((-5.4, -2.2), (2.2, 5.4))):
        b.box((a0, .6, -d - .06), (a1, 3.2, -d), {'-z': "pane"})
        b.solid((a0 - .1, .5, -d - .12), (a1 + .1, .6, -d), "frame")
        b.solid((a0 - .1, 3.2, -d - .12), (a1 + .1, 3.32, -d), "frame")
        m = neon[(seed + k) % 3]
        b.solid(((a0 + a1) / 2 - .8, 1.8, -d - .1), ((a0 + a1) / 2 + .8, 2.3, -d - .07), m)
        b.solid(((a0 + a1) / 2 - .5, 2.4, -d - .1), ((a0 + a1) / 2 + .5, 2.55, -d - .07), neon[(seed + k + 1) % 3])
    for side, o in ((-w, -1), (w, 1)):
        for a0, a1 in ((-6.4, -3.4), (-1.6, 1.4)):
            b.box((min(side, side + o * .06), .6, a0), (max(side, side + o * .06), 3.2, a1), {'-x' if o < 0 else '+x': "pane"})
            b.solid((min(side, side + o * .1), 3.2, a0 - .1), (max(side, side + o * .1), 3.32, a1 + .1), "frame")
        b.solid((min(side, side + o * .1), 2.0, -5.6), (max(side, side + o * .1), 2.4, -4.2), neon[(seed + 2) % 3])
    b.solid((-1.6, 2.9, -d - 1.4), (1.6, 3.05, -d), "canopy")
    b.solid((-w, ground - .4, -d - .14), (w, ground - .1, -d), "trim")
    # Inside: the bar along the back, stools, two tables, bottles on the back bar, neon over it.
    f = NORTH_SLAB
    b.solid((-5.2, f, 4.6), (1.8, f + 1.1, 5.4), "bar")
    b.solid((-5.3, f + 1.1, 4.5), (1.9, f + 1.2, 5.5), "frame")
    b.solid((-5.4, f, 7.2), (1.8, f + 2.0, 7.7), "bar")
    b.solid((-4.0, f + 2.2, 7.6), (-1.0, f + 2.6, 7.7), neon[(seed + 1) % 3])
    for x in (-4.2, -2.6, -1.0, .6):
        b.solid((x - .2, f, 3.6), (x + .2, f + .75, 4.0), "frame")
    for x, z in ((-3.5, -2.0), (-.5, .5)):
        b.solid((x - .5, f, z - .5), (x + .5, f + .8, z + .5), "bar")
    for cx in (-4.0, -1.4, 1.4, 4.0):
        window_box(b, 'x', -d, -1, cx - .6, cx + .6, ground + .9, ground + 2.7)
    for cz in (-5.0, -1.0, 3.0):
        window_box(b, 'z', -w, -1, cz - .6, cz + .6, ground + .9, ground + 2.7)
        window_box(b, 'z', w, 1, cz - .6, cz + .6, ground + .9, ground + 2.7)
    b.solid((-w - .15, top - .3, -d - .4), (w + .15, top + .5, -d), "frame")
    for lo, hi in (((-w, top, -d), (-w + .3, top + .5, d)), ((w - .3, top, -d), (w, top + .5, d)), ((-w, top, d - .3), (w, top + .5, d))):
        b.solid(lo, hi, "brick")
    # The blade sign, out over the pavement at the corner, lit along its edge.
    b.solid((-w + .5, ground - .2, -d - 1.7), (-w + .75, top - .2, -d - .1), "blade")
    b.solid((-w + .48, ground - .25, -d - 1.75), (-w + .77, ground - .2, -d - .1), "neon_gold")
    b.solid((-w + .48, top - .2, -d - 1.75), (-w + .77, top - .15, -d - .1), "neon_gold")
    return b


def l_deck(length=L_PIECE):
    """A 20 m piece of the L's deck, along Z: two lattice girders, timber ties, two tracks of
    rails and a third rail, a walkway rail along each edge. Bottom at 5.4 m, deck top at L_DECK."""
    b = Builder()
    b.material("lattice", lattice((58, 72, 66)), 1.5, 1.5)
    b.material("steel", flat((58, 72, 66), 4), 1, 1)
    b.material("ties", ties(), 2, 2)
    b.material("rail", flat((176, 176, 180), 3), 1, 1)
    h = length / 2
    for x in (-L_HALF, L_HALF - .25):
        b.box((x, 5.4, -h), (x + .25, L_DECK + .1, h), {s: "lattice" for s in ('+x', '-x')})
        b.solid((x, L_DECK + .1, -h), (x + .25, L_DECK + .3, h), "steel")
    b.box((-L_HALF, L_DECK - .25, -h), (L_HALF, L_DECK, h), {'+y': "ties", '-y': "steel"})
    for x in (-L_HALF + .9, -.25, L_HALF - 1.15):
        b.solid((x, 5.6, -h), (x + .25, L_DECK - .25, h), "steel")   # stringers
    for cx in L_TRACKS:
        for r in (-.72, .72):
            b.solid((cx + r - .04, L_DECK, -h), (cx + r + .04, L_DECK + .16, h), "rail")
        b.solid((cx + 1.05, L_DECK + .02, -h), (cx + 1.15, L_DECK + .12, h), "steel")   # the third rail
    return b


def l_bent_wide():
    """A wide bent of the L, for a stretch over a street: the posts out on the verges 6.2 m either
    side, a deep cap girder across the street the deck sits on."""
    b = Builder()
    b.material("steel", flat((58, 72, 66), 4), 1, 1)
    b.material("footing", flat((168, 164, 156), 5), 1, 1)
    for x in (-6.2, 6.2):
        b.solid((x - .5, 0, -.5), (x + .5, .4, .5), "footing")
        b.solid((x - .22, .4, -.22), (x + .22, 5.4, .22), "steel")
    b.solid((-6.6, 4.8, -.35), (6.6, 5.4, .35), "steel")
    for x in (-6.2, 6.2):                                       # knee braces
        inward = 1.0 if x < 0 else -1.0
        for k in range(4):
            b.solid((x + inward * (.2 + k * .3) - .1, 4.0 + k * .2, -.1), (x + inward * (.2 + k * .3) + .1, 4.2 + k * .2, .1), "steel")
    return b


def l_car():
    """One car of an L train (14.7 m along Z, 2.8 m wide): brushed steel, a band of windows, a red
    stripe, two doors a side, a headlamp pair and a gangway end, a bogie at each end. Origin: the
    rails' top, centred. Two make a train; the game draws each on its own stretch of a curve."""
    b = Builder()
    b.material("body", flat((188, 192, 196), 4), 1, 1)
    b.material("band", window_glass(seed=101), 1.4, 1.2)
    b.material("stripe", flat((186, 30, 38), 3), 1, 1)
    b.material("door", flat((150, 154, 158), 3), 1, 1)
    b.material("under", flat((36, 36, 38), 3), 1, 1)
    b.material("lamp", flat((255, 244, 210), 2), 1, 1)
    b.material("roofing", flat((150, 152, 154), 4), 1, 1)
    z0, z1 = -7.35, 7.35
    b.box((-1.4, 1.0, z0), (1.4, 3.6, z1), {'+x': "body", '-x': "body", '+z': "body", '-z': "body", '-y': "under"})
    b.solid((-1.3, 3.6, z0 + .2), (1.3, 3.8, z1 - .2), "roofing")
    for x, face in ((-1.42, '-x'), (1.4, '+x')):
        b.box((x, 2.0, z0 + .6), (x + .02, 3.2, z1 - .6), {face: "band"})
        b.box((x, 1.55, z0 + .2), (x + .02, 1.75, z1 - .2), {face: "stripe"})
        for dz in (3.6, 10.8):
            b.box((x - (.01 if x < 0 else -.01), 1.05, z0 + dz - .7), (x + .02, 3.2, z0 + dz + .7), {face: "door"})
    for z, face in ((z0, '-z'), (z1, '+z')):
        zz = z - .02 if face == '-z' else z
        b.box((-.9, 2.2, zz), (.9, 3.1, zz + .02), {face: "band"})
        for x in (-1.0, .8):
            b.box((x, 1.5, zz), (x + .2, 1.75, zz + .02), {face: "lamp"})
    for zc in (z0 + 2.6, z1 - 2.6):
        b.solid((-1.1, 0, zc - 1.3), (1.1, 1.0, zc + 1.3), "under")
    return b


def l_bent():
    """A bent of the L: two steel columns on footings and the cap girder the deck sits on (the
    deck runs along Z over it)."""
    b = Builder()
    b.material("steel", flat((58, 72, 66), 4), 1, 1)
    b.material("footing", flat((168, 164, 156), 5), 1, 1)
    for x in (-3.0, 3.0):
        b.solid((x - .5, 0, -.5), (x + .5, .4, .5), "footing")
        b.solid((x - .22, .4, -.22), (x + .22, 5.4, .22), "steel")
        b.solid((x - .35, 4.6, -.08), (x + .35, 5.0, .08), "steel")
    b.solid((-L_HALF, 4.9, -.3), (L_HALF, 5.4, .3), "steel")
    return b


def l_station():
    """A station on the L (40 m along Z): a side platform beyond each track at L_PLATFORM, on
    posts, with railings, a canopy and benches; stairs down beside each platform at the +Z end."""
    b = Builder()
    b.material("steel", flat((58, 72, 66), 4), 1, 1)
    b.material("deck", pavers(), 3, 3)
    b.material("edge", flat((236, 200, 40), 3), 1, 1)
    b.material("canopy", flat((40, 92, 70), 4), 1, 1)
    b.material("tread", flat((120, 118, 112), 4), 1, 1)
    b.material("bench", wood(), 2, 2)
    h = 20.0
    for side in (-1, 1):
        x0, x1 = sorted((side * (L_HALF + .1), side * (L_HALF + 3.1)))
        b.box((x0, L_PLATFORM - .3, -h), (x1, L_PLATFORM, h), {'+y': "deck", '-y': "steel", '+x': "steel", '-x': "steel", '+z': "steel", '-z': "steel"})
        inner = x0 if side > 0 else x1 - .4
        b.solid((inner, L_PLATFORM, -h), (inner + .4, L_PLATFORM + .01, h), "edge")
        # The outer railing, open only onto the stair's landing (z .4 to 2); railed along the stair
        # itself, which drops away beside the platform.
        outer = x1 - .06 if side > 0 else x0
        b.solid((outer, L_PLATFORM, -h), (outer + .06, L_PLATFORM + 1.1, .4), "steel")
        b.solid((outer, L_PLATFORM, 2.0), (outer + .06, L_PLATFORM + 1.1, h), "steel")
        for z in (-16, -6, 4, 14):
            b.solid((x0 + 1.2, 0, z - .15), (x0 + 1.5, L_PLATFORM - .3, z + .15), "steel")
            b.solid((x0 + 1.2, L_PLATFORM, z - .1), (x0 + 1.5, L_PLATFORM + 3.0, z + .1), "steel")
        b.solid((x0 - .2, L_PLATFORM + 3.0, -14), (x1 + .2, L_PLATFORM + 3.2, 14), "canopy")
        for z in (-10, 0, 10):
            b.solid((x0 + .9, L_PLATFORM, z - 1), (x0 + 1.8, L_PLATFORM + .45, z + 1), "bench")
        # The stair: 0.2 m risers, 0.3 m treads, down along +Z beside the platform.
        sx0, sx1 = sorted((side * (L_HALF + 3.1), side * (L_HALF + 4.5)))
        steps = int(round(L_PLATFORM / .2))
        z_top = 2.0
        for k in range(steps):
            y = L_PLATFORM - k * .2
            z = z_top + k * .3
            b.solid((sx0, max(0.0, y - .25), z), (sx1, y, z + .3), "tread")
        b.solid((sx0, L_PLATFORM - .3, z_top - 1.6), (sx1, L_PLATFORM, z_top), "deck")   # the landing
        far = sx1 - .05 if side > 0 else sx0
        b.solid((far, L_PLATFORM, z_top - 1.6), (far + .05, L_PLATFORM + 1.1, z_top), "steel")         # railed round
        b.solid((sx0, L_PLATFORM, z_top - 1.6), (sx1, L_PLATFORM + 1.1, z_top - 1.54), "steel")
        for k in range(0, steps, 4):
            y = L_PLATFORM - k * .2
            b.solid((far, y, z_top + k * .3), (far + .05, y + 1.0, z_top + k * .3 + .06), "steel")
        b.solid((far, L_PLATFORM + .95, z_top), (far + .05, L_PLATFORM + 1.0, z_top + 1.2), "steel")
        for z in (z_top + 3, z_top + 7):
            b.solid((sx0 + .5, 0, z - .1), (sx0 + .8, L_PLATFORM - (z - z_top) / .3 * .2 - .25, z + .1), "steel")
    return b


def l_train():
    """An L train of two cars (30 m along Z, 2.8 m wide): brushed steel, a band of windows, a red
    stripe, doors, headlamps at both ends, the bogies under. Origin: the rails' top, centred."""
    b = Builder()
    b.material("body", flat((188, 192, 196), 4), 1, 1)
    b.material("band", window_glass(seed=101), 1.4, 1.2)
    b.material("stripe", flat((186, 30, 38), 3), 1, 1)
    b.material("door", flat((150, 154, 158), 3), 1, 1)
    b.material("under", flat((36, 36, 38), 3), 1, 1)
    b.material("lamp", flat((255, 244, 210), 2), 1, 1)
    b.material("roofing", flat((150, 152, 154), 4), 1, 1)
    for k, (z0, z1) in enumerate(((-15.0, -.3), (.3, 15.0))):
        b.box((-1.4, 1.0, z0), (1.4, 3.6, z1), {'+x': "body", '-x': "body", '+z': "body", '-z': "body", '-y': "under"})
        b.solid((-1.3, 3.6, z0 + .2), (1.3, 3.8, z1 - .2), "roofing")
        for x, face in ((-1.42, '-x'), (1.4, '+x')):
            b.box((x, 2.0, z0 + .6), (x + .02, 3.2, z1 - .6), {face: "band"})
            b.box((x, 1.55, z0 + .2), (x + .02, 1.75, z1 - .2), {face: "stripe"})
            for dz in (3.6, 10.8):
                b.box((x - (.01 if x < 0 else -.01), 1.05, z0 + dz - .7), (x + .02, 3.2, z0 + dz + .7), {face: "door"})
        for z, face in ((z0, '-z'), (z1, '+z')):
            zz = z - .02 if face == '-z' else z
            b.box((-.9, 2.2, zz), (.9, 3.1, zz + .02), {face: "band"})
            for x in (-1.0, .8):
                b.box((x, 1.5, zz), (x + .2, 1.75, zz + .02), {face: "lamp"})
        for zc in (z0 + 2.6, z1 - 2.6):
            b.solid((-1.1, 0, zc - 1.3), (1.1, 1.0, zc + 1.3), "under")
    b.solid((-.6, 1.4, -.3), (.6, 3.2, .3), "under")   # the gangway between the cars
    return b


def alley_block():
    """A 68 m block pad with an alley down the middle (along X): two sidewalk halves at 0.15 m,
    the alley's asphalt between them at street level, kerbs along it."""
    b = Builder()
    b.material("pavers", pavers(), 3, 3)
    b.material("curb", flat((150, 148, 142), 4), 3, 1)
    b.material("alley", asphalt(), 3, 3)
    h, top, half = 34.0, .15, 3.0
    sides = {'+x': "curb", '-x': "curb", '+z': "curb", '-z': "curb", '-y': "curb"}
    b.box((-h, 0, -h), (h, top, -half), {**sides, '+y': "pavers"})
    b.box((-h, 0, half), (h, top, h), {**sides, '+y': "pavers"})
    b.box((-h, .07, -half), (h, .09, half), {'+y': "alley"})
    return b


# ---------------------------------------------------------------- Sovaĝejo's country
# The backcountry round Sovaĝejo (world::county): log cabins, a weatherboard farmhouse, Fajrejo's
# general store and mechanic's shed, and the yard things of country homes - a generator on its
# skid, a deer stand, a boat on its trailer, a covered woodpile, an outhouse, a mailbox.
def logs(seed=103):
    """Round logs laid up a cabin wall: four to a 1.2 m tile, chinking between them."""
    c = Canvas(color=(76, 54, 36), seed=seed)
    for y in range(0, TEX, 16):
        for x in range(TEX):
            for k in range(14):
                tone = int(26 * math.sin((k + .5) / 14 * math.pi)) - 10
                c.px[(y + k) * TEX + x] = shade((122, 86, 54), tone + c.rng.randint(-6, 6))
        c.rect(0, y + 14, TEX, y + 16, (186, 176, 150), 4)
    return c


def corrugated(base=(150, 152, 150), rust=(140, 84, 44), seed=107):
    """Corrugated tin: ridges, a few rust streaks."""
    c = Canvas(color=base, seed=seed)
    for x in range(TEX):
        tone = 18 if x % 8 < 3 else -10
        for y in range(TEX):
            c.px[y * TEX + x] = shade(base, tone + c.rng.randint(-4, 4))
    for _ in range(5):
        x0, y0 = c.rng.randint(0, TEX - 6), c.rng.randint(0, TEX - 20)
        c.rect(x0, y0, x0 + c.rng.randint(2, 6), y0 + c.rng.randint(8, 30), rust, 8)
    return c


def fieldstone(seed=109):
    """Fieldstone laid in mortar (a chimney, a foundation)."""
    c = Canvas(color=(150, 146, 136), seed=seed)
    for y in range(0, TEX, 11):
        x = -c.rng.randint(0, 10)
        while x < TEX:
            w = c.rng.randint(9, 17)
            c.rect(x + 1, y + 1, x + w - 1, y + 10, shade((128, 122, 112), c.rng.randint(-24, 24)), 6)
            x += w
    return c


def shingles(color=(86, 70, 60), seed=113):
    c = Canvas(color=shade(color, -30), seed=seed)
    for y in range(0, TEX, 8):
        off = 6 if (y // 8) % 2 else 0
        for x in range(-12, TEX, 12):
            c.rect(x + off + 1, y, x + off + 11, y + 7, shade(color, c.rng.randint(-12, 12)), 5)
    return c


def country_room(b, w, d, height, outer, inner, floor_y, front_openings, back_openings=(), side_openings=(), floor="floor"):
    """Four walls with openings (front at -Z), a floor at floor_y, a flat ceiling at height."""
    t = .2
    wall_with_openings(b, 'x', -d, (-w, w), height, t, front_openings, outer, inner, -1)
    wall_with_openings(b, 'x', d, (-w, w), height, t, list(back_openings), outer, inner, +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), height, t, [o[:4] for o in side_openings if o[4] < 0], outer, inner, -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), height, t, [o[:4] for o in side_openings if o[4] > 0], outer, inner, +1)
    b.box((-w + t, 0, -d + t), (w - t, floor_y, d - t), {'+y': floor})
    b.box((-w + t, height - .12, -d + t), (w - t, height, d - t), {'-y': inner})


def glass_in(b, openings, axis, face, outward):
    """Glazing set into window openings (not doors: those reach the floor)."""
    for o in openings:
        a0, a1, y0, y1 = o[:4]
        if y0 < .5:
            continue
        mid = face - outward * .1
        if axis == 'x':
            b.box((a0, y0, mid - .01), (a1, y1, mid + .01), {'-z': "glass", '+z': "glass"})
        else:
            b.box((mid - .01, y0, a0), (mid + .01, y1, a1), {'-x': "glass", '+x': "glass"})


def log_cabin(seed=401):
    """A log cabin (front -Z, 7 x 6 m, enterable): a gable front under a tin roof, a porch across
    the front on posts, a fieldstone chimney up the east end; inside, a plank floor."""
    b = Builder()
    north_glass(b)
    b.material("logs", logs(seed), 1.2, 1.2)
    b.material("inner", logs(seed + 1), 1.2, 1.2)
    b.material("floor", wood(), 2, 2)
    b.material("tin", corrugated(seed=seed), 1.2, 1.2)
    b.material("stone", fieldstone(), 1.2, 1.2)
    b.material("post", flat((92, 66, 42), 6), 1, 1)
    w, d, h, f = 3.5, 3.0, 2.8, .3
    door = (-.6, .6, f, f + 2.1)
    front = [door, (1.3, 2.6, f + .9, f + 1.9), (-2.6, -1.3, f + .9, f + 1.9)]
    sides = [(-1.0, .4, f + .9, f + 1.9, -1)]
    back = [(-.7, .7, f + .9, f + 1.9)]
    country_room(b, w, d, h, "logs", "inner", f, front, back, sides)
    glass_in(b, front, 'x', -d, -1)
    glass_in(b, back, 'x', d, 1)
    b.solid((-w - .1, 0, -d - .1), (w + .1, f, d + .1), "stone")
    gable(b, "logs", "tin", -w - .05, w + .05, h, 1.9, -d - .05, d + .05, overhang=.45)
    # The porch: a deck on the front, posts, a shed roof off the gable end.
    b.solid((-w, 0, -d - 2.0), (w, f, -d), "floor")
    for x in (-w + .15, w - .15):
        b.solid((x - .1, f, -d - 1.95), (x + .1, h + .1, -d - 1.75), "post")
    b.solid((-w - .2, h + .1, -d - 2.3), (w + .2, h + .18, -d), "tin")
    b.solid((-w, f + .9, -d - 2.0), (-w + .1, f + 1.0, -d), "post")
    b.solid((w - .1, f + .9, -d - 2.0), (w, f + 1.0, -d), "post")
    for k in range(2):
        b.solid((-.7, 0, -d - 2.0 - (k + 1) * .3), (.7, f - k * .15, -d - 2.0 - k * .3), "post")
    # The chimney on the east end.
    b.solid((w, 0, -.6), (w + .9, h + 2.6, .6), "stone")
    return b


def farmhouse(paint=(236, 226, 196), seed=411):
    """A weatherboard farmhouse (front -Z, 9 x 8 m, enterable ground floor): a steep shingle roof
    over the attic, a porch the width of the front, a brick chimney."""
    b = Builder()
    north_glass(b)
    b.material("boards", clapboard(paint, shade(paint, -40), seed), 3, 3)
    b.material("inner", flat((196, 186, 164), 4), 3, 3)
    b.material("floor", wood(), 2, 2)
    b.material("roof", shingles(seed=seed), 1.5, 1.5)
    b.material("trim", flat((246, 244, 236), 3), 1, 1)
    b.material("stone", fieldstone(seed + 1), 1.2, 1.2)
    b.material("brick", brick((140, 62, 46), seed=seed), 1.2, 1.2)
    w, d, h, f = 4.5, 4.0, 3.0, .4
    door = (-.6, .6, f, f + 2.1)
    front = [door, (-3.4, -2.0, f + .8, f + 2.1), (2.0, 3.4, f + .8, f + 2.1)]
    back = [(-2.6, -1.4, f + .8, f + 2.0), (1.4, 2.6, f + .8, f + 2.0), (3.0, 3.9, f, f + 2.1)]
    sides = [(-2.0, -.6, f + .8, f + 2.1, -1), (.6, 2.0, f + .8, f + 2.1, -1), (-2.0, -.6, f + .8, f + 2.1, 1), (.6, 2.0, f + .8, f + 2.1, 1)]
    country_room(b, w, d, h, "boards", "inner", f, front, back, sides)
    glass_in(b, front, 'x', -d, -1)
    glass_in(b, back, 'x', d, 1)
    glass_in(b, [o for o in sides if o[4] < 0], 'z', -w, -1)
    glass_in(b, [o for o in sides if o[4] > 0], 'z', w, 1)
    b.solid((-w - .05, 0, -d - .05), (w + .05, f, d + .05), "stone")
    # The roof: the ridge across the front (built along Z, then swapped).
    b2 = Builder()
    b2.materials = b.materials
    gable(b2, "boards", "roof", -d - .02, d + .02, h, 2.8, -w - .02, w + .02, overhang=.5)
    for m, (pos, nor, uvs, idx) in b2.prims.items():
        P, N, U, I = b.prims.setdefault(m, ([], [], [], []))
        base = len(P)
        P += [(z, y, x) for (x, y, z) in pos]
        N += [(nz, ny, nx) for (nx, ny, nz) in nor]
        U += uvs
        I += [base + i for tri in zip(idx[0::3], idx[1::3], idx[2::3]) for i in (tri[0], tri[2], tri[1])]
    # A dormer-less attic: a gable window each end.
    for x, n in ((-w - .03, -1), (w + .01, 1)):
        b.box((x, h + .7, -.5), (x + .02, h + 1.6, .5), {'-x' if n < 0 else '+x': "glass"})
    # The porch.
    b.solid((-w, 0, -d - 2.4), (w, f, -d), "floor")
    for x in (-w + .15, -1.4, 1.4, w - .15):
        b.solid((x - .09, f, -d - 2.35), (x + .09, h, -d - 2.17), "trim")
    b.solid((-w - .2, h, -d - 2.6), (w + .2, h + .12, -d), "roof")
    b.solid((-w, f + .85, -d - 2.4), (-1.0, f + .95, -d - 2.3), "trim")
    b.solid((1.0, f + .85, -d - 2.4), (w, f + .95, -d - 2.3), "trim")
    for k in range(2):
        b.solid((-.9, 0, -d - 2.4 - (k + 1) * .3), (.9, f - k * .2, -d - 2.4 - k * .3), "floor")
    b.solid((2.2, h, 1.0), (3.0, h + 3.6, 1.8), "brick")
    return b


def general_store(seed=421):
    """Fajrejo's general store (front -Z, 10 x 13 m, enterable): a false front over the porch
    with a board for its name, display windows either side of the door, a gable roof behind;
    inside, a counter and shelves along the walls."""
    b = Builder()
    north_glass(b)
    paint = (176, 70, 52)
    b.material("boards", clapboard(paint, shade(paint, -40), seed), 3, 3)
    b.material("inner", flat((200, 188, 160), 4), 3, 3)
    b.material("floor", wood(), 2, 2)
    b.material("tin", corrugated(seed=seed), 1.2, 1.2)
    b.material("trim", flat((236, 228, 206), 3), 1, 1)
    b.material("shelf", wood(), 1, 1)
    b.material("goods", stripes((60, 110, 160), (214, 170, 60), width=6, seed=seed), .8, .8)
    w, d, h, f = 5.0, 6.5, 3.6, .3
    front = [(-.7, .7, f, f + 2.3), (-4.2, -1.4, f + .7, f + 2.6), (1.4, 4.2, f + .7, f + 2.6)]
    back = [(2.6, 3.6, f, f + 2.1)]
    sides = [(-2.0, 0.0, f + 1.0, f + 2.2, -1), (1.0, 3.0, f + 1.0, f + 2.2, 1)]
    country_room(b, w, d, h, "boards", "inner", f, front, back, sides)
    glass_in(b, front, 'x', -d, -1)
    glass_in(b, [o for o in sides if o[4] < 0], 'z', -w, -1)
    glass_in(b, [o for o in sides if o[4] > 0], 'z', w, 1)
    gable(b, "boards", "tin", -w - .02, w + .02, h, 1.8, -d + .1, d + .02, overhang=.35)
    # The false front: up past the roof, a trim band, the board where its name goes.
    b.box((-w - .1, h, -d - .22), (w + .1, 6.4, -d), {'-z': "boards", '+z': "boards", '+x': "boards", '-x': "boards"})
    b.solid((-w - .25, 6.4, -d - .4), (w + .25, 6.6, -d + .05), "trim")
    b.solid((-3.6, 4.1, -d - .3), (3.6, 5.5, -d - .22), "trim")
    # The porch: boardwalk, posts, a tin shed roof.
    b.solid((-w, 0, -d - 2.4), (w, f, -d), "floor")
    for x in (-w + .15, -2.4, 2.4, w - .15):
        b.solid((x - .09, f, -d - 2.35), (x + .09, 3.3, -d - 2.17), "trim")
    b.solid((-w - .2, 3.3, -d - 2.6), (w + .2, 3.4, -d), "tin")
    for k in range(2):
        b.solid((-1.0, 0, -d - 2.4 - (k + 1) * .3), (1.0, f - k * .15, -d - 2.4 - k * .3), "floor")
    # Inside: the counter, shelves of goods along both side walls and the back.
    b.solid((-3.8, f, -1.0), (-.8, f + 1.0, -.4), "shelf")
    for x0, x1 in ((-w + .2, -w + .7), (w - .7, w - .2)):
        b.solid((x0, f, -4.6), (x1, f + 2.0, 4.6), "shelf")
        b.box((x0 + (0 if x0 > 0 else .5), f + .3, -4.4), (x1 - (.5 if x0 > 0 else 0), f + 1.8, 4.4), {'+x': "goods", '-x': "goods"})
    b.solid((-3.0, f, d - .7), (1.8, f + 2.0, d - .2), "shelf")
    return b


def mechanic_shed(base=(132, 138, 140), rust=(150, 80, 40), seed=431):
    """A steel shed for a mechanic or a workshop (front -Z, 12 x 10 m): a drive-in door on the
    front, a side door, a low tin roof, a bench and a stack of tyres inside, a concrete floor."""
    b = Builder()
    b.material("tin", corrugated(base, rust, seed), 1.2, 1.2)
    b.material("inner", corrugated(shade(base, -30), rust, seed + 1), 1.2, 1.2)
    b.material("floor", flat((150, 148, 142), 6), 3, 3)
    b.material("frame", flat((52, 54, 56), 4), 1, 1)
    b.material("bench", wood(), 1, 1)
    b.material("tyre", flat((26, 26, 28), 3), 1, 1)
    w, d, h, f = 6.0, 5.0, 4.2, .1
    front = [(-3.4, 1.8, f, 3.9), (3.4, 4.5, f, 2.2)]
    sides = [(-1.0, 1.0, 1.4, 2.2, 1)]
    country_room(b, w, d, h, "tin", "inner", f, front, (), sides)
    gable(b, "tin", "tin", -w - .02, w + .02, h, 1.1, -d - .02, d + .02, overhang=.3)
    b.solid((-3.5, 3.9, -d - .1), (1.9, 4.05, -d + .1), "frame")
    b.solid((-w + .3, f, d - 1.0), (-w + 3.6, f + .95, d - .3), "bench")
    for k in range(5):
        b.ring("tyre", w - 1.0, d - 1.0, .36, .36, f + k * .24, f + k * .24 + .22, 12, top_cap=True)
    return b


def generator(seed=441):
    """A portable generator on its skid: a frame, the engine and alternator, a tank on top, the pipe."""
    b = Builder()
    b.material("frame", flat((40, 40, 42), 3), 1, 1)
    b.material("body", flat((230, 176, 30), 4), 1, 1)
    b.material("engine", flat((90, 92, 94), 4), 1, 1)
    b.material("tank", flat((196, 40, 32), 4), 1, 1)
    b.solid((-.5, 0, -.35), (.5, .08, .35), "frame")
    for x in (-.5, .45):
        for z in (-.35, .3):
            b.solid((x, .08, z), (x + .05, .7, z + .05), "frame")
    b.solid((-.4, .08, -.28), (.05, .5, .28), "engine")
    b.solid((.05, .1, -.25), (.42, .48, .25), "body")
    b.solid((-.35, .5, -.22), (.35, .68, .22), "tank")
    b.solid((-.48, .3, .1), (-.4, .62, .16), "frame")
    return b


def deer_stand(seed=451):
    """A deer stand: a box blind with a shooting slot on four legs, a ladder up to it."""
    b = Builder()
    b.material("wood", wood(), 1.5, 1.5)
    b.material("dark", flat((40, 32, 26), 4), 1, 1)
    b.material("tin", corrugated(seed=seed), 1.2, 1.2)
    for x in (-.8, .7):
        for z in (-.8, .7):
            b.solid((x, 0, z), (x + .12, 3.6, z + .12), "wood")
    b.solid((-.95, 3.4, -.95), (.95, 3.5, .95), "wood")
    b.box((-.9, 3.5, -.9), (.9, 4.4, .9), {s: "wood" for s in ('+x', '-x', '+z', '-z')})
    b.box((-.9, 4.4, -.9), (.9, 4.7, .9), {'+x': "wood", '-x': "wood", '+z': "wood"})
    b.box((-.9, 4.4, -.92), (.9, 4.7, -.9), {'-z': "dark"})
    b.solid((-.95, 4.9, -.95), (1.05, 5.0, 1.05), "tin")
    for x in (-.9, .9):
        b.solid((x - .02, 4.7, -.9), (x + .02, 4.9, -.88), "wood")
    for x in (-.3, .3):
        b.solid((x - .04, 0, -1.9), (x + .04, 3.5, -1.82), "wood")
    for k in range(11):
        b.solid((-.3, .3 + k * .3, -1.9 + k * .09), (.3, .34 + k * .3, -1.82 + k * .09), "wood")
    return b


def boat_trailer(seed=461):
    """A small aluminium fishing boat on its road trailer (along Z, the bow at -Z), an outboard."""
    b = Builder()
    b.material("frame", flat((40, 70, 120), 4), 1, 1)
    b.material("hull", flat((190, 194, 198), 4), 1, 1)
    b.material("inside", flat((150, 154, 158), 4), 1, 1)
    b.material("tyre", flat((26, 26, 28), 3), 1, 1)
    b.material("motor", flat((30, 30, 32), 3), 1, 1)
    b.solid((-.06, .45, -3.2), (.06, .55, 2.2), "frame")
    b.solid((-.8, .45, .6), (.8, .55, .7), "frame")
    b.solid((-.8, .45, -1.4), (.8, .55, -1.3), "frame")
    for x in (-.85, .7):
        b.solid((x, 0, .1), (x + .15, .6, .7), "tyre")
    for k in range(8):
        z0 = -2.4 + k * .55
        half = .45 + .4 * min(1, (k + 1) / 3)
        b.box((-half, .6, z0), (half, 1.25, z0 + .55), {'+x': "hull", '-x': "hull", '-y': "hull", '+z': "inside" if k < 7 else "hull", '-z': "hull" if k == 0 else "inside"})
        b.box((-half + .05, .65, z0), (half - .05, .68, z0 + .55), {'+y': "inside"})
    b.solid((-.2, .9, 2.0), (.2, 1.6, 2.4), "motor")
    b.solid((-.06, .5, 2.2), (.06, .95, 2.32), "motor")
    b.solid((-.8, .9, .4), (.8, 1.0, .7), "inside")
    return b


def woodpile(seed=471):
    """Split firewood stacked two rows deep under a tin lean-to roof."""
    b = Builder()
    b.material("ends", flat((176, 140, 96), 12, seed), .3, .3)
    b.material("bark", flat((82, 60, 42), 10, seed + 1), .5, .5)
    b.material("tin", corrugated(seed=seed), 1.2, 1.2)
    b.material("post", flat((92, 66, 42), 6), 1, 1)
    b.box((-1.6, 0, -.5), (1.6, 1.3, .5), {'-z': "ends", '+z': "ends", '-x': "bark", '+x': "bark", '+y': "bark"})
    for x in (-1.7, 1.6):
        for z in (-.6, .5):
            b.solid((x, 0, z), (x + .1, 1.9 if z > 0 else 1.6, z + .1), "post")
    b.raw("tin", [(-1.9, 1.55, -.85), (1.9, 1.55, -.85), (1.9, 1.95, .75), (-1.9, 1.95, .75)], (0, .97, -.24), [(0, 0), (3.2, 0), (3.2, 1.4), (0, 1.4)])
    b.raw("tin", [(1.9, 1.55, -.85), (-1.9, 1.55, -.85), (-1.9, 1.95, .75), (1.9, 1.95, .75)], (0, -.97, .24), [(0, 0), (3.2, 0), (3.2, 1.4), (0, 1.4)])
    return b


def outhouse(seed=481):
    """An outhouse: plank walls, a door with a crescent cut, a slant tin roof."""
    b = Builder()
    b.material("wood", wood(), 1.5, 1.5)
    b.material("dark", flat((30, 24, 20), 3), 1, 1)
    b.material("tin", corrugated(seed=seed), 1.2, 1.2)
    b.solid((-.6, 0, -.6), (.6, 2.2, .6), "wood")
    b.box((-.1, 1.75, -.62), (.1, 1.9, -.6), {'-z': "dark"})
    b.raw("tin", [(-.75, 2.1, -.8), (.75, 2.1, -.8), (.75, 2.4, .75), (-.75, 2.4, .75)], (0, .98, -.19), [(0, 0), (1.2, 0), (1.2, 1.3), (0, 1.3)])
    b.raw("tin", [(.75, 2.1, -.8), (-.75, 2.1, -.8), (-.75, 2.4, .75), (.75, 2.4, .75)], (0, -.98, .19), [(0, 0), (1.2, 0), (1.2, 1.3), (0, 1.3)])
    return b


def mailbox(seed=491):
    """A rural mailbox on a post (its door toward -Z, the road), the red flag up."""
    b = Builder()
    b.material("post", flat((92, 66, 42), 6), 1, 1)
    b.material("box", flat((60, 64, 66), 3), 1, 1)
    b.material("flag", flat((200, 30, 30), 3), 1, 1)
    b.solid((-.06, 0, -.06), (.06, 1.0, .06), "post")
    b.solid((-.14, 1.0, -.25), (.14, 1.2, .25), "box")
    b.ring("box", 0, 0, .14, .14, 1.2, 1.21, 10)
    b.solid((.14, 1.1, .05), (.16, 1.4, .1), "flag")
    b.solid((.14, 1.3, .1), (.16, 1.4, .24), "flag")
    return b


class ImageFile:
    """A texture painted outside this script (assets/source/...), embedded as it is."""
    def __init__(self, path):
        self.path = path

    def encode(self):
        return self.path.read_bytes()


# The Borda vojo sign's outline in its face texture's 1200 x 640 measuring frame
# (tools/prepare_borda_vojo_sign.py): the cream border's top (level shoulders, the arch over the
# leaf) and bottom, x -> y, y down.
BORDA_VOJO_TOP = ((0, 110), (60, 58), (500, 62), (530, 48), (565, 26), (610, 12), (700, 8), (745, 18),
                  (780, 40), (805, 70), (1130, 80), (1198, 120))
BORDA_VOJO_BOTTOM = ((0, 600), (40, 636), (1160, 632), (1198, 600))


def borda_vojo_sign():
    """"Borda Vojo", the west coast road's painted welcome board (its face toward +Z), on two
    weathered posts: a green board with the road winding along the cliffs to the sea under the name,
    a cream border, rusty bolts. Painted from assets/source/borda_vojo/concept.png."""
    b = Builder()
    source = ROOT / "assets" / "source" / "borda_vojo"
    b.material("face", ImageFile(source / "face.png"), 1, 1)
    b.material("post", ImageFile(source / "post.png"), .3, .6)
    b.material("back", flat((46, 70, 56), 8, 811), .5, .5)
    b.material("rim", flat((214, 200, 168), 10, 812), .2, .2)

    def along(points, x):
        for (x0, y0), (x1, y1) in zip(points, points[1:]):
            if x <= x1:
                return y0 + (y1 - y0) * (x - x0) / (x1 - x0)
        return points[-1][1]

    fw, fh, width, base = 1198.0, 640.0, 3.0, 1.1
    k = width / fw                       # metres per measuring pixel
    front, back = .06, -.02              # the board 8 cm thick, its back just clear of the posts
    def point(x, y, z):
        return (-width / 2 + x * k, base + (fh - y) * k, z)
    columns = 60
    for c in range(columns):
        x0, x1 = fw * c / columns, fw * (c + 1) / columns
        t0, t1, b0, b1 = along(BORDA_VOJO_TOP, x0), along(BORDA_VOJO_TOP, x1), along(BORDA_VOJO_BOTTOM, x0), along(BORDA_VOJO_BOTTOM, x1)
        u0, u1 = x0 / 1200, x1 / 1200
        b.raw("face", [point(x0, b0, front), point(x1, b1, front), point(x1, t1, front), point(x0, t0, front)], (0, 0, 1),
              [(u0, b0 / fh), (u1, b1 / fh), (u1, t1 / fh), (u0, t0 / fh)])
        b.raw("back", [point(x1, b1, back), point(x0, b0, back), point(x0, t0, back), point(x1, t1, back)], (0, 0, -1),
              [(1 - u1, b1 / fh), (1 - u0, b0 / fh), (1 - u0, t0 / fh), (1 - u1, t1 / fh)])
        # The edge: along the top and along the bottom.
        b.raw("rim", [point(x0, t0, front), point(x1, t1, front), point(x1, t1, back), point(x0, t0, back)], (0, 1, 0),
              [(0, 0), (1, 0), (1, .4), (0, .4)])
        b.raw("rim", [point(x1, b1, front), point(x0, b0, front), point(x0, b0, back), point(x1, b1, back)], (0, -1, 0),
              [(0, 0), (1, 0), (1, .4), (0, .4)])
    for x, side in ((0, -1), (fw, 1)):
        top, bottom = along(BORDA_VOJO_TOP, x), along(BORDA_VOJO_BOTTOM, x)
        quad = [point(x, bottom, back), point(x, bottom, front), point(x, top, front), point(x, top, back)]
        if side > 0:
            quad = [quad[1], quad[0], quad[3], quad[2]]
        b.raw("rim", quad, (side, 0, 0), [(0, 0), (.4, 0), (.4, 1), (0, 1)])
    # Two posts behind the board, standing above it as in the painting.
    for px in (-.95, .95):
        b.solid((px - .11, 0, -.24), (px + .11, 3.05, -.02), "post")
    return b


# ---------------------------------------------------------------- Porto Luma's arrivals
# Where the island's ship lands its passengers (world::harbour): the brow down from her side, the
# arrival hall on the quay, a zebra over the quay lane to the waiting area, and the port's gate.
def arrival_hall(seed=501):
    """Alvenejo, the arrival hall on the quay (10 x 14 m, the long way along Z, enterable): glazed
    sides over a white base, a door at each end under a canopy (from the ship at -Z, out to the
    waiting area at +Z), benches and the customs desk inside, a tiled floor."""
    b = Builder()
    b.material("render", flat((236, 234, 226), 3), 3, 3)
    b.material("inner", flat((214, 212, 204), 3), 3, 3)
    b.material("glass", curtain_wall((96, 132, 150), (60, 66, 72), (70, 76, 82), seed), 3, 3)
    b.material("tiles", checker((200, 196, 186), (176, 172, 162), 4, seed), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("trim", flat((16, 110, 64), 3), 1, 1)
    b.material("steel", flat((150, 154, 160), 3), 1, 1)
    b.material("bench", wood(), 1, 1)
    b.material("desk", flat((120, 90, 60), 5), 1, 1)
    w, d, h, f, t = 5.0, 7.0, 4.2, .1, .25
    door = (-1.3, 1.3, f, 2.6)
    wall_with_openings(b, 'x', -d, (-w, w), h, t, [door], "render", "inner", -1)
    wall_with_openings(b, 'x', d, (-w, w), h, t, [door], "render", "inner", +1)
    for x, o in ((-w, -1), (w, 1)):
        wall_with_openings(b, 'z', x, (-d + t, d - t), h, t, [(-5.6, 5.6, 1.0, 3.6)], "render", "inner", o)
        xx = x - o * .12
        b.box((min(xx, xx + .02), 1.0, -5.6), (max(xx, xx + .02), 3.6, 5.6), {'-x': "glass", '+x': "glass"})
    b.box((-w + t, 0, -d + t), (w - t, f, d - t), {'+y': "tiles"})
    b.box((-w - .3, h, -d - .3), (w + .3, h + .35, d + .3), {s: "render" for s in ('+x', '-x', '+z', '-z')} | {'+y': "roof", '-y': "inner"})
    b.solid((-w - .32, h - .1, -d - .32), (w + .32, h + .05, d + .32), "trim")
    for zz in (-d, d):
        sign = -1 if zz < 0 else 1
        b.solid((-2.6, 2.9, min(zz, zz + sign * 2.4)), (2.6, 3.05, max(zz, zz + sign * 2.4)), "steel")   # canopies
        for x in (-2.4, 2.4):
            b.solid((x - .06, 0, zz + sign * 2.3 - .06), (x + .06, 2.9, zz + sign * 2.3 + .06), "steel")
    for x in (-3.6, 3.6):                                      # benches along the glazing
        b.solid((x - .3, f, -4.5), (x + .3, f + .45, -.5), "bench")
        b.solid((x - .3, f, .8), (x + .3, f + .45, 3.8), "bench")
    b.solid((-2.8, f, 4.2), (-.9, f + 1.1, 5.0), "desk")        # the customs desk by the way out
    b.solid((-2.8, f + 1.1, 4.2), (-.9, f + 1.2, 5.0), "trim")
    return b


def ship_brow():
    """The brow from the ship's side down to the quay: a stepped gangway 6.8 m long (X), rising
    2 m to the +X end, with handrails and a landing at its foot."""
    b = Builder()
    b.material("steel", flat((150, 154, 160), 3), 1, 1)
    b.material("tread", flat((96, 98, 100), 5), 1, 1)
    b.material("rope", flat((236, 236, 230), 2), 1, 1)
    run, rise, half = 6.8, 2.0, .65
    b.solid((-run / 2 - 1.2, 0, -half - .1), (-run / 2, .12, half + .1), "tread")   # the landing
    steps = 10
    for k in range(steps):
        x0 = -run / 2 + k * run / steps
        y = (k + 1) * rise / steps
        b.solid((x0, y - .1, -half), (x0 + run / steps, y, half), "tread")
    for z in (-half - .05, half + .05):
        for k in range(steps + 1):
            x = -run / 2 + k * run / steps
            y = k * rise / steps
            b.solid((x - .03, y, z - .03), (x + .03, y + 1.0, z + .03), "steel")
            if k < steps:
                b.raw("rope", [(x, y + .95, z - .02), (x + run / steps, y + rise / steps + .95, z - .02),
                               (x + run / steps, y + rise / steps + 1.0, z - .02), (x, y + 1.0, z - .02)], (0, 0, -1), [(0, 0), (1, 0), (1, 1), (0, 1)])
                b.raw("rope", [(x + run / steps, y + rise / steps + .95, z + .02), (x, y + .95, z + .02),
                               (x, y + 1.0, z + .02), (x + run / steps, y + rise / steps + 1.0, z + .02)], (0, 0, 1), [(0, 0), (1, 0), (1, 1), (0, 1)])
    return b


def port_gate(seed=511):
    """The port's gate over the terminal road (the road along Z, 14 m between the kerbs): a sign
    gantry on two posts 6.6 m up (the name board is a runtime sign), the gatehouse at the -X side
    with its windows to the road, the barrier's boom raised on its post."""
    b = Builder()
    b.material("steel", flat((40, 92, 66), 3), 1, 1)
    b.material("render", flat((236, 234, 226), 3), 3, 3)
    b.material("glass", flat((60, 84, 100), 3), 1, 1)
    b.material("roof", flat((60, 64, 66), 3), 1, 1)
    b.material("boom", stripes((206, 36, 36), (240, 240, 236), width=8, seed=seed), .8, .8)
    b.material("dark", flat((36, 38, 40), 3), 1, 1)
    for x in (-9.0, 9.0):
        b.solid((x - .3, 0, -.3), (x + .3, 7.6, .3), "steel")
    b.solid((-9.3, 6.6, -.35), (9.3, 7.6, .35), "steel")
    # The gatehouse: 3 x 3.4 m, windows on three sides, a flat roof overhanging.
    gx = -12.2
    b.box((gx - 1.5, 0, -1.7), (gx + 1.5, 1.0, 1.7), {s: "render" for s in ('+x', '-x', '+z', '-z')})
    b.box((gx - 1.5, 1.0, -1.7), (gx + 1.5, 2.2, 1.7), {s: "glass" for s in ('+x', '-x', '+z', '-z')})
    b.box((gx - 1.5, 2.2, -1.7), (gx + 1.5, 2.8, 1.7), {s: "render" for s in ('+x', '-x', '+z', '-z')})
    b.solid((gx - 2.0, 2.8, -2.2), (gx + 2.0, 3.0, 2.2), "roof")
    # The barrier, raised.
    b.solid((-8.1, 0, 1.2), (-7.5, 1.1, 1.8), "dark")
    b.solid((-7.95, 1.1, 1.35), (-7.65, 7.0, 1.65), "boom")
    return b


def waiting_shelter(seed=531):
    """A shelter for people meeting the ship (front -Z): a bench under a canopy, a glazed back and
    ends, in the port's green."""
    b = Builder()
    b.material("steel", flat((16, 110, 64), 3), 1, 1)
    b.material("glass", flat((150, 180, 196), 3), 1, 1)
    b.material("bench", wood(), 1, 1)
    b.material("roof", flat((236, 236, 230), 2), 1, 1)
    w, d, h = 2.4, .8, 2.5
    for x in (-w, w):
        for z in (-d, d):
            b.solid((x - .05, 0, z - .05), (x + .05, h, z + .05), "steel")
    b.solid((-w - .2, h, -d - .4), (w + .2, h + .12, d + .2), "roof")
    b.box((-w, .4, d - .02), (w, h - .1, d), {'-z': "glass", '+z': "glass"})
    for x in (-w, w):
        b.box((x - .01, .4, -d + .3), (x + .01, h - .1, d), {'-x': "glass", '+x': "glass"})
    b.solid((-w + .2, .42, 0), (w - .2, .48, d - .1), "bench")
    for x in (-w + .4, w - .4):
        b.solid((x - .05, 0, .3), (x + .05, .42, .4), "steel")
    return b


def crosswalk_strip(length=14.0, width=3.5):
    """A zebra crossing painted across a road (the road along Z; the stripes along it, across X)."""
    b = Builder()
    b.material("zebra", stripes((70, 72, 71), (232, 230, 220), width=16, seed=521), 1.0, 1.0)
    b.box((-length / 2, 0, -width / 2), (length / 2, .03, width / 2), {'+y': "zebra"})
    return b


def pickup_bay(length=16.0, width=6.0):
    """A pick-up bay painted on the paving: a yellow box with hatching at its ends."""
    b = Builder()
    b.material("yellow", flat((236, 196, 40), 2), 1, 1)
    l, w, t = length / 2, width / 2, .15
    for lo, hi in (((-l, 0, -w), (l, .02, -w + t)), ((-l, 0, w - t), (l, .02, w)), ((-l, 0, -w), (-l + t, .02, w)), ((l - t, 0, -w), (l, .02, w))):
        b.box(lo, hi, {'+y': "yellow"})
    for k in range(5):
        x = -l + .6 + k * .5
        b.box((x, 0, -w + t), (x + .15, .02, w - t), {'+y': "yellow"})
        b.box((l - .6 - k * .5 - .15, 0, -w + t), (l - .6 - k * .5, .02, w - t), {'+y': "yellow"})
    return b


# ---------------------------------------------------------------- Kristala Turo
# Verda's tallest building (world::tower): a glass skyscraper with a lobby open to the street, an
# elevator in its core, and the penthouse on the 25th floor - for sale.
TOWER_HALF = 13.0
TOWER_LOBBY = 6.0
TOWER_FLOORS = 23
TOWER_PENTHOUSE = TOWER_LOBBY + TOWER_FLOORS * FLOOR + .2    # its floor top
TOWER_SUITE_X, TOWER_SUITE_Z0, TOWER_SUITE_Z1, TOWER_TERRACE = 9.5, -7.0, 11.5, 11.5


def kristala_turo(seed=601):
    """Kristala Turo (front -Z, 26 x 26 m on a plaza, about 118 m to the spire's tip). A blue glass
    curtain wall with steel fins, set back for its top three office floors; a lobby 6 m high behind
    a glass front, with the concierge's desk and the elevator core; the penthouse on top: a glass
    suite (living room, kitchen, bedroom behind a partition, the elevator), its terrace all round
    behind a glass balustrade, a pool on the front terrace; a lantern and a spire over it."""
    b = Builder()
    b.material("glass", curtain_wall((70, 122, 152), (40, 46, 52), (36, 42, 50), seed), BAY, FLOOR)
    b.material("lobbyglass", curtain_wall((96, 140, 164), (40, 46, 52), (40, 46, 52), seed + 1), BAY, TOWER_LOBBY)
    b.material("fin", flat((44, 50, 58), 3), 1, 1)
    b.material("plaza", pavers(), 3, 3)
    b.material("granite", flat((96, 98, 104), 4), 2, 2)
    b.material("marble", checker((226, 224, 218), (190, 188, 184), 4, seed), 2, 2)
    b.material("core", flat((70, 74, 80), 4), 2, 2)
    b.material("gold", flat((206, 168, 76), 3), 1, 1)
    b.material("white", flat((236, 236, 232), 2), 2, 2)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("deck", wood(), 2, 2)
    b.material("rail", flat((150, 184, 196), 3), 1, 1)
    b.material("water", flat((60, 170, 210), 3), 2, 2)
    b.material("fabric", flat((210, 204, 190), 4), 1, 1)
    b.material("sofa", flat((58, 74, 96), 4), 1, 1)
    b.material("plant", flat((40, 120, 60), 8), 1, 1)
    b.material("desk", flat((30, 32, 36), 3), 1, 1)
    h, t = TOWER_HALF, .25
    # The plaza, the step up into the lobby, planters and benches either side of the way in.
    b.box((-18, 0, -25), (18, .12, 15), {'+y': "plaza", '+x': "granite", '-x': "granite", '+z': "granite", '-z': "granite"})
    for x in (-12.0, 12.0):
        b.solid((x - 3, .12, -22), (x + 3, .7, -17), "granite")
        b.solid((x - 2.6, .7, -21.6), (x + 2.6, .9, -17.4), "plant")
        b.solid((x - 2.5, .12, -15.6), (x + 2.5, .55, -15.0), "deck")
    # The lobby: glass on three sides, the way in at the front, a service door at the back.
    entrance = (-2.5, 2.5, .15, 3.2)
    wall_with_openings(b, 'x', -h, (-h, h), TOWER_LOBBY, t, [entrance], "lobbyglass", "lobbyglass", -1)
    wall_with_openings(b, 'x', h, (-h, h), TOWER_LOBBY, t, [(8.0, 9.4, .15, 2.4)], "core", "core", +1)
    wall_with_openings(b, 'z', -h, (-h + t, h - t), TOWER_LOBBY, t, [], "lobbyglass", "lobbyglass", -1)
    wall_with_openings(b, 'z', h, (-h + t, h - t), TOWER_LOBBY, t, [], "lobbyglass", "lobbyglass", +1)
    b.box((-h + t, 0, -h + t), (h - t, .15, h - t), {'+y': "marble"})
    b.box((-h, TOWER_LOBBY, -h), (h, TOWER_LOBBY + .3, h), {'-y': "white"})
    b.solid((-3.0, 3.2, -h - .25), (3.0, 3.6, -h), "gold")                       # over the way in
    b.solid((-6.0, 3.6, -h - 2.4), (6.0, 3.8, -h), "fin")                         # the canopy
    # The core with its three elevator doors (brass, in gold frames) facing the way in.
    b.box((-4.0, .15, 4.0), (4.0, TOWER_LOBBY, h - t), {'-z': "core", '+x': "core", '-x': "core"})
    for x in (-2.6, 0.0, 2.6):
        b.solid((x - .8, .15, 3.94), (x + .8, 2.75, 4.0), "gold")
        b.solid((x - .65, .15, 3.9), (x + .65, 2.6, 3.94), "desk")
        b.solid((x + .9, 1.2, 3.92), (x + 1.0, 1.35, 4.0), "gold")             # the call button
    # The concierge's desk, benches, plants.
    b.solid((-8.5, .15, -6.4), (-4.5, 1.15, -5.4), "desk")
    b.solid((-8.6, 1.15, -6.5), (-4.4, 1.25, -5.3), "gold")
    for z in (-9.0, 8.0):
        b.solid((6.0, .15, z - .4), (10.0, .6, z + .4), "deck")
    for x, z in ((-11.0, -11.0), (11.0, -11.0), (-11.0, 11.0)):
        b.solid((x - .5, .15, z - .5), (x + .5, 1.0, z + .5), "granite")
        b.solid((x - .4, 1.0, z - .4), (x + .4, 2.0, z + .4), "plant")
    # The shaft of the tower: glass from the lobby up, set back for its top three office floors.
    set_at = TOWER_LOBBY + 20 * FLOOR
    top = TOWER_PENTHOUSE - .2
    b.box((-h, TOWER_LOBBY + .3, -h), (h, set_at, h), {s: "glass" for s in ('+x', '-x', '+z', '-z')} | {'+y': "roof"}, v_origin=set_at)
    hs = TOWER_TERRACE
    b.box((-hs, set_at, -hs), (hs, top, hs), {s: "glass" for s in ('+x', '-x', '+z', '-z')}, v_origin=top)
    for k in range(-4, 5):                                                       # the steel fins
        x = k * 3.0
        for z, d in ((-h, -.3), (h, .3)):
            b.solid((x - .08, TOWER_LOBBY, min(z, z + d)), (x + .08, set_at, max(z, z + d)), "fin")
        for xx, d in ((-h, -.3), (h, .3)):
            b.solid((min(xx, xx + d), TOWER_LOBBY, x - .08), (max(xx, xx + d), set_at, x + .08), "fin")
    # The penthouse floor: a deck all round, the glass suite on it.
    fl = TOWER_PENTHOUSE
    b.box((-hs, top, -hs), (hs, fl, hs), {'+y': "deck", '+x': "fin", '-x': "fin", '+z': "fin", '-z': "fin"})
    sx, z0, z1, sh = TOWER_SUITE_X, TOWER_SUITE_Z0, TOWER_SUITE_Z1, 4.4
    wall_with_openings(b, 'x', z0, (-sx, sx), fl + sh, .2, [(-6.0, 6.0, fl, fl + 2.6)], "lobbyglass", "lobbyglass", -1, base=fl)
    wall_with_openings(b, 'x', z1, (-sx, sx), fl + sh, .2, [], "lobbyglass", "lobbyglass", +1, base=fl)
    wall_with_openings(b, 'z', -sx, (z0 + .2, z1 - .2), fl + sh, .2, [], "lobbyglass", "lobbyglass", -1, base=fl)
    wall_with_openings(b, 'z', sx, (z0 + .2, z1 - .2), fl + sh, .2, [], "lobbyglass", "lobbyglass", +1, base=fl)
    b.box((-sx - .3, fl + sh, z0 - .3), (sx + .3, fl + sh + .3, z1 + .3), {'+y': "roof", '-y': "white", '+x': "fin", '-x': "fin", '+z': "fin", '-z': "fin"})
    # The terrace's glass balustrade and its rail; the pool on the front terrace.
    for lo, hi in (((-hs, fl, -hs), (hs, fl + 1.1, -hs + .06)), ((-hs, fl, hs - .06), (hs, fl + 1.1, hs)),
                   ((-hs, fl, -hs), (-hs + .06, fl + 1.1, hs)), ((hs - .06, fl, -hs), (hs, fl + 1.1, hs))):
        b.solid(lo, hi, "rail")
    for lo, hi in (((-hs, fl + 1.1, -hs), (hs, fl + 1.18, -hs + .1)), ((-hs, fl + 1.1, hs - .1), (hs, fl + 1.18, hs)),
                   ((-hs, fl + 1.1, -hs), (-hs + .1, fl + 1.18, hs)), ((hs - .1, fl + 1.1, -hs), (hs, fl + 1.18, hs))):
        b.solid(lo, hi, "fin")
    b.solid((-7.0, fl, -11.0), (3.0, fl + .3, -8.0), "white")
    b.box((-6.8, fl + .3, -10.8), (2.8, fl + .31, -8.2), {'+y': "water"})
    for x in (5.0, 7.0):
        b.solid((x - .4, fl, -10.6), (x + .4, fl + .35, -8.6), "fabric")         # loungers
    # Inside: the elevator core and its door, the bedroom behind a partition, the living room.
    b.box((-3.0, fl, 5.0), (3.0, fl + sh, z1 - .2), {'-z': "core", '+x': "core", '-x': "core"})
    b.solid((-1.0, fl, 4.94), (1.0, fl + 2.6, 5.0), "gold")
    b.solid((-.85, fl, 4.9), (.85, fl + 2.45, 4.94), "desk")
    b.solid((-sx + .2, fl, 2.0), (-4.6, fl + 3.0, 2.2), "white")                 # the bedroom's wall (its door by the core)
    b.solid((-7.4, fl, 7.0), (-5.4, fl + .55, 9.6), "fabric")                    # the bed
    b.solid((-7.4, fl + .55, 9.0), (-5.4, fl + .75, 9.6), "white")
    b.solid((-9.2, fl, 3.0), (-8.6, fl + 2.2, 6.0), "deck")                      # a wardrobe
    b.solid((2.0, fl, -5.6), (7.0, fl + .5, -4.6), "sofa")                       # the living room
    b.solid((7.0, fl, -5.6), (8.0, fl + .5, -1.0), "sofa")
    b.solid((3.4, fl, -3.4), (5.6, fl + .4, -2.0), "desk")
    b.solid((4.6, fl, 2.4), (8.6, fl + .95, 3.4), "white")                       # the kitchen island
    b.solid((-6.0, fl, -3.2), (-2.0, fl + .75, -1.6), "deck")                    # the dining table
    for x, z in ((-8.6, -6.2), (8.6, 10.6)):
        b.solid((x - .4, fl, z - .4), (x + .4, fl + 1.4, z + .4), "plant")
    # The lantern and the spire over the roof.
    rt = fl + sh + .3
    for x in (-4.0, 4.0):
        for z in (-4.0, 4.0):
            b.solid((x - .2, rt, z - .2), (x + .2, rt + 7, z + .2), "fin")
    b.solid((-4.4, rt + 7, -4.4), (4.4, rt + 7.4, 4.4), "gold")
    b.ring("fin", 0, 0, .8, .1, rt + 7.4, rt + 25, 8)
    return b


def sidewalk_strip(length, width=2.5):
    """A town pavement piece (length along X, width along Z): pavers 0.15 m up with a kerb all round,
    a skirt of kerb stone 0.5 m down so it sits on sloping ground without a gap under it."""
    b = Builder()
    b.material("pavers", pavers(), 3, 3)
    b.material("curb", flat((150, 148, 142), 4), 3, 1)
    h, w, top = length / 2, width / 2, .15
    b.box((-h, -.5, -w), (h, top, w), {'+y': "pavers", '+x': "curb", '-x': "curb", '+z': "curb", '-z': "curb"})
    return b


def pad(size, kind):
    """Block surface 0.15 m above the street: sidewalk (pavers), park (grass + paths) or parking."""
    b = Builder()
    b.material("pavers", pavers(), 3, 3)
    b.material("curb", flat((150, 148, 142), 4), 3, 1)
    h = size / 2
    top = .15
    sides = {'+x': "curb", '-x': "curb", '+z': "curb", '-z': "curb", '-y': "curb"}
    if kind == "sidewalk":
        b.box((-h, 0, -h), (h, top, h), {**sides, '+y': "pavers"})
    elif kind == "park":
        b.material("grass", grass(), 3, 3)
        b.box((-h, 0, -h), (h, top, h), {**sides, '+y': "grass"})
        ring = 4.0
        for lo, hi in (((-h, top, -h), (h, top + .02, -h + ring)), ((-h, top, h - ring), (h, top + .02, h)),
                       ((-h, top, -h + ring), (-h + ring, top + .02, h - ring)), ((h - ring, top, -h + ring), (h, top + .02, h - ring)),
                       ((-2, top, -h + ring), (2, top + .02, h - ring)), ((-h + ring, top, -2), (h - ring, top + .02, 2))):
            b.box(lo, hi, {'+y': "pavers"})
        # Centre plinth for a monument / fountain.
        b.material("stone", flat((198, 192, 178), 5), 3, 1)
        b.solid((-3.5, top, -3.5), (3.5, top + .6, 3.5), "stone")
        b.solid((-1, top + .6, -1), (1, top + 4.5, 1), "stone")
    else:  # parking
        b.material("asphalt", asphalt([(0, 0, 2, TEX, (232, 230, 220))]), 2.7, 5.5)
        ring = 4.0
        b.box((-h, 0, -h), (h, top, h), sides)
        b.box((-h + ring, top - .02, -h + ring), (h - ring, top, h - ring), {'+y': "asphalt"})
        for lo, hi in (((-h, 0, -h), (h, top, -h + ring)), ((-h, 0, h - ring), (h, top, h)),
                       ((-h, 0, -h + ring), (-h + ring, top, h - ring)), ((h - ring, 0, -h + ring), (h, top, h - ring))):
            b.box(lo, hi, {'+y': "pavers"})
    return b


def street_markings(width):
    """One 68 m block, along Z. Crossings stay between the two sidewalks."""
    b = Builder()
    b.material("paint", flat((222, 222, 208), 4), 1, 1)
    def paint(x, z, w, d):
        b.box((x - w/2, 0, z - d/2), (x + w/2, .01, z + d/2), {'+y': "paint", '-y': "paint"})
    # Half-metre bars with a clear gutter. Set the stop line back on the
    # incoming lane only (right-hand traffic, +Z is south).
    for end in (-1, 1):
        for i in range(1, width):
            paint(i - width/2, end * 31.5, .5, 3)
        paint(-end * 1.9, end * 28.5, 3.5, .32)
        if width == 16:
            # Delineate curbside space on the wider downtown avenues.
            paint(end * 5.45, 0, .12, 52)
    for z in range(-24, 25, 6):
        paint(0, z, .14, 3)
    return b


def intersection(size):
    """Asphalt plate with zebra crosswalks on all four approaches (sits 2 cm over the road ribbons)."""
    b = Builder()
    b.material("asphalt", asphalt(), 3, 3)
    b.material("zebra", stripes((228, 226, 216), (70, 72, 71), width=TEX // 2), 1.0, 1.0)
    h = size / 2
    y0, y1 = .07, .09
    b.box((-h, y0, -h), (h, y1, h), {'+y': "asphalt"})
    walk = 3.0
    for lo, hi in (((-h + .5, y1, -h), (h - .5, y1 + .005, -h + walk)), ((-h + .5, y1, h - walk), (h - .5, y1 + .005, h))):
        b.box(lo, hi, {'+y': "zebra"})
    # East/west crossings: stripes must run the other way, so swap UV axes by building them as +x faces? Keep
    # it simple: rotate by using a second material tiled along z.
    b.material("zebra_ns", stripes((228, 226, 216), (70, 72, 71), width=TEX // 2, seed=43), 1.0, 1.0)
    for lo, hi in (((-h, y1, -h + walk), (-h + walk, y1 + .005, h - walk)), ((h - walk, y1, -h + walk), (h, y1 + .005, h - walk))):
        positions_before = len(b.prims.get("zebra_ns", ([], [], [], []))[0])
        b.box(lo, hi, {'+y': "zebra_ns"})
        # Re-map the new quad's UVs so stripes run across the walking direction.
        prim = b.prims["zebra_ns"]
        for i in range(positions_before, len(prim[0])):
            p = prim[0][i]
            prim[2][i] = (p[2] / 1.0, p[0] / 1.0)
    return b


def truck_park():
    """La Ringo's truck park: an 84 x 32 m concrete-kerbed apron 0.15 m up, an aisle along its -z
    side (where it meets the car park), and 18 drive-in bays for big rigs (4.6 m wide, 20 m deep,
    a tractor and its 16 m trailer) behind it, marked out in yellow, with a white stop bar at the
    back of each bay. Origin: the apron's centre."""
    b = Builder()
    b.material("asphalt", asphalt(), 4, 4)
    b.material("curb", flat((150, 148, 142), 4), 3, 1)
    b.material("yellow", flat((226, 190, 40), 3), 1, 1)
    b.material("white", flat((232, 230, 220), 3), 1, 1)
    hx, hz, top = 42, 16, .15
    b.box((-hx, 0, -hz), (hx, top, hz), {'+x': "curb", '-x': "curb", '+z': "curb", '-z': "curb", '-y': "curb", '+y': "asphalt"})
    line = top + .01
    bays, width, aisle = 18, 4.6, 12.0
    z0, z1 = -hz + aisle, hz - .6
    x0 = -bays * width / 2
    for k in range(bays + 1):
        x = x0 + k * width
        b.box((x - .08, top, z0), (x + .08, line, z1), {'+y': "yellow"})
    for k in range(bays):
        x = x0 + k * width
        b.box((x + .4, top, z1 - .5), (x + width - .4, line, z1 - .2), {'+y': "white"})
    # The aisle's centre line, dashed.
    for x in range(-40, 40, 6):
        b.box((x, top, -hz + aisle / 2 - .07), (x + 3, line, -hz + aisle / 2 + .07), {'+y': "white"})
    return b


# ---------------------------------------------------------------- the kit
# ---------------------------------------------------------------- the north beach
# Espera Strando's beach and Altverdo's backroads (world/Backroads.hpp): umbrellas and loungers,
# the lifeguard tower, the beach huts, the ice-cream kiosk, a volleyball net, the fishing pier, the
# overlook's coin viewer and picnic tables.
def canopy(b, mats, cx, cz, y0, r, rise, sides=12):
    """A striped umbrella canopy: a shallow cone, both faces, alternating colours."""
    for k in range(sides):
        m = mats[k % len(mats)]
        a0, a1 = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
        p0 = (cx + r * math.sin(a0), y0, cz + r * math.cos(a0))
        p1 = (cx + r * math.sin(a1), y0, cz + r * math.cos(a1))
        top = (cx, y0 + rise, cz)
        mid = (a0 + a1) / 2
        n = (math.sin(mid) * rise, r, math.cos(mid) * rise)
        length = math.sqrt(sum(c * c for c in n))
        n = tuple(c / length for c in n)
        b.raw(m, [p0, p1, top, top], n, [(0, 0), (1, 0), (.5, 1), (.5, 1)])
        b.raw(m, [p1, p0, top, top], tuple(-c for c in n), [(1, 0), (0, 0), (.5, 1), (.5, 1)])


def beach_umbrella(colour, seed):
    """A beach umbrella: a white pole, a striped canopy 2.4 m across."""
    b = Builder()
    b.material("pole", flat((236, 236, 230), 3), 1, 1)
    b.material("a", flat(colour, 4, seed), 1, 1)
    b.material("b", flat((246, 244, 236), 3, seed + 1), 1, 1)
    b.solid((-.03, 0, -.03), (.03, 2.35, .03), "pole")
    canopy(b, ("a", "b"), 0, 0, 1.95, 1.2, .38)
    return b


def lounger(colour, seed):
    """A sun lounger (along Z, the back raised at +Z)."""
    b = Builder()
    b.material("frame", flat((226, 226, 222), 3), 1, 1)
    b.material("cloth", stripes(colour, (246, 244, 236), width=6, seed=seed), .6, .6)
    for x in (-.3, .27):
        for z in (-.9, .85):
            b.solid((x, 0, z), (x + .03, .3, z + .03), "frame")
    b.solid((-.32, .3, -.92), (.32, .34, .45), "cloth")
    b.raw("cloth", [(-.32, .34, .45), (.32, .34, .45), (.32, .8, .95), (-.32, .8, .95)], (0, .74, -.67), [(0, 0), (1, 0), (1, 1), (0, 1)])
    b.raw("cloth", [(.32, .34, .45), (-.32, .34, .45), (-.32, .8, .95), (.32, .8, .95)], (0, -.74, .67), [(0, 0), (1, 0), (1, 1), (0, 1)])
    return b


def lifeguard_tower(seed=711):
    """The lifeguard tower (front -Z, toward the sea): a hut on stilts, a ramp up its back, a red
    and white flag, a rescue buoy on the rail."""
    b = Builder()
    b.material("wood", flat((236, 232, 222), 4, seed), 1, 1)
    b.material("trim", flat((206, 40, 36), 4, seed + 1), 1, 1)
    b.material("glass", flat((120, 160, 180), 3), 1, 1)
    b.material("deck", wood(), 1.5, 1.5)
    b.material("roof", flat((206, 40, 36), 4, seed + 2), 1, 1)
    for x in (-1.3, 1.15):
        for z in (-1.3, 1.15):
            b.solid((x, 0, z), (x + .15, 2.2, z + .15), "wood")
    b.solid((-1.6, 2.2, -1.9), (1.6, 2.35, 1.5), "deck")
    b.box((-1.2, 2.35, -.9), (1.2, 4.3, 1.3), {'+x': "wood", '-x': "wood", '+z': "wood"})
    b.box((-1.2, 3.3, -.92), (1.2, 4.1, -.9), {'-z': "glass"})
    b.box((-1.2, 2.35, -.92), (1.2, 3.3, -.9), {'-z': "trim"})
    b.solid((-1.5, 4.3, -1.2), (1.5, 4.45, 1.6), "roof")
    b.solid((-1.6, 2.35, -1.95), (1.6, 3.3, -1.9), "trim")
    for k in range(10):
        b.solid((-.5, .22 * k, 1.5 + (10 - k) * .42), (.5, .22 * k + .08, 1.5 + (11 - k) * .42), "deck")
    b.solid((1.45, 2.35, -1.85), (1.52, 5.6, -1.78), "wood")
    b.solid((1.52, 5.0, -1.84), (2.3, 5.5, -1.80), "trim")
    b.ring("trim", -.9, -1.95, .28, .28, 2.6, 2.75, 10)
    return b


def beach_hut(colour, seed):
    """A beach hut: a striped wooden cabin under a gable, its door toward -Z (the beach)."""
    b = Builder()
    b.material("boards", stripes(colour, (246, 244, 236), width=10, seed=seed), 1.2, 1.2)
    b.material("roof", flat(shade(colour, -50), 4, seed + 1), 1, 1)
    b.material("door", flat((246, 244, 236), 3), 1, 1)
    b.material("deck", wood(), 1.5, 1.5)
    b.solid((-1.3, 0, -1.6), (1.3, .2, 1.2), "deck")
    b.solid((-1.1, .2, -1.0), (1.1, 2.3, 1.1), "boards")
    b.box((-.45, .2, -1.02), (.45, 2.0, -1.0), {'-z': "door"})
    gable(b, "boards", "roof", -1.12, 1.12, 2.3, .8, -1.02, 1.12, overhang=.18)
    return b


def ice_cream_kiosk(seed=721):
    """Glaciaĵejo, the ice-cream kiosk: a counter under a striped awning, a cone on the roof."""
    b = Builder()
    b.material("body", flat((246, 236, 220), 4, seed), 1, 1)
    b.material("awning", stripes((232, 92, 140), (246, 244, 236), width=8, seed=seed), .8, .8)
    b.material("counter", flat((90, 170, 190), 4, seed + 1), 1, 1)
    b.material("cone", flat((214, 170, 100), 6, seed + 2), 1, 1)
    b.material("scoop", flat((240, 170, 196), 4, seed + 3), 1, 1)
    b.material("dark", flat((40, 40, 44), 3), 1, 1)
    b.solid((-2.0, 0, -1.4), (2.0, 2.8, 1.4), "body")
    b.box((-1.6, 1.0, -1.42), (1.6, 2.1, -1.4), {'-z': "dark"})
    b.solid((-1.8, 0, -1.8), (1.8, 1.05, -1.4), "counter")
    b.raw("awning", [(-2.2, 2.7, -1.4), (2.2, 2.7, -1.4), (2.2, 2.2, -2.4), (-2.2, 2.2, -2.4)], (0, .89, -.45), [(0, 0), (5, 0), (5, 1.3), (0, 1.3)])
    b.raw("awning", [(2.2, 2.7, -1.4), (-2.2, 2.7, -1.4), (-2.2, 2.2, -2.4), (2.2, 2.2, -2.4)], (0, -.89, .45), [(0, 0), (5, 0), (5, 1.3), (0, 1.3)])
    b.solid((-2.1, 2.8, -1.5), (2.1, 2.95, 1.5), "counter")
    b.ring("cone", 0, 0, .05, .35, 2.95, 3.9, 10)
    b.dome("scoop", 0, 0, .42, 3.9, courses=4, sides=10)
    return b


def volleyball_net():
    """A beach volleyball net between two posts (across X), 9 m wide."""
    b = Builder()
    b.material("post", flat((226, 226, 222), 3), 1, 1)
    b.material("net", checker((30, 30, 34), (196, 196, 190), cells=8), .4, .4)
    b.material("tape", flat((246, 244, 236), 2), 1, 1)
    for x in (-4.8, 4.7):
        b.solid((x, 0, -.05), (x + .1, 2.55, .05), "post")
    b.box((-4.7, 1.55, -.01), (4.7, 2.35, .01), {'-z': "net", '+z': "net"})
    b.solid((-4.7, 2.35, -.02), (4.7, 2.43, .02), "tape")
    return b


def fishing_pier(length=90.0, seed=731):
    """A wooden fishing pier (from its land end at z 0 out along +Z, across the sand and out over the
    water): a 3 m deck on piles, rails both sides, benches and a cleat at the far end. The deck stands at y 0.6."""
    b = Builder()
    b.material("deck", wood(), 1.5, 1.5)
    b.material("pile", flat((88, 70, 52), 6, seed), 1, 1)
    b.material("rail", flat((140, 112, 80), 5, seed + 1), 1, 1)
    deck = .6
    b.solid((-1.5, deck - .2, 0), (1.5, deck, length), "deck")
    z = 3.0
    while z < length:
        for x in (-1.4, 1.2):
            b.solid((x, deck - 8.0, z), (x + .2, deck - .2, z + .2), "pile")
        z += 5.0
    for x in (-1.5, 1.42):
        b.solid((x, deck, 2.0), (x + .08, deck + 1.0, length), "rail")
    for zz in range(4, int(length) + 1, 4):
        for x in (-1.5, 1.42):
            b.solid((x - .02, deck, zz - .06), (x + .1, deck + 1.0, zz + .06), "rail")
    b.solid((-1.2, deck, length - 3.0), (-.6, deck + .45, length - 1.0), "rail")
    b.solid((.6, deck, length - 3.0), (1.2, deck + .45, length - 1.0), "rail")
    return b


def strando_pier(length=200.0, seed=761, gap=None):
    """Espera Strando's pier (from its land end at z 0 out along +Z): a 6 m boardwalk that starts level
    with the back of the beach and runs on out over the water, the sand falling away beneath it, to a
    20 x 14 m head with a shelter and benches. Round piles in pairs on capping beams, a dark fascia
    along both edges, white post-and-rail railings, and lamps every 18 m. The deck stands at y 0.6."""
    b = Builder()
    b.material("deck", wood(), 1.5, 1.5)
    b.material("pile", flat((78, 62, 48), 6, seed), 1, 1)
    b.material("beam", flat((96, 76, 56), 5, seed + 1), 1, 1)
    b.material("fascia", flat((52, 74, 92), 4, seed + 2), 1, 1)
    b.material("white", flat((236, 234, 226), 3, seed + 3), 1, 1)
    b.material("post", flat((44, 48, 52), 3, seed + 4), 1, 1)
    b.material("lamp", flat((250, 240, 200), 1), 1, 1)
    b.material("roof", flat((200, 74, 60), 5, seed + 5), 1, 1)
    deck, w, head, hw = .6, 3.0, 14.0, 10.0
    neck = length - head
    # The deck, its fascia, and the capping beams and piles beneath.
    b.solid((-w, deck - .25, 0), (w, deck, neck), "deck")
    b.solid((-hw, deck - .25, neck), (hw, deck, length), "deck")
    for x in (-w - .12, w):
        b.solid((x, deck - .55, 0), (x + .12, deck - .05, neck), "fascia")
    for x in (-hw - .12, hw):
        b.solid((x, deck - .55, neck), (x + .12, deck - .05, length), "fascia")
    for z0, z1 in ((neck - .12, neck), (length, length + .12)):
        b.solid((-hw - .12, deck - .55, z0), (hw + .12, deck - .05, z1), "fascia")
    z = 3.0
    while z < neck:
        b.solid((-w + .1, deck - .65, z - .2), (w - .1, deck - .25, z + .2), "beam")
        for x in (-w + .5, w - .5):
            b.ring("pile", x, z, .22, .22, deck - 11.0, deck - .65, 10)
        b.solid((-w + .5, deck - 3.2, z - .1), (w - .5, deck - 2.95, z + .1), "beam")   # the cross tie
        z += 6.0
    for z in (neck + 1.5, neck + 7.0, length - 1.5):
        b.solid((-hw + .1, deck - .65, z - .2), (hw - .1, deck - .25, z + .2), "beam")
        for x in (-hw + .8, -4.5, 0.0, 4.5, hw - .8):
            b.ring("pile", x, z, .22, .22, deck - 11.0, deck - .65, 10)
        b.solid((-hw + .8, deck - 3.2, z - .1), (hw - .8, deck - 2.95, z + .1), "beam")
    # The railings: white posts every 2 m, a mid rail and a hand rail.
    def rail_x(x, z0, z1):
        b.solid((x - .05, deck + .96, z0), (x + .05, deck + 1.04, z1), "white")
        b.solid((x - .03, deck + .48, z0), (x + .03, deck + .54, z1), "white")
        zz = z0
        while zz <= z1 + .01:
            b.solid((x - .06, deck, zz - .06), (x + .06, deck + 1.0, zz + .06), "white")
            zz += 2.0
    def rail_z(z, x0, x1):
        b.solid((x0, deck + .96, z - .05), (x1, deck + 1.04, z + .05), "white")
        b.solid((x0, deck + .48, z - .03), (x1, deck + .54, z + .03), "white")
        xx = x0
        while xx <= x1 + .01:
            b.solid((xx - .06, deck, z - .06), (xx + .06, deck + 1.0, z + .06), "white")
            xx += 2.0
    for x in (-w + .1, w - .1):
        # (`gap`: z0, z1 - an opening in the +X railing, where the marina's gangway comes aboard.)
        if gap and x > 0:
            rail_x(x, 1.0, gap[0])
            rail_x(x, gap[1], neck)
        else:
            rail_x(x, 1.0, neck)
    for x in (-hw + .1, hw - .1):
        rail_x(x, neck, length - .1)
    rail_z(length - .1, -hw + .1, hw - .1)
    rail_z(neck, -hw + .1, -w + .1)
    rail_z(neck, w - .1, hw - .1)
    # Lamps every 18 m, alternating sides, and one at each outer corner of the head.
    def lamp(x, z, out):
        b.solid((x - .08, deck, z - .08), (x + .08, deck + 4.2, z + .08), "post")
        b.solid((min(x, x - .55 * out), deck + 4.1, z - .05), (max(x, x - .55 * out), deck + 4.2, z + .05), "post")
        lx = x - .55 * out
        b.solid((lx - .16, deck + 3.7, z - .16), (lx + .16, deck + 4.1, z + .16), "lamp")
        b.solid((lx - .2, deck + 4.1, z - .2), (lx + .2, deck + 4.18, z + .2), "post")
    z, side = 6.0, 1
    while z < neck - 4:
        lamp(side * (w - .25), z, side)
        z, side = z + 18.0, -side
    for x in (-hw + .35, hw - .35):
        lamp(x, length - .5, 1 if x > 0 else -1)
    # The shelter on the head: four posts and a pitched red roof, benches under it facing the sea.
    sz0, sz1 = neck + 4.0, neck + 9.0
    for x in (-3.0, 2.84):
        for zz in (sz0, sz1 - .16):
            b.solid((x, deck, zz), (x + .16, deck + 2.7, zz + .16), "white")
    b.solid((-3.4, deck + 2.7, sz0 - .4), (3.4, deck + 2.85, sz1 + .4), "white")
    b.solid((-3.5, deck + 2.85, sz0 - .5), (3.5, deck + 3.05, sz1 + .5), "roof")
    b.solid((-2.6, deck + 3.05, sz0 - .1), (2.6, deck + 3.35, sz1 + .1), "roof")
    b.solid((-1.6, deck + 3.35, sz0 + .3), (1.6, deck + 3.55, sz1 - .3), "roof")
    def bench(x0, x1, z, back_z):
        b.solid((x0, deck + .42, z - .22), (x1, deck + .48, z + .22), "deck")
        b.solid((x0, deck + .48, back_z - .03), (x1, deck + .9, back_z + .03), "deck")
        for x in (x0 + .1, x1 - .2):
            b.solid((x, deck, z - .2), (x + .1, deck + .42, z + .2), "post")
    bench(-2.4, -.3, sz0 + 1.6, sz0 + 1.35)
    bench(.3, 2.4, sz0 + 1.6, sz0 + 1.35)
    for x0 in (-8.5, 6.5):
        bench(x0, x0 + 2.0, length - 2.2, length - 2.45)
    for x0 in (-8.5, 6.5):
        bench(x0, x0 + 2.0, neck + 2.0, neck + 1.75)
    # Mooring cleats and a life ring on the head.
    for x in (-hw + .6, hw - .9):
        b.solid((x, deck, length - 6.0), (x + .3, deck + .25, length - 5.4), "post")
    b.material("ring", flat((236, 96, 40), 2), 1, 1)
    b.ring("ring", 0, length - .2, .36, .36, deck + .55, deck + .95, 12)
    return b


def coin_viewer(seed=741):
    """A coin-operated viewer on a post, looking toward -Z."""
    b = Builder()
    b.material("metal", flat((54, 110, 86), 4, seed), 1, 1)
    b.material("dark", flat((30, 32, 34), 3), 1, 1)
    b.solid((-.2, 0, -.2), (.2, .08, .2), "metal")
    b.ring("metal", 0, 0, .06, .06, .08, 1.15, 8)
    b.solid((-.16, 1.15, -.34), (.16, 1.42, .2), "metal")
    b.solid((-.1, 1.2, -.4), (.1, 1.36, -.34), "dark")
    b.solid((-.2, 1.24, .2), (.2, 1.36, .26), "dark")
    return b


def picnic_table(seed=751):
    """A wooden picnic table with its benches (along X)."""
    b = Builder()
    b.material("wood", wood(), 1.5, 1.5)
    b.solid((-.9, .72, -.4), (.9, .78, .4), "wood")
    for z in (-.72, .58):
        b.solid((-.9, .42, z), (.9, .47, z + .14), "wood")
    for x in (-.75, .65):
        b.solid((x, 0, -.75), (x + .1, .72, .75), "wood")
    return b



# --- Sovaĝa Monto's rock: cliff faces and boulders (assets/verda/city/nature) -------------------
def strata(base, seed):
    """Weathered rock: speckled, in darker and lighter beds."""
    c = Canvas(color=base, seed=seed)
    for row in range(0, TEX, 4):
        tone = c.rng.randint(-18, 12)
        c.rect(0, row, TEX, row + 4, shade(base, tone), 10)
    for _ in range(TEX * 3):
        x, y = c.rng.randrange(TEX), c.rng.randrange(TEX)
        c.px[y * TEX + x] = shade(base, c.rng.randint(-40, -16))
    return c


def rock(b, materials, cx, cy, cz, rx, ry, rz, seed, sides=8, courses=5, flat_base=True):
    """A chunky jittered boulder (closed), faces turned outward; materials alternate course by course."""
    rng = random.Random(seed)
    rows = []
    for c in range(courses + 1):
        t = -math.pi / 2 + math.pi * c / courses
        if flat_base and c == 0:
            t = -math.pi / 2 + math.pi * .5 / courses
        row = []
        for k in range(sides):
            a = 2 * math.pi * (k + (.5 if c % 2 else 0)) / sides
            j = 1 if c in (0, courses) else rng.uniform(.78, 1.12)
            row.append((cx + rx * math.cos(t) * math.sin(a) * j, cy + ry * math.sin(t) * (1 if c in (0, courses) else rng.uniform(.9, 1.08)),
                        cz + rz * math.cos(t) * math.cos(a) * j))
        rows.append(row)
    centre = (cx, cy, cz)
    for c in range(courses):
        m = materials[c % len(materials)]
        for k in range(sides):
            q = [rows[c][k], rows[c][(k + 1) % sides], rows[c + 1][(k + 1) % sides], rows[c + 1][k]]
            u = [q[2][i] - q[0][i] for i in range(3)]
            v = [q[3][i] - q[1][i] for i in range(3)]
            n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            length = math.sqrt(sum(x * x for x in n)) or 1
            n = tuple(x / length for x in n)
            mid = [sum(p[i] for p in q) / 4 - centre[i] for i in range(3)]
            if sum(mid[i] * n[i] for i in range(3)) < 0:
                n = tuple(-x for x in n)
            if not facing(q, n):
                q = q[::-1]
            b.raw(m, q, n, [(0, 0), (1, 0), (1, 1), (0, 1)])
    # The base, so it sits closed on the ground.
    base = rows[0]
    m = materials[0]
    for k in range(sides):
        q = [base[k], base[(k + 1) % sides], (cx, base[0][1], cz), (cx, base[0][1], cz)]
        n = (0, -1, 0)
        if not facing(q, n):
            q = q[::-1]
        b.raw(m, q, n, [(0, 0), (1, 0), (.5, .5), (.5, .5)])


def rock_materials(b, seed):
    b.material("rock", strata((138, 132, 122), seed), 1, 1)
    b.material("rock_dark", strata((112, 106, 98), seed + 1), 1, 1)
    b.material("rock_light", strata((156, 150, 138), seed + 2), 1, 1)
    return ("rock", "rock_dark", "rock_light")


def cliff_face(width, height, depth, seed):
    """A rock face (its front to -Z): slabs and blocks heaped into a wall, the tallest in the middle,
    a scree of smaller blocks at its foot. The back is meant to sit in the slope behind it."""
    b = Builder()
    mats = rock_materials(b, seed)
    rng = random.Random(seed)
    blocks = max(4, int(width / 3.2))
    for k in range(blocks):
        x = -width / 2 + width * (k + .5) / blocks + rng.uniform(-.6, .6)
        middle = 1 - abs(x) / (width / 2)
        h = height * (.45 + .55 * middle) * rng.uniform(.8, 1.05)
        w = width / blocks * rng.uniform(.75, 1.0)
        d = depth * rng.uniform(.7, 1.0)
        rock(b, mats[k % 3:] + mats[:k % 3], x, h / 2 - .4, rng.uniform(-.4, .4), w * .62, h / 2 + .4, d / 2, seed + 7 * k, 6, 4)
        if rng.random() < .55:   # a ledge block part way up
            rock(b, mats, x + rng.uniform(-.8, .8), h * rng.uniform(.4, .7), -d * .35, w * .45, h * .16, d * .3, seed + 7 * k + 3, 6, 3)
    for k in range(blocks + 2):   # the scree
        x = rng.uniform(-width / 2, width / 2)
        r = rng.uniform(.5, 1.3)
        rock(b, mats, x, r * .6 - .2, -depth / 2 - rng.uniform(.3, 1.6), r, r * .7, r * .9, seed + 101 + k, 6, 3)
    return b


def boulder(size, seed):
    b = Builder()
    mats = rock_materials(b, seed)
    rock(b, mats, 0, size * .4 - .15, 0, size * .55, size * .45, size * .5, seed, 8, 5)
    return b


# ---------------------------------------------------------------- Haveno de Suda (Suda Haveno's harbour)
def setts(seed=801):
    """Granite setts: small grey cobbles in rows, dark joints (a quay, a harbour street)."""
    c = Canvas(color=(92, 90, 86), seed=seed)
    for y in range(0, TEX, 8):
        off = c.rng.randint(0, 8)
        for x in range(-12, TEX, 12):
            c.rect(x + off + 1, y + 1, x + off + 11, y + 7, shade((148, 146, 140), c.rng.randint(-18, 14)), 6)
    return c


def slates(seed=803):
    """Blue-grey roof slates, laid in courses."""
    c = Canvas(color=(52, 56, 62), seed=seed)
    for y in range(0, TEX, 6):
        off = 5 if (y // 6) % 2 else 0
        for x in range(-10, TEX, 10):
            c.rect(x + off + 1, y, x + off + 10, y + 5, shade((84, 90, 100), c.rng.randint(-10, 10)), 3)
    return c


def fish_sign(seed=805):
    """The fish market's gable roundel: a white fish leaping on Verda green, a gold ring."""
    c = Canvas(color=(214, 180, 80), seed=seed)
    for y in range(TEX):
        for x in range(TEX):
            dx, dy = x - TEX / 2 + .5, y - TEX / 2 + .5
            r = math.hypot(dx, dy)
            if r > TEX / 2 - .5:
                c.px[y * TEX + x] = (60, 70, 76)
            elif r < TEX / 2 - 4:
                body = (dx / 20) ** 2 + (dy / 9) ** 2 < 1 and dx > -20
                tail = dx < -16 and abs(dy) < (-16 - dx) * .9 and dx > -27
                eye = math.hypot(dx - 11, dy + 2) < 1.6
                colour = (30, 40, 46) if eye else (240, 240, 234) if body or tail else (0, 122, 62)
                c.px[y * TEX + x] = shade(colour, c.rng.randint(-4, 4))
    return c


def tiled(b, material, corners, normal):
    """A flat polygon (a quad, or a triangle) with its texture at the material's scale: u along the
    level, v down the slope - a roof slope, a gable."""
    corners = list(corners)
    if len(corners) == 3:
        if not facing(corners, normal):
            corners = [corners[0], corners[2], corners[1]]
        corners.append(corners[2])
    elif not facing(corners, normal):
        corners = corners[::-1]
    tu, tv = b.materials[material][1], b.materials[material][2]
    nx, ny, nz = normal
    ux, uz = (nz, -nx) if abs(ny) < .99 else (1.0, 0.0)
    length = math.hypot(ux, uz) or 1
    ux, uz = ux / length, uz / length
    # (v: across u, in the face - up the slope or the wall)
    vx, vy, vz = ny * uz, nz * ux - nx * uz, -ny * ux
    b.raw(material, corners, normal,
          [((p[0] * ux + p[2] * uz) / tu, -(p[0] * vx + p[1] * vy + p[2] * vz) / tv) for p in corners])


def roof_x(b, roof, gable, x0, x1, z0, z1, y0, rise, over=.35, gables=(True, True)):
    """A pitched roof, its ridge along x over the walls x0..x1, z0..z1 (eaves at y0, `over` past the
    walls), and the gable ends' triangles in the wall's material."""
    zm, half = (z0 + z1) / 2, (z1 - z0) / 2 + over
    yr = y0 + rise
    slope = math.hypot(half, rise)
    for side in (-1, 1):
        ze = zm + side * half
        tiled(b, roof, [(x0 - over, y0, ze), (x1 + over, y0, ze), (x1 + over, yr, zm), (x0 - over, yr, zm)],
              (0, half / slope, side * rise / slope))
        tiled(b, roof, [(x0 - over, y0 - .02, ze), (x1 + over, y0 - .02, ze), (x1 + over, yr - .02, zm), (x0 - over, yr - .02, zm)],
              (0, -half / slope, -side * rise / slope))
    for x, n, on in ((x0, -1, gables[0]), (x1, 1, gables[1])):
        if on:
            tiled(b, gable, [(x, y0, z0), (x, y0, z1), (x, yr, zm)], (n, 0, 0))


HARBOUR_RENDERS = {
    "ochre": (222, 186, 110), "sea": (138, 182, 196), "cream": (236, 226, 204), "rose": (218, 150, 140),
    "sage": (162, 194, 152), "white": (234, 234, 228), "slate": (124, 150, 178), "apricot": (236, 178, 128),
}
HARBOUR_FASCIAS = ((24, 52, 92), (34, 84, 52), (110, 30, 36), (36, 36, 40), (20, 96, 112), (120, 70, 30))


def harbour_row(seed, renders, awnings, pub=-1):
    """Kajstrato (Quay Street): a terrace of four narrow houses on Suda Haveno's quay (front -Z,
    24 x 9 m, three storeys under a slate roof). A shop on each ground floor - a painted fascia with
    its name in pale letters, a big window, a glazed door up a granite step, some under a striped
    awning - and a flat above: two sash windows a storey, window boxes, a wrought-iron balcony on
    some; a dormer in each roof, chimney stacks on the party walls. `pub`: the house that is the
    harbour pub (a dark fascia, a hanging sign, barrels by the door)."""
    b = Builder()
    north_glass(b)
    rng = random.Random(seed)
    b.material("trim", flat((236, 234, 226), 3), 1, 1)
    b.material("slate", slates(), 1.2, 1.2)
    b.material("chimney", brick((150, 84, 60), seed=seed), 1.2, 1.2)
    b.material("pot", flat((176, 96, 60), 5), 1, 1)
    b.material("shopglass", flat((44, 62, 76), 5), 1, 1)
    b.material("door", flat((40, 60, 54), 4), 1, 1)
    b.material("stone", flat((150, 148, 142), 6), 1, 1)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    b.material("letter", flat((240, 226, 180), 2), 1, 1)
    b.material("flowers", flat((200, 60, 80), 18), 1, 1)
    b.material("leaf", flat((56, 112, 52), 10), 1, 1)
    b.material("barrel", wood(), 1, 1)
    W, D, S, N = 6.0, 9.0, 3.0, 3
    w, d = 2 * W, D / 2
    H = S * N + .2
    for i, colour in enumerate(renders):
        x0, x1 = -w + i * W, -w + (i + 1) * W
        render = b.material(f"render_{colour}", flat(HARBOUR_RENDERS[colour], 5, seed + i), 2, 2)
        fascia = b.material(f"fascia_{i}", flat((28, 26, 24) if i == pub else HARBOUR_FASCIAS[(seed + i) % len(HARBOUR_FASCIAS)], 3), 1, 1)
        faces = {'-z': render, '+z': render}
        if i == 0:
            faces['-x'] = render
        if i == len(renders) - 1:
            faces['+x'] = render
        b.box((x0, 0, -d), (x1, H, d), faces)
        # The shopfront: pilasters, a stall riser under the window, the door up a step, the fascia.
        for x in (x0, x1 - .3):
            b.solid((x, 0, -d - .15), (x + .3, 3.4, -d), "trim")
        b.solid((x0 + .5, 0, -d - .1), (x0 + 3.7, .6, -d), "trim")
        b.box((x0 + .5, .6, -d - .04), (x0 + 3.7, 2.75, -d), {'-z': "shopglass"})
        b.solid((x0 + 2.05, .6, -d - .08), (x0 + 2.15, 2.75, -d), "trim")
        b.box((x0 + 4.2, .15, -d - .04), (x0 + 5.4, 2.6, -d), {'-z': "door"})
        b.box((x0 + 4.35, 1.4, -d - .06), (x0 + 5.25, 2.4, -d), {'-z': "shopglass"})
        b.solid((x0 + 4.0, 0, -d - .5), (x0 + 5.6, .15, -d), "stone")
        b.solid((x0 + .2, 2.85, -d - .2), (x1 - .2, 3.45, -d), fascia)
        b.solid((x0, 3.45, -d - .3), (x1, 3.6, -d), "trim")
        x = x0 + .7
        while x < x1 - 1.0:                                   # the shop's name, in letters
            lw = rng.choice((.18, .24, .3, .36))
            if rng.random() < .85:
                b.solid((x, 3.0, -d - .23), (x + lw, 3.3, -d - .2), "letter")
            x += lw + .1
        if awnings[i]:
            stripe = b.material(f"awning_{i}", stripes(awnings[i], (238, 234, 222), 6, seed + i), 1.2, 1.2)
            tiled(b, stripe, [(x0 + .4, 2.8, -d), (x1 - .4, 2.8, -d), (x1 - .4, 2.35, -d - 1.6), (x0 + .4, 2.35, -d - 1.6)], (0, .96, -.27))
            tiled(b, stripe, [(x0 + .4, 2.79, -d), (x1 - .4, 2.79, -d), (x1 - .4, 2.34, -d - 1.6), (x0 + .4, 2.34, -d - 1.6)], (0, -.96, .27))
            b.solid((x0 + .4, 2.1, -d - 1.65), (x1 - .4, 2.35, -d - 1.6), stripe)
        if i == pub:                                          # the pub's hanging sign and barrels
            b.solid((x1 - .6, 3.9, -d - 1.3), (x1 - .5, 4.0, -d), "iron")
            b.solid((x1 - 1.3, 3.05, -d - 1.2), (x1 - .5, 3.85, -d - 1.12), fascia)
            for k in range(2):
                b.ring("barrel", x0 + 1.0 + k * .9, -d - .6, .35, .35, 0, .9, 10, True)
        # The flat upstairs: two windows a storey, a balcony on the first floor of some.
        balcony = rng.random() < .5
        for s in range(1, N):
            y = s * S
            for cx in (x0 + 1.6, x0 + 4.4):
                if s == 1 and balcony:
                    window_box(b, 'x', -d, -1, cx - .55, cx + .55, y + .1, y + 2.5)
                else:
                    window_box(b, 'x', -d, -1, cx - .55, cx + .55, y + .8, y + 2.4)
                    if rng.random() < .45:
                        b.solid((cx - .6, y + .45, -d - .35), (cx + .6, y + .66, -d - .14), "pot")
                        b.solid((cx - .55, y + .66, -d - .32), (cx + .55, y + .86, -d - .16), "flowers")
                window_box(b, 'x', d, 1, cx - .5, cx + .5, y + .8, y + 2.3)
            if s == 1 and balcony:
                b.solid((x0 + .7, y, -d - .9), (x1 - .7, y + .12, -d), "stone")
                b.solid((x0 + .7, y + 1.0, -d - .92), (x1 - .7, y + 1.06, -d - .84), "iron")
                bx = x0 + .75
                while bx < x1 - .7:
                    b.solid((bx, y + .12, -d - .9), (bx + .04, y + 1.0, -d - .86), "iron")
                    bx += .18
                for xx in (x0 + .7, x1 - .76):
                    b.solid((xx, y + .12, -d - .9), (xx + .06, y + 1.0, -d), "iron")
        b.box((x0 + 4.3, .15, d), (x0 + 5.3, 2.3, d + .04), {'+z': "door"})   # the back door
        # The dormer in the roof.
        cx = (x0 + x1) / 2
        b.box((cx - .9, H + .4, -d + 1.3), (cx + .9, H + 2.2, -d + 3.3), {'-z': render, '-x': render, '+x': render})
        b.box((cx - 1.05, H + 2.2, -d + 1.15), (cx + 1.05, H + 2.35, -d + 3.3), {'+y': "slate", '-y': "slate", '-z': "trim", '-x': "trim", '+x': "trim"})
        window_box(b, 'x', -d + 1.3, -1, cx - .45, cx + .45, H + .8, H + 1.95)
    # The terrace's roof, end gables in the end houses' colours; stacks on the party walls.
    first, last = f"render_{renders[0]}", f"render_{renders[-1]}"
    roof_x(b, "slate", first, -w, w, -d, d, H, 3.4, .3, (True, False))
    tiled(b, last, [(w, H, -d), (w, H, d), (w, H + 3.4, 0)], (1, 0, 0))
    b.solid((-w, H - .1, -d - .3), (w, H + .05, -d), "trim")                        # the eaves board
    b.solid((-w, H - .1, d), (w, H + .05, d + .3), "trim")
    for x in [-w + .1] + [-w + k * W for k in range(1, len(renders))] + [w - 1.1]:
        x0 = x - .5 if -w + .5 < x < w - .5 else x
        b.solid((x0, H + 1.2, -.8), (x0 + 1.0, H + 4.6, .8), "chimney")
        b.solid((x0 - .08, H + 4.6, -.88), (x0 + 1.08, H + 4.8, .88), "stone")
        for z in (-.45, .05, .5):
            b.ring("pot", x0 + .5, z, .14, .12, H + 4.8, H + 5.3, 8)
    return b


def fish_market():
    """Fiŝmerkato, Suda Haveno's fish market on the quay (24 x 11 m, long side along x): an open hall
    on green cast-iron columns under a zinc roof with a glazed lantern along the ridge, the gable
    ends boarded with the fish roundel; inside, six stalls either side of the aisle - counters of
    crushed ice with the catch laid out, price boards, scales, lamps hung from the beams - and fish
    boxes stacked at the ends."""
    b = Builder()
    b.material("setts", setts(), 1.2, 1.2)
    b.material("iron", flat((36, 84, 64), 4), 1, 1)
    b.material("zinc", ribbed((128, 136, 138), 807), 1.2, 1.2)
    b.material("lantern", flat((150, 178, 186), 6), 1, 1)
    b.material("boards", wood(), 1.2, 1.2)
    b.material("roundel", fish_sign(), 1, 1)
    b.material("counter", flat((200, 196, 186), 6), 1, 1)
    b.material("ice", flat((222, 236, 240), 10), 1, 1)
    b.material("fish", flat((176, 186, 194), 16), 1, 1)
    b.material("fish_red", flat((206, 96, 70), 14), 1, 1)
    b.material("fishbox", flat((214, 110, 40), 4), 1, 1)
    b.material("fishbox_blue", flat((40, 96, 160), 4), 1, 1)
    b.material("price", flat((240, 240, 236), 2), 1, 1)
    b.material("lamp", flat((255, 232, 160), 2), 1, 1)
    b.material("brass", flat((190, 150, 70), 6), 1, 1)
    hx, hz = 12.0, 5.5
    b.box((-hx, 0, -hz), (hx, .15, hz), {'+y': "setts", '-x': "setts", '+x': "setts", '-z': "setts", '+z': "setts"})
    eave = 4.4
    for x in [-hx + .2 + k * (2 * hx - .4) / 6 for k in range(7)]:
        for z in (-hz + .25, hz - .25):
            b.ring("iron", x, z, .16, .13, .15, eave, 10)
            b.ring("iron", x, z, .26, .26, .15, .55, 10)
            b.solid((x - .3, eave - .3, z - .3), (x + .3, eave, z + .3), "iron")
    for z in (-hz + .25, hz - .25):
        b.solid((-hx, eave, z - .15), (hx, eave + .45, z + .15), "iron")
    for x in (-hx + .2, hx - .2):
        b.solid((x - .12, eave, -hz), (x + .12, eave + .4, hz), "iron")
    # The roof: lower slopes up to the lantern, its glazing, the lantern's own roof.
    lo_rise, lz = 1.7, 1.9
    for side in (-1, 1):
        ze, zl = side * (hz + .5), side * lz
        run, rise = hz + .5 - lz, lo_rise
        s = math.hypot(run, rise)
        for flip in (1, -1):
            tiled(b, "zinc", [(-hx - .4, eave + .45 - (.02 if flip < 0 else 0), ze), (hx + .4, eave + .45 - (.02 if flip < 0 else 0), ze),
                              (hx + .4, eave + .45 + rise, zl), (-hx - .4, eave + .45 + rise, zl)], (0, flip * run / s, flip * side * rise / s))
        y0 = eave + .45 + rise
        b.box((-hx + 1, y0 - .1, zl - (.06 if side > 0 else 0)), (hx - 1, y0 + .9, zl + (.06 if side < 0 else 0)),
              {'+z' if side > 0 else '-z': "lantern", '-z' if side > 0 else '+z': "lantern"})
    y1 = eave + .45 + lo_rise + .9
    roof_x(b, "zinc", "boards", -hx + 1, hx - 1, -lz, lz, y1, .8, .3, (False, False))
    for x, n in ((-hx - .02, -1), (hx + .02, 1)):     # the gable ends: boarded, the roundel
        tiled(b, "boards", [(x, eave + .45, -hz - .5), (x, eave + .45, hz + .5), (x, eave + .45 + lo_rise, lz), (x, eave + .45 + lo_rise, -lz)], (n, 0, 0))
        panel(b, "roundel", (x + n * .05, eave + 2.0, -1.0), (x + n * .05, eave + 2.0, 1.0), (x + n * .05, eave + .1, 1.0), (x + n * .05, eave + .1, -1.0), (n, 0, 0))
    for x in (-hx + 1, hx - 1):
        b.solid((x - .05, eave + .45 + lo_rise - .1, -lz), (x + .05, y1, lz), "boards")
    # The stalls: counters of ice either side of the aisle, the catch on them.
    rng = random.Random(809)
    for k in range(6):
        x0 = -hx + 1.2 + k * 3.65
        for side in (-1, 1):
            z0, z1 = sorted((side * 1.9, side * 3.4))
            b.solid((x0, .15, z0), (x0 + 3.2, 1.0, z1), "counter")
            b.solid((x0 + .1, 1.0, z0 + .1), (x0 + 3.1, 1.08, z1 - .1), "ice")
            for j in range(rng.randint(5, 9)):
                fx = x0 + .25 + rng.random() * 2.5
                fz = (z0 + z1) / 2 + (rng.random() - .5) * 1.0
                b.solid((fx, 1.08, fz - .09), (fx + .45, 1.2, fz + .09), "fish_red" if rng.random() < .25 else "fish")
            pz = side * 1.85
            b.solid((x0 + 1.3, 1.0, pz - .02), (x0 + 1.9, 1.4, pz + .02), "price")
            b.solid((x0 + 2.7, 1.08, side * 3.0 - .2), (x0 + 3.05, 1.45, side * 3.0 + .2), "brass")    # the scales
            b.solid((x0 + 1.55, 2.9, side * 2.6 - .01), (x0 + 1.57, eave, side * 2.6 + .01), "iron")    # a lamp's flex
            b.solid((x0 + 1.35, 2.7, side * 2.6 - .2), (x0 + 1.77, 2.9, side * 2.6 + .2), "lamp")
    for x in (-hx + .5, hx - 1.4):                         # fish boxes stacked at the ends
        for j in range(3):
            for h in range(rng.randint(1, 3)):
                b.solid((x, .15 + h * .32, -1.2 + j * .85), (x + .8, .45 + h * .32, -.45 + j * .85), "fishbox" if (j + h) % 2 else "fishbox_blue")
    return b


def fishing_quay():
    """Kajo de Suda: the stone quay along Suda Haveno's shore (240 x 46 m, top at y = 0; the sea
    face at +Z). Granite setts, a granite coping along the edge with bollards and iron mooring rings,
    the quay wall going 12 m down into the water with timber fenders and iron ladders, a low
    fieldstone wall along the back where the slope comes down (open at the west end, where the
    ramp lands); on the front: drying racks with nets, lobster pots and fish boxes, benches
    looking out to sea."""
    b = Builder()
    b.material("setts", setts(), 1.2, 1.2)
    b.material("wall", ashlar(811), 2.4, 2.4)
    b.material("coping", limestone((176, 172, 164), 813), 1.2, 1.2)
    b.material("fieldstone", fieldstone(815), 1.6, 1.6)
    b.material("timber", flat((92, 70, 50), 8), 1, 2)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    b.material("net", flat((70, 96, 88), 12), 1, 1)
    b.material("net_brown", flat((122, 92, 60), 12), 1, 1)
    b.material("pot", flat((150, 118, 76), 10), 1, 1)
    b.material("fishbox", flat((214, 110, 40), 4), 1, 1)
    b.material("fishbox_blue", flat((40, 96, 160), 4), 1, 1)
    b.material("bench", wood(), 1, 1)
    hx, hz = 120.0, 23.0
    b.box((-hx, -.4, -hz), (hx, 0, hz), {'+y': "setts", '-z': "fieldstone"})
    b.box((-hx, -12, hz - 1.4), (hx, -.4, hz), {'+z': "wall", '-x': "wall", '+x': "wall"})
    for x in (-hx, hx - 1.2):
        b.box((x, -12, -hz), (x + 1.2, -.4, hz - 1.4), {'-x': "wall", '+x': "wall"})
    b.solid((-hx, -.25, hz - 1.2), (hx, .12, hz + .1), "coping")
    for x in range(int(-hx) + 6, int(hx), 6):
        b.solid((x - .18, -4.0, hz + .1), (x + .18, -.3, hz + .42), "timber")   # fenders
    for x in (-hx + 30, -20.0, 40.0, hx - 30):           # ladders down to the water
        for side in (-.3, .3):
            b.solid((x + side - .04, -4.5, hz + .1), (x + side + .04, .1, hz + .18), "iron")
        for y in range(-4, 0):
            b.solid((x - .3, y + .1, hz + .1), (x + .3, y + .16, hz + .26), "iron")
    for x in range(int(-hx) + 9, int(hx), 12):          # bollards and rings
        b.ring("iron", x, hz - .7, .24, .2, .12, .7, 10)
        b.ring("iron", x, hz - .7, .32, .32, .7, .82, 10, True)
        if x + 6.4 < hx:
            b.solid((x + 5.6, -.05, hz - .2), (x + 6.4, .08, hz - .12), "iron")
    for x0, x1 in ((-hx + 28, hx),):                     # the low wall along the back
        b.box((x0, 0, -hz), (x1, 1.1, -hz + .6), {'+z': "fieldstone", '+y': "coping", '-x': "fieldstone", '+x': "fieldstone"})
    rng = random.Random(817)
    for k in range(4):                                   # net racks at the east end
        x = 62 + k * 7.0
        for xx in (x, x + 5.6):
            b.solid((xx, 0, 10.0), (xx + .14, 2.4, 10.14), "timber")
            b.solid((xx, 0, 13.0), (xx + .14, 2.4, 13.14), "timber")
        b.solid((x, 2.3, 10.0), (x + 5.74, 2.42, 10.14), "timber")
        b.solid((x, 2.3, 13.0), (x + 5.74, 2.42, 13.14), "timber")
        net = "net" if k % 2 else "net_brown"
        b.box((x + .2, .5, 10.05), (x + 5.5, 2.3, 10.09), {'-z': net, '+z': net})
        b.box((x + .2, .9, 13.05), (x + 5.5, 2.3, 13.09), {'-z': net, '+z': net})
        b.solid((x + .5, 0, 11.0), (x + 2.5, .35, 12.4), net)              # a net in a heap
    for k in range(14):                                  # lobster pots and fish boxes, west of the market
        x, z = -60 + rng.random() * 22, 12 + rng.random() * 7
        h = rng.randint(1, 3)
        for j in range(h):
            if k % 2:
                b.solid((x, j * .6, z), (x + .7, j * .6 + .55, z + .9), "pot")
            else:
                b.solid((x, j * .32, z), (x + .8, j * .32 + .3, z + .55), "fishbox" if j % 2 else "fishbox_blue")
    for x in (18.0, 30.0, 42.0, -80.0, -92.0):          # benches looking out to sea
        b.solid((x, .42, 18.6), (x + 1.8, .5, 19.1), "bench")
        b.solid((x, .5, 19.05), (x + 1.8, .95, 19.12), "bench")
        for xx in (x + .1, x + 1.6):
            b.solid((xx, 0, 18.7), (xx + .1, .42, 19.1), "iron")
    return b


def breakwater():
    """The breakwater (Ondrompilo) off the west end of Suda Haveno's quay: an L of dressed stone,
    its top level with the quay (y = 0, the root at the origin, against the quay face), running 95 m
    out to sea (+Z) and then 60 m east to a square head where the lighthouse stands (its centre at
    x 55, z 91). A parapet along the seaward side, big rough stones heaped against it in the swell,
    bollards and lamps along the harbour side, iron ladders down to the boats."""
    b = Builder()
    b.material("top", setts(819), 1.2, 1.2)
    b.material("wall", ashlar(821), 2.4, 2.4)
    b.material("coping", limestone((176, 172, 164), 823), 1.2, 1.2)
    b.material("rock", flat((112, 110, 104), 14), 2, 2)
    b.material("rock_dark", flat((84, 84, 80), 14), 2, 2)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    b.material("lamp", flat((255, 232, 160), 2), 1, 1)
    deep = -14.0
    parts = (((-4, 0), (4, 95)), ((4, 87), (48, 95)), ((48, 84), (62, 98)))
    for (x0, z0), (x1, z1) in parts:
        b.box((x0, deep, z0), (x1, 0, z1), {'+y': "top", '-x': "wall", '+x': "wall", '-z': "wall", '+z': "wall"})
    # The parapet on the seaward side: the arm's west side, the east arm's south side, round the head.
    for lo, hi in (((-4, 0, 0), (-3.2, 1.3, 95)), ((-4, 0, 94.2), (48, 1.3, 95)), ((48, 0, 97.2), (62, 1.3, 98)), ((61.2, 0, 84), (62, 1.3, 98))):
        b.solid(lo, hi, "coping")
    rng = random.Random(825)
    def rocks(x0, x1, z0, z1, n):
        for _ in range(n):
            x, z = x0 + rng.random() * (x1 - x0), z0 + rng.random() * (z1 - z0)
            s = 1.6 + rng.random() * 2.2
            y = -6 + rng.random() * 4.5
            b.solid((x - s / 2, y - s, z - s / 2), (x + s / 2, y + s * .5, z + s / 2), "rock" if rng.random() < .6 else "rock_dark")
    rocks(-8.5, -4.5, 2, 96, 40)
    rocks(-6, 50, 95.5, 99.5, 26)
    rocks(48, 64, 98.5, 102, 9)
    rocks(62.5, 66, 82, 100, 9)
    for z in range(8, 86, 12):                           # bollards on the harbour side of the arm
        b.ring("iron", 3.3, z, .22, .18, 0, .65, 10)
        b.ring("iron", 3.3, z, .3, .3, .65, .76, 10, True)
    for x in range(12, 48, 12):
        b.ring("iron", x, 87.7, .22, .18, 0, .65, 10)
        b.ring("iron", x, 87.7, .3, .3, .65, .76, 10, True)
    for z in (20.0, 50.0, 80.0):                         # lamps
        b.ring("iron", -2.6, z, .08, .06, 1.3, 5.6, 8)
        b.solid((-2.85, 5.6, z - .25), (-2.35, 6.1, z + .25), "lamp")
        b.solid((-2.9, 6.1, z - .3), (-2.3, 6.2, z + .3), "iron")
    for z in (30.0, 66.0):                               # ladders on the harbour side
        for side in (-.3, .3):
            b.solid((4.0, -4.5, z + side - .04), (4.1, .1, z + side + .04), "iron")
        for y in range(-4, 0):
            b.solid((4.0, y + .1, z - .3), (4.16, y + .16, z + .3), "iron")
    return b


def lighthouse():
    """Suda Lumturo, the lighthouse at the end of Suda Haveno's breakwater - the town's landmark,
    seen from the cliff road and far out at sea: a tapering round tower 25 m tall in red and white
    bands on a granite plinth, little windows up the stair, a gallery with a railing, the lantern
    (its lamp lit), a red cap and a gilt ball. The door faces west, along the breakwater."""
    b = Builder()
    b.material("stone", limestone((172, 168, 160), 827), 1.2, 1.2)
    b.material("white", flat((238, 236, 230), 3), 2, 2)
    b.material("red", flat((178, 40, 36), 4), 2, 2)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    b.material("glass", flat((250, 236, 170), 6), 1, 1)
    b.material("window", flat((40, 48, 56), 3), 1, 1)
    b.material("door", plank_door(829), 1, 1)
    b.material("gold", flat((214, 176, 70), 8), 1, 1)
    b.ring("stone", 0, 0, 4.6, 4.6, 0, 1.2, 8, True)
    b.ring("stone", 0, 0, 4.9, 4.9, 0, .3, 8, False)
    r0, r1, y0, y1 = 3.1, 2.15, 1.2, 25.2
    bands = 6
    for k in range(bands):
        ya, yb = y0 + (y1 - y0) * k / bands, y0 + (y1 - y0) * (k + 1) / bands
        ra, rb = r0 + (r1 - r0) * (ya - y0) / (y1 - y0), r0 + (r1 - r0) * (yb - y0) / (y1 - y0)
        b.ring("white" if k % 2 == 0 else "red", 0, 0, ra, rb, ya, yb, 20)
    radius = lambda y: r0 + (r1 - r0) * (y - y0) / (y1 - y0)
    arch_panel(b, "door", -radius(1.2), 0, (-1, 0), .6, 1.2, 3.4, .04)
    for k, y in enumerate((7.0, 12.0, 17.0, 21.5)):
        a = (k * 2.2 + .6)
        n = (math.sin(a), math.cos(a))
        rr = radius(y + .6)
        arch_panel(b, "window", n[0] * rr, n[1] * rr, n, .3, y, y + 1.1, .05)
    # The gallery: a stone shelf on corbels, a railing of posts and a rail.
    b.ring("stone", 0, 0, 2.3, 3.3, y1 - .6, y1, 16)
    b.ring("stone", 0, 0, 3.3, 3.3, y1, y1 + .25, 16, True)
    for k in range(16):
        a = 2 * math.pi * k / 16
        x, z = 3.15 * math.sin(a), 3.15 * math.cos(a)
        b.solid((x - .04, y1 + .25, z - .04), (x + .04, y1 + 1.25, z + .04), "iron")
    b.ring("iron", 0, 0, 3.17, 3.17, y1 + 1.15, y1 + 1.25, 16)
    # The lantern: its glazing (lit), the bars, the red cap, the ball.
    b.ring("white", 0, 0, 1.9, 1.9, y1 + .25, y1 + 1.0, 12, False)
    b.ring("glass", 0, 0, 1.7, 1.7, y1 + 1.0, y1 + 3.0, 12)
    for k in range(8):
        a = 2 * math.pi * k / 8
        x, z = 1.72 * math.sin(a), 1.72 * math.cos(a)
        b.solid((x - .05, y1 + 1.0, z - .05), (x + .05, y1 + 3.0, z + .05), "iron")
    b.ring("red", 0, 0, 2.1, 2.1, y1 + 3.0, y1 + 3.2, 12, False)
    b.ring("red", 0, 0, 2.1, .25, y1 + 3.2, y1 + 4.6, 12, True)
    b.ring("gold", 0, 0, .3, .3, y1 + 4.6, y1 + 5.1, 8, True)
    b.ring("iron", 0, 0, .04, .04, y1 + 5.1, y1 + 6.0, 4)
    return b


# ---------------------------------------------------------------- Akvario de Suda Haveno
# The aquarium in Suda Haveno's old harbour yard (world::aquarium, docs/aquarium.md): 44 x 28 m, its
# front (-Z) to the town's south edge street. Four tanks, each glass on the visitors' side (the game
# draws the water and the fish in them, and keeps you out): (x0, x1, z0, z1, floor, top, glass).
AQ_W, AQ_D, AQ_H = 22.0, 14.0, 7.5
AQ_TANKS = (
    (-16.0, 16.0, 4.6, 13.6, .6, 5.8, '-z'),     # Granda Oceano: the back wall's big window
    (-21.6, -15.4, -9.0, 2.0, .8, 3.6, '+x'),    # Haveno: the harbour, along the west wall
    (15.4, 21.6, -8.0, 2.0, .8, 3.6, '-x'),      # Roka Bordo: the rocky shore, along the east wall
    (-4.0, 4.0, -5.5, -.5, .8, 3.4, 'all'),      # Malferma Maro: the open sea, in the middle of the hall
)
AQ_DESK = (6.4, 11.0, -11.2, -10.4)             # the ticket desk (x0, x1, z0, z1), right of the door
# The house's garage (world::home_garage::garages[1]): half width, half depth, eaves; the door.
SUDA_GARAGE_W, SUDA_GARAGE_D, SUDA_GARAGE_H = 6.5, 11.0, 5.0     # a double: a pickup and her boat trailer nose to tail
SUDA_GARAGE_DOOR, SUDA_GARAGE_DOOR_H = 3.5, 4.0


def deep_water(seed=821):
    """A tank's painted backdrop: deep blue fading up to sea green, shafts of light, bubbles."""
    c = Canvas(seed=seed)
    for y in range(TEX):
        t = y / (TEX - 1)
        base = (int(36 + 40 * (1 - t)), int(96 + 70 * (1 - t)), int(126 + 50 * (1 - t)))
        for x in range(TEX):
            shaft = .5 + .5 * math.sin(x * .35 + y * .08)
            c.px[y * TEX + x] = shade(base, int(10 * shaft * (1 - t)) + c.rng.randint(-3, 3))
    for _ in range(14):
        x, y = c.rng.randrange(TEX), c.rng.randrange(TEX)
        c.rect(x, y, x + 1, y + 1, (190, 226, 236))
    return c


def sea_sand(seed=823):
    c = Canvas(color=(206, 190, 150), seed=seed)
    c.noise(12)
    for _ in range(30):
        x, y = c.rng.randrange(TEX), c.rng.randrange(TEX)
        c.rect(x, y, x + 2, y + 1, (236, 228, 210) if c.rng.random() < .5 else (150, 134, 104))
    return c


def aqua_sign(seed=825):
    """The aquarium's roundel: a white fish leaping over a wave on sea blue, a gold ring."""
    c = Canvas(color=(214, 180, 80), seed=seed)
    for y in range(TEX):
        for x in range(TEX):
            dx, dy = x - TEX / 2 + .5, y - TEX / 2 + .5
            r = math.hypot(dx, dy)
            if r > TEX / 2 - .5:
                c.px[y * TEX + x] = (24, 52, 92)
            elif r < TEX / 2 - 4:
                body = ((dx + 2) / 17) ** 2 + ((dy + 6) / 7) ** 2 < 1
                tail = dx < -13 and abs(dy + 6) < (-13 - dx) * .9 and dx > -22
                wave = dy > 8 + 3 * math.sin(dx * .35)
                eye = math.hypot(dx - 9, dy + 8) < 1.4
                colour = (24, 40, 60) if eye else (244, 244, 238) if body or tail else (232, 240, 240) if wave and dy < 12 + 3 * math.sin(dx * .35) else (20, 96, 140)
                c.px[y * TEX + x] = shade(colour, c.rng.randint(-4, 4))
    return c


def kelp(b, x, z, y0, height, material, seed):
    """A strand of kelp: leaning blades stacked up from the sand."""
    rng = random.Random(seed)
    y, dx, dz = y0, 0.0, 0.0
    while y < y0 + height:
        h = rng.uniform(.25, .45)
        dx += rng.uniform(-.06, .06)
        dz += rng.uniform(-.06, .06)
        b.solid((x + dx - .05, y, z + dz - .14), (x + dx + .05, y + h, z + dz + .14), material)
        y += h * .9


def aquarium():
    """Akvario de Suda Haveno: the aquarium in the old harbour yard's market hall plot (44 x 28 m, 7.5 m
    to the eaves, front -Z). Sea-blue render under a slate roof, a white fish roundel on the raised
    front; a glazed entrance under a canopy, a plaza of setts down to the street. Inside, in the
    dark: Granda Oceano, the big tank across the back wall (a 32 m window); Haveno and Roka Bordo
    along the side walls; Malferma Maro, glass all round, in the middle of the hall. Sand, rocks,
    kelp and wrecks in each; a hood lamp over each and a plaque beside it; benches facing the big
    window; the ticket desk right of the door, the gift shelf behind it. Out back, the pump house
    and the sea-water pipe (the one that flushed the fish out)."""
    b = Builder()
    north_glass(b)
    rocks = rock_materials(b, 827)
    b.material("render", flat(HARBOUR_RENDERS["sea"], 5, 829), 2, 2)
    b.material("render_white", flat(HARBOUR_RENDERS["white"], 4, 830), 2, 2)
    b.material("trim", flat((236, 234, 226), 3), 1, 1)
    b.material("slate", slates(), 1.2, 1.2)
    b.material("inside", flat((24, 50, 66), 4), 2, 2)
    b.material("ceiling", flat((18, 30, 40), 3), 3, 3)
    b.material("floor", flat((44, 60, 72), 5, 831), 2, 2)
    b.material("setts", setts(), 1, 1)
    b.material("deep", deep_water(), 3, 3)
    b.material("sand", sea_sand(), 1.5, 1.5)
    b.material("kelp", flat((56, 120, 64), 12), 1, 1)
    b.material("kelp_red", flat((150, 70, 60), 10), 1, 1)
    b.material("frame", flat((30, 40, 48), 3), 1, 1)
    b.material("hood", flat((22, 42, 70), 3), 1, 1)
    b.material("lamp", flat((214, 240, 250), 1), 1, 1)
    b.material("plaque", flat((236, 230, 206), 3), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("iron", flat((34, 36, 38), 3), 1, 1)
    b.material("letter", flat((240, 226, 180), 2), 1, 1)
    b.material("fascia", flat((24, 52, 92), 3), 1, 1)
    b.material("roundel", aqua_sign(), 3.2, 3.2)
    b.material("door", flat((40, 60, 54), 4), 1, 1)
    b.material("tyre", flat((28, 28, 30), 2), 1, 1)
    b.material("rust", flat((132, 70, 40), 14), 1, 1)
    b.material("pipe", flat((96, 108, 112), 4), 1, 1)
    b.material("gift", checker((200, 70, 60), (60, 120, 180), 2, 833), .5, .5)
    b.material("leaf", flat((56, 112, 52), 10), 1, 1)
    b.material("pot", flat((176, 96, 60), 5), 1, 1)
    w, d, h, t = AQ_W, AQ_D, AQ_H, .3
    door_x = 1.6
    # The walls: the entrance and two big windows in front, a service door at the back.
    wall_with_openings(b, 'x', -d, (-w, w), h, t, [(-door_x, door_x, 0, 2.9), (-13.0, -5.0, 1.0, 3.4), (5.0, 13.0, 1.0, 3.4)], "render", "inside", -1)
    wall_with_openings(b, 'x', d, (-w, w), h, t, [(18.0, 19.4, 0, 2.3)], "render", "inside", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, [], "render", "inside", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, [], "render", "inside", +1)
    for x0, x1 in ((-w - .02, -door_x), (door_x, w + .02)):
        b.solid((x0, 0, -d - .02), (x1, .9, -d + .02), "render_white")                 # a white plinth band
    for a0, a1 in ((-13.0, -5.0), (5.0, 13.0)):
        window_box(b, 'x', -d, -1, a0, a1, 1.0, 3.4)
        for x in (a0 + 2.67, a0 + 5.33):
            b.solid((x - .05, 1.0, -d - .06), (x + .05, 3.4, -d), "trim")
    # The glazed doors stand open, folded back inside against the jambs (open hours: walk straight in).
    for s in (-1, 1):
        x0 = s * door_x
        b.box((min(x0, x0 - s * .06), 0, -d + t), (max(x0, x0 - s * .06), 2.9, -d + t + door_x), {'-x': "glass", '+x': "glass"})
        b.solid((min(x0, x0 - s * .1), 0, -d + t + door_x - .04), (max(x0, x0 - s * .1), 2.9, -d + t + door_x + .04), "trim")
    # The canopy over the door, and the fascia with the name in pale letters.
    b.solid((-4.0, 3.3, -d - 2.4), (4.0, 3.5, -d), "trim")
    for x in (-3.8, 3.6):
        b.solid((x, 0, -d - 2.3), (x + .2, 3.3, -d - 2.1), "iron")
    b.solid((-6.0, 4.0, -d - .25), (6.0, 5.2, -d), "fascia")
    rng = random.Random(835)
    x = -5.3
    while x < 5.2:
        lw = rng.choice((.3, .38, .46, .54))
        b.solid((x, 4.3, -d - .28), (x + lw, 4.9, -d - .25), "letter")
        x += lw + .16
    # The raised front over the door, the roundel on it.
    b.box((-6.5, h, -d - .02), (6.5, h + 3.6, -d + .6), {'-z': "render", '+z': "render", '-x': "render", '+x': "render"})
    b.solid((-6.7, h + 3.6, -d - .15), (6.7, h + 3.85, -d + .75), "trim")
    b.box((-1.6, h + .2, -d - .06), (1.6, h + 3.4, -d - .02), {'-z': "roundel"})
    # The roof: slate, its ridge along x; white eaves boards; a lantern of north lights along it.
    roof_x(b, "slate", "render", -w, w, -d, d, h, 3.2, .4)
    b.solid((-w - .4, h - .12, -d - .4), (w + .4, h + .05, -d), "trim")
    b.solid((-w - .4, h - .12, d), (w + .4, h + .05, d + .4), "trim")
    b.box((-w + t, h - .02, -d + t), (w - t, h, d - t), {'-y': "ceiling"})
    for x in range(-18, 19, 6):
        for z in (-8.0, -2.0):
            b.solid((x - .4, h - .3, z - .4), (x + .4, h - .22, z + .4), "lamp")       # dim downlights
    b.box((-w + t, 0, -d + t), (w - t, .06, d - t), {'+y': "floor"})
    # ---- The tanks.
    for i, (x0, x1, z0, z1, floor, top, glass) in enumerate(AQ_TANKS):
        b.box((x0, 0, z0), (x1, floor, z1), {'+y': "sand", '-x': "render_white", '+x': "render_white", '-z': "render_white", '+z': "render_white"})
        # The backdrop on every side that isn't glass.
        sides = {'-z': ('x', z0, +1), '+z': ('x', z1, -1), '-x': ('z', x0, +1), '+x': ('z', x1, -1)}
        for side, (axis, face, inward) in sides.items():
            if glass == 'all' or side == glass:
                continue
            if axis == 'x':
                b.box((x0, floor, face - (.05 if inward > 0 else 0)), (x1, top + .3, face + (.05 if inward < 0 else 0)),
                      {('+z' if inward > 0 else '-z'): "deep"})
            else:
                b.box((face - (.05 if inward > 0 else 0), floor, z0), (face + (.05 if inward < 0 else 0), top + .3, z1),
                      {('+x' if inward > 0 else '-x'): "deep"})
        # The glass's frame: a sill, a head and mullions (the panes themselves are the game's).
        faces = ('-z', '+z', '-x', '+x') if glass == 'all' else (glass,)
        for side in faces:
            if side in ('-z', '+z'):
                z = z0 if side == '-z' else z1
                b.solid((x0 - .08, floor - .1, z - .08), (x1 + .08, floor, z + .08), "frame")
                b.solid((x0 - .08, top, z - .08), (x1 + .08, top + .12, z + .08), "frame")
                n = max(1, round((x1 - x0) / 4))
                for k in range(n + 1):
                    x = x0 + (x1 - x0) * k / n
                    b.solid((x - .07, floor, z - .07), (x + .07, top, z + .07), "frame")
            else:
                x = x0 if side == '-x' else x1
                b.solid((x - .08, floor - .1, z0 - .08), (x + .08, floor, z1 + .08), "frame")
                b.solid((x - .08, top, z0 - .08), (x + .08, top + .12, z1 + .08), "frame")
                n = max(1, round((z1 - z0) / 4))
                for k in range(n + 1):
                    z = z0 + (z1 - z0) * k / n
                    b.solid((x - .07, floor, z - .07), (x + .07, top, z + .07), "frame")
        # The hood over the tank, a lamp strip under it.
        b.solid((x0 - .1, top + .12, z0 - .1), (x1 + .1, top + .7, z1 + .1), "hood")
        b.solid((x0 + .3, top + .1, z0 + .3), (x1 - .3, top + .12, z1 - .3), "lamp")
        # Rocks, kelp and what lies on the bottom.
        rng = random.Random(840 + i)
        area = (x1 - x0) * (z1 - z0)
        for k in range(int(area / 12) + 2):
            rx = rng.uniform(.4, 1.1) * (1.6 if i == 0 else 1)
            cx = rng.uniform(x0 + rx + .1, x1 - rx - .1)
            cz = rng.uniform(z0 + rx + .1, z1 - rx - .1)
            if glass == 'all' or (glass == '-z' and cz < z0 + 1.6) or (glass == '+x' and cx > x1 - 1.4) or (glass == '-x' and cx < x0 + 1.4):
                continue                                                      # (clear of the glass)
            ry = rx * rng.uniform(.6, 1.4) * (1.5 if i == 2 else 1)
            rock(b, rocks, cx, floor + ry * .85, cz, rx, ry, rx, 850 + i * 40 + k)                # (sitting on the sand)
        for k in range(int(area / 6) + 3):
            kx, kz = rng.uniform(x0 + .3, x1 - .3), rng.uniform(z0 + .3, z1 - .3)
            kelp(b, kx, kz, floor, rng.uniform(.8, (top - floor) * .85), "kelp" if rng.random() < .75 else "kelp_red", 900 + i * 50 + k)
        if i == 0:   # the big tank: a reef arch, and the bones of a rowing boat
            rock(b, rocks, -6.0, floor + 2.4, 11.5, 1.6, 2.8, 1.4, 990)
            rock(b, rocks, -2.0, floor + 2.6, 11.8, 1.5, 3.0, 1.3, 991)
            b.solid((-6.0, floor + 4.0, 10.9), (-2.0, floor + 4.6, 12.4), rocks[1])
            for k in range(6):
                b.solid((6.0 + k * .7, floor, 10.0), (6.1 + k * .7, floor + .9 - abs(k - 2.5) * .15, 11.6), "wood")
        if i == 1:   # the harbour: an old tyre, a lobster pot, a pile
            b.ring("tyre", -18.4, -4.0, .45, .45, floor, floor + .3, 12, True)
            b.solid((-20.6, floor, -7.4), (-19.8, floor + .6, -6.6), "rust")
            b.ring("wood", -20.8, 0.8, .25, .25, floor, top + .2, 8)
        if i == 3:   # the open sea: a bed of pale sand and one anchor
            b.solid((-.1, floor, -3.6), (.1, floor + 1.0, -3.4), "iron")
            b.solid((-.6, floor, -3.6), (.6, floor + .14, -3.4), "iron")
        # The plaque beside the glass, on a post.
        if glass == '-z':
            px, pz = x0 - .9, z0 - .6
        elif glass == '+x':
            px, pz = x1 + .6, z0 - .5
        elif glass == '-x':
            px, pz = x0 - .6, z0 - .5
        else:
            px, pz = x0 - .7, z0 - .7
        b.solid((px - .04, 0, pz - .04), (px + .04, 1.1, pz + .04), "iron")
        b.solid((px - .45, 1.0, pz - .05), (px + .45, 1.5, pz + .05), "plaque")
    # Benches facing the big window; the ticket desk; the gift shelf; plants by the door.
    for x in (-9.0, -2.5, 4.0, 10.5):
        b.solid((x - 1.4, .42, 1.0), (x + 1.4, .5, 1.5), "wood")
        for xx in (x - 1.2, x + 1.1):
            b.solid((xx, 0, 1.1), (xx + .1, .42, 1.4), "iron")
    x0, x1, z0, z1 = AQ_DESK
    b.solid((x0, 0, z0), (x1, 1.05, z1), "wood")
    b.solid((x0 - .05, 1.05, z0 - .1), (x1 + .05, 1.12, z1 + .05), "trim")
    b.solid((x0 + .6, 1.12, z0 + .1), (x0 + 1.1, 1.5, z0 + .5), "frame")           # the till
    for k in range(3):
        b.solid((w - t - .7, .4 + k * .55, -13.2), (w - t - .05, .46 + k * .55, -9.6), "wood")   # the gift shelf
        b.solid((w - t - .6, .46 + k * .55, -13.0), (w - t - .15, .7 + k * .55, -9.8), "gift")
    for x in (-door_x - 1.0, door_x + .4):
        b.ring("pot", x + .3, -d + .8, .35, .3, 0, .6, 10, True)
        b.ring("leaf", x + .3, -d + .8, .1, .45, .6, 1.4, 8, True)
    # ---- Out front: the plaza of setts down to the kerb, planters and a bench.
    b.box((-w, 0, -d - 12), (w, .04, -d), {'+y': "setts"})
    for x in (-14.0, 14.0):
        b.solid((x - 1.2, 0, -d - 7.0), (x + 1.2, .6, -d - 4.6), "render_white")
        b.solid((x - 1.05, .6, -d - 6.85), (x + 1.05, .7, -d - 4.75), "leaf")
    b.solid((-9.0, .42, -d - 6.0), (-6.0, .5, -d - 5.5), "wood")
    # ---- Out back: the pump house, and the sea-water pipe down into the ground.
    b.box((13.0, 0, d), (20.0, 3.2, d + 4.0), {'+x': "render_white", '-x': "render_white", '+z': "render_white"})
    roof_x(b, "slate", "render_white", 13.0, 20.0, d, d + 4.0, 3.2, 1.2, .25)
    b.box((15.6, 0, d + 4.0), (16.8, 2.1, d + 4.04), {'+z': "door"})
    b.ring("pipe", 11.0, d + 2.0, .3, .3, 0, 2.6, 12)
    b.solid((11.0, 2.3, d + 1.7), (13.0, 2.9, d + 2.3), "pipe")
    b.ring("rust", 11.0, d + 2.0, .42, .42, 0, .25, 12, True)                        # the valve that failed
    return b


def suda_home_garage():
    """Garaĝo ĉe la Maro: the double garage beside Domo ĉe la Maro on Suda Haveno's edge street (13 x 22 m
    outside, 5 m to the eaves) - room for a pickup and a boat on her trailer, nose to tail, and a car
    beside them. Sea-blue render like the house, under a slate gable roof (its ridge front to back),
    dark trim; a roller doorway in the front (-Z, 7 x 4 m: suda/home_garage_door.glb), a side door
    and a window; inside, a
    bench, shelves and hooks for the fishing gear. A concrete apron to the street, the keypad post."""
    b = Builder()
    north_glass(b)
    b.material("render", flat(HARBOUR_RENDERS["sea"], 5, 861), 2, 2)          # Domo ĉe la Maro's sea-blue,
    b.material("inside", flat((214, 210, 200), 4), 2, 2)
    b.material("trim", flat((34, 44, 58), 3), 1, 1)                             # and its dark trim
    b.material("slate", slates(), 1.2, 1.2)
    b.material("floor", flat((132, 132, 128), 6), 3, 3)
    b.material("slab", flat((156, 154, 148), 6), 3, 3)
    b.material("wood", wood(), 2, 2)
    b.material("steel", flat((84, 90, 96), 3), 2, 2)
    b.material("door", flat((40, 60, 54), 4), 1, 1)
    b.material("sign", flat((24, 52, 92), 2), 1, 1)
    b.material("ceiling", flat((180, 176, 168), 3), 3, 3)
    w, d, h, t = SUDA_GARAGE_W, SUDA_GARAGE_D, SUDA_GARAGE_H, .25
    dw, dh = SUDA_GARAGE_DOOR, SUDA_GARAGE_DOOR_H
    wall_with_openings(b, 'x', -d, (-w, w), h, t, [(-dw, dw, 0, dh)], "render", "inside", -1)
    wall_with_openings(b, 'x', d, (-w, w), h, t, [], "render", "inside", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, [(2.0, 3.0, 0, 2.2)], "render", "inside", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, [(-2.0, 0.0, 1.4, 2.6)], "render", "inside", +1)
    window_box(b, 'z', w, 1, -2.0, 0.0, 1.4, 2.6)
    b.box((-w - .02, 0, 2.0), (-w + .02, 2.2, 3.0), {'-x': "door", '+x': "door"})
    # The roof: a slate gable, its ridge front to back; the gables rendered.
    rise, over = 2.6, .3
    slope = math.hypot(w + over, rise)
    for side in (-1, 1):
        xe = side * (w + over)
        tiled(b, "slate", [(xe, h, -d - over), (xe, h, d + over), (0, h + rise, d + over), (0, h + rise, -d - over)][::(1 if side < 0 else -1)],
              (side * rise / slope, (w + over) / slope, 0))
        tiled(b, "ceiling", [(xe, h - .02, -d - over), (xe, h - .02, d + over), (0, h + rise - .02, d + over), (0, h + rise - .02, -d - over)][::(-1 if side < 0 else 1)],
              (-side * rise / slope, -(w + over) / slope, 0))
    for z, n in ((-d, -1), (d, 1)):
        tiled(b, "render", [(-w, h, z), (w, h, z), (0, h + rise, z)][::(1 if n > 0 else -1)], (0, 0, n))
    b.solid((-w - .3, h - .12, -d - .32), (w + .3, h + .02, -d), "trim")
    b.solid((-dw - .2, dh, -d - .35), (dw + .2, dh + .5, -d), "steel")                # the door's drum box
    b.solid((-dw - .15, 0, -d - .06), (-dw, dh, -d + t), "trim")
    b.solid((dw, 0, -d - .06), (dw + .15, dh, -d + t), "trim")
    b.box((-w + t, 0, -d + t), (w - t, .06, d - t), {'+y': "floor"})
    # Inside: a bench and a pegboard at the back, shelves, rod hooks along the wall.
    b.solid((-w + t + .1, 0, d - t - .8), (-w + t + 3.4, .95, d - t - .05), "wood")
    b.solid((-w + t + .1, 1.3, d - t - .05), (-w + t + 3.4, 2.4, d - t - .02), "steel")
    for k in range(3):
        b.solid((w - t - .55, .5 + k * .7, 3.0), (w - t - .05, .56 + k * .7, 6.5), "steel")
    for k in range(5):
        b.solid((-w + t + .02, 1.6, -4.0 + k * .5), (-w + t + .12, 1.68, -3.95 + k * .5), "steel")
    # Out front: the apron to the street, the keypad post, the house number board.
    b.box((-dw - 1.2, 0, -d - 11.5), (dw + 1.2, .05, -d), {'+y': "slab"})
    b.solid((dw + 1.0, 0, -d - 2.0), (dw + 1.2, 1.25, -d - 1.8), "steel")
    b.solid((dw + .9, 1.0, -d - 2.05), (dw + 1.3, 1.45, -d - 1.95), "sign")
    return b


def suda_home_garage_door():
    """Garaĝo ĉe la Maro's roller door, closed: dark slats across the doorway (7 x 4 m). Its
    origin is the doorway's foot at the middle; the game lowers it into place, or raises it."""
    b = Builder()
    b.material("slat", stripes((40, 52, 68), (30, 40, 54), 8, 871), 1, .4)   # dark, like the house's
    b.material("steel", flat((84, 90, 96), 3), 1, 1)
    dw, dh = SUDA_GARAGE_DOOR, SUDA_GARAGE_DOOR_H
    b.box((-dw, 0, -.08), (dw, dh, .06), {'-z': "slat", '+z': "slat", '-x': "steel", '+x': "steel", '+y': "steel"})
    b.solid((-dw, 0, -.1), (dw, .1, .08), "steel")
    return b


def trawler(hull):
    """A Suda Haveno trawler on her own (the boat of fishers_jetty: red boot-top, wheelhouse forward,
    gantry and net drum aft, outriggers raised), lying along z, centred on the origin with the
    waterline at y = 0."""
    b = Builder()
    for name, colour in (("hull_blue", (44, 84, 132)), ("hull_green", (48, 104, 72)), ("hull_red", (150, 40, 32)),
                         ("hull_yellow", (214, 168, 52))):
        b.material(name, flat(colour, 4), 3, 3)
    b.material("white", flat((228, 228, 222), 2), 3, 3)
    b.material("glass", flat((50, 70, 88), 2), 1, 1)
    b.material("steel", flat((96, 100, 106), 3), 1, 1)
    b.material("net", flat((70, 96, 88), 10), 1, 1)
    b.material("fishbox", flat((214, 110, 40), 4), 1, 1)
    fishing_boat(b, -2.1, -6.5, 0.0, 13.0, 4.2, hull)
    return b


def rowing_boats():
    """Two rowing boats tied up side by side (white and Verda green), oars shipped; waterline y = 0,
    each 4.6 m long along z."""
    b = Builder()
    b.material("white", flat((232, 230, 222), 3), 1, 1)
    b.material("green", flat((0, 120, 60), 4), 1, 1)
    b.material("red", flat((150, 40, 32), 3), 1, 1)
    b.material("wood", wood(), 1, 1)
    for x0, colour in ((-1.9, "white"), (.2, "green")):
        b.solid((x0, -.25, -2.3), (x0 + 1.6, 0.05, 2.3), "red")
        b.box((x0, .05, -2.3), (x0 + 1.6, .55, 2.3), {s: colour for s in ('+x', '-x', '+z', '-z')})
        b.solid((x0 + .2, .05, -2.0), (x0 + 1.4, .1, 2.0), "wood")
        b.solid((x0 + .35, .5, 2.3), (x0 + 1.25, .7, 2.7), colour)                # the bow
        for z in (-.8, .6):
            b.solid((x0 + .05, .35, z), (x0 + 1.55, .42, z + .25), "wood")         # thwarts
        b.solid((x0 + .3, .45, -1.9), (x0 + .38, .5, 1.8), "wood")                 # oars
        b.solid((x0 + 1.2, .45, -1.9), (x0 + 1.28, .5, 1.8), "wood")
    return b


def kit():
    pieces = []  # (relative path, builder, id, name, category, footprint w, d, h)
    def add(path, builder, ident, name, category, w, d, h):
        pieces.append((path, builder, ident, name, category, w, d, h))
    towers = [
        ("glass_dark_tower", "glass_dark", 24, 24, 20, 3, 14, "Bank Tower (dark glass, 20 floors)"),
        ("glass_blue_tower", "glass_blue", 22, 26, 16, 0, 0, "Office Tower (blue glass, 16 floors)"),
        ("stone_deco_tower", "stone", 26, 26, 14, 3, 9, "Art Deco Tower (stone, 14 floors)"),
        ("concrete_office", "concrete", 30, 22, 8, 0, 0, "Concrete Office (8 floors)"),
        ("brick_midrise", "brick", 24, 20, 7, 0, 0, "Brick Mid-rise (7 floors)"),
        ("stone_midrise", "stone", 20, 24, 6, 0, 0, "Stone Mid-rise (6 floors)"),
        ("glass_blue_midrise", "glass_blue", 28, 20, 9, 0, 0, "Glass Mid-rise (9 floors)"),
    ]
    for ident, style, w, d, floors, setback, at, name in towers:
        add(f"towers/{ident}.glb", tower(style, w, d, floors, setback, at), "city_" + ident, name, "Building", w, d, 4.5 + floors * FLOOR + 1)
    schemes = [
        ("red", (152, 64, 48), (226, 218, 198), (156, 36, 40)),
        ("brown", (112, 74, 54), (214, 204, 178), (40, 84, 64)),
        ("tan", (186, 158, 118), (120, 96, 72), (44, 64, 120)),
        ("cream", (220, 206, 170), (96, 104, 84), (164, 92, 40)),
        ("dark", (86, 58, 50), (196, 186, 160), (120, 30, 36)),
    ]
    seed = 100
    for color, brick_color, trim, awning in schemes:
        for width, storeys in ((12, 2), (18, 3), (12, 3)):
            if (color, width, storeys) in {("dark", 12, 3), ("cream", 12, 3)}:
                continue
            ident = f"main_street_{color}_{width}m_{storeys}st"
            seed += 1
            add(f"main_street/{ident}.glb", main_street(width, 20, storeys, brick_color, trim, awning if seed % 3 else None, seed),
                "city_" + ident, f"Main Street {color.title()} Brick {width} m, {storeys} storeys (enterable)", "Building", width, 20, storeys * FLOOR + .9)
    add("civic/police_hq.glb", police_hq(), "city_police_hq", "Policio headquarters (Art Deco, 3 storeys and a basement range, enterable)", "Building", 28, 32, 22.6)
    add("civic/police_garage.glb", police_garage(), "city_police_garage", "Policio garage (Art Deco, four bays, open)", "Building", 22, 21, 11.0)
    add("civic/police_station.glb", police_station(), "city_police_station", "Police Station (two storeys, enterable, open garage)", "Building", 20, 12, 9.4)
    add("civic/patrol_outpost.glb", patrol_outpost(), "city_patrol_outpost", "Ŝosea Patrolo outpost (modular, enterable, carport)", "Building", 14, 6, 3.8)
    add("civic/state_prison.glb", state_prison(), "city_state_prison", "Ŝtata Malliberejo - walled state prison: fence, towers, yard, laundry, mess hall, cell block", "Building", 95.5, 98.85, 13.7)
    add("civic/highway_gantry.glb", highway_gantry(), "city_highway_gantry", "Highway sign gantry (spans the highway)", "BuildingPart", 27, 2.4, 7.64)
    add("civic/smugglers_jetty.glb", smugglers_jetty(), "city_smugglers_jetty", "Jetty with a moored coaster and contraband crates", "BuildingPart", 18, 44, 19)
    # The marinas (world::marina::marinas; keep the numbers in step): Suda Haveno's with the boatyard.
    add("civic/marina_suda.glb", marina(2.5, 9.0, 4, 12.0, 7.2, 901, boatyard=True), "city_marina_suda",
        "Marina pontoon, 8 slips, kiosk and boatyard (Suda Haveno)", "BuildingPart", 28, 47, 9)
    add("civic/marina_luma.glb", marina(3.5, 12.0, 3, 12.0, 7.2, 911), "city_marina_luma",
        "Marina pontoon, 6 slips and kiosk (Porto Luma)", "BuildingPart", 28, 43, 10)
    add("civic/marina_strando.glb", marina(3.1, 10.0, 3, 7.0, 5.0, 921), "city_marina_strando",
        "Marina pontoon, 6 small slips and kiosk (Espera Strando)", "BuildingPart", 18, 34, 10)
    add("civic/fishers_jetty.glb", fishers_jetty(), "city_fishers_jetty", "Fishers' jetty with trawlers, fish boxes and a fish stall (deck level with a quay)", "BuildingPart", 18, 56, 19)
    add("civic/cargo_ship.glb", cargo_ship(), "city_cargo_ship", "Stella Maris - feeder container ship (moored)", "BuildingPart", 16, 96, 32)
    add("civic/quay_apron.glb", quay_apron(), "city_quay_apron", "Concrete quay apron with quay wall and crane rails", "BuildingPart", 60.5, 112, 14)
    add("civic/harbour_crane.glb", harbour_crane(), "city_harbour_crane", "Ship-to-shore container crane on quay rails", "BuildingPart", 58, 15, 42)
    add("civic/container_stack.glb", container_stack(), "city_container_stack", "Stacked shipping containers (40 ft)", "BuildingPart", 10.5, 37.5, 7.8)
    add("civic/cattle_gangway.glb", cattle_gangway(), "city_cattle_gangway", "Cattle gangway up a ship's side", "BuildingPart", 18, 2.6, 4.2)
    for team in range(len(BALL_TEAMS)):
        add(f"civic/ballpark_{team}.glb", ballpark(team), f"city_ballpark_{team}",
            f"Ballpark - La Verda Basballigo, club {team} colours (bleachers, dugouts, locker room)", "Building", 136, 140, 19.6)
    add("civic/parking_garage.glb", parking_garage(), "city_parking_garage", "Parkumejo Centra - multi-storey car park (drive up 4 levels), rooftop mansion for sale", "Building", 38.6, 32.6, 20.2)
    add("civic/home_garage.glb", home_garage(), "city_home_garage", "Garaĝo Okcidenta - private garage, 26 x 34 m (a rig and trailer fit)", "Building", 26.6, 53.6, 11.2)
    add("civic/home_garage_door.glb", home_garage_door(), "city_home_garage_door", "Garaĝo Okcidenta's roller door (closed)", "BuildingPart", 12, .24, 6.6)
    add("suda/aquarium.glb", aquarium(), "city_suda_aquarium", "Akvario de Suda Haveno - the aquarium (44 x 28 m, four tanks)", "Building", 44.8, 46, 11.4)
    add("suda/home_garage.glb", suda_home_garage(), "city_suda_home_garage", "Garaĝo ĉe la Maro - a house's double garage (pickup and boat trailer)", "Building", 13.6, 33.8, 7.6)
    add("suda/home_garage_door.glb", suda_home_garage_door(), "city_suda_home_garage_door", "Garaĝo ĉe la Maro's roller door (closed)", "BuildingPart", 7.0, .16, 4.0)
    # (world::boat_ramps: length, drop - keep in step.)
    for town, length, drop, seed in (("strando", 78.0, 2.74, 941), ("luma", 35.0, 5.33, 943), ("suda", 36.0, 6.67, 945), ("roka", 37.0, 4.60, 947)):
        add(f"civic/boat_ramp_{town}.glb", boat_ramp(length, drop, seed), f"city_boat_ramp_{town}",
            f"Lanĉejo - boat ramp and jetty ({town})", "BuildingPart", 2 * RAMP_HALF + 5.2, length + 10.3, drop + 5.2)
    add("civic/truck_depot.glb", truck_depot(), "city_truck_depot", "Verda Transporto - truck depot with office", "Building", 38, 31, 9)
    add("civic/gun_shop.glb", gun_shop(), "city_gun_shop", "Armilejo - gun shop (modular, enterable, flags and Armo the armadillo mascot on the roof)", "Building", 12.2, 9.2, 12.6)
    add("props/armo_plush.glb", armo_plush(), "city_armo_plush", "Armo plush - the Armilejo armadillo as a soft toy", "BuildingPart", 6.22, 3.61, 4.95)
    add("props/armo_shirt.glb", armo_shirt_folded(), "city_armo_shirt", "Armo shirt, folded", "BuildingPart", .32, .24, .06)
    add("civic/pizzeria_forecourt.glb", pizzeria_forecourt(), "city_pizzeria_forecourt", "Picolando - the front: sidewalk, walkway to the door, the delivery cars' lay-by", "Road", 17.2, 7.0, .77)
    add("civic/pizzeria.glb", pizzeria(), "city_pizzeria", "Picolando - pizzeria (modular, enterable, the giant pizza on the roof)", "Building", 12.2, 9.2, 8.8)
    add("civic/supermarket.glb", supermarket(), "city_supermarket", "Freŝa - supermarket (modular, enterable, loading bay, the apple on the roof)", "Building", 39.2, 36.2, 11.8)
    for style, name in (("popolko", "Verda Popolko 98.1"), ("kantrio", "Radio Sovaĝejo 102.5"), ("roko", "Espera Roko 105.9"), ("disko", "Luma Disko 94.3")):
        mast = RADIO_STYLES[style]["mast"]
        add(f"civic/radio_station_{style}.glb", radio_station(style), f"city_radio_station_{style}",
            f"Radio station - {name} (modular studio, transmitter mast)", "Building", 18, 13.4 if RADIO_STYLES[style]["porch"] else 11.2, mast + 4.35)
    add("civic/diesel_island.glb", diesel_island(), "city_diesel_island", "Marnafto truck diesel lane (DIZELO) - pump island under a high canopy", "BuildingPart", 4, 12, 8.6)
    add("civic/gas_station.glb", gas_station(), "city_gas_station", "Marnafto - filling station (modular, drive-in canopy, kiosk shop)", "Building", 24, 22, 6.2)
    add("civic/mechanic_shop.glb", mechanic_shop(), "city_mechanic_shop", "Meĥanikejo - mechanic's workshop (modular, two drive-in bays, office)", "Building", 18.1, 12.15, 5.0)
    add("civic/car_lot.glb", car_lot(), "city_car_lot", "Aŭtovendejo Verda - car lot with sales office and bunting", "Building", 36, 26.62, 6.4)
    add("civic/oil_rig.glb", oil_rig(), "city_oil_rig", "Platformo Marnafto - offshore oil rig", "BuildingPart", 59.5, 30.6, 79.2)
    add("civic/hospital.glb", hospital(), "city_hospital", "Hospitalo - hospital with ambulance bay", "Building", 46, 23, 12.7)
    add("civic/clinic.glb", clinic(), "city_clinic", "Kliniko - town clinic (two storeys, the ground floor enterable, drop-off canopy, roof cross)", "Building", 13.3, 14.31, 11.2)
    add("civic/church_baptist.glb", baptist_chapel(), "city_church_baptist", "Baptista Preĝejo - white clapboard chapel with a spire (enterable)", "Building", 10.7, 20.6, 17.9)
    add("civic/church_orthodox.glb", orthodox_church(), "city_church_orthodox", "Ortodoksa Preĝejo - Esperanto Orthodox church, onion domes (enterable)", "Building", 15.1, 18.9, 18.8)
    add("civic/parliament.glb", parliament(), "city_parliament", "Registaro de Verda - domed parliament (enterable hall)", "Building", 48, 33, 29.6)
    add("civic/town_hall.glb", town_hall(), "city_town_hall", "Urbodomo - county town hall with clock tower (enterable)", "Building", 23, 17, 17.0)
    add("towers/kristala_turo.glb", kristala_turo(), "city_kristala_turo", "Kristala Turo - glass skyscraper, lobby, elevator, penthouse for sale (enterable)", "Building", 36, 40, 118.7)
    add("towers/stela_turo.glb", stela_turo(), "city_stela_turo", "Stela Turo - art deco skyscraper, 17 floors, penthouse (enterable)", "Building", 30.6, 29.2, 86.2)
    for tone, stone in (("grey", (176, 172, 164)), ("buff", (204, 186, 146))):
        for k, side in enumerate(((186, 152, 108), (150, 84, 60))):
            add(f"north/three_flat_{tone}_{k + 1}.glb", three_flat(stone, side, (54, 70, 62) if k else (88, 46, 40), 300 + k + (10 if tone == "buff" else 0)),
                f"city_north_three_flat_{tone}_{k + 1}", f"Greystone three-flat ({tone} stone, stoop, back porches)", "Building", 7.8, 22.6, 12.15)
    for colour, brick_color, trim in (("red", (150, 64, 48), (222, 214, 194)), ("brown", (108, 72, 52), (214, 200, 170))):
        add(f"north/walkup_{colour}.glb", walkup(brick_color, trim, False, None, 320), f"city_north_walkup_{colour}",
            f"Brick walk-up, four storeys ({colour}, iron escape stairs, water tank)", "Building", 16.3, 19.14, 21.0)
        add(f"north/walkup_{colour}_shop.glb", walkup(brick_color, trim, True, None, 321), f"city_north_walkup_{colour}_shop",
            f"Brick walk-up with a corner store ({colour}, iron escape stairs, water tank)", "Building", 16.3, 19.14, 21.4)
        for kind in ("verda", "geometrio"):
            add(f"north/walkup_{colour}_mural_{kind}.glb", walkup(brick_color, trim, False, kind, 322), f"city_north_walkup_{colour}_mural_{kind}",
                f"Brick walk-up with a mural on its end wall ({colour}, {kind})", "Building", 16.3, 19.14, 21.0)
    for k, tone in enumerate(((86, 58, 50), (128, 60, 44))):
        add(f"north/corner_tavern_{k + 1}.glb", corner_tavern(tone, 330 + k), f"city_north_corner_tavern_{k + 1}",
            "Corner tavern (neon in the windows, blade sign, flat upstairs)", "Building", 12.3, 17.75, 7.9)
    for colour in BUNGALOW_COLOURS:
        add(f"north/bungalow_{colour}.glb", bungalow(colour, 660 + len(colour)), f"city_north_bungalow_{colour}",
            f"Garden quarter bungalow ({colour}) - a Chicago bungalow in Verda's colours (enterable)", "Building", 10.2, 18.2, 6.8)
    add("north/castle_house.glb", castle_house(), "city_north_castle_house",
        "Kastela Domo - a little stone castle of a house: turret, tower, balcony, terrace (enterable)", "Building", 13.15, 16.08, 11.95)
    add("north/domaro.glb", domaro(), "city_north_domaro",
        "Domaro - Verda's housing project: panel block over a brick ground floor, loggias, island mosaic (enterable)", "Building", 37.2, 19.19, 18.55)
    # Verdan architecture: the island house and the arcaded housing block.
    for colour in INSULA_COLOURS:
        add(f"verdan/insula_domo_{colour}.glb", insula_domo(colour, 790 + len(colour)), f"city_verdan_insula_domo_{colour}",
            f"Insula Domo ({colour}) - Verdan island house: loggia of arches, star tiles, green shutters, belvedere (enterable)", "Building", 12.4, 13.65, 10.1)
    # La Ringo, the ring road's bar and grills: lime render at Okcidento (the brotherhood's), a
    # warm sand at Oriento.
    add("civic/la_ringo_okcidento.glb", la_ringo((236, 226, 196), 1301), "city_la_ringo_okcidento",
        "La Ringo Okcidento - Verdan Art Deco bar and grill, forecourt and terrace (enterable)", "Building", 34.8, 24.8, 13.9)
    add("civic/la_ringo_oriento.glb", la_ringo((226, 196, 160), 1311), "city_la_ringo_oriento",
        "La Ringo Oriento - Verdan Art Deco bar and grill, forecourt and terrace (enterable)", "Building", 34.8, 24.8, 13.9)
    for scheme in ARKADA_SCHEMES:
        add(f"verdan/arkada_bloko_{scheme}.glb", arkada_bloko(scheme, 800 + ord(scheme)), f"city_verdan_arkada_bloko_{scheme}",
            f"Arkada Bloko ({scheme}) - Verdan housing block: arcade, terraces, balconies, green roof, belvederes (enterable)", "Building", 31.5, 15.45, 20.6)
    # Haveno de Suda: Suda Haveno's harbour (VerdaWorldKit suda_harbour).
    for tag, renders, awnings, pub, seed in (
            ("a", ("ochre", "sea", "cream", "rose"), ((40, 92, 150), None, (176, 52, 40), None), -1, 831),
            ("b", ("sage", "white", "apricot", "slate"), (None, (0, 120, 60), None, (40, 92, 150)), 2, 833),
            ("c", ("white", "rose", "sage", "sea"), ((176, 52, 40), None, (210, 150, 40), None), -1, 835)):
        add(f"suda/harbour_row_{tag}.glb", harbour_row(seed, renders, awnings, pub), f"city_suda_harbour_row_{tag}",
            f"Kajstrato terrace {tag.upper()} - four harbour houses, shops below and flats above ({', '.join(renders)})", "Building", 24.6, 10.95, 14.5)
    add("suda/fish_market.glb", fish_market(), "city_suda_fish_market",
        "Fiŝmerkato - the harbour's open fish market hall: iron columns, zinc roof, ice counters", "Building", 24.8, 12.0, 8.25)
    add("suda/fishing_quay.glb", fishing_quay(), "city_suda_fishing_quay",
        "Kajo de Suda - stone fishing quay, 240 x 46 m: setts, coping, bollards, nets, pots", "BuildingPart", 240, 46.42, 14.42)
    add("suda/breakwater.glb", breakwater(), "city_suda_breakwater",
        "Breakwater - an L of dressed stone with a parapet and rocks, out to the lighthouse", "BuildingPart", 76.33, 103.23, 20.2)
    add("suda/lighthouse.glb", lighthouse(), "city_suda_lighthouse",
        "Suda Lumturo - red and white banded lighthouse with a gallery and a lit lantern", "Building", 9.8, 9.8, 31.2)
    for hull in ("blue", "green", "yellow"):
        add(f"suda/trawler_{hull}.glb", trawler(f"hull_{hull}"), f"city_suda_trawler_{hull}",
            f"Trawler ({hull} hull) - a harbour fishing boat, waterline at the origin", "BuildingPart", 4.4, 14.2, 9.7)
    add("suda/rowing_boats.glb", rowing_boats(), "city_suda_rowing_boats", "Two rowing boats tied up together", "BuildingPart", 3.7, 5.0, .95)
    add("ground/garden_plaza.glb", garden_plaza(), "city_ground_garden_plaza", "Garden quarter plaza - lawn, fountain, flower beds, benches", "BuildingPart", 27, 27, 3.6)
    add("ground/linear_park.glb", linear_park(92.0), "city_ground_linear_park", "Linear park strip - walk, flower beds, benches, hedge (92 x 18 m)", "BuildingPart", 92, 18, 1.0)
    add("ground/garden_walk.glb", garden_walk(), "city_ground_garden_walk", "Paved front walk with kerbs (92 x 3 m)", "BuildingPart", 92, 3, .12)
    add("north/l_deck.glb", l_deck(), "city_north_l_deck", "The L - elevated railway deck, 20 m (two tracks)", "BuildingPart", 7.6, 20, 7.1)
    add("north/l_deck_4.glb", l_deck(4.4), "city_north_l_deck_4", "The L - elevated railway deck, 4.4 m (round a curve)", "BuildingPart", 7.6, 4.4, 1.7)
    add("north/l_bent_wide.glb", l_bent_wide(), "city_north_l_bent_wide", "The L - wide bent (posts either side of a street)", "BuildingPart", 13.2, 1.0, 5.4)
    add("north/l_car.glb", l_car(), "city_north_l_car", "The L - one car", "BuildingPart", 2.85, 14.7, 3.8)
    add("north/l_bent.glb", l_bent(), "city_north_l_bent", "The L - steel bent (columns and cap girder)", "BuildingPart", 7.6, 1, 5.4)
    add("north/l_station.glb", l_station(), "city_north_l_station", "The L - station: side platforms, canopies, stairs", "BuildingPart", 16.6, 40, 11.1)
    add("north/l_train.glb", l_train(), "city_north_l_train", "The L - two-car train", "BuildingPart", 2.85, 30, 3.8)
    add("ground/alley_block_68.glb", alley_block(), "city_alley_block_68", "Sidewalk Block 68 m with an alley", "BuildingPart", 68, 68, .15)
    add("country/log_cabin.glb", log_cabin(), "city_country_log_cabin", "Log cabin with a porch and a stone chimney (enterable)", "Building", 8.4, 9.1, 5.4)
    add("country/log_cabin_dark.glb", log_cabin(402), "city_country_log_cabin_dark", "Log cabin, weathered (enterable)", "Building", 8.4, 9.1, 5.4)
    for tone, paint in (("cream", (236, 226, 196)), ("blue", (176, 196, 210)), ("grey", (196, 196, 190))):
        add(f"country/farmhouse_{tone}.glb", farmhouse(paint, 411 + len(tone)), f"city_country_farmhouse_{tone}",
            f"Weatherboard farmhouse ({tone}, porch, enterable)", "Building", 10.04, 11.52, 6.6)
    add("country/general_store.glb", general_store(), "city_country_general_store", "Country general store, false front and porch (enterable)", "Building", 10.74, 16.37, 6.6)
    add("country/mechanic_shed.glb", mechanic_shed(), "city_country_mechanic_shed", "Mechanic's steel shed, drive-in door", "Building", 12.64, 10.64, 5.32)
    add("country/workshop_shed.glb", mechanic_shed((120, 92, 70), (168, 90, 40), 432), "city_country_workshop_shed", "Rusty workshop shed, drive-in door", "Building", 12.64, 10.64, 5.32)
    add("country/generator.glb", generator(), "city_country_generator", "Generator on a skid", "BuildingPart", 1.0, .7, .7)
    add("country/deer_stand.glb", deer_stand(), "city_country_deer_stand", "Deer stand (box blind on legs, ladder)", "BuildingPart", 2.0, 2.95, 5.0)
    add("country/boat_trailer.glb", boat_trailer(), "city_country_boat_trailer", "Aluminium fishing boat on its trailer", "BuildingPart", 1.7, 5.6, 1.6)
    add("country/woodpile.glb", woodpile(), "city_country_woodpile", "Covered woodpile", "BuildingPart", 3.8, 1.6, 2.0)
    add("country/outhouse.glb", outhouse(), "city_country_outhouse", "Outhouse", "BuildingPart", 1.5, 1.6, 2.4)
    add("country/mailbox.glb", mailbox(), "city_country_mailbox", "Rural mailbox on a post", "BuildingPart", .3, .5, 1.4)
    add("civic/arrival_hall.glb", arrival_hall(), "city_arrival_hall", "Alvenejo - the port's arrival hall (glazed, doors at both ends, enterable)", "Building", 10.6, 19.4, 4.55)
    add("civic/ship_brow.glb", ship_brow(), "city_ship_brow", "Ship's brow - a passenger gangway down to the quay", "BuildingPart", 8.0, 1.5, 3.0)
    add("civic/port_gantry.glb", port_gate(), "city_port_gantry", "Port gate - sign gantry, gatehouse, raised barrier", "BuildingPart", 23.5, 4.4, 7.6)
    add("civic/waiting_shelter.glb", waiting_shelter(), "city_waiting_shelter", "Waiting shelter (bench, canopy, glazed back)", "BuildingPart", 5.2, 2.0, 2.6)
    add("ground/crosswalk_14.glb", crosswalk_strip(), "city_crosswalk_14", "Zebra crossing across a 14 m road", "Road", 14, 3.5, .03)
    add("ground/pickup_bay.glb", pickup_bay(), "city_pickup_bay", "Pick-up bay (painted)", "Road", 16, 6, .02)
    for ident, w, d, what in (("clinic", 14, 18.2, "a clinic"), ("gun_shop", 13.2, 13.5, "an Armilejo"), ("pizzeria", 13.2, 11.2, "a Picolando")):
        add(f"ground/lot_{ident}.glb", paved_lot(w, d), f"city_lot_{ident}", f"Paved lot for {what} ({w:g} x {d:g} m)", "BuildingPart", w, d, .15)
    add("ground/sidewalk_block_68.glb", pad(68, "sidewalk"), "city_sidewalk_block_68", "Sidewalk Block 68 m", "BuildingPart", 68, 68, .15)
    for length in (8, 4):
        add(f"ground/sidewalk_strip_{length}.glb", sidewalk_strip(length), f"city_sidewalk_strip_{length}",
            f"Sidewalk strip {length} x 2.5 m (town pavements)", "BuildingPart", length, 2.5, .15)
    add("ground/courthouse_square_68.glb", pad(68, "park"), "city_courthouse_square_68", "Courthouse Square Park 68 m", "BuildingPart", 68, 68, 4.6)
    add("ground/parking_lot_68.glb", pad(68, "parking"), "city_parking_lot_68", "Parking Lot 68 m", "BuildingPart", 68, 68, .15)
    add("ground/truck_park.glb", truck_park(), "city_truck_park", "Truck Park - 18 drive-in rig bays (84 x 32 m)", "BuildingPart", 84, 32, .16)
    for width in (12, 16):
        add(f"ground/street_markings_{width}.glb", street_markings(width), f"city_street_markings_{width}",
            f"Crosswalks and lane markings for {width} m street", "Road", width - 1.5, 66, .01)
    add("ground/intersection_12.glb", intersection(12), "city_intersection_12", "Street Intersection 12 m (crosswalks)", "Road", 12, 12, .1)
    add("ground/intersection_16.glb", intersection(16), "city_intersection_16", "Street Intersection 16 m (crosswalks)", "Road", 16, 16, .1)
    # The north beach (Espera Strando) and Altverdo's backroads.
    for tone, colour, seed in (("red", (214, 54, 48), 701), ("blue", (40, 104, 186), 702), ("yellow", (236, 190, 40), 703), ("green", (46, 150, 96), 704)):
        add(f"beach/umbrella_{tone}.glb", beach_umbrella(colour, seed), f"city_beach_umbrella_{tone}", f"Beach umbrella ({tone} stripes)", "BuildingPart", 2.4, 2.4, 2.35)
        add(f"beach/lounger_{tone}.glb", lounger(colour, seed), f"city_beach_lounger_{tone}", f"Sun lounger ({tone})", "BuildingPart", .7, 1.95, .8)
        add(f"beach/hut_{tone}.glb", beach_hut(colour, seed + 10), f"city_beach_hut_{tone}", f"Beach hut ({tone} stripes)", "BuildingPart", 2.6, 2.8, 3.2)
    for name, (w, h, d, seed) in {"cliff_face_a": (16, 16, 6, 900), "cliff_face_b": (22, 22, 7, 910), "cliff_ledge": (12, 10, 5, 920)}.items():
        add(f"nature/{name}.glb", cliff_face(w, h, d, seed), f"city_nature_{name}", f"Rock face ({w} m wide, {h} m high; its front to -Z)", "Nature", w, d + 4, h)
    for name, (size, seed) in {"boulder_a": (2.6, 930), "boulder_b": (4.2, 940)}.items():
        add(f"nature/{name}.glb", boulder(size, seed), f"city_nature_{name}", f"Boulder ({size} m)", "Nature", size * 1.1, size, size * .9)
    add("beach/lifeguard_tower.glb", lifeguard_tower(), "city_beach_lifeguard_tower", "Lifeguard tower (hut on stilts, ramp)", "BuildingPart", 3.9, 7.4, 5.6)
    add("beach/ice_cream_kiosk.glb", ice_cream_kiosk(), "city_beach_ice_cream_kiosk", "Glaciaĵejo - ice-cream kiosk", "BuildingPart", 4.4, 4.4, 4.3)
    add("beach/volleyball_net.glb", volleyball_net(), "city_beach_volleyball_net", "Beach volleyball net", "BuildingPart", 9.6, .1, 2.55)
    add("beach/fishing_pier.glb", fishing_pier(), "city_beach_fishing_pier", "Fishing pier (90 m, on piles)", "BuildingPart", 3.0, 90.0, 8.6)
    add("beach/strando_pier.glb", strando_pier(gap=(162.4, 165.6)), "city_beach_strando_pier", "Espera Strando pier (200 m, head and shelter)", "BuildingPart", 20.0, 200.0, 15.8)
    add("beach/coin_viewer.glb", coin_viewer(), "city_beach_coin_viewer", "Coin-operated viewer", "BuildingPart", .4, .66, 1.42)
    add("beach/picnic_table.glb", picnic_table(), "city_beach_picnic_table", "Picnic table", "BuildingPart", 1.8, 1.6, .78)
    add("country/borda_vojo_sign.glb", borda_vojo_sign(), "city_country_borda_vojo_sign", "Borda Vojo - the west coast road's painted welcome sign", "BuildingPart", 3.0, .3, 3.05)
    return pieces


def catalog_header(pieces):
    lines = [
        "#pragma once",
        "// Generated by tools/generate_city_kit.py - do not edit.",
        "#include \"outland/creator/CreatorAssetRegistry.hpp\"",
        "namespace outland::creator {",
        "inline void register_city_assets(CreatorAssetRegistry& registry) {",
    ]
    for path, _, ident, name, category, w, d, h in pieces:
        lines.append(f"    (void)registry.add({{.id = \"{ident}\", .name = \"{name}\", .category = CreatorAssetCategory::{category},")
        lines.append(f"        .model_path = \"assets/verda/city/{path}\", .thumbnail_path = \"\", .footprint = {{{float(w):.2f}F, {float(d):.2f}F, {float(h):.2f}F}},")
        lines.append("        .placement = {}, .default_scale = 1, .tags = {\"verda\", \"city\", \"downtown\"}});")
    lines += ["}", "}  // namespace outland::creator", ""]
    return "\n".join(lines).encode()


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="fail if committed kit files are stale")
    args = parser.parse_args()
    pieces = kit()
    outputs = {OUT / path: builder.glb(Path(path).stem) for path, builder, *_ in pieces}
    outputs[CATALOG] = catalog_header(pieces)
    stale = [p for p, data in outputs.items() if not p.exists() or p.read_bytes() != data]
    if args.check:
        for p in stale:
            print(f"stale: {p.relative_to(ROOT)}", file=sys.stderr)
        return 1 if stale else 0
    for p, data in outputs.items():
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    print(f"wrote {len(outputs) - 1} city kit models and {CATALOG.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
