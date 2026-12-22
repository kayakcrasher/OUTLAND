"""Rebuild the Verda market street kit. Requires Pillow."""
from pathlib import Path
import csv
from PIL import Image,ImageDraw,ImageFont
from generate_city_kit import Builder,Canvas,brick,flat,checker


root=Path(__file__).resolve().parents[1]
out=root/'assets/arcade'
shops=['bakery','books','repair']
names=['PANEJO','LIBROJ','RIPARO']
colors=[(39,91,78),(119,43,50),(35,67,95)]
palette={'ivory':(236,214,169),'glass':(53,78,85),'night':(29,42,53),'brass':(201,149,69),
         'shadow':(63,48,46),'white':(249,233,194),'leaf':(58,93,48),'clay':(154,63,39),
         'iron':(35,42,48),'wood':(116,74,48),'moss':(85,124,93),'bread':(227,157,65)}
def make(i,parts,name):
    b=Builder()
    for key,c in {**palette,'paint':colors[i],'render':[(207,168,118),(157,178,164),(208,152,115)][i]}.items():
        b.material(key,flat(c,6),1,1)
    b.material('brick',brick((139,71,53),(177,130,97)),1.8,1.35)
    b.material('tile',checker((169,142,111),(230,214,180)),2,2)
    def box(x,y,z,w,h,d,m):
        b.solid((x-w/2,y,z-d/2),(x+w/2,y+h,z+d/2),m)
    def lettering(text,x,y,z,w,h):
        img=Image.new('RGB',(512,96),colors[i])
        draw=ImageDraw.Draw(img)
        f=ImageFont.truetype(str(root/'assets/fonts/DejaVuSans-Bold.ttf'),61)
        draw.text((256,46),' '.join(text),font=f,anchor='mm',fill=palette['white'])
        for a in (20,492):draw.polygon([(a,34),(a+12,48),(a,62),(a-12,48)],fill=palette['brass'])
        t=Canvas(512,96);t.px=list(img.getdata())
        b.material('type',t,w,h)
        b.quad('type',[(x+w/2,y,z),(x-w/2,y,z),(x-w/2,y+h,z),(x+w/2,y+h,z)],(0,0,-1),((0,0),(1,y+h)))
        b.prims['type'][2][:]=[(0,1),(1,1),(1,0),(0,0)]
    y=0
    for part in parts:
        if part=='shop':
            box(0,0,0,7.98,.12,8,'tile')
            box(0,3.48,0,7.98,.12,8,'shadow')
            for s in (-1,1):box(s*3.9,.12,0,.18,3.36,8,'brick')
            box(0,.12,3.9,7.64,3.36,.2,'render')
            # Front at -3.25. Symmetric bounds keep the snap origin at the centre.
            box(-.95,.12,-3.25,5.7,.55,.23,'paint')
            box(-.95,.67,-3.23,5.7,1.65,.09,'glass')
            for x in (-3.72,-2.33,-.95,.43,1.83,3.7):
                box(x,.12,-3.36,.14,2.55,.19,'paint')
                box(x,.11,-3.4,.23,.26,.24,'brass')
            box(-.95,.62,-3.4,5.65,.09,.32,'ivory')
            box(0,2.32,-3.3,7.65,1.16,.26,'paint')
            for h in (2.37,3.27):box(0,h,-3.46,7.72,.05,.09,'brass')
            lettering(names[i],-.93,2.65,-3.45,4.5,.58)
            for j in range(14):
                x=-3.66+(j+.5)*.39
                m='white' if j%2 else 'paint'
                box(x,2.32,-3.68,.389,.095,.62,m)
                box(x,2.16,-3.96,.389,.2,.08,m)
            for x in (-3.04,-1.64,-.26,1.13):
                box(x,1.92,-3.31,1.26,.055,.08,'ivory')
                box(x,2,-3.32,.095,.3,.08,'brass')
            box(2.74,2.54,-3.61,.54,.11,.37,'iron')
            box(2.74,2.4,-3.61,.4,.14,.27,'white')
            # Counter, rear wall stock and display.
            box(-1,.12,1.58,4.9,.9,.74,'paint')
            box(-1,1.02,1.58,5.04,.1,.86,'wood')
            box(.8,1.12,1.58,.62,.34,.45,'iron')
            for h in (.48,1.14,1.8):
                box(-1.22 if i==2 else -.9,h,3.42,4.96 if i==2 else 5.6,.09,.62,'wood')
                for k in range(16 if i==2 else 18):
                    x=-3.48+k*.3
                    if i==0:b.ring('bread',x,3.4,.15,.09,h+.1,h+.29,8,top_cap=True)
                    else:box(x,h+.09,3.43,.26,.26+.05*((k*7)%5),.34,['paint','clay','brass','moss'][k%4])
            # Street-specific counter details and wall fittings.
            if i==0:
                for x in (-2.95,-2.3,-1.65,-1):
                    box(x,1.12,1.52,.59,.045,.55,'shadow')
                    for z in (1.4,1.63):
                        b.ring('bread',x,z,.14,.08,1.16,1.29,8,top_cap=True)
                for x in (-3.27,-.72):
                    box(x,1.12,1.21,.045,.48,.045,'brass')
                box(-2,1.6,1.38,2.65,.04,.46,'brass')
            elif i==1:
                for x in (-2.78,-1.91,-.95):
                    for k in range(4):
                        box(x+.025*k,1.12+.082*k,1.53,.55,.08,.43,['paint','moss','clay','iron'][k])
                        box(x+.025*k,1.14+.082*k,1.305,.51,.04,.025,'white')
            else:
                box(2.58,1.05,3.74,2.25,1.51,.08,'iron')
                for k in range(6):
                    x=1.74+k*.33
                    box(x,1.61,3.62,.055,.69,.07,'ivory')
                    box(x,1.45,3.61,.108,.26,.095,'clay' if k%2 else 'brass')
                    box(x,2.27,3.61,.19,.095,.085,'ivory')
                box(2.62,.12,3.33,2.17,.9,.72,'paint')
                box(2.62,1.02,3.33,2.28,.082,.82,'wood')
                for x in (-2.75,-1.8,-.85):
                    box(x,1.12,1.6,.78,.46,.36,'shadow')
                    box(x-.13,1.19,1.4,.43,.29,.06,'glass')
                    for u in (.16,.28):box(x+u,1.22,1.38,.09,.08,.07,'brass')
            for x in (-2.4,0,2.4):
                box(x,2.8,0,.045,.68,.045,'iron')
                b.ring('brass',x,0,.31,.09,2.68,2.86,10,top_cap=True)
                box(x,2.6,0,.19,.08,.19,'white')
            y+=3.6
        if part=='flat':
            wall='brick' if i==0 else 'render'
            box(0,y,0,7.98,3.2,7.6,wall)
            for h,m in ((0,'shadow'),(.13,'ivory'),(3.03,'ivory')):
                box(0,y+h,0,7.99,.145,8,m)
            for x in (-2.55,0,2.55):
                box(x,y+.65,-3.85,1.65,2,.11,'ivory')
                box(x,y+.77,-3.92,1.4,1.75,.055,'night')
                for s in (-1,1):
                    box(x+s*.335,y+.82,-3.955,.6,1.59,.03,'glass')
                    box(x+s*.335,y+1.98,-3.975,.61,.055,.025,'ivory')
                    box(x+s*.94,y+.74,-3.88,.22,1.82,.09,'paint')
                box(x,y+.57,-3.89,1.9,.15,.22,'white')
                box(x,y+2.64,-3.9,1.97,.14,.19,'white')
                if i!=2:
                    box(x,y+.73,-3.96,1.27,.21,.08,'clay')
                    for j in range(7):box(x-.54+j*.18,y+.94,-3.95,.17,.11+.06*(j%3),.09,'leaf')
            y+=3.2
        if part=='roof':
            box(0,y,0,7.99,.2,8,'shadow')
            # Slates run continuously from ridge to eave. Close both gables.
            for side in (-1,1):
                u=3.98*side
                for j in range(12):
                    z0,z1=u*j/12,u*(j+1)/12
                    h0,h1=y+1.94-j*.145,y+1.94-(j+1)*.145
                    b.quad('clay' if i==0 else 'glass',
                           [(-u,h0,z0),(-u,h1,z1),(u,h1,z1),(u,h0,z0)],
                           (0,.916,.4*side),((0,0),(2,0)))
                    box(0,h1-.02,z1,7.96,.035,.04,'wood' if i==0 else 'iron')
                b.quad('render',[(u,y+.2,-u),(u,y+1.94,0),(u,y+1.94,0),(u,y+.2,u)],
                       (side,0,0),((2,0),(1,y+2)))
            box(0,y+1.92,0,7.98,.14,.3,'iron')
            box(2.6,y+.6,.85,.76,1.9,.69,'brick')
            box(2.6,y+2.5,.85,.92,.16,.84,'ivory')
            for x in (2.4,2.8):b.ring('clay',x,.85,.14,.116,y+2.66,y+2.96,8)
            y+=2.96
    (out/(name+'.glb')).write_bytes(b.glb(name))

for i,name in enumerate(shops):
    make(i,['shop'],name)
    make(i,['flat'],'flat_'+name)
    make(i,['shop','flat']+(['flat'] if i==1 else [])+['roof'],'row_'+name)
make(0,['roof'],'roof_red')
make(1,['roof'],'roof_slate')
def rows(p):
    with p.open() as f:return list(csv.DictReader(f,delimiter='\t'))
textures={r['id']:r['texture'] for r in rows(root/'assets/verda/characters/character_manifest.tsv')}
for r in rows(out/'residents.tsv'):
    im=Image.open(root/textures[r['body']])
    new=im.convert("RGBA")
    dye=bytes.fromhex(r['tint'][1:])
    for y in range(512):
        for x in range(512):
            red,g,blue,a=new.getpixel((x,y))
            if not a or max(red,g,blue)<42:continue
            color=dye
            if r['id']=='arcade_vera':
                # Only the grey knit panels. Preserve skin, denim, hair and boots.
                if max(red,g,blue)-min(red,g,blue)>26 or red<76:continue
                if not (x<114 and 145<y<304 or 302<x<435 and 255<y<398 or
                        x>385 and 30<y<116 or x>411 and 158<y<266):continue
                if y%24<5:color=(230,213,173)
                if x<114 and 246<y<256:color=(184,63,46)
                value=red/156
            elif r['id']=='arcade_ivan':
                if not (blue>red+10 and g>red+10 and red>50):continue
                if (x<171 and 95<x<111 or x>320 and 241<y<257):color=(236,218,160)
                value=g/163
            else:
                if not (red>blue+6 and red>g and red<140):continue
                u,v=x*.75,y*.75
                if not (u<86 and 20<v<99 or 144<u<221 and v<80 or
                        u>306 and v<82 or u<128 and 102<v<196 or
                        150<u<279 and 112<v<206 and not (u>241 and 141<v<168) or
                        304<u<366 and v>310):continue
                value=red/101
            new.putpixel((x,y),tuple(min(255,int(c*value)) for c in color)+(a,))
    new.save(out/('verdan_'+r['id']+'.png'))
