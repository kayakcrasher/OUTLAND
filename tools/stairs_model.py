"""Original OUTLAND switchback stair module. Coordinates in metres, Y up."""
from pathlib import Path
import json
import math
import struct

palette = dict(oak='b47949', edge='e9b877', walnut='805036', iron='254044',
               brass='d5a155', plaster='e9dec4', pine='34635b', trim='204642')
parts = {key: [] for key in palette}


def block(material, x, y, z, w, h, d, slope=0):
    # Top elevation at centre, with slope expressed as rise per metre of Z.
    vertices = [(x+i*w/2, y+j*h+k*slope*d/2, z+k*d/2)
                for k in (-1, 1) for j in (-1, 0) for i in (-1, 1)]
    for a, b, c, e in [(0, 2, 3, 1), (4, 5, 7, 6), (0, 4, 6, 2),
                       (1, 3, 7, 5), (0, 1, 5, 4), (2, 6, 7, 3)]:
        parts[material].extend(vertices[i] for i in (a, b, c, c, e, a))


run = 18 * .28
for floor in range(3):
    y = .2 + floor * 3.6
    z = run + .9 if floor == 1 else -.9
    block('walnut', 0, y-.04, z, 3.6, .16, 1.8)
    for i in range(9):
        block('oak' if i % 2 else 'edge', 0, y, z-.8+i*.2, 3.6, .04, .2)
    for side in (-1.75, 1.75):
        for i in range(9):
            block('iron', side, y+1, z-.8+i*.2, .04, 1, .04)
        block('walnut', side, y+1.04, z, .075, .06, 1.8)
        if floor == 1:
            block('trim', side, y-.2, run+.08, .1, y-.2, .16)
    if floor == 2:
        # Protect the open lane beside the arriving flight.
        x = .9
        end = 0
        for i in range(9):
            block('iron', x-.8+i*.2, y+1, end, .04, 1, .04)
        block('walnut', x, y+1.04, end, 1.8, .06, .075)

for direction in (1, -1):
    x = direction * .9
    base = .2 if direction == 1 else 3.8
    for i in range(18):
        z = run/2 + direction*(i-8.5)*.28
        y = base + (i+1)*.2
        block('walnut', x, y-.04, z, 1.8, .29, .28)
        block('oak', x, y, z+direction*.018, 1.8, .04, .244)
        block('edge', x, y, z-direction*.122, 1.8, .04, .036)
        for post in (direction*.055, direction*1.75):
            block('iron', post, y+.97, z, .034, .97, .034)
            if i in (0, 17):
                block('brass', post, y+1.04, z, .074, .12, .074)
    for post in (direction*.055, direction*1.75):
        block('iron', post, base+2.15, run/2, .038, .05, run, direction*.2/.28)
        block('walnut', post, base+2.9, run/2, .076, .074, run, direction*.2/.28)

# Finished back wall, with a painted dado and brass chair rail.
block('plaster', -1.86, 9.8, run/2, .12, 9.8, run+3.6)
for i in range(5):
    block('trim', -1.79, 9.8, i*1.8-1, .035, 9.8, .072)
for mat, top, height, depth in [('plaster', 9.8, 9.8, .1), ('pine', 4.95, 1.15, .13),
                                ('brass', 4.99, .04, .14), ('trim', 3.94, .14, .15)]:
    block(mat, 0, top, run+1.85, 3.6, height, depth)


def chunk(tag, data):
    return struct.pack('<I4s', len(data), tag) + data


binary = bytearray()
views, accessors, materials, primitives = [], [], [], []
for index, (name, points) in enumerate(parts.items()):
    rgb = bytes.fromhex(palette[name])
    materials.append(dict(name=name, pbrMetallicRoughness=dict(
        baseColorFactor=[v/255 for v in rgb] + [1], metallicFactor=0)))
    normals = []
    for i in range(0, len(points), 3):
        a, b, c = points[i:i+3]
        u = [b[j]-a[j] for j in range(3)]
        v = [c[j]-a[j] for j in range(3)]
        n = [u[j-2]*v[j-1]-u[j-1]*v[j-2] for j in range(3)]
        normals.extend([[k/math.hypot(*n) for k in n]]*3)
    for values in (points, normals):
        views.append(dict(buffer=0, byteOffset=len(binary), byteLength=12*len(values)))
        accessors.append(dict(bufferView=len(views)-1, componentType=5126, count=len(values),
                              type='VEC3', min=list(map(min, zip(*values))), max=list(map(max, zip(*values)))))
        for vec in values:
            binary.extend(struct.pack('<3f', *vec))
    primitives.append(dict(attributes=dict(POSITION=index*2, NORMAL=index*2+1), material=index))

doc = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0)],
           meshes=[dict(primitives=primitives)], materials=materials, accessors=accessors,
           bufferViews=views, buffers=[dict(byteLength=len(binary))])
header = json.dumps(doc, separators=(',', ':')).encode()
body = chunk(b'JSON', header + b' '*(-len(header) % 4)) + chunk(b'BIN\0', binary)
target = Path(__file__).resolve().parents[1] / 'assets/stairs/switchback.glb'
target.write_bytes(struct.pack('<4sII', b'glTF', 2, len(body)+12) + body)
