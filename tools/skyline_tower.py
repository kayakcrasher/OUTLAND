"""Generate OUTLAND's Verdan office tower. Metres, Y up, main entrance on -Z."""
from pathlib import Path
from math import sin, cos, pi, hypot
from random import Random
from PIL import Image, ImageDraw, ImageFont
from generate_city_kit import Builder, Canvas

ROOT = Path(__file__).resolve().parents[1]
FILE = ROOT / 'assets/skyline/glass_blue_tower.glb'
INK = '#102931'
BRASS = '#ffcb70'
PINE = '#14645a'
BONE = '#f8e1af'


def texture():
    """A single embedded sheet. Gutters separate the swatches when mipmapped."""
    img = Image.new('RGB',(512,512),INK)
    d = ImageDraw.Draw(img)
    rng = Random(52)
    uv = {}
    for k, (name,color) in enumerate(dict(
            stone='#dfcaac', edge='#f8e6bf', bronze='#b47237', gold='#ffce74',
            slate='#2f4247', coal='#182c33', jade='#206359', verdigris='#479388',
            dark='#0d3537', red='#97472e', lamp='#ffdd8e', gravel='#87847a',
            granite='#987e69', copper='#cd9055', steel='#677779', sky='#72949d').items()):
        x,y=k%8*64, k//8*48
        d.rectangle((x,y,x+63,y+47),color)
        uv[name]=x+5,y+5,x+58,y+42
        base=img.getpixel((x,y))
        for j in range(48):
            for i in range(64):
                delta=rng.choice([-3,0,0,0,3])
                if name in ('granite','gravel'): delta*=4
                if name in ('gold','copper','bronze'): delta+=int(12*sin(j*.15))
                if name in ('stone','edge','granite') and j%12==0: delta-=13
                img.putpixel((x+i,y+j),tuple(min(255,max(0,v+delta)) for v in base))
    # Four different stacks of four office windows. Interior blinds and warm
    # lights are baked in to keep each bay flat, including the distant view.
    for k in range(4):
        x=128*k
        uv['bay'+str(k)]=x+4,100,x+123,291
        for floor in range(4):
            y=100+floor*48
            d.rectangle((x,y,x+127,y+47),'#143a42')
            d.rectangle((x+4,y+1,x+123,y+8),'#225459')
            d.line((x+4,y+3,x+123,y+3),'#427477')
            for i in range(4):
                l=x+6+29*i
                c=rng.choice([(70,122,141),(52,102,119),(61,113,133),(45,93,110),(91,143,151)])
                warm=rng.random()<.072
                if warm: c=(220,170,99)
                for row in range(31):
                    d.line((l,y+11+row,l+26,y+11+row),tuple(v+13-row for v in c))
                d.line((l,y+11,l,y+41),'#96b8ac')
                if rng.random()<.32:
                    for r in range(12,12+rng.choice([4,10,14]),2):
                        d.line((l+1,y+r,l+26,y+r),'#ddd0a4' if warm else '#91adb0')
                d.line((l+1,y+19,l+26,y+19),INK)
                d.line((l+1,y+20,l+26,y+20),'#668e95')
            d.line((x+3,y+44,x+124,y+44),'#759c99',2)
    # Street glazing and pairs of brass pull handles.
    for k in range(2):
        x=128*k
        uv['shop' if not k else 'doors']=(x+4,302,x+123,442)
        d.rectangle((x,298,x+127,447),INK)
        d.rectangle((x+5,303,x+122,339),'#44717b')
        for j in range(7):
            d.line((x+11+17*j,303,x+11+17*j,339),'#b58855',2)
        d.rectangle((x+6,345,x+121,438),'#284b55')
        d.polygon([(x+6,345),(x+91,345),(x+44,400),(x+6,404)],'#396874')
        d.line((x+4,341,x+123,341),BRASS,2)
        for i in ([7,63,120] if k else [7,44,81,120]):
            d.line((x+i,343,x+i,440),INK,5)
            d.line((x+i+1,343,x+i+1,440),'#d0a267',1)
        if k:
            for i in (55,71):
                d.rectangle((x+i-1,381,x+i+1,409),BRASS)
            d.rectangle((x+6,430,x+121,438),'#ae7c41')
        else:
            d.rectangle((x+5,418,x+123,440),'#15403e')
            d.line((x+4,418,x+123,418),BRASS,2)
    uv['badge']=(260,301,379,420)
    d.rectangle((259,300,380,421),PINE)
    for radius,fill in [(57,BRASS),(53,INK),(49,BONE),(44,'#fff1cf')]:
        d.regular_polygon((319.5,360.5,radius),8,rotation=22.5,fill=fill)
    d.polygon([(319.5+sin(i*pi/5)*(43 if i%2==0 else 18),
                360.5-cos(i*pi/5)*(43 if i%2==0 else 18)) for i in range(10)],PINE)
    uv['fret']=(388,302,507,338)
    d.rectangle((386,298,509,342),PINE)
    for x in range(403,509,30):
        d.polygon([(x-14,320),(x,306),(x+14,320),(x,334)],INK,outline=BRASS,width=2)
        d.polygon([(x-5,320),(x,315),(x+5,320),(x,325)],BRASS)
    uv['vent']=(388,352,507,412)
    for j in range(351,416,6):
        d.rectangle((387,j,510,j+2),'#66787a')
    uv['letters']=(6,456,247,504)
    d.rectangle((0,450,255,511),'#103d3b')
    font=ImageFont.truetype(str(ROOT/'assets/fonts/DejaVuSans-Bold.ttf'),38)
    d.text((126,479),'OFICEJOJ',font=font,anchor='mm',fill=BRASS)
    canvas=Canvas(512,512)
    canvas.px=list(img.get_flattened_data() if hasattr(img,'get_flattened_data') else img.getdata())
    return canvas,uv


class Tower(Builder):
    def __init__(self):
        super().__init__()
        sheet,self.rect=texture()
        self.material('office',sheet)
        self.side=0

    def point(self,x,y,z):
        # First elevation faces the avenue. Then the remaining three in turn.
        return ((-x,y,-z),(-z,y,x),(x,y,z),(z,y,-x))[self.side]

    def face(self,key,points,floors=4):
        a,b,c,_=points
        x,y,z=(b[i]-a[i] for i in range(3))
        u,v,w=(c[i]-a[i] for i in range(3))
        n=(y*w-z*v,z*u-x*w,x*v-y*u)
        size=hypot(*n)
        l,t,r,bottom=self.rect[key]
        if key.startswith('bay'):
            bottom=t+48*floors-1
            if (round(abs(points[0][0])*2)+int(points[0][1])+self.side)%3==1:
                l,r=r,l
        tex=[(l,bottom),(r,bottom),(r,t),(l,t)]
        self.raw('office',[self.point(*p) for p in points],
                 self.point(*(e/size for e in n)),[(u/512,v/512) for u,v in tex])

    def panel(self,key,x,y,z,w,h,floors=4):
        self.face(key,[(x-w/2,y,z),(x+w/2,y,z),(x+w/2,y+h,z),(x-w/2,y+h,z)],floors)

    def quad(self,material,corners,normal,uv_axes):
        self.face(material,corners)

    def block(self,key,x,y,z,w,h,d,front=None):
        faces=dict.fromkeys(('-x','+x','-y','+y','-z','+z'),key)
        if front: faces['+z']=front
        self.box((x-w/2,y,z-d/2),(x+w/2,y+h,z+d/2),faces)

    def cap(self,key,a,b,y,h,inset=0):
        """A solid cornice or pitched copper skirt with mitred corners."""
        self.side=0
        self.face(key,[(-a,y,-b),(a,y,-b),(a,y,b),(-a,y,b)])
        for side in range(4):
            self.side=side
            x,z=(a,b) if side%2==0 else (b,a)
            self.face(key,[(-x,y,z),(x,y,z),(x-inset,y+h,z-inset),(-x+inset,y+h,z-inset)])
        self.side=0
        x,z=a-inset,b-inset
        self.face(key,[(-x,y+h,-z),(-x,y+h,z),(x,y+h,z),(x,y+h,-z)])

    def podium(self):
        self.cap('granite',10.35,11.42,0,.35)
        for i in range(4):
            self.side=i
            a,b=(10.48,11.68) if i%2==0 else (11.68,10.48)
            step=a/2.5
            for j in range(-2,3):
                x=step*j
                if j==0 and i in (0,2):
                    self.panel('doors',x,0,b,step,4.43)
                else:
                    self.panel('granite',x,0,b,step,.35)
                    self.panel('shop',x,.35,b,step,4.08)
                self.block('dark',x,4.43,b-.02,step,.43,.08,'fret')
            for j in range(6):
                x=(j-2.5)*step
                self.block('stone',x,.02,b,.51,4.84,.65)
                self.block('granite',x,0,b,.64,.81,.74)
                self.block('gold',x,4.13,b,.61,.13,.75)
                self.block('edge',x,4.26,b,.65,.59,.78)
            if i==2:
                self.block('dark',0,3.42,12.24,5.12,.28,1.52)
                self.block('copper',0,3.70,12.27,5.19,.078,1.46)
            if i==0:
                self.block('jade',0,3.43,12.25,6.25,.22,1.50)
                self.block('gold',0,3.65,12.25,6.36,.082,1.50)
                self.block('dark',0,3.732,12.24,5.43,.952,1.42,'letters')
                for s in (-1,1):
                    self.block('coal',s*2.1,1.79,12.084,.26,1.29,.25)
                    self.block('lamp',s*2.1,1.944,12.185,.192,.982,.175)
        self.cap('coal',10.88,12.14,4.86,.13)
        self.cap('edge',11,12.22,4.99,.31)
        self.cap('gold',10.88,12.12,5.30,.085)
        self.cap('jade',10.72,12.06,5.385,.215)

    def stage(self,a,b,y,rows,columns):
        # 3.2 m structural pitch; recessed glass stacks between long stone piers.
        h=rows*3.2
        for i in range(4):
            self.side=i
            w,d=(a,b) if i%2==0 else (b,a)
            n=columns+(2 if i%2 and columns>3 else 0)
            pitch=w*2/n
            for k in range(n):
                x=-w+(k+.5)*pitch
                for j in range(0,rows,4):
                    count=min(rows-j,4)
                    self.panel('bay'+str((k+3*i+j//4)%4),x,y+j*3.2,d,pitch,count*3.2,count)
            for k in range(n+1):
                x=-w+k*pitch
                thick=k in (0,n,n//2,n//2+1)
                self.block('stone' if thick else 'bronze',x,y,d+.105,
                           .54 if thick else .17,h,.47 if thick else .26)
                if thick:
                    self.block('edge',x,y+.12,d+.344,.24,h-.24,.092)
            # Projecting centre bay with a contrasting enamel spandrel every floor.
            for j in range(rows):
                self.block('jade',0,y+j*3.2,d+.042,pitch-.48,.54,.148)
                self.block('gold',0,y+j*3.2+.54,d+.046,pitch-.48,.059,.152)
        self.cap('coal',a+.455,b+.455,y+h,.155)
        self.cap('edge',a+.506,b+.506,y+h+.155,.239)
        self.cap('copper',a+.505,b+.505,y+h+.394,.326,.46)
        self.cap('slate',a+.046,b+.046,y+h+.72,.08)

    def crown(self):
        self.cap('verdigris',5.45,6.05,59.2,1.35,1.57)
        self.cap('bronze',3.98,4.59,60.55,.15)
        self.cap('jade',3.78,4.31,60.70,1.15)
        for i in range(4):
            self.side=i
            w,d=(3.78,4.31) if i%2==0 else (4.31,3.78)
            for j in (-1,0,1):
                self.block('dark',j*w*.58,60.827,d,1.85,.855,.12,'vent')
            # Enamel star plaque, visible on the skyline from all approaches.
            z=6.43 if i%2==0 else 7.03
            self.block('bronze',0,54.93,z-.311,3.96,4.63,.912)
            self.block('jade',0,55.065,z+.17,3.7,4.38,.081)
            self.block('jade',0,55.36,z+.203,3.65,3.65,.044,'badge')
            self.block('gold',0,59.56,z-.22,4.32,.18,.96)
        self.cap('gold',3.88,4.41,61.85,.15)
        self.cap('verdigris',3.93,4.46,62,.89,2.61)
        self.cap('coal',1.34,1.87,62.89,.21)


def build():
    t=Tower()
    t.podium()
    t.stage(10.17,11.38,5.6,10,7)
    t.stage(8.04,9.28,38.4,4,5)
    t.stage(5.65,6.25,52,2,3)
    t.crown()
    FILE.parent.mkdir(parents=True,exist_ok=True)
    FILE.write_bytes(t.glb('Oficejoj'))


if __name__=='__main__':
    build()
