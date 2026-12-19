"""Vehicle sheet metal in metres, Y up and +Z forward."""

import csv
import math
from pathlib import Path

import generate_bus_model as kit

WHITE, DARK, SILVER = (234, 238, 240), (18, 23, 28), (157, 172, 187)
RED, GOLD, GREEN = (216, 36, 32), (255, 185, 40), (15, 144, 72)
GLASS = (22, 51, 72, 155)
# Paint, shoulder height, crown height, rear glass foot and top, windshield top and foot.
STYLE = {
    "sedan": ((145, 33, 47), 0.87, 1.44, -1.72, -1.06, 0.22, 1.02),
    "wagon": ((87, 119, 76), 0.88, 1.47, -2.22, -1.96, 0.28, 1.08),
    "muscle": ((28, 54, 148), 0.83, 1.30, -1.99, -1.06, 0.07, 0.91),
    "green_hand_gt": (WHITE, 0.79, 1.22, -1.84, -0.98, 0.04, 1.09),
    "police": ((25, 43, 84), 0.87, 1.38, -1.79, -1.09, 0.33, 1.08),
    "highway_patrol": ((119, 76, 49), 0.87, 1.38, -1.77, -1.12, 0.30, 1.05),
    "interceptor": ((36, 42, 53), 0.82, 1.28, -2.05, -1.06, 0.16, 1.14),
    "pizza": (RED, 0.87, 1.46, -1.91, -1.59, 0.26, 1.14),
    "truck": ((166, 39, 34), 1.15, 1.96, -0.92, -0.81, 0.29, 0.94),
    "van": (WHITE, 1.18, 2.05, 0.85, 0.88, 1.85, 2.42),
    "flatbed": ((226, 105, 22), 1.16, 2.03, 1.02, 1.06, 2.00, 2.63),
    "ambulance": (WHITE, 1.13, 1.92, 0.76, 0.81, 1.71, 2.28),
}


def tone(c, k):
    return tuple(min(255, round(x * k)) for x in c[:3]) + c[3:]


def body(name):
    path = Path(__file__).resolve().parents[1] / "assets/verda/vehicles/vehicle_manifest.tsv"
    with path.open() as source:
        row = next(r for r in csv.DictReader(source, delimiter="\t") if r["id"] == name)
    end = float(row["length"]) / 2
    w = float(row["width"]) / 2
    floor = float(row["body_offset"])
    radius = float(row["wheel_radius"])
    axles = [float(row[k]) for k in ("rear_z", "front_z")]
    seat = float(row["seat_z"])
    paint, belt, roof, back, rear, front, screen = STYLE[name]
    police = name in ("police", "highway_patrol", "interceptor")
    fast = name in ("muscle", "interceptor", "green_hand_gt")
    cargo = name in ("ambulance", "van")
    accent = (200, 166, 112) if name == "highway_patrol" else WHITE
    kit.boxes.clear()
    pos, normals, colours, indices = [], [], [], []

    def face(pts, c, outward):
        u, v = [[p[i] - pts[0][i] for i in range(3)] for p in pts[1:3]]
        n = [u[i - 2] * v[i - 1] - u[i - 1] * v[i - 2] for i in range(3)]
        if sum(a * b for a, b in zip(n, outward)) < 0:
            pts = pts[::-1]
            n = [-x for x in n]
        length = math.hypot(*n)
        start = len(pos)
        pos.extend(pts)
        normals.extend([tuple(x / length for x in n)] * len(pts))
        colours.extend([c if len(c) == 4 else c + (255,)] * len(pts))
        for k in range(1, len(pts) - 1):
            indices.extend((start, start + k, start + k + 1))

    def block(x, y, z, dx, dy, dz, c):
        kit.box(x - dx / 2, x + dx / 2, y - dy / 2, y + dy / 2, z - dz / 2, z + dz / 2, c)

    # Loft panels through sections at the circular arch lips and rounded ends.
    arch, tip = radius + 0.052, end - 0.045
    cuts = {-tip, tip, 0, back, screen}
    for s in (-1, 1):
        cuts.update(s * (tip - d) for d in (0.055, 0.145, 0.29, 0.47))
    for axle in axles:
        cuts.update(axle + arch * math.cos(i * math.pi / 14) for i in range(15))
        cuts.update((axle - arch - 0.018, axle + arch + 0.018))
    cuts = sorted(set(round(z, 6) for z in cuts))

    def section(z):
        gap = min(abs(z - a) for a in axles)
        curve = max(0, 1 - (tip - abs(z)) / 0.50) ** 2
        flare = max(0, 1 - (gap / 0.66) ** 2)
        x = w - 0.028 + 0.046 * flare - 0.16 * curve
        low = radius + math.sqrt(max(0, arch**2 - gap**2)) if gap < arch + 0.001 else floor
        nose = max(0, (z - screen) / (tip - screen))
        top = belt + 0.034 * flare - (0.18 if fast else 0.115) * nose**1.5 - 0.055 * curve
        return x, low, max(top, low + 0.055)

    def profile(z, s):
        x, y, t = section(z)
        h = t - y
        return [
            (s * a, b, z)
            for a, b in (
                (x - 0.30, y),
                (x - 0.02, y),
                (x, y + min(0.04, h * 0.14)),
                (x + 0.008, y + h * 0.42),
                (x, y + h * 0.73),
                (x - 0.02, t - min(0.048, h * 0.13)),
                (x - 0.073, t - 0.013),
                (x - 0.16, t),
                (0, t + 0.022),
            )
        ]

    for z0, z1 in zip(cuts, cuts[1:]):
        mid = (z0 + z1) / 2
        side = accent if police and abs(mid) < 0.93 else paint
        for s in (-1, 1):
            a, b = profile(z0, s), profile(z1, s)
            for i, k in enumerate((0.52, 0.63, 0.78, 0.94, 1, 1.18, 1.09, 1.04)):
                c = side if i < 6 else paint
                if i == 0 or (i == 1 and min(abs(mid - j) for j in axles) < arch + 0.018):
                    c = DARK
                if i == 7 and name == "truck" and mid < back:
                    c = (62, 61, 59)
                face(
                    [a[i], a[i + 1], b[i + 1], b[i]],
                    tone(c, k),
                    (s, -1 if i == 0 else 1 if i >= 6 else 0, 0),
                )
            if (mid > screen or mid < back) and name in (
                "muscle",
                "green_hand_gt",
                "pizza",
                "highway_patrol",
            ):
                stripe = GREEN if name == "green_hand_gt" else GOLD if name == "highway_patrol" else WHITE
                face(
                    [
                        (s * u, section(z)[2] + 0.026 - 0.03 * u, z)
                        for z, u in ((z0, 0.035), (z0, 0.19), (z1, 0.19), (z1, 0.035))
                    ],
                    stripe,
                    (0, 1, 0),
                )
    block(0, floor + 0.042, 0, 2 * w - 0.65, 0.084, 2 * tip - 0.24, DARK)
    for s in (-1, 1):
        x, y, t = section(s * tip)
        block(0, (t + floor) / 2, s * (tip - 0.035), 2 * x + 0.01, t - floor, 0.08, paint)
        block(0, floor + 0.078, s * (end - 0.06), 2 * x + 0.09, 0.148, 0.12, DARK if fast else SILVER)
        h = t - 0.117
        if s < 0:
            # Wraparound rear lamps, inset tailgate panel and a central latch.
            block(0, h, -tip - 0.015, 1.17 * x, 0.135, 0.034, DARK if fast else tone(paint, 0.62))
            block(0, h, -tip - 0.035, 0.185, 0.036, 0.013, SILVER)
            for j in (-1, 1):
                block(
                    j * 0.433 * x, h, -tip - 0.036, x * 0.26, 0.080, 0.012, RED if fast else (168, 20, 22)
                )
                if fast:
                    block(j * 0.55, floor + 0.062, -end + 0.025, 0.145, 0.082, 0.05, (16, 18, 22))
        if s > 0:
            block(0, h, tip + 0.012, x * 1.06, 0.19, 0.025, DARK)
            for dy in (-0.056, 0, 0.056):
                block(0, h + dy, tip + 0.028, x * 0.95, 0.012, 0.01, SILVER)
        for j in (-1, 1):
            block(j * x * 0.774, h, s * (tip + 0.016), x * 0.41, 0.137, 0.038, DARK)
            block(
                j * x * 0.755,
                h + 0.012,
                s * (tip + 0.037),
                x * 0.33,
                0.086,
                0.013,
                (255, 246, 209) if s > 0 else RED,
            )
            block(j * x * 0.945, h, s * (tip + 0.038), 0.045, 0.084, 0.012, GOLD)
        block(0, floor + 0.094, s * (end - 0.006), 0.35, 0.089, 0.012, WHITE)

    # Tapered cabin with a curved crown, glass set between the pillars.
    trim = accent if police or name == "pizza" else paint
    base, cap = w - 0.102, w - (0.28 if fast else 0.226)
    bottom, top = belt - 0.016, roof - 0.078
    for s in (-1, 1):
        for z, u, d in ((back, rear, 1), (screen, front, -1)):
            face(
                [
                    (s * base, bottom, z),
                    (s * cap, top, u),
                    (s * cap, top, u + d * 0.083),
                    (s * base, bottom, z + d * 0.105),
                ],
                tone(trim, 0.85),
                (s, 0, 0),
            )
        face(
            [
                (s * base, bottom, back + 0.105),
                (s * cap, top, rear + 0.083),
                (s * cap, top, front - 0.083),
                (s * base, bottom, screen - 0.105),
            ],
            GLASS,
            (s, 0, 0),
        )
        if not fast and back < -0.95:
            z = seat - 0.26
            face(
                [
                    (s * (base + 0.004), bottom, z),
                    (s * (cap + 0.004), top, z - 0.06),
                    (s * (cap + 0.004), top, z + 0.02),
                    (s * (base + 0.004), bottom, z + 0.08),
                ],
                DARK,
                (s, 0, 0),
            )
        for j, (x0, x1, y0, y1) in enumerate(
            (
                (cap, cap - 0.04, top, roof - 0.041),
                (cap - 0.04, cap - 0.15, roof - 0.041, roof - 0.015),
                (cap - 0.15, 0, roof - 0.015, roof),
            )
        ):
            face(
                [(s * x0, y0, rear), (s * x1, y1, rear), (s * x1, y1, front), (s * x0, y0, front)],
                tone(trim, (0.87, 1.17, 1.06)[j]),
                (s, 1, 0),
            )
        # Wing mirrors and door hardware.
        block(s * (w - 0.036), belt + 0.079, screen - 0.31, 0.225, 0.083, 0.125, DARK)
        block(s * (w + 0.009), belt + 0.083, screen - 0.375, 0.12, 0.053, 0.009, SILVER)
        block(s * section(seat - 0.19)[0], belt - 0.126, seat - 0.19, 0.043, 0.032, 0.16, SILVER)
        block(s * 0.39, belt + 0.044, seat - 0.244, 0.40, 0.286, 0.105, (48, 48, 49))
        block(s * 0.39, belt + 0.199, seat - 0.244, 0.236, 0.133, 0.112, (43, 43, 47))
    for s, z, u in ((-1, back, rear), (1, screen, front)):
        face([(-base, bottom, z), (-cap, top, u), (cap, top, u), (base, bottom, z)], GLASS, (0, 0, s))
        face(
            [
                (-cap, top, u),
                (-cap + 0.04, roof - 0.041, u),
                (-cap + 0.15, roof - 0.015, u),
                (0, roof, u),
                (cap - 0.15, roof - 0.015, u),
                (cap - 0.04, roof - 0.041, u),
                (cap, top, u),
            ],
            trim,
            (0, 0, s),
        )
    block(0, belt + 0.012, screen - 0.49, base * 1.42, 0.052, 0.13, DARK)
    if police:
        block(0, roof + 0.017, -0.32, 1.17, 0.05, 0.228, DARK)
        for s in (-1, 1):
            block(s * 0.31, roof + 0.083, -0.32, 0.55, 0.087, 0.19, RED if s > 0 else (34, 106, 245))
    if name == "muscle":
        block(0, 0.86, 1.39, 0.52, 0.125, 0.59, tone(paint, 0.82))
        block(0, 0.885, 1.69, 0.46, 0.042, 0.019, DARK)
    if name == "green_hand_gt":
        for s in (-1, 1):
            block(s * 0.53, 1, -1.98, 0.05, 0.37, 0.15, DARK)
            block(s * 0.91, 1.154, -1.98, 0.04, 0.13, 0.285, GOLD)
        block(0, 1.16, -1.98, 1.82, 0.062, 0.247, GREEN)
    if name == "wagon":
        for s in (-1, 1):
            block(s * 0.49, 1.48, -0.84, 0.049, 0.04, 2.08, DARK)
            block(s * (w - 0.014), 0.591, -0.045, 0.058, 0.19, 1.54, (132, 81, 49))
    if name == "pizza":
        block(0, 1.57, -0.4, 0.744, 0.24, 1.02, (255, 232, 146))
        for j in range(10):
            block(0, 1.73, -1.1 + 0.15 * j, 1.28 - 0.12 * j, 0.103, 0.151, GOLD)
        block(0, 1.78, -1.22, 1.34, 0.16, 0.15, (185, 104, 32))
        for x, z in ((-0.28, -0.98), (0.21, -0.88), (0, -0.53), (0.038, -0.11)):
            block(x, 1.79, z, 0.176, 0.03, 0.16, RED)
        for s in (-1, 1):
            for j in range(10):
                for k in range(2):
                    block(
                        s * (w - 0.015),
                        0.54 + 0.135 * k,
                        -0.67 + 0.14 * j,
                        0.056,
                        0.134,
                        0.14,
                        GOLD if (j + k) % 2 else DARK,
                    )
    if name == "truck":
        for s in (-1, 1):
            block(
                s * (w - 0.14),
                belt + 0.071,
                (back - tip) / 2 + 0.09,
                0.097,
                0.178,
                tip + back - 0.18,
                paint,
            )
        block(0, belt + 0.062, -tip + 0.18, 2 * w - 0.23, 0.192, 0.105, paint)
    if name == "flatbed":
        for s in (-1, 1):
            for z in (-2.57, -1.54, -0.46, 0.62):
                block(s * (w - 0.11), 1.36, z, 0.063, 0.50, 0.066, DARK)
            block(s * (w - 0.11), 1.54, -0.97, 0.064, 0.078, 3.48, DARK)
        block(0, 1.196, -0.944, 1.80, 0.08, 3.53, (145, 89, 49))
    if cargo:
        # Radiused shoulders across the cargo roof.
        height = 2.65 if name == "ambulance" else 2.62
        z0, z1 = -tip + 0.065, back + 0.03
        outline = [
            (w - 0.06, belt - 0.11),
            (w - 0.06, height - 0.175),
            (w - 0.084, height - 0.085),
            (w - 0.155, height - 0.023),
            (w - 0.25, height),
        ]
        ring = outline + [(-x, y) for x, y in reversed(outline)]
        for s, z in ((-1, z0), (1, z1)):
            face([(x, y, z) for x, y in ring], tone(WHITE, 0.84), (0, 0, s))
        for i, ((x, y), (a, b)) in enumerate(zip(ring, ring[1:])):
            face(
                [(x, y, z0), (a, b, z0), (a, b, z1), (x, y, z1)],
                tone(WHITE, (0.91, 0.97, 1.04, 1.08, 1.1, 1.08, 1.04, 0.97, 0.91)[i]),
                (x, 1, 0),
            )
        block(0, 1.81, z0 - 0.015, 0.025, 1.26, 0.035, DARK)
        block(0, 1.46, z0 - 0.023, 0.25, 0.05, 0.052, DARK)
        if name == "ambulance":
            for dx, dy in ((0.42, 0.116), (0.116, 0.42)):
                block(0.44, 1.47, z0 - 0.037, dx, dy, 0.05, RED)
        for s in (-1, 1):
            block(s * (w - 0.058), 1.34, (z0 + z1) / 2, 0.019, 0.168, z1 - z0, GREEN)
            block(s * 0.42, 1.90, z0 - 0.016, 0.71, 0.55, 0.045, (35, 54, 67))
            if name == "ambulance":
                for dy, dz in ((0.56, 0.176), (0.176, 0.56)):
                    block(s * (w - 0.05), 1.97, -1.18, 0.02, dy, dz, RED)
                block(s * 0.79, 2.43, z1 + 0.034, 0.278, 0.142, 0.071, RED)
    # Keep one vertex-coloured draw call for the body.
    p, n, c, i = kit.mesh()
    return p + pos, n + normals, c + colours, i + [j + len(p) for j in indices]
