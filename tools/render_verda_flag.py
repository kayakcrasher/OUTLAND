#!/usr/bin/env python3
"""Writes the Verdan flag as a PNG, for the wiki and other documents.

The geometry and colour match flag_image() in src/game/culture/Signage.cpp (the texture the game
flies on every flagpole): five horizontal stripes, green-white-green-white-green; a white
equilateral hoist triangle, its side the flag's height, with a thin green rim; and a green
five-pointed star in the triangle.

    python3 tools/render_verda_flag.py [out.png] [width]
"""
import math
import sys

from PIL import Image

GREEN = (0, 153, 0)   # culture::verda_green
WHITE = (255, 255, 255)


def flag(width):
    height = width // 2
    W, H = width * 2, height * 2   # drawn at twice the size and shrunk, for soft edges
    h = float(H)
    cx, cy = h * math.sqrt(3) / 6, h / 2
    star = []
    for k in range(10):
        a = -math.pi / 2 + k * math.pi / 5
        r = (.38 if k % 2 else 1.0) * h * .15
        star.append((cx + math.cos(a) * r, cy + math.sin(a) * r))

    def in_star(x, y):
        inside = False
        j = len(star) - 1
        for i in range(len(star)):
            (xi, yi), (xj, yj) = star[i], star[j]
            if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
                inside = not inside
            j = i
        return inside

    tip, rim = h * math.sqrt(3) / 2, h * .022
    image = Image.new("RGB", (W, H), WHITE)
    px = image.load()
    for y in range(H):
        for x in range(W):
            fx, fy = x + .5, y + .5
            c = GREEN if int(fy / h * 5) % 2 == 0 else WHITE
            half = (h / 2) * (1 - fx / tip)
            off = abs(fy - h / 2)
            if fx < tip and off < half:
                c = GREEN if (half - off) * math.cos(math.pi / 6) < rim else WHITE
                if in_star(fx, fy):
                    c = GREEN
            px[x, y] = c
    return image.resize((width, height), Image.LANCZOS)


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "wiki/images/verda-flag.png"
    width = int(sys.argv[2]) if len(sys.argv) > 2 else 600
    flag(width).save(out)
    print(out)
