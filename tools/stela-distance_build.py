"""Build the full Stela Turo and its distant silhouette. No map or catalog writes."""
from pathlib import Path
from math import sin, cos, pi, hypot
from random import Random
import sys
from PIL import Image, ImageDraw, ImageFont
from generate_city_kit import Builder, Canvas, STELA_TIERS, stela_turo, limestone, chevrons

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'assets/stela-distance'
JADE, INK, GOLD, LIGHT = '#14695d', '#102f36', '#edaf50', '#ffdf89'
SWATCH = dict(jade=JADE, deep=INK, gold=GOLD, rim=LIGHT, copper='#a86430', roof='#69605a',
               stone='#e7d4b1', granite='#353236', patina='#459887', enamel='#094c42')


def star(d, x, y, radius):
    for i in range(32):
        a = i*pi/16
        d.line((x,y,x+radius*1.44*cos(a),y+radius*1.44*sin(a)), GOLD, 2)
    for r,c in [(1.1,GOLD),(1,INK),(.93,JADE)]:
        q=radius*r
        d.ellipse((x-q,y-q,x+q,y+q),c)
    for r,c in [(.93,LIGHT),(.72,'#31a374')]:
        pts=[]
        for i in range(10):
            a=i*pi/5
            size=radius*r*(.44 if i%2 else 1)
            pts.append((x+sin(a)*size,y-cos(a)*size))
        d.polygon(pts,c)


def texture(far):
    n=256 if far else 512
    img=Image.new('RGB',(n,n),INK)
    d=ImageDraw.Draw(img)
    uv={}
    for i,(name,c) in enumerate(SWATCH.items()):
        y=2+24*i
        d.rectangle((230,y,254,y+22),c)
        uv[name]=(238,y+8,246,y+14)
    rng=Random(112)
    # Full elevations for the remote model, one window for each opening in the city kit.
    for j,(first,end,hw,hd) in enumerate(STELA_TIERS):
        for side,half in enumerate((hw,hd)):
            x=4+side*126
            y=[4,156,216][j]
            bays=round((2*half-(.7 if side else 0))/2.5)
            w,h=10*bays,(end-first)*13
            uv[f'face{j}{side}']=(x,y,x+w,y+h)
            d.rectangle((x-3,y-3,x+w+2,y+h+2),'#e5d3b1')
            for col in range(bays):
                u=x+col*10
                for floor in range(first,end):
                    v=y+(end-floor-1)*13
                    d.rectangle((u+3,v,u+7,v+12),JADE)
                    d.line((u+2,v,u+5,v+2,u+7,v),GOLD)
                    d.rectangle((u+3,v+2,u+7,v+8),INK)
                    d.rectangle((u+3,v+3,u+7,v+8),rng.choice(['#655c4b','#807363','#444240','#545452']))
                    d.line((u+3,v+9,u+7,v+9),GOLD)
                    d.line((u+1,v,u+1,v+12),'#d7be93')
                    d.line((u+9,v,u+9,v+12),'#fff2ca')
            if first==0:
                d.rectangle((x,y+h-3,x+w,y+h),'#434042')
                if not side:
                    d.rectangle((x+w//2-12,y+h-13,x+w//2+12,y+h),INK,GOLD)
    if far:
        uv['medal']=(90,211,126,247)
        star(d,108,229,13)
    if not far:
        font=lambda k: ImageFont.truetype(str(ROOT/'assets/fonts/DejaVuSans-Bold.ttf'),k)
        uv['lift']=(267,6,505,300)
        d.rectangle((268,5,505,301),GOLD)
        for u in (272,387):
            for k in range(112):
                v=int(35+17*sin(k*.09)+10*sin(k*.21))
                d.line((u+k,10,u+k,298),(v+9,v+21,v+16))
            for j in (6,11,18):
                d.rectangle((u+j,17+j,u+112-j,289-j),outline=GOLD if j!=11 else JADE,width=2)
            for x in (u+37,u+56,u+75):
                d.line((x,55,x,256),GOLD,2)
        star(d,386,143,45)
        d.line((386,6,386,299),INK,4)
        uv['medal']=(5,274,237,506)
        d.rectangle((4,273,238,507),INK,GOLD,5)
        star(d,121,390,78)
        for offset in (0,58):
            name='title' if not offset else 'label'
            uv[name]=(257,308+offset,507,356+offset)
            d.rectangle((256,307+offset,508,357+offset),INK,GOLD,2)
            d.text((382,330+offset),'STELA TURO' if not offset else 'LIFTO',
                   font=font(32),anchor='mm',fill=LIGHT)
        for i in range(17):
            u,v=263+(i%9)*27,430+i//9*36
            d.rectangle((u,v,u+24,v+32),INK)
            d.text((u+12,v+15),str(i+1),font=font(18),anchor='mm',fill=LIGHT)
            uv['n'+str(i)]=(u,v,u+24,v+32)
    result=Canvas(n,n)
    result.px=list(img.get_flattened_data() if hasattr(img,'get_flattened_data') else img.getdata())
    return result,{k:tuple(x/n for x in rect) for k,rect in uv.items()}


class Trim(Builder):
    def __init__(self,far):
        super().__init__()
        tex,self.uv=texture(far)
        self.material('verdigris',tex)

    def quad(self,key,points,normal,axes):
        l,t,r,b=self.uv[key]
        self.raw('verdigris',points,normal,[(l,b),(r,b),(r,t),(l,t)])

    def block(self,key,x0,x1,y0,y1,z0,z1):
        self.solid((x0,y0,z0),(x1,y1,z1),key)

    def front(self,key,x0,x1,y0,y1,z):
        self.box((x0,y0,z),(x1,y1,z),{'-z':key})


def add_lift(b):
    # Clear of both stairs, the upper-floor dining chairs, rug and kitchen counter.
    for i in range(17):
        y=.25+3.6*i
        b.block('deep',-.96,1.26,y,y+3.35,-3.03,-1.02)
        b.front('lift',-.65,.95,y,y+2.39,-3.055)
        for x in (-.76,1.06):
            b.block('gold',x-.07,x+.07,y,y+2.56,-3.12,-3.02)
            b.front('jade',x-.035,x+.035,y+.15,y+2.45,-3.125)
        b.block('rim',-.88,1.18,y+2.41,y+2.56,-3.16,-3.02)
        b.front('label',-.54,.84,y+2.67,y+2.97,-3.052)
        b.front('n'+str(i),-.015,.315,y+1.88,y+2.30,-3.072)
        b.block('gold',1.14,1.24,y+1.07,y+1.32,-3.11,-3.03)
        b.block('rim',1.16,1.22,y+1.16,y+1.23,-3.14,-3.11)


def decorate(b,far):
    for j,(first,end,w,d) in enumerate(STELA_TIERS):
        y,top=first*3.6,end*3.6
        if far:
            a,c=f'face{j}0',f'face{j}1'
            b.box((-w,y,-d),(w,top,d),{'-z':a,'+z':a,'+x':c,'-x':c})
            b.block('stone',-w,w,top,top+1.1,-d,d)
        # Fluted corner piers and green enamel bands around each terrace.
        for s in (-1,1):
            for key,p,lo,hi in [('jade',.24,.39,.91),('gold',.26,.91,1.09)]:
                b.block(key,-w,w,top+lo,top+hi,*sorted((s*d,s*(d+p))))
                b.block(key,*sorted((s*w,s*(w+p))),top+lo,top+hi,-d,d)
        for s in (-1,1):
            for f in (-1,1):
                x,z=s*w,f*d
                b.block('jade',x-.295,x+.295,y,top+1.75,z-.29,z+.29)
                b.block('rim',x-.29,x+.29,top+1.75,top+2.07,z-.28,z+.28)
                if not far:
                    b.block('gold',x-.105,x+.105,y+.1,top+1.8,*sorted((z+f*.27,z+f*.34)))
            if not far:
                bays=round(w*2/2.5)
                for k in range(1,bays):
                    x=-w+2*w*k/bays
                    b.block('gold',x-.07,x+.07,max(5.8,y),top+1.1,*sorted((s*(d+.22),s*(d+.27))))
    for s in (-1,1):
        b.block('deep',-4.52,4.52,3.78,4.34,*sorted((s*12,s*14.56)))
        b.block('gold',-4.58,4.58,4.32,4.48,*sorted((s*12,s*14.6)))
        if not far:
            # The game's Signage system already names the building.
            for x in (-3.6,-2.4,-1.2,0,1.2,2.4,3.6):
                b.box((x-.26,3.79,s*14.58),(x+.26,4.31,s*14.58),{'-z' if s<0 else '+z':'medal'})
            for x in (-3.93,3.93):
                b.block('jade',x-.28,x+.28,0,4,*sorted((s*12,s*12.55)))
                b.block('rim',x-.15,x+.15,.4,3.54,*sorted((s*12.55,s*12.65)))
    # The original off-centre spire sits at local z=4. The front face carries the star.
    y=61.2
    for w,z0,z1,h in ((6.5,.5,7.6,6),(4.5,1.5,6.6,5),(2.8,2.4,5.6,4.5)):
        b.block('jade',-w,w,y,y+h,z0-.06,z1+.06)
        b.block('rim',-w-.12,w+.12,y+h-.31,y+h+.02,z0-.15,z1+.15)
        for k in range(5):
            x=(k-2)*w*.4
            b.block('gold',x-.15,x+.15,y+.12,y+h+.43,z0-.32,z0)
        for s in (-1,1):
            x=s*(w+.25)
            b.block('patina',x-.31,x+.31,y,y+h+.67,z0,z1)
            b.block('gold',x-.32,x+.32,y+h+.67,y+h+.94,z0,z1)
            # Gold fan inlays on the narrow sides catch the sun from the cross streets.
            for k in (-1,0,1):
                mid=(z0+z1)/2+k*(z1-z0)*.28
                x=s*(w+.59)
                b.box((x,y+.32+abs(k)*.8,mid-.10),(x,y+h+.51,mid+.10),
                      {'+x' if s>0 else '-x':'gold'})
        for k in (-2,-1,0,1,2):
            x=k*w*.4
            b.box((x-.15,y+.17,z1+.075),(x+.15,y+h-.28,z1+.075),{'+z':'rim'})
        y+=h
    b.block('deep',-2.7,2.7,61.7,67.1,7.6,7.79)
    b.box((-2.7,61.7,7.81),(2.7,67.1,7.81),{'+z':'medal'})
    b.block('deep',-2.7,2.7,61.7,67.1,-.08,.5)
    b.front('medal',-2.7,2.7,61.7,67.1,-.1)
    b.block('gold',-1.28,1.28,y,y+.6,2.72,5.28)
    for i in range(8):
        def tip(k,r,h):
            return (r*sin(k*pi/4),h,4+r*cos(k*pi/4))
        a=(i+.5)*pi/4
        n=(sin(a),.086,cos(a))
        b.quad('rim' if i%2 else 'gold',[tip(i,.9,y),tip(i+1,.9,y),tip(i+1,.08,86.2),tip(i,.08,86.2)],
               tuple(v/hypot(*n) for v in n),None)


def detail():
    base=stela_turo()
    trim=Trim(False)
    add_lift(trim)
    decorate(trim,False)
    # Retain the original openings, floor holes, landings, furniture and stair treads.
    # Group the small fittings in a second palette. Preserve tiled finishes separately.
    colors=dict(granite='#423b41',gold='#efbc63',sill='#c18a46',plaster='#ac9983',
                partition='#eee0c7',frame='#293438',wood='#9e6740',velvet='#186464',
                linen='#ece6dc',black='#19191c',white='#f8f5eb',rug='#982d28',
                stair_iron='#2c4945',stair_oak='#996534',stair_edge='#efbb62',roof='#807669')
    palette=Canvas(128,128)
    coords={}
    for i,(key,color) in enumerate(colors.items()):
        x,y=i%4*32,i//4*32
        palette.rect(x,y,x+32,y+32,tuple(bytes.fromhex(color[1:])),3)
        coords[key]=[((x+j)/128,(y+k)/128) for j,k in ((6,26),(26,26),(26,6),(6,6))]
    trim.material('fittings',palette)
    trim.material('rails',palette)
    trim.material('limestone',limestone((241,223,188)))
    trim.material('bronze',chevrons((16,76,68),(212,161,70)))
    for key in ('terrazzo','marble'):
        trim.material(key,base.materials[key][0])
    for key,(pts,normals,uv,idx) in base.prims.items():
        assert len(pts)%4==0 and len(idx)*2==len(pts)*3
        for i in range(0,len(pts),4):
            p=pts[i:i+4]
            n=normals[i]
            # Correct the original front and rear sunburst fan winding.
            if key=="gold" and p[0]==p[1]:
                p=[p[0],p[1],p[3],p[2]]
            # Replace the crown, leaving the separate roof stair house alone.
            if key in ('stone_crown','gold') and min(v[1] for v in p)>=61.19 and max(abs(v[0]) for v in p)<7:
                continue
            # The old marquee would hide the centre of the new enamel medallions.
            if key=='bronze' and max(abs(v[2]) for v in p)>13:
                continue
            # The kit's stone piers and their gold caps share faces. Terminate the
            # stone just below the cap, including on the corner piers.
            if key in ('stone_a','stone_b','stone_c'):
                first,end,w,d=STELA_TIERS[ord(key[-1])-ord('a')]
                heights=(end*3.6+.9,end*3.6+1.6)
                if any(abs(v[1]-h)<.001 for v in p for h in heights):
                    if n[1]>.99:
                        continue
                    p=[(x,y-.25 if any(abs(y-h)<.001 for h in heights) else y,z) for x,y,z in p]
            if key=='stair_iron':
                # Widen spacing of intermediate 38 mm balusters only. Continuous handrails stay.
                ys=[v[1] for v in p]
                if round(max(ys)-min(ys),3) in (.87,.96):
                    centre=sum(v[2] for v in p)/4
                    k=round((centre+6.5)/.28-.5)
                    if k not in (0,3,6,9,12,15,17):
                        continue
            if key=='sill' and n[1]==0:
                # Keep only the horizontal surfaces and the outward face on each sill.
                widths=[max(v[j] for v in p)-min(v[j] for v in p) for j in (0,2)]
                if max(widths) > .25 and sum(p[0][j]*n[j] for j in (0,2))<0:
                    continue
            if key in colors:
                trim.raw('rails' if key.startswith('stair_') else 'fittings',p,n,coords[key])
            else:
                trim.raw('limestone' if key.startswith('stone_') else key,p,n,uv[i:i+4])
    return trim


def write(mesh,name):
    for material,(pts,normals,uv,idx) in mesh.prims.items():
        # Weld only exact position, normal, UV matches. Discard collapsed sunburst triangles.
        keys={}
        for v in zip(pts,normals,uv):
            keys.setdefault(v,len(keys))
        remap=[keys[v] for v in zip(pts,normals,uv)]
        triangles=[]
        for i in range(0,len(idx),3):
            face=[remap[j] for j in idx[i:i+3]]
            if len({pts[j] for j in idx[i:i+3]})==3:
                triangles.extend(face)
        mesh.prims[material]=(*map(list,zip(*keys)),triangles)
        print(material,len(keys),len(triangles)//3)
    blob=mesh.glb(name)
    dest=OUT/(name+'.glb')
    if '--check' in sys.argv:
        if dest.read_bytes()!=blob:
            raise SystemExit('Stale model '+name)
    else:
        dest.write_bytes(blob)


if __name__=='__main__':
    OUT.mkdir(parents=True,exist_ok=True)
    far=Trim(True)
    decorate(far,True)
    write(far,'stela_far')
    write(detail(),'stela_turo')
