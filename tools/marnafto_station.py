"""Original OUTLAND station kit. Fixed 24 x 22 m footprint, road at -Z."""
from io import BytesIO
from pathlib import Path
from math import pi, sin, cos
import sys

from PIL import Image, ImageDraw
from generate_city_kit import Builder
from levita_coach import Coach, lettering

OUT=Path(__file__).resolve().parents[1]/"assets/marnafto/stacio.glb"
BLUE,NAVY,INK,SKY="#124188","#112d59","#101d30","#4993c3"
ORANGE,SUN,WHITE,WARM="#ff701d","#ffb039","#f5f1df","#ffebbb"
GREY,STEEL,PALE,TEAL="#838e92","#435258","#c4d3d1","#148887"
RED,GREEN,WOOD,TAR="#d7422f","#5e943b","#b27043","#28282c"


class Atlas:
    def __init__(self):
        self.img=Image.new("RGB",(512,512),BLUE)
        self.rect={}
        d=ImageDraw.Draw(self.img)
        def tile(key,x,y,w,h,c):
            d.rectangle((x,y,x+w-1,y+h-1),c)
            self.rect[key]=x+2,y+2,w-4,h-4
        for i,c in enumerate((BLUE,NAVY,INK,SKY,ORANGE,SUN,WHITE,WARM,GREY,STEEL,PALE,TEAL,RED,GREEN,WOOD,TAR)):
            tile(c,i*32,480,32,32,c)

        # Oil over water. The white derrick is held inside the orange drop.
        tile("drop",0,0,128,128,BLUE)
        d.ellipse((19,21,109,111),ORANGE)
        d.polygon([(64,4),(26,43),(102,43)],ORANGE)
        for x in (42,86): d.line((x,94,64,36),WHITE,6)
        for j in range(3):
            y=47+j*15
            r=5+j*6
            d.line((64-r,y,70+r,y+15),WHITE,3)
            d.line((64+r,y,58-r,y+15),WHITE,3)
        d.line((54,37,74,37),WHITE,5)
        d.rectangle((29,90,99,95),WHITE)
        for y in (103,113):
            d.line([(x,y+3*sin(x*.15)) for x in range(9,120)],WHITE,4)
        tile("word",128,0,384,64,BLUE)
        lettering(d,(320,31),"MARNAFTO",54,WHITE)
        tile("slogan",128,64,384,32,NAVY)
        lettering(d,(320,80),"NAFTO EL NIAJ PROPRAJ PLATFORMOJ",16,WHITE)
        tile("grade",128,96,192,32,BLUE)
        lettering(d,(224,112),"BENZINO • DIZELO",16,WHITE)
        tile("price",320,96,192,32,INK)
        lettering(d,(416,112),"2 kr/L",24,SUN)
        for j in range(4):
            x=64*j
            tile(j,x,128,64,64,ORANGE)
            lettering(d,(x+32,159),str(j+1),51,WHITE)
        tile("meter",256,128,128,96,INK)
        d.rectangle((263,135,376,165),PALE)
        lettering(d,(319,150),"2.00 kr/L",19,NAVY)
        for j in range(3):
            for k in range(4):
                d.rectangle((267+14*k,173+14*j,277+14*k,183+14*j),GREY if k<3 else ORANGE)
        d.rectangle((331,176,374,185),TAR)
        d.line((334,179,371,179),WHITE,2)
        d.rectangle((334,195,371,207),GREEN)
        tile("register",384,128,128,96,NAVY)
        d.rectangle((391,136,505,187),INK)
        lettering(d,(448,164),"KASO",29,SUN)
        for i in range(6): d.rectangle((395+i*18,197,406+i*18,209),TEAL if i<4 else ORANGE)
        for i,(name,color) in enumerate([("TRINKAĴOJ",BLUE),("MANĜAĴOJ",ORANGE),
                                          ("KAFO",NAVY),("KASO",BLUE)]):
            x=i*128
            tile(name,x,224,128,32,color)
            lettering(d,(x+64,240),name,18 if i<2 else 22,WHITE)

        # Distinct products, shelf lips, prices and fridge reflections in one atlas.
        for kind in range(2):
            left=kind*192
            tile(("cool","food")[kind],left,256,192,192,INK if not kind else "#503126")
            for j in range(4):
                y=263+j*45
                for k in range(10):
                    x=left+7+18*k
                    c=(ORANGE,GREEN,RED,TEAL,SKY,SUN)[(k//2+j*2+kind)%6]
                    if kind:
                        d.rectangle((x,y+5,x+15,y+31),c)
                        d.line((x+1,y+7,x+14,y+7),WARM,2)
                        d.ellipse((x+2,y+13,x+13,y+24),WHITE)
                        d.polygon([(x+7,y+15),(x+4,y+21),(x+10,y+21)],c)
                    else:
                        d.rounded_rectangle((x+1,y+7,x+14,y+31),4,c)
                        d.rectangle((x+5,y+3,x+10,y+10),c)
                        d.rectangle((x+4,y+1,x+11,y+4),WHITE)
                        d.rectangle((x+2,y+15,x+13,y+23),WARM)
                        d.line((x+4,y+18,x+10,y+18),c,2)
                d.rectangle((left+3,y+33,left+188,y+38),GREY)
                for k in range(5): d.rectangle((left+8+36*k,y+34,left+24+36*k,y+37),WARM)
        tile("tile",384,256,128,128,PALE)
        for i in range(8):
            for j in range(8):
                x,y=386+i*15.5,258+j*15.5
                d.rectangle((x,y,x+14,y+14),WHITE if (i+j)%2 else "#d6d7c9")
        tile("concrete",384,384,128,96,"#a9a99f")
        for x in (387,448,508): d.line((x,386,x,478),"#888983")
        for y in (387,432,476): d.line((386,y,510,y),"#888983")
        for i in range(2):
            tile(("water","cafe")[i],128*i,192,128,32,(TEAL,RED)[i])
            lettering(d,(64+128*i,208),("AKVO","FREŜA")[i],19,WHITE)
        tile("band",0,448,384,32,BLUE)
        d.rectangle((1,452,383,460),ORANGE)
        d.line((0,468,383,468),WHITE,3)

    def encode(self):
        b=BytesIO()
        self.img.save(b,format="PNG")
        return b.getvalue()


class Station(Coach):
    def __init__(self):
        Builder.__init__(self)
        self.sheet=Atlas()
        self.material("marnafto",self.sheet)
        self.pos,self.norm,self.uv,self.idx=self.prims["marnafto"]=([],[],[],[])

    def curve(self,x,z,w,d,r,lo,hi,m,cap=None):
        # A radiused horizontal slab with a continuous depth-tested edge.
        perimeter=[]
        for a,s,t in ((0,1,1),(1,-1,1),(2,-1,-1),(3,1,-1)):
            for j in range(5):
                angle=pi*.5*(a+j/4)
                perimeter.append((x+s*(w-r)+r*cos(angle),z+t*(d-r)+r*sin(angle)))
        for i,(a,b) in enumerate(perimeter):
            u,v=perimeter[(i+1)%len(perimeter)]
            self.face(m,[(a,lo,b),(u,lo,v),(u,hi,v),(a,hi,b)],(v-b,0,a-u))
        if cap:
            self.face(cap,[(a,hi,b) for a,b in perimeter],(0,1,0))
            self.face(WHITE,[(a,lo,b) for a,b in perimeter],(0,-1,0))

    def canopy(self):
        box=self.box
        # The two posts sit in the islands. All four approach lanes are clear.
        self.curve(0,-4,8.86,5.66,1.42,5,6.04,BLUE,GREY)
        self.curve(0,-4,8.9,5.7,1.46,5.04,5.21,ORANGE)
        self.curve(0,-4,8.88,5.68,1.44,5.28,5.34,WHITE)
        self.curve(0,-4,8.9,5.7,1.46,5.95,6.07,SKY)
        for s in (-1,1):
            # The name has clear space on its own projecting centre panel.
            box(-3.84,3.84,4.92,6.19,-4+5.65*s-.21,-4+5.65*s+.21,BLUE)
            self.end(-4+5.866*s,s,-3.48,3.48,4.99,6.12,"word")
            self.side(s,8.87,-6.11,-1.89,5.32,5.93,"word")
            for a in (-1,1):
                for j in range(3):
                    x=a*(4.87-j*.17)
                    self.end(-4+5.67*s,s,x-.65+j*.17,x+.65-j*.17,5.77-.15*j,5.85-.15*j,WHITE)
            for x in (-6,-1.36,1.36,6):
                z=-4+s*2.78
                box(x-.18,x+.18,4.956,4.995,z-1.15,z+1.15,WARM)
        for i,x in enumerate((-3.5,3.5)):
            self.curve(x,-4,.67,4.27,.53,.061,.23,GREY,PALE)
            self.curve(x,-4,.69,4.29,.55,.091,.185,SUN)
            for w,y,Y,m in ((.39,.23,.61,NAVY),(.3,.61,4.54,WHITE),(.4,4.54,4.83,ORANGE),(.56,4.83,5,BLUE)):
                box(x-w,x+w,y,Y,-4-w,-4+w,m)
            for s in (-1,1):
                self.side(s,x*s+.304,-4.23,-3.77,.61,4.54,BLUE)
                box(x-.63,x+.63,3.02,4.32,-4+s*.34-.1,-4+s*.34+.1,BLUE)
                self.end(-4+s*.45,s,x-.6,x+.6,3.07,4.27,"drop")
                self.pump(x,-4+s*3.02,2*i+(1 if s>0 else 0))
                for z in (-8,-.0):
                    q=x+s*.26
                    box(q-.067,q+.067,.23,.87,z-.067,z+.067,SUN)
                    box(q-.073,q+.073,.59,.71,z-.073,z+.073,INK)

    def pump(self,x,z,number):
        box=self.box
        for w,d,y,Y,m in ((.46,.62,.23,.36,NAVY),(.35,.53,.36,1.16,WHITE),(.39,.57,1.16,1.92,BLUE),
                          (.41,.59,1.92,2.06,ORANGE),(.43,.61,2.06,2.12,WHITE)):
            box(x-w,x+w,y,Y,z-d,z+d,m)
        for s in (-1,1):
            self.end(z+.58*s,s,x-.286,x+.286,1.25,1.82,number)
            self.end(z+.537*s,s,x-.28,x+.28,.48,1.03,"drop")
            self.side(s,x*s+.396,z-.455,z+.455,1.23,1.85,"meter")
            self.side(s,x*s+.36,z-.49,z+.49,.54,.79,"grade")
            # Nozzles dock beside the keypad, with a raised hose loop.
            q=x+s*.43
            for z0,z1 in ((.47,.515),(.83,.875)):
                box(q-.026,q+.026,.6,1.73,z+z0,z+z1,TAR)
            box(q-.026,q+.026,.55,.61,z+.47,z+.875,TAR)
            box(q-.026,q+.026,1.7,1.77,z+.47,z+.875,TAR)
            box(q-.047,q+.047,1.17,1.51,z+.44,z+.56,RED if s>0 else TEAL)

    def forecourt(self):
        box=self.box
        box(-12,12,0,.055,-11,11,GREY)
        for x in (-12,-6,0,6):
            for j in range(5):
                z=-11+j*4.4
                self.deck(.06,1,x,x+6,z,z+4.4,"concrete")
        for x in (-5.85,-1.34,1.34,5.85):
            for z in (-9.57,1.13):
                self.deck(.076,1,x-.097,x+.097,z-.51,z+.13,WHITE)
                self.face(WHITE,[(x-.47,.076,z+.09),(x+.47,.076,z+.09),(x,.076,z+.81)],(0,1,0))
        for x in (-7.62,0,7.62):
            for z in (-9,-6,-3,0):
                self.deck(.071,1,x-.054,x+.054,z-.82,z+.82,WHITE)
        # A separate, legible roadside price sign.
        x,z=10.56,-9.54
        box(x-.52,x+.52,.06,2.64,z-.25,z+.25,NAVY)
        box(x-.23,x+.23,.17,2.64,z-.275,z+.275,ORANGE)
        box(x-1.38,x+1.38,2.44,6.18,z-.32,z+.32,BLUE)
        box(x-1.4,x+1.4,6.05,6.2,z-.34,z+.34,ORANGE)
        for s in (-1,1):
            self.end(z+s*.33,s,x-1.21,x+1.21,3.67,6.04,"drop")
            self.end(z+s*.33,s,x-1.31,x+1.31,3.23,3.68,"word")
            self.end(z+s*.33,s,x-1.29,x+1.29,2.56,3.17,"price")
            self.side(s,x*s+1.395,z-.16,z+.16,2.6,6.04,ORANGE)

    def shop(self):
        box=self.box
        # The original walk-in service point and clerk stay on their own sides of the counter.
        box(-6,6,.06,.145,5,11,STEEL)
        self.deck(.15,1,-6,0,5,11,"tile")
        self.deck(.15,1,0,6,5,11,"tile")
        box(-6,6,.15,3.44,10.75,11,WHITE)
        box(-6,6,3.44,3.73,5,11,WHITE)
        box(-6.12,6.12,2.74,3.81,4.98,5.24,BLUE)
        box(-6.12,6.12,3.82,3.96,4.96,11,ORANGE)
        box(-6.12,6.12,3.72,3.82,5.24,11,BLUE)
        for s in (-1,1):
            box(s*5.873-.127,s*5.873+.127,.15,3.44,5,10.75,WHITE)
            box(s*3.58-2.42,s*3.58+2.42,.15,.87,5,5.23,BLUE)
            box(s*3.58-2.42,s*3.58+2.42,.87,.97,4.94,5.3,ORANGE)
            for x,w in ((1.27,.115),(5.7,.3),(3.48,.042)):
                box(s*x-w,s*x+w,.87 if x==3.48 else .15,2.75,5,5.23,STEEL)
            self.end(4.971,-1,s*4.88-.46,s*4.88+.46,2.8,3.73,"drop")
            self.side(s,6.01,5,11,.15,.96,"band")
            for x in (1.62,5.34):
                x*=s
                box(x-.075,x+.075,.06,1.01,4.32,4.47,ORANGE)
                box(x-.08,x+.08,.64,.75,4.315,4.475,WHITE)
        for x in (-4,-1.4,1.4,4):
            box(x-.17,x+.17,3.39,3.44,6,9.96,WARM)
        # Two cold cases, with mullions, metal handles and illuminated headers.
        for x in (-4.54,-2.38):
            box(x-1.03,x+1.03,.15,2.65,9.88,10.7,NAVY)
            self.end(9.864,-1,x-.99,x+.99,.34,2.21,"cool")
            self.end(9.86,-1,x-1,x+1,2.23,2.62,"TRINKAĴOJ" if x<-3 else "water")
            for t in (-1,0,1):
                box(x+.963*t-.034,x+.963*t+.034,.32,2.23,9.82,9.88,STEEL)
            for t in (-1,1):
                box(x+.095*t-.024,x+.095*t+.024,.97,1.55,9.76,9.835,PALE)
        # A double-sided snack gondola, with an aisle all around it.
        box(-3.58,-2.66,.15,.31,6.52,8.48,NAVY)
        box(-3.51,-2.73,.31,1.64,6.54,8.46,WOOD)
        for s in (-1,1):
            self.side(s,-3.12*s+.397,6.56,8.44,.32,1.61,"food")
            for y in (.33,.65,.97,1.29,1.61):
                box(-3.12+s*.412-.044,-3.12+s*.412+.044,y,y+.038,6.54,8.46,WARM)
        self.end(6.53,-1,-3.5,-2.74,.38,1.56,"food")
        box(-3.56,-2.68,1.66,1.89,6.5,8.5,ORANGE)
        for s in (-1,1): self.side(s,-3.12*s+.45,6.52,8.48,1.66,1.89,"MANĜAĴOJ")
        self.side(1,-5.728,6.24,9.44,.37,2.23,"food")
        # Coffee service beside the front display window.
        box(4.69,5.71,.15,1.06,5.65,7.56,WOOD)
        box(4.59,5.74,1.06,1.15,5.61,7.63,STEEL)
        box(5.02,5.59,1.15,1.93,6.73,7.41,INK)
        self.side(-1,-5.01,6.77,7.37,1.58,1.88,"cafe")
        self.side(-1,-5.73,5.82,7.51,2.12,2.57,"KAFO")
        for z in (5.93,6.19,6.45):
            box(4.97,5.14,1.15,1.49, z-.082,z+.082,WHITE)
            box(4.96,5.15,1.35,1.41,z-.09,z+.09,ORANGE)
        box(2,5.42,.15,1,8.6,9.4,WOOD)
        box(1.93,5.48,1,1.095,8.55,9.47,NAVY)
        self.end(8.59,-1,2.11,5.31,.28,.85,"slogan")
        box(3.96,4.63,1.095,1.25,8.77,9.21,INK)
        box(4.19,4.36,1.25,1.49,8.96,9.06,GREY)
        box(3.94,4.64,1.39,1.87,8.92,9.1,INK)
        self.end(8.907,-1,3.97,4.61,1.41,1.85,"register")
        box(2.09,2.84,1.095,1.5,8.67,9.25,STEEL)
        self.end(8.655,-1,2.12,2.81,1.115,1.47,"food")
        self.end(10.72,-1,1.98,5.42,1.02,2.24,"food")
        self.end(10.71,-1,2.48,4.86,2.39,2.94,"KASO")
        self.end(10.718,-1,-1.12,1.45,.52,3.09,"drop")


if __name__=="__main__":
    station=Station()
    station.forecourt()
    station.canopy()
    station.shop()
    data=station.glb("Marnafto")
    if "--check" in sys.argv:
        if OUT.read_bytes()!=data: sys.exit("Regenerate "+str(OUT))
    else:
        OUT.parent.mkdir(parents=True,exist_ok=True)
        OUT.write_bytes(data)
    print(OUT.name,len(station.idx)//3,"triangles",len(data),"bytes")
