"""Espera Strando • metre scale, Y up, the beach is toward -Z."""
from io import BytesIO
from pathlib import Path
from math import pi, sin, cos
import sys
from PIL import Image, ImageDraw
from generate_city_kit import Builder
from levita_coach import Coach, lettering

OUT = Path(__file__).resolve().parents[1]/"assets/espera-tower"
CREAM, SAND, WHITE, GOLD = "#f3dba3","#ce915c","#fff2d2","#ffbc55"
SEA, JADE, INK, MINT = "#08645f","#138a7e","#0b333e","#87d9c0"
ROSE, RED, WOOD, CLAY = "#e76d49","#982f2c","#7f4435","#bb6540"
DUSK, BLUE, LEAF, SHADOW = "#836761","#305565","#427447","#162f38"
LEVEL = 3.6
BASE = .16
DECK = BASE+11*LEVEL
HEIGHT = 51.6


def sun(d,x,y,r):
    for i in range(24):
        a = i*pi/12
        b = a+.095
        d.polygon([(x,y),(x+r*sin(a),y+r*cos(a)),(x+r*sin(b),y+r*cos(b))],GOLD)
    for scale,c in [(.68,INK),(.62,GOLD),(.54,WHITE)]:
        a = r*scale
        d.ellipse((x-a,y-a,x+a,y+a),c)
    d.polygon([(x+r*w*sin(i*pi/5),y-r*w*cos(i*pi/5))
               for i in range(10) for w in [.51 if i%2==0 else .21]],SEA)


class Atlas:
    def __init__(self,far):
        self.rect = {}
        self.img = Image.new("RGB",(512,512),INK)
        parts = []

        def tile(name,x,y,w,h,col):
            im = Image.new("RGB",(w,h),col)
            parts.append((im,x,y))
            self.rect[name]=(x+1.5,y+1.5,w-3,h-3)
            return ImageDraw.Draw(im)

        for i,col in enumerate((CREAM,SAND,WHITE,GOLD,SEA,JADE,INK,MINT,ROSE,RED,WOOD,CLAY,DUSK,BLUE,LEAF,SHADOW)):
            tile(col,i*24,488,24,24,col)
        # The green star rises over the water, repeated at lobby and crown.
        d=tile("crest",0,0,128,156,SEA)
        d.rectangle((4,4,123,151),outline=GOLD,width=3)
        sun(d,64,65,56)
        for y in (108,118,128,138):
            d.line([(x,y+4*sin(x*pi/24)) for x in range(9,119)],MINT if y%4 else WHITE,3)
        d=tile("name",128,0,384,64,INK)
        d.rectangle((4,4,379,59),outline=GOLD,width=2)
        lettering(d,(192,32),"ESPERA STRANDO",32,WHITE)
        for i,name in enumerate(("LIFTO","BELVIDEJO","ŜTUPARO")):
            d=tile(name,128+i*128,64,128,40,SEA)
            d.rectangle((2,2,125,37),outline=GOLD,width=2)
            lettering(d,(64,19),name,18,WHITE)
        d=tile("cornice",128,104,384,48,CREAM)
        for y,w,c in [(4,6,WHITE),(12,4,GOLD),(21,6,SEA),(31,4,SEA),(40,6,INK)]:
            d.line((0,y,383,y),c,w)
        d=tile("doors",0,156,112,128,INK)
        for x in (6,56):
            d.rectangle((x,6,x+48,122),WOOD,GOLD,2)
            for k in range(4):
                a=x+5+k*5
                b=x+43-k*5
                d.line([(a,119),(a,41+k*7),(x+24,20+k*7),(b,41+k*7),(b,119)],GOLD,2)
        sun(d,56,61,29)
        d=tile("tiles",112,156,128,128,CREAM)
        for x in range(0,128,16):
            for y in range(0,128,16):
                d.rectangle((x,y,x+15,y+15),WHITE if (x+y)%32 else SEA,INK)
        sun(d,64,64,46)
        d=tile("rail",240,156,192,48,SEA)
        for a in range(0,192,48):
            for k in (-2,-1,0,1,2):
                d.line((a+24,45,a+24+k*10,13+abs(k)*5),JADE,5)
            d.line([(a,18),(a+24,7),(a+48,18)],GOLD,2)
        d.line((0,4,191,4),GOLD,5)
        d.line((0,43,191,43),INK,5)
        d=tile("roof",240,204,192,80,JADE)
        for x in range(0,192,16):
            d.line((x,0,x,79),INK,2)
            d.line((x+2,0,x+2,79),MINT)
        d=tile("pilaster",432,156,80,128,CREAM)
        for x in range(8,78,13):
            d.rectangle((x,3,x+6,124),SAND)
            d.line((x+6,3,x+6,124),WHITE,2)
        for n in range(12):
            d=tile(str(n),n*42,284,42,42,INK)
            d.rectangle((2,2,39,39),outline=GOLD,width=2)
            lettering(d,(21,20),str(n+1),24,WHITE)
        d=tile("stone",0,326,128,128,"#e6cba5")
        for k in range(0,129,32):
            d.line((k,0,k,127),"#c9a87e")
            d.line((0,k,127,k),"#c9a87e")
        d=tile("oak",128,326,128,128,"#c68255")
        for k in range(0,128,8):
            d.line((k,0,k,127),"#985a40")
            d.line((k,k*7%107,k+8,k*7%107),"#985a40")
        d=tile("bed",256,326,96,128,WHITE)
        for k in (7,48):
            d.rounded_rectangle((k,6,k+38,28),5,"#ffe9cd",SAND)
        for y,c in [(37,MINT),(43,JADE),(74,SEA),(102,GOLD),(107,SEA),(119,MINT)]:
            d.rectangle((0,y,95,127),c)
        d=tile("window",352,326,160,128,BLUE)
        for x in range(0,160,40):
            for y in (0,64):
                d.rectangle((x,y,x+39,y+63),INK)
                d.rectangle((x+3,y+4,x+36,y+54),BLUE if (x+y)%3 else "#779796")
                d.rectangle((x+4,y+6,x+34,y+11),MINT)
                d.rectangle((x,y+56,x+39,y+63),CREAM)
        d=tile("step",0,454,128,34,CREAM)
        d.line((0,29,127,29),SAND,5)
        d.line((0,25,127,25),SEA,3)
        d=tile("stripe",128,454,256,34,ROSE)
        for x in range(0,256,32):
            d.rectangle((x,0,x+15,33),WHITE)
        d=tile("flute",386,454,124,32,SEA)
        for x in range(4,124,15):
            d.line((x,1,x,31),JADE,7)
            d.line((x+4,1,x+4,31),MINT,1)
        for x in (6,117):
            d.line((x,0,x,31),GOLD,4)
        for im,x,y in parts:
            self.img.paste(im,(x,y))
        if far:
            self.img=self.img.resize((256,256),Image.Resampling.BOX)

    def encode(self):
        b=BytesIO()
        self.img.save(b,format="PNG")
        return b.getvalue()


class Tower(Coach):
    def __init__(self,far=False):
        Builder.__init__(self)
        self.far=far
        self.sheet=Atlas(far)
        self.material("strando",self.sheet)
        self.pos,self.norm,self.uv,self.idx=self.prims["strando"]=([],[],[],[])

    def column(self,x,X,y,Y,z,Z,mat,top=None):
        # No hidden bottom faces on the floor, or caps buried inside walls.
        self.side(1,X,z,Z,y,Y,mat)
        self.side(-1,-x,z,Z,y,Y,mat)
        self.end(z,-1,x,X,y,Y,mat)
        self.end(Z,1,x,X,y,Y,mat)
        if top:
            self.deck(Y,1,x,X,z,Z,top)

    def slab(self,y,z,Z,x,X,t,mat,top):
        self.deck(y,1,x,X,z,Z,top)
        self.deck(y-t,-1,x,X,z,Z,CREAM)
        for s in (-1,1):
            self.end(z if s<0 else Z,s,x,X,y-t,y,mat)
            self.side(s,-x if s<0 else X,z,Z,y-t,y,mat)

    def outline(self,a,front,back,r):
        return [(-a,back),(-a,front+r),(-a+.29*r,front+.29*r),(-a+r,front),
                (a-r,front),(a-.29*r,front+.29*r),(a,front+r),(a,back)]

    def band(self,rim,y,Y,key,inside=None,cap=None,under=None,open_back=False):
        # Clockwise in plan. Split caps into triangles to allow bevels.
        for (x,z),(X,Z) in zip(rim,rim[1:]+([] if open_back else rim[:1])):
            self.face(key,[(X,y,Z),(x,y,z),(x,Y,z),(X,Y,Z)],(Z-z,0,x-X),inside)
        for up,h,mat in [(1,Y,cap),(-1,y,under)]:
            if mat:
                for i in range(1,len(rim)-1):
                    self.face(mat,[(x,h,z) for x,z in (rim[0],rim[i],rim[i+1])],(0,up,0))

    def stairs(self,y):
        # Ten 18 cm rises in each direction. The mid landing is a full 1.92 m deep.
        self.slab(y+1.8,4.88,6.8,-2.2,2.2,.18,SEA,"stone")
        for d in (1,-1):
            lo,hi=(-2.2,-.1) if d>0 else (.1,2.2)
            z=2 if d>0 else 4.88
            start=y if d>0 else y+1.8
            for j in range(10):
                level=start+j*.18
                p=z+d*.32*j
                self.end(p,-d,lo,hi,level,level+.18,JADE)
                if j<9:
                    self.deck(level+.18,1,lo,hi,p,p+d*.32,"step")
            self.face(CREAM,[(lo,start-.15,z),(hi,start-.15,z),
                             (hi,start+1.47,z+2.88*d),(lo,start+1.47,z+2.88*d)],(0,-1,0))
        # The middle spine separates the two runs, with the back turn kept open.
        self.column(-.1,.1,y,y+LEVEL,2,4.88,SEA)
        self.column(-2.34,-2.2,y,y+LEVEL,2,6.92,CREAM)
        self.column(2.2,2.34,y,y+LEVEL,2,6.92,CREAM)
        self.end(6.8,-1,-2.2,2.2,y,y+LEVEL,CREAM,CREAM)
        for d in (-1,1):
            self.side(d,2.34,6.92,7.45,y,y+LEVEL,CREAM,CREAM)

    def balcony(self,y,a):
        rim=self.outline(a,-8.55,-5.6,1.65)
        # The balcony is cut back at the rear so doors meet one level surface.
        self.band(rim,y-.26,y,"cornice",None,"stone",CREAM,True)
        self.band(rim,y,y+1.02,"rail","rail",open_back=True)
        self.band(rim,y+1.02,y+1.12,GOLD,GOLD,open_back=True)
        for x,X in ((-a,-6.8),(6.8,a)):
            self.end(-5.6,1,x,X,y-.26,y+1.12,SEA,SEA)

    def room(self,s,y,n):
        # Beds on the outside, the route from the gallery to the balcony stays straight.
        a,b=sorted((s*4.65,s*6.3))
        self.column(a,b,y,y+.48,-3.95,-1.48,WOOD,"bed")
        a,b=sorted((s*.36,s*1.15))
        self.column(a,b,y,y+.77,-3.5,-1.56,WOOD,GOLD)
        self.side(s,.102,-4.66,-3.06,y+1.12,y+2.33,"crest")
        self.end(-.91,1,min(s*.1,s*2.44),max(s*.1,s*2.44),y,y+3.44,CREAM,CREAM)
        self.end(-.91,1,min(s*4.46,s*6.8),max(s*4.46,s*6.8),y,y+3.44,CREAM,CREAM)
        self.end(-.91,1,min(s*2.44,s*4.46),max(s*2.44,s*4.46),y+2.59,y+3.44,SEA,SEA)
        self.end(-.90,1,s*3.45-.3,s*3.45+.3,y+2.62,y+3.22,str(n))
        # The awning shades the balcony door but keeps the open view from the bed.
        x,X=sorted((s*2.18,s*4.72))
        self.face("stripe",[(X,y+2.48,-6.5),(x,y+2.48,-6.5),(x,y+2.95,-5.64),(X,y+2.95,-5.64)],
                  (0,1,-1),"stripe")
        self.end(-6.5,-1,x,X,y+2.38,y+2.48,ROSE,CREAM)
        for u in (x,X):
            tri=[(u,y+2.48,-6.5),(u,y+2.95,-5.64),(u,y+2.48,-5.64)]
            for d in (-1,1):
                self.face(ROSE,tri,(d,0,0))
        for k in (1.54,5.56):
            self.column(k*s-.055,k*s+.055,y+1.02,y+2.8,-5.68,-5.54,SEA)
        # Low planters on alternating outer and inner balcony bays.
        k=(5.48 if (n%2==0)==(s>0) else 1.96)*s
        self.column(k-.54,k+.54,y,y+.49,-7.86,-7.36,CLAY,WOOD)
        self.column(k-.5,k+.5,y+.49,y+.83,-7.82,-7.4,LEAF,JADE)
        # Open doorway and two open windows per suite.
        for l,r in ((.1,2.45),(4.45,6.78)):
            x,X=sorted((s*l,s*r))
            self.end(-5.6,-1,x,X,y,y+1.02,JADE,CREAM)
        for k in (2.45,4.45):
            self.column(k*s-.075,k*s+.075,y,y+2.84,-5.68,-5.52,SEA)

    def storey(self,n):
        y=BASE+n*LEVEL
        # The central hole is only over the stairs. There is continuous floor around it.
        floor="stone" if n in (0,11) else "oak"
        left=-7.8 if n==0 else -6.8
        front=-7.25 if n==0 else -5.6
        back=9 if n==0 else 7.45
        if n==0:
            self.slab(y,front,back,left,-left,.16,JADE,floor)
        else:
            self.slab(y,front,2,left,-left,.16,CREAM,floor)
            self.slab(y,6.8,back,left,-left,.16,CREAM,"stone")
            for s in (-1,1):
                x,X=sorted((s*2.2,s*6.8))
                self.slab(y,2,6.8,x,X,.16,CREAM,"stone")
        if n<11:
            self.stairs(y)
        if n==0:
            self.lobby(y)
        else:
            self.balcony(y,7.42 if n<10 else 7.88)
        if n==11:
            self.terrace(y)
            return
        if n>0:
            self.column(-.1,.1,y,y+3.44,-5.6,-.91,CREAM)
            for s in (-1,1):
                self.room(s,y,n)
                # Sea-facing wing walls with open ribbon windows down both returns.
                self.side(s,6.8,-5.6,7.45,y,y+1.08,CREAM,CREAM)
                self.side(s,6.8,-5.6,7.45,y+2.8,y+3.44,CREAM,CREAM)
            self.end(-5.6,-1,-6.8,6.8,y+2.8,y+3.44,CREAM,CREAM)
            self.end(7.45,1,-6.8,6.8,y,y+1.08,CREAM,CREAM)
            self.end(7.45,1,-6.8,6.8,y+2.8,y+3.44,CREAM,CREAM)
            self.end(2,-1,2.34,6.8,y,y+3.44,"pilaster",CREAM)
            self.end(1.98,-1,3.95,5.05,y+1.13,y+2.23,str(n))
        self.end(1.98,-1,-.44,.44,y+2.57,y+3.4,str(n))

    def lift(self,y):
        self.column(2.35,6.58,y,y+3.38,2,5.5,SEA,SEA)
        self.end(1.985,-1,3.38,5.62,y,y+2.55,"doors")
        self.end(1.98,-1,3.38,5.62,y+2.6,y+3.21,"LIFTO")
        self.box(5.87,6.12,y+1.02,y+1.49,1.95,2,GOLD)

    def lobby(self,y):
        self.lift(y)
        self.deck(y+.008,1,-2.75,2.75,-6.62,-1.12,"tiles")
        for s in (-1,1):
            x,X=sorted((s*1.86,s*7.8))
            for a,b in ((y,y+.88),(y+2.9,y+3.44)):
                self.end(-7.25,-1,x,X,a,b,SEA,CREAM)
                self.side(s,7.8,-7.25,9,a,b,SEA,CREAM)
            for i in (1.86,4.84,7.64):
                self.column(s*i-.16,s*i+.16,y,y+3.44,-7.4,-7.08,"pilaster")
            for z in (-4,0,4,8.8):
                self.column(s*7.64-.16,s*7.64+.16,y,y+3.44,z-.16,z+.16,"pilaster")
            self.slab(y+3.52,-7.47,9,*sorted((s*6.81,s*8)),.33,"cornice","roof")
            self.slab(y+3.52,-7.47,-5.61,*sorted((0,s*6.81)),.33,"cornice","roof")
        self.end(9,1,-7.8,7.8,y,y+3.44,CREAM,CREAM)
        self.slab(y+3.52,7.46,9,-6.81,6.81,.33,"cornice","roof")
        self.end(-7.26,-1,-1.85,1.85,2.93,3.3,"cornice")
        self.column(-6.78,-3.3,y,y+1.04,-2.2,-1.34,"rail",WOOD)
        self.column(-6.78,-3.3,y,y+3.32,.9,1.08,JADE,GOLD)
        self.end(.884,-1,-6.05,-4,y+.72,y+3.17,"crest")
        self.column(4.06,6.6,y,y+.44,-4.2,-3.36,SEA,ROSE)
        self.column(4.06,6.6,y+.44,y+.98,-4.2,-4.01,ROSE,ROSE)
        self.end(-7.25,-1,-1.86,1.86,y+2.9,y+3.44,JADE,CREAM)

    def terrace(self,y):
        for d in (-1,1):
            self.side(d,6.8,-5.6,7.45,y,y+1.16,"rail","rail")
            x,X=sorted((d*4.9,d*6.15))
            self.box(x,X,y,y+.36,-4.7,-2.45,SEA,"stripe")
            self.box(x,X,y+.36,y+.84,-2.78,-2.45,"stripe")
        self.end(7.45,1,-6.8,6.8,y,y+1.16,"rail","rail")
        self.lift(y)
        self.box(-2.35,-2.2,y,y+3.38,2,6.94,CREAM)
        self.box(2.2,2.35,y,y+3.38,2,6.94,CREAM)
        self.box(-2.2,2.2,y,y+3.38,6.8,6.94,CREAM)
        self.box(-.1,.1,y,y+1.15,2,4.88,SEA,GOLD)
        self.front_guard(y)
        self.end(1.99,-1,-2.21,2.21,y+2.58,y+3.38,"ŜTUPARO","ŜTUPARO")
        self.box(-6.62,-2.35,y,y+3.38,2,5.5,JADE)
        self.end(1.98,-1,-6.4,-2.6,y+1.01,y+2.22,"BELVIDEJO")
        self.deck(y+.009,1,-2.72,2.72,-5.12,.32,"tiles")
        # Raised shade sails at the two corners leave the pier visible from the centre.
        for s in (-1,1):
            for x in (3.88,6.58):
                for z in (-5.29,-1.55):
                    self.box(s*x-.07,s*x+.07,y,y+2.9,z-.07,z+.07,GOLD)
            self.slab(y+3,-5.47,-1.37,*sorted((s*3.69,s*6.77)),.1,ROSE,"stripe")

    def front_guard(self,y):
        self.box(-2.2,-.1,y,y+1.15,2,2.1,"rail",GOLD)

    def exterior(self):
        # A scalloped entrance, framed by slatted limestone and copper pilasters.
        rim=self.outline(3.88,-9,-6.82,1.08)
        self.band(rim,2.85,3.18,"cornice",None,"roof",WHITE)
        self.end(-9,-1,-2.79,2.79,3.18,4.16,"name",SEA)
        for s in (-1,1):
            self.box(2.47*s-.106,2.47*s+.106,0,2.85,-8.55,-8.35,GOLD)
            for z in (-5.47,-.86,2.25,7.26):
                self.box(s*6.77-.16,s*6.77+.16,3.66,DECK,z-.19,z+.19,"pilaster")
            for x in (s*4.6,s*2.23):
                self.box(x-.14,x+.14,3.68,DECK,7.35,7.55,SEA)
            if not self.far:
                for n in range(1,11):
                    y=BASE+n*LEVEL
                    self.side(s,6.816,-5.56,7.42,y+.62,y+.97,SEA)
                    self.side(s,6.817,-5.56,7.42,y+2.81,y+3.16,"cornice")
                    for z in (-4.04,-2.46,.68,3.62,5.24,6.32):
                        self.side(s,6.807,z-.072,z+.072,y+1.08,y+2.8,SEA,SEA)
                    for a,b in ((-5.4,-4.07),(2.29,3.78)):
                        self.side(s,6.82,a,b,y+1.06,y+2.81,"flute",JADE)
            # Coral fins and gilded edges bracket the balcony fronts.
            self.box(6.27*s-.18,6.27*s+.18,3.58,DECK+1,-8.1,-7.72,ROSE)
            self.end(-8.12,-1,6.27*s-.046,6.27*s+.046,3.61,DECK+1,GOLD)
        self.box(-.57,.57,3.7,DECK,-5.83,-5.58,SEA)
        # A continuous vertical accent on the sea side, stepped like a ship's prow.
        self.box(-.97,.97,3.38,DECK+.94,-8.77,-8.4,"flute",GOLD)
        self.box(-.52,.52,4.13,DECK-1.82,-8.86,-8.68,CREAM,GOLD)
        self.box(-.13,.13,4.16,DECK-2.14,-8.89,-8.85,GOLD)
        self.box(-1.19,1.19,DECK-1.85,DECK+1.14,-8.948,-8.33,SEA,GOLD)
        self.end(-8.96,-1,-1.16,1.16,DECK-1.74,DECK+1.08,"crest")
        for s in (-1,1):
            self.box(s*1.31-.095,s*1.31+.095,DECK-1.4,DECK+1.09,-8.71,-8.39,GOLD)
            self.box(s*1.56-.095,s*1.56+.095,DECK-1,DECK+.89,-8.67,-8.39,ROSE)
        # An ivory band below the cornice ties the two balconies together.
        self.end(-8.575,-1,-6.1,6.1,DECK-.38,DECK-.24,CREAM,CREAM)
        self.box(-2.21,2.21,3.66,DECK,7.36,7.65,"pilaster")
        self.box(-1.04,1.04,3.66,DECK,7.6,7.73,"flute")
        self.end(7.75,1,-.99,.99,DECK-3.1,DECK-.25,"crest")
        # The skyline steps inward toward a bronze sun dial and folded copper crown.
        rim=self.outline(6.92,1.66,7.28,1.35)
        self.band(rim,DECK+3.38,43.62,"cornice",None,"roof",WHITE)
        for w,z,Z,y,Y,c in ((5.45,1.87,7,43.62,44.51,CREAM),(4.42,2,6.6,44.51,45.17,JADE),
                             (2.6,2.1,6.51,45.17,47.38,CREAM),(1.99,2.46,6.18,47.38,48.05,GOLD)):
            self.box(-w,w,y,Y,z,Z,c,"roof")
        self.box(-1.72,1.72,42.72,47.87,1.35,2.6,SEA)
        self.end(1.332,-1,-1.61,1.61,43.52,47.52,"crest")
        self.end(6.53,1,-1.46,1.46,44.61,47.34,"crest")
        for s in (-1,1):
            self.box(s*1.86-.12,s*1.86+.12,43.62,47.74,1.39,2.69,GOLD)
            for i in range(3):
                x=s*(2.38+.67*i)
                self.box(x-.136,x+.136,43.62,47.17-i*.74,1.74,2.56,ROSE,GOLD)
        for (x,z),(X,Z) in zip([(-2,2.42),(2,2.42),(2,6.22),(-2,6.22)],
                               [(2,2.42),(2,6.22),(-2,6.22),(-2,2.42)]):
            self.face("roof",[(x,48.05,z),(X,48.05,Z),(0,50.42,4.32)],(0,1,0))
        self.box(-.105,.105,50.15,HEIGHT,4.21,4.43,GOLD)

    def silhouette(self):
        self.box(-8,8,0,3.66,-7.37,9,SEA,CREAM)
        self.box(-6.8,6.8,3.66,DECK,-5.6,7.45,"window","stone")
        self.box(-6.56,6.56,DECK,DECK+3.38,2,6.91,CREAM)
        for n in range(1,12):
            y=BASE+n*LEVEL
            rim=self.outline(7.42 if n<10 else 7.88,-8.55,-5.6,1.65)
            self.band(rim,y-.26,y,"cornice",None,"stone",CREAM,True)
            self.band(rim,y,y+1.02,"rail",None,None,None,True)
            if n<11:
                self.end(-5.62,-1,-6.8,6.8,y+2.8,y+3.4,CREAM)
                for d in (-1,1):
                    self.side(d,6.815,-5.6,7.45,y,y+1,CREAM)
                self.end(7.46,1,-6.8,6.8,y,y+1.02,CREAM)

    def build(self):
        if self.far:
            self.silhouette()
        else:
            for n in range(12):
                self.storey(n)
        self.exterior()
        return self.glb("Espera Strando")


if __name__=="__main__":
    OUT.mkdir(exist_ok=True)
    for far in (False,True):
        tower=Tower(far)
        data=tower.build()
        path=OUT/("skyline.glb" if far else "turo.glb")
        if "--check" in sys.argv:
            if path.read_bytes()!=data:
                sys.exit("Regenerate "+str(path))
        else:
            path.write_bytes(data)
        print(path.name,len(tower.idx)//3,"triangles",len(data),"bytes")
