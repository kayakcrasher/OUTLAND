#!/usr/bin/env python3
"""Draws assets/title/gnome.png: the black gnome on the GNOMEdata screen (docs/title.md).

An original drawing, made only of the curves below. White is left out (transparent); the thin gaps
between hat, face, beard and coat are gaps, so it reads on any light ground. Run: tools/title_gnome.py
"""
from pathlib import Path
from PIL import Image, ImageDraw

W, H, SS = 640, 900, 4


def curve(points, closed=True, steps=14):
    """Catmull-Rom through the points; a point given as (x, y, 1) is a sharp corner."""
    n, out = len(points), []
    for i in range(n if closed else n - 1):
        p = [points[(i + k) % n] for k in (-1, 0, 1, 2)]
        a, b = p[1], p[2]
        before = a if len(a) > 2 else p[0]
        after = b if len(b) > 2 else p[3]
        for s in range(steps):
            t = s / steps
            out.append(tuple(.5 * (2 * a[k] + (b[k] - before[k]) * t + (2 * before[k] - 5 * a[k] + 4 * b[k] - after[k]) * t * t
                                   + (3 * a[k] - before[k] - 3 * b[k] + after[k]) * t ** 3) for k in (0, 1)))
    return out


def main():
    image = Image.new("L", (W * SS, H * SS), 0)
    draw = ImageDraw.Draw(image)

    def shape(points, ink=255):
        draw.polygon([(x * SS, y * SS) for x, y in curve(points)], fill=ink)

    def line(points, width, ink=0):
        path = [(x * SS, y * SS) for x, y in curve(points, closed=False)] + [(points[-1][0] * SS, points[-1][1] * SS)]
        draw.line(path, fill=ink, width=int(width * SS), joint="curve")
        for x, y in path:
            r = width * SS / 2
            draw.ellipse((x - r, y - r, x + r, y + r), fill=ink)

    def disc(x, y, rx, ry, ink=255):
        draw.ellipse(((x - rx) * SS, (y - ry) * SS, (x + rx) * SS, (y + ry) * SS), fill=ink)

    # Boots, toes turned out and up.
    shape([(300, 800, 1), (300, 868, 1), (232, 872), (160, 868), (128, 846), (136, 822), (160, 826), (196, 806), (214, 780, 1)])
    shape([(340, 800, 1), (340, 868, 1), (408, 872), (480, 868), (512, 846), (504, 822), (480, 826), (444, 806), (426, 780, 1)])
    # Coat: a round belly to the knees.
    shape([(320, 480), (420, 500), (474, 580), (490, 690), (468, 790), (400, 818), (320, 822), (240, 818), (172, 790), (150, 690), (166, 580), (220, 500)])
    # Arms: one on the belt, one holding the lantern up.
    shape([(206, 520), (150, 556), (112, 622), (110, 676), (140, 700), (176, 690), (190, 650), (222, 610)])
    shape([(424, 510), (474, 540), (520, 536), (560, 506), (590, 500), (604, 524), (588, 552), (540, 588), (490, 606), (450, 610)])
    # Belt.
    line([(130, 712), (236, 736), (320, 742), (404, 736), (510, 712)], 8)
    line([(130, 746), (236, 772), (320, 778), (404, 772), (510, 746)], 8)
    draw.rounded_rectangle((282 * SS, 724 * SS, 358 * SS, 796 * SS), 10 * SS, fill=0)
    draw.rounded_rectangle((290 * SS, 732 * SS, 350 * SS, 788 * SS), 8 * SS, fill=255)
    draw.rounded_rectangle((304 * SS, 746 * SS, 336 * SS, 774 * SS), 4 * SS, fill=0)
    # Beard: over the coat, with a gap round it.
    beard = [(178, 408), (190, 500), (222, 590), (270, 656), (322, 712), (366, 656), (416, 590), (450, 500), (462, 408), (462, 370, 1), (178, 370, 1)]
    cx, cy = 320, 520
    shape([(cx + (x - cx) * 1.07, cy + (y - cy) * 1.055) for x, y, *_ in beard], 0)
    shape(beard)
    # Ears.
    shape([(184, 376), (146, 352), (112, 356), (122, 396), (156, 424), (188, 426)])
    shape([(456, 376), (494, 352), (528, 356), (518, 396), (484, 424), (452, 426)])
    # Nose over the moustache.
    line([(222, 452), (262, 482), (320, 462), (378, 482), (418, 452)], 8)
    disc(320, 420, 46, 40, 0)
    disc(320, 418, 37, 31)
    # Hat: tall, its tip bent over.
    shape([(150, 372), (196, 268), (246, 170), (306, 84), (384, 34), (456, 40), (492, 84), (486, 128), (462, 112), (430, 104), (414, 134),
           (424, 210), (456, 300), (490, 372), (410, 398), (320, 406), (230, 398)])
    disc(478, 128, 25, 25, 0)
    disc(478, 130, 19, 19)
    line([(120, 322), (236, 362), (320, 368), (404, 362), (520, 322)], 8)
    # The lantern, hanging from his hand.
    lx, ly = 584, 566
    draw.ellipse(((lx - 17) * SS, (ly - 14) * SS, (lx + 17) * SS, (ly + 26) * SS), outline=255, width=6 * SS)
    shape([(lx, ly + 10), (lx + 30, ly + 36), (lx + 34, ly + 44, 1), (lx - 34, ly + 44, 1), (lx - 30, ly + 36)])
    draw.rounded_rectangle(((lx - 28) * SS, (ly + 50) * SS, (lx + 28) * SS, (ly + 126) * SS), 6 * SS, fill=255)
    shape([(lx, ly + 62), (lx + 14, ly + 90), (lx + 12, ly + 108), (lx, ly + 114), (lx - 12, ly + 108), (lx - 14, ly + 90)], 0)
    shape([(lx - 34, ly + 132, 1), (lx + 34, ly + 132, 1), (lx + 26, ly + 148, 1), (lx - 26, ly + 148, 1)])

    alpha = image.resize((W, H), Image.LANCZOS)
    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    out.putalpha(alpha)
    path = Path(__file__).resolve().parent.parent / "assets/title/gnome.png"
    path.parent.mkdir(parents=True, exist_ok=True)
    out.save(path, optimize=True)
    print(path, path.stat().st_size)


if __name__ == "__main__":
    main()
