"""Rebuild the twin-bay Mehanikejo using the Verda city kit and Pillow."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from generate_city_kit import (Builder,flat,Canvas,gravel_roof,stripes,wood,
                               wall_with_openings,MECH_BAYS,MECH_DOOR)
root=Path(__file__).resolve().parents[1]

def garage():
    b = Builder()
    b.material("render", flat((198, 190, 172), 4), 3, 3)
    b.material("red", flat((172, 32, 30), 3), 3, 1)
    b.material("plaster", flat((190, 188, 182), 3), 3, 3)
    b.material("floor", flat((110, 110, 106), 8), 3, 3)
    b.material("roof", gravel_roof(), 3, 3)
    b.material("steel", flat((126, 130, 136), 3), 2, 2)
    b.material("yellow", stripes((222, 182, 30), (30, 30, 30), 6, 217), 1, 1)
    b.material("tyre", flat((28, 28, 30), 2), 1, 1)
    b.material("wood", wood(), 2, 2)
    b.material("drum", flat((40, 90, 150), 3), 1, 1)
    w, d, h, t, slab = 9.0, 6.0, 5.0, .3, .1
    doors = [(c - MECH_DOOR / 2, c + MECH_DOOR / 2, 0, 4.0) for c in MECH_BAYS]
    front = doors + [(6.0, 7.2, slab, 2.4), (7.6, 8.6, 1.0, 2.4)]           # the office door and window
    wall_with_openings(b, 'x', -d, (-w, w), h, t, front, "render", "plaster", -1)
    wall_with_openings(b, 'x', d, (-w, w), h, t, [(-2.0, 0, 1.2, 2.6)], "render", "plaster", +1)
    wall_with_openings(b, 'z', -w, (-d + t, d - t), h, t, [(-1.0, 1.0, 1.4, 2.6)], "render", "plaster", -1)
    wall_with_openings(b, 'z', w, (-d + t, d - t), h, t, [], "render", "plaster", +1)
    # The office partition (x = 4.5) with a door into the workshop.
    wall_with_openings(b, 'z', 4.5, (-d + t, d - t), 3.2, .15, [(1.5, 2.5, slab, 2.3)], "plaster", "plaster", -1)
    b.box((-w + t, 0, -d + t), (w - t, slab, d - t), {'+y': "floor", '-y': "plaster"})
    b.box((-w, h - .25, -d), (w, h, d), {'+y': "roof", '-y': "plaster", '+x': "render", '-x': "render", '+z': "render", '-z': "render"})
    b.box((-w - .05, 4.1, -d - .15), (w + .05, 4.9, -d), {'-z': "red", '-y': "red", '+x': "red", '-x': "red"})
    # Yellow-and-black edges on the door jambs; a lift in each bay (two posts and arms).
    for lo, hi in [((c - MECH_DOOR / 2 - .12, 0, -d - .05), (c - MECH_DOOR / 2, 4.0, -d + t)) for c in MECH_BAYS] + \
                  [((c + MECH_DOOR / 2, 0, -d - .05), (c + MECH_DOOR / 2 + .12, 4.0, -d + t)) for c in MECH_BAYS]:
        b.solid(lo, hi, "yellow")
    for name,color in [('cream',(239,230,200)),('gold',(250,176,37)),('navy',(23,46,58)),
                       ('bright',(213,242,239)),('rust',(143,65,31)),('green',(36,108,92))]:
        b.material(name,flat(color,4),1,1)
    def box(x,y,z,w,h,depth,m):
        b.solid((x-w/2,y,z-depth/2),(x+w/2,y+h,z+depth/2),m)
    def label(text,x,y,z,w,h,bg=(24,47,59)):
        width=round(96*w/h)
        img=Image.new('RGB',(width,96),bg)
        font=ImageFont.truetype(str(root/'assets/fonts/DejaVuSans-Bold.ttf'),65)
        ImageDraw.Draw(img).text((width/2,44),text,font=font,anchor='mm',fill=(252,237,198))
        c=Canvas(width,96);c.px=list(img.getdata())
        b.material(text,c,w,h)
        b.quad(text,[(x+w/2,y,z),(x-w/2,y,z),(x-w/2,y+h,z),(x+w/2,y+h,z)],
               (0,0,-1),((0,0),(1,y+h)))
        b.prims[text][2][:]=[(0,1),(1,1),(1,0),(0,0)]
    for j,c in enumerate(MECH_BAYS):
        label(['02   AGORDO','01    SERVO'][j],c,4.16,-6.161,4.56,.67)
        box(c,.101,0,3.85,.012,9.8,'navy')
        for s in (-1,1):
            x=c+s*2.1
            box(x,.1,0,.38,3.62,.45,'red')
            box(x,.1,0,.52,.21,.7,'steel')
            box(x,1.5,-.24,.29,.56,.08,'navy')
            for k in range(3):box(x,1.59+k*.15,-.29,.12,.07,.03,['green','gold','red'][k])
            box(c+s*1.88,.114,0,.085,.008,9.7,'gold')
            for z in (-1.25,1.25):
                box(c+s*1.83,.2,z,.55,.13,.26,'gold')
            box(c+s*1.22,4.65,0,.22,.08,8.2,'bright')
            for z in (-4.7,4.7):box(c+s*1.5,.114,z,.78,.009,.09,'gold')
        box(c,3.98,0,4.5,.14,.5,'red')
        # Tool chest, spanners and vice.
        x=c-1.55
        box(x,.1,5.18,3.02,.93,.88,'navy')
        box(x,1.03,5.18,3.08,.09,.94,'wood')
        for s in (-1,1):
            for k in range(4):
                box(x+s*.74,.17+k*.21,4.716,1.4,.18,.05,'red')
                box(x+s*.74,.29+k*.21,4.68,.95,.028,.04,'steel')
        box(x,1.28,5.63,3,1.65,.1,'navy')
        for k in range(10):
            xx=x-1.22+k*.27
            box(xx,1.65+.04*k,5.54,.052,.9-.04*k,.08,'cream')
            box(xx,2.54,5.54,.15,.1,.08,'steel')
            box(xx,1.57+.04*k,5.54,.095,.22,.1,'gold')
        box(x,2.96,5.44,3.14,.075,.42,'bright')
        for k in range(3):
            box(x+.5+k*.27,1.12,5.1,.23,.35,.21,['red','drum','green'][k])
            box(x+.5+k*.27,1.47,5.1,.12,.06,.12,'tyre')
    # Tyre racks and oil drums, away from the two driving lines.
    for z in (-4,-2.8,2.8,4):
        for k in range(4):
            b.ring('tyre',-8.04,z,.48,.48,.1+k*.28,.36+k*.28,16,top_cap=True)
        b.ring('steel',-8.04,z,.26,.26,1.2,1.22,12,top_cap=True)
    for z in (3.6,4.58):
        b.ring('drum',3.8,z,.37,.37,.1,1.14,12,top_cap=True)
        for h in (.32,.85):b.ring('cream',3.8,z,.38,.38,h,h+.05,12)
    box(5.3,.1,-1,.6,.93,4,'navy')
    box(5.3,1.03,-1,.68,.07,4.08,'wood')
    box(5.32,1.1,.28,.48,.28,.53,'tyre')
    box(7.2,.1,3,2,.73,1,'wood')
    box(7.2,.83,3,.77,.52,.11,'navy')
    box(7.2,.86,2.93,.68,.43,.025,'bright')
    label('MEĤANIKEJO',6.54,4.16,-6.161,4.43,.67)
    return b

(root/'assets/workshop/mechanic_shop.glb').write_bytes(garage().glb('Mehanikejo'))
