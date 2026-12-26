"""Square paving tiles for the pavements pass's fills (docs/pavements.md, BUG-051/053/056).

Cut from OUTLAND's own 4 m pavement strip, as tools/sidewalks_pieces.py cuts its lengths: the same
pavers, the same 15 cm top and 50 cm buried skirt, the texture scaled with the piece so the pavers keep
their size. Five sizes tile any gap on a half-metre grid with few pieces; the quarter-metre one trims the edges.

    python3 tools/paving_fill_pieces.py          writes assets/paving-fill/tile_*.glb
    python3 tools/paving_fill_pieces.py --check  fails if the committed tiles differ from a fresh cut
"""
import json
import struct
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = (root / 'assets/verda/city/ground/sidewalk_strip_4.glb').read_bytes()
size = struct.unpack_from('<I', source, 12)[0]
SIZES = {'tile_0_25': .25, 'tile_0_5': .5, 'tile_1': 1, 'tile_2': 2, 'tile_4': 4, 'tile_8': 8}


def cut(side):
    doc = json.loads(source[20:20+size])
    data = bytearray(source[28+size:])
    for mesh in doc['meshes']:
        for primitive in mesh['primitives']:
            attrs = primitive['attributes']
            for attr, dims, scale in [('POSITION', 3, (side/4, 1, side/2.5)),
                                      ('TEXCOORD_0', 2, (side/4, side/2.5))]:
                acc = doc['accessors'][attrs[attr]]
                view = doc['bufferViews'][acc['bufferView']]
                base = view.get('byteOffset', 0) + acc.get('byteOffset', 0)
                for i in range(acc['count']):
                    off = base + i*view.get('byteStride', dims*4)
                    for j, factor in enumerate(scale):
                        value, = struct.unpack_from('<f', data, off+j*4)
                        struct.pack_into('<f', data, off+j*4, factor*value)
                for key in ('min', 'max'):
                    if key in acc:
                        acc[key] = [x*s for x, s in zip(acc[key], scale)]
    header = json.dumps(doc, separators=(',', ':')).encode()
    header += b' ' * (-len(header) % 4)
    return (struct.pack('<4sIII4s', b'glTF', 2, 28+len(header)+len(data), len(header), b'JSON')
            + header + struct.pack('<I4s', len(data), b'BIN\0') + data)


if __name__ == '__main__':
    dest = root / 'assets/paving-fill'
    check = '--check' in sys.argv
    if not check:
        dest.mkdir(exist_ok=True)
    bad = []
    for name, side in SIZES.items():
        blob = cut(side)
        path = dest / (name + '.glb')
        if check:
            if not path.is_file() or path.read_bytes() != blob:
                bad.append(path.name)
        else:
            path.write_bytes(blob)
    if bad:
        sys.exit('paving fill tiles differ from a fresh cut: ' + ', '.join(bad))
    print('checked' if check else 'wrote', len(SIZES), 'tiles in', dest.relative_to(root))
