#!/usr/bin/env python3
"""Generate the Policio's Super Cop suit (assets/verda/characters/outfits/super_cop_suit.png).

A repaint of Character_17_Police's texture (the uniformed officer, the player's own on duty), worn
on that body (game::wardrobe::super_cop_look): the uniform becomes one armoured body suit.

  - The cloth, shirt and trousers alike, turned a deep tactical navy (its folds kept), with a
    Verdan green stripe down each side of the chest and back.
  - The bare forearms and the neck covered by the suit, the hands in black gloves; the head as it is.
  - Armour plates over the chest and the back, a shade lighter, with webbing rows across the chest.
  - The badge and the shoulder patches kept.
  - Across the back, under the collar: VERDA over POLICO in reflective white, and the Verdan flag
    below them.

On this texture (the same layout as Character_05's) the shirt's front panel lies on its side
(its collar toward +x) and the back panel upside down (its collar toward +y).

    python3 tools/generate_super_cop_suit.py           # write the texture
    python3 tools/generate_super_cop_suit.py --check   # fail if the committed texture is stale
"""
import colorsys
import io
import sys
from pathlib import Path

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from generate_gang_outfits import verda_flag, stamp  # noqa: E402
from generate_verdan_outfits import is_skin  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets/verda/characters/psx/textures/Character_17_Police.png"
OUT = ROOT / "assets/verda/characters/outfits/super_cop_suit.png"

SUIT = (24, 30, 44)            # the suit's navy, at the cloth's own light
PLATE = (52, 62, 82, 255)      # the armour plates
PLATE_EDGE = (16, 20, 30, 255)
WEBBING = (30, 36, 50, 255)
GREEN = (0, 150, 60, 255)
WHITE = (240, 242, 236, 255)

# The head, ears and face stay as they are (boxes on the texture: x0, y0, x1, y1).
HEAD = [(410, 75, 512, 195), (0, 190, 102, 310), (140, 350, 172, 392), (235, 412, 276, 448)]
# The hands (bare skin islands): gloved.
HANDS = [(25, 0, 105, 66), (115, 0, 195, 66), (400, 15, 490, 72), (435, 305, 490, 398)]
BACK = (392, 0)                # the back panel's centre line (x); the collar is toward +y
FRONT_PLATE = (8, 62, 132, 196)   # the chest plate on the front panel (collar toward +x)
BACK_PLATE = (338, 212, 446, 346)

# A 5 x 7 block font, for the letters the suit needs.
GLYPHS = {
    "V": ["10001", "10001", "10001", "10001", "01010", "01010", "00100"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "I": ["11111", "00100", "00100", "00100", "00100", "00100", "11111"],
    "C": ["01111", "10000", "10000", "10000", "10000", "10000", "01111"],
}


def word(text, cell, colour, outline=(10, 12, 18, 255)):
    """`text` in block letters, `cell` pixels to a font dot, upright, with a dark outline."""
    gap = cell
    w = len(text) * 5 * cell + (len(text) - 1) * gap + 2 * cell
    h = 7 * cell + 2 * cell
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for pass_, fill, grow in ((0, outline, cell // 2 or 1), (1, colour, 0)):
        for i, ch in enumerate(text):
            x0 = cell + i * (5 * cell + gap)
            for row, bits in enumerate(GLYPHS[ch]):
                for col, bit in enumerate(bits):
                    if bit == "1":
                        x, y = x0 + col * cell, cell + row * cell
                        d.rectangle([x - grow, y - grow, x + cell - 1 + grow, y + cell - 1 + grow], fill=fill)
    return im


def inside(x, y, boxes):
    return any(x0 <= x < x1 and y0 <= y < y1 for x0, y0, x1, y1 in boxes)


def suit(base):
    image = base.convert("RGBA").copy()
    px = image.load()
    sh, ss, sv = colorsys.rgb_to_hsv(*(c / 255 for c in SUIT))
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = px[x, y]
            if a == 0 or inside(x, y, HEAD):
                continue
            h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            if is_skin(r, g, b) or (r > b + 25 and v > .45):
                # Bare skin: gloved hands, the suit over the arms and neck.
                if inside(x, y, HANDS):
                    k = .35 + .4 * v
                    px[x, y] = (round(18 * k), round(18 * k), round(20 * k), a)
                else:
                    nv = .16 + .35 * v
                    nr, ng, nb = colorsys.hsv_to_rgb(sh, ss, nv)
                    px[x, y] = (round(nr * 255), round(ng * 255), round(nb * 255), a)
                continue
            if v > .5:                     # the badge and the shoulder patches (silver, gold, blue and red)
                continue
            if v < .06:                    # the empty atlas
                continue
            nv = min(1.0, .05 + v * .8)
            nr, ng, nb = colorsys.hsv_to_rgb(sh, ss, nv)
            px[x, y] = (round(nr * 255), round(ng * 255), round(nb * 255), a)
    mask = image.split()[3]
    plates = Image.new("RGBA", image.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(plates)
    # The chest plate (on its side: collar toward +x), webbing rows across it, green side stripes.
    x0, y0, x1, y1 = FRONT_PLATE
    d.rounded_rectangle([x0, y0, x1, y1], radius=10, fill=PLATE, outline=PLATE_EDGE, width=3)
    for k in range(4):
        x = x0 + 14 + k * 13
        d.rectangle([x, y0 + 16, x + 6, y1 - 16], fill=WEBBING)
    d.rectangle([x0, y0 - 1, x1 + 30, y0 + 4], fill=GREEN)
    d.rectangle([x0, y1 - 4, x1 + 30, y1 + 1], fill=GREEN)
    # The back plate (upside down: collar toward +y) and its stripes.
    x0, y0, x1, y1 = BACK_PLATE
    d.rounded_rectangle([x0, y0, x1, y1], radius=10, fill=PLATE, outline=PLATE_EDGE, width=3)
    d.rectangle([x0 - 6, y0, x0 - 1, 360], fill=GREEN)
    d.rectangle([x1 + 1, y0, x1 + 6, 360], fill=GREEN)
    # Keep the plates on the cloth: the badge and patches show through, nothing on the empty atlas.
    keep = Image.new("L", image.size, 0)
    kp, bp, mp = keep.load(), base.convert("RGBA").load(), mask.load()
    for y in range(image.height):
        for x in range(image.width):
            r, g, b, a = bp[x, y]
            h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            if mp[x, y] and not (v > .5 and not is_skin(r, g, b) and not r > b + 25):
                kp[x, y] = 255
    image.paste(plates, (0, 0), Image.composite(plates.split()[3], Image.new("L", image.size, 0), keep))
    # Across the back, upright (the panel is upside down, so turned 180): VERDA, POLICO, the flag.
    stamp(image, word("VERDA", 2, WHITE), (BACK[0], 334), 180)
    stamp(image, word("POLICO", 2, WHITE), (BACK[0], 313), 180)
    stamp(image, verda_flag(64), (BACK[0], 272), 180)
    # The chest: POLICO beside the badge, on its side like the panel.
    stamp(image, word("POLICO", 1, WHITE), (112, 88), -90)
    return image


def main():
    data = io.BytesIO()
    suit(Image.open(SOURCE)).save(data, "PNG", optimize=True)
    data = data.getvalue()
    if "--check" in sys.argv:
        if not OUT.exists() or OUT.read_bytes() != data:
            raise SystemExit(f"Stale outfit {OUT.name}: run {Path(__file__).name}")
        return
    OUT.write_bytes(data)
    print(f"wrote {OUT.relative_to(ROOT)}: {len(data)} bytes")


if __name__ == "__main__":
    main()
