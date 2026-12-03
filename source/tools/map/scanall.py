#!/usr/bin/env python3
"""Every building of the map, one after the other: its surroundings as a scene, test mode, a shot at the foot of its walls -
does it come down, and what does the place look like afterwards?
usage: scanall.py host out.tsv [part n_parts] [--models id,id,...] [--limit N] [--every]"""
import sys, os, math, subprocess, struct, time, numpy as np
import samap, mkscene
from mkscene import inst, ids, cols, lod_children, is_dummy, area
host = sys.argv[1]; out = sys.argv[2]; args = sys.argv[3:]
part, nparts = (int(args[0]), int(args[1])) if len(args) >= 2 and args[0].isdigit() else (0, 1)
only = None; limit = None; every = '--every' in args
for i, a in enumerate(args):
    if a == '--models': only = set(int(x) for x in args[i + 1].split(','))
    if a == '--limit': limit = int(args[i + 1])
SCR = os.environ.get('SCAN_TMP', 'scan_tmp'); os.makedirs(SCR, exist_ok=True)
def targets():
    seen = set(); T = []
    for i, o in enumerate(inst):
        if area(o) not in (0, 13) or o['id'] not in ids or i in lod_children or is_dummy(o['id']): continue
        v = ids[o['id']]; c = cols.get(v[0])
        if c is None or v[2] > 300.: continue
        cv, cf = samap.col_tris(c)
        if not len(cf): continue
        sz = cv.max(0) - cv.min(0)
        if sz[2] < 3.5 or max(sz[0], sz[1]) < 3.: continue                                                 
        if only is not None and o['id'] not in only: continue
        if not every:
            if o['id'] in seen: continue
            seen.add(o['id'])
        T.append(i)
    return T
def shots_for(i):
    """places on the foot of its walls, in the world: steep faces 1 to 6 m above its lower end, as far out as possible, in four directions"""
    o = inst[i]; c = cols[ids[o['id']][0]]; cv, cf = samap.col_tris(c); R = np.array(mkscene.game_rotation(o)).reshape(3, 3)                                
    w = cv.astype('f8') @ R + np.array(o['pos'])
    a, b, d = w[cf[:, 0]], w[cf[:, 1]], w[cf[:, 2]]; n = np.cross(b - a, d - a); ln = np.linalg.norm(n, axis=1); ok = ln > 1e-6
    cen = (a + b + d) / 3; nz = np.abs(n[:, 2]) / np.maximum(ln, 1e-9); zlo = w[:, 2].min(); mid = (w.min(0) + w.max(0)) / 2
    lo = np.minimum(np.minimum(a[:, 2], b[:, 2]), d[:, 2]); hi = np.maximum(np.maximum(a[:, 2], b[:, 2]), d[:, 2])
    S = []; H = float(w[:, 2].max() - zlo)
                                                                                                                      
    for band in ((1.0, 6.0), (0.12 * H + 4.0, 0.12 * H + 12.0), (0.35 * H, 0.35 * H + 10.0), (0.6 * H, 0.6 * H + 10.0)):
        m = ok & (nz < 0.35) & (lo < zlo + band[1]) & (hi > zlo + band[0] + 1.5)
        if not m.any(): continue
        idx = np.where(m)[0]
        for q in range(4):
            dirv = np.array([math.cos(q * math.pi / 2 + 0.4), math.sin(q * math.pi / 2 + 0.4)])
            sc = (cen[idx, :2] - mid[:2]) @ dirv
            k = idx[int(np.argmax(sc))]
            p = cen[k].copy(); p[2] = min(max(zlo + band[0] + 2.2, lo[k] + 1.0), hi[k] - 0.3) if hi[k] - lo[k] > 1.3 else cen[k][2]
            nn = n[k] / ln[k]; outw = nn if np.dot(nn[:2], p[:2] - mid[:2]) >= 0 else -nn
            p = p + outw * 0.25
            S.append(tuple(p))
    if not S and (ok & (nz < 0.35)).any():
        k = int(np.where(ok & (nz < 0.35))[0][0]); S.append(tuple(cen[k]))
    return S
def run(i):
    o = inst[i]; mid = o['id']; name = ids[mid][0]; c = cols[name]; rad = c['sphere'][3]
    sp = os.path.join(SCR, 'p%d.city' % part); tp = os.path.join(SCR, 'p%d.txt' % part)
    t0 = time.time()
    try: mkscene.scene(o['pos'][:2], min(rad, 150.) + 70., sp, i, quiet=True)
    except Exception as e: return 'SCENE-ERROR %r' % (e,)
    S = shots_for(i)
    if not S: return 'NO-WALL'
    open(tp, 'w').write('f5\n' + ''.join('shot %.2f %.2f %.2f 2\n' % s for s in S))
    try: r = subprocess.run([host, sp, '-city', tp, '-v'], capture_output=True, timeout=300); txt = r.stdout.decode('latin1', 'replace')
    except subprocess.TimeoutExpired: return 'TIMEOUT'
    res = {'holes': '?', 'sunk': '?', 'roof': '?', 'stillup': '?', 'ghost': '?', 'float': '?', 'steep': '?'}
    for l in txt.splitlines():
        if l.startswith('CITYRESULT') or l.startswith('CITYOCC'):
            for kv in l.split()[2:]:
                k, v = kv.split('='); res[k] = v
    tag = 'model=%d ' % mid
    fell = ('COLLAPSE model=%d:' % mid) in txt
    nob = [l for l in txt.splitlines() if tag in l and 'is no building for the collapse: ' in l]
    isb = [l for l in txt.splitlines() if tag in l and 'is a building for the collapse' in l]
    others = sorted(set(int(l.split('COLLAPSE model=')[1].split(':')[0]) for l in txt.splitlines() if 'COLLAPSE model=' in l) - {mid})
    fails = [l.strip() for l in txt.splitlines() if 'FAIL' in l or 'not carried out' in l or 'NOT UPDATED' in l or 'broken off' in l or 'exhausted' in l]
    status = 'FELL' if fell else ('NOBUILDING' if nob else ('STANDS' if isb else ('CRASH rc=%d' % r.returncode if r.returncode not in (0, 1) else 'UNTOUCHED')))
    structs = ''
    if isb: structs = isb[0].split('structures ')[1].split(' candidates')[0] if 'structures ' in isb[0] else ''
    why = (nob[0].split('for the collapse: ')[1] if nob else '')[:150]
    import re as _re
    hm = [float(x) for x in _re.findall(r'heap up to ([\d.]+) m', txt)]; heapmax = max(hm) if hm else 0.
    nlod = txt.count('now shows the heap'); nlodhid = sum(1 for l in txt.splitlines() if 'COLLAPSE model=' in l)
    return '%s\tholes=%s sunk=%s roof=%s stillup=%s float=%s ghost=%s steep=%s nocol=%s heapmax=%.1f lod=%d/%d\tstructs=%s\tothers=%s\tfails=%d %s\t%.1fs\t%s' % (status, res['holes'], res['sunk'], res['roof'], res['stillup'], res['float'], res['ghost'], res['steep'], res.get('nocol', '0'), heapmax, nlod, nlodhid, structs, ','.join(map(str, others)), len(fails), ' | '.join(fails[:3])[:300], time.time() - t0, why)
T = targets()
if limit: T = T[:limit]
mine = [t for k, t in enumerate(T) if k % nparts == part]
print('targets', len(T), 'this part', len(mine), flush=True)
with open(out, 'w') as f:
    for n, i in enumerate(mine):
        o = inst[i]; line = '%d\t%s\t%.1f %.1f %.1f\t%s' % (o['id'], ids[o['id']][0], *o['pos'], run(i)); f.write(line + '\n'); f.flush()
