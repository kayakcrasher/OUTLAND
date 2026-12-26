"""La Levita stations, in metres. +Z follows track 0, +Y up."""
from io import BytesIO
from math import pi, sin, cos
from pathlib import Path
from random import Random
import sys

from PIL import Image, ImageDraw
from generate_city_kit import Builder
from levita_coach import Coach, lettering, TEAL, DARK, IVORY, GOLD, RED, IRON, LIGHT

OUT = Path(__file__).resolve().parents[1] / "assets/levita-stations/stacio.glb"
JADE, STONE = "#16745c", "#89837a"


def seal(d, x, y, r, aspect=1):
    for k, color in [(1,GOLD),(.91,TEAL),(.8,IVORY)]:
        a = r*k
        d.ellipse((x-a,y-a*aspect,x+a,y+a*aspect), color)
    points = []
    for i in range(10):
        a = r*(.77 if i%2 == 0 else .32)
        points.append((x+a*sin(pi*i/5),y-a*aspect*cos(pi*i/5)))
    d.polygon(points, JADE)


class Sheet:
    def __init__(self):
        self.img = Image.new("RGB", (1024,1024), TEAL)
        self.rect = {}
        tiles = []

        def tile(name,x,y,w,h,color):
            im = Image.new("RGB",(w,h),color)
            # Coach.face uses a 512 unit UV grid. Keep a 1.5 pixel gutter.
            self.rect[name] = ((x+1.5)/2,(y+1.5)/2,(w-3)/2,(h-3)/2)
            tiles.append((im,x,y))
            return ImageDraw.Draw(im)

        for i,color in enumerate((TEAL,JADE,DARK,GOLD,IVORY,LIGHT,RED,IRON,STONE)):
            tile(color,i*32,992,32,32,color)
        rng = Random(79)
        for key,x,w in [("platform",0,300),("apron",300,400)]:
            d = tile(key,x,0,w,500,"#787268")
            for i in range(0,w,50):
                for j in range(0,500,50):
                    c = rng.randint(174,193)
                    d.rectangle((i+1,j+1,i+49,j+49),(c+10,c+5,c-6))
                    d.line((i+1,j+1,i+49,j+1),"#ddd4be")
            for _ in range(2700):
                d.point((rng.randrange(w),rng.randrange(500)),rng.choice(("#d2cbb8","#98948b")))
            if key == "platform":
                d.rectangle((0,0,37,499),"#edb131")
                for j in range(4,500,10):
                    for i in range(4,38,10):
                        d.ellipse((i-2,j-2,i+2,j+2),"#ac6821")
                        d.ellipse((i-2,j-2,i+1,j+1),"#ffe780")
                for i,c in [(42,DARK),(49,IVORY),(280,TEAL),(288,TEAL)]:
                    d.line((i,0,i,499),c,4)
            else:
                for j in range(0,500,20):
                    for i in (0,20,360,380):
                        d.rectangle((i,j,i+19,j+19),JADE if (i+j)%40 else IVORY)
                for i in (51,344):
                    d.line((i,0,i,499),TEAL,5)
                # Correct for the 2.76 by 6.5 metre forecourt UV stretch.
                seal(d,200,424,72,2.76*500/(6.5*400))
                for i in range(3):
                    for s in (-1,1):
                        y = 412+i*12
                        d.line((200+s*78,y,200+s*(123-10*i),y),TEAL,6)
        stops = ["Okcidenta Parko","Okcidento","Centro","Oriento","Orienta Verda",
                 "Sudorienta","Suda Oriento","Suda Okcidento","Sudokcidenta"]
        for i in range(2):
            d = tile("map"+str(i),704,480*i,320,480,IVORY)
            d.rectangle((3,3,316,476),outline=TEAL,width=8)
            d.rectangle((7,7,312,89),TEAL)
            lettering(d,(160,34),"LA LEVITA",32,IVORY)
            lettering(d,(160,68),f"PERONO {i+1}    •    3 kr",22,GOLD)
            d.rounded_rectangle((31,105,294,406),16,outline=JADE,width=6)
            names = stops if i == 0 else [stops[0]]+stops[:0:-1]
            for j,name in enumerate(names):
                y = 127+32*j
                d.ellipse((24,y-8,44,y+12),RED,IVORY,3)
                lettering(d,(165,y),name,21,DARK)
            d.polygon([(284,265),(305,265),(294,243)],TEAL)
            lettering(d,(160,441),"LA NACIA TRANSPORTSERVO",17,TEAL)
        d = tile("ramp",290,963,400,60,"#bcb7ac")
        for x in (12,26,374,388):
            d.line((x,0,x,60),TEAL,9)
        for y in (14,24,34,44):
            d.line((50,y,350,y),STONE,3)
        d = tile("portal",0,504,480,110,TEAL)
        d.rounded_rectangle((5,5,474,104),12,outline=GOLD,width=4)
        lettering(d,(240,44),"LA LEVITA",51,LIGHT)
        lettering(d,(240,83),"LA NACIA TRANSPORTSERVO",18,GOLD)
        for x in (52,428):
            seal(d,x,55,34)
        for i in range(2):
            d = tile("number"+str(i),0,616+i*70,304,68,DARK)
            d.rectangle((4,4,299,63),outline=GOLD,width=3)
            lettering(d,(152,33),f"PERONO {i+1}",39,LIGHT)
        d = tile("exit",308,616,220,68,TEAL)
        lettering(d,(110,33),"ELIRO",43,IVORY)
        d = tile("edge",0,760,504,54,TEAL)
        for y,w,c in [(4,6,GOLD),(13,5,IVORY),(20,4,RED),(44,3,GOLD)]:
            d.line((0,y,503,y),c,w)
        for x in range(8,504,24):
            d.ellipse((x,30,x+3,33),GOLD)
        d = tile("fence",0,818,504,88,TEAL)
        for i in range(0,504,84):
            d.rectangle((i+3,6,i+81,84),JADE,DARK,3)
            d.line([(i+5,40),(i+42,13),(i+79,40)],GOLD,4)
            for j in range(-2,3):
                d.line((i+42,82,i+42+j*15,32+abs(j)*10),TEAL,5)
        d.line((0,4,503,4),GOLD,6)
        d = tile("pillar",530,502,80,444,IVORY)
        for x in (11,26,41,56):
            d.rectangle((x,34,x+8,345),"#b7a376")
            d.line((x+8,34,x+8,344),LIGHT,2)
        for y in range(354,444,16):
            for x in range(0,80,16):
                d.rectangle((x,y,x+15,y+15),JADE if (x+y)%32==2 else IVORY)
        for y in (10,21,351,435):
            d.line((0,y,79,y),GOLD if y==21 else TEAL,8)
        d = tile("steel",616,502,80,444,TEAL)
        for x in (9,68):
            d.line((x,0,x,443),JADE,8)
            for y in range(12,444,24):
                d.ellipse((x-2,y-2,x+2,y+2),GOLD)
        for y in (10,25,417,432):
            d.line((0,y,79,y),GOLD,6)
        d = tile("roof",0,910,504,50,"#367466")
        for x in range(4,503,21):
            d.line((x,0,x,49),TEAL,4)
            d.line((x+2,0,x+2,49),"#79a096",2)
        d = tile("tread",310,690,210,60,"#bcb7ac")
        for y,c in [(47,DARK),(53,GOLD)]:
            d.line((0,y,209,y),c,6)
        d = tile("wood",484,504,42,108,"#ab5e37")
        for x in range(2,42,10):
            d.line((x,0,x,108),"#653921",2)
        d = tile("arrow",700,964,110,58,TEAL)
        for x in (19,49,79):
            d.line([(x+15,5),(x-1,29),(x+15,53)],GOLD,8)
        for im,x,y in tiles:
            self.img.paste(im,(x,y))

    def encode(self):
        out = BytesIO()
        self.img.resize((512,512), Image.Resampling.BOX).save(out,format="PNG")
        return out.getvalue()


class Station(Builder):
    def __init__(self):
        super().__init__()
        self.sheet = Sheet()
        self.material("stacio",self.sheet)
        self.pos,self.norm,self.uv,self.idx = self.prims["stacio"] = ([],[],[],[])

    def face(self,points,toward,key):
        # Mirror geometry and winding. Keep lettering readable from either side.
        x,y,z = toward
        Coach.face(self,key,[(self.s*a,b,c) for a,b,c in points],(self.s*x,y,z))

    def top(self,x,X,y,z,Z,key,up=1):
        self.face([(x,y,Z),(X,y,Z),(X,y,z),(x,y,z)],(0,up,0),key)

    def front(self,x,X,y,Y,z,d,key):
        if self.s*d<0:
            x,X = X,x
        self.face([(x,y,z),(X,y,z),(X,Y,z),(x,Y,z)],(0,0,d),key)

    def side(self,x,y,Y,z,Z,d,key):
        if self.s*d>0:
            z,Z = Z,z
        self.face([(x,y,z),(x,y,Z),(x,Y,Z),(x,Y,z)],(d,0,0),key)

    def box(self,x,X,y,Y,z,Z,key,top=None,bottom=None):
        self.front(x,X,y,Y,z,-1,key)
        self.front(x,X,y,Y,Z,1,key)
        self.side(x,y,Y,z,Z,-1,key)
        self.side(X,y,Y,z,Z,1,key)
        if top:
            self.top(x,X,Y,z,Z,top)
        if bottom:
            self.top(x,X,y,z,Z,bottom,-1)

    def beam(self,x,X,y,Y,z,Z,thickness,cap):
        for a,d in ((x,-1),(X,1)):
            self.face([(a,y-thickness,z),(a,Y-thickness,Z),(a,Y,Z),(a,y,z)],(d,0,0),TEAL)
        for k,d,m in ((0,1,cap),(-thickness,-1,TEAL)):
            self.face([(x,y+k,z),(X,y+k,z),(X,Y+k,Z),(x,Y+k,Z)],(0,d,0),m)

    def entrance(self):
        self.top(5.54,8.3,.2,12,18.5,"apron")
        self.front(5.54,8.3,0,.2,12,-1,STONE)
        self.face([(5.54,0,20),(8.3,0,20),(8.3,.2,18.5),(5.54,.2,18.5)],(0,1,0),"ramp")
        for x,d in ((5.54,-1),(8.3,1)):
            self.side(x,0,.2,12,18.5,d,STONE)
            self.face([(x,0,18.5),(x,0,20),(x,.2,18.5)],(d,0,0),STONE)
        # Start outside the sidewalk centreline at X=5.25 on the eastern street.
        # The existing wide bents have footings as far forward as Z=16.5.
        # Put the gateway and floor roundel beyond those, leaving the stair axis open.
        for x in (5.72,8.12):
            self.box(x-.18,x+.18,.2,3.02,16.78,17.26,"pillar")
            self.box(x-.18,x+.18,2.84,3.02,16.6,17.32,TEAL,None,GOLD)
        self.box(5.54,8.3,3.02,3.34,16.6,18.74,"edge","roof",IVORY)
        self.box(5.86,6.28,3.81,7.46,16.97,17.43,"steel")
        self.box(5.69,8.18,3.34,3.59,16.74,18.53,JADE,GOLD)
        self.box(5.82,7.84,3.59,3.81,16.91,18.36,TEAL,GOLD)
        self.box(5.57,8.27,2.56,3.26,18.74,18.84,DARK,GOLD,GOLD)
        self.front(5.57,8.27,2.56,3.26,18.848,1,"portal")
        self.top(5.82,7.94,3.005,17.74,18.11,LIGHT,-1)
        self.front(6.72,8.19,2.49,2.83,17.4,1,self.number)
        self.front(6.72,8.19,2.49,2.83,17.4,-1,"exit")
        for d in (-1,1):
            self.side(8.18,1.04,2.47,17.39,18.39,d,self.diagram)
        for z in (17.35,18.43):
            self.box(8.14,8.22,.2,3.02,z-.04,z+.04,TEAL)
        for x in (6.79,8.12):
            self.front(x-.024,x+.024,2.83,3.02,17.4,1,DARK)
            self.front(x-.024,x+.024,2.83,3.02,17.4,-1,DARK)

    def stairs(self):
        rise = (7.9-.2)/42
        self.top(6.9,8.3,7.9,.32,2.2,"tread")
        self.top(6.9,8.3,7.57,.32,2.2,IRON,-1)
        self.side(8.3,7.57,7.9,.32,2.2,1,TEAL)
        self.front(6.9,8.3,7.57,7.9,.32,-1,TEAL)
        self.box(6.9,8.3,7.9,9,.32,.4,"fence",GOLD)
        self.box(8.23,8.3,7.9,9,.4,2.2,"fence",GOLD)
        self.top(6.9,8.3,4.05,7.6,8.94,"tread")
        self.top(6.9,8.3,3.72,7.6,8.94,IRON,-1)
        self.side(6.9,3.72,4.05,7.6,8.94,-1,TEAL)
        self.side(8.3,3.72,4.05,7.6,8.94,1,TEAL)
        self.front(6.9,8.3,3.72,3.92,7.6,-1,IRON)
        for x in (6.93,8.26):
            self.box(x-.03,x+.03,4.05,5.05,7.6,8.94,"fence",GOLD)
        self.box(7.41,7.79,0,3.72,8.1,8.44,"steel")
        self.box(7.41,7.79,0,7.57,.78,1.1,"steel")
        # Each flight has 21 risers, with the lower landing serving as the final tread.
        run = .27
        for a,start in ((2.2,7.9),(8.94,4.05)):
            end,b = start-21*rise,a+20*run
            for j in range(21):
                z,h = a+j*run,start-j*rise
                self.front(6.97,8.23,h-rise,h,z,1,IRON)
                if j<20:
                    self.top(6.97,8.23,h-rise,z,z+run,"tread")
            self.face([(6.97,start-.31,a),(8.23,start-.31,a),
                       (8.23,end-.13,b),(6.97,end-.13,b)],(0,-1,0),IRON)
            for x in (6.935,8.265):
                self.beam(x-.035,x+.035,start+.04,end+.22,a,b,.35,JADE)
                self.front(x-.035,x+.035,end-.13,end+.22,b,1,TEAL)
                self.beam(x-.035,x+.035,start+1,end+1,a,b,.09,GOLD)
                for j in (0,10,20):
                    z = a+(b-a)*j/20
                    y = start+(end-start)*j/20
                    fin = [(x-.035,y,z-.035),(x+.035,y,z+.035),
                           (x+.035,y+1,z+.035),(x-.035,y+1,z-.035)]
                    for d in (-1,1):
                        self.face(fin,(d,0,0),TEAL)

    def platform(self):
        self.box(3.9,6.9,7.46,7.9,-20,20,"edge",None,IRON)
        for z in range(-20,20,5):
            self.top(3.9,6.9,7.9,z,z+5,"platform")
        for z in (-11.4,-3.9,3.9,11.4):
            self.top(4.53,5.31,7.91,z-.23,z+.23,"arrow")
        for z in (-17.8,-11,-3.9,4.9,12.55):
            self.box(5.04,5.48,0,7.46,z-.21,z+.21,"steel")
            for d in (-1,1):
                self.face([(4.93,7.04,z),(5.59,7.04,z),(6.83,7.46,z),(4.01,7.46,z)],(0,0,d),TEAL)
        for d in (-1,1):
            for z,Z in ((-20,-15),(-15,-10),(-10,-5),(-5,.4),(2.2,8),(8,14),(14,20)):
                self.side(6.87,7.9,9,z,Z,d,"fence")
            for z in (-19.95,19.95):
                self.front(3.9,6.87,7.9,9,z,d,"fence")
        # Match the NPC exclusion zones at +/-10 m, against the outer rail.
        for z in (-10,10):
            self.box(6.01,6.56,8.28,8.4,z-1.09,z+1.09,TEAL,"wood",IRON)
            self.box(6.46,6.56,8.4,8.89,z-1.09,z+1.09,"wood",GOLD)
            for k in (z-.78,z+.78):
                for d in (-1,1):
                    self.front(6.04,6.51,7.9,8.28,k,d,IRON)
        for z in (-17,-7.6,2.95,10.1,17):
            self.box(6.73,6.86,7.9,10.71,z-.11,z+.11,"steel")
            for d in (-1,1):
                self.face([(6.78,10.06,z-.11),(6.78,10.54,z-.86),(6.78,10.54,z-.11)],(d,0,0),JADE)
            self.box(3.91,6.92,10.54,10.71,z-.09,z+.09,TEAL,None,GOLD)
        self.box(3.73,7.08,10.71,11.1,-18,18,"edge",None,IVORY)
        for z in range(-18,18,6):
            self.top(3.73,7.08,11.1,z,z+6,"roof")
            self.top(5.06,5.38,10.7,z+1.34,z+4.66,LIGHT,-1)
        # On the roof's edge, read from the trains and across the tracks. (Hung over the platform they
        # stood right between a waiting rider and the camera behind them.)
        for z in (-12.9,7.8):
            self.side(3.72,10.73,11.08,z-.78,z+.78,-1,self.number)
        for d in (-1,1):
            self.side(6.88,10.02,10.46,.49,2.12,d,"exit" if d<0 else self.number)
            for z in (.54,2.06):
                self.side(6.88,10.46,10.71,z-.03,z+.03,d,DARK)

    def build(self):
        for i,self.s in enumerate((1,-1)):
            self.diagram,self.number = "map"+str(i),"number"+str(i)
            self.entrance()
            self.stairs()
            self.platform()
        return self.glb("La Levita • Stacio")


if __name__ == "__main__":
    station = Station()
    blob = station.build()
    if "--check" in sys.argv:
        if OUT.read_bytes() != blob:
            sys.exit("Station needs regeneration")
    else:
        OUT.parent.mkdir(exist_ok=True)
        OUT.write_bytes(blob)
    print(OUT.name,len(station.idx)//3,"triangles",len(blob),"bytes")
