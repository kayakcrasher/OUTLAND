#!/usr/bin/env python3
"""OUTLAND's own hatchback, the Verda Popolo: a small, rounded people's car. Pass --check to verify it.

An original design, drawn from the numbers below and nothing else: a domed two-tone roof, soft wings
over the wheels, round lamps and Verda's green star on the nose. No maker's badge, name or panel is
copied. Metres, Y up and +Z forward; one vertex-coloured draw call, smooth-shaded.
"""
import csv
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_truck_model import glb, wheel

ROOT = Path(__file__).resolve().parents[1]
BODY = ROOT / "assets/verda/vehicles/runtime/hatchback_body.glb"

PAINT = (104, 158, 142)     # the factory colour, a soft sea green; the game's repaint finds it by area
CREAM = (236, 226, 200)
DARK, RUBBER = (20, 23, 26), (26, 27, 29)     # (dark enough that a repaint never takes the trim for the paint)
CHROME, SHADOW = (190, 199, 206), (112, 122, 130)
GLASS = (30, 58, 74, 165)
LAMP, AMBER, RED, STAR = (255, 247, 214), (255, 168, 40), (196, 24, 26), (0, 140, 66)
SEAT = (120, 84, 58)


def smoothstep(a, b, x):
    t = min(1.0, max(0.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


class Mesh:
    """Faces in groups; within a group, neighbours less than 50 degrees apart share a smooth normal."""

    def __init__(self):
        self.faces = []
        self.group = 0

    def next(self):
        self.group += 1

    def face(self, points, colour, outward):
        points = [tuple(map(float, p)) for p in points]
        points = [p for i, p in enumerate(points) if math.dist(p, points[i - 1]) > 1e-5]
        if len(points) < 3:
            return
        n = [0.0, 0.0, 0.0]     # (Newell: right for a slightly bent quad too)
        for p, q in zip(points, points[1:] + points[:1]):
            for i in range(3):
                n[i] += (p[i - 2] - q[i - 2]) * (p[i - 1] + q[i - 1])
        size = math.hypot(*n)
        if size < 1e-9:
            return
        if sum(a * b for a, b in zip(n, outward)) < 0:
            points, n = points[::-1], [-x for x in n]
        colour = tuple(min(255, max(0, round(c))) for c in colour)
        self.faces.append((self.group, points, colour if len(colour) == 4 else colour + (255,), tuple(x / size for x in n), size))

    def grid(self, rows, colour, outward, closed=False):
        """Quads between rows of points. `colour(i, j)`: the cell's colour, or None to leave it open."""
        for i, (a, b) in enumerate(zip(rows, rows[1:])):
            count = len(a) if closed else len(a) - 1
            for j in range(count):
                k = (j + 1) % len(a)
                c = colour(i, j) if callable(colour) else colour
                if c is None:
                    continue
                quad = [a[j], a[k], b[k], b[j]]
                self.face(quad, c, outward([sum(p[n] for p in quad) / 4 for n in range(3)]))

    def box(self, x, y, z, dx, dy, dz, colour):
        self.next()
        for axis in range(3):
            for side in (-1, 1):
                u, v = [i for i in range(3) if i != axis]
                size, at = (dx / 2, dy / 2, dz / 2), (x, y, z)
                points = []
                for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    p = list(at)
                    p[axis] += side * size[axis]
                    p[u] += a * size[u]
                    p[v] += b * size[v]
                    points.append(p)
                out = [0, 0, 0]
                out[axis] = side
                self.face(points, tuple(c * (1.08 if axis == 1 and side > 0 else .94 if axis == 0 else 1) for c in colour[:3]) + colour[3:], out)

    def round(self, at, out, rings, colours, segments=12, squash=1.0):
        """A turned part facing `out` (+1 or -1 along Z): rings of (radius, how far out)."""
        self.next()
        x, y, z = at
        circle = [[(x + r * math.cos(k * math.tau / segments), y + squash * r * math.sin(k * math.tau / segments), z + out * d)
                   for k in range(segments)] for r, d in rings]
        for i, (a, b) in enumerate(zip(circle, circle[1:])):
            self.next()
            self.grid([a, b], colours[i], lambda c: (c[0] - x, c[1] - y, out * .06), closed=True)
        self.next()
        self.face(circle[-1], colours[-1], (0, 0, out))

    def buffers(self):
        def key(p):
            return tuple(round(v * 2000) for v in p)
        around = {}
        for group, points, _, n, size in self.faces:
            for p in points:
                around.setdefault((group, key(p)), []).append((n, size))
        positions, normals, colours, indices, seen = [], [], [], [], {}
        # (The glass goes last, so that what is behind it is already drawn.)
        for group, points, colour, n, _ in sorted(self.faces, key=lambda f: f[2][3] < 255):
            corner = []
            for p in points:
                total = [0.0, 0.0, 0.0]
                for other, size in around[(group, key(p))]:
                    if sum(a * b for a, b in zip(n, other)) > .64:
                        total = [t + o * size for t, o in zip(total, other)]
                length = math.hypot(*total)
                normal = tuple(round(t / length, 3) for t in total)
                index = seen.setdefault((key(p), normal, colour), len(positions))
                if index == len(positions):
                    positions.append(tuple(round(v, 4) for v in p))
                    normals.append(normal)
                    colours.append(colour)
                corner.append(index)
            for k in range(1, len(corner) - 1):
                indices.extend((corner[0], corner[k], corner[k + 1]))
        return positions, normals, colours, indices


def size():
    with (ROOT / "assets/verda/vehicles/vehicle_manifest.tsv").open() as source:
        return next(r for r in csv.DictReader(source, delimiter="\t") if r["id"] == "hatchback")


def mesh(row):
    """The body's buffers, for the manifest's `row` of sizes."""
    end, w = float(row["length"]) / 2, float(row["width"]) / 2
    floor, roof, radius = float(row["body_offset"]), float(row["height"]), float(row["wheel_radius"])
    rear_axle, front_axle = float(row["rear_z"]), float(row["front_z"])
    axles, seat = (rear_axle, front_axle), float(row["seat_z"])
    m = Mesh()

    # ---- The lower body: sections along the car, their ends drawn in to a rounded nose and tail.
    tip, arch, waist = end - .115, radius + .055, .88

    def shape(z):
        nose, tail = smoothstep(.95, tip, z), smoothstep(-1.45, -tip, z)
        draw = 1 - max(0, 1 - (tip - abs(z)) / .74) ** 2.2 * (.27 if z > 0 else .25)      # plan: rounder at the ends
        gap = min(abs(z - a) for a in axles)
        wing = max(0, 1 - (gap / .60) ** 2) ** 1.4
        side = (w - .080) * draw + .080 * wing * (.55 + .45 * draw)
        low = radius + math.sqrt(max(0, arch * arch - gap * gap)) if gap < arch else floor + .05 * max(nose, tail)
        shoulder = waist - .115 * nose ** 1.8 - .110 * tail ** 1.6 + .040 * wing
        crown = waist + .085 - .175 * nose ** 2.1 - .13 * tail ** 1.6     # the bonnet's middle, between the wings
        return side, max(low, floor), max(shoulder, low + .07), crown

    def section(z, s):
        x, low, top, crown = shape(z)
        h = top - low
        return [(s * a, b, z) for a, b in (
            (x - .26, low), (x - .030, low), (x - .004, low + min(.05, h * .16)),
            (x + .010, low + h * .38), (x, low + h * .66), (x - .030, low + h * .86),
            (x - .080, top + .004), (x - .150, top + .002), (x - .225, top - .016), (x * .45, crown - .014), (0, crown))]

    cuts = {-tip, tip, -.40, .20, .74}
    for s in (-1, 1):
        cuts.update(s * (tip - d) for d in (.05, .13, .24, .42))
    for axle in axles:
        cuts.update(axle + arch * math.cos(k * math.pi / 8) for k in range(9))
        cuts.update((axle - arch - .015, axle + arch + .015))
    cuts = sorted({round(z, 5) for z in cuts if abs(z) <= tip})
    for s in (-1, 1):
        rows = [section(z, s) for z in cuts]

        def skin(i, j):
            mid = (cuts[i] + cuts[i + 1]) / 2
            under = any(abs(mid - a) < arch + .012 for a in axles)
            if j >= 8 and cuts[i] >= -1.60 and cuts[i + 1] <= .75:      # (open under the cabin)
                return None
            if j == 0:
                return RUBBER
            if j == 1:      # the arches' lips and the sills
                return tuple(c * .62 for c in PAINT) if under else SHADOW
            return tuple(c * (.93 if j == 2 else 1.0) for c in PAINT)
        m.group = 1
        m.grid(rows, skin, lambda c: (s * (1 if c[1] < waist - .06 else .25), .1 if c[1] < .55 else 1 if c[1] > waist - .06 else .3, 0))
        # Inside each arch, so there is no daylight through the car.
        m.next()
        for axle in axles:
            curve = [(axle + arch * math.cos(k * math.pi / 5), radius + arch * math.sin(k * math.pi / 5)) for k in range(6)]
            x = shape(axle)[0]
            m.grid([[(s * (x - .02), y, z) for z, y in curve], [(s * (x - .36), y, z) for z, y in curve]], DARK,
                   lambda c: (0, radius - c[1], axle - c[2]))
            m.face([(s * (x - .36), y, z) for z, y in curve], DARK, (s, 0, 0))
    # The rounded ends, closed.
    for s in (-1, 1):
        ring = [section(s * tip, 1), section(s * tip, -1)]
        m.group = 1
        outline = ring[0][1:] + ring[1][1:-1][::-1]
        x, low, top, crown = shape(tip * s)
        inner = [outline] + [[(p[0] * a, mid + (p[1] - mid) * b, s * (tip + d)) for p in outline]
                             for mid in ((low + crown) / 2,) for a, b, d in ((.95, .90, .026), (.80, .68, .041))]
        m.grid(inner, PAINT, lambda c: (c[0], (c[1] - (low + top) / 2) * 2, s), closed=True)
        m.face(inner[-1], PAINT, (0, 0, s))
    m.box(0, floor + .035, 0, 2 * w - .52, .07, 2 * tip - .30, RUBBER)

    # ---- The cabin: rounded outlines stacked from the waist to the roof, then the dome.
    foot, top = waist - .012, roof - .105
    SIDE, CORNER, END = 6, 4, 4      # cells along each side, round each corner and across each end
    # The posts between the windows along a side, as shares of its length.
    stops = [0, .10, .43, .475, .885, .955, 1]

    def outline(y, half, back, front, corner, bow):
        """Round the car from the rear of the right side: points, with what each cell is."""
        r, points = corner, []
        for s, order in ((1, 1), (-1, -1)):
            side = [(s * half, y, back + r + (front - back - 2 * r) * t) for t in stops]
            points += side if order > 0 else side[::-1]
            z0, z = (front, 1) if s > 0 else (back, -1)
            for k in range(1, CORNER):
                a = k / CORNER * math.pi / 2
                points.append((s * (half - r + r * math.cos(a)), y, z0 - z * r + z * r * math.sin(a)))
            for k in range(END + 1):
                t = 1 - 2 * k / END
                points.append((s * (half - r) * t, y, z0 + z * bow * (1 - t * t)))
            for k in range(1, CORNER):
                a = (1 - k / CORNER) * math.pi / 2
                points.append((-s * (half - r + r * math.cos(a)), y, z0 - z * r + z * r * math.sin(a)))
        return points

    def level(t):
        """The cabin's outline a share `t` of the way up from the waist to the gutter."""
        points = outline(foot + (top - foot) * t, (w - .105) - .125 * t ** 1.4, -1.88 + .66 * t ** 2.5, .90 - .50 * t ** 1.45,
                         .22 + .10 * t, .065)
        # The roof is an arch from the screen to the tail, so its edge falls away both ways.
        return [(x, y - .095 * t * ((z + .22) / 1.0) ** 2, z) for x, y, z in points]

    steps = [0, .12, .36, .66, .92, 1]
    rings = [level(t) for t in steps]
    kinds = []
    for s in (1, -1):
        side = ["post", "glass", "post", "glass", "post", "post"]
        kinds += side if s > 0 else side[::-1]
        kinds += ["post"] + ["glass"] * (CORNER - 1) + ["glass"] * END + ["glass"] * (CORNER - 1) + ["post"]
    assert len(kinds) == len(rings[0]), (len(kinds), len(rings[0]))

    def cabin(i, j):
        tail = rings[0][j][2] < -1.45      # (the back glass is set high in the hatch)
        if kinds[j] == "glass" and (2 if tail else 1) <= i < len(steps) - 2:
            return GLASS
        return CREAM if i == len(steps) - 2 else PAINT
    m.group = 2
    m.grid(rings, cabin, lambda c: (c[0], .15, c[2] + .35), closed=True)
    # The dome over it, drawn in ring by ring.
    centre = (0, (-1.22 + .40) / 2)
    dome = [rings[-1]]
    for share, rise in ((.94, .044), (.78, .080), (.45, .102)):
        dome.append([(p[0] * share, top + (p[1] - top) * share + rise, centre[1] + (p[2] - centre[1]) * share) for p in rings[-1]])
    m.grid(dome, CREAM, lambda c: (c[0], 1.0, c[2] - centre[1]), closed=True)
    m.face(dome[-1], CREAM, (0, 1, 0))
    # A chrome gutter under the roof, and the bright line at the waist.
    m.next()
    for y0, y1, out, t in ((-.010, .010, .012, .925), (-.006, .014, .010, .065)):
        base = level(t)
        ring = [[(p[0] + (out if p[0] > 0 else -out) * (abs(p[0]) > .05), p[1] + y, p[2] + (out if p[2] > centre[1] else -out)) for p in base] for y in (y0, y1)]
        m.grid(ring, CHROME, lambda c: (c[0], 0, c[2] + .4), closed=True)

    # ---- Its face: round lamps in the wings, a slim bright grille with the star between them.
    nose = tip + .041
    for s in (-1, 1):
        m.round((s * .535, .690, tip - .100), 1, ((.142, 0), (.138, .120), (.116, .138), (.108, .128), (.060, .150)),
                (PAINT, CHROME, SHADOW, LAMP, LAMP), 12)
        m.round((s * .500, .500, tip + .015), 1, ((.052, 0), (.048, .035)), (CHROME, AMBER), 8)
        m.round((s * .545, .690, -tip + .070), -1, ((.086, 0), (.082, .110), (.068, .122)), (PAINT, CHROME, RED), 10, 1.25)
        m.round((s * .545, .640, -tip - .053), -1, ((.040, 0), (.036, .010)), (AMBER, AMBER), 6)
    m.box(0, .690, nose + .004, .60, .100, .018, DARK)
    for y in (.652, .690, .728):
        m.box(0, y, nose + .016, .60, .011, .012, CHROME)
    m.round((0, .692, nose + .010), 1, ((.088, 0), (.088, .022), (.076, .026)), (CHROME, CHROME, (244, 244, 238)), 12)
    star = []
    for k in range(10):
        r, a = (.066 if k % 2 == 0 else .027), math.pi / 2 + k * math.pi / 5
        star.append((r * math.cos(a), .692 + r * math.sin(a), nose + .0385))
    m.next()
    for k in range(10):
        m.face([(0, .692, nose + .0385), star[k], star[(k + 1) % 10]], STAR, (0, 0, 1))
    # The hatch: its handle, number plate and exhaust.
    m.box(0, .770, -nose - .006, .26, .028, .022, CHROME)
    m.box(.42, floor + .032, -tip + .03, .055, .050, .20, SHADOW)
    for s in (-1, 1):
        m.box(0, .555, s * (nose + .008), .40, .092, .012, (240, 240, 232))
        m.box(0, .555, s * (nose + .0145), .27, .040, .003, DARK)

    # ---- Bumpers: bright bars bent round the corners, with two uprights each.
    for s in (-1, 1):
        reach = end - .012
        plan = [(-w + .015, reach - .36), (-w + .035, reach - .17), (-w + .16, reach - .045), (-.34, reach), (0, end),
                (.34, reach), (w - .16, reach - .045), (w - .035, reach - .17), (w - .015, reach - .36)]
        bar = []
        for y, back in ((.375, .045), (.390, .008), (.425, 0), (.460, .008), (.475, .045)):
            bar.append([(x * (1 - back * .5), y, s * (z - back)) for x, z in plan])
        m.next()
        m.grid(bar, lambda i, j: CHROME if i in (1, 2) else SHADOW, lambda c: (c[0] * .5, (c[1] - .425) * 6, s))
        for x in (-.34, .34):
            m.box(x, .432, s * (end - .030), .052, .150, .060, CHROME)

    # ---- Along the sides: door lines, handles, a bright strip, mirrors, the filler cap.
    def on_side(z, y, s, out=.004):
        points = section(z, s)[2:7]
        for p, q in zip(points, points[1:]):
            if p[1] <= y <= q[1]:
                t = (y - p[1]) / (q[1] - p[1])
                return (p[0] + (q[0] - p[0]) * t + s * out, y, z)
        return (points[-1][0] + s * out, y, z)

    def line(s, path, width, colour, out=.008):
        """A thin strip laid on the side, along `path` (z, y)."""
        m.next()
        fine = []
        for (z0, y0), (z1, y1) in zip(path, path[1:]):
            count = max(1, math.ceil(math.hypot(z1 - z0, y1 - y0) / .14))
            fine += [(z0 + (z1 - z0) * k / count, y0 + (y1 - y0) * k / count) for k in range(count)]
        for (z0, y0), (z1, y1) in zip(fine, fine[1:] + path[-1:]):
            length = math.hypot(z1 - z0, y1 - y0)
            dz, dy = -(y1 - y0) / length * width / 2, (z1 - z0) / length * width / 2
            m.face([on_side(z0 + dz, y0 + dy, s, out), on_side(z1 + dz, y1 + dy, s, out),
                    on_side(z1 - dz, y1 - dy, s, out), on_side(z0 - dz, y0 - dy, s, out)], colour, (s, 0, 0))
    edge = tuple(c * .50 for c in PAINT)
    door_back, door_front = -.40, .74
    for s in (-1, 1):
        line(s, [(door_back, .87), (door_back, .60), (door_back + .03, .42)], .011, edge)
        line(s, [(door_front, .87), (door_front, .60), (door_front - .03, .42)], .011, edge)
        line(s, [(door_back + .03, .42), (.17, .42), (door_front - .03, .42)], .011, edge)
        line(s, [(-.52, .585), (door_back, .585), (.10, .585), (door_front, .585), (.90, .585)], .022, CHROME, .012)
        x, y, z = on_side(door_back + .15, .765, s)
        m.box(x + s * .012, y, z, .026, .026, .150, CHROME)
        m.box(s * (w - .005), .985, .60, .150, .022, .026, CHROME)
        m.round((s * (w + .050), 1.015, .585), 1, ((.064, -.015), (.058, .030), (.030, .050)), (CHROME, CHROME, CHROME), 8)
        m.round((s * (w + .050), 1.015, .572), -1, ((.064, 0), (.058, .004)), (CHROME, (96, 124, 142)), 8)
    x, y, z = on_side(-1.62, .76, 1)
    m.box(x - .004, y, z, .012, .105, .105, CHROME)
    # The bonnet's edge and its middle rib, and the wipers.
    m.next()
    for s in (-1, 1):
        rib = [z for z in cuts if .96 < z < tip - .05]
        for z0, z1 in zip(rib, rib[1:]):
            a, b = section(z0, s), section(z1, s)
            pa, pb = [a[8][i] * .55 + a[9][i] * .45 for i in range(3)], [b[8][i] * .55 + b[9][i] * .45 for i in range(3)]
            m.face([(pa[0], pa[1] + .004, z0), (pa[0] - s * .011, pa[1] + .005, z0), (pb[0] - s * .011, pb[1] + .005, z1), (pb[0], pb[1] + .004, z1)],
                   edge, (0, 1, 0))
    m.box(0, waist + .052, 1.16, .030, .014, .30, CHROME)
    lower, upper = level(.14), level(.42)
    glass_front = 7 + CORNER - 1      # (the first point across the front)
    for k in (1, 3):
        a, b = lower[glass_front + k], upper[glass_front + k - 1 + 0]
        m.next()
        m.face([(a[0] - .009, a[1], a[2] + .012), (a[0] + .009, a[1], a[2] + .012), (b[0] + .009, b[1], b[2] + .012), (b[0] - .009, b[1], b[2] + .012)],
               DARK, (0, .4, 1))

    # ---- Inside, seen through the glass.
    m.next()
    open_cuts = [z for z in cuts if -1.60 <= z <= .75]      # (where the body's top is left open)
    ends = (open_cuts[0], 1), (open_cuts[-1], -1)
    m.face([(s * .66, waist - .050, z) for s, z in ((1, ends[0][0]), (1, ends[1][0]), (-1, ends[1][0]), (-1, ends[0][0]))],
           RUBBER, (0, 1, 0))
    for z, facing in ends:      # bulkheads, from the floor up to the bonnet and the tail
        m.next()
        for s in (-1, 1):
            edge_points = section(z, s)[5:]
            for a, b in zip(edge_points, edge_points[1:]):
                m.face([a, b, (b[0], waist - .06, z), (a[0], waist - .06, z)], RUBBER, (0, 0, facing))
    for i in range(1, len(steps) - 2):      # the pillars' inner faces
        for j, kind in enumerate(kinds):
            if kind == "post":
                k = (j + 1) % len(kinds)
                quad = [[p[0] * .985, p[1], p[2] * .995] for p in (rings[i][j], rings[i][k], rings[i + 1][k], rings[i + 1][j])]
                m.face(quad, SHADOW, (-quad[0][0], 0, -quad[0][2] - .4))
    m.box(0, waist + .010, .60, 1.06, .080, .20, RUBBER)
    for s in (-1, 1):
        m.box(s * .35, waist - .02, seat - .235, .44, .34, .11, SEAT)
        m.box(s * .35, waist + .225, seat - .255, .25, .13, .08, SEAT)
    m.box(0, waist - .06, -.98, 1.14, .30, .12, SEAT)
    data = m.buffers()
    # The game stands a body on its lowest point and centres it, so both have to come out exact.
    low, high = [[pick(p[i] for p in data[0]) for i in range(3)] for pick in (min, max)]
    assert abs(low[1] - floor) < 1e-3 and abs(high[1] - roof) < .02, (low, high)
    assert abs(low[0] + high[0]) < 1e-3 and abs(low[2] + high[2]) < 1e-3 and abs(high[2] - end) < 1e-3, (low, high)
    # The paint shop recolours whatever covers the most, near-black aside (VehicleRenderer.cpp): the body.
    areas = {}
    for _, _, colour, _, size in m.faces:
        if sum(colour[:3]) >= 90 and colour[3] >= 250:
            areas[colour[:3]] = areas.get(colour[:3], 0) + size
    assert max(areas, key=areas.get) == PAINT, areas
    return data


def build(row=None):
    return glb(mesh(row or size()), "verda_popolo", True)


def preview(row=None):
    """The whole car on its wheels, for the world builder's catalogue."""
    row = row or size()
    positions, normals, colours, indices = [list(part) for part in mesh(row)]
    tyre, across = wheel(classic=True), 2 * float(row["wheel_radius"])
    for z in (float(row["front_z"]), float(row["rear_z"])):
        for x in (-float(row["track"]) / 2, float(row["track"]) / 2):
            indices += [len(positions) + i for i in tyre[3]]
            positions += [(p[0] * across + x, p[1] * across, p[2] * across + z) for p in tyre[0]]
            normals += tyre[1]
            colours += tyre[2]
    return glb((positions, normals, colours, indices), "verda_popolo", True)


if __name__ == "__main__":
    data = build()
    if "--check" in sys.argv:
        if not BODY.exists() or BODY.read_bytes() != data:
            raise SystemExit(f"Stale model {BODY.name}: run {Path(__file__).name}")
    else:
        out = Path(sys.argv[1]) if len(sys.argv) > 1 else BODY
        out.write_bytes(data)
        print(f"wrote {out}: {len(data)} bytes")
