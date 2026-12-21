"""Keep OUTLAND's jetty, remove the four baked hulls for runtime moorings."""
from pathlib import Path
import generate_city_kit as kit


def deck_only():
    # The jetty builder appends the boats as a single contiguous set of
    # primitives. Keep all deck furniture and piles outside that block.
    saved = kit.fishing_boat
    kit.fishing_boat = lambda *args: None
    try:
        b = kit.fishers_jetty()
    finally:
        kit.fishing_boat = saved
    # The only remaining white part at the waterline is the old rowboat.
    p, n, uv, indices = b.prims['white']
    kept = [i for i, (_, y, _) in enumerate(p) if y > 9]
    assert len(p) - len(kept) == 24
    remap = {old: new for new, old in enumerate(kept)}
    b.prims['white'] = ([p[i] for i in kept], [n[i] for i in kept],
                        [uv[i] for i in kept], [remap[i] for i in indices if i in remap])
    return b


if __name__ == '__main__':
    output = Path(__file__).resolve().parents[1] / 'assets/repairs/fishers_jetty.glb'
    output.write_bytes(deck_only().glb('fishers_jetty'))
