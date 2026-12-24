"""Rebuild Porto Luma's modular gantries and quay. Metres, +Y up, sea to +X."""
import math
from pathlib import Path
from random import Random
import sys
from PIL import Image, ImageDraw, ImageFont
from generate_city_kit import Builder, Canvas, verda_flag

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT/'assets/luma-port'
P = dict(ink='#12202e', navy='#18394e', steel='#435464', silver='#8fa5ae',
         salt='#f5f0da', mint='#48b6a6', green='#0e817d', deep='#0c5b63',
         amber='#ffa427', gold='#ffd14c', red='#ee5033', glass='#4d879a',
         white='#fffdf3', black='#181c21', brick='#a33521', sea='#165d84')


class Mesh(Builder):
    def __init__(self, name):
        super().__init__()
        self.name = name
        self.n = 512 if name in ('gantry','quay') else 256
        im = Image.new('RGB',(self.n,self.n),P['ink'])
        self.d = d = ImageDraw.Draw(im)
        self.uv = {}
        for i,(k,c) in enumerate(P.items()):
            x = i*15+3
            d.rectangle((x,2,x+12,14),c)
            self.tile(k,x+3,5,6,6)
        if name in ('gantry','trolley','spreader'):
            self.tile('hazard',4,20,240,32)
            for x in range(4,242,30):
                d.polygon([(x,51),(x+13,51),(x+29,20),(x+16,20)],P['gold'])
        if name=='gantry':
            self.label('port','HAVENO DE PORTO LUMA',4,58,502,52,'navy')
            self.label('name','LUMA',4,116,190,66,'deep')
            self.label('limit','40 t',202,116,134,66,'ink')
            self.label('stop','KARGO',4,188,194,60,'navy')
            self.label('warn','ATENTU',204,188,132,60,'brick')
            flag = Image.new('RGB',(144,72))
            flag.putdata(verda_flag(144,72).px)
            im.paste(flag,(351,116))
            self.tile('flag',351,116,144,72)
            self.emblem()
            self.tile('louvre',4,261,236,126)
            for y in range(261,388,9):
                d.rectangle((4,y,239,y+7),P['deep'])
                d.line((4,y,239,y),P['mint'],2)
            self.tile('ladder',4,396,74,106)
            d.rectangle((4,396,77,501),P['navy'])
            for y in range(400,501,13):
                d.line((16,y,65,y),P['silver'],3)
            for x in (14,66):
                d.line((x,396,x,501),P['gold'],4)
        if name=='quay':
            self.paving()
        if name=='box':
            self.label('line','LUMA',4,20,174,52,'navy')
            self.tile('rib',4,78,240,88)
            d.rectangle((4,78,243,165),P['red'])
            for x in range(4,240,12):
                d.rectangle((x,78,x+3,165),P['brick'])
                d.line((x+5,78,x+5,165),'#ff9866',2)
            self.tile('doors',4,171,110,80)
            d.rectangle((4,171,113,250),P['brick'],P['ink'],3)
            for x in (9,61):
                d.rectangle((x,176,x+47,245),P['red'])
                for i in (8,39):
                    d.line((x+i,174,x+i,247),P['silver'],4)
                    d.line((x+i,219,x+i+6,219),P['ink'],3)
            d.rectangle((77,186,92,197),P['salt'])
        canvas = Canvas(self.n,self.n)
        canvas.px = list(im.get_flattened_data() if hasattr(im,'get_flattened_data') else im.getdata())
        self.material('Luma',canvas)

    def tile(self,key,x,y,w,h):
        self.uv[key] = tuple(t/self.n for t in (x+.5,y+.5,x+w-.5,y+h-.5))

    def label(self,key,txt,x,y,w,h,bg):
        self.tile(key,x,y,w,h)
        self.d.rectangle((x,y,x+w-1,y+h-1),P[bg],P['salt'],2)
        size = min(int(h*.77),int(1.29*(w-6)/len(txt)))
        font = ImageFont.truetype(str(ROOT/'assets/fonts/DejaVuSans-Bold.ttf'),size)
        self.d.text((x+w/2,y+h*.475),txt,font=font,fill=P['white'],anchor='mm')

    def emblem(self):
        self.tile('anchor',255,256,248,248)
        d = self.d
        d.rectangle((255,256,502,503),P['navy'])
        for r,k in ((120,'gold'),(112,'deep'),(102,'salt'),(97,'navy')):
            d.ellipse((379-r,380-r,379+r,380+r),P[k])
        d.ellipse((359,309,399,349),outline=P['salt'],width=10)
        d.line((379,344,379,441),P['salt'],14)
        d.line((333,364,425,364),P['gold'],12)
        d.arc((312,324,446,446),20,160,P['salt'],14)
        for s in (-1,1):
            d.polygon([(379+s*x,y) for x,y in ((71,388),(36,410),(69,426))],P['gold'])
        d.polygon([(379+math.sin(i*math.pi/5)*(13 if i%2 else 31),
                    393-math.cos(i*math.pi/5)*(13 if i%2 else 31)) for i in range(10)],P['gold'])

    def paving(self):
        rng = Random(470)
        d = self.d
        self.tile('pave',4,19,500,479)
        for x in range(4,504,50):
            for y in range(19,498,48):
                c = rng.randrange(139,156)
                d.rectangle((x,y,x+49,y+47),(c,c+1,c-4),'#767a78')
                d.line((x+1,y+1,x+48,y+1),'#a8aaa1')
                for _ in range(120):
                    v = c+rng.randrange(-18,17)
                    d.point((x+rng.randint(2,48),y+rng.randint(2,46)),(v,v+1,v-4))

    def quad(self,key,points,n,axes):
        l,t,r,b = self.uv[key]
        self.raw('Luma',points,n,[(l,b),(r,b),(r,t),(l,t)])

    def block(self,k,x,X,y,Y,z,Z,**overrides):
        assert x<X and y<Y and z<Z
        faces = {s:k for s in ('+x','-x','+y','-y','+z','-z')}
        self.box((x,y,z),(X,Y,Z),{**faces,**overrides})

    def beam(self,k,x,y,X,Y,z,r):
        length = math.hypot(X-x,Y-y)
        u,v = (X-x)/length,(Y-y)/length
        for a,b in ((1,0),(0,1),(-1,0),(0,-1)):
            def corner(q,t):
                p = a-b*q
                return (x+t*(X-x)-r*v*p,y+t*(Y-y)+r*u*p,z+r*(b+a*q))
            self.quad(k,[corner(-1,0),corner(1,0),corner(1,1),corner(-1,1)],(-v*a,u*a,b),None)

    def write(self):
        data = self.glb(self.name)
        tris = len(self.prims['Luma'][3])//3
        print(self.name,tris,len(data))
        path = DEST/(self.name+'.glb')
        if '--check' in sys.argv:
            if path.read_bytes()!=data:
                raise SystemExit('Model differs: '+self.name)
        else:
            path.write_bytes(data)


def gantry():
    b = Mesh('gantry')
    B = b.block
    for x in (-18,-4):
        for z in (-6,6):
            for s in (-.9,0,.9):
                B('black',x-.44,x+.44,0,.6,z+s-.32,z+s+.32)
            B('navy',x-.86,x+.86,.34,1.16,z-1.5,z+1.5,**{'+x':'hazard','-x':'hazard'})
            B('amber',x-.76,x+.76,1.16,2.36,z-.79,z+.79)
            B('green',x-.64,x+.64,2.36,30.3,z-.65,z+.65)
            for y in (3.4,5.5,21,27):
                B('salt',x-.7,x+.7,y,y+.42,z-.71,z+.71)
            if x==-18:
                for y in (7,11,15,19,23):
                    b.box((x-.66,y,z-.48),(x-.66,y+4,z+.48),{'-x':'ladder'})
        B('navy',x-.76,x+.76,30.25,31.6,-6.8,6.8)
    for z in (-6,6):
        B('green',-18.6,-3.4,26.6,28.6,z-.62,z+.62)
        B('navy',-19,-3,28.6,30.2,z-.66,z+.66)
        b.beam('green',-18,16,-11,27,z,.46)
        b.beam('green',-4,16,-11,27,z,.46)
        B('salt',-13.1,-8.9,24.1,28.3,z-.68,z+.68,**{'+z':'anchor','-z':'anchor'})
        for a,X in ((-18,-23.6),(-18,-12.7),(-4,-9.3)):
            b.beam('deep',a,3.37,X,5.6,z,.21)
        B('deep',-23.85,-3.6,5.14,5.64,z-.32,z+.32)
    for x in (-22,-11):
        for u in (-1.55,1.55):
            B('navy',x+u-.15,x+u+.15,5.46,5.85,-6,6)
        B('steel',x-1.9,x+1.9,5.85,6,-2.1,5.31,**{'+x':'hazard','-x':'hazard'})
    B('navy',-23.82,-3.93,5.1,5.82,6.33,6.74,**{'+z':'hazard'})
    B('deep',-18.2,-3.8,6.02,7.48,5.91,6.5,**{'+z':'port'})
    for z in (-.72,3.92):
        B('navy',-29,29,30,30.34,z-.53,z+.53)
        B('amber',-29,29,30.34,31.91,z-.42,z+.42)
        B('salt',-29,29,31.91,32.14,z-.49,z+.49)
        for x in range(-28,28,4):
            b.beam('gold',x,32.1,x+2,33.22,z,.12)
            b.beam('gold',x+2,33.22,x+4,32.1,z,.12)
        B('amber',-28.5,28.5,33.14,33.4,z-.18,z+.18)
        for end in (-17,1):
            b.beam('green',end,32.1,-6,41.4,z,.48)
        for end in (-28,11,26):
            b.beam('steel',-6,41.37,end,32.2,z,.125)
    for x in (-27,-20,0,10,19,27):
        B('steel',x-.26,x+.26,30.35,31.4,-.72,3.92)
    B('green',-7.12,-4.88,41.15,41.74,-1.48,4.68)
    for z in (-.72,3.92):
        B('red',-6.34,-5.66,41.74,42,z-.33,z+.33)
    B('navy',-28.96,-20.6,32.15,32.82,-2.3,5.5)
    B('salt',-28.5,-21,32.82,36.15,-2,5.2,**{'+z':'name','-z':'name','-x':'louvre'})
    B('navy',-28.66,-20.84,36.15,36.47,-2.16,5.36)
    B('green',-18,-5,30.18,31.95,-1.28,4.48,**{'+z':'port','-z':'port'})
    B('navy',24.83,28.92,30.13,32.02,-1.29,4.49,**{'+z':'limit','-z':'flag'})
    B('navy',-22.35,-17.5,19.5,19.94,-7.2,-3)
    B('salt',-22.1,-18.4,19.94,22.94,-6.98,-3.2,**{'-z':'flag'})
    B('glass',-22.18,-18.47,20.69,22.43,-6.87,-3.12)
    B('navy',-22.34,-18.22,22.94,23.24,-7.12,-3.05)
    for z in (-6.84,-5.05,-3.23):
        B('salt',-22.22,-22.05,20.64,22.48,z-.06,z+.06)
    b.write()


def apparatus():
    b = Mesh('trolley')
    b.block('navy',-1.95,1.95,0,1.32,-3.04,3.04,**{'+z':'hazard','-z':'hazard'})
    for x in (-1.25,1.25):
        for z in (-2.32,2.32):
            b.block('black',x-.4,x+.4,1.32,2,z-.4,z+.4)
    b.block('amber',-2,2,.54,.94,-3.07,3.07)
    b.write()
    b = Mesh('cables')
    for x in (-.88,.88):
        for z in (-2.38,2.38):
            b.block('black',x-.05,x+.05,0,1,z-.05,z+.05)
    b.write()
    b = Mesh('spreader')
    for x in (-.9,.9):
        b.block('gold',x-.19,x+.19,.13,.65,-3.08,3.08,**{'+x':'hazard','-x':'hazard'})
    for z in (-2.76,0,2.76):
        b.block('amber',-1.29,1.29,0,.36,z-.22,z+.22)
    b.write()
    b = Mesh('box')
    b.block('brick',-1.22,1.22,0,2.59,-3.03,3.03,
            **{'+x':'rib','-x':'rib','+z':'doors','-z':'doors'})
    for x in (-1.241,1.241):
        b.box((x,.88,-1.69),(x,1.88,1.69),{'+x' if x>0 else '-x':'line'})
        for y in (0,2.46):
            b.block('brick',x-.025,x+.025,y,y+.13,-3.03,3.03)
    b.write()


def quay():
    b = Mesh('quay')
    B = b.block

    def paint(k,x,X,z,Z,h=.033):
        b.box((x,h,z),(X,h,Z),{'+y':k})

    # Original apron extents, including the fenders. The lane is at x=2214.
    for z in (-56,0):
        paint('pave',-30,30,z,z+56,0)
    B('steel',28.5,30,-14,-.16,-56,56)
    B('silver',28.46,30,-.16,0,-56,56)
    for z in range(-52,53,8):
        B('black',30,30.5,-6,-.62,z-.65,z+.65)
        B('amber',30.01,30.45,-.62,-.27,z-.65,z+.65)
    for x in (14.5,28.5):
        paint('ink',x-.29,x+.29,-56,56,.019)
        paint('steel',x-.12,x+.12,-56,56,.031)
    paint('gold',29.12,29.54,-56,56)
    for x in (-.1,12):
        for z,Z in ((-56,-6.6),(6.6,56)):
            paint('salt',x,x+.18,z,Z)
    for z in (-6.7,6.5):
        paint('salt',-30,0,z,z+.19)
    for z in range(-54,54,7):
        if not -9<z<7:
            paint('salt',5.91,6.09,z,z+3)
    for x in (-29,-22,-15,-8):
        paint('salt',x,x+3,-.1,.1)
    for z in (-43,-32,16,29,43):
        for x,s in ((3,1),(9,-1)):
            paint('white',x-.18,x+.18,z-1.8,z+1.8)
            for i in range(5):
                u = .95-i*.17
                v = z+(1.8+i*.28)*s
                paint('white',x-u,x+u,v-.14,v+.14)
    for z in (-22,0):
        for x in (14.5,28.5):
            for side in (-6,6):
                u = z+side
                paint('ink',x-1.38,x+1.38,u-2.2,u+2.2,.037)
                for i in range(5):
                    w = u-2.2+i*.88
                    pts = [(x-1.38,.043,w),(x-1.38,.043,w+.4),
                           (x+1.38,.043,w+.88),(x+1.38,.043,w+.48)]
                    b.quad('gold',pts,(0,1,0),None)
        paint('deep',16.2,26.8,z-4.3,z+4.3,.018)
        for x in (16.2,26.6):
            paint('salt',x,x+.2,z-4.3,z+4.3)
        for w in (z-4.3,z+4.12):
            paint('salt',16.4,26.6,w,w+.18)
        for x in (8.2,11.4):
            paint('gold',x,x+.22,z-4,z+6)
    paint('sea',16,18.4,10,56,.024)
    for x in (16,18.28):
        paint('white',x,x+.12,10,56)
    for z in (18,34,49):
        paint('white',17,17.4,z-1,z+1)
        for i in range(4):
            w = .8-i*.17
            paint('white',17.2-w,17.2+w,z+1+i*.25,z+1.25+i*.25)
    for x in (-29.8,-17.4,-5.2):
        paint('gold',x,x+.18,-54,-12)
    for z in (-54,-41,-28,-12):
        paint('gold',-29.8,-5,z,z+.16,.037)
    b.write()


if __name__=='__main__':
    DEST.mkdir(exist_ok=True)
    gantry()
    apparatus()
    quay()
