"""Build the Verda police headquarters in metres, front -Z, Y up."""
from math import sin, cos, pi
from pathlib import Path
from random import Random
import sys
from PIL import Image, ImageDraw, ImageFont
from generate_city_kit import Builder, Canvas, wall_with_openings, slab_with_holes, verda_flag

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT/'assets/police-hq'
C = dict(navy='#142f50', green='#237763', coal='#19272e', basalt='#36444b',
         bronze='#b6773b', gold='#edb968', ivory='#f3deb4', stone='#c0ad8e',
         red='#8a3832', blue='#2a536c', steel='#829aa0', white='#f0eadd',
         wood='#553628', lamp='#5cc8ff', ink='#101b23', sea='#467d81', tile='#c1bfb0')


class Atlas:
    def __init__(self):
        self.uv = {}
        self.img = Image.new('RGB',(512,512),C['coal'])
        self.d = ImageDraw.Draw(self.img)
        self.rng = Random(1530)
        for i,(key,c) in enumerate(C.items()):
            x = i*25+4
            self.d.rectangle((x,492,x+20,510),c)
            self.tile(key,x+5,496,10,9)

    def tile(self,key,x,y,w,h):
        self.uv[key] = tuple(i/512 for i in (x+.5,y+.5,x+w-.5,y+h-.5))

    def letters(self,key,text,x,y,w,h):
        self.tile(key,x,y,w,h)
        self.d.rectangle((x,y,x+w-1,y+h-1),C['navy'],C['gold'],2)
        size = min(int(h*.68),int(1.27*(w-6)/len(text)))
        font = ImageFont.truetype(str(ROOT/'assets/fonts/DejaVuSans-Bold.ttf'),size)
        self.d.text((x+w/2,y+h*.47),text,font=font,fill='#ffdf96',anchor='mm')

    def finish(self):
        self.canvas = Canvas(512,512)
        self.canvas.px = list(self.img.get_flattened_data() if hasattr(self.img,'get_flattened_data') else self.img.getdata())
        return self


class Mesh(Builder):
    def __init__(self,atlas):
        super().__init__()
        self.material('Verda',atlas.canvas)
        self.uv = atlas.uv

    def quad(self,key,points,n,axes):
        l,t,r,b = self.uv[key]
        uv = [(l,b),(r,b),(r,t),(l,t)]
        if key=='reverse':
            uv = [(r,b),(l,b),(l,t),(r,t)]
        self.raw('Verda',points,n,uv)

    def block(self,key,x,X,y,Y,z,Z):
        assert x<X and y<Y and z<Z
        self.solid((x,y,z),(X,Y,Z),key)

    def panel(self,key,x,X,y,Y,z,side='-z'):
        self.box((x,y,z),(X,Y,z),{side:key})

    def write(self,name,limit):
        data = self.glb(name)
        tris = len(self.prims['Verda'][3])//3
        print(name,tris,len(data))
        assert tris<=limit
        path = DEST/(name+'.glb')
        if '--check' in sys.argv:
            if path.read_bytes()!=data:
                raise SystemExit('Model differs: '+name)
        else:
            path.write_bytes(data)


def atlas():
    a = Atlas()
    d = a.d
    a.letters('name','POLICIO DE VERDA',4,4,504,54)
    labels = [('up','↑  1   OFICEJOJ'),('down','↓  −1   PAFEJO'),('chief','↑  2   ĈEFO'),
              ('exit','↓  0   ELIREJO'),('desk','RECEPĈIO'),('chiefdoor','ĈEFO'),
              ('range','PAFEJO  →'),('ground','↑  0   ELIREJO'),('store','ARMILEJO'),
              ('cells','ĈELOJ'),('records','ARKIVO'),('return','↓  1   OFICEJOJ'),
              ('turn','←  2   ĈEFO'),('street','0   ELIREJO  →'),('out','ELIREJO')]
    for i,(key,text) in enumerate(labels):
        a.letters(key,text,4+i%3*169,62+i//3*29,165,26)

    def radial(x,y,r,i,n):
        return x+r*sin(2*pi*i/n),y-r*cos(2*pi*i/n)

    # Enamel shield and the clock are flat prints. No mesh for numerals or rays.
    a.tile('seal',4,208,134,134)
    d.rectangle((4,208,137,341),C['navy'])
    for i in range(36):
        d.line((71,275,*radial(71,275,65,i,36)),C['bronze'],2)
    for r,k in ((56,'gold'),(53,'ink'),(50,'navy')):
        d.ellipse((71-r,275-r,71+r,275+r),C[k])
    d.polygon([(33,247),(71,230),(109,247),(102,291),(71,318),(40,291)],C['green'],C['ivory'],4)
    d.polygon([radial(71,270,31 if i%2==0 else 13,i,10) for i in range(10)],C['gold'])
    a.tile('clock',142,208,134,134)
    d.rectangle((142,208,275,341),C['navy'])
    for r,k in ((65,'gold'),(61,'ink'),(57,'ivory')):
        d.ellipse((209-r,275-r,209+r,275+r),C[k])
    for i in range(12):
        d.line((*radial(209,275,42,i,12),*radial(209,275,53,i,12)),C['navy'],5)
    d.line((183,260,209,275,246,254),C['ink'],6)
    d.ellipse((204,270,214,280),C['bronze'])
    a.tile('flag',280,208,128,64)
    cloth = Image.new('RGB',(128,64))
    cloth.putdata(verda_flag().px)
    a.img.paste(cloth,(280,208))
    a.tile('chevron',280,276,128,65)
    d.rectangle((280,276,407,340),C['navy'])
    for y in (279,290,301):
        d.line((280,y,344,y+32,407,y),C['bronze'] if y==290 else C['gold'],4)
    a.tile('flute',412,208,96,133)
    for i in range(6):
        x = 412+16*i
        d.rectangle((x,208,x+15,340),'#ddceae')
        d.line((x,208,x,340),'#fff2d3',4)
        d.line((x+14,208,x+14,340),'#a99780',4)
    # Tread texture runs along +Z. Reverse the UVs on the returning flights.
    for key in ('step','reverse'):
        a.tile(key,4,347,64,128)
    d.rectangle((4,347,67,474),C['steel'])
    d.rectangle((4,347,12,474),C['gold'])
    d.rectangle((13,347,16,474),C['coal'])
    for i,k in enumerate(('files','lockers','books')):
        x = 72+i*109
        a.tile(k,x,347,105,128)
        d.rectangle((x,347,x+104,474),C['wood'])
        if k=='books':
            for y in range(349,473,25):
                for u in range(x+2,x+101,5):
                    d.rectangle((u,y+a.rng.randrange(5),u+3,y+21),C[a.rng.choice(('red','ivory','sea','gold','navy'))])
        else:
            h = 25 if k=='files' else 126
            for y in range(347,472,h):
                for u in range(x,x+104,35):
                    d.rectangle((u,y,u+34,y+h-1),C['sea' if k=='files' else 'steel'],C['coal'],2)
                    d.rectangle((u+8,y+5,u+27,y+10),C['white'])
                    for v in range(3):
                        d.line((u+9,y+14+v*3,u+26,y+14+v*3),C['coal'])
    a.tile('paving',399,347,108,128)
    for x in range(399,507,12):
        for y in range(347,475,16):
            d.rectangle((x,y,x+11,y+15),a.rng.choice(('#d3cdbe','#cec9bd','#ddd6c9')),'#bbb5ac')
    return a.finish()


def stairs(b):
    # Upper slab cut only above the moving player. The far end opens onto
    # 2.9 m of level floor. The entire staircase is solid at the sides.
    block = b.block
    for n in (-1,0,1,2):
        left,right = (-3.6,-.12) if n==1 else (.12,3.6)
        holes = [(left-.04,right+.04,-.4,6.8)] if n!=-1 else []
        slab_with_holes(b,-12.7,12.7,-9.7,9.7,n*4,.25,holes,'tile','white')
    for x,X in ((-3.8,-3.6),(-.12,.12),(3.6,3.8)):
        block('ivory',x,X,-3.75,12,-.4,6.8)
        for z in (-.46,6.8):
            block('bronze',x,X,-3.75,12,z,z+.06)
    for n in (-1,0,1):
        forward = n==0
        x,X = (-3.6,-.12) if forward else (.12,3.6)
        for i in range(20):
            y = .25+4*n+.2*i
            z = -.4+.36*(i if forward else 19-i)
            b.box((x,y,z),(X,y+.2,z+.36),{'+y':'step' if forward else 'reverse',
                                           '-z' if forward else '+z':'blue'})
    # Close the unused ends, including the void below each flight.
    for x,X,y,Y,z in ((-3.6,3.6,.25,4,6.68),(-3.6,3.6,4.25,8,-.4),
                      (-3.6,-.12,-3.75,0,6.68),(-3.6,-.12,8.25,12,-.4),
                      (-3.6,3.6,8.25,12,6.68)):
        block('sea',x,X,y,Y,z,z+.12)
    # All headers face the arriving player. Keep the route clear below 2.88 m.
    for n,front,k1,k2 in ((0,True,'up','down'),(1,False,'exit','chief'),
                           (2,True,'seal','return'),(-1,False,'range','ground')):
        for x,k in ((-1.86,k1),(1.86,k2)):
            z = -.52 if front else 6.81
            y = n*4+3.13
            block('navy',x-1.74,x+1.74,y,y+.85,z,z+.11)
            Y = n*4+1.45 if k in ('range','seal') else y+.08
            w = .69 if k=='seal' else 1.62
            b.panel(k,x-w,x+w,Y,Y+(.69 if k!='seal' else 1.38),
                    z-.012 if front else z+.122,'-z' if front else '+z')
def shell(b):
    block = b.block
    for sign in (-1,1):
        # A window per bay. Keep the central window behind the chief.
        holes = [(x-1.38,x+1.38,y+1.25,y+3.65)
                 for x in (-10.35,-6.15,6.15,10.35) for y in (0,4,8)]
        holes += [(-2.25,2.25,.0,3.45),(-2.25,2.25,5.25,7.65),(-2.25,2.25,9.25,11.65)]
        if sign==1:
            holes.remove((-2.25,2.25,5.25,7.65))
        wall_with_openings(b,'x',sign*10,(-13,13),12,.3,holes,'ivory','white',sign,-4)
        windows = [(z-1.5,z+1.5,y+1.25,y+3.65)
                   for z in (-7,-2.35,2.35,7) for y in (0,4,8)]
        wall_with_openings(b,'z',sign*13,(-9.7,9.7),12,.3,windows,'stone','white',sign,-4)
    block('basalt',-13.28,13.28,12,12.42,-10.32,10.32)
    block('paving',-14,14,-.12,.05,-22,-10)
    block('stone',-5,5,.05,.15,-13.4,-10)
    block('tile',-4.8,4.8,.15,.25,-12.9,-10)
    block('stone',-2.25,2.25,0,.25,-10,-9.7)
    block('stone',-2.25,2.25,0,.25,9.7,10)


def facade(b):
    B = b.block
    # Strong, paired piers and deep reveals cast a shadow without glass or alpha.
    for side in (-1,1):
        for u in (4.05,8.25,12.6):
            x = side*u
            B('stone',x-.39,x+.39,.05,12.85,-10.4,-10)
            b.panel('flute',x-.38,x+.38,1,12.4,-10.41)
            B('basalt',x-.45,x+.45,.05,1,-10.49,-9.99)
            B('gold',x-.44,x+.44,12.36,12.48,-10.48,-10.02)
        for u in (6.15,10.35):
            x = side*u
            for y in (0,4,8):
                B('navy',x-1.7,x+1.7,y+.07,y+1.18,-10.08,-10)
                b.panel('chevron',x-1.35,x+1.35,y+.11,y+1.15,-10.096)
                B('bronze',x-1.54,x+1.54,y+1.15,y+1.27,-10.24,-9.94)
                B('navy',x-1.38,x+1.38,y+3.09,y+3.19,-10.04,-9.91)
                B('bronze',x-.06,x+.06,y+1.26,y+3.65,-10.04,-9.87)
        x = side*3
        B('ivory',x-.62,x+.62,.05,14.14,-10.75,-10)
        b.panel('flute',x-.56,x+.56,.72,13.8,-10.765)
        B('navy',x-.55,x+.55,.25,3.5,-11,-10.75)
        B('lamp',x-.19,x+.19,1.4,3.18,-11.24,-11)
        for y in (1.32,3.17):
            B('gold',x-.23,x+.23,y,y+.1,-11.27,-11)
        for z in (-9.45,-4.65,0,4.65,9.45):
            X = side*13.12
            B('ivory',X-.12,X+.12,0,12.1,z-.4,z+.4)
        for y in (.15,4,8):
            X = side*13.04
            B('blue',X-.04,X+.04,y,y+.91,-9.6,9.6)
            B('bronze',X-.09,X+.09,y+.91,y+1.01,-9.6,9.6)
    for y in (4.27,8.27):
        B('navy',-2.4,2.4,y-.5,y+.94,-10.25,-10)
        for u in (-1.55,0,1.55):
            b.panel('chevron',u-.75,u+.75,y-.43,y+.88,-10.27)
        for x in (-1.6,-.8,.8,1.6):
            B('bronze',x-.07,x+.07,y+.94,y+3.44,-10.18,-9.92)
    B('gold',-13.33,13.33,12.42,12.54,-10.37,10.29)
    B('ivory',-13.26,13.26,12.54,12.96,-10.29,10.26)
    B('navy',-12.97,12.97,12.96,13.21,-10.04,10)
    B('bronze',-4.37,4.37,3.38,3.58,-12.92,-10)
    B('navy',-4.46,4.46,3.58,4.52,-12.96,-10)
    B('gold',-4.5,4.5,4.52,4.61,-13,-10)
    b.panel('name',-4.2,4.2,3.61,4.49,-12.98)
    # A civic clock, stepped cap and glazed lantern.
    for w,y,Y,z,k in ((4.55,13.21,14,-10.5,'ivory'),(4.12,14,14.18,-10.51,'gold'),
                      (3.62,14.18,15.28,-10.26,'stone'),(2.8,15.28,16.94,-10.12,'ivory'),
                      (2.53,16.94,17.17,-10.14,'gold'),(2.21,17.17,17.7,-9.71,'navy'),
                      (1.74,17.7,18.14,-9.26,'bronze')):
        B(k,-w,w,y,Y,z,-5.6)
    B('navy',-2.05,2.05,11.85,16.94,-10.89,-9.94)
    b.panel('clock',-1.94,1.94,12.83,16.71,-10.91)
    for side in (-1,1):
        for i in range(3):
            x = side*(2.21+i*.39)
            B('bronze',x-.11,x+.11,11.94,16.65-i*.83,-10.8,-10.04)
        for x in (side*5.75,side*9.8):
            B('ivory',x-1.63,x+1.63,13.21,13.68,-9.98,-8.87)
    B('lamp',-1.02,1.02,18.14,19.9,-8.75,-6.71)
    for x in (-1,1):
        for z in (-8.73,-6.73):
            B('bronze',x-.1,x+.1,18.14,19.9,z-.1,z+.1)
    B('gold',-1.28,1.28,19.9,20.18,-9,-6.46)
    B('navy',-.86,.86,20.18,20.58,-8.58,-6.88)
    B('gold',-.08,.08,20.58,22.5,-7.82,-7.66)


def bench(b,x,z,y):
    for u in (x-1,x+1):
        b.block('coal',u-.1,u+.1,y,y+.46,z-.26,z+.26)
    b.block('wood',x-1.32,x+1.32,y+.42,y+.52,z-.33,z+.33)
    b.block('wood',x-1.32,x+1.32,y+.52,y+1,z+.24,z+.33)


def plaza(b):
    B = b.block
    for side in (-1,1):
        x = side*8.8
        B('basalt',x-3.6,x+3.6,.05,.54,-14.06,-11.7)
        B('stone',x-3.66,x+3.66,.54,.64,-14.1,-11.66)
        B('green',x-3.42,x+3.42,.64,1.11,-13.88,-11.87)
        bench(b,x,-14.64,.05)
        x = side*4.32
        for r,y,Y,k in ((.37,.05,.68,'basalt'),(.15,.68,3.3,'navy'),(.3,3.3,3.47,'bronze'),
                        (.24,3.47,4.2,'ivory'),(.33,4.2,4.34,'bronze')):
            B(k,x-r,x+r,y,Y,-16-r,-16+r)
        for u in (3,6.25,9.5,12.75):
            x = side*u
            B('navy',x-.14,x+.14,.05,.87,-21.42,-21.14)
            B('gold',x-.15,x+.15,.79,.84,-21.43,-21.13)
    B('bronze',11.94,12.06,.05,8.7,-18.06,-17.94)
    B('gold',11.89,12.11,8.7,8.92,-18.11,-17.89)
    b.panel('flag',8.8,12,6.87,8.47,-18)
    b.panel('flag',8.8,12,6.87,8.47,-18,'+z')


def trim(b):
    # Painted stringers parallel the true climb. A raised rail would catch the
    # player capsule at the first riser. Keep bands flush to within 12 mm.
    for n,x,X in ((-1,.12,3.6),(0,-3.6,-.12),(1,.12,3.6)):
        y = 4*n+.25
        lo,hi = (y,y+4) if n==0 else (y+4,y)
        for u,sign in ((x+.012,1),(X-.012,-1)):
            for h,t,key in ((.24,.69,'blue'),(.93,.09,'gold')):
                pts = [(u,lo+h,-.4),(u,hi+h,6.8),(u,hi+h+t,6.8),(u,lo+h+t,-.4)]
                b.quad(key,pts[::-1] if sign==1 else pts,(sign,0,0),None)

    def mat(x,X,z,Z,y,key):
        b.box((x,y,z),(X,y,z+Z),{'+y':key})

    for n in (-1,0,1,2):
        y = 4*n
        for x,z in ((-7.8,-5.5),(7.8,-5.5),(-6,3),(6,3),(0,8.3)):
            b.box((x-1.15,y+3.9,z-.27),(x+1.15,y+4,z+.27),{'-y':'ivory','-z':'bronze','+z':'bronze'})
        for sign in (-1,1):
            x = sign*3.8
            b.box((x-.018,y+.25,-.4),(x+.018,y+1.48,6.8),{'+x' if sign==1 else '-x':'sea'})
        if n in (0,2):
            mat(-4.15,4.15,-9.69,9.12,y+.257,'paving')
            for x in (-3.69,-.12,3.45):
                mat(x,x+.24,-9.69,9.12,y+.264,'navy')
            for x in (-3.45,.12):
                mat(x,x+3.33,-1.02,.45,y+.264,'gold')
        else:
            mat(-3.8,3.8,6.99,2.35,y+.257,'blue')
            for z in (7.05,9.18):
                mat(-3.75,3.75,z,.075,y+.264,'gold')


def desk(b,x,z,y,w=1.1,computer=True):
    B = b.block
    B('wood',x-w+.13,x+w-.13,y,y+.79,z-.33,z+.33)
    B('bronze',x-w,x+w,y+.79,y+.89,z-.47,z+.47)
    B('white',x-.71,x-.32,y+.89,y+.91,z+.03,z+.34)
    if computer:
        B('ink',x+.03,x+.7,y+.89,y+1.42,z-.16,z-.06)
        b.panel('sea',x+.07,x+.66,y+1,y+1.39,z-.048,'+z')
        B('coal',x,x+.64,y+.89,y+.94,z+.1,z+.3)


def cabinets(b,x,z,y,key='files',face='-z'):
    b.box((x-1.06,y,z-.31),(x+1.06,y+2.4,z+.31),
          {face:key,('+z' if face=='-z' else '-z'):'wood','-x':'wood','+x':'wood','+y':'coal'})


def partition(b,x,X,y,z,doors=()):
    wall_with_openings(b,'x',z,(x,X),y+3.75,.18,
                       [(u-.99,u+.99,y,y+2.83) for u in doors],'sea','stone',-1,y)


def basement(b):
    B = b.block
    y = -3.75
    partition(b,-12.7,12.7,y,-.4,(-10.2,))
    b.panel('range',-11.87,-8.53,-.87,-.29,-.20,'+z')
    # Sight lines and booth centres are specified by world/Policio.hpp.
    B('coal',11.1,12.7,y,0,-9.7,-.4)
    for i in range(5):
        z = -9.7+(i+.5)*1.86
        B('basalt',-7.12,-6.91,y,y+.92,z-.89,z+.89)
        B('bronze',-7.23,-6.84,y+.92,y+.99,z-.89,z+.89)
        b.box((11.08,y+.3,z-.85),(11.08,y+2.8,z+.85),{'-x':'basalt'})
        if i:
            B('blue',-8.35,-6.88,y,y+2.11,z-.98,z-.88)
            B('gold',-8.35,-6.88,y+2.11,y+2.17,z-.98,z-.88)
            b.box((-6.88,y+.009,z-.96),(11.1,y+.009,z-.90),{'+y':'steel'})
    for x in (-2,3,8):
        B('basalt',x-.17,x+.17,-.53,0,-9.7,-.4)
        b.box((x-.05,y+.015,-9.7),(x+.05,y+.015,-.4),{'+y':'gold'})
    for x in (-7.4,-5.2):
        cabinets(b,x,.16,y,'lockers','+z')
    desk(b,-6.4,3.8,y,1.63,False)
    b.panel('store',-7.7,-5,-.92,-.36,-.2,'+z')
    for z in (1.8,3.85,5.9):
        B('blue',5.4,8.7,y,y+.065,z-.75,z+.75)
    B('coal',10.54,10.6,-.83,0,3.22,3.28)
    B('red',10.26,10.88,-3.23,-.83,2.94,3.56)
    bench(b,8,9.1,y)


def lobby(b):
    B = b.block
    # Keep the lobby marker and both diagonals from the front door empty.
    partition(b,-12.7,-3.8,.25,-.4,(-9.2,))
    partition(b,3.8,12.7,.25,-.4,(9.2,))
    for side in (-1,1):
        x = side*5.64
        b.panel('seal',x-.89,x+.89,1.75,3.53,-.42)
        bench(b,side*10.62,-1.22,.25)
    B('wood',4.16,7.85,.25,1.27,-3.85,-2.97)
    B('bronze',4,8,1.27,1.39,-3.93,-2.92)
    b.panel('desk',4.37,7.64,.44,1.13,-3.865)
    B('ink',4.6,5.26,1.39,1.84,-3.3,-3.18)
    bench(b,-6,-2.25,.25)
    for x in (-10.85,-7.3):
        desk(b,x,-6,.25)
        desk(b,x,3,.25)
        cabinets(b,x,8.88,.25)
    # Booking counter and barred holding cells accessed from the rear hall.
    desk(b,6.2,2,.25)
    b.panel('cells',7.24,9.83,3.27,3.86,6.74,'+z')
    for i in range(4):
        x = 8.3
        z = .22+i*2.1
        B('stone',x,12.7,.25,4,z-.08,z+.08)
        if i<3:
            B('navy',x,x+.1,.25,.43,z+.08,z+2.02)
            B('navy',x,x+.1,2.85,4,z+.08,z+2.02)
            for j in range(6):
                u = z+.23+j*.32
                B('basalt',x,x+.09,.43,2.85,u,u+.066)
            B('blue',10.35,12.43,.25,.78,z+.26,z+1.12)
    B('sea',7.13,12.7,3.2,4,6.6,6.72)


def offices(b):
    B = b.block
    y = 4.25
    partition(b,-12.7,12.7,y,-.59,(-5.5,5.5))
    for x in (-10.8,-7.5,-2,2,7.5,10.8):
        desk(b,x,-5.14,y)
    for x in (-10,-7.7,-5.4):
        cabinets(b,x,6.28,y,'lockers')
    b.panel('seal',-1.1,1.1,5.19,7.39,-.61)
    for z in (2.21,6.67):
        partition(b,6.56,12.7,y,z)
        desk(b,9.29,z-1.94,y,1.38,False)
        B('blue',12.48,12.63,5.17,6.99,z-3.12,z-.95)
    # The top stair opens directly into the chief's office.
    y = 8.25
    for side in (-1,1):
        x = side*5.4
        wall_with_openings(b,'z',x,(-9.7,-.4),12,.16,
                           [(-4,-1.64,y,11.12)],'sea','ivory',side,y)
        cabinets(b,side*4.04,-9.31,y,'books','+z')
        cabinets(b,side*8.15,6.46,y)
        desk(b,side*8.62,2.04,y)
        desk(b,side*8.62,-5.22,y)
        u = side*2.61
        B('bronze',u-.04,u+.04,y,11.67,-8.57,-8.49)
        b.panel('flag' if side<0 else 'seal',u if side<0 else u-1.63,
                u+1.63 if side<0 else u,9.95,11.51,-8.53,'+z')
    desk(b,.34,-5.51,y,1.86,False)
    b.panel('chiefdoor',-.76,1.44,y+.21,y+.65,-5.163,'+z')
    B('navy',-.77,-.1,y,y+.56,-7.16,-6.42)
    B('navy',-.77,-.1,y+.56,y+1.39,-7.16,-7.02)
    for x in (-3.05,-.75,1.55):
        cabinets(b,x,7.21,y,'files','+z')
    b.panel('records',-1.8,1.8,11.05,11.78,6.82,'+z')


def wayfinding(b):
    # On the far walls, visible before turning round at a landing. The camera
    # looks along +Z so negative local X is screen right.
    for x,y,key in ((-1.86,5.32,'turn'),(1.86,5.32,'street'),(1.86,-2.55,'range')):
        b.block('navy',x-1.76,x+1.76,y-.13,y+.8,9.62,9.7)
        b.panel(key,x-1.65,x+1.65,y,y+.67,9.6)
    b.panel('range',-7.34,-4.06,-2.57,-1.89,9.67)
    # Clearly mark the live training booth and the back of the front door.
    b.panel('out',-1.58,1.58,3.46,3.99,-9.67,'+z')
    b.box((-8.32,-3.737,-5.83),(-7.27,-3.737,-4.27),{'+y':'gold'})
    b.panel('seal',1.2,2.52,.76,2.08,6.655)
    # The second flight returns towards the chief. Above it, a pale soffit
    # keeps the office and the stair head distinct from the roof cap.
    b.box((-12.7,11.98,-9.7),(12.7,11.98,9.7),{'-y':'white'})


def furniture(b):
    def seat(x,z,y):
        b.block('navy',x-.33,x+.33,y,y+.47,z-.3,z+.3)
        b.block('blue',x-.33,x+.33,y+.47,y+.95,z+.21,z+.3)

    for x in (-10.85,-7.3):
        for z in (-5,4):
            seat(x,z,.25)
    for x in (-10.8,-7.5,-2,2,7.5,10.8):
        seat(x,-4.13,4.25)
    for side in (-1,1):
        seat(side*8.62,3.1,8.25)
        seat(side*8.62,-4.2,8.25)
    for z in (1.31,5.77):
        seat(9.29,z,4.25)
    # Briefing table, east wing. Leave the passage to records open.
    b.block('wood',-10.54,-7.2,8.25,9.05,-8.45,-7.32)
    for x in (-9.9,-8):
        seat(x,-6.84,8.25)
    for x in (-9.58,-7.93):
        b.block('ivory',x-.2,x+.2,9.05,9.08,-8.1,-7.79)


def build():
    DEST.mkdir(exist_ok=True)
    b = Mesh(atlas())
    stairs(b)
    shell(b)
    facade(b)
    plaza(b)
    trim(b)
    basement(b)
    lobby(b)
    offices(b)
    wayfinding(b)
    furniture(b)
    b.write('cefejo',9000)


if __name__=='__main__':
    build()
