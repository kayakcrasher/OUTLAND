"""Verda Transporto. Original depot in metres, Y up. Front -Z, parked rigs face +Z."""
import math
from pathlib import Path
from random import Random
import sys
from PIL import Image, ImageDraw, ImageFont
from generate_city_kit import Builder, Canvas, verda_flag, wall_with_openings

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT/'assets/transporto'
C = dict(ink='#14252b', coal='#292e32', silver='#8ca2a1', blue='#375561',
         jade='#12564c', green='#19705b', shade='#0c3c39', mint='#539680',
         sun='#ffca68', brass='#b47a3f', bronze='#79502d', white='#f5e9ca',
         stone='#ccbb99', ivory='#ebdab5', floor='#a59e90', red='#a44332',
         amber='#f2a033', wood='#6c4234', light='#fff7d9', tar='#414746')


class Atlas:
    def __init__(self,yard):
        self.n = 256 if yard else 512
        self.uv = {}
        self.im = Image.new('RGB',(self.n,self.n),C['shade'])
        self.d = ImageDraw.Draw(self.im)
        for i,(key,c) in enumerate(C.items()):
            x = i*12+3
            self.d.rectangle((x,2,x+10,13),c)
            self.tile(key,x+2,4,7,7)
        if yard:
            self.asphalt()
        else:
            self.office()
        self.canvas = Canvas(self.n,self.n)
        self.canvas.px = list(self.im.get_flattened_data() if hasattr(self.im,'get_flattened_data') else self.im.getdata())

    def tile(self,key,x,y,w,h):
        self.uv[key] = tuple(t/self.n for t in (x+.5,y+.5,x+w-.5,y+h-.5))

    def label(self,key,text,x,y,w,h,bg='jade',fg='sun',border=2):
        self.tile(key,x,y,w,h)
        d = self.d
        d.rectangle((x,y,x+w-1,y+h-1),C[bg],C[fg],border)
        size = int(h*.77)
        while True:
            font = ImageFont.truetype(str(ROOT/'assets/fonts/DejaVuSans-Bold.ttf'),size)
            if font.getlength(text)<w-8: break
            size -= 1
        d.text((x+w/2,y+h*.47),text,font=font,fill=C[fg],anchor='mm')

    def asphalt(self):
        rng = Random(812)
        self.tile('road',4,18,248,108)
        self.d.rectangle((4,18,251,125),C['tar'])
        for _ in range(3400):
            x,y,c = rng.randrange(4,252),rng.randrange(18,126),rng.randrange(55,78)
            self.d.point((x,y),(c,c+5,c+5))
        for i in range(7):
            self.label(str(i+1),'0'+str(i+1),4+i%4*62,129+i//4*40,58,36,
                       'jade' if i<3 else 'red' if i==3 else 'blue','white')
        self.label('hire','DUNGADO',4,211,119,37,'jade','white')
        self.label('fleet','FLOTO',127,211,121,37,'blue','white')

    def office(self):
        d = self.d
        self.label('vt','VERDA TRANSPORTO',4,17,504,52,'shade','white')
        self.tile('wheel',4,73,200,200)
        d.rectangle((4,73,203,272),C['shade'])
        for i in range(36):
            a = math.pi*i/18
            d.line((104,173,104+99*math.sin(a),173-99*math.cos(a)),C['brass'],3)
        for r,k in ((86,'sun'),(81,'ink'),(74,'brass'),(68,'shade'),(51,'sun'),(46,'green')):
            d.ellipse((104-r,173-r,104+r,173+r),C[k])
        for i in range(12):
            a = math.pi*i/6
            d.line((104+52*math.sin(a),173+52*math.cos(a),104+68*math.sin(a),173+68*math.cos(a)),C['sun'],5)
        d.polygon([(104+math.sin(i*math.pi/5)*(19 if i%2 else 43),
                    173-math.cos(i*math.pi/5)*(19 if i%2 else 43)) for i in range(10)],C['white'])
        for i in (1,2):
            self.label('bay'+str(i),'0'+str(i),210+(i-1)*89,74,84,61)
        self.label('service','SERVO',389,74,119,61,'shade','white')
        self.label('dispatch','DISPEĈEJO',210,140,188,40)
        self.label('exit','ELIRO',401,140,107,40)
        self.label('drivers','ŜOFOROJ',210,185,158,38)
        self.label('loads','ŜARĜOJ',372,185,136,38)
        self.label('drop','LASU LA REMORKON',210,228,298,42,'ink','sun')
        # Painted vertical flutes and a two-tone speed stripe on the masonry.
        self.tile('flute',4,278,60,115)
        for x in range(4,64,12):
            d.rectangle((x,278,x+11,392),C['ivory'])
            d.line((x,278,x,392),C['white'],3)
            d.line((x+10,278,x+10,392),C['stone'],4)
        self.tile('dado',69,278,62,115)
        d.rectangle((69,278,130,392),C['jade'])
        for y,t,k in ((278,9,'shade'),(292,5,'sun'),(302,2,'brass'),(375,17,'ink')):
            d.rectangle((69,y,130,y+t),C[k])
        self.tile('tools',136,278,182,115)
        d.rectangle((136,278,317,392),C['blue'],C['silver'],3)
        for i in range(10):
            x = 145+i*18
            d.ellipse((x,292,x+11,303),C['silver'])
            d.ellipse((x+3,294,x+8,299),C['blue'])
            d.line((x+6,303,x+6,319+i*3),C['white'],4)
            d.line((x+6,320+i*3,x+6,330+i*3),C['amber'],6)
            d.rectangle((x,372,x+10,380),C['ink'])
        self.tile('board',323,278,184,114)
        d.rectangle((323,278,506,391),C['ink'],C['brass'],4)
        for i in range(4):
            y = 291+i*24
            d.rectangle((335,y,344,y+12),C['sun' if i%2 else 'mint'])
            for j in range(3):
                x = 354+j*47
                d.line((x,y+3,x+28+i*2,y+3),C['white'],3)
                d.line((x,y+10,x+17+j*4,y+10),C['silver'],2)
        self.tile('hazard',4,398,164,30)
        d.rectangle((4,398,167,427),C['ink'])
        for x in range(4,166,20):
            d.polygon([(x,427),(x+9,427),(x+19,398),(x+10,398)],C['sun'])
        self.tile('grid',4,432,164,73)
        d.rectangle((4,432,167,504),C['coal'])
        for x in range(5,166,7):
            d.line((x,432,x,504),C['blue'],3)
        self.tile('tile',174,398,192,108)
        for x in range(174,366,16):
            for y in range(398,506,12):
                d.rectangle((x,y,x+15,y+11),C['ivory' if ((x-174)//16+(y-398)//12)%2 else 'stone'],'#aa967e')
        flag = Image.new('RGB',(136,68))
        flag.putdata(verda_flag(136,68).px)
        self.im.paste(flag,(371,398))
        self.tile('flag',371,398,136,68)
        self.tile('shutter',371,470,136,36)
        for y in range(470,506,6):
            d.rectangle((371,y,506,y+5),C['silver'])
            d.line((371,y,506,y),C['blue'],2)


class Mesh(Builder):
    def __init__(self,atlas):
        super().__init__()
        self.uv = atlas.uv
        self.material('Transporto',atlas.canvas)

    def quad(self,key,points,n,axes):
        l,t,r,b = self.uv[key]
        self.raw('Transporto',points,n,[(l,b),(r,b),(r,t),(l,t)])

    def block(self,k,x,X,y,Y,z,Z,**faces):
        assert x<X and y<Y and z<Z
        self.box((x,y,z),(X,Y,Z),{**dict.fromkeys(('+x','-x','+y','-y','+z','-z'),k),**faces})

    def front(self,k,x,X,y,Y,z):
        self.box((x,y,z),(X,Y,z),{'-z':k})

    def paint(self,k,x,X,z,Z,y):
        self.box((x,y,z),(X,y,Z),{'+y':k})

    def stencil(self,k,x,X,z,Z,y):
        # Lettering readable from the +Z edge of the truck park.
        self.quad(k,[(x,y,Z),(X,y,Z),(X,y,z),(x,y,z)],(0,1,0),None)

    def write(self,name):
        data = self.glb(name)
        tris = len(self.prims['Transporto'][3])//3
        print(name,tris,len(data))
        path = DEST/(name+'.glb')
        if '--check' in sys.argv:
            if path.read_bytes()!=data:
                raise SystemExit('Model differs: '+name)
        else:
            path.write_bytes(data)


def hall(b):
    # Bounds fix the origin used by MotorTrade and Tomaso's position on the map.
    B = b.block
    B('floor',-19,19,0,.10,-20,-11)
    B('floor',-18,18,0,.10,-11,11)
    # The two lanes are open at both ends. The lowest cross member is 6.4 m.
    for x,X in ((-18,-6),(6,18)):
        c = (x+X)/2
        for side in (-1,1):
            wall_with_openings(b,'x',side*11,(x,X),8,.30,[(c-4.2,c+4.2,.1,6.4)],
                               'ivory','white',side,.1)
            z = -11.38 if side<0 else 11
            if side<0:
                B('shutter',c-4.2,c+4.2,6.4,6.85,z,-11)
                B('jade',x,X,6.85,7.99,z-.03,-11)
                b.front('bay1' if c>0 else 'bay2',c-1.03,c+1.03,6.89,7.96,z-.05)
                for u in (-1,1):
                    for y in (7.22,7.48):
                        B('sun',c+u*2.95-1.58,c+u*2.95+1.58,y,y+.10,z-.05,z-.03)
            else:
                b.box((c-1.45,6.66,11),(c+1.45,7.64,11),{'+z':'exit'})
            for u in (-1,1):
                a = c+u*4.55
                if side<0:
                    B('flute',a-.33,a+.33,.1,6.85,-11.51,-11)
                    B('shade',a-.38,a+.38,.1,1.38,-11.56,-11)
                    B('sun',a-.38,a+.38,1.38,1.5,-11.56,-11)
                    B('jade',a-.38,a+.38,6.18,6.46,-11.61,-11)
                    B('amber',a-.17,a+.17,.1,1.18,-12.37,-12.02)
                    B('ink',a-.18,a+.18,.72,.9,-12.38,-12.01)
                else:
                    B('green',a-.32,a+.32,.1,6.4,10.54,10.70)
        B('silver',x,X,8,8.31,-11,11)
        B('shade',x,X,8,8.34,-11.56,-11)
        B('brass',x,X,8.34,8.45,-11.58,-10.25)
        B('stone',x+.5,X-.5,8.31,8.66,-10.25,-7)
        for z in (-8,-2,4,9):
            B('blue',x+.28,X-.28,7.33,7.98,z-.13,z+.13)
            B('light',c-2.4,c+2.4,7.18,7.33,z-.18,z+.18)
        # Painted grates, no invisible pits. Keep the full service trigger clear.
        b.paint('grid',c-.95,c+.95,-7.7,7.7,.111)
        for u in (-1,1):
            a = c+u*1.04
            b.paint('sun',a-.09,a+.09,-7.7,7.7,.115)
            a = c+u*3.57
            b.paint('white',a-.09,a+.09,-19.88,10.9,.115)
            for z in (-7,0,7):
                b.paint('sun',a-.54,a+.54,z-.10,z+.1,.119)
        for z in (-18.8,-15.8):
            for u in (-1,1):
                b.quad('white',[(c,.12,z+.73),(c-u*1.55,.12,z),(c-u*1.55,.12,z+.35),
                                (c,.12,z+1.08)][::u],(0,1,0),None)
    for side in (-1,1):
        x = 18*side
        windows = [(z-1.96,z+1.96,3.3,6.66) for z in (-7.5,-2.5,2.5,7.5)]
        wall_with_openings(b,'z',x,(-10.7,10.7),8,.3,windows,'stone','white',side,.1)
        for z in (-10,-5,0,5,10):
            B('ivory',x-.23,x+.23,.1,8.31,z-.35,z+.35)
        for z in (-7.5,-2.5,2.5,7.5):
            B('jade',x-.13,x+.13,3.28,6.68,z-.07,z+.07)
            B('jade',x-.12,x+.12,5.76,5.92,z-1.96,z+1.96)
            B('dado',x-.2,x+.2,0,2.4,z-2.14,z+2.14)
        B('jade',x-.28,x+.28,7.44,7.94,-10.99,10.99)
    # Office spine, with side doors to both workshops and access to the rear.
    for s in (-1,1):
        wall_with_openings(b,'z',6*s,(-16.2,4),8,.26,
                           [(-9,-5.9,.1,3.22),(-4.5,.6,1.2,3.25)],
                           'ivory','white',s,.10)
        B('jade',6*s-.19,6*s+.19,1.11,1.21,-4.63,.76)
    wall_with_openings(b,'x',4,(-6,6),8,.24,[(-1.55,1.55,.1,3.2)],'stone','white',1,.10)
    wall_with_openings(b,'x',11,(-6,6),8,.3,[(-1.55,1.55,.1,3.2)],'ivory','white',1,.10)
    B('silver',-6,6,8,8.31,4,11)
    B('white',-6,6,4,4.24,-16.2,4)
    B('jade',-6,6,8,8.42,-16.5,4)
    B('tile',-5.72,5.72,.1,.116,-16.2,3.75)
    for x in (-1.73,1.55):
        b.paint('jade',x,x+.18,-19.9,3.6,.125)
    b.front('exit',-1.05,1.05,3.3,3.92,3.74)


def frontage(b):
    B = b.block
    # Open office entry and recessed ticket windows. A canopy covers the boss.
    openings = [(-1.72,1.72,.1,3.23),(-5.35,-2.29,1.11,3.15),(2.29,5.35,1.11,3.15)]
    wall_with_openings(b,'x',-16.5,(-6,6),8,.3,openings,'ivory','white',-1,.1)
    B('jade',-5.98,5.98,3.24,3.64,-19.95,-16.49)
    B('sun',-5.99,5.99,3.64,3.75,-19.99,-16.46)
    B('ink',-5.75,5.75,3.75,3.93,-19.76,-16.46)
    for s in (-1,1):
        x = s*3.82
        B('dado',x-1.6,x+1.6,.1,1.11,-16.6,-16.49)
        B('brass',x-1.69,x+1.69,1.11,1.18,-16.76,-16.15)
        B('jade',x-.06,x+.06,1.18,3.16,-16.47,-16.29)
        B('jade',x-1.53,x+1.53,2.65,2.75,-16.48,-16.29)
        for u in (1.99,5.67):
            X = u*s
            B('flute',X-.24,X+.24,.1,3.24,-16.78,-16.49)
        B('light',x-.76,x+.76,3.15,3.24,-18.15,-17.85)
        # Pilasters and inset vertical glazing between the podium and cornice.
        X = 5.56*s
        B('flute',X-.48,X+.48,3.92,9.4,-16.97,-16.48)
        B('jade',X-.59,X+.59,9.38,9.64,-17,-13)
        B('brass',X-.54,X+.54,9.64,9.78,-16.98,-13)
        for u in (2.52,3.55,4.58):
            X = u*s
            B('blue',X-.45,X+.45,5.6,8.51,-16.62,-16.5)
            B('silver',X-.45,X+.45,8.08,8.51,-16.65,-16.62)
            B('brass',X-.47,X+.47,7.93,8.03,-16.68,-16.62)
    # Stepped silhouette with a winged Verdan star and wheel in gold.
    for w,y,Y,z,k in ((5.15,8.38,9.1,-16.7,'ivory'),(4.36,9.1,9.89,-16.63,'stone'),
                      (3.58,9.89,10.63,-16.59,'ivory'),(2.9,10.63,11.16,-16.55,'brass'),
                      (2.66,11.16,11.64,-16.45,'jade'),(2.12,11.64,11.98,-16.37,'sun')):
        B(k,-w,w,y,Y,z,-11.4)
    B('shade',-2.12,2.12,5.62,10.97,-17.16,-16.48)
    b.front('wheel',-1.95,1.95,6.54,10.44,-17.18)
    for s in (-1,1):
        for i in range(3):
            w = 4.98-i*.72
            x = s*(1.67+w)/2
            y = 9.10-i*.48
            B('sun',x-(w-1.67)/2,x+(w-1.67)/2,y,y+.25,-17.22,-16.56)
        for i in range(3):
            x = s*(2.41+i*.68)
            B('ivory',x-.12,x+.12,8.53,10.85-i*.56,-16.97,-16.44)
    B('brass',-6.38,6.38,4.02,5.88,-17.44,-16.45)
    B('shade',-6.26,6.26,4.14,5.76,-17.48,-17.44)
    b.front('vt',-6.04,6.04,4.28,5.62,-17.50)
    for s in (-1,1):
        x = s*17.33
        B('flute',x-.69,x+.69,.10,8.67,-11.72,-10.88)
        B('shade',x-.75,x+.75,.10,1.36,-11.79,-10.8)
        B('jade',x-.79,x+.79,8.46,8.86,-11.84,-10.42)
        B('brass',x-.67,x+.67,8.86,9.05,-11.75,-10.5)
        B('light',x-.16,x+.16,2.12,5.62,-11.96,-11.7)
        for y in (2,5.58):
            B('brass',x-.22,x+.22,y,y+.15,-12.02,-11.7)
        x = s*6.71
        B('jade',x-.68,x+.68,.1,8.91,-12.29,-10.82)
        b.front('flute',x-.5,x+.5,.57,8.44,-12.31)
        B('sun',x-.71,x+.71,8.91,9.09,-12.33,-10.77)
    B('brass',-.065,.065,11.98,14.17,-14.1,-13.97)
    B('sun',-.11,.11,14.17,14.36,-14.14,-13.93)
    b.box((-2.67,12.58,-14.05),(-.06,13.89,-14.05),{'-z':'flag','+z':'flag'})


def fixtures(b):
    B = b.block
    # A clear central path from the yard to both service bays.
    B('dado',-5.54,-1.98,.116,1.14,-11.33,-10.4)
    B('wood',-5.65,-1.88,1.14,1.24,-11.45,-10.28)
    b.front('dispatch',-5.22,-2.25,.36,.99,-11.35)
    B('ink',-4.77,-3.96,1.24,1.81,-10.84,-10.69)
    B('white',-3.42,-2.87,1.24,1.28,-11.26,-10.89)
    B('jade',-5.22,-4.36,.116,.64,-10.03,-9.41)
    B('jade',-5.22,-4.36,.64,1.21,-9.61,-9.41)
    for z in (-13,-6,1):
        B('brass',-2.61,2.61,3.84,4,z-.28,z+.28)
        B('light',-2.42,2.42,3.78,3.84,z-.19,z+.19)
    for z in (-12.1,-3.4,.42):
        B('jade',3.97,5.41,.116,.61,z-.65,z+.65)
        B('jade',5.22,5.41,.61,1.34,z-.65,z+.65)
        B('wood',2.49,3.5,.116,.82,z-.55,z+.55)
    B('jade',-5.69,-1.85,.116,3.22,3.55,3.74)
    b.front('loads',-4.98,-2.58,2.51,3.07,3.53)
    b.front('board',-5.49,-2.05,.37,2.36,3.53)
    b.front('drivers',2.22,5.41,2.66,3.39,3.73)
    B('wood',2.09,5.55,.116,1.13,2.67,3.7)
    B('silver',2.38,3.1,1.13,1.93,2.81,3.53)
    b.front('wheel',-4.94,-2.54,1.16,3.56,7.68)
    B('shade',-5.5,-2,.1,3.95,7.7,8)
    for s in (-1,1):
        x = s*4
        B('dado',x-1.54,x+1.54,.1,1.12,9.5,10.68)
        B('wood',x-1.58,x+1.58,1.12,1.19,9.4,10.68)
        b.front('tools',x-1.5,x+1.5,1.46,3.43,10.67)
        # Tool benches line the side walls, beyond the bay sensor bounds.
        for z in (-6.72,0,6.72):
            x = 17.06*s
            B('red',x-.51,x+.51,.1,1.16,z-1.61,z+1.61)
            B('silver',x-.57,x+.57,1.16,1.26,z-1.67,z+1.67)
            x = 17.68*s
            b.box((x,1.34,z-1.62),(x,3.18,z+1.62),{'-x' if s>0 else '+x':'tools'})
        x = 6.01*s
        b.box((x,3.37,-8.88),(x,4.17,-5.98),{'+x' if s>0 else '-x':'service'})
        b.box((x,1.73,-14.74),(x,2.42,-10.84),{'+x' if s>0 else '-x':'drop'})
        x = 12*s
        for z in (-10.34,10.34):
            B('blue',x-4.64,x+4.64,6.53,6.92,z-.14,z+.14,**{'-z':'hazard','+z':'hazard'})


def lot(atlas,hire):
    # Same 68 m footprint and .15 m deck as the existing apron. Each tractor
    # faces +Z, with 17.5 m of trailer behind the centre of the cab.
    b = Mesh(atlas)
    b.block('silver',-34,34,0,.15,-34,34,**{'+y':'road'})
    spots = (12,-2,-16,-30) if hire else (12,-2,-16)
    for i,x in enumerate(spots):
        number = i+1 if hire else i+5
        colour = 'sun' if number==4 else 'white'
        for s in (-1,1):
            u = x+3.22*s
            b.paint(colour,u-.11,u+.11,6,30,.165)
        b.paint(colour,x-3.33,x+3.33,5.78,6,.165)
        b.stencil(str(number),x-1.68,x+1.68,30.08,33.32,.169)
        for v in (8,12,16,20,24,28):
            b.paint(colour,x-.09,x+.09,v,v+1,.165)
    # Short-stay trailer stands across a fourteen-metre manoeuvring aisle.
    for x in range(-28,33,10):
        b.paint('sun',x-.09,x+.09,-31,-9,.165)
        b.paint('sun',x+.09,x+1.6,-9.22,-9,.165)
    b.stencil('hire' if hire else 'fleet',-13,13,-5,2,.171)
    for x in (-26,23):
        b.paint('white',x-3,x+3,-1.85,-1.3,.165)
        for i in range(5):
            u = x+3+i*.5
            v = 1.48-i*.26
            b.paint('white',u,u+.5,-1.575-v,-1.575+v,.165)
    b.write('dungado' if hire else 'floto')


if __name__=='__main__':
    DEST.mkdir(exist_ok=True)
    b = Mesh(Atlas(False))
    hall(b)
    frontage(b)
    fixtures(b)
    b.write('depoto')
    yard = Atlas(True)
    for hire in (True,False):
        lot(yard,hire)
