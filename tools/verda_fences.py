"""Build OUTLAND's own fences: one primitive each, one shared 256 px atlas, same sizes as the models they replace.

The fences they replace (docs/asset-replacement.md, backlog items 1 and 2):
  chainlink           <- industrial/shacks/Chainlink Fence.glb                     2.46 x 2.50 x 0.12 m (2 draws)
  railing             <- urban Fences/metal_fence/metalfence_one_side_topbar.glb   2.70 x 1.67 x 0.04 m (2 draws)
  picket_left/right   <- urban white_picket_fence_closed_left/right.glb            2.39 x 1.37 x 0.26 m
  wooden_closed/open/broken <- urban Fences/low_wooden_fence/wooden_fence_*.glb    2.21/2.12/2.11 x 1.20/1.20/1.28 m

Each model is built centred on its footprint with its bottom at y = 0 (the game's model cache centres every model
that way), long side along x, at exactly the size of the model it replaces. Original geometry and painting; the
GLB writer is generate_city_kit.Builder's. Run from the repository root:

    python3 tools/verda_fences.py           # write assets/fences/*.glb
    python3 tools/verda_fences.py --check   # fail if a committed model is stale
"""
from io import BytesIO
from math import sqrt
from pathlib import Path
import sys

from PIL import Image, ImageDraw
sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_city_kit import Builder

OUT = Path("assets/fences")

# The size each must have (x, y, z), measured through the game's own loader (MeshCollisionLibrary).
SIZES = {
    "chainlink": (2.460, 2.500, 0.120),
    "railing": (2.696, 1.667, 0.040),
    "picket_left": (2.388, 1.366, 0.262),
    "picket_right": (2.390, 1.366, 0.262),
    "wooden_closed": (2.212, 1.199, 0.200),
    "wooden_open": (2.118, 1.199, 0.190),
    "wooden_broken": (2.106, 1.275, 0.292),
}


class Atlas:
    """256 x 256 RGBA: the chain-link mesh (128 px, see-through between the wires) and 32 px swatches."""
    SWATCH = 32

    def __init__(self):
        self.image = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
        self.pen = ImageDraw.Draw(self.image)
        self.tiles = {}
        self.mesh()
        colours = {
            "galv": "a4abad", "galv_dark": "7d8588", "iron": "1d4a3f", "iron_dark": "14362e", "gold": "d9a441",
            "paint": "f2ede0", "paint_shade": "d8d1bf", "wood": "9a6b43", "wood_dark": "6f4b2f", "wood_grey": "8c8072",
            "concrete": "9b978d",
        }
        for n, (name, hexa) in enumerate(colours.items()):
            x, y = 128 + 32 * (n % 4), 32 * (n // 4)
            if y >= 128:
                x, y = 32 * (n % 8), 128 + 32 * ((n - 12) // 8)
            self.swatch(name, x, y, hexa)

    def mesh(self):
        # Diamond wire on clear: 24 diamonds across the swatch, galvanised grey with a darker underside.
        self.tiles["mesh"] = (0, 0, 128)
        wire, shade = (176, 183, 186, 255), (120, 128, 131, 255)
        for k in range(-24, 49):
            a = k * 128 / 24
            self.pen.line((a, 0, a + 128, 128), fill=wire, width=1)
            self.pen.line((a + 128, 0, a, 128), fill=shade, width=1)

    def swatch(self, name, x, y, hexa):
        c = tuple(bytes.fromhex(hexa)) + (255,)
        self.pen.rectangle((x, y, x + 31, y + 31), fill=c)
        # A little grain so the nearest-filtered texture isn't flat.
        dark = tuple(max(0, v - 14) for v in c[:3]) + (255,)
        for i in range(4, 32, 7):
            self.pen.line((x + 1, y + i, x + 30, y + i + 1), fill=dark)
        self.tiles[name] = (x, y, 32)

    def uv(self, name, s, t):
        x, y, size = self.tiles[name]
        inset = 0.5 if name == "mesh" else 2.5
        span = size - 2 * inset
        return ((x + inset + span * s) / 256, (y + inset + span * t) / 256)

    def encode(self):
        f = BytesIO()
        self.image.save(f, format="PNG", optimize=False)
        return f.getvalue()


ATLAS = Atlas()


class Fence(Builder):
    def __init__(self, name):
        super().__init__()
        self.name = name
        self.material("fence", ATLAS)
        self.pos, self.norm, self.uv, self.idx = self.prims["fence"] = ([], [], [], [])

    def face(self, mat, points, normal, uv=None):
        a, b, c = points[:3]
        x, y, z = [j - i for i, j in zip(a, b)]
        u, v, w = [j - i for i, j in zip(a, c)]
        n = (y * w - z * v, z * u - x * w, x * v - y * u)
        size = sqrt(sum(q * q for q in n))
        sign = sum(q * r for q, r in zip(n, normal))
        assert abs(sign) > 1e-9, (points, normal)
        n = tuple(q / size * (1 if sign > 0 else -1) for q in n)
        i = len(self.pos)
        uv = uv or [(0, 1), (1, 1), (1, 0), (0, 0)][:len(points)] + [(0.5, 0)] * max(0, len(points) - 4)
        for p, (s, t) in zip(points, uv):
            self.pos.append(p)
            self.norm.append(n)
            self.uv.append(ATLAS.uv(mat, s, t))
        for j in range(1, len(points) - 1):
            self.idx.extend([i, i + j, i + j + 1] if sign > 0 else [i, i + j + 1, i + j])

    def block(self, mat, x, X, y, Y, z, Z, top=None, skip=""):
        if y <= 0.001:
            skip += "d"   # (standing on the ground: its underside is never seen)
        for key, vertices, n in (
                ("f", [(x, y, z), (X, y, z), (X, Y, z), (x, Y, z)], (0, 0, -1)),
                ("b", [(X, y, Z), (x, y, Z), (x, Y, Z), (X, Y, Z)], (0, 0, 1)),
                ("l", [(x, y, Z), (x, y, z), (x, Y, z), (x, Y, Z)], (-1, 0, 0)),
                ("r", [(X, y, z), (X, y, Z), (X, Y, Z), (X, Y, z)], (1, 0, 0)),
                ("t", [(x, Y, z), (X, Y, z), (X, Y, Z), (x, Y, Z)], (0, 1, 0)),
                ("d", [(x, y, Z), (X, y, Z), (X, y, z), (x, y, z)], (0, -1, 0))):
            if key not in skip:
                self.face(top if key == "t" and top else mat, vertices, n)

    def slab(self, mat, x0, y0, x1, y1, h, z, Z, top=None):
        """A plank from (x0, y0) to (x1, y1) along its lower edge, h tall, between z and Z: slanted where y0 != y1."""
        d = (x1 - x0, y1 - y0)
        L = sqrt(d[0] ** 2 + d[1] ** 2)
        up = (-d[1] / L * h, d[0] / L * h)
        p = [(x0, y0), (x1, y1), (x1 + up[0], y1 + up[1]), (x0 + up[0], y0 + up[1])]
        self.face(mat, [(a, b, z) for a, b in p], (0, 0, -1))
        self.face(mat, [(a, b, Z) for a, b in reversed(p)], (0, 0, 1))
        for (a0, b0), (a1, b1) in zip(p, p[1:] + p[:1]):
            nx, ny = (b1 - b0), -(a1 - a0)
            m = top if top and ny > abs(nx) else mat
            self.face(m, [(a0, b0, z), (a1, b1, z), (a1, b1, Z), (a0, b0, Z)], (nx, ny, 0))

    def mesh_panel(self, x0, x1, y0, y1, z):
        # Both faces, in 2 x 2 tiles, so each tile maps the whole mesh swatch (24 diamonds per tile, about 5 cm).
        for i in range(2):
            for j in range(2):
                a, A = x0 + (x1 - x0) * i / 2, x0 + (x1 - x0) * (i + 1) / 2
                b, B = y0 + (y1 - y0) * j / 2, y0 + (y1 - y0) * (j + 1) / 2
                self.face("mesh", [(a, b, z), (A, b, z), (A, B, z), (a, B, z)], (0, 0, -1))
                self.face("mesh", [(A, b, z), (a, b, z), (a, B, z), (A, B, z)], (0, 0, 1), [(0, 1), (1, 1), (1, 0), (0, 0)])

    # ------------------------------------------------------------------ the fences
    def chainlink(self):
        W, H, D = SIZES["chainlink"]
        hw, hd, post = W / 2, D / 2, 0.06
        for x in (-hw, hw - 2 * post):
            self.block("galv", x, x + 2 * post, 0, H, -hd, hd, top="galv_dark")
        self.block("galv", -hw + 2 * post, hw - 2 * post, H - 0.08, H - 0.035, -0.025, 0.025)   # the top rail
        self.block("galv_dark", -hw + 2 * post, hw - 2 * post, 0.1, 0.12, -0.01, 0.01)        # the tension wire
        self.mesh_panel(-hw + 2 * post, hw - 2 * post, 0.08, H - 0.06, 0)

    def railing(self):
        W, H, D = SIZES["railing"]
        hw, hd = W / 2, D / 2
        # Uprights every 15 cm under a top rail and a lower rail; a gold finial on every third.
        self.block("iron", -hw, hw, H - 0.24, H - 0.18, -hd, hd, top="iron_dark")
        self.block("iron", -hw, hw, 0.12, 0.17, -hd, hd, top="iron_dark")
        n = 18
        for k in range(n):
            x = -hw + 0.02 + (W - 0.06) * k / (n - 1)
            finial = k % 3 == 0
            self.block("iron", x, x + 0.025, 0, H - (0.07 if finial else 0.15), -hd * 0.6, hd * 0.6, top="iron_dark")
            if finial:
                self.block("gold", x - 0.012, x + 0.037, H - 0.07, H, -hd, hd)
        for x in (-hw, hw - 0.05):   # end posts
            self.block("iron_dark", x, x + 0.05, 0, H - 0.1, -hd, hd, top="gold")

    def picket(self, side):
        W, H, D = SIZES["picket_" + side]
        hw, hd = W / 2, D / 2
        post_w = 0.12
        # The capped post: at +x for the left piece, -x for the right (its cap is the piece's full depth).
        px = hw - post_w - 0.015 if side == "left" else -hw + 0.015
        self.block("paint", px, px + post_w, 0, H - 0.06, -hd * 0.8, hd * 0.8, top="paint_shade")
        self.block("paint_shade", px - 0.015, px + post_w + 0.015, H - 0.06, H, -hd, hd, top="paint")
        lo, hi = (-hw, px) if side == "left" else (px + post_w, hw)
        # (The rails reach the far end, so the piece is its full length.)
        for y in (0.28, 0.92):   # two rails behind the pickets
            self.block("paint_shade", lo, hi, y, y + 0.08, 0.0, hd * 0.5)
        n, gap = 11, 0.045
        width = (hi - lo - gap * (n - 1)) / n
        for k in range(n):
            x = lo + k * (width + gap)
            top = H - 0.14
            self.block("paint", x, x + width, 0.04, top, -hd * 0.5, 0, skip="t")
            # The point: a gable over the picket, front and back, and its two slopes.
            apex = (x + width / 2, H - 0.02)
            for z, n_z in ((-hd * 0.5, -1), (0, 1)):
                pts = [(x, top, z), (x + width, top, z), (apex[0], apex[1], z)]
                self.face("paint", pts if n_z < 0 else list(reversed(pts)), (0, 0, n_z), [(0, 1), (1, 1), (0.5, 0)])
            for a, b, nx in (((x, top), apex, -1), (apex, (x + width, top), 1)):
                self.face("paint_shade", [(a[0], a[1], -hd * 0.5), (b[0], b[1], -hd * 0.5), (b[0], b[1], 0), (a[0], a[1], 0)], (nx, 1, 0))

    def wooden(self, kind):
        W, H, D = SIZES["wooden_" + kind]
        hw, hd = W / 2, D / 2
        post = 0.2 if kind == "closed" else 0.19
        posts = [-hw, hw - post] if kind == "closed" else [hw - post]
        for x in posts:
            back = hd if kind == "broken" else min(hd, 0.1)   # (the broken piece's post leans: it fills its depth)
            self.block("wood_dark", x, x + post, 0, H, -min(hd, 0.1), back, top="wood_grey")
        plank_h, depth = 0.16, (-0.05, 0.03)
        run = (-hw + (post if kind == "closed" else 0), hw - post)
        if kind == "broken":
            # Three planks fallen from the post: each rests on the ground at its far end, a little further along
            # than the one below, and fans up to the post (the low end can be stepped over).
            for k, (start, y1) in enumerate(((0.0, 0.30), (0.12, 0.62), (0.25, 1.04))):
                x0 = -hw + start * W
                over = plank_h * y1 / (run[1] - x0)   # (each end's corner leans out by this much)
                self.slab("wood_grey" if k == 1 else "wood", x0 + over, 0.0, run[1] - over, y1, plank_h, -hd, -hd + 0.08, top="wood_dark")
            return
        for y in (0.22, 0.58, 0.94):
            self.block("wood", run[0], run[1], y, y + plank_h, *depth, top="wood_dark")

    def build(self):
        if self.name == "chainlink":
            self.chainlink()
        elif self.name == "railing":
            self.railing()
        elif self.name.startswith("picket_"):
            self.picket(self.name.split("_")[1])
        else:
            self.wooden(self.name.split("_")[1])
        return self.glb("verda_" + self.name)


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    stale = []
    for name in SIZES:
        fence = Fence(name)
        data = fence.build()
        lo = [min(p[i] for p in fence.pos) for i in range(3)]
        hi = [max(p[i] for p in fence.pos) for i in range(3)]
        print(f"{name:14s} {len(fence.idx) // 3:4d} triangles  {hi[0]-lo[0]:.3f} x {hi[1]-lo[1]:.3f} x {hi[2]-lo[2]:.3f} m  {len(data)} bytes")
        path = OUT / (name + ".glb")
        if "--check" in sys.argv:
            if not path.exists() or path.read_bytes() != data:
                stale.append(str(path))
        else:
            path.write_bytes(data)
    if stale:
        sys.exit("Stale models: " + ", ".join(stale))
