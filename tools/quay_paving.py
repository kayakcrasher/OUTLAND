"""Suda Haveno descent. Uses the existing OUTLAND city kit paver and curb materials."""
from pathlib import Path
import generate_city_kit as kit

out = Path(__file__).resolve().parents[1] / 'assets/quay'
out.mkdir(exist_ok=True)


def height(z):
    # Match quay/Profile.hpp on the authored 6 m town and -29 m quay.
    d = max(0, min(142, z-1950))
    if d < 12:
        distance = d*d/24
    elif d > 130:
        distance = 130-(142-d)**2/24
    else:
        distance = d-6
    return 6-35*distance/130


def strip(name, start, end):
    b = kit.Builder()
    b.material("pavers", kit.pavers(), 3, 3)
    b.material("curb", kit.flat((150, 148, 142), 4), 3, 1)
    z = start
    while z < end:
        stop = min(end, z+0.5)
        faces = {'+y': 'pavers', '+x': 'curb', '-x': 'curb'}
        if z == start:
            faces['-z'] = 'curb'
        if stop == end:
            faces['+z'] = 'curb'
        b.box((-1.25, -.5, z), (1.25, .15, stop), faces)
        z = stop
    for points, normals, _, indices in b.prims.values():
        for i, (x, y, z) in enumerate(points):
            points[i] = (x, y+height(z), z-start)
            if normals[i][1]:
                slope = height(z+.5)-height(z-.5)
                length = (1+slope*slope)**.5
                normals[i] = (0, 1/length, -slope/length)
    (out / (name+'.glb')).write_bytes(b.glb(name))


def harbour():
    """Keep the Waterfront nets and open the back wall at the new street."""
    import waterfront_models
    original = kit.Builder.box
    openings = 0

    def box(builder, lo, hi, faces, v_origin=None):
        nonlocal openings
        if lo == (-92, 0, -23) and hi == (120, 1.1, -22.4):
            openings += 1
            # Model origin is x=180. Leave both 2.5 m sidewalks clear.
            for left, right in [(-120, 71.25), (88.75, 120)]:
                original(builder, (left, 0, -23), (right, 1.1, -22.4), faces, v_origin)
        else:
            original(builder, lo, hi, faces, v_origin)

    kit.Builder.box = box
    try:
        model = waterfront_models.quay()
    finally:
        kit.Builder.box = original
    assert openings == 1
    (out / 'fishing_quay.glb').write_bytes(model.glb('fishing_quay'))


if __name__ == '__main__':
    for a, b in zip([1928.5,1950,1962,2070,2080,2092],[1950,1962,1974,2080,2092,2106]):
        strip('walk'+str(int(a)), a, b)
    for size in (8, 4):
        name = 'front'+str(size)
        (out / (name+'.glb')).write_bytes(kit.sidewalk_strip(size,2.25).glb(name))
    crossing = kit.Builder()
    crossing.material("paint", kit.flat((238, 235, 218), 2), 1, 1)
    for x in range(-6, 6):
        crossing.box((x+.25, 0, -1), (x+.75, .01, 1), {'+y': "paint"})
    (out / 'crossing.glb').write_bytes(crossing.glb('crossing'))
    harbour()
