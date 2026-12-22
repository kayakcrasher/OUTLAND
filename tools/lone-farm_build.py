#!/usr/bin/env python3
"""Generate only the original Lone Farm meshes. Standard library, metres, front -Z."""
import argparse
import math
from pathlib import Path
from random import Random

from generate_city_kit import Builder, Canvas, shade, wall_with_openings

OUT = Path(__file__).resolve().parents[1] / "assets" / "lone-farm"
COLORS = {
    'ivory': 'f3e9d4', 'pine': '28514c', 'ink': '242828', 'brass': 'cc8c46',
    'brick': '9c503f', 'plaster': 'e3d4b4', 'slate': '494849', 'light': 'ffda86',
    'oak': '875534', 'cedar': 'ac764a', 'steel': '839291', 'sill': 'c3b8a3',
    'red': '9d3828', 'blue': '446375', 'leaf': '57692e', 'rope': '66442a',
    'siding': 'dfdac5', 'shingles': '4b4950', 'glass': '27373c', 'floor': 'b38053',
    'stone': '938c7c', 'tin': '697d7c', 'roof': 'a5aeac', 'hay': 'd6a559',
}
# Each large tile represents this many metres. Split large quads at tile boundaries.
SCALE = {'siding': (4, 2), 'shingles': (3, 2), 'floor': (3, 2), 'tin': (2, 4),
         'roof': (2, 5), 'stone': (4, 2)}


def atlas(used, cottage):
    # Keep small props cheap. Only pack the swatches this model needs.
    palette = dict(COLORS)
    if cottage:
        palette.update(siding='89a6a0', pine='934331', shingles='5a403b')
    tiles = sorted(used, key=lambda k: (k not in SCALE, k))
    size = 512 if len(tiles) > 16 else 256 if len(tiles) > 4 else 128 if len(tiles) > 1 else 64
    c = Canvas(size, size)
    rects = {}
    for i, key in enumerate(tiles):
        x, y = i * 64 % size, i * 64 // size * 64
        base = tuple(bytes.fromhex(palette[key]))
        rng = Random(key)
        for v in range(64):
            for u in range(64):
                a, b = u - 2, v - 2
                noise = rng.randrange(-3, 4)
                if key == 'siding':
                    noise += [-31, -11, 0, 3, 14][b % 5]
                elif key in ('tin', 'roof'):
                    noise += [-34, 21, 5, 0, -2, 0][a % 6] + (b - 30) // 5
                elif key in ('stone', 'shingles', 'floor'):
                    w, h = {'stone': (15, 10), 'shingles': (10, 6), 'floor': (30, 5)}[key]
                    j = b // h
                    k = a + (j % 2) * (w // 2)
                    noise += (k // w * 17 + j * 19 + j * j * 7) % 23 - 11
                    noise += -29 if b % h == 0 or k % w == 0 else 7 if b % h == 1 else 0
                elif key == 'glass':
                    noise += (60-b)//3 + (12 if (a + b//2) % 55 < 11 else 0)
                    if b > 43 + int(4 * math.sin(a*.32)):
                        noise -= 13
                elif key in ('hay', 'oak', 'cedar'):
                    noise += int(8*math.sin(.8*b+math.sin(a*.17))) + rng.randrange(-6, 7)
                elif key == 'leaf':
                    noise += ((a//3*31 + b//3*17 + a//3*b//3*7) % 43) - 21 + rng.randrange(-8, 9)
                c.px[(y+v)*size+x+u] = shade(base, noise)
        rects[key] = ((x+2)/size, (y+2)/size, 60/size)
    return c, rects


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def cross(a, b):
    return tuple(a[(i+1)%3]*b[(i+2)%3] - a[(i+2)%3]*b[(i+1)%3] for i in range(3))


def unit(a):
    return tuple(x/math.hypot(*a) for x in a)


def mix(p, q, t):
    return tuple(a+(b-a)*t for a, b in zip(p, q))


class Piece(Builder):
    def __init__(self):
        super().__init__()
        self.faces = []

    def quad(self, mat, corners, normal, uv_axes):
        if normal[1] == 1 and mat == 'floor':
            corners = corners[3:] + corners[:3]
        self.face(mat, *corners)

    def face(self, mat, a, b, c, d=None):
        if d is None or mat not in SCALE:
            self.faces.append((mat, [a,b,c] if d is None else [a,b,c,d], 1, 1))
            return
        w, h = SCALE[mat]
        nu, nv = math.dist(a,b)/w, math.dist(a,d)/h
        for i in range(math.ceil(nu-1e-6)):
            for j in range(math.ceil(nv-1e-6)):
                u, v = min(1, nu-i), min(1, nv-j)
                pts = [mix(mix(a,b,s/nu), mix(d,c,s/nu), t/nv)
                       for s,t in ((i,j),(i+u,j),(i+u,j+v),(i,j+v))]
                self.faces.append((mat, pts, u, v))

    def beam(self, mat, start, end, width, depth=None):
        axis = unit(sub(end, start))
        up = (0,1,0) if abs(axis[1]) < .999 else (0,0,1)
        side = unit(cross(axis, up))
        top = cross(side, axis)
        def point(p, s, t):
            return tuple(p[i] + (s*width*side[i]+t*(depth or width)*top[i])*.5 for i in range(3))
        rings = [[point(p,s,t) for s,t in ((1,1),(-1,1),(-1,-1),(1,-1))] for p in (start,end)]
        self.face(mat,*rings[0])
        self.face(mat,*reversed(rings[1]))
        for i in range(4):
            self.face(mat,rings[0][i],rings[0][i-1],rings[1][i-1],rings[1][i])

    def slope(self, mat, x0, x1, z0, y0, z1, y1, thick=.14, edge='sill'):
        # A solid roof running along X. Keep the end cuts vertical.
        a,b,c,d = (x1,y0,z0),(x0,y0,z0),(x0,y1,z1),(x1,y1,z1)
        self.face(mat,a,b,c,d)
        low = [sub(p,(0,thick,0)) for p in (a,b,c,d)]
        self.face(edge,*reversed(low))
        for i,p in enumerate((a,b,c,d)):
            self.face(edge,low[i],p,(a,b,c,d)[i-1],low[i-1])

    def block(self, mat, x0,x1,y0,y1,z0,z1):
        assert x1>x0 and y1>y0 and z1>z0, (mat,x0,x1,y0,y1,z0,z1)
        self.solid((x0,y0,z0),(x1,y1,z1),mat)

    def export(self, name, cottage=False):
        canvas, rects = atlas({f[0] for f in self.faces}, cottage)
        self.material('farm', canvas)
        pos, normals, uv, indices = self.prims['farm'] = ([],[],[],[])
        for mat, pts, w, h in self.faces:
            a,b,c = pts[:3]
            n = unit(cross(sub(b,a), sub(c,a)))
            x,y,s = rects[mat]
            base = len(pos)
            for p,(u,v) in zip(pts,((0,h),(w,h),(w,0),(0,0))):
                pos.append(p)
                normals.append(n)
                uv.append((x+u*s,y+v*s))
            indices.extend(base+i for i in ([0,1,2,0,2,3] if len(pts)==4 else [0,1,2]))
        lo, hi = (tuple(map(fn,zip(*pos))) for fn in (min,max))
        assert abs(lo[1])<1e-6
        origin = ((lo[0]+hi[0])/2,0,(lo[2]+hi[2])/2)
        pos[:] = [sub(p,origin) for p in pos]
        print(name, 'size', *(round(v,3) for v in sub(hi,lo)), 'tris',len(indices)//3,
              'offset', *(round(-v,3) for v in origin))
        return self.glb(name)


def sash(m, cx, z, y, width, height, sign=-1, side=False, bars=2):
    def part(mat, l,r,b,t,d,e):
        span = sorted([z+d*sign,z+e*sign])
        if side:
            m.block(mat,*span,y+b,y+t,cx+l,cx+r)
        else:
            m.block(mat,cx+l,cx+r,y+b,y+t,*span)
    w = width*.5
    part('glass',-w,w,0,height,0,.04)
    for i in range(bars+1):
        p = -w + width*i/bars
        part('ivory' if i in (0,bars) else 'pine',p-.035,p+.035,0,height,.035,.105)
    part('pine',-w+.035,w-.035,.48*height,.48*height+.045,.041,.087)
    part('ivory',-w-.09,w+.09,-.075,0,-.02,.17)
    part('ivory',-w-.09,w+.09,height,height+.09,-.02,.13)


def awning(m, l,r,z,y):
    n = round((r-l)/.32)
    for i in range(n):
        a,b = l+(r-l)*i/n,l+(r-l)*(i+1)/n
        mat = 'pine' if i%2 else 'ivory'
        m.slope(mat,a,b,z-.84,y-.36,z,y,.048,mat)
        # Scalloped fabric valance. Separate the two faces for two-sided viewers.
        for s in (-1,1):
            front = z-.84 if s<0 else z-.826
            pts = [(a,y-.35,front),(a+.035,y-.466,front),
                   ((a+b)*.5,y-.502,front),(b-.035,y-.466,front),(b,y-.35,front)]
            if s < 0:
                pts.reverse()
            for k in range(1,4):
                m.face(mat,pts[0],pts[k],pts[k+1])
    for x in (l+.065,r-.065):
        m.beam('pine',(x,y-.82,z),(x,y-.37,z-.78),.04)


def home(cottage=False):
    m = Piece()
    box = m.block
    w = 5.35 if cottage else 7.6
    # Raised porch and two 16 cm risers plus threshold, both entrances.
    box('stone',-w,w,0,.41,-4.6,4.6)
    box('floor',-w,w,.41,.48,-4.6,4.6)
    for s in (-1,1):
        for i in range(2):
            z = s*(4.6+.2+i*.4)
            box('sill',-1.16,1.16,0,.32-i*.16,z-.2,z+.2)
        for x in (-w,w):
            box('ivory',x-.082,x+.082,.42,3.65,4.6*s-.08,4.6*s+.08)
        # Gable and corner boards.
        box('siding',s*w-.08,s*w+.08,.48,3.64,-4.6,4.6)
        for z in (-1.66,2.37):
            sash(m,z,s*(w-.08),1.37,1.62,1.48,-s,True)
        x = s*(w+.08)
        m.face('siding',(x,3.64,4.6*s),(x,3.64,-4.6*s),(x,7.55,0))
        sash(m,0,x,4.54,1.24,1.26,s,True)
        for z in (-1.66,2.37):
            sash(m,z,x,1.37,1.62,1.48,s,True)
        z = -3.01 if s < 0 else 4.6
        wall_with_openings(m,'x',z,(-w+.08,w-.08),3.64,.16,[(-.88,.88,.48,2.93)],
                           'siding','plaster',s,base=.48)
        for x0 in (-.91,.91):
            box('pine',x0-.05,x0+.05,.48,2.99,z-.19,z+.19)
        box('pine',-1,1,2.93,3.05,z-.19,z+.19)
        for x0 in (-w*.61,w*.61):
            sash(m,x0,z,1.33,1.78 if cottage else 2.3,1.5,s)
        # Screened porch with two banks of windows.
        l,r = sorted((s*1.02,s*(w-.07)))
        box('siding',l,r,.48,1.19,-4.6,-4.47)
        box('glass',l,r,1.19,3.44,-4.53,-4.48)
        box('pine',l,r,1.16,1.24,-4.68,-4.44)
        count = 3 if cottage else 4
        for i in range(count+1):
            x0 = l+(r-l)*i/count
            box('ivory' if i in (0,count) else 'ink',x0-.048,x0+.048,1.2,3.43,-4.61,-4.46)
        box('ivory',s*.982-.09,s*.982+.09,.48,3.51,-4.65,-4.44)
        awning(m,l,r,-4.615,3.28)
    box('ivory',-w,w,3.41,3.64,-4.62,-4.43)
    box('plaster',-w+.08,w-.08,3.54,3.64,-4.5,4.5)
    # Roof and shed dormer. The attic is sealed above the ceiling.
    eave = w+.42
    m.slope('shingles',-eave,eave,-5.1,3.365,0,7.7,.16,'slate')
    m.slope('shingles',-eave,eave,0,7.7,5.1,3.365,.16,'slate')
    box('ink',-eave,eave,7.64,7.745,-.09,.09)
    for s in (-1,1):
        box('ivory',-eave,eave,3.185,3.36,s*5.1-.045,s*5.1+.045)
    d = 2.02 if cottage else 3.06
    box('siding',-d,d,4.95,6.75,-3.03,-1.10)
    for s in (-1,1):
        pts = [(d*s,6.75,-3.03),(d*s,7.32,-.40),(d*s,6.75,-.4)]
        m.face('ivory',*(pts if s>0 else reversed(pts)))
    m.slope('shingles',-d-.22,d+.22,-3.33,6.84,-.28,7.45,.15,'slate')
    sash(m,0,-3.03,5.36,2*d-.61,1.15,-1,False,3 if cottage else 5)
    # Small chimney with corbelled crown.
    x = w-1.58
    box('brick',x-.33,x+.33,5.42,7.96,.72,1.37)
    for h in (7.66,7.88):
        box('brick',x-.4,x+.4,h,h+.09,.66,1.43)
    box('sill',x-.43,x+.43,7.97,8.08,.63,1.46)
    box('ink',x-.22,x+.22,8.08,8.24,.83,1.26)
    # Central entry canopy and pendant.
    m.slope('pine',-1.23,1.23,-5.53,3.11,-4.6,3.46,.09,'ivory')
    box('brass',-.04,.04,3.08,3.54,-3.99,-3.91)
    box('light',-.115,.115,2.85,3.08,-4.07,-3.83)
    box('pine',-.16,.16,3.05,3.13,-4.11,-3.79)
    # Games take place on one level. Two rooms flank an open hall.
    for sign in (-1,1):
        x = sign*2.06
        wall_with_openings(m,'z',x,(.12,4.44),3.54,.13,[(1.22,2.94,.48,2.9)],
                           'plaster','plaster',sign,base=.48)
        l,r = sorted((x,sign*(w-.08)))
        box('plaster',l,r,.48,3.54,-.015,.12)
        box('cedar',l,r,.48,.62,-.06,-.015)
        box('cedar',l,r,2.81,2.96,-.065,-.015)
        for z in (-2.81,4.435):
            sash(m,sign*w*.61,z,1.33,1.78 if cottage else 2.18,1.48,1 if z<0 else -1)
    # Enamel sink and cupboard run.
    box('pine',w-1.02,w-.12,.48,1.31,-2.6,-.2)
    box('ivory',w-1.085,w-.09,1.31,1.39,-2.65,-.14)
    for i in range(4):
        z = -2.3+.6*i
        box('sill',w-1.045,w-1.02,.56,1.26,z-.27,z+.27)
        box('brass',w-1.09,w-1.04,1.14,1.18,z-.10,z+.10)
    box('steel',w-.87,w-.27,1.39,1.41,-2.11,-1.2)
    box('steel',w-.24,w-.19,1.39,1.73,-1.69,-1.64)
    box('steel',w-.56,w-.19,1.73,1.78,-1.69,-1.64)
    if not cottage:
        box('stone',-14.38,-7.6,0,.07,-4.22,3.18)
        m.slope('roof',-14.7,-7.66,-4.46,3.22,3.4,3.05,.14,'pine')
        for z in (-4.05,3.01):
            box('ivory',-14.49,-7.62,2.69,3.08 if z<0 else 2.92,z-.09,z+.09)
            for x in (-14.21,-7.9):
                box('ivory',x-.082,x+.082,.069,2.69,z-.082,z+.082)
                box('stone',x-.14,x+.14,.07,.41,z-.14,z+.14)
                m.beam('ivory',(x,2.36,z),(x+(.37 if x<-10 else -.37),2.72,z),.09)
        for x in (-14.21,-11.0,-7.9):
            m.beam('pine',(x,2.99,-4.39),(x,2.825,3.32),.144,.19)
    return m


def rail_panel(m, l, r, z, y, h, trim='ivory', fill='tin'):
    m.block(fill,l,r,y,y+h,z-.045,z+.045)
    for x in (l+.05,r-.05):
        m.block(trim,x-.05,x+.05,y,y+h,z-.09,z-.045)
    for v in (y,y+h-.1):
        m.block(trim,l+.1,r-.1,v,v+.1,z-.09,z-.045)
    for a,b in ((l+.09,r-.09),(r-.09,l+.09)):
        m.beam(trim,(a,y+.09,z-.066),(b,y+h-.09,z-.066),.06,.1)
        z += .003


def stable():
    m = Piece()
    box = m.block
    box('stone',-5.6,5.6,0,.08,-7.2,7.2)
    # Longitudinal roof. Turn a transverse section by a quarter-turn about Y.
    for a,b,c,d in ((-6.04,4.81,0,6.86),(0,6.86,6.04,4.81)):
        start = len(m.faces)
        m.slope('roof',-7.64,7.64,a,b,c,d,.17,'ink')
        for i in range(start,len(m.faces)):
            mat, pts, u,v = m.faces[i]
            m.faces[i] = (mat,[(z,y,-x) for x,y,z in pts],u,v)
    box('steel',-.12,.12,6.81,6.94,-7.71,7.71)
    for sign in (-1,1):
        x = sign*5.53
        box('tin',x-.07,x+.07,.08,4.16,-7.2,7.2)
        box('ink',x-.115,x+.115,4.1,4.25,-7.2,7.2)
        for z in (-7.14,-3.57,0,3.57,7.14):
            box('oak',x-.105,x+.105,.08,4.86,z-.086,z+.086)
        z = 7.2*sign
        wall_with_openings(m,'x',z,(-5.46,5.46),4.79,.15,[(-2,2,.08,3.61)],
                           'tin','tin',sign,.08)
        m.face('steel',(-5.6*sign,4.79,z),(5.6*sign,4.79,z),(0,6.74,z))
        inside = z-.12*sign
        m.face('steel',(5.6*sign,4.79,inside),(-5.6*sign,4.79,inside),(0,6.74,inside))
        box('ink',-5.51,5.51,4.74,4.82,z-.08,z+.08)
        for u in (-2.08,2.08):
            box('cedar',u-.08,u+.08,.08,3.65,z-.17,z+.17)
        box('oak',-2.2,2.2,3.61,3.8,z-.14,z+.14)
        # Gable louvres.
        box('ink',-.65,.65,5.06,5.97,z-.03,z+.03)
        for j in range(5):
            y = 5.08+j*.18
            box('tin',-.66,.66,y,y+.055,z-.089,z+.089)
        # Open split sliding doors, on the sheltered face.
        l,r = sorted((sign*2.22,sign*4.32))
        rail_panel(m,l,r,-7.46,.1,3.48)
        box('ivory',l,r,2.8,2.88,-7.57,-7.55)
        for zz in (-3.57,0,3.57):
            m.beam('oak',(0,4.56,zz),(sign*5.44,4.77,zz),.16)
            m.beam('cedar',(0,6.59,zz),(sign*5.44,4.77,zz),.17)
            m.beam('oak',(0,6.53,zz),(sign*2.74,4.71,zz),.125)
        # Lean-to at the gable end.
        x = sign*5.15
        box('oak',x-.102,x+.102,0,3.25,-10.66,-10.46)
        m.beam('oak',(x,2.51,-10.56),(x-sign*.66,3.14,-10.56),.12)
        m.beam('oak',(x,2.51,-10.56),(x,3.43,-9.73),.12)
        m.beam('cedar',(x,3.12,-10.74),(x,4.03,-7.2),.135)
    box('ink',-4.59,4.59,3.81,3.9,-7.54,-7.2)
    m.slope('roof',-5.56,5.56,-10.98,3.24,-7.19,4.27,.125,'ink')
    box('oak',-5.36,5.36,2.98,3.23,-10.64,-10.48)
    # White Dutch doors on pasture side.
    for a in (-1.27,.02):
        start = len(m.faces)
        rail_panel(m,a,a+1.25,0,.12,2.61)
        for i in range(start,len(m.faces)):
            mat,pts,u,v = m.faces[i]
            m.faces[i] = (mat,[(5.65-z,y,x) for x,y,z in pts],u,v)
    box('ivory',5.67,5.76,2.21,2.32,-1.28,1.28)
    # Three open boxes, feed bins recessed in far corners.
    for i in range(4):
        z = -6.84+i*4.54
        box('oak',-5.45,-2.13,.08,1.53,z-.07,z+.07)
        box('cedar',-5.45,-2.13,1.53,1.64,z-.085,z+.085)
        box('oak',-2.26,-2.08,.08,2.26,z-.1,z+.1)
        if i==3:
            break
        box('cedar',-2.23,-2.11,.08,1.36,z+.1,z+2.36)
        box('oak',-2.25,-2.09,1.36,1.47,z+.09,z+2.37)
        box('oak',-2.26,-2.08,.08,2.26,z+2.34,z+2.52)
        for k in range(8):
            zz = z+.25+k*.275
            box('ink',-2.19,-2.15,1.47,2.14,zz-.02,zz+.02)
        box('oak',-2.22,-2.12,2.12,2.22,z+.1,z+2.35)
        box('oak',-5.43,-4.66,.08,.86,z+.22,z+1.62)
        box('hay',-5.39,-4.71,.86,.94,z+.27,z+1.57)
    # Tack room, opposite the stalls.
    wall_with_openings(m,'z',2.17,(2.58,7.05),2.92,.13,[(3.38,5.1,.08,2.53)],
                       'cedar','oak',-1,.08)
    box('cedar',2.17,5.46,.08,2.92,2.45,2.58)
    box('oak',2.12,5.46,2.92,3.04,2.39,7.05)
    for y in (.86,1.46,2.06):
        box('cedar',4.86,5.45,y,y+.08,3.1,6.73)
    for z in (3.19,6.64):
        box('oak',4.89,4.99,.08,2.28,z-.04,z+.04)
    return m


def drum(m, mat, x,z,y,r,h,top=None,n=12):
    def ring(y,r):
        return [(x+r*math.sin(2*math.pi*i/n),y,z+r*math.cos(2*math.pi*i/n)) for i in range(n)]
    a,b = ring(y,r),ring(y+h,r if top is None else top)
    for j in range(n):
        m.face(mat,a[j-1],a[j],b[j],b[j-1])
        m.face(mat,a[j],a[j-1],(x,y,z))
        m.face(mat,b[j-1],b[j],(x,y+h,z))


def hedge():
    m = Piece()
    rng = Random(63)
    for k in range(6):
        x = (k-2.5)*.70
        drum(m,'oak',x,0,0,.085,.33,n=5)
        h = rng.uniform(.92,1.09)
        a = [(x+.49*math.sin(i*math.pi/4),.12,.39*math.cos(i*math.pi/4)) for i in range(8)]
        b = [(x+(u-x)*1.13,h-.19,z*1.23) for u,y,z in a]
        c = [(x+(u-x)*.87,h+rng.uniform(-.04,.04),z*.83) for u,y,z in a]
        for j in range(8):
            m.face('leaf',a[j-1],a[j],b[j],b[j-1])
            m.face('leaf',b[j-1],b[j],c[j])
            m.face('leaf',b[j-1],c[j],c[j-1])
            m.face('leaf',c[j-1],c[j],(x,h+.06,0))
            m.face('leaf',a[j],a[j-1],(x,.1,0))
    return m


def bales():
    m = Piece()
    for x,y in ((-.51,0),(.51,0),(0,.5)):
        m.block('hay',x-.5,x+.5,y,y+.5,-.355,.355)
        for u in (x-.29,x+.29):
            m.block('rope',u-.014,u+.014,y,y+.506,-.36,.36)
    return m


def pump():
    m = Piece()
    drum(m,'stone',0,0,0,.4,.1)
    for y,r,h,t in ((.1,.2,.08,.2),(.18,.19,.57,.1),(.75,.15,.09,.15),
                    (.84,.123,.46,.123),(1.3,.15,.06,.15),(1.36,.14,.105,.05)):
        drum(m,'pine',0,0,y,r,h,t)
    drum(m,'brass',0,0,.92,.13,.055)
    m.beam('pine',(0,1.08,0),(0,1,-.36),.092)
    drum(m,'brass',0,-.36,.89,.053,.13)
    for a,b in (((0,1.23,.1),(0,1.49,.24)),((0,1.49,.24),(0,1.16,.51)),
                ((0,1.16,.51),(0,.88,.61))):
        m.beam('pine',a,b,.045)
    m.beam('oak',(0,.91,.6),(0,.68,.64),.065)
    return m


def trough():
    m = Piece()
    for x in (-.85,.85):
        m.block('oak',x-.095,x+.095,0,.2,-.53,.53)
    # Galvanised oval tank with rolled rim.
    def ring(r,y):
        return [(s*.79+r*math.sin(math.pi*i/8)*s,y,r*math.cos(math.pi*i/8)*s)
                for s in (1,-1) for i in range(9)]
    prev = ring(.38,.20)
    for r,y,mat in ((.43,.67,'steel'),(.45,.67,'sill'),(.45,.72,'sill'),(.396,.72,'steel'),
                    (.396,.63,'ink')):
        pts = ring(r,y)
        for j in range(len(pts)):
            m.face(mat,prev[j-1],prev[j],pts[j],pts[j-1])
        prev = pts
    for j in range(len(prev)):
        m.face('blue',prev[j-1],prev[j],(0,.63,0))
    return m


def paddock(gate=False):
    m = Piece()
    for x in (-1.92,1.92):
        m.block('oak',x-.08,x+.08,0,1.42,-.08,.08)
        m.block('steel',x-.08,x+.08,1.42,1.46,-.085,.085)
    if gate:
        for x in (-1.765,1.765):
            m.block('steel',x-.035,x+.035,.22,1.32,-.035,.035)
            for y in (.3,1.18):
                m.block('ink',x-.155,x+.155,y,y+.055,-.055,.055)
        for j in range(5):
            y = .22+.26*j
            m.block('steel',-1.73,1.73,y,y+.06,-.031,.031)
        for x in (-1.72,1.72):
            m.beam('steel',(x,.26,-.04),(0,1.29,-.04),.036,.05)
    else:
        for y in (.29,.72,1.15):
            m.block('cedar',-2,2,y,y+.135,-.133,-.08)
            for x in (-1.92,1.92):
                m.block('ink',x-.018,x+.018,y+.052,y+.088,-.14,-.133)
    return m


def postbox():
    m = Piece()
    m.block('oak',-.066,.066,0,1.23,-.06,.06)
    m.block('cedar',-.074,.074,1.23,1.31,-.4,.18)
    m.beam('oak',(0,.925,0),(0,1.25,-.319),.083)
    m.block('pine',-.15,.15,1.31,1.51,-.411,.174)
    for i in range(8):
        x,y = .15*math.cos(i*math.pi/8), 1.51+.15*math.sin(i*math.pi/8)
        u,v = .15*math.cos((i+1)*math.pi/8), 1.51+.15*math.sin((i+1)*math.pi/8)
        m.face('pine',(x,y,.174),(u,v,.174),(u,v,-.411),(x,y,-.411))
        for z in (-.411,.174):
            pts = [(x,y,z),(u,v,z),(0,1.51,z)]
            m.face('pine',*(pts if z>0 else reversed(pts)))
    m.block('brass',-.054,.054,1.53,1.563,-.45,-.41)
    m.block('red',-.17,-.15,1.4,1.86,-.25,-.22)
    m.block('red',-.17,-.15,1.77,1.86,-.22,-.072)
    return m


def table():
    m = Piece()
    for x in (-.7,.7):
        for z in (-.34,.34):
            m.beam('oak',(x,0,z*1.6),(x,.714,z*.58),.09)
            for i in range(len(m.faces)-6,len(m.faces)):
                mat, pts, u,v = m.faces[i]
                m.faces[i] = (mat,[(a,0 if b<.1 else b,c) for a,b,c in pts],u,v)
        m.block('oak',x-.055,x+.055,.31,.39,-.85,.85)
    for z in (-.726,.726):
        m.block('cedar',-1.07,1.07,.39,.455,z-.145,z+.145)
    for j in range(4):
        m.block('cedar',-1.07,1.07,.70,.762,-.43+.216*j,-.22+.216*j)
    return m


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='Compare regenerated models to shipped GLBs')
    args = parser.parse_args()
    pieces = dict(farmhouse=home(), cottage=home(True), stable=stable(), hedge=hedge(),
                  bales=bales(), hand_pump=pump(), trough=trough(), fence=paddock(),
                  gate=paddock(True), postbox=postbox(), picnic_table=table())
    if not args.check:
        OUT.mkdir(parents=True, exist_ok=True)
    for name, model in pieces.items():
        data = model.export(name,name=='cottage')
        path = OUT / (name+'.glb')
        if args.check:
            if path.read_bytes() != data:
                raise SystemExit(f'Out of date: {path}')
        else:
            path.write_bytes(data)


if __name__ == '__main__':
    main()
