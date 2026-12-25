"""Build the render-only exteriors from the same plans as the full Orienta houses."""
import sys
from garden_houses import House, STYLES, OUT


class Distant(House):
    def wall(self, side, a, b, y, Y, holes, mat='boards'):
        # Keep the actual openings. Omit wall thickness, reveals and interior trim.
        offset = {'f': -5.85, 'b': 8.65, 'l': -6.8, 'r': 6.8}[side]
        sign = -1 if side in 'fl' else 1

        def panel(u, U, v, V, paint, depth=0):
            if v >= V or u >= U:
                return
            d = offset + sign * depth
            points = [(u,v,d), (U,v,d), (U,V,d), (u,V,d)]
            if side in 'lr':
                self.face(paint, [(z,y,x) for x,y,z in points], (sign,0,0))
            else:
                self.face(paint, points, (0,0,sign))

        edge = a
        for u, U, v, V in holes:
            panel(edge, u, y, Y, mat)
            panel(u, U, y, v, mat)
            panel(u, U, V, Y, mat)
            if v > y:
                panel(u-.1, U+.1, v-.1, v, 'ivory', .035)
                panel(u, U, V-.37, V-.31, 'trim', .02)
                panes = 3 if U-u > 2.1 else 2
                for i in range(1, panes):
                    x = u + i*(U-u)/panes
                    panel(x-.04, x+.04, v, V, 'trim', .01)
            edge = U
        panel(edge, b, y, Y, mat)

    def build(self):
        # Reuse the near shell's window locations. The slab fills and underside,
        # corner strips and shallow trim need no interior faces at this distance.
        self.shell()
        self.roof()
        B = self.block
        # Occlude through-views at the actual garage partition and bedroom wall.
        B('plaster', -3.6,-3.45, .06,6.35, -5.65,8.45, 'fbdt')
        B('plaster', -.6,6.6, 3.3,6.35, -.75,-.6, 'lrdt')
        B('stone', -3.38,6.78, 0,.06, -8.48,-5.85, 'bd', t='balcony')
        B('band', -3.44,6.95, 2.96,3.3, -8.62,-5.85, 'b', t='balcony', d='ivory')
        for x in (-3.27,-1.25,1.85,6.46):
            B('rib', x-.14,x+.14, .06,2.96, -8.34,-8.07, 'dt')
        for x, X in [(-3.36,-.62),(1.93,6.86)]:
            B('rib', x,X, 3.3,4.03, -8.56,-8.34, 'bdt')
        B('trim', -3.39,6.89, 4.03,4.13, -8.61,-8.29, 'bd')
        for x in (-3.36,6.64):
            B('boards', x,x+.22, 3.3,4.13, -8.34,-5.85, 'fbd', t='trim')
        if self.style in (1,2):
            for x in (-3.22,1.73,6.54):
                B('rib', x-.11,x+.11, 3.3,5.96, -8.23,-8.01, 'dt')
            B('band', -3.51,7.01, 5.96,6.28, -8.64,-5.85, 'b', t='roof', d='ivory')
        B('stone', -1.12,6.74, 0,.16, -10.085,-8.48, 'bd')
        B('stone', -3.44,6.75, 0,.16, 8.74,10.085, 'fd')
        for x in (1.12,4.86):
            B('clay', x-.76,x+.76, .16,.72, -9.74,-9.01, 'bd', t='flowers')
        return self.glb('garden_far_'+self.name)


if __name__ == '__main__':
    OUT.mkdir(exist_ok=True)
    for name in STYLES:
        house = Distant(name)
        data = house.build()
        path = OUT / ('far_'+name+'.glb')
        print(name, len(house.idx)//3, 'triangles', len(data), 'bytes')
        if '--check' in sys.argv:
            if path.read_bytes() != data:
                sys.exit('Stale model: '+str(path))
        else:
            path.write_bytes(data)
