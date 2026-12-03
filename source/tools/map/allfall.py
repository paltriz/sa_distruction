#!/usr/bin/env python3
"""(v4.4) Everything comes down: a piece of the map, every building in it shot once at its foot in test mode, one after
the other. Afterwards nothing may hang in the air and there may be no hole ("when every building of the game has been
destroyed, everything shall lie on the ground, without holes", 8 Oct 2026).
usage: allfall.py cx cy radius out_prefix   -> out_prefix.city, out_prefix.txt (run: host out.city -city out.txt)"""
import sys, math
import mkscene, scanall_lib as sl
from mkscene import inst, ids
cx, cy, R, out = float(sys.argv[1]), float(sys.argv[2]), float(sys.argv[3]), sys.argv[4]
mkscene.scene((cx, cy), R + 120., out + '.city', quiet=True)
T = [i for i in sl.targets() if math.hypot(inst[i]['pos'][0] - cx, inst[i]['pos'][1] - cy) < R]
T.sort(key=lambda i: -inst[i]['pos'][2])                                                                                                                                   
lines = ['region %.0f %.0f %.0f %.0f' % (cx - R, cy - R, cx + R, cy + R), 'f5']
for i in T:
    S = sl.shots_for(i)
    for s in S[:4]: lines.append('shot %.2f %.2f %.2f 2' % s)
open(out + '.txt', 'w').write('\n'.join(lines) + '\n')
print(len(T), 'buildings,', len(lines) - 2, 'shots')
