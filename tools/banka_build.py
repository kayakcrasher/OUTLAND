"""Build the city bank and office kit with one embedded atlas per model."""
from math import sin, cos, pi
from pathlib import Path
from random import Random
import sys
from PIL import Image, ImageDraw, ImageFont
from generate_city_kit import Builder, Canvas

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT/'assets/banka'
C = dict(jade='#0d554a', green='#237763', coal='#19272e', basalt='#36444b',
         bronze='#b6773b', gold='#edb968', ivory='#f3deb4', stone='#c0ad8e',
         red='#8a3832', blue='#2a536c', steel='#829aa0', white='#f0eadd',
         wood='#553628', skin='#b97950', ink='#101b23', pale='#e7b189', brick='#ab5840')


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
        self.d.rectangle((x,y,x+w-1,y+h-1),C['jade'],C['gold'],2)
        size = min(int(h*.68),int(1.27*(w-6)/len(text)))
        font = ImageFont.truetype(str(ROOT/'assets/fonts/DejaVuSans-Bold.ttf'),size)
        self.d.text((x+w/2,y+h*.47),text,font=font,fill='#ffdf96',anchor='mm')

    def facade(self,key,x,y,cols,rows,w,h,stone,glass,metal,gap):
        d = self.d
        self.tile(key,x,y,cols*w,rows*h)
        d.rectangle((x,y,x+cols*w-1,y+rows*h-1),C[stone])
        for i in range(cols):
            for j in range(rows):
                u,v = x+i*w,y+j*h
                end,base = u+w-gap-1,v+h-5
                d.rectangle((u+gap-1,v+1,end+1,base+1),C['ink'])
                d.rectangle((u+gap,v+2,end,base),self.rng.choice(glass))
                d.line((u+gap,v+2,end,v+2),'#95aba1')
                if self.rng.random()<.23:
                    d.rectangle((u+gap,v+3,end,v+5),'#afae96')
                d.line((u+w//2,v+2,u+w//2,base),C['coal'])
                d.line((u+gap,v+h-3,end,v+h-3),C[metal])
                d.line((u,v,u,v+h-1),C[metal])

    def finish(self):
        self.canvas = Canvas(512,512)
        self.canvas.px = list(self.img.get_flattened_data() if hasattr(self.img,'get_flattened_data') else self.img.getdata())
        return self


def office_atlas():
    a = Atlas()
    for i,(stone,metal,gap,glass) in enumerate((
        ('brick','ivory',4,['#495660','#38505c','#738683']),
        ('white','steel',1,['#305576','#477193','#4f8b9b']),
        ('stone','gold',5,['#1b4340','#31544c','#758880']),
        ('basalt','bronze',2,['#314355','#4b687a','#62747d']))):
        x,y = 4+i%2*252,4+i//2*214
        a.facade(str(i),x,y,10,8,24,25,stone,glass,metal,gap)
        # A rhythm of brick lintels, horizontal ribbon windows, stone arches or copper spandrels.
        for u in range(x,x+240,24):
            for v in range(y,y+200,25):
                d = a.d
                if i==0:
                    for j in range(0,24,4):
                        d.line((u+1,v+j,u+2,v+j),'#663b35')
                        d.line((u+21,v+j+2,u+23,v+j+2),'#663b35')
                    d.line((u+2,v+22,u+21,v+22),'#ecc288',2)
                if i==1:
                    d.line((u,v+23,u+23,v+23),C['blue'],2)
                if i==2:
                    for side in (0,23):
                        sign = 1 if side==0 else -1
                        q = u+side
                        d.polygon([(q,v),(q+11*sign,v),(q+4*sign,v+8),(q,v+8)],'#d2bf94')
                    d.arc((u+3,v+1,u+20,v+17),180,360,'#fff0bf',2)
                    d.line((u+12,v,u+12,v+3),C['gold'],3)
                    d.rectangle((u+4,v+20,u+19,v+23),C['jade'])
                if i==3:
                    d.line((u+1,v+20,u+11,v+24,u+22,v+20),C['gold'],2)
        a.tile('side'+str(i),x,y,168,200)
    a.facade('lobby',4,434,10,1,24,50,'basalt',['#304651','#192b36'],'bronze',2)
    a.tile('shopside',4,434,168,50)
    a.tile('door',258,434,72,50)
    d = a.d
    d.rectangle((258,434,329,483),C['ink'],C['gold'],3)
    for x in (265,295):
        d.rectangle((x,440,x+27,480),'#2b4c53','#d2c094',2)
        d.line((x+13,454,x+13,468),'#ffdfa9',2)
    return a.finish()


def bank_atlas():
    a = Atlas()
    a.facade('bank',4,4,12,13,16,19,'jade',['#196054','#155249','#18443e','#29665f'],'bronze',1)
    a.facade('upper',202,4,9,6,16,19,'jade',['#205f57','#174a47','#35726b'],'gold',1)
    a.facade('hall',202,126,9,1,16,80,'basalt',['#24434b','#295357'],'bronze',2)
    a.letters('banko','BANKO DE VERDA',4,258,340,48)
    for i,(k,t) in enumerate([('vault','TREZOREJO'),('lobby','HALO'),('exec','DIREKCIO'),
                              ('roof','TEGMENTO'),('cash','KASO'),('safe','KASETO 17')]):
        a.letters(k,t,4+i%2*168,316+i//2*36,162,30)
    d = a.d
    cx,cy = 430,81
    a.tile('crest',354,5,152,152)
    for i in range(40):
        t = i*pi/20
        d.line((cx,cy,cx+74*sin(t),cy-74*cos(t)),C['bronze'],2)
    for r,c in ((60,'gold'),(56,'coal'),(52,'jade')):
        d.ellipse((cx-r,cy-r,cx+r,cy+r),C[c])
    for r,c in ((49,'ivory'),(37,'gold')):
        d.polygon([(cx+sin(i*pi/5)*r*(.45 if i%2 else 1),cy-cos(i*pi/5)*r*(.45 if i%2 else 1))
                   for i in range(10)],C[c])
    a.tile('doors',354,168,150,174)
    d.rectangle((354,168,503,341),C['bronze'])
    for x in (357,430):
        for j,c in enumerate(('gold','wood','bronze','coal','gold','jade')):
            d.rectangle((x+j*4,171+j*5,x+70-j*4,338-j*5),C[c])
        for k in (26,35,44):
            d.line((x+k,205,x+k,303),C['gold'],2)
    a.tile('cases',354,349,150,132)
    for i in range(5):
        for j in range(6):
            x,y=354+i*30,349+j*22
            d.rectangle((x,y,x+29,y+21),'#738688','#283439',2)
            d.rectangle((x+7,y+8,x+21,y+12),'#d7b57c')
            d.rectangle((x+23,y+8,x+25,y+11),'#212d39')
    a.tile('marble',4,428,256,56)
    for i in range(16):
        for j in range(4):
            x,y = 4+i*16,428+j*14
            d.rectangle((x,y,x+15,y+13),'#dfcfb5' if (i+j)%2 else '#d2bea3','#a19781')
    return a.finish()


class Mesh(Builder):
    def __init__(self,atlas):
        super().__init__()
        self.material('Verda',atlas.canvas)
        self.uv = atlas.uv

    def quad(self,key,points,n,axes):
        l,t,r,b = self.uv[key]
        uv = [(l,b),(r,b),(r,t),(l,t)]
        if key=='marble':
            uv = [(l,b),(l,t),(r,t),(r,b)]
        self.raw('Verda',points,n,uv)

    def block(self,key,x,X,y,Y,z,Z):
        assert x<X and y<Y and z<Z
        self.solid((x,y,z),(X,Y,Z),key)

    def panel(self,key,x,X,y,Y,z,side='-z'):
        self.box((x,y,z),(X,Y,z),{side:key})

    def wrap(self,key,w,d,y,Y,side=None):
        self.box((-w,y,-d),(w,Y,d),{k:side if side and k.endswith('x') else key for k in ('+x','-x','+z','-z')})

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


def offices():
    a = office_atlas()
    for i,(name,base,detail) in enumerate((('briko','brick','ivory'),('bluo','white','blue'),
                                           ('arko','stone','jade'),('kupro','basalt','bronze'))):
        b = Mesh(a)
        b.wrap('lobby',15,11,0,4.5,'shopside')
        b.panel('door',-2,2,.01,3.65,-11.04)
        b.block(detail,-15.25,15.25,3.78,4.97,-11.25,11.25)
        b.wrap(str(i),15,11,4.97,33.30,'side'+str(i))
        b.box((-15,33.30,-11),(15,33.35,11),{'+y':'basalt'})
        for s in (-1,1):
            b.block(base,-15.2,15.2,33.30,34.30,s*11-.2,s*11+.2)
            b.block(base,s*15-.2,s*15+.2,33.30,34.30,-10.8,10.8)
        b.block('steel',-6.75,5.25,33.30,36.5,-4.4,3.3)
        if i in (0,2):
            for s in (-1,1):
                for k in range(-4,5,2 if i==0 else 1):
                    z = s*11
                    b.block(base,k*3-.17,k*3+.17,5,33.22,z-.15,z+.15)
                for k in (-1,1):
                    x = k*15
                    b.block(detail,x-.18,x+.18,0,33.25,s*10.78-.2,s*10.78+.2)
        else:
            for k in range(1,8,1 if i==1 else 2):
                y = 4.97+3.54*k
                b.block(base,-15.17,15.17,y-.22,y+.08,-11.17,11.17)
            for s in (-1,1):
                x = s*(9 if i==1 else 12)
                b.block(detail,x-.41,x+.41,0,33.27,-11.22,11.22)
        # Thin raised cornices at the parapet leave the original flat roof usable.
        if i==0:
            for x in (-12,-6,0,6,12):
                b.block('brick',x-1,x+1,34.3,35.25,-11.19,-10.81)
                b.block('ivory',x-1.1,x+1.1,35.25,35.5,-11.23,-10.77)
        elif i==1:
            b.block('blue',-15.23,15.23,34.28,34.72,-11.21,-10.8)
            for x in (-9,9):
                b.block('blue',x-.4,x+.4,33.25,35.92,-11.21,-10.8)
        elif i==2:
            for j in range(3):
                w = 6.5-j*1.9
                b.block('jade' if j!=1 else 'bronze',-w,w,34.30+j*.64,34.94+j*.64,-11.23,-10.81)
        else:
            for x in (-12,-11,11,12):
                b.block('bronze',x-.28,x+.28,33.26,36.42,-11.23,-10.84)
            for x in (-12,12):
                b.block('gold',x-1.58,x+1.58,34.3,34.8,-11.25,-10.76)
        b.write('oficejo_'+name,400)


def exterior(b,far):
    b.block('basalt',-12,12,0,.2,-12,12)
    b.block('coal',-12,12,5.6,6.4,-12,12)
    for s in (-1,1):
        b.block('hall',*sorted((s*2.6,s*11.6)),.2,5.6,-10.6,-10.38)
        b.block('hall',*sorted((s*11.4,s*11.6)),.2,5.6,-10.38,11.4)
    b.block('hall',-11.6,11.6,.2,5.6,11.4,11.6)
    b.block('gold',-12,12,6.4,6.62,-12,12)
    b.wrap('bank',11.35,11.35,6.62,51.25)
    b.block('bronze',-11.7,11.7,51.25,51.7,-11.7,11.7)
    b.wrap('upper',8.85,8.85,51.7,71)
    b.block('coal',-9,9,71,71.2,-9,9)
    b.block('jade',-6,6,71.2,75.35,5.85,8.65)
    b.block('gold',-6.12,6.12,75.35,75.57,5.75,8.76)
    b.block('green',-3.2,3.2,75.57,77.5,6.05,8.45)
    b.panel('crest',-1.8,1.8,73.8,77.4,8.8,'+z')
    b.block('jade',-1.36,1.36,74.72,77.46,5.60,6.22)
    b.panel('crest',-1.33,1.33,74.75,77.41,5.58)
    if far:
        for s in (-1,1):
            for f in (-1,1):
                b.block('bronze',s*11.34-.22,s*11.34+.22,6.62,51.22,f*11.34-.22,f*11.34+.22)
            b.panel('crest',-2.48,2.48,45.96,50.96,s*11.43,'-z' if s<0 else '+z')
        b.panel('banko',-6,6,4,5.55,-11.9)
        return
    for s in (-1,1):
        for k in range(-4,5):
            x,z = k*2.82,s*11.37
            b.block('bronze',x-.13,x+.13,6.62,51.6,z-.24,z+.24)
            b.block('bronze',z-.18,z+.18,6.62,51.5,x-.09,x+.09)
        for k in range(-3,4):
            x,z = k*2.89,s*8.86
            b.block('gold',x-.10,x+.10,51.7,71.15,z-.12,z+.12)
            b.block('bronze',z-.13,z+.13,51.7,71.15,x-.09,x+.09)
        for k in (3.6,7.4,11.15):
            x = k*s
            b.block('ivory',x-.38,x+.38,.2,5.6,-11.75,-10.83)
            b.block('basalt',x-.5,x+.5,.2,.85,-11.91,-10.71)
            b.block('gold',x-.53,x+.53,5.09,5.52,-11.92,-10.68)
            for j in (-1,0,1):
                u = x+j*.2
                b.panel('stone',u-.05,u+.05,.91,5.08,-11.759)
        b.block('bronze',-9.12,9.12,71.2,72.12,*sorted((s*8.84,s*9)))
        b.block('bronze',*sorted((s*8.84,s*9)),71.2,72.12,-8.84,8.84)
        b.block('jade',-2.52,2.52,45.86,51.06,*sorted((s*11.45,s*11.79)))
        b.panel('crest',-2.47,2.47,45.96,50.96,s*11.81,'-z' if s<0 else '+z')
        for i in range(3):
            x = (5.5-i*.86)*s
            b.block('gold',x-.14,x+.14,74.86,75.88+i*.53,5.61,6.3)
    b.block('jade',-6.3,6.3,4.04,5.6,-11.99,-11.54)
    b.panel('banko',-6.28,6.28,4.07,5.56,-12)


def staff(b,x,z,guard=False):
    coat = 'blue' if guard else 'jade'
    for s in (-1,1):
        u = x+s*.125
        b.block('coal',u-.102,u+.102,.2,1.09,z-.12,z+.12)
        b.block('ink',u-.106,u+.106,.2,.32,z-.2,z+.12)
        b.block(coat,x+s*.295-.066,x+s*.295+.066,1.06,1.58,z-.1,z+.1)
        b.block('pale',x+s*.295-.06,x+s*.295+.06,.93,1.06,z-.08,z+.07)
    b.block(coat,x-.23,x+.23,1,1.62,z-.148,z+.14)
    b.panel('ivory',x-.067,x+.067,1.33,1.615,z-.152)
    b.panel('gold',x+.11,x+.21,1.43,1.5,z-.154)
    b.block('skin' if guard else 'pale',x-.125,x+.125,1.62,1.91,z-.125,z+.12)
    for offset in (-.058,.058):
        b.panel('ink',x+offset-.022,x+offset+.022,1.766,1.79,z-.129)
    b.block('blue' if guard else 'wood',x-.14,x+.14,1.86,1.98,z-.15,z+.14)
    if guard:
        b.block('ink',x-.14,x+.14,1.84,1.87,z-.24,z-.12)


def interior(b):
    levels = [('vault',-4.8),('lobby',.2),('exec',66.2),('roof',71.2)]
    for current,y in levels:
        if current!='roof':
            if current!='lobby':
                w = 8.75
                b.block('coal',-w,w,y-.2,y,-w,w)
                b.block('stone',-w,w,y+4.50,y+4.72,-w,w)
                for s in (-1,1):
                    material = 'steel' if current=='vault' else 'hall'
                    b.block(material,*sorted((s*8.5,s*w)),y,y+4.5,-w,w)
                    b.block(material,-8.5,8.5,y,y+4.5,*sorted((s*8.5,s*w)))
            for k in range(-2,2):
                z = k*4
                b.box((-8,y+.008,z),(8,y+.008,z+4),{'+y':'marble'})
            b.block('coal',-6,6,y,y+3.96,5.85,7.4)
            b.block('bronze',-6.12,6.12,y+3.96,y+4.13,5.77,7.46)
        for x,key in zip((-3.9,0,3.9),(k for k,_ in levels if k!=current)):
            b.panel('doors',x-1.19,x+1.19,y+.01,y+2.7,5.82)
            b.panel(key,x-1.55,x+1.55,y+2.81,y+3.4,5.81)
            for u in (x-1.28,x+1.28):
                b.block('gold',u-.075,u+.075,y,y+2.74,5.71,5.86)
            b.block('ivory',x-1.39,x+1.39,y+2.66,y+2.76,5.7,5.86)
        if current!='roof':
            for x in (-5,0,5):
                b.block('ivory',x-1.5,x+1.5,y+4.27,y+4.4,-1.15,1.15)
    # A marble path, brass borders and suspended lamps guide the way to the lifts.
    for x in (-2.45,2.45):
        b.box((x-.065,.225,-8),(x+.065,.225,5.6),{'+y':'bronze'})
    for x in (-5,0,5):
        b.block('bronze',x-1.58,x+1.58,4.59,4.69,-1.22,1.22)
        for z in (-.95,.95):
            b.block('gold',x-.035,x+.035,4.69,5.62,z-.035,z+.035)
    for x in (-8.45,8.45):
        b.block('wood',x-.51,x+.51,.22,.93,-6.51,-5.49)
        b.block('bronze',x-.55,x+.55,.87,.97,-6.55,-5.45)
        for j in (-1,0,1):
            b.block('green' if j else 'jade',x+j*.38-.23,x+j*.38+.23,.97,2.34-abs(j)*.52,-6.31+j*.08,-5.69+j*.08)
    # Central files are framed in brass. The red ledger and wall emblem echo the roof crest.
    b.panel('crest',-1.65,1.65,66.95,70.25,-8.46,'+z')
    for x in (-2.51,2.51):
        b.block('bronze',x-.09,x+.09,-4.79,-.64,-8.4,-7.71)
    b.block('gold',-2.6,2.6,-1.1,-.88,-8.39,-7.66)
    b.block('basalt',-.55,.55,71.2,71.66,-5.55,-4.45)
    b.block('gold',-.4,.4,71.66,71.77,-5.4,-4.6)
    b.block('red',-.27,.27,71.77,72.12,-5.27,-4.73)
    for x in (-5,0,5):
        b.block('cases',x-2.38,x+2.38,-4.75,-1.12,-8.42,-7.8)
    b.panel('safe',-1.67,1.67,-2.24,-1.59,-7.75,'+z')
    for x in (-5,5):
        b.block('steel',x-1.5,x+1.5,-4.8,-3.83,-1,1)
        for j in range(3):
            b.block('gold',x-1+j*.7,x-.42+j*.7,-3.83,-3.62,-.42,.42)
    b.block('wood',3.2,9.1,.21,1.28,-.3,.56)
    b.block('stone',3.07,9.23,1.28,1.4,-.42,.62)
    b.panel('cash',4.5,7.8,.51,1.14,-.32)
    for x in (4.5,7.8):
        staff(b,x,1.22)
        b.block('coal',x+.21,x+.76,1.4,1.83,-.05,.1)
    staff(b,-5,-5.8,True)
    for x in (-8,-4):
        b.block('wood',x-1.34,x+1.34,.2,.67,-.62,.42)
        b.block('jade',x-1.35,x+1.35,.67,.83,-.64,.44)
        b.block('jade',x-1.36,x+1.36,.83,1.32,.24,.44)
    b.block('wood',-3.4,3.4,66.2,67.1,-5,-3.4)
    b.block('bronze',-3.53,3.53,67.1,67.2,-5.12,-3.28)
    b.block('red',-.51,.51,67.2,67.28,-4.32,-3.53)
    for x in (-5.8,5.8):
        b.block('wood',x-.82,x+.82,66.2,69.7,-8,-7.23)
        for j in range(4):
            b.block('gold',x-.79,x+.79,66.4+j*.8,66.46+j*.8,-7.3,-7.13)
        for z in (-3,0):
            b.block('jade',x-.64,x+.64,66.2,67,z-.61,z+.61)
            b.block('jade',x-.65,x+.65,67,67.62,z-.63,z-.4)


if __name__=='__main__':
    DEST.mkdir(exist_ok=True,parents=True)
    offices()
    atlas = bank_atlas()
    for name,budget in [('silhouette',300),('street',2500),('banko',5000)]:
        mesh = Mesh(atlas)
        exterior(mesh,name=='silhouette')
        if name=='banko':
            interior(mesh)
        mesh.write(name,budget)
