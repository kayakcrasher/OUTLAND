"""Strando faces north (yaw 180). Mirror the rail gap to local -X."""
from pathlib import Path
import generate_city_kit as kit

pier = kit.strando_pier(gap=(162.4, 165.6))
positions, normals, _, indices = pier.prims['white']
for data in (positions, normals):
    data[:] = [(-x, y, z) for x, y, z in data]
for i in range(0, len(indices), 3):
    indices[i], indices[i+1] = indices[i+1], indices[i]
# The east wing between the two benches. The service window faces land.
pier.material('badge', kit.fish_sign(), .68, .68)
pier.material('paint', kit.flat((26, 104, 99), 4), 1, 1)
pier.material('brass', kit.flat((242, 184, 62), 3), 1, 1)
pier.solid((-8.1, .6, 191.6), (-5.1, 1.53, 194.2), 'paint')
pier.solid((-8.1, 1.53, 194.1), (-5.1, 3.18, 194.2), 'deck')
for x in (-8.1, -5.23):
    pier.solid((x, 1.53, 191.6), (x+.13, 3.18, 194.1), 'white')
pier.solid((-8.26, 1.53, 191.29), (-4.94, 1.64, 191.96), 'beam')
pier.solid((-8.1, 2.56, 191.56), (-5.1, 3.18, 191.72), 'paint')
pier.solid((-8.37, 3.18, 191.1), (-4.83, 3.32, 194.44), 'roof')
pier.solid((-8.39, 3.15, 191.08), (-4.81, 3.2, 191.12), 'brass')
pier.quad('badge', [(-6.94, 2.51, 191.55), (-6.94, 3.19, 191.55),
                    (-6.26, 3.19, 191.55), (-6.26, 2.51, 191.55)],
          (0, 0, -1), ((0, -6.94), (1, 3.19)))
for x in (-7.54, -7.25, -6.96):
    pier.solid((x, 1.64, 191.65), (x+.18, 1.82, 191.85), 'brass')
for x in (-6.12, -5.87, -5.62):
    pier.solid((x, 1.64, 192.4), (x+.035, 3, 192.44), 'post')
    pier.solid((x-.025, 1.9, 192.34), (x+.09, 2.05, 192.4), 'brass')

output = Path(__file__).resolve().parents[1] / 'assets/repairs/strando_pier.glb'
output.write_bytes(pier.glb('strando_pier'))
