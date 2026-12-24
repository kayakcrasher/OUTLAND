#!/usr/bin/env python3
"""The new coast's own pieces (docs/coast.md), from OUTLAND's city kit materials (standard library only).

Writes assets/coast/*.glb: the high bridge to the town islet (a 60 m span, one with its pier, and the abutment
where it meets the land) and the islet's stone quay. Every texture is drawn by tools/generate_city_kit.py;
nothing is downloaded. Units: metres, Y up.

The bridge keeps 41 m clear over the water under its girders: by Verdan law a bridge over open water
leaves room for the largest ship to pass beneath it (the maintainer, 2026-12-24; Porto Luma's cargo ship
stands 32 m from keel to mast).

Frames: a span runs along +Z from its start (z = 0) to z = 60, its deck's top at y = 0, the road's middle
on x = 0. The pier stands under a span's start, its cap under the girder. The quay's face is at z = 0,
the sea to -Z, its top at y = 0.

Run: python3 tools/coast_models.py [--check]
"""
import argparse
from pathlib import Path
import sys

import generate_city_kit as kit

OUT = Path(__file__).resolve().parents[1] / "assets/coast"

SPAN = 60.0              # metres between piers
LANE, FOOTWAY = 3.5, 1.5
ROAD_HALF = LANE                             # two lanes, one each way
DECK_HALF = ROAD_HALF + FOOTWAY + .4         # 5.4: parapets on the edges
GIRDER = 4.0                                 # the box girder's depth under the deck's top
DOWN = 58.0                                  # a pier from the girder down to the sea floor (deck 45 m up, floor 8 m down, and some)


def materials(b):
    b.material("road", kit.asphalt([(0, 250, 8, 262, (226, 226, 214))]), 7.0, 6.0)
    b.material("footway", kit.setts(), 1.2, 1.2)
    b.material("concrete", kit.concrete_panel(), 4.0, 4.0)
    b.material("coping", kit.limestone((176, 172, 164), 1013), 1.2, 1.2)
    b.material("rail", kit.flat((52, 98, 70), 4), 1, 1)        # Verdan green
    b.material("iron", kit.flat((34, 36, 38), 3), 1, 1)


def bridge_span():
    """A 60 m span of the high bridge: the road, a footway either side behind a kerb, parapets with a
    green rail along their tops, and the concrete box girder beneath."""
    b = kit.Builder()
    materials(b)
    L = SPAN
    b.box((-ROAD_HALF, -.15, 0), (ROAD_HALF, 0, L), {'+y': "road"})
    for side in (-1, 1):
        x0, x1 = sorted((side * ROAD_HALF, side * (ROAD_HALF + FOOTWAY)))
        b.box((x0, -.15, 0), (x1, .15, L), {'+y': "footway", '-x' if side > 0 else '+x': "coping"})
        p0, p1 = sorted((side * (DECK_HALF - .4), side * DECK_HALF))
        b.solid((p0, -.15, 0), (p1, 1.05, L), "coping")
        # The rail on posts above the parapet.
        b.solid((p0 + .1, 1.25, 0), (p1 - .1, 1.35, L), "rail")
        for z in range(0, int(L) + 1, 3):
            b.solid((p0 + .14, 1.05, min(z, L - .12)), (p1 - .14, 1.25, min(z + .12, L)), "rail")
    # The girder: a deep box under the middle, the deck's wings over it.
    b.box((-DECK_HALF, -.7, 0), (DECK_HALF, -.15, L), {'-y': "concrete", '-x': "concrete", '+x': "concrete"})
    b.box((-3.6, -GIRDER, 0), (3.6, -.7, L), {'-y': "concrete", '-x': "concrete", '+x': "concrete"})
    return b


def bridge_span_pier():
    """A span with its pier under its start: two concrete columns down to the sea floor, joined by a cap
    and a tie beam (every span but the first; built in, the pier is drawn as far off as the deck)."""
    b = bridge_span()
    top = -GIRDER
    b.solid((-4.6, top - 2.2, -1.6), (4.6, top, 1.6), "concrete")
    for x in (-3.0, 3.0):
        b.solid((x - 1.25, -DOWN, -1.25), (x + 1.25, top - 2.2, 1.25), "concrete")
    b.solid((-3.0, -26, -.8), (3.0, -24.2, .8), "concrete")
    return b


def bridge_abutment():
    """Where the bridge meets the land: a concrete seat the span's end rests on, wing walls back into
    the bank, the road and footways carried on over it for 8 m."""
    b = kit.Builder()
    materials(b)
    b.box((-ROAD_HALF, -.15, -8), (ROAD_HALF, 0, 0), {'+y': "road"})
    for side in (-1, 1):
        x0, x1 = sorted((side * ROAD_HALF, side * (ROAD_HALF + FOOTWAY)))
        b.box((x0, -.15, -8), (x1, .15, 0), {'+y': "footway"})
        p0, p1 = sorted((side * (DECK_HALF - .4), side * DECK_HALF))
        b.solid((p0, -.15, -8), (p1, 1.05, 0), "coping")
        b.solid((p0 + .1, 1.25, -8), (p1 - .1, 1.35, 0), "rail")
        # The wing walls, down into the bank.
        w0, w1 = sorted((side * DECK_HALF, side * (DECK_HALF + .8)))
        b.solid((w0, -14, -10), (w1, .2, 0), "concrete")
    b.solid((-DECK_HALF, -14, -1.5), (DECK_HALF, -.15, 0), "concrete")            # the seat's face
    b.solid((-DECK_HALF, -14, -10), (DECK_HALF, -.6, -1.5), "concrete")           # its body, under the road
    return b


def islet_quay():
    """The town islet's quay: 60 m of granite setts along a stone wall down into the berth, a coping
    on its edge, bollards and ladders."""
    b = kit.Builder()
    materials(b)
    b.material("wall", kit.ashlar(1011), 2.4, 2.4)
    hx, deep = 30.0, 22.0
    b.box((-hx, -.4, 0), (hx, 0, deep), {'+y': "footway", '-x': "wall", '+x': "wall"})
    b.solid((-hx, -.25, 0), (hx, .14, 1.0), "coping")
    b.box((-hx, -9, -.6), (hx, -.25, 0), {'-z': "wall", '-x': "wall", '+x': "wall"})
    b.box((-hx, -9, 0), (-hx + .01, -.4, deep), {'-x': "wall"})
    b.box((hx - .01, -9, 0), (hx, -.4, deep), {'+x': "wall"})
    for x in range(-27, 28, 9):
        b.ring("iron", x, .55, 0, .22, .14, .7, sides=10, top_cap=True)              # bollards
    for x in (-18.0, 18.0):
        for y in range(-8, 0):
            b.solid((x - .4, y + .1, -.75), (x + .4, y + .16, -.68), "iron")        # ladder rungs
        for dx in (-.42, .38):
            b.solid((x + dx, -8.5, -.78), (x + dx + .04, .1, -.66), "iron")
    return b


PIECES = {
    "bridge_span": bridge_span,
    "bridge_span_pier": bridge_span_pier,
    "bridge_abutment": bridge_abutment,
    "islet_quay": islet_quay,
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="verify the committed files instead of writing")
    check = parser.parse_args().check
    stale = 0
    for name, build in PIECES.items():
        b = build()
        data = b.glb(name)
        path = OUT / f"{name}.glb"
        if check:
            same = path.is_file() and path.read_bytes() == data
            stale += not same
            if not same:
                print(f"{path.name}: out of date")
            continue
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        points = [p for prim in b.prims.values() for p in prim[0]]
        lo = [min(p[i] for p in points) for i in range(3)]
        hi = [max(p[i] for p in points) for i in range(3)]
        triangles = sum(len(prim[3]) // 3 for prim in b.prims.values())
        print(f"{name:16} x {lo[0]:7.2f}..{hi[0]:7.2f}  y {lo[1]:6.2f}..{hi[1]:6.2f}  z {lo[2]:7.2f}..{hi[2]:7.2f}  {triangles:5} tris  {len(data) // 1024:4} KB")
    if check:
        print("Coast models:", "stale" if stale else "up to date")
    return 1 if stale else 0


if __name__ == "__main__":
    sys.exit(main())
