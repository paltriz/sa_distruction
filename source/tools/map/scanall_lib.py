"""(v4.4) targets() and shots_for() of scanall.py, to be imported (scanall.py runs a scan when imported)"""
import math, numpy as np
import samap, mkscene
from mkscene import inst, ids, cols, lod_children, is_dummy, area
only = None; every = False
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
