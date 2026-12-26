"""Verda's blocks of flats (docs/flats.md): five models of OUTLAND's own, for the downloaded ones.

    python3 tools/verda_flats.py            writes assets/flats/*.glb
    python3 tools/verda_flats.py --check    says whether they are what this script makes

Metres, Y up, the origin in the middle of the footprint on the ground. The four square blocks stand in
17 x 17 x 17 m, the L in 21 x 27 x 13 m, as the models they stand in for. The front door is on -X, with a
hall right through to +X and out to the court at +Z; the shopfronts are on -Z, the side to the street.
One mesh, one material and one 512 x 512 sheet each. Every window is set 22 cm into its wall.
src/game/flats/Glow.cpp finds the windows and lamps by their place in the sheet: keep the two together.
"""
import argparse
import random
from io import BytesIO
from pathlib import Path

from PIL import Image, ImageDraw

from generate_city_kit import Builder
from levita_coach import lettering

OUT = Path(__file__).resolve().parents[1] / 'assets/flats'
GREEN, DEEP, GOLD, CREAM = '#1f6b50', '#123f36', '#d9a441', '#f3e6c4'
IRON, GLASS, SKY, WARM = '#26343a', '#2c4759', '#7e9dad', '#ffdf9c'
WHITE, STONE, SHADE = '#fbf4e2', '#cfc2a4', '#8a7f6b'
PX = 40   # the wall's scale: pixels to a metre

STYLES = {
    # name: wall, its joints (None: smooth render), trim, awning, shutters, roof
    'koralo': dict(wall='#b8553c', joint='#9a4532', trim=CREAM, awning='#c0392e', shutter=GREEN),
    'okro': dict(wall='#e3b563', joint=None, trim=WHITE, awning=GREEN, shutter='#2d5f7a'),
    'maro': dict(wall='#9cc7b4', joint=None, trim=WHITE, awning='#d9803a', shutter=DEEP),
    'rozo': dict(wall='#dd9a86', joint=None, trim=CREAM, awning=GREEN, shutter='#7a3a34'),
    'kremo': dict(wall='#ead9b0', joint='#d9c596', trim=WHITE, awning='#b8553c', shutter=GREEN),
}


def shade(c, k):
    r, g, b = (int(c[i:i + 2], 16) for i in (1, 3, 5))
    return tuple(max(0, min(255, int(v * k))) for v in (r, g, b))


def star(d, x, y, r, c):
    from math import cos, pi, sin
    d.polygon([(x + r * w * sin(i * pi / 5), y - r * w * cos(i * pi / 5)) for i in range(10) for w in [1 if i % 2 == 0 else .42]], c)


class Sheet:
    w = h = 512

    def __init__(self, style):
        s, self.rect = STYLES[style], {}
        self.img = Image.new('RGB', (512, 512), IRON)
        rng, parts = random.Random(style), []

        def tile(name, x, y, w, h, c):
            im = Image.new('RGB', (w, h), c)
            parts.append((im, x, y))
            self.rect[name] = (x, y, w, h)
            return ImageDraw.Draw(im)
        # The wall, 4 x 4 m: brick in courses, or render with a little weather in it.
        d = tile('wall', 0, 0, 160, 160, s['wall'])
        if s['joint']:
            for row in range(40):
                for k in range(-1, 17):
                    x = k * 10 + (row % 2) * 5
                    d.rectangle((x, row * 4, x + 8, row * 4 + 2), shade(s['wall'], rng.uniform(.88, 1.1)))
                d.line((0, row * 4 + 3, 159, row * 4 + 3), s['joint'])
        else:
            for _ in range(260):
                x, y, r = rng.randrange(160), rng.randrange(160), rng.randrange(2, 9)
                d.ellipse((x - r, y - r / 2, x + r, y + r / 2), shade(s['wall'], rng.uniform(.965, 1.035)))
        # A sash window of two leaves, each three panes high (Glow.cpp: `sash`).
        d = tile('window', 160, 0, 64, 96, WHITE)
        for x in (5, 34):
            d.rectangle((x, 5, x + 24, 90), GLASS)
            d.polygon([(x, 60), (x + 24, 22), (x + 24, 36), (x, 74)], '#3d5d70')
            d.rectangle((x, 5, x + 24, 10), '#1c2f3c')
            for y in (28, 60):
                d.line((x, y, x + 24, y), WHITE, 3)
        # The balcony's doors (Glow.cpp: `french`).
        d = tile('french', 224, 0, 64, 112, WHITE)
        for x in (5, 34):
            d.rectangle((x, 5, x + 24, 84), GLASS)
            d.polygon([(x, 54), (x + 24, 16), (x + 24, 32), (x, 70)], '#3d5d70')
            for y in (30, 58):
                d.line((x, y, x + 24, y), WHITE, 3)
            d.rectangle((x + 2, 90, x + 22, 106), shade(WHITE, .9), shade(WHITE, .75))
        d = tile('shutter', 288, 0, 28, 96, s['shutter'])
        for y in range(5, 92, 5):
            d.line((4, y, 23, y), shade(s['shutter'], .72), 2)
            d.line((4, y + 2, 23, y + 2), shade(s['shutter'], 1.25))
        d.rectangle((0, 46, 27, 50), s['shutter'])
        # A shop's window: its goods on two shelves behind the glass (Glow.cpp: `display`).
        d = tile('display', 320, 0, 160, 112, DEEP)
        d.rectangle((5, 5, 154, 106), '#31424a')
        d.rectangle((5, 5, 154, 22), '#4a3a2a')
        for base, h in ((62, 26), (103, 30)):
            x = 11
            while x < 146:
                w, t = rng.randrange(6, 15), rng.randrange(10, h)
                c = rng.choice(['#c95b3a', '#e0b04c', '#5d9a7c', '#d8cfae', '#8e4a5c', '#4d7f9a', '#b98a5a'])
                if rng.random() < .3:
                    d.ellipse((x, base - w, x + w, base), c)
                else:
                    d.rectangle((x, base - t, x + w, base), c, shade(c, .7))
                    d.line((x + 2, base - t + 4, x + w - 2, base - t + 4), CREAM)
                x += w + rng.randrange(2, 6)
            d.rectangle((5, base, 154, base + 3), '#7b5636')
        for x in (52, 106):
            d.rectangle((x, 0, x + 3, 111), DEEP)
        d.rectangle((0, 0, 159, 111), outline=GOLD, width=2)
        # The shop's own door, its blind down.
        d = tile('shopdoor', 480, 0, 32, 112, DEEP)
        d.rectangle((5, 8, 26, 74), GLASS, GOLD)
        d.rectangle((7, 10, 24, 48), CREAM)
        d.rectangle((23, 78, 26, 84), GOLD)
        # Kaheloj: 4 x 1 m of green and cream tiles with a star in every other one.
        d = tile('tiles', 0, 160, 160, 40, CREAM)
        for i in range(8):
            for k in range(2):
                x, y = i * 20, k * 20
                on = (i + k) % 2
                d.rectangle((x, y, x + 19, y + 19), GREEN if on else CREAM, shade(CREAM, .8))
                star(d, x + 10, y + 10, 7, CREAM if on else GREEN)
        # Verdan speed lines, for the cornice.
        d = tile('lines', 160, 112, 160, 28, s['trim'])
        for y in (5, 10, 15):
            d.rectangle((0, y, 159, y + 2), GREEN)
        d.rectangle((0, 21, 159, 24), GOLD)
        d = tile('awning', 320, 112, 128, 48, s['awning'])
        for x in range(0, 128, 16):
            d.rectangle((x, 0, x + 7, 47), WHITE)
        # The balcony's railing: a sun over the sea, in iron.
        d = tile('rail', 160, 140, 128, 48, DEEP)
        for x in range(4, 128, 8):
            d.line((x, 6, x, 42), shade(GREEN, 1.15), 2)
        for x in (32, 96):
            for k in range(-3, 4):
                d.line((x, 41, x + k * 8, 14 + abs(k) * 5), GOLD, 2)
        d.rectangle((0, 0, 127, 5), GOLD)
        d.rectangle((0, 42, 127, 47), IRON)
        # Green pantiles, 2.4 m.
        d = tile('roof', 0, 200, 96, 96, '#2f7a5c')
        for x in range(0, 96, 12):
            d.rectangle((x, 0, x + 3, 95), '#23604a')
            d.rectangle((x + 6, 0, x + 8, 95), '#4a9a78')
        for y in range(0, 96, 16):
            d.line((0, y, 95, y), '#1d5240', 2)
        d = tile('deck', 96, 200, 96, 96, '#a39c8c')
        for _ in range(900):
            x, y = rng.randrange(96), rng.randrange(96)
            d.point((x, y), shade('#a39c8c', rng.uniform(.75, 1.2)))
        d.rectangle((0, 0, 95, 95), outline=shade('#a39c8c', .85))
        d = tile('floor', 192, 200, 96, 96, CREAM)
        for i in range(6):
            for k in range(6):
                if (i + k) % 2:
                    d.rectangle((i * 16, k * 16, i * 16 + 15, k * 16 + 15), GREEN)
        # In the hall: a flat's door, the letter boxes, the rules-and-notices board, the stairs' gate.
        d = tile('door', 288, 160, 48, 96, '#7a4a2e')
        for y in (6, 50):
            d.rectangle((7, y, 40, y + 38), '#8c5938', '#5d3720', 2)
        d.ellipse((37, 46, 42, 51), GOLD)
        d = tile('boxes', 336, 160, 112, 64, '#5d3720')
        for i in range(7):
            for k in range(4):
                x, y = 3 + i * 15, 3 + k * 15
                d.rectangle((x, y, x + 13, y + 12), GREEN, GOLD)
                d.line((x + 3, y + 4, x + 10, y + 4), IRON)
        d = tile('fan', 336, 224, 128, 48, DEEP)
        for k in range(13):
            d.line((64, 47, 64 + (k - 6) * 13, 0), GOLD, 2)
        star(d, 64, 27, 19, GOLD)
        star(d, 64, 27, 13, CREAM)
        # What the building is, over its door (Glow.cpp: `name`): LOĜEJOJ, flats.
        d = tile('name', 288, 272, 192, 32, DEEP)
        d.rectangle((2, 2, 189, 29), outline=GOLD, width=2)
        lettering(d, (96, 16), 'LOĜEJOJ', 21, CREAM)
        d = tile('hall', 0, 296, 160, 136, '#efe2c2')
        d.rectangle((0, 84, 159, 135), GREEN)
        d.rectangle((0, 80, 159, 84), GOLD)
        for x in range(0, 160, 20):
            d.line((x, 88, x, 135), DEEP)
        # The front door's lamp (Glow.cpp: `lamp`), and the washing on the roof.
        d = tile('lamp', 464, 224, 32, 32, WARM)
        d.rectangle((0, 0, 31, 31), outline=GOLD, width=3)
        d = tile('linen', 160, 300, 128, 48, '#ded6c4')
        x = 0
        for c in ('#fbf4e2', '#7eb0c4', '#fbf4e2', '#dd8a6c', '#e8c767', '#fbf4e2'):
            d.rectangle((x, 0, x + 20, 47), c)
            d.line((x + 20, 0, x + 20, 47), '#8d8778')
            x += 21
        for i, (name, c) in enumerate(dict(trim=s['trim'], cream=CREAM, white=WHITE, green=GREEN, deep=DEEP, gold=GOLD, iron=IRON,
                                           stone=STONE, shade=SHADE, plain=s['wall'], wood='#7b5636', leaf='#4c7d3c').items()):
            tile(name, i * 24, 488, 24, 24, c)
        for im, x, y in parts:
            self.img.paste(im, (x, y))

    def encode(self):
        b = BytesIO()
        self.img.save(b, format='PNG')
        return b.getvalue()

    png = encode


class Flats(Builder):
    GROUND, STOREY, BASE = 4.2, 3.2, .14

    def __init__(self, style, storeys):
        super().__init__()
        self.sheet, self.storeys = Sheet(style), storeys
        self.material('flats', self.sheet, 1, 1)
        self.top = self.GROUND + self.STOREY * (storeys - 1)

    # Four corners seen from outside (two below, two above), showing a tile of the sheet or part of it.
    def quad4(self, tile, p, area=None):
        x, y, w, h = self.sheet.rect[tile]
        if area:
            x, y, w, h = x + area[0], y + area[1], area[2], area[3]
        x0, x1, y0, y1 = (x + .6) / 512, (x + w - .6) / 512, (y + .6) / 512, (y + h - .6) / 512
        a, b, c = p[0], p[1], p[3]
        u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        size = sum(k * k for k in n) ** .5
        if size < 1e-6:   # (a hip's pointed end)
            c = p[2]
            v = [c[i] - a[i] for i in range(3)]
            n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
            size = sum(k * k for k in n) ** .5
        self.raw('flats', list(p), tuple(k / size for k in n), [(x0, y1), (x1, y1), (x1, y0), (x0, y0)])

    # The same at the wall's own scale: a w x h m piece of it (at most 4 x 4), from (u, v) along it.
    def cloth(self, tile, p, w, h, u=0, v=0, scale=PX):
        _, _, tw, th = self.sheet.rect[tile]
        pw, ph = min(tw, w * scale), min(th, h * scale)
        self.quad4(tile, p, ((u * scale) % max(1, tw - pw + .01), (v * scale) % max(1, th - ph + .01), pw, ph))

    def box(self, lo, hi, tile, top=None, sides='xXzZyY'):
        (x, y, z), (X, Y, Z) = lo, hi
        faces = {'X': [(X, y, Z), (X, y, z), (X, Y, z), (X, Y, Z)], 'x': [(x, y, z), (x, y, Z), (x, Y, Z), (x, Y, z)],
                 'Z': [(x, y, Z), (X, y, Z), (X, Y, Z), (x, Y, Z)], 'z': [(X, y, z), (x, y, z), (x, Y, z), (X, Y, z)],
                 'Y': [(x, Y, Z), (X, Y, Z), (X, Y, z), (x, Y, z)], 'y': [(x, y, z), (X, y, z), (X, y, Z), (x, y, Z)]}
        for s in sides:
            self.quad4(top if s == 'Y' and top else tile, faces[s])

    # A side of the building: `at` along it (from its left as you look at it), up, and out from it.
    def side(self, x0, x1, z0, z1, way):
        n, right, start, length = {
            '-x': ((-1, 0, 0), (0, 0, 1), (x0, z0), z1 - z0), '+x': ((1, 0, 0), (0, 0, -1), (x1, z1), z1 - z0),
            '-z': ((0, 0, -1), (-1, 0, 0), (x1, z0), x1 - x0), '+z': ((0, 0, 1), (1, 0, 0), (x0, z1), x1 - x0)}[way]

        def p(u, y, d=0):
            return (start[0] + right[0] * u + n[0] * d, y, start[1] + right[2] * u + n[2] * d)
        return p, length

    def flat(self, p, tile, u0, u1, y0, y1, d=0, cloth=False):
        q = [p(u0, y0, d), p(u1, y0, d), p(u1, y1, d), p(u0, y1, d)]
        if cloth:
            self.cloth(tile, q, u1 - u0, y1 - y0, u0, y0)
        else:
            self.quad4(tile, q)

    # A box standing out from a side (d0 .. d1), without its back.
    def out(self, p, tile, u0, u1, y0, y1, d1, d0=0, top=None, under=True):
        self.flat(p, tile, u0, u1, y0, y1, d1)
        self.quad4(tile, [p(u0, y0, d0), p(u0, y0, d1), p(u0, y1, d1), p(u0, y1, d0)])
        self.quad4(tile, [p(u1, y0, d1), p(u1, y0, d0), p(u1, y1, d0), p(u1, y1, d1)])
        self.quad4(top or tile, [p(u0, y1, d1), p(u1, y1, d1), p(u1, y1, d0), p(u0, y1, d0)])
        if under:
            self.quad4(tile, [p(u0, y0, d0), p(u1, y0, d0), p(u1, y0, d1), p(u0, y0, d1)])

    # A bay of wall u0 .. u1, y0 .. y1 with an opening in it, its reveals, and `show` at the back of them.
    def opening(self, p, u0, u1, y0, y1, a0, a1, b0, b1, show, deep=.22, reveal='trim', wall='wall'):
        for w0, w1, h0, h1 in ((u0, a0, y0, y1), (a1, u1, y0, y1), (a0, a1, y0, b0), (a0, a1, b1, y1)):
            if w1 - w0 > .01 and h1 - h0 > .01:
                self.flat(p, wall, w0, w1, h0, h1, 0, True)
        self.quad4(reveal, [p(a0, b0, 0), p(a0, b0, -deep), p(a0, b1, -deep), p(a0, b1, 0)])
        self.quad4(reveal, [p(a1, b0, -deep), p(a1, b0, 0), p(a1, b1, 0), p(a1, b1, -deep)])
        self.quad4(reveal, [p(a0, b1, -deep), p(a1, b1, -deep), p(a1, b1, 0), p(a0, b1, 0)])
        if b0 > y0 + .01:
            self.quad4(reveal, [p(a0, b0, 0), p(a1, b0, 0), p(a1, b0, -deep), p(a0, b0, -deep)])
        if show:
            self.flat(p, show, a0, a1, b0, b1, -deep)

    def window(self, p, u0, u1, y, shutters=True, h=None, wide=1.24):
        h, m = h or self.STOREY, (u0 + u1) / 2
        a0, a1, b0, b1 = m - wide / 2, m + wide / 2, y + .86, y + 2.72
        self.opening(p, u0, u1, y, y + h, a0, a1, b0, b1, 'window')
        self.out(p, 'trim', a0 - .1, a1 + .1, b0 - .14, b0, .16)
        self.out(p, 'trim', a0 - .1, a1 + .1, b1, b1 + .2, .12)
        if shutters:
            for s0 in (a0 - .62, a1 + .04):
                self.flat(p, 'shutter', s0, s0 + .58, b0, b1, .1)
                self.quad4('deep', [p(s0, b0, 0), p(s0, b0, .1), p(s0, b1, .1), p(s0, b1, 0)])
                self.quad4('deep', [p(s0 + .58, b0, .1), p(s0 + .58, b0, 0), p(s0 + .58, b1, 0), p(s0 + .58, b1, .1)])

    def balcony(self, p, u0, u1, y, out=.76):
        self.out(p, 'trim', u0, u1, y - .1, y + .06, out)
        for q in ([p(u0, y, out), p(u1, y, out)], [p(u0, y, 0), p(u0, y, out)], [p(u1, y, out), p(u1, y, 0)]):
            a, b = q
            up = [(a[0], y + .06, a[2]), (b[0], y + .06, b[2]), (b[0], y + 1.08, b[2]), (a[0], y + 1.08, a[2])]
            w = ((a[0] - b[0]) ** 2 + (a[2] - b[2]) ** 2) ** .5
            self.quad4('rail', up, (0, 0, min(128, w * 42), 48))
            self.quad4('rail', [up[1], up[0], up[3], up[2]], (0, 0, min(128, w * 42), 48))

    def french(self, p, u0, u1, y):
        m = (u0 + u1) / 2
        self.opening(p, u0, u1, y, y + self.STOREY, m - .72, m + .72, y + .06, y + 2.72, 'french')

    # The shops: a glazed bay over a tiled stall, or the door, under a striped awning.
    def shop(self, p, u0, u1, door=False):
        y0, y1, m = self.BASE, self.GROUND, (u0 + u1) / 2
        if door:
            self.opening(p, u0, u1, 0, y1, m - .55, m + .55, y0, 2.9, 'shopdoor', .4)
        else:
            self.opening(p, u0, u1, 0, y1, u0 + .22, u1 - .22, .7, 2.95, 'display', .25)
            self.flat(p, 'tiles', u0 + .22, u1 - .22, .05, .7, .1, True)
            self.quad4('trim', [p(u0 + .22, .7, .1), p(u1 - .22, .7, .1), p(u1 - .22, .7, 0), p(u0 + .22, .7, 0)])
        a = [p(u0 + .1, 2.86, .78), p(u1 - .1, 2.86, .78), p(u1 - .1, 3.42, .02), p(u0 + .1, 3.42, .02)]
        self.quad4('awning', a)
        self.quad4('shade', [a[1], a[0], a[3], a[2]])
        v = [p(u0 + .1, 2.64, .78), p(u1 - .1, 2.64, .78), a[1], a[0]]
        self.quad4('awning', v, (0, 0, 128, 14))
        self.quad4('awning', [v[1], v[0], v[3], v[2]], (0, 0, 128, 14))

    def entrance(self, p, u0, u1, name=True):
        m, wide, high = (u0 + u1) / 2, 1.1, 3.0
        self.opening(p, u0, u1, 0, self.GROUND, m - wide, m + wide, 0, high, None, .3, 'tiles')
        for s0 in (m - wide - .34, m + wide):   # the tiled jambs, proud of the wall
            for u, d0, d1 in ((s0, 0, .14), (s0 + .34, .14, 0)):
                self.quad4('deep', [p(u, 0, d0), p(u, 0, d1), p(u, high + .3, d1), p(u, high + .3, d0)])
            for k in range(5):
                q = [p(s0, .66 * k, .14), p(s0 + .34, .66 * k, .14), p(s0 + .34, .66 * k + .66, .14), p(s0, .66 * k + .66, .14)]
                self.quad4('tiles', q, (0, 0, 20, 40))
        self.out(p, 'deep', m - 1.62, m + 1.62, high + .3, high + .46, .78, top='gold')   # the canopy
        self.flat(p, 'name' if name else 'fan', m - (1.5 if name else .62), m + (1.5 if name else .62), high + .48, high + .94, .12)
        self.box_on(p, 'lamp', m - .16, m + .16, high + .02, high + .3, .16, .46)

    def box_on(self, p, tile, u0, u1, y0, y1, d0, d1):
        self.out(p, tile, u0, u1, y0, y1, d1, d0)

    # The hall: right through the building at `z`, front door to back, and out to the court at z1. (The
    # residents' marker stands in the arm to the court: world kit, home_marker.)
    def hall(self, x0, x1, z1, z=0.0, half=1.4):
        y, high = self.BASE, 3.3

        def paved(a, b, c, d):
            self.cloth('floor', [(a, y, d), (b, y, d), (b, y, c), (a, y, c)], b - a, d - c, scale=32)
            self.quad4('white', [(a, high, c), (b, high, c), (b, high, d), (a, high, d)])

        def wall(p, q):   # upright, from p to q as you face it
            long = abs(p[0] - q[0]) + abs(p[1] - q[1])
            n = max(1, round(long / 3))
            for k in range(n):
                a, b = [(p[0] + (q[0] - p[0]) * t / n, p[1] + (q[1] - p[1]) * t / n) for t in (k, k + 1)]
                self.cloth('hall', [(a[0], y, a[1]), (b[0], y, b[1]), (b[0], high, b[1]), (a[0], high, a[1])], long / n, high - y)

        def doorway(p, q, way):   # beside and over a front door, seen from inside, and the step outside it
            (a, b), (c, d) = p, q
            along = ((c - a) / (2 * half), (d - b) / (2 * half))

            def at(u, h, back=0.0):
                return (a + along[0] * u + way[0] * back, h, b + along[1] * u + way[1] * back)
            for u0, u1, lo in ((0, half - 1.1, y), (half + 1.1, 2 * half, y), (half - 1.1, half + 1.1, 3.0)):
                self.quad4('cream', [at(u0, lo, .3), at(u1, lo, .3), at(u1, high, .3), at(u0, high, .3)])
            self.quad4('stone', [at(half + 1.1, 0), at(half - 1.1, 0), at(half - 1.1, y), at(half + 1.1, y)])
        n = max(1, round((x1 - x0) / 3))
        for k in range(n):
            paved(x0 + (x1 - x0) * k / n, x0 + (x1 - x0) * (k + 1) / n, z - half, z + half)
        n = max(1, round((z1 - z - half) / 3))
        for k in range(n):
            a, b = [z + half + (z1 - z - half) * t / n for t in (k, k + 1)]
            paved(-half, half, a, b)
        wall((x0, z - half), (x1, z - half))
        wall((x1, z + half), (half, z + half))
        wall((-half, z + half), (x0, z + half))
        wall((half, z + half), (half, z1))
        wall((-half, z1), (-half, z + half))
        doorway((x0, z + half), (x0, z - half), (1, 0))
        doorway((x1, z - half), (x1, z + half), (-1, 0))
        doorway((half, z1), (-half, z1), (0, -1))

        def door(x, z0, s):
            q = [(x + s * .5, y, z0), (x - s * .5, y, z0), (x - s * .5, y + 2.15, z0), (x + s * .5, y + 2.15, z0)]
            self.quad4('door', q)
        for x in (x0 * .55, x1 * .55):
            door(x, z - half + .04, -1)
            door(x, z + half - .04, 1)
        self.box((-1.0, 1.0, z - half), (1.0, 2.1, z - half + .16), 'boxes', 'wood', 'xXZYy')   # the letter boxes
        for x, at in ((x0 * .55, z), (0, z), (x1 * .55, z), (0, z1 - 2.4)):
            self.box((x - .17, high - .16, at - .17), (x + .17, high, at + .17), 'lamp', None, 'xXzZy')

    # Round the walls: a course of trim, standing `out` from them. `sides`: the walls it follows, and how
    # each of their two ends meets the next wall (from its left): 1 round a corner, -1 into one, 0 straight on.
    ROUND = {'-x': (1, 1), '+x': (1, 1), '-z': (1, 1), '+z': (1, 1)}

    def course(self, x0, x1, z0, z1, y0, y1, out, tile='trim', sides=ROUND):
        for way, (e0, e1) in sides.items():
            p, length = self.side(x0, x1, z0, z1, way)
            start, end = -e0 * out, length + e1 * out
            n = max(1, round(length / 4))
            for k in range(n):
                self.flat(p, tile, start + (end - start) * k / n, start + (end - start) * (k + 1) / n, y0, y1, out)
            for y, up in ((y1, True), (y0, False)):
                q = [p(start, y, out), p(end, y, out), p(length, y, 0), p(0, y, 0)]
                self.quad4('trim', q if up else [q[3], q[2], q[1], q[0]])

    # A flat roof behind its parapet.
    def parapet(self, x0, x1, z0, z1, high=.95, sides=ROUND, deck=True):
        y, t = self.top, .25
        nx, nz = max(1, round((x1 - x0) / 5)), max(1, round((z1 - z0) / 5))
        for i in range(nx if deck else 0):
            for k in range(nz):
                a, b, c, d = x0 + (x1 - x0) * i / nx, x0 + (x1 - x0) * (i + 1) / nx, z0 + (z1 - z0) * k / nz, z0 + (z1 - z0) * (k + 1) / nz
                self.quad4('deck', [(a, y + .1, d), (b, y + .1, d), (b, y + .1, c), (a, y + .1, c)])
        for way, (e0, e1) in sides.items():
            p, length = self.side(x0, x1, z0, z1, way)
            n = max(1, round(length / 4))
            for k in range(n):
                self.flat(p, 'lines', length * k / n, length * (k + 1) / n, y, y + high, 0)
            inner = [e0 * t, length - e1 * t]
            self.quad4('cream', [p(inner[1], y, -t), p(inner[0], y, -t), p(inner[0], y + high, -t), p(inner[1], y + high, -t)])
            self.quad4('trim', [p(-e0 * .08, y + high, .08), p(length + e1 * .08, y + high, .08), p(inner[1], y + high, -t), p(inner[0], y + high, -t)])
        self.course(x0, x1, z0, z1, y - .2, y, .3, 'trim', sides)

    def hip(self, x0, x1, z0, z1, y, apex, tile='roof'):
        cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
        half = abs((x1 - x0) - (z1 - z0)) / 2
        a, b = ((cx - half, cz), (cx + half, cz)) if x1 - x0 > z1 - z0 else ((cx, cz - half), (cx, cz + half))
        a, b = (a[0], apex, a[1]), (b[0], apex, b[1])
        near, left, far, right = [(x0, y, z1), (x1, y, z1)], [(x0, y, z0), (x0, y, z1)], [(x1, y, z0), (x0, y, z0)], [(x1, y, z1), (x1, y, z0)]
        if x1 - x0 > z1 - z0:
            ends = (near + [b, a], left + [a, a], far + [a, b], right + [b, b])
        else:
            ends = (near + [b, b], left + [b, a], far + [a, a], right + [a, b])
        for q in ends:
            self.quad4(tile, q)
        self.quad4('shade', [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)])

    # On the roof: the stairs' head, a tank, washing on its line, tubs.
    def rooftop(self, stairs=None, tank=None, linen=None, tubs=()):
        y = self.top + .1
        if stairs:
            x, z = stairs
            self.box((x - 1.5, y, z - 1.2), (x + 1.5, y + 2.4, z + 1.2), 'plain', 'deck', 'xXzZ')
            self.box((x - 1.7, y + 2.4, z - 1.4), (x + 1.7, y + 2.6, z + 1.4), 'trim', 'deck')
            self.quad4('door', [(x + 1.56, y, z + .45), (x + 1.56, y, z - .45), (x + 1.56, y + 2.0, z - .45), (x + 1.56, y + 2.0, z + .45)])
        if tank:
            from math import cos, pi, sin
            x, z = tank
            for s in (-1, 1):
                for t in (-1, 1):
                    self.box((x + s * .7 - .08, y, z + t * .7 - .08), (x + s * .7 + .08, y + .8, z + t * .7 + .08), 'iron', None, 'xXzZ')
            ring = [(x + 1.1 * sin(2 * pi * k / 10), z + 1.1 * cos(2 * pi * k / 10)) for k in range(11)]
            for (a, c), (b, d) in zip(ring, ring[1:]):
                self.quad4('wood', [(a, y + .8, c), (b, y + .8, d), (b, y + 2.3, d), (a, y + 2.3, c)])
                self.quad4('green', [(a, y + 2.3, c), (b, y + 2.3, d), (x, y + 2.85, z), (x, y + 2.85, z)])
        if linen:
            x0, x1, z = linen
            for x in (x0, x1):
                self.box((x - .05, y, z - .05), (x + .05, y + 1.95, z + .05), 'iron', None, 'xXzZ')
            q = [(x0 + .2, y + .8, z), (x1 - .2, y + .8, z), (x1 - .2, y + 1.85, z), (x0 + .2, y + 1.85, z)]
            self.quad4('linen', q)
            self.quad4('linen', [q[1], q[0], q[3], q[2]])
        for x, z in tubs:
            self.box((x - .5, y, z - .5), (x + .5, y + .55, z + .5), 'tiles', 'leaf', 'xXzZY')
            self.box((x - .38, y + .55, z - .38), (x + .38, y + 1.15, z + .38), 'leaf', None, 'xXzZY')

    # One side of the building: its street floor, then `rows` for the floors above it, from the lowest:
    # w a window with shutters, p a plain window, b a balcony of its own, B one of a run of balconies.
    def front(self, box, way, ground, rows):
        p, length = self.side(*box, way)
        n = len(ground)
        wide = length / n
        for k, kind in enumerate(ground):
            a, b = wide * k, wide * (k + 1)
            if kind in 'ED':
                self.entrance(p, a, b, kind == 'E')
            elif kind in 'sd':
                self.shop(p, a, b, kind == 'd')
            elif kind == '.':
                self.flat(p, 'wall', a, b, 0, self.GROUND, 0, True)
            else:
                self.window(p, a, b, .55, False, self.GROUND - .55)
                self.flat(p, 'wall', a, b, 0, .55, 0, True)
            if kind in 'w.':
                self.flat(p, 'tiles', a, b, 0, .9, .1, True)
                self.quad4('trim', [p(a, .9, .1), p(b, .9, .1), p(b, .9, 0), p(a, .9, 0)])
        for floor, row in enumerate(rows):
            y = self.GROUND + self.STOREY * floor
            k = 0
            while k < n:
                a, b = wide * k, wide * (k + 1)
                if row[k] == 'B':
                    j = k
                    while j < n and row[j] == 'B':
                        self.french(p, wide * j, wide * (j + 1), y)
                        j += 1
                    self.balcony(p, a + .3, wide * j - .3, y)
                    k = j
                    continue
                if row[k] == 'b':
                    self.french(p, a, b, y)
                    self.balcony(p, a + .45, b - .45, y)
                elif row[k] == '.':
                    self.flat(p, 'wall', a, b, y, y + self.STOREY, 0, True)
                else:
                    self.window(p, a, b, y, row[k] == 'w')
                k += 1


SQUARE = (-7.7, 7.7, -7.7, 7.7)


def square(style, storeys, sides):
    b = Flats(style, storeys)
    for way, (ground, rows) in sides.items():
        b.front(SQUARE, way, ground, rows)
    b.hall(-7.7, 7.7, 7.7)
    b.course(*SQUARE, b.GROUND - .22, b.GROUND + .02, .2)
    return b


def koralo():
    """Coral brick: a tiled turret on its street corner."""
    b = square('koralo', 4, {'-x': ('wwEww', ['wwbww', 'wwbww', 'wwbww']), '-z': ('ssdss', ['wBBBw', 'wwwww', 'wBBBw']),
                             '+x': ('wwDww', ['wwbww', 'wwbww', 'wwwww']), '+z': ('wwDww', ['wbwbw', 'wbwbw', 'wbwbw'])})
    b.course(*SQUARE, b.GROUND + b.STOREY * 2 - .16, b.GROUND + b.STOREY * 2 + .06, .1)
    b.parapet(*SQUARE)
    y, t = b.top + .1, (-7.9, -3.5, -7.9, -3.5)
    for way in ('-x', '+x', '-z', '+z'):
        p, length = b.side(*t, way)
        b.opening(p, 0, length, y, y + 1.75, .5, length - .5, y + .95 if way in ('-x', '-z') else y + .5, y + 1.6, 'window')
    b.hip(-8.4, -3.0, -8.4, -3.0, y + 1.75, 17)
    b.rooftop(stairs=(4.8, 5.0), linen=(-5, 1.5, 4.6), tubs=((6.4, -6.4), (0, -6.4)))
    return b


def okro():
    """Ochre render: a stepped Verdan crest over its long balconies."""
    b = square('okro', 4, {'-x': ('wwEww', ['wBBBw', 'wBBBw', 'wBBBw']), '-z': ('ssdss', ['ppppp', 'wbwbw', 'wbwbw']),
                           '+x': ('wwDww', ['wBBBw', 'wBBBw', 'wBBBw']), '+z': ('wwDww', ['wwwww', 'wwwww', 'wwwww'])})
    b.parapet(*SQUARE)
    y = b.top + .95
    for way in ('-x', '+x', '-z'):   # the crest, stepping up to a gold star of tiles
        p, _ = b.side(*SQUARE, way)
        for half, low, high in ((3.6, -.03, .55), (2.3, .55, 1.15), (1.1, 1.15, 1.8)):
            b.out(p, 'plain', 7.7 - half, 7.7 + half, y + low, y + high, .12, -.29, 'gold', False)
            b.quad4('plain', [p(7.7 + half, y + low, -.29), p(7.7 - half, y + low, -.29), p(7.7 - half, y + high, -.29), p(7.7 + half, y + high, -.29)])
        b.flat(p, 'fan', 6.9, 8.5, y + .62, y + 1.62, .2)
    b.rooftop(stairs=(4.6, 4.8), tank=(-4.6, 4.6), tubs=((-6, -6), (6, -6)))
    return b


def maro():
    """Sea green: a pergola and a garden on the roof."""
    b = square('maro', 4, {'-x': ('wwEww', ['wbwbw', 'wbwbw', 'wbwbw']), '-z': ('ssdss', ['BBwBB', 'BBwBB', 'BBwBB']),
                           '+x': ('wwDww', ['wbwbw', 'wbwbw', 'wbwbw']), '+z': ('wwDww', ['wwbww', 'wwbww', 'wwbww'])})
    b.parapet(*SQUARE)
    y = b.top + .1
    for x in (-6.2, -2.4, 1.4):
        for z in (-6.2, -2.2):
            b.box((x - .12, y, z - .12), (x + .12, y + 2.5, z + .12), 'white', None, 'xXzZ')
    for z in (-6.2, -2.2):
        b.box((-6.9, y + 2.5, z - .1), (2.1, y + 2.7, z + .1), 'wood')
    for k in range(8):
        x = -6.5 + k * 1.17
        b.box((x - .07, y + 2.7, -6.9), (x + .07, y + 2.86, -1.5), 'wood')
    b.box((-6.0, y + 2.86, -6.4), (-1.2, y + 3.05, -3.4), 'leaf')
    b.rooftop(stairs=(4.8, 5.0), linen=(-6, 0, 5.2), tubs=((-6.2, -4.2), (1.4, -4.2), (5.8, -6), (5.8, -3.6)))
    return b


def rozo():
    """Rose render: a low, wide roof of green tiles, its eaves out over the top floor."""
    b = square('rozo', 4, {'-x': ('wwEww', ['wwbww', 'wBBBw', 'ppppp']), '-z': ('ssdss', ['wbwbw', 'wbwbw', 'BBBBB']),
                           '+x': ('wwDww', ['wwbww', 'wBBBw', 'ppppp']), '+z': ('wwDww', ['wwwww', 'wbwbw', 'ppppp'])})
    b.course(*SQUARE, b.GROUND + b.STOREY * 2 - .12, b.GROUND + b.STOREY * 2 + .04, .12)
    b.course(*SQUARE, b.top - .6, b.top, .06, 'lines')
    b.hip(-8.5, 8.5, -8.5, 8.5, b.top, 16.9)
    for x, z in ((3.8, 4.6), (-3.8, 4.6)):
        b.box((x - .55, b.top + .5, z - .4), (x + .55, 16.6, z + .4), 'plain', None, 'xXzZ')
        b.box((x - .65, 16.6, z - .5), (x + .65, 16.8, z + .5), 'trim', 'deep')
    return b


def kremo():
    """The L: cream brick, three floors, its court open to the corner."""
    b = Flats('kremo', 3)
    body, wing = (-9.7, 9.7, -3.7, 12.7), (-.7, 9.7, -12.7, -3.7)
    b.front(body, '-x', 'wwEww', ['wwbww', 'wwbww'])
    b.front(body, '+x', 'wwDww', ['wwbww', 'wwbww'])
    b.front(body, '+z', 'wwwDwww', ['wbwwwbw', 'wbwwwbw'])
    b.front((-9.7, -.7, -3.7, 12.7), '-z', 'www', ['wbw', 'wbw'])
    b.front(wing, '-z', 'sds', ['BBB', 'BBB'])
    b.front(wing, '-x', 'sss', ['wbw', 'wbw'])
    b.front(wing, '+x', 'www', ['www', 'www'])
    b.hall(-9.7, 9.7, 12.7, 4.5)
    for box, sides in ((body, {'-x': (1, 1), '+x': (1, 0), '+z': (1, 1)}), ((-9.7, -.7, -3.7, 12.7), {'-z': (-1, 1)}),
                       (wing, {'-x': (1, -1), '-z': (1, 1), '+x': (0, 1)})):
        b.course(*box, b.GROUND - .22, b.GROUND + .02, .2, 'trim', sides)
        b.parapet(*box, sides=sides, deck='-z' not in sides or box is wing)
    b.box((-1.2, b.top + .1, -12.2), (2.2, b.top + 1.2, -8.8), 'plain', None, 'xXzZ')   # a low turret on the wing's corner
    b.hip(-1.5, 2.6, -12.6, -8.4, b.top + 1.2, 13)
    b.rooftop(stairs=None, linen=(-6, -1, 8), tubs=((8, 11), (-8, 11), (8, -11)))
    return b


MODELS = {f.__name__: f for f in (koralo, okro, maro, rozo, kremo)}


def main():
    args = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    args.add_argument('--check', action='store_true')
    check = args.parse_args().check
    for name, make in MODELS.items():
        b = make()
        data, path = b.glb('loghejoj_' + name), OUT / f'{name}.glb'
        points, _, _, index = b.prims['flats']
        lo, hi = [round(min(p[i] for p in points), 2) for i in range(3)], [round(max(p[i] for p in points), 2) for i in range(3)]
        print(f'{name}: {len(index) // 3} triangles, {lo} to {hi}, {len(data)} bytes')
        if check:
            if not path.exists() or path.read_bytes() != data:
                raise SystemExit(f'{path} is not what this script makes')
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)


if __name__ == '__main__':
    main()
