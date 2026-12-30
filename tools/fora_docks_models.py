#!/usr/bin/env python3
"""Fora Haveno working quay. Metres, Y up. Run with Python and Pillow."""
import argparse
from io import BytesIO
from math import cos, sin, pi, hypot
from random import Random

from PIL import Image, ImageDraw
from generate_city_kit import Builder
from levita_coach import Coach, lettering
from fora_haveno_models import OUT, TOWBOAT_BOW, TOWBOAT_DECK

ink, teal, sea, ivory, gold, orange = '#1b3038', '#145051', '#20796d', '#f7e6ba', '#f4b84e', '#c94329'


class Sheet:
    def __init__(self):
        self.image = Image.new('RGB', (512, 512), ink)
        self.rect = {}
        d = ImageDraw.Draw(self.image)
        rng = Random(501)
        for i, (key, colour) in enumerate(dict(iron=ink, teal=teal, jade=sea, cream=ivory,
                gold=gold, red=orange, black='#182027', silver='#90aaa8', lamp='#fff7ce',
                wood='#78503a', green='#65db92', blue='#39798a', rope='#c49a60', rust='#743a26').items()):
            x = i*32
            d.rectangle((x,480,x+31,511), fill=colour)
            self.rect[key] = x+12,492,8,8

        # Granite setts, coursed seawall, oak, green clapboards, copper and vents.
        def tile(key, x, y, w, h, dx, dy, base, edge, stagger=True):
            patch = Image.new('RGB', (w,h), edge)
            pen = ImageDraw.Draw(patch)
            for j in range(h//dy):
                for i in range(-1, w//dx):
                    a, b = i*dx+(j%2)*dx//2*stagger, j*dy
                    v = rng.randint(-12,12)
                    colour = lambda k: tuple(c+v+k for c in base)
                    pen.rectangle((a,b,a+dx-2,b+dy-2), fill=colour(0))
                    pen.line((a,b,a+dx-2,b), fill=colour(25))
                    for _ in range(dx*dy//18):
                        px, py = rng.randrange(dx-1), rng.randrange(dy-1)
                        pen.line((a+px,b+py,a+min(px+(4 if dy<18 else 1),dx-2),b+py), fill=colour(rng.randint(-20,18)))
                    if key == 'oak':
                        for k in (2,dx-4):
                            pen.point((a+k,b+3), ink)
                            pen.point((a+k,b+dy-4), ink)
            self.image.paste(patch, (x,y))
            self.rect[key] = x+1,y+1,w-2,h-2

        tile('stone',0,0,160,160,32,20,(167,157,138),'#716f66')
        tile('wall',160,0,192,160,48,32,(103,108,104),'#434e51')
        tile('oak',352,0,160,160,80,10,(164,112,71),'#523726')
        tile('boards',0,160,128,96,128,8,(26,104,93),teal)
        tile('roof',128,160,128,96,8,96,(152,57,35),'#592d24')
        tile('crate',256,160,96,96,96,16,(186,130,68),'#593622')
        tile('panes',352,160,160,96,40,48,(46,86,98),ivory)
        for x in range(352,512,40):
            for y in (160,208):
                d.polygon([(x+4,y+5),(x+35,y+5),(x+4,y+29)],fill='#59858c')
                d.rectangle((x,y,x+39,y+47), outline=ink,width=3)
        for i, (key, label) in enumerate([('town','FORA HAVENO'), ('desk','HAVENESTRO'),
                                          ('port','BOATEJO'), ('fish','FIŜKAPTEJO')]):
            x, y = i%2*256, 256+i//2*64
            d.rectangle((x+1,y+1,x+254,y+62),fill=teal,outline=gold,width=4)
            d.line((x+9,y+10,x+246,y+10),sea,2)
            d.line((x+9,y+53,x+246,y+53),sea,2)
            lettering(d,(x+128,y+30),label,27 if i==0 else 30,ivory)
            self.rect[key] = x+2,y+2,252,60
        for i in range(6):
            x = i*56
            d.rectangle((x+1,386,x+54,437),fill=ink,outline=gold,width=3)
            lettering(d,(x+28,411),str(i+1),35,ivory)
            self.rect[str(i+1)] = x+2,387,52,49
        for i in range(24):
            x = i*16
            d.polygon([(x,477),(x+16,440),(x+25,440),(x+9,477)],fill=gold)
        self.rect['warning'] = 22,442,320,33
        # Lighthouse seal with a rising sun and two rows of waves.
        d.rectangle((416,384,511,479),fill=teal)
        for r,c in [(44,gold),(41,ink),(37,teal),(30,gold)]:
            d.ellipse((464-r,432-r,464+r,432+r),fill=c)
        d.polygon([(452,449),(459,413),(469,413),(476,449)],fill=ivory)
        d.rectangle((456,411,472,418),fill=ink)
        d.rectangle((461,412,467,417),fill=ivory)
        d.polygon([(453,410),(464,402),(475,410)],fill=orange)
        d.polygon([(456,428),(470,421),(472,429),(454,438)],fill=orange)
        for y in range(447,460,6):
            d.line([(i,y+round(2*sin(i*.3))) for i in range(439,490)],fill=teal,width=5)
            d.line([(i,y+round(2*sin(i*.3))) for i in range(439,490)],fill=ivory,width=2)
        self.rect['seal'] = 418,386,92,92

    def encode(self):
        buf = BytesIO()
        self.image.save(buf, 'PNG')
        return buf.getvalue()


class Wharf(Coach):
    def __init__(self):
        Builder.__init__(self)
        self.sheet = Sheet()
        self.material('haveno',self.sheet)
        self.pos,self.norm,self.uv,self.idx = self.prims['haveno'] = ([],[],[],[])

    def rail(self, a, b, width, m):
        # Open ends terminate at posts.
        dx,dy,dz = [j-i for i,j in zip(a,b)]
        length = hypot(dx,dz)
        u,v = -dz/length,dx/length
        def corner(p,k,h):
            return (p[0]+k*width*u/2,p[1]+h*width/2,p[2]+k*width*v/2)
        for t in (-1,1):
            self.face(m,[corner(a,t,-1),corner(b,t,-1),corner(b,t,1),corner(a,t,1)],(t*u,0,t*v))
            self.face(m,[corner(a,-1,t),corner(b,-1,t),corner(b,1,t),corner(a,1,t)],(0,t,0))

    def ring(self, x,y,z):
        for i in range(16):
            def point(k,r):
                return (x+r*cos(k*pi/8),y+r*sin(k*pi/8),z)
            self.face('cream' if i%4==0 else 'red',
                      [point(i,.22),point(i,.36),point(i+1,.36),point(i+1,.22)],(0,0,1),'red')

    def piled(self,x,z,y,cap):
        self.box(x-.14,x+.14,-5,y,z-.14,z+.14,'wood')
        self.box(x-.15,x+.15,y-.25,y-.1,z-.15,z+.15,'cream')
        self.box(x-.16,x+.16,y,y+.12,z-.16,z+.16,cap)

    def crate(self,x,y,z):
        self.box(x-.53,x+.53,y,y+.62,z-.4,z+.4,'crate')
        for s in (-1,1):
            t = x+s*.42
            self.box(t-.04,t+.04,y,y+.64,z-.42,z+.42,'iron')
            self.end(z+s*.405,s,x-.19,x+.19,y+.12,y+.50,'seal')


def marina():
    # In the Marina.hpp frame: +Z out to sea, +X toward the fish market.
    b = Wharf()
    box = b.box
    def deck(x,X,z,Z):
        box(x,X,-.60,.38,z,Z,'black')
        box(x,X,.38,.50,z,Z,'wood','oak')

    # One sloping floor, two trussed railings. A clear 3 m between them.
    for j in range(4):
        z,Z = j*3,j*3+3
        y,Y = 3.12-j*.655,3.12-(j+1)*.655
        b.face('oak',[(-1.6,Y,Z),(1.6,Y,Z),(1.6,y,z),(-1.6,y,z)],(0,1,0),'wood')
        for s in (-1,1):
            x = s*1.56
            b.rail((x,y+.93,z),(x,Y+.93,Z),.1,'gold')
            b.rail((x,y-.06,z),(x,Y-.06,Z),.16,'teal')
            for a,c in ((.04,.9),(.9,.04)):
                b.rail((x,y+a,z),(x,Y+c,Z),.054,'cream')
            box(x-.066,x+.066,y-.18,y+.94,z-.06,z+.06,'teal')
    for s in (-1,1):
        x = s*1.8
        box(x-.13,x+.13,3,6.85,-.32,-.06,'teal')
        for h in (3.25,5.94,6.74):
            box(x-.16,x+.16,h,h+.10,-.35,-.03,'gold')
        box(x-.1,x+.1,6.85,7.15,-.29,-.09,'lamp')
        box(x-.16,x+.16,7.15,7.24,-.35,-.03,'teal')
        b.piled(s*1.56,12,1.55,'red' if s==1 else 'jade')
    box(-1.71,1.71,6.03,6.75,-.24,-.14,'teal')
    b.end(-.25,-1,-1.71,1.71,6.03,6.75,'port')
    b.end(-.13,1,-1.71,1.71,6.03,6.75,'town')
    deck(-1.75,1.75,12,18)
    deck(1.75,7.3,12,18)

    # Harbour office, open hatch facing the spine. Folded copper roof,
    # stepped fascia, lantern and a loft with the district lighthouse seal.
    box(6.56,6.7,.50,3.22,12.95,17.05,'boards')
    for z in (12.95,16.90):
        box(3.48,6.57,.50,3.22,z,z+.15,'boards')
        d = -1 if z<15 else 1
        plane = z if d<0 else z+.15
        b.end(plane+d*.01,d,3.96,6.22,1.54,2.64,'panes')
        box(3.9,6.28,1.45,1.54,plane-.09,plane+.09,'cream')
        box(3.9,6.28,2.64,2.72,plane-.09,plane+.09,'gold')
        b.end(plane+d*.02,d,4.43,6.39,.80,1.28,'town')
    for z in (12.94,16.86):
        for x in (3.45,6.54):
            box(x,x+.19,.5,3.30,z,z+.20,'cream')
    box(3.49,3.62,.50,1.39,13.1,16.90,'boards')
    box(3.13,3.88,1.39,1.50,12.91,17.09,'gold')
    box(3.48,3.62,2.72,3.22,13.1,16.9,'teal')
    b.side(-1,-3.465,13.46,16.54,2.65,3.29,'desk')
    b.side(-1,-6.54,13.65,16.35,1.74,2.44,'town')
    box(3,7.1,3.22,3.36,12.56,17.44,'teal')
    box(2.96,7.14,3.36,3.43,12.52,17.48,'gold')
    for s in (-1,1):
        z = 15+s*2.48
        b.face('roof',[(2.96,3.43,z),(7.14,3.43,z),(7.14,4.28,15),(2.96,4.28,15)],(0,1,s))
        x = 5.05+s*2.09
        b.face('boards',[(x,3.43,12.52),(x,3.43,17.48),(x,4.28,15)],(s,0,0))
        for a in (-1,1):
            b.rail((x,3.45,15+a*2.48),(x,4.3,15),.09,'cream')
    box(2.91,7.19,4.24,4.37,14.90,15.1,'rust')
    box(2.86,3.02,3.44,4.44,14.5,15.5,'teal')
    b.side(-1,-2.84,14.5,15.5,3.44,4.44,'seal')
    for w,y,Y,m in ((.66,3.95,4.6,'teal'),(.75,4.6,4.71,'gold'),(.5,4.71,5.4,'lamp'),
                    (.7,5.4,5.52,'teal'),(.52,5.52,5.65,'jade'),(.32,5.65,5.78,'gold')):
        box(5.55-w,5.55+w,y,Y,15-w,15+w,m)
    for x in (5.05,6.05):
        for z in (14.5,15.5):
            box(x-.06,x+.06,4.7,5.4,z-.06,z+.06,'teal')
    box(5.5,5.6,5.78,7.24,14.95,15.05,'iron')
    for y,m in ((6.37,'cream'),(6.74,'jade')):
        b.end(15,1,5.6,6.9,y,y+.37,m,m)
    b.ring(3.97,1.04,17.12)
    b.ring(3.97,1.04,12.90)
    # Painted counter front and corner brackets.
    b.side(-1,-3.47,14.63,15.37,.57,1.31,'seal')
    for z,Z in ((13.26,14.50),(15.50,16.74)):
        for j in range(3):
            h = .81 + j*.1
            b.side(-1,-3.47,z+.1*j,Z-.1*j,h,h+.045,'gold')
    for z,s in ((13.04,1),(16.96,-1)):
        b.rail((3.46,2.19,z),(3.46,2.78,z+s*.60),.09,'cream')
    # Rubber hose loop and nozzle on the pump's seaward face.
    # Fuel dispenser, clear of the desk.
    box(-1.63,-.92,.50,1.97,15,15.66,'red')
    box(-1.70,-.85,1.97,2.1,14.93,15.73,'cream')
    b.side(1,-.91,15.06,15.60,1.46,1.86,'panes')
    b.end(15.675,1,-1.57,-.98,1.2,1.79,'seal')
    for x in (-1.56,-.99):
        box(x-.03,x+.03,.82,1.57,15.71,15.77,'black')
    for a,c in (((-1.56,.82),(-1.39,.65)),((-1.39,.65),(-1.16,.65)),((-1.16,.65),(-.99,.82))):
        b.rail((*a,15.74),(*c,15.74),.06,'black')
    box(-1.06,-.93,1.51,1.77,15.67,15.83,'iron')
    b.rail((-.98,1.77,15.72),(-1.10,1.88,15.72),.06,'silver')
    for k in range(4):
        z = 18+7.2*k
        if k<3:
            deck(-1.25,1.25,z,z+3.6)
            deck(-1.25,1.25,z+3.6,z+7.2)
        else:
            deck(-1.25,1.25,z,z+1)
        for s in (1,-1):
            for j in range(3):
                a,c = sorted([s*(1.25+4*j),s*(5.25+4*j)])
                deck(a,c,z,z+1)
            x = s*13.36
            b.piled(x,z+.5,1.21,'gold')
            # Low steel horns for the stern lines outside the walking path.
            a,c = sorted((s*11.1,s*11.24))
            box(a,c,.50,.66,z+.11,z+.23,'iron')
            box(a-.16,c+.16,.66,.72,z+.10,z+.24,'gold')
            if k<3:
                num = str(1+k*2+(s<0))
                a,c = sorted([s*1.46,s*2.2])
                b.deck(.513,1,c,a,z+.87,z+.13,num)
                a,c = sorted((s*13.49,s*13.56))
                box(a,c,.65,1.15,z+.25,z+.75,'teal')
                b.side(s,13.57,z+.25,z+.75,.65,1.15,num)
                # Boarding from the spine stays unobstructed.
                b.side(s,1.264,z+3.4,z+4.8,.06,.37,'warning')
    deck(-3,3,40.6,43.5)
    for s in (-1,1):
        x = s*2.88
        for z in (40.8,43.26):
            b.piled(x,z,1.65,'teal')
        box(x-.05,x+.05,1.45,1.54,40.8,43.26,'gold')
    box(1.26,2.84,.95,1.38,40.78,40.9,'teal')
    b.end(40.77,-1,1.26,2.84,.95,1.38,'fish')
    box(-2.95,-2.81,.61,1.47,40.62,40.68,'cream')
    b.ring(-2.88,1.08,40.6)
    # Bench facing open water with a clear central casting lane.
    for x in (-2.42,-1.22):
        box(x-.06,x+.06,.5,.93,40.96,41.4,'teal')
    box(-2.59,-1.05,.93,1.0,40.89,41.47,'wood','oak')
    return b


def apron():
    b = Wharf()
    box = b.box
    for i in range(32):
        x = -98+i*6.125
        for z in range(0,24,6):
            b.deck(.12,1,x,x+6.125,z,z+6,'stone')
        b.end(0,-1,x,x+6.125,-5,.12,'wall')
        b.end(0,-1,x,x+6.125,-11,-5,'wall')
        b.end(24,1,x,x+6.125,-11,.12,'wall')
    for s in (-1,1):
        b.side(s,98,0,24,-11,.12,'wall')
    for x,X in ((-90,-75),(-70,72),(76,98)):
        box(x,X,.12,.19,-.04,.77,'silver','stone')
        b.deck(.195,1,x,X,.59,.69,'gold')
    for x in (-89,-78,-45,-33,-21,-9,3,15,27,39,51,63,81,93):
        box(x-.22,x+.22,.19,.65,.16,.6,'iron')
        box(x-.41,x+.41,.65,.79,.11,.65,'gold')
        box(x-.3,x+.3,-4,.09,-.26,-.06,'black')
        b.end(-.28,-1,x-.29,x+.29,-1.12,-.7,'warning')
    for x in (-38,6,50,89):
        for s in (-1,1):
            box(x+s*.32-.045,x+s*.32+.045,-4,.48,-.21,-.11,'gold')
        for k in range(10):
            y = .1-k*.41
            box(x-.32,x+.32,y-.06,y,-.25,-.16,'silver')

    # A solid stair and boarding stage at the family's original berth.
    for k in range(14):
        x = -70+k*.36
        box(x,x+.36,-4,.12-(k+1)*2.72/14,-2,0,'wall','stone')
    for i in range(6):
        x = -64.96+i*3
        box(x,x+3,-3.69,-2.6,-2.6,0,'wood','oak')
        if i%2 == 0:
            b.piled(x+.5,-2.64,-1.87,'gold')
    for j in range(5):
        x = -69.88+j*1.23
        y = -.04-j*.66
        box(x-.045,x+.045,y-.28,y+1,-1.94,-1.84,'teal')
        if j<4:
            box(x+1.3,x+1.4,.19,1.2,.13,.23,'teal')
    for y in (.52,.98):
        b.rail((-69.88,y-.04,-1.89),(-64.96,y-2.68,-1.89),.075,'gold')
        b.rail((-68.53,y+.19,.18),(-63.61,y+.19,.18),.075,'gold')
    stem = TOWBOAT_BOW-.25
    box(stem,-70,-.15,.22,-3.9,0,'wood','oak')
    for x in (stem+.12,-70.1):
        b.piled(x,-3.82,1.19,'teal')
    for x in (-73.55,-71.22):
        box(x-.05,x+.05,.22,1.17,-3.87,-3.77,'teal')
    for h in (.68,1.17):
        b.rail((stem,h,-3.82),(-70.1,h,-3.82),.08,'cream')
    rise = (.22+3-TOWBOAT_DECK)/4
    for j in range(3):
        x = stem-.5*j
        y = .22-rise*(j+1)
        box(x-.5,x,y-.1,y,-3.74,-2.66,'wood','oak')
    for z in (-3.74,-2.66):
        box(stem-.045,stem+.045,.05,1.19,z-.04,z+.04,'teal')
        b.rail((stem,.05,z),(stem-1.5,.05-3*rise,z),.09,'teal')
        b.rail((stem,1.18,z),(stem-1.5,1.18-3*rise,z),.07,'gold')
        box(stem-1.55,stem-1.45,.02-3*rise,1.2-3*rise,z-.04,z+.04,'teal')

    # High guard above the lower landing. Leave both stairs open.
    for x in (-63.61,-47.1):
        box(x-.06,x+.06,.18,1.23,.11,.25,'teal')
    for i in range(1,6):
        x = -63.61 + i*16.51/6
        box(x-.05,x+.05,.18,1.23,.13,.23,'teal')
    for h in (.7,1.19):
        b.rail((-63.61,h,.18),(-47.1,h,.18),.075,'gold')

    # Crated catch, line drying racks and two hand derricks. Leave the
    # promenade, public boat, market door and the rescue cast's marks clear.
    for x in (-48,-35,24,56):
        for i in range(3):
            b.crate(x+1.12*i,.12,8.4)
        b.crate(x+1.12,.74,8.4)
        b.crate(x+.4,.12,9.35)
    for x in (-43,-31):
        for u in (x,x+5):
            box(u-.065,u+.065,.12,2.8,9.92,10.08,'teal','cream')
        for j in range(8):
            a = x+j*.625
            y = 2.55-.58*sin(pi*j/8)
            Y = 2.55-.58*sin(pi*(j+1)/8)
            b.rail((a,y,10),(a+.625,Y,10),.04,'rope')
            box(a+.19,a+.39,y-.18,y+.04,9.89,10.11,'red' if j%2 else 'cream')
    for x in (-4,16):
        box(x-.62,x+.62,.12,.61,2,3.24,'wall')
        box(x-.36,x+.36,.61,5.76,2.26,2.98,'teal')
        for y in (1.12,4.87,5.62):
            box(x-.41,x+.41,y,y+.14,2.21,3.03,'gold')
        b.rail((x,5.36,3.46),(x,6.52,-2.4),.27,'jade')
        b.rail((x,3.06,2.62),(x,6.11,-.6),.18,'teal')
        box(x-.2,x+.2,6.19,6.71,-2.55,-2.17,'gold')
        box(x-.025,x+.025,2.78,6.2,-2.4,-2.34,'iron')
        box(x-.14,x+.14,2.37,2.78,-2.5,-2.22,'red')
    return b


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    folder = OUT / 'fora-docks'
    folder.mkdir(exist_ok=True)
    for name, build in [('boatejo',marina),('harbour_apron',apron)]:
        model = build()
        data = model.glb(name)
        path = folder / (name+'.glb')
        if args.check:
            if data != path.read_bytes():
                raise SystemExit('Stale model: '+name)
        else:
            path.write_bytes(data)
        print(name,len(model.idx)//3,'triangles,',len(data),'bytes')
