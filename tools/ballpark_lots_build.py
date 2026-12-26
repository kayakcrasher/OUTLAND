"""The ballparks' car parks (docs/ballpark_lots.md): one flat model, laid at all five parks.

    python3 tools/ballpark_lots_build.py            writes assets/ballpark_lots/ground/lot.glb
    python3 tools/ballpark_lots_build.py --check    says whether it is what this script makes

The plan is include/outland/world/ballpark_lots/Lots.hpp's: keep the two together. The park's model
frame, in metres: front -Z, the gate at x 0. Its own asphalt (x -30 to 30, z -76 to -52) stays as it is.
"""
import argparse
from pathlib import Path

import generate_city_kit as kit

OUT = Path(__file__).resolve().parents[1] / 'assets/ballpark_lots/ground/lot.glb'
WIDTH, LENGTH = 2.75, 5.2
ROW_1, ROW_2 = -70.9, -60.2
TOP, PAINT = .05, .08


def build():
    b = kit.Builder()
    b.material('asphalt', kit.asphalt(), 4, 4)
    b.material('paint', kit.flat((226, 224, 210), 3), 1, 1)
    b.material('kerb', kit.flat((150, 150, 144), 5), 1, 1)

    def slab(x0, z0, x1, z1, sides=()):
        b.box((x0, -.25, z0), (x1, TOP, z1), {'+y': 'asphalt', **{s: 'kerb' for s in sides}})
    # The wings, and the front lane past the park's own lot (the road in keeps its place in the middle).
    slab(30, -78.7, 68, -52.4, ('+x', '-z', '+z', '-x'))
    slab(-68, -78.7, -30, -62.9, ('-x', '-z', '+x', '+z'))
    slab(-68, -62.9, -44.3, -52.4, ('-x', '+x', '+z'))
    slab(4, -78.7, 30, -76, ('-z', '-x'))
    slab(-30, -78.7, -4, -76, ('-z', '+x'))
    b.box((-4, -.25, -76.35), (4, TOP + .005, -75.9), {'+y': 'asphalt'})      # over the joint where the road in ends

    def row(x0, count, z):
        for k in range(count + 1):
            x = x0 + WIDTH * k
            b.box((x - .08, TOP, z - LENGTH / 2), (x + .08, PAINT, z + LENGTH / 2), {'+y': 'paint'})
    row(21.2 - WIDTH / 2, 3, ROW_1)
    row(-21.2 - WIDTH * 2.5, 3, ROW_1)
    row(35.7 - WIDTH / 2, 12, ROW_1)
    row(-35.7 - WIDTH * 11.5, 12, ROW_1)
    row(35.7 - WIDTH / 2, 12, ROW_2)
    row(-46.5 - WIDTH * 5.5, 6, ROW_2)
    return b.glb('ballpark_lot')


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    args.add_argument('--check', action='store_true')
    data = build()
    if args.parse_args().check:
        raise SystemExit(0 if OUT.exists() and OUT.read_bytes() == data else f'{OUT} is not what this script makes')
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_bytes(data)
    print(OUT, len(data), 'bytes')
