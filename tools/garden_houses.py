"""Build the four OUTLAND garden houses from original geometry and painted tiles."""
from io import BytesIO
from math import sin, cos, pi, sqrt
from pathlib import Path
import random
import sys

from PIL import Image, ImageDraw
from generate_city_kit import Builder

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/garden-houses"
# weatherboards, enamel, roof tile, upholstery, hip inset, facade style
STYLES = {
    "white": ("f4eddb", "11544d", "415460", "894336", 3.7, 0),
    "blue":  ("83afd1", "203c62", "3b5269", "a75e32", 0, 1),
    "cream": ("f5d497", "893e2b", "ad4e30", "206663", 5.3, 2),
    "sage":  ("9db792", "214c42", "654338", "6a4361", 1.8, 3),
}


def shade(color, delta):
    return tuple(max(0, min(255, v + delta)) for v in color)


class Paint:
    """64 px swatches, each with a two-pixel gutter. No external images."""
    def __init__(self, style):
        lap, trim, roof, cloth, _, self.design = STYLES[style]
        colors = dict(lap=lap, trim=trim, roof=roof, cloth=cloth, ivory="fff2d3",
                      gold="e5ac50", stone="827d71", plaster="e8dac2", tile="427568",
                      dark="243338", walnut="72402c", wood="bc7948", linen="f9e7c9",
                      brick="8c4e3b", iron="3b4447", teal="286a6a", black="172327",
                      leaf="346342", clay="af5a37", blue="55869a", rose="a14544")
        self.c = {k:tuple(bytes.fromhex(v)) for k,v in colors.items()}
        self.image = Image.new("RGB", (512, 512))
        self.tiles = {}
        for k in colors:
            self.add(k, k)
        self.paint()

    def add(self, name, base):
        n = len(self.tiles)
        x,y = 64*(n%8),64*(n//8)
        self.tiles[name] = x,y
        c = self.c[base]
        im = Image.new("RGB", (64,64), c)
        self.image.paste(im, (x,y))
        self.pen = ImageDraw.Draw(self.image)
        self.x,self.y = x,y
        return c

    def box(self,x,y,w,h,c):
        self.pen.rectangle((self.x+x,self.y+y,self.x+x+w-1,self.y+y+h-1),c)

    def line(self,x,y,x1,y1,c,w=1):
        self.pen.line((self.x+x,self.y+y,self.x+x1,self.y+y1),c,w)

    def paint(self):
        c,b,l=self.c,self.box,self.line
        t,g,v,k=c['trim'],c['gold'],c['ivory'],c['dark']
        rng=random.Random(104)
        for name,base,h,w in [('shingle','roof',3,3),('masonry','brick',6,15),
                              ('boards','lap',6,0),('parquet','wood',3,14),('block','stone',10,21)]:
            a=self.add(name,base)
            for j,y in enumerate(range(2,62,h)):
                if w:
                    for x in range(2+(j%2)*int(w/2),62,w):
                        b(x,y,min(62-x,w),h,shade(a,rng.randint(-13,13)))
                        b(x,y,1,h,shade(a,-35))
                b(2,y,60,1,shade(a,{'masonry':45,'shingle':-18}.get(name,-32)))
                b(2,y+1,60,1,shade(a,15))
        for name,col in [('rib','ivory'),('shutter','trim'),('desk','wood')]:
            a=self.add(name,col)
            for u in range(3,62,10):
                b(u,2,3,60,shade(a,-38))
                b(u+3,2,2,60,shade(a,18))
            for y in (3,58):
                b(2,y,60,3,shade(a,-13))
        self.add('wainscot','plaster')
        b(2,44,60,18,c['wood'])
        for x in range(3,62,6):
            b(x,44,1,18,c['walnut'])
        for y in (3,43,45,60):
            b(2,y,60,2,c['walnut'])
        self.add('balcony','ivory')
        for x in range(2,62,4):
            for y in range(2,62,15):
                if ((x-2)//4+(y-2)//15)%2: b(x,y,4,15,t)
        self.add('band','trim')
        for y in (8,19,46):
            b(1,y,62,4,g)
        self.add('checks','ivory')
        for i in range(6):
            for j in range(6):
                if (i+j)%2: b(2+i*10,2+j*10,10,10,t)
        self.add('garage','trim')
        for i in range(4):
            for j in range(5):
                x,y=4+14*i,4+11*j
                b(x,y,13,10,shade(t,29)); b(x+1,y+1,11,8,shade(t,-22))
                b(x+2,y+2,9,6,shade(t,7) if j else k)
                if j==0: l(x+2,y+7,x+9,y+2,c['blue'],2)
        b(27,31,10,2,g)
        self.add('rays','trim')
        for i in range(15):
            a=(i+1)*pi/16
            l(32,57,round(32+29*cos(a)),round(57-52*sin(a)),g,2)
        for r,p in [(13,g),(10,t),(8,v)]:
            self.pen.pieslice((self.x+32-r,self.y+58-r,self.x+32+r,self.y+58+r),180,360,p)
        for y in (54,58): b(2,y,60,2,g)
        self.add('rug','cloth')
        for j in (4,8,11,18,26):
            for i in (-1,1):
                l(32+i*j,32,32,32-j,v,2); l(32+i*j,32,32,32+j,g,2)
        for j in (4,8,55,59):
            b(j,2,1,60,g); b(2,j,60,1,v)
        self.add('flowers','leaf')
        for _ in range(220):
            u,y=rng.randrange(2,60),rng.randrange(2,60)
            b(u,y,3,3,rng.choice([c['rose'],v,g,shade(c['leaf'],43),c['leaf']]))
        self.add('island','blue')
        self.pen.ellipse((self.x+35,self.y+7,self.x+51,self.y+23),fill=g)
        for x in range(2,62):
            y=round(27+6*sin(x*.12)+4*sin(x*.21))
            b(x,y,1,45-y,t); b(x,44,1,3,v)
        for i in range(30): b(rng.randint(3,56),rng.randint(48,59),4,1,v)
        self.add('drawer','walnut')
        for y in (3,22,41):
            b(4,y,56,17,c['wood']); b(25,y+6,14,2,g)
        self.add('duvet','cloth')
        for j in (4,8,11,51,54,58): b(2,j,60,2,v if j%2 else g)
        self.add('hob','iron')
        for u in (16,46):
            for y in (16,46):
                self.pen.ellipse((self.x+u-10,self.y+y-10,self.x+u+10,self.y+y+10),fill=k,outline=v)

    def encode(self):
        f=BytesIO()
        self.image.save(f,format='PNG')
        return f.getvalue()


class House(Builder):
    def __init__(self,name):
        super().__init__()
        self.name=name
        self.atlas=Paint(name)
        self.material('garden',self.atlas)
        self.pos,self.norm,self.uv,self.idx=self.prims['garden']=([],[],[],[])
        self.hip,self.style=STYLES[name][-2:]

    def face(self,mat,points,normal,uv=None):
        if not mat: return
        a,b,c=points[:3]
        x,y,z=[j-i for i,j in zip(a,b)]
        u,v,w=[j-i for i,j in zip(a,c)]
        n=(y*w-z*v,z*u-x*w,x*v-y*u)
        size=sqrt(sum(q*q for q in n))
        sign=sum(q*r for q,r in zip(n,normal))
        assert abs(sign)>1e-7, (points,normal)
        n=tuple(q/size*(1 if sign>0 else -1) for q in n)
        ox,oy=self.atlas.tiles[mat]
        i=len(self.pos)
        uv=uv or [(0,1),(1,1),(1,0),(0,0)]
        for p,(s,t) in zip(points,uv):
            self.pos.append(p); self.norm.append(n)
            self.uv.append(((ox+2.5+59*s)/512,(oy+2.5+59*t)/512))
        for j in range(1,len(points)-1):
            self.idx.extend([i,i+j,i+j+1] if sign>0 else [i,i+j+1,i+j])

    def block(self,m,x,X,y,Y,z,Z,skip='',**overrides):
        assert x<X and y<Y and z<Z
        for key,vertices,n in (
            ('f',[(x,y,z),(X,y,z),(X,Y,z),(x,Y,z)],(0,0,-1)),
            ('b',[(X,y,Z),(x,y,Z),(x,Y,Z),(X,Y,Z)],(0,0,1)),
            ('l',[(x,y,Z),(x,y,z),(x,Y,z),(x,Y,Z)],(-1,0,0)),
            ('r',[(X,y,z),(X,y,Z),(X,Y,Z),(X,Y,z)],(1,0,0)),
            ('t',[(x,Y,z),(X,Y,z),(X,Y,Z),(x,Y,Z)],(0,1,0)),
            ('d',[(x,y,Z),(X,y,Z),(X,y,z),(x,y,z)],(0,-1,0))):
            if key not in skip: self.face(overrides.get(key,m),vertices,n)

    def wall(self,side,a,b,y,Y,holes,mat='boards'):
        # Openings: (left, right, bottom, top), in ascending order.
        axis=side in 'lr'
        offset={'f':-5.85,'b':8.65,'l':-6.8,'r':6.8}[side]
        inward=1 if side in 'fl' else -1
        def part(m,u,U,v,V,d,D,skip='',interior=False):
            if U-u<.001 or V-v<.001: return
            s,S=sorted((offset+inward*d,offset+inward*D))
            change={}
            if interior:
                change[dict(f='b',b='f',l='r',r='l')[side]]='plaster'
            if axis:
                self.block(m,s,S,v,V,u,U,skip.translate(str.maketrans('lr','fb')),**change)
            else:
                self.block(m,u,U,v,V,s,S,skip,**change)
        def strip(m,u,U,v,V,depth,two=False):
            # Thin enamel edging and through-muntins. The opening stays clear.
            d=offset+inward*depth
            pts=[(u,v,d),(U,v,d),(U,V,d),(u,V,d)]
            if axis: pts=[(z,y,x) for x,y,z in pts]
            for sign in ([-1,1] if two else [-inward]):
                self.face(m,pts,(sign,0,0) if axis else (0,0,sign))
        def panel(u,U,v,V,skip):
            part(mat,u,U,v,V,0,.2,skip,True)
        edge=a
        for u,U,v,V in holes:
            assert edge<=u<U<=b and y<=v<V<=Y
            panel(edge,u,y,Y,'dt')
            panel(u,U,y,v,'dlr')
            panel(u,U,V,Y,'tlr')
            edge=U
            for q in (u-.11,U):
                strip('trim',q,q+.11,v,V,-.018)
            strip('ivory',u-.18,U+.18,V,V+.11,-.019)
            if v>y+.1:
                strip('ivory',u-.18,U+.18,v-.12,v,-.019)
                strip('trim',u,U,V-.37,V-.31,.08,True)
                for j in range(1,3 if U-u>2.1 else 2):
                    q=u+(U-u)*j/(3 if U-u>2.1 else 2)
                    strip('trim',q-.04,q+.04,v,V,.065,True)
        panel(edge,b,y,Y,'dt')

    def shell(self):
        B=self.block
        for j,h in enumerate((.06,3.3)):
            top=3.2 if j==0 else 6.35
            def win(x,w=2):
                return (x-w/2,x+w/2,h+1.04,h+2.65)
            front=([(-3.12,-1.7,h,2.56),(-.75,1.37,h,2.57),win(4.14,3.5)]
                   if not j else [win(-5.1,1.98),win(-2.39,1.5),(.04,1.46,h,5.85),win(4.2,3.42)])
            self.wall('f',-3.45 if not j else -6.8,6.8,h,top,front)
            self.wall('r',-5.65,8.45,h,top,[win(-3.31),win(1.61),win(6.44)])
            self.wall('l',-5.65,8.45,h,top,[win(-1 if not j else -2.1),win(4.63)])
            self.wall('b',-6.8,6.8,h,top,[win(-4.8),win(-.9),win(3.86,2.7)])
        B('garage',-6.8,-3.45,.06,3.2,-5.85,-5.65,'dt',b='iron')
        for x in (-6.79,-3.63):
            B('rib',x,x+.17,.06,3.2,-6,-5.85,'bdt')
        for y,Y,m in [(0,.06,'block'),(3.2,3.3,'trim'),(6.35,6.48,'ivory')]:
            B(m,-6.8,6.8,y,Y,-5.85,8.65,'td')
        B('stone',-6.6,6.6,0,.06,-5.65,8.45,'flrbd',t='parquet')
        B('stone',-3.12,-1.7,0,.06,-5.85,-5.65,'fblrd')
        B('wood',-.75,1.37,0,.06,-5.85,-5.65,'fblrd')
        B('wood',.04,1.46,3.2,3.3,-5.85,-5.65,'fblrd')
        B('plaster',-6.6,6.6,6.35,6.48,-5.65,8.45,'flrbt')
        for x,X,z,Z in [(-6.6,-3.4,-5.65,8.45),(-2.3,6.6,-5.65,8.45),
                         (-3.4,-2.3,-5.65,-2),(-3.4,-2.3,2.76,8.45)]:
            B('plaster',x,X,3.2,3.3,z,Z,'flrb',t='parquet')
        for x in (-3.4,-2.3):
            self.face('walnut',[(x,3.2,-2),(x,3.2,2.76),(x,3.3,2.76),(x,3.3,-2)],
                      (1 if x<-3 else -1,0,0))
        self.face('walnut',[(-3.4,3.2,-2),(-2.3,3.2,-2),(-2.3,3.3,-2),(-3.4,3.3,-2)],(0,0,1))
        for side in (-1,1):
            x=side*6.8
            for z in (-5.7,8.49):
                B('ivory',x-.105,x+.105,.06,6.35,z-.17,z+.17,'dt')
            B('band',x-.06,x+.06,5.98,6.35,-5.51,8.3,'dtr' if side<0 else 'dtl')
            B('block',x-.09,x+.09,0,.78,-5.51,8.3,'dr' if side<0 else 'dl')
        for z in (-5.96,8.65):
            B('band',-6.7,6.7,6.02,6.35,z,z+.11,'bd' if z<0 else 'fd')
        B('block',-6.68,6.68,0,.78,8.65,8.74,'df')

    def roof(self):
        B=self.block
        h,H,w=6.68,9.03,7.21
        f,b=-6.39,9.26
        r=(f+b)/2
        a=w-self.hip
        B('trim',-w,w,6.48,h,f,b,'t',d='walnut')
        self.face('shingle',[(-w,h,f),(w,h,f),(a,H,r),(-a,H,r)],(0,1,0))
        self.face('shingle',[(w,h,b),(-w,h,b),(-a,H,r),(a,H,r)],(0,1,0))
        for s in (-1,1):
            self.face('shingle' if self.hip else 'boards',[(s*w,h,f),(s*w,h,b),(s*a,H,r)],(s,0,0),
                      [(0,1),(1,1),(.5,0)])
        B('masonry',-5.86,-4.68,6.7,8.89,-1.72,-.61,'dt')
        B('ivory',-5.97,-4.57,8.89,9.027,-1.82,-.51)
        B('dark',-5.77,-4.77,9.027,9.03,-1.64,-.69,'flrbd')
        # An individual crest over each loggia.
        x=3.38
        if self.style==1: x=.72
        if self.style==3: x=2.7
        w=[1.75,1.25,2.12,1.58][self.style]
        if self.style in (1,3):
            for y,m in ((6.28,'ivory'),(6.4,'trim')):
                end=-6.55 if y<6.35 else -6.568
                self.face(m,[(x-w-.22,y,end),(x+w+.22,y,end),(x,y+1.72,end)],
                          (0,0,-1),[(0,1),(1,1),(.5,0)])
                for s in (-1,1):
                    self.face('shingle',[(x+s*(w+.22),y,end),(x,y+1.72,end),
                                       (x,y+1.72,-1.31),(x+s*(w+.22),y,-1.31)],(0,1,0))
            self.face('rays',[(x-w,6.46,-6.57),(x+w,6.46,-6.57),(x,7.96,-6.57)],
                      (0,0,-1),[(0,1),(1,1),(.5,0)])
        else:
            for i in range(3):
                u=w-i*.38
                y=6.18+i*.41
                B('ivory',x-u,x+u,y,y+.41,-6.62,-6.12,'d')
                B('gold',x-u-.05,x+u+.05,y+.34,y+.43,-6.67,-6.05,'b')
            B('trim',x-.75,x+.75,6.24,7.35,-6.71,-6.62,'b',f='rays')

    def veranda(self):
        B=self.block
        # Keep the footpath and drive clear, including the porch approach at x=-2.41.
        B('stone',-3.38,6.78,0,.06,-8.48,-5.85,'bd',t='balcony')
        B('block',-3.44,6.95,2.96,3.3,-8.62,-5.85,'b',t='balcony',d='ivory',f='band')
        B('gold',-3.47,6.98,2.91,2.97,-8.67,-5.85,'b')
        posts=[-3.27,-1.25,1.85,6.46]
        if self.style in (1,2): posts.insert(-1,4.14)
        for x in posts:
            B('checks',x-.215,x+.215,.06,.79,-8.42,-7.99,'dt')
            B('ivory',x-.256,x+.256,.79,.9,-8.46,-7.95,'d')
            B('rib',x-.134,x+.134,.9,2.69,-8.34,-8.07,'dt')
            B('trim',x-.22,x+.22,2.69,2.91,-8.43,-7.98,'t')
        for x,X in [(-3.36,-.62),(1.93,6.86)]:
            B('boards',x,X,3.3,4.03,-8.56,-8.34,'dt',f='rib')
            B('trim',x-.03,X+.03,4.03,4.13,-8.61,-8.29,'d')
        for x in (-3.36,6.64):
            B('boards',x,x+.22,3.3,4.03,-8.34,-5.85,'fbdt')
            B('trim',x-.03,x+.25,4.03,4.13,-8.29,-5.85,'bf')
        B('trim',-.62,1.93,4.03,4.13,-8.5,-8.38,'lr')
        for u in range(7):
            x=-.55+.396*u
            B('gold',x,x+.06,3.3,4.03,-8.48,-8.4,'dt')
        if self.style in (1,2):
            for x in (-3.22,1.73,6.54):
                B('rib',x-.11,x+.11,3.3,5.96,-8.23,-8.01,'dt')
            B('band',-3.46,6.96,5.96,6.21,-8.59,-5.85,'b',t='roof',d='ivory')
            B('gold',-3.51,7.01,6.21,6.28,-8.64,-5.85,'b',t='roof')
        # Brick terrace returns at street and garden ends set the depth of the lot.
        B('block',-1.12,6.74,0,.16,-10.085,-8.48,'bd',t='stone')
        B('block',-3.44,6.75,0,.16,8.74,10.085,'fd',t='stone')
        for x in (1.12,4.86):
            B('clay',x-.76,x+.76,.16,.6,-9.74,-9.01,'dt')
            B('ivory',x-.82,x+.82,.6,.69,-9.8,-8.95,'d')
            B('flowers',x-.7,x+.7,.69,.94,-9.7,-9.05,'d')
        for x in (-5.09,4.12):
            z=-5.85
            if self.style in (1,3):
                for s in (-1,1):
                    u=x+s*(1.31 if x<0 else 2.04)
                    B('shutter',u-.19,u+.19,4.3,6.02,z-.095,z,'b')
            else:
                B('trim',x-.98,x+.98,3.92,4.19,z-.4,z,'b')
                B('flowers',x-.88,x+.88,4.19,4.38,z-.38,z-.02,'d')
        for x in (-3.24,-1.56):
            B('gold',x-.067,x+.067,1.74,2.13,-6.09,-5.85,'b',f='ivory')
        # Open door leaf, folded flat against the inside return.
        B('trim',-1.68,-.81,.06,2.5,-5.65,-5.56,'fd',b='desk')

    def interior(self):
        B=self.block
        def divide(a,b,start,end,door,width,h=3.3,cross=False):
            def piece(lo,hi,y,Y,omit):
                if cross: B('wainscot' if y==h else 'plaster',lo,hi,y,Y,a,b,omit.translate(str.maketrans('bf','rl')))
                else: B('wainscot' if y==h else 'plaster',a,b,y,Y,lo,hi,omit)
            top=3.2 if h<1 else 6.35
            piece(start,door,h,top,'dtf')
            piece(door+width,end,h,top,'dtb')
            piece(door,door+width,h+2.34,top,'tfb')
        divide(-3.6,-3.45,-5.65,8.45,-4.74,1.25,.06)
        divide(-3.6,-3.45,-5.65,8.45,2.91,1.3)
        B('wainscot',-.75,-.6,3.3,6.35,-5.65,-3.58,'dtf')
        B('wainscot',-.75,-.6,3.3,6.35,-2.23,.19,'dt')
        B('wainscot',-.75,-.6,3.3,6.35,1.61,8.45,'dtb')
        for z,Z in [(-3.58,-2.23),(.19,1.61)]: B('plaster',-.75,-.6,5.64,6.35,z,Z,'tfb')
        B('wainscot',-.6,6.6,3.3,6.35,-.75,-.6,'dtlr')
        divide(4.17,4.32,-.6,6.6,2.86,1.33,cross=True)
        # Stair faces only. A continuous stringer guards the open side.
        for i in range(17):
            z=-2+i*.28
            y=.06+i*3.24/17
            B('walnut',-3.4,-2.3,y,y+3.24/17,z,z+.28,'lrbd',t='wood')
        B('wainscot',-2.3,-2.23,.06,3.2,-2,2.76,'dt')
        B('wainscot',-3.45,-3.4,.06,3.2,-2,2.76,'dtl')
        B('walnut',-3.4,-2.3,.06,3.2,2.76,2.79,'ftdlr')
        B('trim',-2.3,-2.21,3.3,4.21,-2.12,2.76,'dt',r='rib')
        B('wood',-2.34,-2.17,4.21,4.3,-2.12,2.8)
        B('trim',-3.45,-2.3,3.3,4.21,-2.12,-2,'dtlr',f='rib')
        B('wood',-3.45,-2.34,4.21,4.3,-2.12,-1.96)
        # A marker for the landing, hung on the wall facing the stairs.
        B('gold',-3.31,-2.06,4.68,5.73,8.34,8.45,'b',f='island')
        B('gold',-2.227,-2.15,1.35,2.44,-.65,.97,'l',r='island')
        # Lounge and dining.
        B('rug',1.65,5.57,.06,.078,-4.29,-.76,'dlrfb')
        B('cloth',1.84,2.8,.078,.51,-4.06,-1,'d')
        B('cloth',1.84,2.09,.51,1.03,-4.06,-1,'d',r='duvet')
        for z in (-4.06,-1.26):
            B('cloth',2.09,2.8,.51,.75,z,z+.26,'ld')
        B('walnut',3.74,4.42,.078,.48,-3.43,-1.61,'d',t='wood')
        B('drawer',6.02,6.6,.06,.69,-3.71,-1.52,'dr',t='walnut')
        B('black',6.31,6.5,.69,1.68,-3.57,-1.66,'d',l='blue')
        B('walnut',2.05,4.64,.06,.84,1.42,2.6,'d',t='wood')
        for z,s in ((.77,-1),(2.73,1)):
            for x in (2.22,3.88):
                B('cloth',x,x+.6,.06,.51,z,z+.53,'d')
                a=z+(.43 if s==1 else 0)
                B('wood',x,x+.6,.51,.99,a,a+.1,'d')
        B('drawer',.56,6.6,.06,.98,7.7,8.45,'brd',t='ivory')
        B('iron',5.29,6.12,.98,1.01,7.72,8.41,'d',t='hob')
        B('ivory',-.46,.54,.06,2.05,7.51,8.45,'bd',f='iron')
        B('gold',-.39,-.32,.7,1.4,7.43,7.51,'b')
        B('walnut',-6.6,-5.96,3.3,5.46,1.11,2.88,'dl',r='desk')
        B('rug',-5.79,-4.11,3.3,3.325,-.68,2.15,'dfblr')
        B('wood',6.02,6.6,3.3,3.99,-2.75,-1.13,'dr',l='drawer')
        B('wood',-6.6,-3.6,.06,1,7.47,8.45,'lrbd',f='drawer')
        # Beds, closets, framed landscapes and tiled bath.
        for x,z,w in [(-6.04,-3.83,1.78),(2.44,-3.05,1.95),(4.54,1.48,.82),(5.58,1.48,.82)]:
            B('wood',x,x+w,3.3,3.82,z,z+2.21,'d',t='duvet')
            B('linen',x+.07,x+w-.07,3.82,3.98,z+1.65,z+2.12,'d')
            B('walnut',x,x+w,3.3,4.23,z+2.21,z+2.29,'d')
        for x,z in [(-6.15,7.67),(.05,-1.47),(.14,3.42)]:
            B('walnut',x,x+1.75,3.3,4.28,z,z+.65,'d',f='drawer')
            B('gold',x,x+1.7,4.64,5.72,z+.63,z+.69,'b',f='island')
        B('checks',-.6,6.6,3.3,3.32,4.32,8.45,'dfblr')
        B('tile',.15,2.43,3.32,3.98,7.26,8.45,'db',t='ivory')
        B('ivory',4.91,6.6,3.32,4.22,7.86,8.45,'dbr',f='drawer')
        B('ivory',5.78,6.6,3.32,3.79,5.12,5.78,'dr')
        B('ivory',6.41,6.6,3.79,4.22,5.12,5.78,'dr')

    def build(self):
        self.shell()
        self.veranda()
        self.roof()
        self.interior()
        return self.glb('garden_'+self.name)


if __name__=='__main__':
    OUT.mkdir(exist_ok=True)
    for name in STYLES:
        house=House(name)
        data=house.build()
        path=OUT/('house_'+name+'.glb')
        print(name,len(house.idx)//3,'triangles',len(data),'bytes')
        if '--check' in sys.argv:
            if path.read_bytes()!=data: sys.exit('Stale model: '+str(path))
        else: path.write_bytes(data)
