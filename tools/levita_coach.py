"""Original La Levita rolling stock for OUTLAND. Metres, Y up, cab toward +Z."""
from io import BytesIO
from math import cos, sin, pi, sqrt
from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFont
from generate_city_kit import Builder

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/levita"
GREEN, TEAL, DARK = "#146353", "#0b403d", "#112a31"
IVORY, GOLD, RED = "#f7e4b9", "#e5ae56", "#b3342c"
STEEL, IRON, SHADE = "#a5b1aa", "#35474b", "#172429"
WOOD, LIGHT, GLASS = "#965133", "#fff7cc", "#315166"


def lettering(d, at, text, size, color):
    f = ImageFont.truetype(str(ROOT/"assets/fonts/DejaVuSans-Bold.ttf"), size)
    d.text(at, text, fill=color, font=f, anchor="mm")


def badge(d, x, y, r):
    for side in (-1,1):
        for i in range(3):
            a = x + side*(r+3)
            b = x + side*(r*3-i*7)
            d.line((a,y-7+6*i,b,y-7+6*i),GOLD,3)
    for w,c in [(r+2,TEAL),(r,GOLD),(r-3,IVORY)]:
        d.ellipse((x-w,y-w,x+w,y+w),fill=c)
    pts = []
    for i in range(10):
        a = i*pi/5
        size = (r-4)*(1 if i%2==0 else .43)
        pts.append((x+size*sin(a),y-size*cos(a)))
    d.polygon(pts,GREEN)


class Atlas:
    def __init__(self):
        self.img = Image.new("RGB",(512,512),TEAL)
        self.rect = {}

        def tile(key,x,y,w,h,c):
            im = Image.new("RGB",(w,h),c)
            self.rect[key] = (x+1.5,y+1.5,w-3,h-3)
            pieces.append((im,x,y))
            return ImageDraw.Draw(im)

        pieces = []
        for i,c in enumerate([GREEN,TEAL,DARK,IVORY,GOLD,RED,STEEL,IRON,SHADE,WOOD,LIGHT,GLASS]):
            tile(c,i*24,488,24,24,c)
        for i,key in enumerate(("body","name","corner")):
            d = tile(key,0,i*80,256,80,GREEN)
            for y,h,c in [(0,6,GOLD),(6,4,IVORY),(10,9,RED),(19,2,GOLD),(22,2,TEAL),
                          (61,2,GOLD),(67,2,GOLD),(73,7,TEAL)]:
                d.rectangle((0,y,255,y+h-1),c)
            if key=="body":
                for x in (5,83,166,250):
                    d.line((x,27,x,56),TEAL,1)
                    for y in (29,54):
                        d.point((x+2,y),IVORY)
            if key=="name":
                lettering(d,(128,42),"L A   L E V I T A",24,IVORY)
        d = tile("nose",0,240,188,106,GREEN)
        for j,c in [(4,GOLD),(11,IVORY),(17,RED),(24,GOLD),(84,GOLD),(92,GOLD)]:
            d.line([(0,j),(94,j+12*(j<80)),(187,j)],c,6 if j<21 else 2)
        badge(d,94,53,23)
        d = tile("route",0,348,224,46,DARK)
        d.rounded_rectangle((3,3,220,42),6,outline=GOLD,width=2)
        lettering(d,(112,22),"LA LEVITA",30,LIGHT)
        d = tile("operator",0,396,280,46,IVORY)
        lettering(d,(140,22),"LA NACIA TRANSPORTSERVO",16,TEAL)
        d = tile("motor",0,444,280,42,IRON)
        for x in range(5,273,13):
            d.rectangle((x,4,x+7,37),SHADE)
            d.line((x+8,5,x+8,37),STEEL)
        d = tile("door",260,0,78,222,TEAL)
        d.rounded_rectangle((4,4,73,215),4,outline=GOLD,width=2)
        d.rounded_rectangle((10,10,67,119),10,fill=IVORY)
        d.rounded_rectangle((14,14,63,115),7,fill=GLASS)
        d.polygon([(16,54),(61,21),(61,30),(16,63)],"#56808a")
        d.rectangle((8,126,69,131),RED)
        for x in range(14,68,9):
            d.line((x,145,x,198),GREEN,3)
        d = tile("cab",340,0,164,130,DARK)
        d.rounded_rectangle((3,3,160,126),13,fill=GLASS,outline=GOLD,width=3)
        d.polygon([(10,19),(153,9),(153,24),(10,78)],"#577888")
        d.polygon([(10,88),(153,39),(153,44),(10,95)],"#63808b")
        d.line([(112,122),(64,60),(47,40)],SHADE,4)
        d.line([(92,87),(36,20)],SHADE,3)
        d = tile("seal",340,134,164,82,GREEN)
        badge(d,82,41,25)
        d = tile("far",260,224,248,132,IVORY)
        for y,c in [(9,TEAL),(11,GOLD),(18,DARK),(71,IVORY),(77,GOLD),(80,RED),(85,GREEN),(119,GOLD),(122,TEAL)]:
            d.rectangle((0,y,247,131),c)
        for x in (3,22,80,98,116,134,152,210,229):
            d.rounded_rectangle((x,21,x+15,67),3,fill=GLASS,outline=STEEL)
        for x in (44,174):
            d.rectangle((x,15,x+29,129),TEAL)
            for j in (x+2,x+16):
                d.rectangle((j,20,j+11,70),GLASS,outline=IVORY)
        lettering(d,(125,101),"LA LEVITA",12,IVORY)
        d = tile("panel",284,360,224,52,TEAL)
        for i in range(6):
            d.rectangle((3+i*37,4,35+i*37,47),GREEN)
            d.line((3+i*37,4,35+i*37,4),GOLD,2)
        d = tile("floor",284,416,224,64,"#876044")
        for x in range(2,222,10):
            d.line((x,2,x,62),"#63452e")
            d.line((x+1,2,x+1,62),"#b6845d")
        for im,x,y in pieces:
            self.img.paste(im,(x,y))

    def encode(self):
        data=BytesIO()
        self.img.save(data,format="PNG")
        return data.getvalue()


class Coach(Builder):
    def __init__(self):
        super().__init__()
        self.sheet=Atlas()
        self.material("enamel",self.sheet)
        self.pos,self.norm,self.uv,self.idx=self.prims["enamel"]=([],[],[],[])

    def face(self, key, p, toward, back=None):
        a,b,c=p[:3]
        x,y,z=[j-i for i,j in zip(a,b)]
        u,v,w=[j-i for i,j in zip(a,c)]
        n=(y*w-z*v,z*u-x*w,x*v-y*u)
        length=sqrt(sum(t*t for t in n))
        dot=sum(s*t for s,t in zip(toward,n))
        assert abs(dot)>1e-8, (key,p)
        sign=1 if dot>0 else -1
        normal=tuple(t*sign/length for t in n)
        i=len(self.pos)
        left,top,width,height=self.sheet.rect[key]
        corners=((0,1),(1,1),(1,0),(0,0))
        for j,pt in enumerate(p):
            s,t=corners[j%4]
            self.pos.append(pt)
            self.norm.append(normal)
            self.uv.append(((left+s*width)/512,(top+t*height)/512))
        for j in range(1,len(p)-1):
            self.idx.extend((i,i+j,i+j+1) if sign==1 else (i,i+j+1,i+j))
        if back:
            self.face(back,[p[1],p[0],p[3],p[2]],tuple(-t for t in toward))

    def side(self,s,r,a,b,y,h,m,back=None):
        x=s*r
        u,v=(b,a) if s==1 else (a,b)
        self.face(m,[(x,y,u),(x,y,v),(x,h,v),(x,h,u)],(s,0,0),back)

    def end(self,z,s,a,b,y,h,m,back=None):
        u,v=(a,b) if s==1 else (b,a)
        self.face(m,[(u,y,z),(v,y,z),(v,h,z),(u,h,z)],(0,0,s),back)

    def deck(self,y,s,a,b,z,Z,m,back=None):
        self.face(m,[(a,y,Z),(b,y,Z),(b,y,z),(a,y,z)],(0,s,0),back)

    def box(self,x,X,y,Y,z,Z,m,top=None):
        self.side(1,X,z,Z,y,Y,m)
        self.side(-1,-x,z,Z,y,Y,m)
        self.end(z,-1,x,X,y,Y,m)
        self.end(Z,1,x,X,y,Y,m)
        self.deck(Y,1,x,X,z,Z,top or m)
        self.deck(y,-1,x,X,z,Z,m)

    def disc(self,x,y,z,r,axis,m,count=10):
        def point(i):
            a=2*pi*i/count
            if axis==2: return (x+r*sin(a),y+r*cos(a),z)
            return (x,y+r*cos(a),z+r*sin(a))
        self.face(m,[point(i) for i in range(count)],(0,0,1) if axis==2 else (x,0,0))

    def doors(self):
        # The origin is the midpoint of two leaves. A second instance slides the other way.
        for z in (-3.75,3.75):
            self.side(1,0,z-.37,z+.37,0,2.24,"door","door")
        return self.glb("La Levita / pordoj")

    def truck(self,mid,far):
        if far:
            self.box(-.92,.92,0,.94,mid-1.37,mid+1.37,IRON)
            return
        self.box(-.68,.68,.25,.87,mid-1.38,mid+1.38,SHADE)
        for s in (-1,1):
            self.side(s,.98,mid-1.24,mid+1.24,.38,.68,IRON)
            self.side(s,.99,mid-.41,mid+.41,.42,.64,"motor")
            for at in (mid-.87,mid+.87):
                self.disc(s*.81,.39,at,.39,0,SHADE,12)
                self.disc(s*.824,.39,at,.29,0,STEEL)
                self.disc(s*.83,.39,at,.24,0,IRON)
                self.disc(s*.999,.39,at,.115,0,STEEL,8)
                # Wheel treads straddle the track's 1.44 m gauge.
                for i in range(12):
                    def ring(r,j):
                        a=2*pi*j/12
                        return (s*r,.39+.39*cos(a),at+.39*sin(a))
                    self.face(SHADE,[ring(.64,i),ring(.81,i),ring(.81,i+1),ring(.64,i+1)],
                              (0,cos((i+.5)*pi/6),sin((i+.5)*pi/6)))

    def saloon(self,s):
        # Two 1.48 m door openings. The 1 m floor and open centre aisle match Levita::place.
        for a,b,n in [(-7.13,-4.49,2),(-3.01,3.01,5),(4.49,6.78,2)]:
            self.side(s,1.4,a,b,.94,1.96,"name" if n==5 else "body","panel")
            self.side(s,1.4,a,b,1.96,2.04,IVORY,WOOD)
            self.side(s,1.4,a,b,3.03,3.26,TEAL,WOOD)
            for j in range(n+1):
                p=a+j*(b-a)/n
                self.side(s,1.4,max(a,p-.075),min(b,p+.075),2.04,3.03,TEAL,WOOD)
            self.deck(2.04,1,*sorted((s*1.32,s*1.405)),a,b,GOLD)
            # Keep standing passengers at x=+/-0.75 clear of the benches.
            u,v=sorted((s*1.075,s*1.38))
            self.box(u,v,1.13,1.46,a+.16,b-.16,WOOD,GREEN)
            self.side(-s,-1.33,a+.16,b-.16,1.46,1.9,"panel")
        for z in (-3.75,3.75):
            self.side(s,1.4,z-.74,z+.74,3.24,3.26,GOLD)
            self.side(s,1.4,z-.74,z+.74,.94,1,IRON)
            for d in (-1,1):
                u=z+d*.74
                self.side(s,1.407,u-.042,u+.042,1,3.25,GOLD)
        self.side(s,1.4,-7.13,6.78,3.26,3.54,IVORY,IVORY)
        self.side(s,1.405,-2,2,3.271,3.528,"operator")
        self.side(s,1.41,-7.13,6.78,3.535,3.61,GOLD)
        self.side(s,1.324,-2.21,2.21,3.28,3.51,"operator","operator")
        self.box(*sorted((s*.88,s*.92)),3.21,3.255,-6.68,6.54,GOLD)
        for z in (-6.5,-4.78,-2.71,0,2.71,4.78,6.52):
            self.box(*sorted((s*.88,s*.92)),3.25,3.56,z-.02,z+.02,IRON)

    def cab(self,far):
        # Three facets per corner carry the belt and stripe round to the cab.
        shape=[(1.4,6.78),(1.34,7.04),(1.17,7.235),(.89,7.304)]
        for s in (-1,1):
            for i,((x,z),(X,Z)) in enumerate(zip(shape,shape[1:])):
                def wrap(y,Y,m,back=None):
                    self.face(m,[(x*s,y,z),(X*s,y,Z),(X*s,Y,Z),(x*s,Y,z)],(s,0,1),back)
                wrap(.94,1.96,"corner",None if far else TEAL)
                wrap(1.96,3.14,"cab" if i==1 else TEAL,None if far else WOOD)
                wrap(3.14,3.6,IVORY)
                self.face(TEAL,[(s*.89,3.6,6.78),(x*s,3.6,z),(X*s,3.6,Z)],(0,1,0))
                self.face("floor" if not far else GREEN,[(s*.89,1,6.78),(x*s,1,z),(X*s,1,Z)],(0,1,0))
            self.end(7.304,1,*sorted((s*.021,s*.89)),1.96,3.14,"cab","cab" if not far else None)
            if far:
                self.end(7.35,1,*sorted((s*.58,s*.82)),1.33,1.57,LIGHT)
            else:
                for r,m,d in [(.159,TEAL,.024),(.13,GOLD,.035),(.104,LIGHT,.046)]:
                    self.disc(.7*s,1.45,7.304+d,r,2,m)
                self.disc(s*.786,3.36,7.312,.07,2,RED)
        self.end(7.304,1,-.021,.021,1.96,3.14,GOLD,WOOD)
        self.end(7.304,1,-.89,.89,.94,1.96,"nose",TEAL)
        self.end(7.304,1,-.89,.89,3.14,3.6,"route",IVORY)
        self.deck(1,1,-.89,.89,6.78,7.304,"floor",SHADE)
        self.deck(3.6,1,-.89,.89,6.78,7.304,TEAL,IVORY)
        self.end(7.27,1,-.96,.96,.66,.94,IRON)
        self.end(7.295,1,-.76,.76,.74,.84,GOLD)
        if not far:
            self.box(-.26,.26,.52,.75,6.56,7.33,SHADE)
            self.box(-.97,.97,1,1.83,6.72,7.24,TEAL,WOOD)
            self.end(6.714,-1,-.8,.8,1.33,1.61,"motor")

    def build(self,far=False):
        self.deck(1,1,-1.4,1.4,-7.13,6.78,"floor",SHADE)
        self.end(-7.13,-1,-1.4,1.4,.94,3.58,GREEN,IVORY)
        self.box(-.65,.65,.95,3.4,-7.35,-7.13,IRON)
        self.end(-7.126,1,-.51,.51,1,3.23,"door")
        for s in (-1,1):
            if not far:
                self.saloon(s)
            else:
                self.side(s,1.4,-7.13,6.78,.94,3.6,"far")
            self.truck(s*4.75,far)
            self.side(s,1.29,-6.85,6.78,.74,.941,TEAL)
            self.side(s,1.3,-6.85,6.78,.81,.86,GOLD)
            self.face(TEAL,[(1.4*s,3.54,-7.13),(1.4*s,3.54,6.78),
                            (1.14*s,3.78,6.78),(1.14*s,3.78,-7.13)],(s,1,0))
            for z,normal in [(-7.13,-1),(6.78,1)]:
                self.face(TEAL,[(s*1.4,3.54,z),(s*1.14,3.78,z),(s*1.14,3.54,z)],(0,0,normal))
        self.deck(3.78,1,-1.14,1.14,-7.13,6.78,TEAL)
        self.end(-7.13,-1,-1.14,1.14,3.58,3.78,TEAL)
        self.end(6.78,1,-1.14,1.14,3.6,3.78,TEAL)
        self.deck(3.54,-1,-1.4,1.4,-7.13,6.78,IVORY)
        self.box(-1.01,1.01,.33,.96,-2.98,2.98,IRON)
        if far:
            self.deck(3.8,1,-.75,.75,-2,2,"motor")
        if not far:
            self.side(1,1.015,-2.88,2.88,.46,.69,"motor")
            self.side(-1,1.015,-2.88,2.88,.46,.69,"motor")
            for z in (-4.8,-1.5,1.5,4.8):
                self.deck(3.8,1,-.75,.75,z-.84,z+.84,"motor")
                self.deck(3.526,-1,-.155,.155,z-1.25,z+1.25,LIGHT)
        self.cab(far)
        return self.glb("La Levita")


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    for filename in ("coach","doors","distant"):
        model=Coach()
        blob=model.doors() if filename=="doors" else model.build(filename=="distant")
        path=OUT/(filename+".glb")
        if "--check" in sys.argv:
            if path.read_bytes()!=blob:
                sys.exit("Stale model: "+str(path))
        else:
            path.write_bytes(blob)
        print(filename,len(model.idx)//3,"triangles",len(blob),"bytes")
