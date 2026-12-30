"""Original 3 m modular walls. All openings are mesh cutouts, including in Creator exports."""
import sys
from PIL import Image, ImageDraw
from housewright_yards import Paint, Yard, CREAM, TEAL, GOLD, DARK, OUT

PALETTES = {
    "brick": ("#b35639","#99462f","#f8cd98","#3b4844"),
    "stuco": ("#efd49b","#e2bf89","#fff2d4",TEAL),
    "fancy_brick": ("#477366","#30564f","#a2ad89","#882f23"),
}


class Panel(Paint):
    def __init__(self,style,part):
        body,shade,edge,trim=PALETTES[style]
        self.img=Image.new("RGB",(512,512),body)
        self.rect={}
        d=ImageDraw.Draw(self.img)
        def band(y,h,c):
            d.rectangle((0,y,511,y+h-1),c)
        if style!="stuco":
            for j in range(24):
                for x in range(-32*(j%2),512,64):
                    y=21*j
                    d.rectangle((x,y,x+63,y+20),shade)
                    d.rectangle((x+2,y+1,x+63,y+19),body)
                    d.line((x+2,y+1,x+63,y+1),edge)
        else:
            for y in range(0,510,64):
                band(y,2,shade)
                band(y+2,1,edge)
        for y,h,c in ((0,13,trim),(13,4,GOLD),(17,10,edge),(27,6,shade),
                      (444,5,trim),(449,8,edge),(457,43,shade),(500,12,trim)):
            band(y,h,c)
        if part=="corner":
            for x in (8,55,400,447):
                d.rectangle((x,0,x+42,511),trim)
            band(24,43,edge)
            band(60,14,GOLD)
        elif part!="solid":
            # A recessed surround painted into the stone. The cutout itself
            # stays one metre wide, with the original sill and lintel heights.
            bottom=455 if part!="door" else 511
            for w,c in ((33,shade),(27,edge),(13,trim),(5,DARK)):
                d.rectangle((170-w,102-w,342+w,min(511,bottom+w)),c)
            if part=="window2":
                for x in (66,378):
                    d.rectangle((x,111,x+67,440),trim)
                    for y in range(120,432,12):
                        d.rectangle((x+6,y,x+61,y+6),DARK)
                        d.line((x+6,y+7,x+61,y+7),edge)
            if part=="door":
                for x in (102,394):
                    d.rectangle((x-10,111,x+10,511),trim)
                    for y in range(132,495,36):
                        d.polygon([(x,y-14),(x+9,y),(x,y+14),(x-9,y)],GOLD)
            d.rectangle((117,62,395,74),trim)
            d.rectangle((137,54,375,61),edge)
            d.polygon([(226,49),(286,49),(272,95),(240,95)],GOLD)
            d.polygon([(256,51),(268,69),(256,88),(244,69)],trim)
        for x in range(16,512,32):
            d.polygon([(x,462),(x+15,478),(x,495),(x-15,478)],trim)
            d.polygon([(x,469),(x+8,478),(x,488),(x-8,478)],CREAM)


def panel(style,part):
    m=Yard(Panel(style,part))
    # One face. As for the kit slabs, OUTLAND generates the reverse at load.
    def wall(a,b,y,h):
        m.sheet.rect["part"]=(1+(a+1.5)*170,1+(3-h)*170,(b-a)*170,(h-y)*170)
        m.side(-1,0,a,b,y,h,"part")
    if part=="corner":
        # The kit puts every corner at the crossing regardless of rotation.
        # Centre a square pier there instead of a fixed-handed L sticking indoors.
        m.sheet.rect["pier"]=(1,1,510,510)
        for s in (-1,1):
            m.side(s,.143,-.143,.143,0,3,"pier")
            m.end(s*.143,s,-.143,.143,0,3,"pier")
    elif part=="solid":
        wall(-1.5,1.5,0,3)
    else:
        wall(-1.5,-.5,0,3)
        wall(.5,1.5,0,3)
        wall(-.5,.5,2.4,3)
        if part!="door":
            wall(-.5,.5,0,.36)
    return m


if __name__=="__main__":
    dest=OUT/"Building Parts"
    dest.mkdir(exist_ok=True,parents=True)
    for style in PALETTES:
        for part in ("corner","solid","door","window1","window2"):
            m=panel(style,part)
            path=dest/(style+"_"+part+".glb")
            data=m.glb(path.stem)
            print(path.name,len(m.idx)//3,len(data))
            if "--check" in sys.argv:
                if path.read_bytes()!=data:
                    sys.exit("Out of date: "+str(path))
            else:
                path.write_bytes(data)
