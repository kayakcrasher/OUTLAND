"""Build the back porch of the Verdan island house (Insula Domo): BUG-058, the back door hung over the plinth.

A tiled terrace at the house's floor level (0.65 m: the 0.45 m plinth and its 0.2 m slab) outside the back door, three
steps down to the garden, a low rendered parapet each side with a pot of geraniums, the band of green star tiles along
its face, and a green awning over the door. One primitive on one 256 px atlas (a draw call), original geometry and
painting; the GLB writer is generate_city_kit.Builder's. It is placed at load behind every Insula Domo
(include/outland/world/verdan_porch/Porch.hpp), so the house models, the map and the lots are untouched.

Its own frame: x across the door (centred on it), +z away from the house (z = 0 is the house's back wall), y up from the
garden. Run from the repository root:

    python3 tools/verdan_porch.py           # write assets/verdan-porch/back_porch.glb
    python3 tools/verdan_porch.py --check   # fail if the committed model is stale
"""
from io import BytesIO
from math import sqrt
from pathlib import Path
import sys

from PIL import Image, ImageDraw
sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_city_kit import Builder

OUT = Path("assets/verdan-porch")
FLOOR = 0.65            # the house's floor: the back door's sill
HALF = 1.4              # the terrace, across the door
DEEP = 1.5              # the terrace, out from the wall
STEP_RISE = FLOOR / 3   # three steps down
STEP_RUN = 0.32


class Atlas:
    """256 x 256, 32 px swatches with a 2 px gutter: the Verdan palette (docs/verdan-style.md)."""
    def __init__(self):
        self.image = Image.new("RGB", (256, 256), (0, 0, 0))
        self.pen = ImageDraw.Draw(self.image)
        self.tiles = {}
        colours = {"render": "f4eddb", "render_shade": "dcd3bf", "stone": "cec4b0", "terracotta": "b05c3c",
                   "tile_dark": "8f4a30", "green": "00964a", "awning": "11544d", "leaf": "3c7838", "bloom": "d63c46",
                   "pot": "a85a3a"}
        for n, (name, hexa) in enumerate(colours.items()):
            self.swatch(name, 32 * (n % 8), 32 * (n // 8), hexa)
        self.kaheloj(32 * (len(colours) % 8), 32 * (len(colours) // 8))
        self.floor_tiles(32 * ((len(colours) + 1) % 8), 32 * ((len(colours) + 1) // 8))

    def swatch(self, name, x, y, hexa):
        c = tuple(bytes.fromhex(hexa))
        self.pen.rectangle((x, y, x + 31, y + 31), fill=c)
        self.tiles[name] = (x, y)

    def kaheloj(self, x, y):
        # Green-and-cream star tiles (the band round the house's foot).
        cream, green = (240, 232, 210), (0, 150, 74)
        self.pen.rectangle((x, y, x + 31, y + 31), fill=cream)
        for cx in (x + 8, x + 24):
            for cy in (y + 8, y + 24):
                self.pen.polygon([(cx, cy - 6), (cx + 2, cy - 2), (cx + 6, cy), (cx + 2, cy + 2), (cx, cy + 6),
                                  (cx - 2, cy + 2), (cx - 6, cy), (cx - 2, cy - 2)], fill=green)
        self.tiles["kaheloj"] = (x, y)

    def floor_tiles(self, x, y):
        # Terracotta floor tiles, laid in a grid.
        self.pen.rectangle((x, y, x + 31, y + 31), fill=(176, 92, 60))
        for k in range(0, 32, 8):
            self.pen.line((x + k, y, x + k, y + 31), fill=(150, 78, 50))
            self.pen.line((x, y + k, x + 31, y + k), fill=(150, 78, 50))
        self.tiles["floor"] = (x, y)

    def uv(self, name, s, t):
        x, y = self.tiles[name]
        return ((x + 2.5 + 27 * s) / 256, (y + 2.5 + 27 * t) / 256)

    def encode(self):
        f = BytesIO()
        self.image.save(f, format="PNG", optimize=False)
        return f.getvalue()


ATLAS = Atlas()


class Porch(Builder):
    def __init__(self):
        super().__init__()
        self.material("porch", ATLAS)
        self.pos, self.norm, self.uv, self.idx = self.prims["porch"] = ([], [], [], [])

    def face(self, mat, points, normal):
        a, b, c = points[:3]
        x, y, z = [j - i for i, j in zip(a, b)]
        u, v, w = [j - i for i, j in zip(a, c)]
        n = (y * w - z * v, z * u - x * w, x * v - y * u)
        size = sqrt(sum(q * q for q in n))
        sign = sum(q * r for q, r in zip(n, normal))
        assert abs(sign) > 1e-9, (points, normal)
        n = tuple(q / size * (1 if sign > 0 else -1) for q in n)
        i = len(self.pos)
        for p, (s, t) in zip(points, [(0, 1), (1, 1), (1, 0), (0, 0)]):
            self.pos.append(p)
            self.norm.append(n)
            self.uv.append(ATLAS.uv(mat, s, t))
        for j in range(1, len(points) - 1):
            self.idx.extend([i, i + j, i + j + 1] if sign > 0 else [i, i + j + 1, i + j])

    def block(self, mat, x, X, y, Y, z, Z, top=None, front=None, skip=""):
        if y <= 0.001:
            skip += "d"
        for key, vertices, n in (
                ("f", [(x, y, z), (X, y, z), (X, Y, z), (x, Y, z)], (0, 0, -1)),
                ("b", [(X, y, Z), (x, y, Z), (x, Y, Z), (X, Y, Z)], (0, 0, 1)),
                ("l", [(x, y, Z), (x, y, z), (x, Y, z), (x, Y, Z)], (-1, 0, 0)),
                ("r", [(X, y, z), (X, y, Z), (X, Y, Z), (X, Y, z)], (1, 0, 0)),
                ("t", [(x, Y, z), (X, Y, z), (X, Y, Z), (x, Y, Z)], (0, 1, 0)),
                ("d", [(x, y, Z), (X, y, Z), (X, y, z), (x, y, z)], (0, -1, 0))):
            if key in skip:
                continue
            m = top if key == "t" and top else front if key == "b" and front else mat
            self.face(m, vertices, n)

    def build(self):
        # The terrace: tiled on top, star tiles on its face, stone at its sides; against the wall (z = 0), so no back face.
        self.block("stone", -HALF, HALF, 0, FLOOR, 0, DEEP, top="floor", front="kaheloj", skip="f")
        # Two steps down the middle (the terrace is the third rise), each a little narrower.
        for k in range(2):
            y = FLOOR - STEP_RISE * (k + 1)
            w = 0.9 - 0.05 * k
            self.block("stone", -w, w, 0, y, DEEP + STEP_RUN * k, DEEP + STEP_RUN * (k + 1), top="terracotta", skip="f")
        # A low rendered parapet each side, a coping of stone, a pot of geraniums at its outer end.
        for side in (-1, 1):
            x0, x1 = (side * HALF - 0.16, side * HALF) if side > 0 else (side * HALF, side * HALF + 0.16)
            self.block("render", x0, x1, FLOOR, FLOOR + 0.5, 0, DEEP, top="stone", front="render_shade", skip="f")
            px = side * (HALF - 0.5)
            self.block("pot", px - 0.18, px + 0.18, FLOOR, FLOOR + 0.34, DEEP - 0.45, DEEP - 0.1, top="leaf")
            self.block("leaf", px - 0.24, px + 0.24, FLOOR + 0.34, FLOOR + 0.62, DEEP - 0.5, DEEP - 0.05, top="bloom")
        # The awning over the door (at 2.55 m, the door is 1.6-2.6 m on the house's x): green, sloping out, on two brackets.
        a0, a1 = FLOOR + 2.55, FLOOR + 2.3
        pts = [(-0.75, a0, 0.0), (0.75, a0, 0.0), (0.75, a1, 0.95), (-0.75, a1, 0.95)]
        self.face("awning", pts, (0, 1, 0.25))
        self.face("awning", list(reversed(pts)), (0, -1, -0.25))
        self.face("awning", [(-0.75, a1 - 0.18, 0.95), (0.75, a1 - 0.18, 0.95), (0.75, a1, 0.95), (-0.75, a1, 0.95)], (0, 0, 1))
        for x in (-0.7, 0.65):
            self.block("green", x, x + 0.05, a1 - 0.35, a0 - 0.02, 0.0, 0.6, skip="f")
        return self.glb("verdan_back_porch")


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    porch = Porch()
    data = porch.build()
    lo = [min(p[i] for p in porch.pos) for i in range(3)]
    hi = [max(p[i] for p in porch.pos) for i in range(3)]
    print(f"back_porch {len(porch.idx) // 3} triangles  x {lo[0]:.2f}..{hi[0]:.2f}  y {lo[1]:.2f}..{hi[1]:.2f}  z {lo[2]:.2f}..{hi[2]:.2f}  {len(data)} bytes")
    path = OUT / "back_porch.glb"
    if "--check" in sys.argv:
        if not path.exists() or path.read_bytes() != data:
            sys.exit("Stale model: " + str(path))
    else:
        path.write_bytes(data)
