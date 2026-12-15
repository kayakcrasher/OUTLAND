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
        rows = list(csv.DictReader(f, delimiter="\t"))
    bodies = {row["id"]: row["texture"] for row in rows}
    painted = {row["id"] for row in rows if row["source"] == "verdan_bodies"}
    out = {}
    with ROSTER.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            if row["tint"] in ("", "-"):
                continue
            tint = tuple(int(row["tint"][k:k + 2], 16) for k in (1, 3, 5))
            source = bodies.get(row["body"])
            if not source:
                raise SystemExit(f"{row['id']}: unknown body {row['body']}")
            # The Verdans' own bodies (tools/generate_verdan_bodies.py) are painted for them:
            # their clothes are worn as painted.
            image = Image.open(ROOT / source)
            out[f"verdan_{row['id']}.png"] = image.convert("RGBA") if row["body"] in painted else recolour(image, tint)
    # Uniforms (not Verdans): the same recolouring for a job's clothes.
    for name, body, tint in UNIFORMS:
        out[f"{name}.png"] = recolour(Image.open(ROOT / bodies[body]), tint)
    return out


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
