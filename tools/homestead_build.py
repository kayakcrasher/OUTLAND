"""Six original Verdan single-wides. Uses only the project's city-kit GLB writer."""
from pathlib import Path
from random import Random
from generate_city_kit import Builder, Canvas, wall_with_openings, shade

OUT = Path(__file__).resolve().parents[1] / 'assets/homestead'
# Original lot envelopes in metres, siding, enamel trim, roofing, upholstery.
STYLES = [
    (6.21,15.11,5.70,'ece1bc','146761','505c5c','c35d37'),
    (6.35,15.11,5.85,'ebe7d7','375b80','823d34','c28c42'),
    (6.36,15.12,5.64,'b5794c','2b4742','36494b','975344'),
    (6.46,15.25,5.65,'91b5b0','733c33','803b2d','507970'),
    (5.51,15.11,5.72,'aa6442','344351','455660','59816f'),
    (5.67,15.03,5.17,'ddc894','85412a','365656','487376'),
]


class Home(Builder):
    def __init__(self,style):
        super().__init__()
        colors = dict(zip(('lap','trim','roof','cloth'),style[3:]))
        colors.update(wood='a9693f', cream='ffeac6', iron='303643', gold='edaa53',
                      plank='be875c', plaster='ecdfc5', base='595854', dark='503427',
                      shutter='637973', wool='b55136', porcelain='faf2e6', silver='859295')
        colors['shutter']=colors['trim']
        rng=Random(4)
        sheet=Canvas(256,256)
        self.tiles={}
        for i,(name,rgb) in enumerate(colors.items()):
            c=tuple(bytes.fromhex(rgb))
            x,y=i%4*64,i//4*64
            self.tiles[name]=(x,y)
            for v in range(64):
                for u in range(64):
                    m=rng.randrange(-4,5)
                    if name=='lap': m += (-46,12,4,0)[v%4]
                    if name in ('base','roof'): m += (-22,14,0,0,0,0,0,0)[u%8]
                    if name=='shutter': m += (-30,14,0,0,0)[v%5]
                    if name=='plank': m += -45 if u%4==0 or (v+u//4*7)%19==0 else (u//4*19)%29-15
                    if name=='wood': m += (v*37)%21-10
                    if name=='wool':
                        if (u+v)%14<3 or (u-v)%14<3: m+=54
                        if min(u,v,63-u,63-v)<5: m-=55
                    sheet.px[(y+v)*256+x+u]=shade(c,m)
        self.material('domo',sheet)

    def quad(self,mat,pts,normal,axes):
        x,y=self.tiles[mat]
        uvs=[]
        for i,(_,h,_) in enumerate(pts):
            u=3 if i in (0,3) else 60
            v=60 if i<2 else 3
            if mat=='lap' and normal[1]==0:
                v=60-(h-.85)*20
            uvs.append(((u+x)/256,(v+y)/256))
        self.raw('domo',pts,normal,uvs)

    def part(self,m,x,y,z,w,h,d):
        self.solid((x-w/2,y,z-d/2),(x+w/2,y+h,z+d/2),m)

    def tilt(self,m,x,y,z,w,h,d,rise,axis=0):
        start=len(self.prims['domo'][0])
        self.part(m,x,y,z,w,h,d)
        pts,ns=self.prims['domo'][:2]
        k=rise/(w if axis==0 else d)
        for i in range(start,len(pts)):
            a,b,c=pts[i]
            pts[i]=(a,b+k*(pts[i][axis]-(x if axis==0 else z)),c)
            n=list(ns[i])
            n[axis]-=k*n[1]
            length=sum(t*t for t in n)**.5
            ns[i]=tuple(t/length for t in n)


def build(n,style):
    width,length,height=style[:3]
    half=width/2
    end=length/2-.17
    side=n<=4
    left=-.45 if side else -.64
    right=half-.16
    w=right-left
    mid=(right+left)/2
    home=Home(style)
    b=home.part
    # Enclosed ventilated undercroft. One continuous walking plane at the HOME marker.
    b('base',mid,0,0,w-.11,.735,2*end-.12)
    for section in range(5):
        b('plank',mid,.735,(section-2)*2*end/5,w,.115,2*end/5)
    for s,x in [(-1,left),(1,right)]:
        windows=[(-5.28,1.54),(-2.36,1.38),(3.12,1.55),(5.68,1.6)] if s<0 else [(-5.65,1.5),(-1.85,1.46),(2.3,1.44),(5.7,1.65)]
        openings=[(z-d/2,z+d/2,1.86,2.91) for z,d in windows]
        if s<0:
            openings.append((-.12,1.24,.85,3.13))
        wall_with_openings(home,'z',x,(-end,end),3.45,.10,openings,'lap','plaster',s,.85)
        for z,d in windows:
            for sign in (-1,1):
                b('cream',x+s*.03,1.795,z+sign*(d/2+.033),.075,1.19,.066)
                if s<0 and (n in (1,3,5) or abs(z)>5):
                    b('shutter',x+s*.04,1.835,z+sign*(d/2+.193),.055,1.105,.204)
            b('trim',x+s*.049,1.783,z,.134,.078,d+.224)
            b('cream',x+s*.03,2.91,z,.086,.082,d+.161)
            b('cream',x,2.66,z,.044,.04,d)
            b('cream',x,2.7,z,.044,.21,.051)
        for a,bound in ([(-end,-.12),(1.24,end)] if s<0 else [(-end,end)]):
            b('trim',x+s*.023,.846,(a+bound)/2,.071,.176,bound-a)
        if s>0:
            b('trim',x+s*.021,1.491,0,.055,.122,2*end)
        b('trim',x+s*.021,3.243,0,.068,.177,2*end)
        for z in [-5,-2.2,3.4,6]:
            b('iron',x-s*.05,.254,z,.037,.223,.63)
            for j in range(3):
                b('silver',x-s*.023,.283+j*.056,z,.03,.022,.55)
    # End picture windows look down the lane.
    for s in (-1,1):
        z=end*s
        wall_with_openings(home,'x',z,(left+.10,right-.10),3.45,.105,
                           [(mid-1,mid+1,1.89,2.97)],'lap','plaster',s,.85)
        for t in (-1,1):
            b('cream',mid+t*1.045,1.815,z+s*.04,.09,1.245,.088)
            b('cream',mid+t*.49,1.89,z,.045,1.08,.06)
            b('trim',mid+t*(w/2-.042),.78,z,.136,2.67,.13)
        b('trim',mid,1.79,z+s*.042,2.29,.1,.147)
        b('cream',mid,2.97,z+s*.048,2.225,.104,.101)
        b('cream',mid,2.69,z,2,.044,.06)
        b('trim',mid,.857,z+s*.03,w,.157,.072)
        b('trim',mid,1.457,z+s*.03,w,.16,.075)
        b('gold',mid,1.646,z+s*.03,w,.039,.075)
    # Shallow double pitched roof with a ridge, soffit and bargeboards.
    b('cream',mid,3.45,0,w+.205,.11,length-.078)
    span=(w+.32)/2
    rise=.36 if n in (3,4,5) else .2
    for s in (-1,1):
        x=mid+s*span/2
        home.tilt('roof',x,3.48,0,span,.116,length,-s*rise)
        for t in (-1,1):
            home.tilt('trim',x,3.38,t*(length/2-.05),span,.162,.078,-s*rise)
    b('iron',mid,3.52+rise/2,0,.095,.109,length)
    if rise>.21:
        b('cream',mid,3.56,0,span+.92,.107,length-.084)
    # Chimney and analogue television aerial.
    b('silver',mid+.74,3.41,-3.05,.227,.795,.227)
    b('iron',mid+.74,4.18,-3.05,.31,.084,.31)
    b('iron',mid-.355,3.46,4.52,.046,height-3.46,.046)
    b('silver',mid-.355,height-.238,4.52,.038,.037,1.203)
    for i in range(5):
        b('silver',mid-.355,height-.203,4.02+i*.25,1.16-i*.145,.027,.025)
    # Real open doorway, no hidden door or collision cutout.
    for z in (-.17,1.29):
        b('trim',left,.85,z,.21,2.345,.10)
    b('trim',left,3.13,.56,.22,.092,1.56)
    b('iron',left-.09,2.635,-.44,.161,.277,.19)
    b('gold',left-.18,2.66,-.44,.083,.203,.143)
    porch(home,n,left,half)
    rooms(home,n,left,right,mid,w)
    (OUT/f'trailer_{n:02}.glb').write_bytes(home.glb(f'Ruldomo {n}'))


def porch(home,n,left,half):
    b=home.part
    side=n<=4
    edge=-half if side else -half+1.19
    far=[0,-.91,-2.5,-3.85,-2.15,-.296,-.296][n]
    near=1.49 if side else 1.416
    mid=(edge+left)/2
    z=(near+far)/2
    b('plank',mid,.712,z,left-edge,.138,near-far)
    for u in (edge+.12,left-.15):
        for v in (far+.12,near-.12):
            b('dark',u,0,v,.153,.713,.153)
    # Five even 170 mm rises including the landing.
    for i in range(4):
        h=(4-i)*.17
        if side:
            b('wood',-1.5,0,near+.16+i*.32,1.52,h,.32)
            b('cream',-1.5,h-.043,near+.31+i*.32,1.52,.043,.042)
        else:
            b('wood',edge-(i+.5)*.2975,0,.56,.2975,h,1.574)
            b('cream',edge-(i+1)*.2975+.015,h-.043,.56,.03,.043,1.574)
    if side:
        for x in [-2.237,-.763]:
            for i in (0,3):
                b('trim',x,(4-i)*.17,near+.12+i*.32,.083,.85,.083)
            home.tilt('cream',x,1.24,near+.6,.104,.071,1.26,-.67,2)
    else:
        for v in (-.182,1.302):
            for i in (0,3):
                b('trim',edge-.135-i*.2975,(4-i)*.17,v,.087,.864,.087)
            home.tilt('cream',edge-.582,1.25,v,1.165,.074,.106,.666)
    # A clear porch lane between the stair run and the door.
    if side:
        for v in ([z] if n in (1,4) else [far+.09,z,near-.09]):
            b('trim',edge+.104,.85,v,.116,.91,.116)
        for y in (.99,1.697):
            b('cream',edge+.104,y,z,.142,.074,near-far)
        count=int((near-far)/.245)
        for i in range(count):
            b('trim',edge+.106,1.064,far+(i+.5)*(near-far)/count,.048,.634,.059)
        b('cream',mid,1.697,far+.09,left-edge,.078,.096)
        b('trim',left-.12,.85,far+.09,.096,.847,.096)
    if n in (1,4,6):
        for v in (far+.084,near-.084):
            b('trim',edge+.105,.85,v,.131,2.302,.131)
            b('gold',edge+.105,2.80,v,.148,.076,.148)
        home.tilt('roof',mid,3.131,z,left-edge,.105,near-far+.12,.24)
        b('cream',edge+.071,2.907,z,.142,.131,near-far+.12)
    else:
        home.tilt('trim',left-.38,3.178,.56,.76,.094,1.85,.161)
    if n in (2,3,4):
        b('wood',mid,1.007,far+.445,1.29,.26,.488)
        for i in (-1,1):
            b('dark',mid+i*.493,.85,far+.445,.094,.166,.434)
        b('trim',mid,1.267,far+.265,1.29,.337,.089)


def rooms(home,n,left,right,mid,w):
    b=home.part
    # Quiet end. Open passage to the bedroom on the window side.
    b('plaster',right-(w-1.33)/2,.85,-3.84,w-1.33,2.6,.122)
    b('trim',left+1.33,.85,-3.84,.092,2.6,.153)
    b('wood',mid,.85,-6.035,1.53,.326,2.096)
    b('porcelain',mid,1.176,-6.035,1.52,.173,2.084)
    b('cloth',mid,1.349,-5.695,1.526,.06,1.415)
    for s in (-1,1):
        b('cream',mid+s*.36,1.349,-6.764,.595,.132,.342)
    # Kitchen and dining nook along the far wall, clear of the loot spawn.
    b('trim',right-.438,.85,-1.64,.617,.793,3.325)
    b('cream',right-.455,1.643,-1.64,.67,.077,3.39)
    for k in range(5):
        v=-3+k*.665
        b('wood',right-.758,.95,v,.04,.648,.627)
        b('gold',right-.802,1.477,v,.071,.044,.19)
    b('iron',right-.461,1.72,-2.97,.522,.02,.61)
    for v in (-3.12,-2.82):
        for x in (right-.58,right-.341):
            b('silver',x,1.74,v,.162,.014,.17)
            b('iron',x,1.754,v,.11,.009,.12)
    b('iron',right-.792,1.032,-2.99,.035,.398,.483)
    b('silver',right-.837,1.398,-2.99,.082,.041,.491)
    b('silver',right-.455,1.72,-1.74,.456,.027,.779)
    b('iron',right-.226,1.74,-1.74,.054,.265,.05)
    b('iron',right-.312,1.96,-1.74,.201,.05,.05)
    b('porcelain',right-.485,.85,.526,.705,1.831,.786)
    b('silver',right-.855,1.51,.251,.052,.455,.038)
    b('wood',right-.684,1.525,2.274,1.03,.084,1.38)
    for a in (-.38,.38):
        for v in (1.72,2.83):
            b('dark',right-.684+a,.85,v,.084,.675,.084)
    for v in (1.42,3.14):
        b('trim',right-.702,.85,v,.271,.39,.262)
        b('wood',right-.702,1.24,v,.409,.086,.395)
    b('wool',left+.56,.85,.56,.87,.011,1.145)
    # Lounge with low sofa, woven rug and radio cabinet.
    b('wool',mid,.85,5.309,1.268,.016,2.853)
    b('cloth',right-.598,.85,5.34,.899,.438,2.534)
    b('trim',right-.289,1.288,5.34,.278,.488,2.534)
    for v in (4.17,6.51):
        b('trim',right-.59,1.288,v,.91,.204,.194)
    for v in (4.521,6.179):
        b('cream',right-.543,1.288,v,.205,.343,.453)
    b('wood',left+.349,.85,5.354,.455,.624,1.611)
    b('dark',left+.36,1.474,5.354,.388,.38,.717)
    b('gold',left+.56,1.673,5.354,.031,.108,.55)


if __name__=='__main__':
    OUT.mkdir(parents=True,exist_ok=True)
    for number,style in enumerate(STYLES,1):
        build(number,style)
