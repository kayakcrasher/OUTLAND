"""Cut exact infill and porch lengths from OUTLAND's own 4 m strip."""
import json
from pathlib import Path
import struct

root = Path(__file__).resolve().parents[1]
source = (root / 'assets/verda/city/ground/sidewalk_strip_4.glb').read_bytes()
size = struct.unpack_from('<I', source, 12)[0]


def make(name, length, depth=2.5):
    doc = json.loads(source[20:20+size])
    data = bytearray(source[28+size:])
    for mesh in doc['meshes']:
        for primitive in mesh['primitives']:
            attrs = primitive['attributes']
            for attr, dims, scale in [('POSITION', 3, (length/4, 1, depth/2.5)),
                                      ('TEXCOORD_0', 2, (length/4, depth/2.5))]:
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
    dest = root / 'assets/sidewalks'
    dest.mkdir(exist_ok=True)
    (dest / (name+'.glb')).write_bytes(
        struct.pack('<4sIII4s', b'glTF', 2, 28+len(header)+len(data), len(header), b'JSON')
        + header + struct.pack('<I4s', len(data), b'BIN\0') + data)


if __name__ == '__main__':
    make('one', 1)
    make('short', 1.5)
    make('three', 3)
    make('porch', 8.85, 1.6)
