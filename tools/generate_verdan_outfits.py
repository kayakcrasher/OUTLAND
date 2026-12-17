#!/usr/bin/env python3
"""Generate the Verdans' own clothes (assets/verda/characters/outfits/verdan_<id>.png).

Every Verdan in assets/verda/characters/verdans.tsv wears a PSX body from the character pack
(its `body` column); the game swaps this texture in when it draws them, so the same body on
a stranger and on Marta Kovač looks different. The texture is the body's own, with the
clothes recoloured to the Verdan's `tint`: skin, hair, eyes and the dark parts (shoes, belts,
shadows) are kept, the cloth takes the tint's hue at its own light and shade. A tint of "-"
keeps the body's own clothes (no texture is written).

    python3 tools/generate_verdan_outfits.py           # write the textures
    python3 tools/generate_verdan_outfits.py --check   # fail if the committed textures are stale
"""
import colorsys
import csv
import io
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ROSTER = ROOT / "assets/verda/characters/verdans.tsv"
MANIFEST = ROOT / "assets/verda/characters/character_manifest.tsv"
OUT = ROOT / "assets/verda/characters/outfits"


# Uniforms: (texture name, body, tint). Armilejo's clerks wear the chain's fatigues in Verdan
# green, the flag's #009900 a shade deeper so it reads as cloth.
UNIFORMS = [("armilejo_clerk", "character_16", (0, 128, 32))]


def is_skin(r, g, b):
    """Skin (and the warm browns of hair and lips): red over green over blue, warm hue."""
    if not (r > g > b) or r < 70:
        return False
    h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
    return h < 50 / 360 and .15 < s < .75


def recolour(image, tint):
    th, ts, tv = colorsys.rgb_to_hsv(*(c / 255 for c in tint))
    image = image.convert("RGBA")
    px = image.load()
    w, h = image.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0 or is_skin(r, g, b):
                continue
            _, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            if v < .16:            # black: shoes, belts, deep folds and the empty atlas
                continue
            # The cloth: the tint's hue, saturation from the tint (a little of the cloth's own),
            # brightness from the cloth (so its folds and stitching stay), toned down toward the
            # tint's own (white cloth in a dark tint comes out that dark colour, not a pastel).
            ns = min(1.0, ts * .85 + s * .15)
            nv = min(1.0, v * (.45 + .55 * tv) + .03)
            nr, ng, nb = colorsys.hsv_to_rgb(th, ns, nv)
            px[x, y] = (round(nr * 255), round(ng * 255), round(nb * 255), a)
    return image


def textures():
    with MANIFEST.open(newline="", encoding="utf-8") as f:
        bodies = {row["id"]: row["texture"] for row in csv.DictReader(f, delimiter="\t")}
    out = {}
    with ROSTER.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            if row["tint"] in ("", "-"):
                continue
            tint = tuple(int(row["tint"][k:k + 2], 16) for k in (1, 3, 5))
            source = bodies.get(row["body"])
            if not source:
                raise SystemExit(f"{row['id']}: unknown body {row['body']}")
            out[f"verdan_{row['id']}.png"] = recolour(Image.open(ROOT / source), tint)
    # Uniforms (not Verdans): the same recolouring for a job's clothes.
    for name, body, tint in UNIFORMS:
        out[f"{name}.png"] = recolour(Image.open(ROOT / bodies[body]), tint)
    out["picolando_clerk.png"] = picolando_polo(Image.open(ROOT / bodies["character_07"]))
    return out


def picolando_polo(image):
    """Picolando's counter clerks: Character_07's white polo dyed the chain's red (its folds and the
    collar's dark trim kept), the jeans, skin and hair as they are, the white trainers left white
    (they sit at the atlas's right edge, x >= 452)."""
    red = (206, 32, 28)
    th, ts, tv = colorsys.rgb_to_hsv(*(c / 255 for c in red))
    image = image.convert("RGBA")
    px = image.load()
    w, h = image.size
    for y in range(h):
        for x in range(min(w, 452)):
            r, g, b, a = px[x, y]
            if a == 0 or is_skin(r, g, b) or (160 <= x <= 350 and 40 <= y <= 88):   # (the grey belt stays grey)
                continue
            _, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            if s > .2 or v < .5:      # the jeans (blue), the trim and the shadows
                continue
            nv = min(1.0, v * .92)
            nr, ng, nb = colorsys.hsv_to_rgb(th, ts * .9, nv)
            px[x, y] = (round(nr * 255), round(ng * 255), round(nb * 255), a)
    return image


def encode(image):
    buffer = io.BytesIO()
    image.save(buffer, "PNG", optimize=True)
    return buffer.getvalue()


def main():
    check = "--check" in sys.argv
    OUT.mkdir(parents=True, exist_ok=True)
    stale = []
    made = textures()
    for name, image in made.items():
        data = encode(image)
        path = OUT / name
        if check:
            if not path.exists() or path.read_bytes() != data:
                stale.append(name)
        else:
            path.write_bytes(data)
    if stale:
        raise SystemExit("Stale Verdan outfits: " + ", ".join(stale) + f" (run {Path(__file__).name})")
    print(f"verdan outfits: {len(made)}")


if __name__ == "__main__":
    sys.exit(main())
