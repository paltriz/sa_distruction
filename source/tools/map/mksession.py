#!/usr/bin/env python3
"""A SADestruction.log from the game -> the scene its shots were fired in, and a script that fires them again.
usage: mksession.py log out.city out.txt [margin]"""
import sys, re, math
import mkscene
from mkscene import inst
log = open(sys.argv[1], encoding='latin1').read().splitlines(); margin = float(sys.argv[4]) if len(sys.argv) > 4 else 180.
shots = []; cmds = []
for l in log:
    m = re.search(r'EXPLOSION type=(\d+) pos=\(([-\d.]+),([-\d.]+),([-\d.]+)\)', l)
    if m: shots.append(tuple(float(m.group(i)) for i in (2, 3, 4))); cmds.append('shot %s %s %s %s' % (m.group(2), m.group(3), m.group(4), m.group(1))); continue
    if 'F5: test mode ON' in l or 'F5: test mode OFF' in l: cmds.append('f5')
    elif 'F8 reset: visible mesh' in l and 'the game is closing' not in log[max(0, log.index(l) - 1)]: cmds.append('f8')
xs = [s[0] for s in shots]; ys = [s[1] for s in shots]
cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2; R = max(math.hypot(x - cx, y - cy) for x, y, _ in shots) + margin
mkscene.scene((cx, cy), R, sys.argv[2])
open(sys.argv[3], 'w').write('region %.0f %.0f %.0f %.0f\n' % (min(xs) - 110, min(ys) - 110, max(xs) + 110, max(ys) + 110) + '\n'.join(cmds) + '\n')
print(len(shots), 'shots, centre (%.0f, %.0f), radius %.0f' % (cx, cy, R))
