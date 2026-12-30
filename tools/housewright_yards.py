"""Roka's machine sheds and the county outbuildings. Metres, Y up."""
from io import BytesIO
from math import pi, cos, sin
from pathlib import Path
import sys
from PIL import Image, ImageDraw
from levita_coach import Coach, lettering
from generate_city_kit import Builder

OUT = Path(__file__).resolve().parents[1]/"assets/housewright"
DARK,TEAL,GREEN,CREAM,GOLD,RUST,WOOD,IRON,STONE = (
    "#152f36","#236057","#468674","#f5e6be","#ecaf4d","#ad5434","#8f5636","#3a5059","#858578")


class Paint:
    def __init__(self):
        self.img = Image.new("RGB",(512,512),DARK)
        self.rect = {}
        d = ImageDraw.Draw(self.img)
        def tile(k,x,y,w,h,c):
            d.rectangle((x,y,x+w-1,y+h-1),c)
            self.rect[k]=(x+2,y+2,w-4,h-4)
        for j,c in enumerate((DARK,TEAL,GREEN,CREAM,GOLD,RUST,WOOD,IRON,STONE)):
            tile(c,j*48,480,48,32,c)
        # Time-worn battens, folded zinc and sawn planks.
        for i,(base,shadow,lit) in enumerate((("#aa6c40","#633d2b","#d29657"),
                (TEAL,DARK,GREEN),("#b85d3d","#703920","#e6814d"),(IRON,DARK,"#73868a"))):
            x=128*i
            tile(("wood","green","red","zinc")[i],x,0,128,192,base)
            for a in range(x+4,x+128,12):
                d.line((a,0,a,191),shadow,2)
                d.line((a+2,0,a+2,191),lit,1)
                for y in (12,95,178):
                    d.point((a+4,y),shadow)
                    if not i:
                        d.line((a+6,y,a+6,y+a%41),lit)
        tile("bricks",0,192,256,128,"#d8b69a")
        for j in range(13):
            for x in range(-10*(j%2),256,20):
                y=192+10*j
                d.rectangle((x,y,min(255,x+18),y+8),("#944634","#a74f35","#b55b3f","#8d4739")[(x//10+j*j)%4])
        tile("light",256,192,256,128,DARK)
        for i in range(6):
            for j in range(3):
                x,y=260+i*42,196+j*41
                d.rectangle((x,y,x+37,y+35),"#649696" if j<2 else "#386663")
                d.line((x,y+19,x+20,y,x+37,y),"#bcd4be",2)
                d.line((x,y+29,x+29,y),"#95b9ae",2)
        tile("band",0,320,512,48,TEAL)
        for y in (324,359):
            d.rectangle((0,y,511,y+3),GOLD)
        for x in range(16,512,32):
            d.polygon([(x-14,344),(x,331),(x+14,344),(x,357)],CREAM)
            d.polygon([(x-9,344),(x,335),(x+9,344),(x,353)],RUST)
        tile("crest",0,368,128,112,TEAL)
        for i in range(13):
            a=pi*i/12
            d.line((64,456,64+55*cos(a),456-78*sin(a)),GOLD,4)
        d.pieslice((36,432,92,481),180,360,CREAM)
        d.line((8,461,120,461),CREAM,3)
        tile("sign",128,368,384,112,DARK)
        lettering(d,(320,425),"HANGARO",56,CREAM)
        for y in (382,463):
            d.line((149,y,490,y),GOLD,4)

    def encode(self):
        b=BytesIO()
        self.img.save(b,format="PNG",optimize=True)
        return b.getvalue()


class Yard(Coach):
    def __init__(self,sheet=None):
        Builder.__init__(self)
        self.sheet=sheet or Paint()
        self.material("yard",self.sheet)
        self.pos,self.norm,self.uv,self.idx=self.prims["yard"]=([],[],[],[])

    def hangar(self):
        # The apron is on +X. The arched truss leaves a 5.6 m wide drive-in bay.
        left,right=-5.78465,5.78465
        self.box(left,right,0,.08,-4,4,STONE)
        for s in (-1,1):
            self.end(3.94*s,s,left,right,.08,.55,STONE,STONE)
            for j in range(4):
                x=left+j*2.892325
                self.end(3.94*s,s,x,x+2.892325,.55,2.49,"bricks","bricks")
                self.end(3.94*s,s,x,x+2.892325,2.49,3.37,"light","light")
                self.end(3.94*s,s,x,x+2.892325,3.37,3.64,"band",TEAL)
                self.box(x,x+.15,.08,3.65,3.94*s-.06,3.94*s+.06,CREAM)
            self.side(1,right-.13,min(s*2.8,s*4),max(s*2.8,s*4),.08,3.64,"green","wood")
            self.box(right-.22,right-.01,.08,3.64,2.91*s-.11,2.91*s+.11,GOLD)   # (behind the buffers' face)
            self.box(right-.2,right-.01,.08,3.64,3.9*s-.1,3.9*s+.1,CREAM)
        for a,b in ((-4,0),(0,4)):
            self.side(-1,-left-.01,a,b,.08,3.64,"bricks","bricks")   # (behind the corner posts)
        self.side(1,right-.13,-2.8,2.8,3.31,3.64,"green",TEAL)
        def roof(i):
            a=pi*i/10
            return -4*cos(a),3.64+1.66*sin(a)
        for i in range(10):
            z,y=roof(i)
            Z,Y=roof(i+1)
            self.face("zinc",[(left,y,z),(right,y,z),(right,Y,Z),(left,Y,Z)],(0,1,0),IRON)
            for x,s in ((left,-1),(right-.13,1)):
                p=[(x,3.64,0),(x,y,z),(x,Y,Z)]
                self.face(TEAL,p,(s,0,0))
                self.face(IRON,p,(-s,0,0))
                if s==1:
                    self.face(CREAM,[(x+.02,y,z),(x+.02,Y,Z),(x+.02,3.64+.88*(Y-3.64),Z*.94),
                                      (x+.02,3.64+.88*(y-3.64),z*.94)],(1,0,0))
        self.side(1,right-.07,-1.99,1.99,3.51,4.53,"sign")
        self.side(1,right-.06,-.31,.31,4.54,5.06,"crest")
        for z in (-2.98,2.98):
            self.box(right-.09,right,.14,.92,z-.14,z+.14,DARK,GOLD)

    def shed(self,kind):
        # Both openings match the old hut. A is open at the rear, B on its west side.
        a,b=kind=="short",kind=="long"
        r=1.6426 if b else 1.7852
        l=-r if b else -1.5
        h=l+3
        front,back=(-.938,1.06235) if a else (-3,3)
        depth=1.06235 if a else 3.12465
        peak=3.0016 if b else 3.0621
        colour="green" if a else "red" if b else "wood"
        self.box(l,h,0,.07,front,back,STONE)
        self.face("red" if not (a or b) else "zinc",
                  [(-r,peak,-depth),(r,2.52,-depth),(r,2.52,depth),(-r,peak,depth)],(0,1,0),"wood")
        def top(x):
            return peak-(x+r)*(peak-2.52)/(2*r)
        for z,s in ((front,-1),(back,1)):
            for x,X,y in ([(l,h,.07)] if s==1 else [(l,l+.5,.07),(l+.5,l+1.5,2.14),(l+1.5,h,.07)]):
                if a and s==1: continue
                self.face(colour,[(x,y,z),(X,y,z),(X,top(X),z),(x,top(x),z)],(0,0,s),"wood")
            self.face(TEAL,[(-r,peak-.14,s*depth),(r,2.38,s*depth),(r,2.52,s*depth),(-r,peak,s*depth)],(0,0,s),IRON)
        if not b:
            self.side(-1,-l,front,back,.07,top(l),colour,"wood")
        for z,Z,y in ([(front,back,.07)] if a or b else [(front,1,.07),(1,2,2.14),(2,back,.07)]):
            self.side(1,h,z,Z,y,top(h),colour,"wood")
        # The corner posts stand 1 cm proud of the walls: in one plane with them they would flicker.
        for x in (l+.04,h-.04):
            for z in (front+.03,back-.055):
                self.box(x-.05,x+.05,.07,top(x+.05)-.01,z-.05,z+.05,CREAM)
        self.end(front-.012,-1,l+.3,l+1.7,2.14,2.35,"band")
        self.end(front-.013,-1,l+1.7,h-.2,1.11,1.95,"light")
        if not a:
            self.side(1,h+.022,-2.35,.29,1.2,2.06,"light")
        self.side(1,h+.025,front,back,2.24,2.43,"band")
        for x in (l+.45,l+1.55):
            self.box(x-.05,x+.05,.07,2.14,front-.038,front+.035,TEAL)

    def stairs(self):
        # Each flight overlaps the preceding flight by its 20 cm foot.
        for i in range(6):
            x=-.6+i*.2
            y=i*.2 if i else .009
            self.deck(y,1,x,x+.2,-.4875,.4875,"wood",IRON)
            if i:
                self.side(-1,-x,-.4875,.4875,y-.2,y,TEAL,IRON)

        for z in (-.4875,.4875):
            p=[(-.4,0,z),(-.2,0,z),(.6,.8,z),(.6,1,z)]
            self.face(IRON,p,(0,0,1),"wood")

    def tent(self):
        for s in (-1,1):
            x=s*1.64905
            self.face("green",[(x,0,-1.58565),(x,0,1.58565),(0,1.9774,1.58565),(0,1.9774,-1.58565)],(0,1,0),GREEN)
            self.face("band",[(x*.9,.205,-1.58565),(x*.9,.205,1.58565),
                              (x*.83,.343,1.58565),(x*.83,.343,-1.58565)],(0,1,0))
            for z in (-1.58,1.58):
                p=[(x,0,z),(0 if z>0 else .67*s,0,z),(0,1.9774,z)]
                self.face("red",p,(0,0,-1))
                self.face(WOOD,p,(0,0,1))
        self.deck(.005,1,-1.64,1.64,-1.58,1.58,IRON)


if __name__=="__main__":
    OUT.mkdir(parents=True,exist_ok=True)
    for name in ("hangar","shack","short","long","stairs","tent"):
        m=Yard()
        if name in ("short","long","shack"):
            m.shed(name)
        else:
            getattr(m,name)()
        data=m.glb(name)
        path=OUT/(name+".glb")
        print(path.name,len(m.idx)//3,len(data))
        if "--check" in sys.argv:
            if path.read_bytes()!=data:
                sys.exit("Out of date: "+str(path))
        else:
            path.write_bytes(data)
