"""Lodging in Fora Haveno. Street toward -Z, pickup to the right (+X)."""
from io import BytesIO
from math import sin, cos, pi, hypot
from pathlib import Path
import sys
from PIL import Image, ImageDraw
from generate_city_kit import Builder
from levita_coach import Coach

OUT=Path(__file__).resolve().parents[1]/"assets/fora-haveno/city/fora-cottage/farmhouse_cream.glb"
INK,BLUE,PINE,SEA="#172a32","#263947","#12514b","#278173"
IVORY,CREAM,GOLD,LIGHT="#fff2d3","#f0d4a0","#e7a441","#ffe59a"
RED,CLAY,OAK,DARK="#cc4329","#a94c34","#9e5830","#513329"
SAGE,LEAF,STONE,MINT="#94b3a0","#477532","#797773","#59a693"


class Sheet:
    def __init__(self):
        self.img=Image.new("RGB",(512,512),INK)
        self.rect={}
        d=ImageDraw.Draw(self.img)

        def tile(k,x,y,w,h,c):
            d.rectangle((x,y,x+w-1,y+h-1),c)
            self.rect[k]=x+2,y+2,w-4,h-4

        for i,c in enumerate((INK,BLUE,PINE,SEA,IVORY,CREAM,GOLD,LIGHT,RED,CLAY,OAK,DARK,SAGE,LEAF,STONE,MINT)):
            tile(c,32*i,480,32,32,c)
        tile("slate",0,0,256,192,INK)
        for j in range(16):
            for i in range(17):
                x,y=i*16-8*(j%2),j*12-1
                c=("#344a5b","#3b5262","#304552","#435567")[(i*3+j*i*i+j*5)%4]
                d.polygon([(x,y),(x+14,y),(x+14,y+8),(x+11,y+10),(x+3,y+10),(x,y+8)],c)
                d.line((x+3,y+9,x+11,y+9),"#536878")
        tile("lap",256,0,256,192,"#f0d8a8")
        for y in range(3,189,14):
            d.line((257,y,510,y),"#aa7951",2)
            d.line((257,y+2,510,y+2),IVORY,2)
        tile("plank",0,192,256,96,DARK)
        for j in range(9):
            y=194+10*j
            d.rectangle((1,y,254,y+8),("#af6b40","#b7784c","#a66640")[j%3])
            for x in range(9+(j*73)%114,254,111):
                d.line((x,y,x,y+8),DARK)
                d.point((x-3,y+1),DARK)
        tile("shutter",256,192,48,96,PINE)
        for y in range(200,281,7):
            d.rectangle((262,y,297,y+4),SEA)
            d.line((262,y,297,y),MINT)
        tile("brick",304,192,112,96,"#d1b699")
        tile("rock",0,288,128,64,"#62574c")
        for key,w,h,colours in (("brick",20,12,("#983d28","#b24d32","#c16a42")),
                                ("rock",32,16,("#9a9081","#b4a38c","#8e8475"))):
            X,Y,W,H=self.rect[key]
            for j in range(0,H,h):
                for i in range(0,W+w,w):
                    x=X+i-w//2*((j//h)%2)
                    if x<X+W:
                        d.rectangle((max(X,x),Y+j,min(X+W,x+w-2),Y+j+h-2),colours[(i//w+j//h)%3])
        tile("copper",128,288,128,64,SEA)
        for x in range(131,251,15):
            d.line((x,289,x,350),PINE,2)
            d.line((x+2,289,x+2,350),MINT)
        tile("fret",256,288,256,32,PINE)
        for x in range(261,506,25):
            d.polygon([(x,304),(x+10,295),(x+20,304),(x+10,313)],CREAM)
            d.polygon([(x+5,304),(x+10,300),(x+15,304),(x+10,308)],CLAY)
        for y in (291,316): d.line((257,y,510,y),GOLD,2)
        tile("panel",256,320,256,32,SAGE)
        for x in range(259,510,10):
            d.line((x,321,x,351),"#708e7e")
            d.line((x+1,321,x+1,351),"#b4cbb4")
        for x,key in [(64,"port"),(192,"medal")]:
            tile(key,x-64,352,128,128,PINE)
            for r,c in [(59,INK),(56,GOLD),(52,IVORY),(48,BLUE)]:
                d.ellipse((x-r,416-r,x+r,416+r),c)
        d.ellipse((23,375,105,457),"#44737a")
        d.polygon([(29,408),(60,380),(87,386),(35,428)],"#769799")
        d.line((64,367,64,465),IVORY,5)
        d.line((15,416,113,416),IVORY,5)
        for j in range(8):
            def pt(r,t): return (192+r*sin(t),416-r*cos(t))
            a=j*pi/4
            d.polygon([pt(12,a-.39),pt(44 if j%2==0 else 31,a),pt(12,a+.39)],IVORY)
            d.polygon([pt(12,a-.39),pt(44 if j%2==0 else 31,a),pt(12,a)],GOLD)
        d.ellipse((180,404,204,428),GOLD)
        d.ellipse((185,409,199,423),CLAY)
        tile("print",256,352,144,128,DARK)
        d.rectangle((261,357,394,474),CREAM)
        d.rectangle((266,362,389,469),"#ed9961")
        d.ellipse((332,371,368,407),LIGHT)
        d.polygon([(266,394),(293,383),(322,416),(371,394),(389,397),(389,445),(266,445)],SEA)
        d.rectangle((266,420,389,469),BLUE)
        d.polygon([(312,420),(316,382),(324,382),(328,420)],IVORY)
        d.rectangle((314,393,326,401),RED)
        d.rectangle((313,380,327,384),INK)
        d.rectangle((316,373,324,379),LIGHT)
        d.polygon([(311,374),(320,367),(329,374)],RED)
        for j in range(5):
            d.line([(x,427+8*j+2*sin(x*.21+j)) for x in range(267,389)],MINT,2)
        tile("rug",400,352,112,128,CLAY)
        for r,c in [(4,CREAM),(8,PINE),(15,CREAM),(18,CLAY)]:
            d.rectangle((400+r,352+r,511-r,479-r),c)
        for x in (439,473):
            for y in (390,416,442):
                d.polygon([(x-15,y),(x,y-12),(x+15,y),(x,y+12)],CREAM)
                d.polygon([(x-10,y),(x,y-7),(x+10,y),(x,y+7)],PINE)

    def encode(self):
        data=BytesIO()
        self.img.save(data,format="PNG")
        return data.getvalue()


class Cottage(Coach):
    def __init__(self):
        Builder.__init__(self)
        self.sheet=Sheet()
        self.material("cottage",self.sheet)
        self.pos,self.norm,self.uv,self.idx=self.prims["cottage"]=([],[],[],[])

    def beam(self,x,y,X,Y,z,w,d,m,side=False):
        length=hypot(X-x,Y-y)
        dx,dy=(y-Y)*w/(2*length),(X-x)*w/(2*length)
        corners=[(x-dx,y-dy),(X-dx,Y-dy),(X+dx,Y+dy),(x+dx,y+dy)]
        def point(i,s):
            a,b=corners[i%4]
            c=z+s*d/2
            return (c,b,a) if side else (a,b,c)
        for s in (-1,1):
            self.face(m,[point(i,s) for i in range(4)],(s,0,0) if side else (0,0,s))
        for i in range(4):
            a,b=corners[i]
            u,v=corners[(i+1)%4]
            self.face(m,[point(i,-1),point(i+1,-1),point(i+1,1),point(i,1)],
                      (0,a-u,v-b) if side else (v-b,a-u,0))

    def wall(self,s,side,windows,door=None):
        r,half=(4.5,4) if side else (4,4.5)
        def block(a,b,y,Y,u,v,m):
            z,Z=sorted(((r+u)*s,(r+v)*s))
            if side: self.box(z,Z,y,Y,a,b,m)
            else: self.box(a,b,y,Y,z,Z,m)
        def panel(a,b,y,Y,u,m,inside=False):
            t=-s if inside else s
            if side: self.side(t,(r+u)*(-1 if inside else 1),a,b,y,Y,m)
            else: self.end((r+u)*s,t,a,b,y,Y,m)
        def fill(a,b,y,Y):
            self.sheet.rect[y,Y]=(258,2+(3.48-Y)*188/3.08,252,188*(Y-y)/3.08)
            panel(a,b,y,Y,0,(y,Y))
            panel(a,b,y,Y,-.18,IVORY,True)
            if y<1.15:
                panel(a,b,y,1.15,-.186,"panel",True)
                block(a,b,1.13,1.19,-.207,-.177,PINE)
                block(a,b,.4,.49,-.21,-.176,DARK)
        holes=[(c-.74,c+.74,1.21,2.66) for c in windows]
        if door is not None: holes.append((door-.815,door+.815,.4,2.76))
        start=-half
        for a,b,y,Y in sorted(holes):
            fill(start,a,.4,3.48)
            fill(a,b,Y,3.48)
            for x in (a,b): block(x-.06,x+.06,y,Y,-.205,.077,PINE)
            block(a-.13,b+.13,Y,Y+.115,-.2,.1,PINE)
            block(a-.16,b+.16,Y+.115,Y+.165,-.19,.14,IVORY)
            if y>.4:
                fill(a,b,.4,y)
                block(a-.12,b+.12,y-.09,y,-.22,.155,SEA)
                c=(a+b)/2
                block(c-.036,c+.036,y,Y,-.086,.004,IVORY)
                block(a,b,1.94,2.005,-.055,.02,IVORY)
                if door is None or s<0:
                    for d in (-1,1):
                        u=c+d*1.015
                        block(u-.194,u+.194,y,Y,0,.06,PINE)
                        panel(u-.19,u+.19,y,Y,.065,"shutter")
                if side and s>0:
                    block(a,b,.89,1.08,.04,.38,CLAY)
                    block(a-.03,b+.03,1.053,1.106,.03,.4,OAK)
                    for j in range(7):
                        u=a+.12+j*.204
                        h=1.17+(j*2%3)*.072
                        block(u-.103,u+.103,1.1,h,.1,.30,LEAF)
                        block(u-.078,u+.078,h-.03,h+.09,.135,.265,(RED,GOLD,IVORY)[j%3])
            else:
                for edge,k in ((a,-1),(b,1)):
                    u,v=sorted((edge+k*.061,edge+k*.814))
                    block(u,v,.42,2.74,.07,.143,CLAY)
                    for lo,hi in ((.55,1.15),(1.47,2.58)): panel(u+.09,v-.09,lo,hi,.15,RED)
                    knob=edge+k*.69
                    block(knob-.043,knob+.043,1.28,1.37,.14,.213,GOLD)
            start=b
        fill(start,half,.4,3.48)

    def shell(self):
        box=self.box
        box(-4.54,4.54,0,.387,-4.04,4.04,STONE)
        for s in (-1,1):
            for x in (-4.5,-3,-1.5,0,1.5,3):
                self.end(s*4.05,s,x,x+1.5,0,.386,"rock")
            for z in (-4,-2,0,2): self.side(s,4.55,z,z+2,0,.386,"rock")
        box(-4.56,4.56,.345,.4,-4.06,4.06,PINE)
        for z in (-4,-2,0,2):
            for x in (-4.5,0): self.deck(.405,1,x,x+4.5,z,z+2,"plank")
        self.wall(-1,False,(-2.87,2.87),0)
        self.wall(1,False,(-2.28,),3.19)
        self.wall(1,True,(-1.71,1.71))
        self.wall(-1,True,(-.22,))
        self.deck(.418,1,-1.04,1.04,-2.85,.09,"rug")
        self.end(3.79,-1,-.89,2.26,2.86,3.095,"fret")
        self.side(1,-4.29,1.17,2.65,1.65,2.9,"print")
        for s in (-1,1):
            for t in (-1,1): box(s*4.42-.135,s*4.42+.135,.39,3.51,t*3.92-.14,t*3.92+.14,IVORY)
            box(-4.55,4.55,3.19,3.46,3.95*s-.12,3.95*s+.12,PINE)
            self.end(s*4.08,s,-4.5,4.5,3.22,3.43,"fret")
            box(4.42*s-.14,4.42*s+.14,3.18,3.49,-4,4,PINE)
            self.side(s,4.57,-3.97,3.97,3.22,3.44,"fret")
        self.deck(3.45,-1,-4.5,4.5,-4,4,"plank")
        for x in (-3.95,-1.98,0,1.98,3.95): box(x-.078,x+.078,3.22,3.45,-3.83,3.83,DARK)
        box(-.04,.04,2.91,3.23,-.04,.04,INK)
        box(-.19,.19,2.62,2.91,-.19,.19,LIGHT)
        for y in (2.59,2.91): box(-.22,.22,y,y+.035,-.22,.22,GOLD)

    def roof(self):
        box=self.box
        for s in (-1,1):
            for a,b in ((-4.96,0),(0,4.96)):
                self.face("slate",[(a,3.19,4.52*s),(b,3.19,4.52*s),(b,6.58,0),(a,6.58,0)],(0,1,0),DARK)
            box(-5,5,3.035,3.23,s*4.5-.08,s*4.5+.08,PINE)
            box(-5,5,3.17,3.23,s*4.5-.098,s*4.5+.098,IVORY)
            self.face(PINE,[(4.5*s,3.46,-4.14),(4.5*s,3.46,4.14),(4.5*s,6.57,0)],(s,0,0))
            for i in (-3,-2,-1,1,2,3):
                box(4.51*s-.04,4.51*s+.04,3.49,6.45-.75*abs(i),i-.037,i+.037,SEA)
            for d in (-1,1):
                self.beam(4.59*d,3.13,0,6.59,4.96*s,.225,.18,IVORY,True)
                self.beam(4.5*d,3.02,0,6.42,4.9*s,.105,.21,SEA,True)
                if s>0 or d<0: self.beam(2.6*d,3.55,1.05*d,4.63,4.6*s,.105,.15,CREAM,True)
            self.side(s,4.577,-.76,.76,3.72,5.24,"port")
            box(4.92*s-.11,4.92*s+.11,5.76,6.84,-.075,.075,GOLD)
        box(-5.04,5.04,6.51,6.65,-.1,.1,BLUE)
        for j in range(4): box(-5.1,-4.48,.3+j*1.78,.3+(j+1)*1.78,1.33,2.31,"brick")
        box(-5.16,-4.42,0,.56,1.22,2.42,"rock")
        box(-5.15,-4.43,7.26,7.44,1.24,2.4,CLAY)
        box(-5.18,-4.4,7.44,7.57,1.19,2.45,STONE)
        for z in (1.53,2.1): box(-4.96,-4.63,7.57,7.92,z-.165,z+.165,CLAY,INK)

    def porch(self):
        box=self.box
        box(-4.46,4.46,0,.398,-6.34,-4.06,DARK)
        for i in range(3):
            x=-4.46+8.92*i/3
            self.deck(.4,1,x,x+8.92/3,-6.34,-4.05,"plank")
        self.end(-6.351,-1,-4.46,4.46,.1,.365,"fret")
        for s in (-1,1):
            self.side(s,4.468,-6.34,-4.06,.1,.37,"fret")
            for u in (1.33,4.22):
                x=s*u
                for r,y,Y,m in ((.18,0,.74,PINE),(.192,.74,.82,IVORY),(.116,.82,2.49,SEA),
                                (.159,2.49,2.56,GOLD),(.18,2.56,2.79,PINE)):
                    box(x-r,x+r,y,Y,-6.12-r,-6.12+r,m)
                self.end(-6.244,-1,x-.038,x+.038,.85,2.47,IVORY)
                self.beam(-6.12,2.08,-5.31,2.91,x,.124,.12,PINE,True)
                self.beam(x,1.99,x+(.76 if u<2 else -.76)*s,2.74,-6.12,.122,.136,PINE)
            for y in (.53,1.28):
                box(s*2.77-1.46,s*2.77+1.46,y,y+.096,-6.21,-6.03,PINE)
                box(s*4.22-.079,s*4.22+.079,y,y+.096,-6.12,-4.04,PINE)
            for i in range(9):
                x=s*(1.58+i*.297)
                box(x-.048,x+.048,.626,1.28,-6.17,-6.07,IVORY)
            for i in range(6):
                box(s*4.22-.049,s*4.22+.049,.626,1.28,-5.91+i*.307,-5.81+i*.307,IVORY)
            box(2.84*s-1.84,2.84*s+1.84,2.65,2.85,-6.43,-6.08,PINE)
            self.end(-6.44,-1,2.84*s-1.84,2.84*s+1.84,2.665,2.84,"fret")
            self.face("copper",[(4.74*s,2.86,-6.53),(.78*s,2.86,-6.53),
                                (.78*s,3.4,-3.9),(4.74*s,3.4,-3.9)],(0,1,0),OAK)
            self.beam(-6.54,2.8,-3.9,3.34,s*4.72,.14,.14,CREAM,True)
            # Clip the low eaves at the front wall so the roof stays out of the room.
            self.face("slate",[(1.59*s,2.81,-6.65),(1.59*s,2.81,-4),
                               (0,4.29,-4),(0,4.29,-6.65)],(0,1,0),DARK)
            for m,d in (("slate",1),(DARK,-1)):
                self.face(m,[(.82*s,3.527,-4),(0,4.29,-3.02),(0,4.29,-4)],(0,d,0))
            self.beam(1.64*s,2.76,0,4.3,-6.65,.17,.15,IVORY)
            self.beam(1.5*s,2.7,0,4.1,-6.55,.106,.16,GOLD)
        for face in (-1,1):
            self.face(PINE,[(-1.57,2.72,-6.39),(1.57,2.72,-6.39),(0,4.26,-6.39)],(0,0,face))
        box(-1.6,1.6,2.65,2.79,-6.51,-6.08,CREAM)
        self.end(-6.433,-1,-.418,.418,2.841,3.677,"medal")
        box(-.064,.064,4.237,4.33,-6.7,-3,BLUE)
        for c,r,z,d in ((0,1.15,-6.34,-1),(3.19,.96,4.06,1)):
            for j in (0,1):
                a,b=sorted((z+d*.32*j,z+d*.32*(j+1)))
                box(c-r,c+r,0,.4-.2*j,a,b,OAK,"plank")
        for r,y,Y,m in [(.11,1.94,2.18,LIGHT),(.135,1.89,1.94,PINE),(.15,2.18,2.24,GOLD)]:
            box(-1.55-r,-1.55+r,y+.16,Y+.16,-5.78-r,-5.78+r,m)
        box(-1.6,-1.5,2.38,2.47,-6.12,-5.73,INK)
        box(-3.63,-1.95,.82,.91,-4.77,-4.27,OAK)
        box(-3.63,-1.95,.94,1.23,-4.37,-4.27,OAK)
        for x in (-3.47,-2.11): box(x-.06,x+.06,.4,.82,-4.69,-4.34,PINE)


if __name__=="__main__":
    model=Cottage()
    model.shell()
    model.roof()
    model.porch()
    data=model.glb("Fora Haveno")
    if "--check" in sys.argv:
        if OUT.read_bytes()!=data: sys.exit("Regenerate "+str(OUT))
    else:
        OUT.parent.mkdir(parents=True,exist_ok=True)
        OUT.write_bytes(data)
    print(OUT.name,len(model.idx)//3,"triangles",len(data),"bytes")
