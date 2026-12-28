"""Coastal villa and county homes. Reuse OUTLAND's tested stair and room plan."""
import sys
from math import sin, cos, pi
from pathlib import Path
from garden_houses import House, STYLES
from garden_houses_far import Distant

OUT = Path(__file__).resolve().parents[1] / "assets/housewright"
# Lap, enamel, tile, textile, hip, veranda type
PALETTES = {
    "suda": ("77b8c7","123755","39485c","197884",3.2,2),
    "white": ("fff5da","275353","bd5938","3f7390",2.8,3),
    "blue": ("759ebc","283f57","334c54","98654a",0,1),
    "sage": ("92b19c","244d49","8f4333","994e37",4.8,0),
    "cream": ("e4be85","703a2d","3e5258","244a4d",4.6,2),
}


class County(House):
    def veranda(self):
        super().veranda()
        # Glazed ceramic friezes on both balcony cheeks. No street-facing text.
        t = self.atlas
        t.add("frieze","trim")
        gold, ivory = t.c["gold"], t.c["ivory"]
        for y in (6, 56):
            t.box(1,y,62,2,gold)
        if self.name == "suda":
            for y in (31,39,47):
                for x in range(2,62):
                    t.box(x,int(y+3*sin((x-2)*pi/15)),1,3,ivory)
            t.pen.ellipse((t.x+24,t.y+10,t.x+40,t.y+26),gold)
        else:
            count = (4,8,6,5)[self.style]
            for i in range(count):
                a = 2*i*pi/count
                t.line(32,32,int(32+24*cos(a)),int(32+20*sin(a)),ivory,3)
            t.pen.ellipse((t.x+24,t.y+24,t.x+40,t.y+40),gold)
        for a,b in [(-3.34,-.64),(1.96,6.83)]:
            tiles = round((b-a)/.68)
            width = (b-a)/tiles
            for i in range(tiles):
                self.block("trim",a+i*width,a+(i+1)*width,3.34,4.02,-8.59,-8.55,
                           "lrbtd",f="frieze")
        if self.name == "suda":
            # Stepped brass-edged crown and a port-side awning above the garage.
            for j in range(3):
                self.block("trim",1.26+j*.38,5.50-j*.38,6.28+.41*j,6.69+.41*j,
                           -8.54,-8.25,"d",t="gold")
            self.block("ivory",2.69,4.07,6.29,7.45,-8.58,-8.535,"b",f="rays")
            for j in range(9):
                x = -6.85+j*.39
                self.block("ivory" if j%2 else "trim",x,x+.39,3.01,3.21,-6.7,-5.83,"lrb")
            for x in (-6.85,-3.34):
                self.block("gold",x-.04,x+.04,3.0,3.24,-6.72,-5.83,"b")
            # Two storm shutters beside the upper garage window.
            for x in (-6.34,-3.88):
                self.block("shutter",x-.19,x+.19,4.27,6,-5.96,-5.85,"b")
            for x in (-3.26,1.74,6.54):
                self.block("trim",x-.16,x+.16,5.61,5.94,-8.29,-7.96,"t",f="rays")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    for town, style in PALETTES.items():
        STYLES[town] = style
        for cls, prefix in ((County, "house_"), (Distant, "far_")):
            model = cls(town)
            glb = model.build()
            path = OUT / (prefix+town+".glb")
            print(path.name,len(model.idx)//3)
            if "--check" in sys.argv:
                if path.read_bytes() != glb:
                    sys.exit("Out of date: "+str(path))
            else:
                path.write_bytes(glb)
