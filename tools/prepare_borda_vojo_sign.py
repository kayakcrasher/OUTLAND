#!/usr/bin/env python3
"""Cut the Borda vojo road sign's textures out of its concept painting.

The painting (assets/source/borda_vojo/concept.png) shows the sign at a slight angle by the coast
road. This squares the board up and writes the textures generate_city_kit.py wraps round the model
(assets/verda/city/country/borda_vojo_sign.glb):

  face.png   the painted board, 1024 x 512, squared up; the model's outline (BORDA_VOJO_TOP and
             BORDA_VOJO_BOTTOM in generate_city_kit.py) follows its cream border, in this image's
             1200 x 640 measuring frame before the resize.
  post.png   a 128 x 256 strip of the weathered post, tiled up the model's posts.

    python3 tools/prepare_borda_vojo_sign.py
"""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "assets/source/borda_vojo"

# The board's corners in the painting: upper-left, lower-left, lower-right, upper-right (the top
# corners are raised to take in the arch over the leaf).
BOARD = (196, 28, 202, 718, 1404, 686, 1404, 114)
FRAME = (1200, 640)
POST = (1146, 700, 1276, 887)   # the right-hand post, below the board


def main():
    painting = Image.open(SOURCE / "concept.png").convert("RGB")
    face = painting.transform(FRAME, Image.QUAD, BOARD, Image.BICUBIC).resize((1024, 512), Image.LANCZOS)
    face.save(SOURCE / "face.png", optimize=True)
    post = painting.crop(POST).resize((128, 256), Image.LANCZOS)
    post.save(SOURCE / "post.png", optimize=True)
    print("wrote", (SOURCE / "face.png").relative_to(ROOT), "and", (SOURCE / "post.png").relative_to(ROOT))


if __name__ == "__main__":
    main()
