"""La Fiŝkompanio's two yards and the net gear: original models, drawn here. Metres, +Y up, front to +Z.

    python3 tools/fish_yards_build.py            writes assets/fish_yards and assets/nets
    python3 tools/fish_yards_build.py --check    says whether they are what this script makes
"""
import argparse
import math
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw, ImageFont

import generate_boat_models as boats
import generate_city_kit as kit

ROOT = Path(__file__).resolve().parents[1]
YARDS, NETS = ROOT / 'assets/fish_yards', ROOT / 'assets/nets'
COMPANY = (62, 146, 196)     # the company's blue, on its boats and its halls
P = dict(ink='#16222c', navy='#1d3f5c', blue='#3e92c4', white='#f3f1e6', cream='#ddd6bf', grey='#9aa0a0',
         steel='#5c6970', yellow='#f2b63a', red='#c8402f', orange='#ee7a2c', net='#3f6e62', rope='#b99b62',
         timber='#7c5b3b', silver='#b9c8cf', glass='#4b7184', ice='#dcecf2')


def pixels(im):
    return list(im.get_flattened_data() if hasattr(im, 'get_flattened_data') else im.getdata())


class Yard(kit.Builder):
    """One texture for a whole model: a row of plain colours, a few patterns, the signs."""
    def __init__(self, signs=()):
        super().__init__()
        self.im = Image.new('RGB', (512, 512), P['ink'])
        self.d = ImageDraw.Draw(self.im)
        self.tiles = {}      # name -> (u0, v0, u1, v1, metres across, metres down); 0 metres: plain
        for i, (name, colour) in enumerate(P.items()):
            self.d.rectangle((i * 30 + 2, 2, i * 30 + 27, 21), colour)
            self.tile(name, i * 30 + 8, 8, 8, 8)
        self.patterns()
        y = 340
        for name, text, w, h, bg in signs:
            self.sign(name, text, 4, y, w, h, bg)
            y += h + 6

    def tile(self, name, x, y, w, h, across=0, down=0):
        self.tiles[name] = ((x + .5) / 512, (y + .5) / 512, (x + w - .5) / 512, (y + h - .5) / 512, across, down)

    def patterns(self):
        rng, d = Random(1212), self.d

        def speckle(x, y, w, h, colour, amount, n):
            r, g, b = (int(colour[i:i + 2], 16) for i in (1, 3, 5))
            for _ in range(n):
                k = rng.randrange(-amount, amount + 1)
                d.point((x + rng.randrange(w), y + rng.randrange(h)), (r + k, g + k, b + k))
        # Clapboards, white over the company's blue.
        for name, x, colour, shadow in (('boards', 4, '#efece0', '#c9c4b2'), ('blueboards', 136, '#4696c4', '#2f6f96')):
            d.rectangle((x, 28, x + 127, 155), colour)
            speckle(x, 28, 128, 128, colour, 9, 3200)
            for y in range(28, 156, 16):
                d.line((x, y + 15, x + 127, y + 15), shadow, 2)
            self.tile(name, x, 28, 128, 128, 2, 2)
        d.rectangle((268, 28, 395, 155), '#a3a49d')
        speckle(268, 28, 128, 128, '#a3a49d', 14, 7000)
        d.line((268, 155, 395, 155), '#83857f', 2)
        d.line((395, 28, 395, 155), '#83857f', 2)
        self.tile('concrete', 268, 28, 128, 128, 2, 2)
        # Corrugated iron, painted.
        d.rectangle((4, 164, 131, 291), '#35617e')
        for x in range(4, 132, 16):
            d.rectangle((x, 164, x + 5, 291), '#4a7c9b')
            d.rectangle((x + 11, 164, x + 15, 291), '#274a62')
        for y in (164, 228):
            d.line((4, y, 131, y), '#22404f', 2)
        self.tile('roof', 4, 164, 128, 128, 2, 2)
        d.rectangle((136, 164, 199, 227), '#86633f')
        speckle(136, 164, 64, 64, '#86633f', 14, 1500)
        for y in range(164, 228, 16):
            d.line((136, y, 199, y), '#5e432a', 2)
        self.tile('planks', 136, 164, 64, 64, 1, 1)
        # A window of four panes, a door, a heap of fish on ice, a crate's side.
        d.rectangle((206, 164, 269, 227), P['white'])
        for x in (212, 240):
            for y in (170, 198):
                d.rectangle((x, y, x + 23, y + 23), P['glass'])
                d.line((x + 3, y + 18, x + 16, y + 3), '#7ea3b3', 2)
        self.tile('window', 206, 164, 64, 64)
        d.rectangle((276, 164, 323, 259), P['navy'], P['white'], 3)
        d.rectangle((284, 172, 315, 200), P['glass'])
        d.rectangle((312, 212, 316, 220), P['yellow'])
        self.tile('door', 276, 164, 48, 96)
        d.rectangle((330, 164, 457, 227), P['ice'])
        for _ in range(64):
            x, y, s = rng.randrange(334, 440), rng.randrange(168, 220), rng.choice((-1, 1))
            c = rng.choice(('#7f98a5', '#93a9b2', '#5f7f90', '#a8b8ba'))
            d.ellipse((x, y, x + 14, y + 5), c)
            t = x + 14 if s > 0 else x
            d.polygon([(t, y + 2), (t + 4 * s, y - 1), (t + 4 * s, y + 6)], c)
        self.tile('fish', 330, 164, 128, 64, 2, 1)
        self.tile('catch', 334, 168, 60, 56)
        d.rectangle((330, 232, 393, 263), '#3e84b4')
        for y in (238, 247, 256):
            d.rectangle((336, y, 387, y + 3), '#2c6288')
        self.tile('crate', 330, 232, 64, 32)
        # The company's badge: a fish over two waves.
        x, y = 404, 28
        d.rectangle((x, y, x + 99, y + 99), P['navy'])
        d.ellipse((x + 3, y + 3, x + 96, y + 96), P['white'])
        d.ellipse((x + 8, y + 8, x + 91, y + 91), P['blue'])
        d.ellipse((x + 22, y + 32, x + 68, y + 56), P['white'])
        d.polygon([(x + 63, y + 44), (x + 82, y + 30), (x + 82, y + 58)], P['white'])
        d.ellipse((x + 31, y + 39, x + 36, y + 44), P['navy'])
        for k in (62, 72):
            for a in range(3):
                d.arc((x + 22 + a * 19, y + k, x + 41 + a * 19, y + k + 11), 0, 180, P['yellow'], 3)
        self.tile('badge', x, y, 100, 100)

    def sign(self, name, text, x, y, w, h, bg):
        self.tile(name, x, y, w, h)
        self.d.rectangle((x, y, x + w - 1, y + h - 1), P[bg], P['white'], 3)
        size = h
        while size > 6:
            font = ImageFont.truetype(str(ROOT / 'assets/fonts/DejaVuSans-Bold.ttf'), size)
            x0, y0, x1, y1 = font.getbbox(text)
            if x1 - x0 < w - 18 and y1 - y0 < h - 14:
                break
            size -= 1
        self.d.text((x + w / 2 - (x0 + x1) / 2, y + h / 2 - (y0 + y1) / 2), text, font=font, fill=P['white'])

    # ---- Faces: corners bottom left, bottom right, top right, top left, as seen from outside.
    def q(self, a, b, c, d, name):
        u0, v0, u1, v1, across, down = self.tiles[name]
        n = boats._cross(boats._sub(b, a), boats._sub(d, a))
        if not any(n):
            n = boats._cross(boats._sub(b, a), boats._sub(c, a))
        n = boats._unit(n)
        wide, high = math.dist(a, b), math.dist(a, d)
        cols = max(1, math.ceil(wide / across - 1e-6)) if across else 1
        rows = max(1, math.ceil(high / down - 1e-6)) if down else 1

        def at(s, t):    # s: 0..1 left to right, t: 0..1 bottom to top
            return tuple((a[i] * (1 - s) + b[i] * s) * (1 - t) + (d[i] * (1 - s) + c[i] * s) * t for i in range(3))
        for i in range(cols):
            s0, s1 = (i * across / wide, min(1, (i + 1) * across / wide)) if across else (0, 1)
            ue = u0 + (u1 - u0) * ((s1 - s0) * wide / across if across else 1)
            for j in range(rows):
                t0, t1 = (max(0, 1 - (j + 1) * down / high), 1 - j * down / high) if down else (0, 1)
                ve = v0 + (v1 - v0) * ((t1 - t0) * high / down if down else 1)
                self.raw('Yard', [at(s0, t0), at(s1, t0), at(s1, t1), at(s0, t1)], n, [(u0, ve), (ue, ve), (ue, v0), (u0, v0)])

    def block(self, lo, hi, name, skip='', **sides):
        """sides: px nx py ny pz nz, another tile for that face; skip: 'py ny', faces left out."""
        (x0, y0, z0), (x1, y1, z1) = lo, hi
        faces = dict(pz=((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)), nz=((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)),
                     px=((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1)), nx=((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)),
                     py=((x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0)), ny=((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)))
        for side, corners in faces.items():
            if side not in skip.split():
                self.q(*corners, sides.get(side, name))

    def bar(self, p0, p1, r, name, sides=6):
        axis = boats._unit(boats._sub(p1, p0))
        u = boats._unit(boats._cross(axis, (0, 1, 0) if abs(axis[1]) < .9 else (1, 0, 0)))
        v = boats._cross(axis, u)
        ring = [tuple(r * (math.cos(2 * math.pi * k / sides) * u[i] + math.sin(2 * math.pi * k / sides) * v[i]) for i in range(3)) for k in range(sides)]
        for k in range(sides):
            o0, o1 = ring[k], ring[(k + 1) % sides]
            add = lambda p, o: tuple(p[i] + o[i] for i in range(3))
            self.q(add(p0, o0), add(p0, o1), add(p1, o1), add(p1, o0), name)

    def drum(self, cx, cz, r0, r1, y0, y1, name, sides=12, top=None):
        for k in range(sides):
            a, b = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
            p = lambda r, t, y: (cx + r * math.sin(t), y, cz + r * math.cos(t))
            self.q(p(r0, a, y0), p(r0, b, y0), p(r1, b, y1), p(r1, a, y1), name)
            if top:
                u0, v0, u1, v1 = self.tiles[top][:4]
                pts = [(cx, y1, cz), p(r1, a, y1), p(r1, b, y1), (cx, y1, cz)]
                self.raw('Yard', pts, (0, 1, 0), [(u0 + (u1 - u0) * (.5 + (q[0] - cx) / (2 * r1)), v0 + (v1 - v0) * (.5 + (q[2] - cz) / (2 * r1))) for q in pts])

    def crates(self, x, z, layers, fish=True):
        for k in range(layers):
            o = .03 * (k % 2)
            self.block((x + o, .32 * k, z), (x + .8 + o, .32 * k + .3, z + .5), 'crate', skip='ny', py='fish' if fish and k == layers - 1 else 'navy')

    def glb(self, name):
        canvas = kit.Canvas(512, 512)
        canvas.px = pixels(self.im)
        self.materials['Yard'] = (canvas, 1, 1)
        return super().glb(name)


def hall():
    """The landing hall: two open bays where the catch comes in, the office at one end, the
    company's name over it all. The floor is y = 0, on a footing three metres deep for a slope."""
    b = Yard([('name', 'LA FIŜKOMPANIO', 504, 64, 'navy'), ('landing', 'LIVREJO DE FIŜO', 330, 40, 'blue'), ('office', 'OFICEJO', 120, 30, 'navy')])
    b.block((-8.2, -3, -5.2), (8.2, 0, 5.2), 'concrete', skip='ny')
    for z0, z1, y0, y1 in ((5.2, 6.6, 0, -.38),):          # the ramp up to the bays, and to the office
        b.q((-8.2, y1, z1), (8.2, y1, z1), (8.2, y0, z0), (-8.2, y0, z0), 'concrete')
        b.block((-8.2, -3, z0), (8.2, y1, z1), 'concrete', skip='ny nz py')
        for x, s in ((8.2, 1), (-8.2, -1)):
            pts = ((x, y1, z1), (x, y1, z0), (x, y0, z0), (x, y0, z0)) if s > 0 else ((x, y1, z0), (x, y1, z1), (x, y0, z0), (x, y0, z0))
            b.q(*pts, 'concrete')
    eaves, ridge, t = 4.2, 6.7, .2

    def wall(lo, hi, skip=''):
        """Blue to the waist, white above."""
        b.block(lo, (hi[0], 1.1, hi[2]), 'blueboards', skip='py ny ' + skip)
        b.block((lo[0], 1.1, lo[2]), hi, 'boards', skip='ny ' + skip)
    wall((-8, 0, -5), (8, eaves, -5 + t))
    wall((-8, 0, -5 + t), (-8 + t, eaves, 5), 'nz')
    wall((8 - t, 0, -5 + t), (8, eaves, 5), 'nz')
    wall((3.2, 0, 5 - t), (8 - t, eaves, 5), 'px')
    wall((3.2, 0, -5 + t), (3.2 + t, eaves, 5 - t), 'nz pz')
    for x in (-8 + t, -2.55):
        b.block((x, 0, 4.7), (x + .3, 3.5, 5), 'white', skip='ny py', px='yellow', nx='yellow')
    b.block((-8 + t, 3.5, 4.7), (3.2, eaves, 5), 'boards')
    b.block((-7.6, 3.48, 5), (3.1, 4.16, 5.06), 'white', skip='nz')
    b.q((-5.2, 3.52, 5.07), (.6, 3.52, 5.07), (.6, 4.12, 5.07), (-5.2, 4.12, 5.07), 'landing')
    # The gables and the roof, open to its rafters.
    for x, s in ((8, 1), (-8, -1), (8 - t, -1), (-8 + t, 1)):
        b.q((x, eaves, 5 * s), (x, eaves, -5 * s), (x, ridge, 0), (x, ridge, 0), 'boards')
    drop = .3    # the eaves' overhang carries on down the slope
    for s in (1, -1):
        lo, hi = (eaves - drop, 5.6 * s), (ridge + .02, 0)
        x0, x1 = (-8.4, 8.4) if s > 0 else (8.4, -8.4)
        b.q((x0, lo[0] + .12, lo[1]), (x1, lo[0] + .12, lo[1]), (x1, hi[0] + .12, 0), (x0, hi[0] + .12, 0), 'roof')
        b.q((x1, lo[0], lo[1]), (x0, lo[0], lo[1]), (x0, hi[0], 0), (x1, hi[0], 0), 'planks')
        b.q((x0, lo[0], lo[1]), (x1, lo[0], lo[1]), (x1, lo[0] + .12, lo[1]), (x0, lo[0] + .12, lo[1]), 'white')
        for e in (8.4, -8.4):
            a, c = (e, lo[0], lo[1]), (e, hi[0], 0)
            up = lambda p: (p[0], p[1] + .12, p[2])
            pts = (a, c, up(c), up(a)) if (e > 0) == (s > 0) else (c, a, up(a), up(c))
            b.q(*pts, 'white')
    for x in (-5.2, -2.4, .4):
        b.bar((x, eaves, -4.9), (x, eaves, 4.9), .09, 'timber', 4)
        b.bar((x, eaves, 0), (x, ridge - .1, 0), .07, 'timber', 4)
    b.block((-8.4, ridge + .08, -.18), (8.4, ridge + .24, .18), 'navy')
    # The name, standing on the eaves toward the sea.
    b.block((-5.6, 4.55, 5.35), (5.6, 5.95, 5.47), 'navy')
    b.q((-5.5, 4.6, 5.48), (5.5, 4.6, 5.48), (5.5, 5.9, 5.48), (-5.5, 5.9, 5.48), 'name')
    for x in (-4.6, 0, 4.6):
        b.bar((x, 5.4, 5.35), (x, 5.3, 3.0), .05, 'steel', 4)
    for s in (1, -1):
        z = .95 * s
        b.q((8.03 * s, 3.6, z), (8.03 * s, 3.6, -z), (8.03 * s, 5.5, -z), (8.03 * s, 5.5, z), 'badge')
    # The office: its door, its windows, its plate. (Shut: the boss works out in the hall.)
    b.block((4.0, 0, 5), (5.0, 2.1, 5.05), 'white', skip='nz ny', pz='door')
    b.q((4.0, 2.2, 5.03), (5.0, 2.2, 5.03), (5.0, 2.5, 5.03), (4.0, 2.5, 5.03), 'office')
    for x in (5.6, 6.7):
        b.block((x, 1.2, 5), (x + .95, 2.3, 5.05), 'white', skip='nz', pz='window')
    for x in (-6.4, -2.6, 1.2, 5.0):
        b.block((x, 1.5, -5.05), (x + 1.3, 2.7, -5), 'white', skip='pz', nz='window')
        if x < 3:
            b.q((x, 1.5, -4.79), (x + 1.3, 1.5, -4.79), (x + 1.3, 2.7, -4.79), (x, 2.7, -4.79), 'window')
    b.block((3.15, 1.2, -1), (3.2, 2.3, .6), 'white', skip='px', nx='window')
    # The catch: crates along the back, the sorting table, the ice, the scale.
    for i, high in enumerate((4, 3, 5, 2, 3)):
        b.crates(-7.6 + .95 * i, -4.7, high)
    b.crates(-7.6, -4.0, 2)
    b.block((-2.2, .78, -2.6), (.8, .9, -1.4), 'steel', py='fish')
    for x in (-2.1, .6):
        for z in (-2.5, -1.6):
            b.block((x, 0, z), (x + .1, .78, z + .1), 'steel', skip='ny py')
    b.block((1.1, 0, -4.7), (3.1, 1.0, -3.4), 'white', skip='ny', py='ice')
    b.block((1.05, 1.0, -4.75), (3.15, 1.08, -4.1), 'steel')
    b.block((-6.9, 0, 1.6), (-5.7, .16, 2.6), 'steel', skip='ny')
    b.block((-6.45, .16, 1.55), (-6.15, 1.35, 1.7), 'steel', skip='ny')
    b.drum(-6.3, 1.62, .3, .3, 1.35, 1.9, 'white', 12, 'navy')
    b.block((-6.45, 1.5, 1.93), (-6.15, 1.8, 1.96), 'yellow')
    # A net hung to dry from the beams.
    cols, rows = 16, 4
    knot = lambda i, j: (-7.4 + .33 * i, 4.15 - .3 * j - .1 * (j / rows) * math.sin(math.pi * i / cols), .9 + .05 * math.sin(i * 1.3 + j))
    for i in range(cols):
        for j in range(rows):
            p0, p1 = (knot(i, j), knot(i + 1, j + 1)) if (i + j) % 2 else (knot(i, j + 1), knot(i + 1, j))
            b.bar(p0, p1, .014, 'net', 3)
    for i in range(1, cols, 3):
        x, y, z = knot(i, rows)
        b.drum(x, z, .08, .08, y - .16, y, 'orange', 6, 'orange')
    return b


def crane():
    """The quay crane that lifts the catch out of a boat: a post, a jib reaching 6.2 m to +Z, a hand
    winch, the brail net on its hook."""
    b = Yard([('warn', 'ATENTU', 130, 32, 'red'), ('load', '2 t', 60, 32, 'navy')])
    b.block((-.6, -1.2, -.6), (.6, .35, .6), 'concrete', skip='ny')
    b.drum(0, 0, .3, .22, .35, .8, 'yellow', 10)
    b.drum(0, 0, .17, .14, .8, 5.6, 'yellow', 10, 'ink')
    for y in (2.9, 3.3, 3.7):
        b.drum(0, 0, .175, .17, y, y + .2, 'ink', 10)
    foot, tip, head = (0, 4.3, .1), (0, 5.3, 6.2), (0, 5.6, 0)
    for x in (-.14, .14):
        b.bar((x, *foot[1:]), (x * .4, *tip[1:]), .06, 'yellow', 4)
    for k in range(1, 7):
        s = k / 7
        w = .14 * (1 - .6 * s)
        y, z = 4.3 + s, .1 + 6.1 * s
        b.bar((-w, y, z), (w, y, z), .035, 'yellow', 4)
    b.bar(head, tip, .025, 'ink', 4)
    b.bar((0, 5.4, .1), (0, 4.72, 2.7), .05, 'yellow', 4)
    b.drum(0, 6.2, .1, .1, 5.12, 5.32, 'steel', 8, 'steel')
    b.block((-.32, 1.0, -.5), (.32, 1.65, -.16), 'steel')
    b.bar((-.42, 1.35, -.33), (.42, 1.35, -.33), .13, 'rope', 8)
    b.bar((.42, 1.35, -.33), (.62, 1.35, -.33), .03, 'ink', 4)
    b.bar((.6, 1.35, -.33), (.6, 1.72, -.33), .03, 'ink', 4)
    b.bar((0, 1.6, -.3), (0, 5.55, -.12), .015, 'ink', 3)
    b.block((-.3, 1.95, .17), (.3, 2.1, .19), 'red', pz='warn')
    b.block((-.17, 2.15, .17), (.17, 2.34, .19), 'navy', pz='load')
    # The hook and the brail: a ring, and a bag of net under it with the last of the fish.
    b.bar((0, 5.15, 6.2), (0, 3.5, 6.2), .015, 'ink', 3)
    b.block((-.09, 3.3, 6.12), (.09, 3.5, 6.28), 'red')
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2
        b.bar((0, 3.3, 6.2), (.5 * math.sin(a), 2.85, 6.2 + .5 * math.cos(a)), .015, 'rope', 3)
    b.drum(0, 6.2, .53, .53, 2.8, 2.88, 'steel', 12)
    b.drum(0, 6.2, .5, .53, 2.35, 2.8, 'net', 12, 'fish')
    b.drum(0, 6.2, .26, .5, 1.95, 2.35, 'net', 12)
    b.drum(0, 6.2, .02, .26, 1.8, 1.95, 'net', 12)
    return b


def gangway():
    """Planks on piles past the fish stall that fills the head of Porto Luma's jetty: 5.2 m along the
    jetty's side, a rail to seaward. Its top is y = 0."""
    b = Yard()
    b.block((-2.6, -.16, -1), (2.6, 0, .95), 'timber', py='planks', ny='planks')
    for x in (-1.9, .2, 2.3):
        b.bar((x, -9, .8), (x, -.1, .8), .14, 'timber', 6)
        b.bar((x, -9, -.6), (x, -.1, -.6), .14, 'timber', 6)
    for x in (-2.5, -.85, .8, 2.45):
        b.block((x, 0, .8), (x + .1, 1.0, .9), 'white', skip='ny')
    for y in (.5, .95):
        b.block((-2.5, y, .83), (2.55, y + .07, .88), 'white')
    return b


def gear():
    """What lies about a yard: a net on its reel, crates, floats, a coil of rope. 5 by 2 m."""
    b = Yard()
    for x in (-2.4, -.4):
        b.block((x, 0, -.75), (x + .12, .12, .75), 'timber', skip='ny')
        for z in (-.6, .6):
            b.bar((x + .06, .1, z), (x + .06, .95, 0), .05, 'timber', 4)
    b.bar((-2.35, .95, 0), (-.3, .95, 0), .05, 'steel', 6)
    b.bar((-2.15, .95, 0), (-.48, .95, 0), .5, 'net', 12)
    for x in (-2.2, -.46):
        b.bar((x, .95, 0), (x + .05, .95, 0), .68, 'blue', 14)
        for s in (0, .05):
            for k in range(14):
                a, c = 2 * math.pi * k / 14, 2 * math.pi * (k + 1) / 14
                p = lambda t: (x + s, .95 + .68 * math.cos(t), .68 * math.sin(t))
                pts = ((x + s, .95, 0), p(a), p(c)) if s else ((x + s, .95, 0), p(c), p(a))
                b.q(*pts, (x + s, .95, 0), 'blue')
    for k in range(6):
        a = k * .9
        b.drum(-1.95 + .27 * k, .5 * math.sin(a) * .3, .1, .1, 1.36, 1.54, 'orange', 6, 'orange')
    b.crates(.3, -.7, 4)
    b.crates(1.15, -.72, 3)
    b.crates(.35, -.1, 2, False)
    b.drum(2.1, .1, .24, .24, 0, .5, 'orange', 10, 'orange')
    b.drum(2.1, .1, .245, .245, .18, .3, 'white', 10)
    b.drum(1.6, .55, .22, .22, 0, .44, 'yellow', 10, 'yellow')
    b.drum(.6, .75, .34, .34, 0, .1, 'rope', 12, 'rope')
    b.drum(.6, .75, .3, .3, .1, .2, 'rope', 12, 'rope')
    return b


def trawler():
    """The company's own boat: OUTLAND's trawler in the company's blue, its name on her sides."""
    b = boats.trawler()
    b.materials['paint'] = (kit.flat(COMPANY, 5, 11), 2, 2)
    b.materials['red'] = (kit.flat((29, 63, 92), 4, 12), 2, 2)       # caps and roof in navy
    signs = Yard([('name', 'LA FIŜKOMPANIO', 504, 64, 'navy')])
    canvas = kit.Canvas(504, 64)
    canvas.px = pixels(signs.im.crop((4, 340, 508, 404)))
    b.material('name', canvas, 1, 1)
    deck = 1.05 + .4 - .7                                             # (generate_boat_models: amidships)
    deck = max(p[1] for p in b.prims['floor'][0] if abs(p[2]) < .6) if 'floor' in b.prims else deck
    for s in (1, -1):
        x, z0, z1 = 1.31 * s, -2.5, .3
        a, c = (z1, z0) if s > 0 else (z0, z1)
        b.raw('name', [(x, deck + .72, a), (x, deck + .72, c), (x, deck + 1.08, c), (x, deck + 1.08, a)], (s, 0, 0), [(0, 1), (1, 1), (1, 0), (0, 0)])
    return b


def bag():
    """The net's bag come up full, hung by its mouth at y = 0."""
    b = Yard()
    for r0, r1, y0, y1 in ((.02, .3, -1.05, -.95), (.3, .4, -.95, -.6), (.4, .3, -.6, -.28), (.3, .06, -.28, 0)):
        b.drum(0, 0, r0, r1, y0, y1, 'catch' if y1 <= -.28 else 'net', 9)
    for k in range(9):
        a = 2 * math.pi * k / 9
        p = lambda r, y, t=a: (r * math.sin(t), y, r * math.cos(t))
        pts = [p(.07, 0), p(.31, -.28), p(.41, -.6), p(.31, -.95), p(.03, -1.06)]
        for u, v in zip(pts, pts[1:]):
            b.bar(u, v, .016, 'net', 3)
    for r, y in ((.42, -.6), (.37, -.42), (.37, -.78), (.08, -.02)):
        b.drum(0, 0, r, r, y - .02, y + .02, 'net', 9)
    b.bar((0, 0, 0), (0, .5, 0), .02, 'rope', 4)
    return b


def buoy():
    """A dan buoy: it marks the far end of the net. The water is y = 0."""
    b = Yard()
    b.drum(0, 0, .1, .26, -.22, -.05, 'orange', 10)
    b.drum(0, 0, .26, .26, -.05, .1, 'orange', 10)
    b.drum(0, 0, .26, .1, .1, .26, 'orange', 10, 'orange')
    b.bar((0, -.7, 0), (0, 1.7, 0), .025, 'white', 5)
    b.q((.02, 1.25, .004), (.55, 1.38, .004), (.55, 1.52, .004), (.02, 1.68, .004), 'blue')
    b.q((.55, 1.38, -.004), (.02, 1.25, -.004), (.02, 1.68, -.004), (.55, 1.52, -.004), 'blue')
    return b


MODELS = {YARDS / 'hall.glb': hall, YARDS / 'crane.glb': crane, YARDS / 'gear.glb': gear, YARDS / 'gangway.glb': gangway, YARDS / 'trawler.glb': trawler,
          NETS / 'bag.glb': bag, NETS / 'buoy.glb': buoy}

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    check = parser.parse_args().check
    for path, make in MODELS.items():
        built = make()
        data = built.glb(path.stem)
        points = [p for prim in built.prims.values() for p in prim[0]]
        size = [f'{min(p[i] for p in points):.2f}..{max(p[i] for p in points):.2f}' for i in range(3)]
        if check:
            if not path.exists() or path.read_bytes() != data:
                raise SystemExit(f'{path.relative_to(ROOT)} is not what this script makes')
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        print(f'{path.relative_to(ROOT)}: {sum(len(p[3]) for p in built.prims.values()) // 3} triangles, {len(data) // 1024} KB, {" ".join(size)}')
