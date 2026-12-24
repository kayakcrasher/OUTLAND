"""Build only the optional Suda display models from OUTLAND's own geometry."""
import argparse
import math
from pathlib import Path

import generate_boat_models as boats
import generate_city_kit as kit


def skiffs():
    b = boats.rowing_boat()
    for pos, normals, uv, indices in b.prims.values():
        n = len(pos)
        pos[:] = [(x + side, y, z) for side in (-.94, .94) for x, y, z in pos]
        normals *= 2
        uv *= 2
        indices.extend([i + n for i in indices])
    return b


def quay():
    b = kit.fishing_quay()
    for name in ('net', 'net_brown'):
        del b.prims[name]  # replace both panels and restore the heap below
    b.material('cork', kit.flat((220, 137, 55), 10), 1, 1)
    for k in range(4):
        x = 62 + k * 7
        mat = 'net' if k % 2 else 'net_brown'
        b.solid((x + .5, 0, 11), (x + 2.5, .35, 12.4), mat)
        for z, rows in [(10.07, 9), (13.07, 7)]:
            def point(u, v):
                return (x + .2 + u * .265, 2.3 - .2*v - .24*math.sin(math.pi*u/20), z)

            # Diagonal strands share knots, with a shallow sag between posts.
            for col in range(20):
                for row in range(rows):
                    a, c = (row, row+1) if (col+row)%2 else (row+1, row)
                    boats.face(b, mat, [point(col, a-.07), point(col, a+.07),
                                        point(col+1, c+.07), point(col+1, c-.07)], both=True)
            for u, post in [(0, x+.07), (20, x+5.67)]:
                for v in (0, rows):
                    boats.rod(b, mat, point(u, v), (post, point(u, v)[1], z), .025)
            for u in range(0, 20, 2):
                boats.rod(b, mat, point(u, 0), point(u+2, 0), .026)
                px, py, pz = point(u+1, 0)
                b.solid((px-.07, py-.045, pz-.045), (px+.07, py+.045, pz+.045), 'cork')
    return b


def models():
    for name, colour in [('blue', (32, 90, 151)), ('green', (25, 111, 93)), ('yellow', (211, 142, 35))]:
        b = boats.trawler()
        b.materials['paint'] = (kit.flat(colour, 5, 11), 2, 2)
        yield 'trawler_' + name, b
    yield 'rowing_boats', skiffs()
    # The last two wooden parts are the shipped oars (four spar faces and
    # six blade faces each). The player boat draws these at the rowlocks.
    active = boats.rowing_boat()
    pos, normals, uv, indices = active.prims['wood']
    if not all(abs(x) > .73 and y > .45 for x, y, z in pos[-80:]):
        raise ValueError('Unexpected stowed oar geometry')
    for values in (pos, normals, uv):
        del values[-80:]
    del indices[-120:]
    assert max(indices) < len(pos)
    yield 'active_skiff', active
    yield 'fishing_quay', quay()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    check = parser.parse_args().check
    folder = Path(__file__).resolve().parents[1] / 'assets/waterfront'
    if not check:
        folder.mkdir(parents=True, exist_ok=True)
    for name, builder in models():
        path = folder / (name + '.glb')
        data = builder.glb(name)
        if check:
            if path.read_bytes() != data:
                raise SystemExit(f'Outdated model: {path}')
        else:
            path.write_bytes(data)
        print(name, len(data))
