"""Append tapered horizontal sections to OUTLAND vertex-colour mesh buffers."""

import math


def shade(colour, factor):
    return tuple(min(255, round(c * factor)) for c in colour[:3]) + colour[3:]


def panel(data, points, colour, outward):
    pos, normals, colours, indices = data
    a, b = [[p[i] - points[0][i] for i in range(3)] for p in points[1:3]]
    n = [a[i - 2] * b[i - 1] - a[i - 1] * b[i - 2] for i in range(3)]
    if sum(x * y for x, y in zip(n, outward)) < 0:
        points = points[::-1]
        n = [-x for x in n]
    length = math.hypot(*n)
    base = len(pos)
    pos.extend(points)
    normals.extend([tuple(x / length for x in n)] * len(points))
    colours.extend([colour if len(colour) == 4 else colour + (255,)] * len(points))
    for j in range(1, len(points) - 1):
        indices.extend((base, base + j, base + j + 1))


def shell(data, sections, colour, centre=0):
    """Each section specifies height, half width, rear Z, front Z and corner inset."""

    def ring(y, w, rear, front, r):
        assert 0 < r < min(w, (front - rear) / 2)
        return [
            (centre + x, y, z)
            for x, z in (
                (w - r, front),
                (w, front - r),
                (w, rear + r),
                (w - r, rear),
                (r - w, rear),
                (-w, rear + r),
                (-w, front - r),
                (r - w, front),
            )
        ]

    rings = [ring(*s) for s in sections]
    panel(data, rings[0], shade(colour, 0.55), (0, -1, 0))
    panel(data, rings[-1], shade(colour, 1.12), (0, 1, 0))
    directions = (
        (0, 0, 1),
        (1, 0, 1),
        (1, 0, 0),
        (1, 0, -1),
        (0, 0, -1),
        (-1, 0, -1),
        (-1, 0, 0),
        (-1, 0, 1),
    )
    for k, (a, b) in enumerate(zip(rings, rings[1:])):
        for i, d in enumerate(directions):
            light = (0.77 if k == 0 and len(rings) > 2 else 1.0) * (1.1 if i % 2 else 0.95)
            panel(data, [a[i - 1], a[i], b[i], b[i - 1]], shade(colour, light), d)
