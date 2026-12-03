#!/usr/bin/env python3
"""A piece of the real map as a scene file for test/host_test.c (-city): every object within R metres of a placed model,
with its visible mesh, its collision, where it stands, and the game's view-blocking boxes there.
usage: mkscene.py <model id> <radius> out.city [instance number]"""
import sys, struct, math, numpy as np
import samap
from samap import Img, heading_of
C = samap.load_cache(); ids = C['ids']; inst = C['inst']; cols = C['cols']; occl = C['occl']
img = Img()

def chunks(b, s=0, e=None):
    e = len(b) if e is None else e; out = []; p = s
    while p + 12 <= e:
        t, n, v = struct.unpack_from('<III', b, p)
        if p + 12 + n > e: break
        out.append((t, p + 12, p + 12 + n)); p += 12 + n
    return out

def read_dff(b):
    """-> pos, uv, pre, night, tri, mat, texnames  (single atomic, prelit, at least one uv set; else ValueError)"""
    root = chunks(b)
    if not root or root[0][0] != 0x10: raise ValueError('no clump')
    cl = chunks(b, root[0][1], root[0][2]); atom = [c for c in cl if c[0] == 0x14]; gl = [c for c in cl if c[0] == 0x1A]
    if len(gl) != 1: raise ValueError('geomlist')
    g = chunks(b, gl[0][1], gl[0][2]); geos = [c for c in g if c[0] == 0x0F]
    if len(geos) != 1 or len(atom) != 1: raise ValueError('multi geometry/atomic %d/%d' % (len(geos), len(atom)))
    gc = chunks(b, geos[0][1], geos[0][2]); st = [c for c in gc if c[0] == 1][0]; hd = b[st[1]:st[2]]
    flags, nt, nv, nm = struct.unpack_from('<4I', hd, 0); p = 16
    uvs = (flags >> 16) & 255
    if uvs == 0: uvs = 2 if flags & 0x80 else (1 if flags & 4 else 0)
    if flags & 0x01000000: raise ValueError('native')
    if uvs < 1: raise ValueError('no uv')
    if flags & 8: pre = np.frombuffer(hd, 'u1', nv * 4, p).reshape(nv, 4).copy(); p += nv * 4
    else: pre = np.full((nv, 4), 255, 'u1')
    uv = np.frombuffer(hd, '<f4', nv * 2, p).reshape(nv, 2).copy(); p += nv * 8 * uvs
    tri = np.frombuffer(hd, '<u2', nt * 4, p).reshape(nt, 4); p += nt * 8
    p += 16; hv, hn = struct.unpack_from('<II', hd, p); p += 8
    if not hv: raise ValueError('no verts')
    pos = np.frombuffer(hd, '<f4', nv * 3, p).reshape(nv, 3).copy()
    ml = [c for c in gc if c[0] == 8][0]; mlc = chunks(b, ml[1], ml[2]); names = []
    for m in mlc:
        if m[0] != 7: continue
        mc = chunks(b, m[1], m[2]); nm_ = ''
        for t in mc:
            if t[0] == 6:
                tc = chunks(b, t[1], t[2]); s = [x for x in tc if x[0] == 2]
                if s: nm_ = b[s[0][1]:s[0][2]].split(b'\0')[0].decode('latin1')
        names.append(nm_)
    ext = [c for c in gc if c[0] == 3]; night = None
    if ext:
        ec = chunks(b, ext[0][1], ext[0][2]); nc = [c for c in ec if c[0] == 0x253F2F9]
        if nc and struct.unpack_from('<I', b, nc[0][1])[0] and nc[0][2] - nc[0][1] >= 4 + nv * 4: night = np.frombuffer(b, 'u1', nv * 4, nc[0][1] + 4).reshape(nv, 4).copy()
    if nt and (tri[:, [0, 1, 3]].max() >= nv): raise ValueError('index')
    mat = tri[:, 2].astype('<u2')
    if nt and mat.max() >= max(1, len(names)): raise ValueError('material')
    return pos, uv, pre, night, np.ascontiguousarray(tri[:, [1, 0, 3]]), mat, names or ['']

def model_flags(ide_flags):
    f = 0
    if not ide_flags & 0x200000: f |= 0x40
    if ide_flags & 0x1: f |= 0x100
    sp = 0
    if ide_flags & 0x2000: sp = 1
    elif ide_flags & 0x4000: sp = 2
    elif ide_flags & 0x200: sp = 4
    elif ide_flags & 0x400: sp = 5
    elif ide_flags & 0x100000: sp = 6
    elif ide_flags & 0x800: sp = 7
    return f | (sp << 11)

_files = {}
for _i, _o in enumerate(inst): _files.setdefault(_o['src'].lower(), []).append(_i)
def _textfile(src):
    s = src.lower()
    if '_stream' in s: s = s.split('_stream')[0] + '.ipl'
    return s
lod_of = {}; lod_children = {}
for _i, _o in enumerate(inst):
    if _o['lod'] is None or _o['lod'] < 0: continue
    lst = _files.get(_textfile(_o['src']))
    if lst and _o['lod'] < len(lst): lod_of[_i] = lst[_o['lod']]; lod_children[lst[_o['lod']]] = lod_children.get(lst[_o['lod']], 0) + 1
def area(o): return o['interior'] & 0xFF
OBJECT_DAT = None
try:
    OBJECT_DAT = set(l.split(',')[0].split()[0].lower() for l in open(samap.OBJECT_DAT, encoding='latin1') if l.strip() and l.strip()[0] not in ';*#')
except Exception: pass
def is_dummy(mid):
    """objects the game keeps as movable things (data/object.dat): they are not in the pool of buildings, the mod never sees them.
    Without that file: what the map defines in its lists of movable things, and glass."""
    v = ids[mid]
    if OBJECT_DAT is not None: return v[0] in OBJECT_DAT
    return v[5] in ('dynamic.ide', 'dynamic2.ide', 'barriers.ide', 'multiobj.ide', 'procobj.ide') or 'glass' in v[0]

def game_rotation(o):
    """right, forward, up as the game sets them (CFileLoader::LoadObjectInstance): a full rotation only where it is tilted noticeably, else a heading"""
    qx, qy, qz, qw = o['rot']
    if abs(qx) > 0.05 or abs(qy) > 0.05:
        qx, qy, qz = -qx, -qy, -qz
        return [1 - 2 * (qy * qy + qz * qz), 2 * (qx * qy + qz * qw), 2 * (qx * qz - qy * qw), 2 * (qx * qy - qz * qw), 1 - 2 * (qx * qx + qz * qz), 2 * (qy * qz + qx * qw), 2 * (qx * qz + qy * qw), 2 * (qy * qz - qx * qw), 1 - 2 * (qx * qx + qy * qy)]
    h = math.acos(max(-1., min(1., qw))) * (2. if qz < 0 else -2.); c, sn = math.cos(h), math.sin(h)
    return [c, sn, 0., -sn, c, 0., 0., 0., 1.]

_dffcache = {}
def scene(center, R, out, target=None, quiet=False):
    cx, cy = center; chosen = []
    for i, o in enumerate(inst):
        if area(o) not in (0, 13) or o['id'] not in ids or i in lod_children or is_dummy(o['id']) or o.get('src', '').startswith('barriers'): continue                                                                           
        c = cols.get(ids[o['id']][0]); rad = c['sphere'][3] if c else 30.
        if math.hypot(o['pos'][0] - cx, o['pos'][1] - cy) < R + rad: chosen.append(i)
    for i in list(chosen):                                  
        if i in lod_of and lod_of[i] not in chosen and inst[lod_of[i]]['id'] in ids: chosen.append(lod_of[i])
    txds = {}; models = {}
    for i in chosen:
        mid = inst[i]['id']
        if mid in models: continue
        name, txd, dd, fl, sec = ids[mid][:5]; c = cols.get(name); r = None
        if name in _dffcache: r = _dffcache[name]
        else:
            try: r = read_dff(img.read(name + '.dff'))
            except Exception as e: pass
            if len(_dffcache) > 2500: _dffcache.clear()
            _dffcache[name] = r
        if c is not None and (len(c['v']) > 60000 or len(c['f']) > 60000 or len(c['boxes']) > 2000 or len(c['spheres']) > 64): c = None
        if r is None and c is None: models[mid] = None; continue
        models[mid] = (name, txds.setdefault(txd, len(txds) + 1), model_flags(fl), r, c, dd)
    insts = [i for i in chosen if models[inst[i]['id']] is not None]; pos_of = {i: k for k, i in enumerate(insts)}
    occ = [o for o in occl if len(o) >= 7 and math.hypot(o[0] - cx, o[1] - cy) < R + 60]
    with open(out, 'wb') as f:
        mlist = [m for m in models if models[m] is not None]
        f.write(b'CTY2'); f.write(struct.pack('<4I', len(mlist), len(insts), len(occ), pos_of.get(target, 0xFFFFFFFF)))
        for mid in mlist:
            name, txd, fl, r, c, dd = models[mid]
            f.write(struct.pack('<I24sII', mid, name.encode('latin1')[:23], txd, fl))
            if r is None: f.write(struct.pack('<I', 0))
            else:
                pos, uv, pre, night, tri, mat, names = r
                f.write(struct.pack('<5I', 1, len(pos), len(tri), 1 if night is not None else 0, len(names)))
                f.write(pos.astype('<f4').tobytes()); f.write(uv.astype('<f4').tobytes()); f.write(pre.tobytes())
                if night is not None: f.write(night.tobytes())
                f.write(tri.astype('<u2').tobytes()); f.write(mat.tobytes())
                for n in names: f.write(struct.pack('32s', n.encode('latin1')[:31]))
            if c is None: f.write(struct.pack('<I', 0))
            else:
                v = np.clip(np.round(c['v'] * 128), -32767, 32767).astype('<i2'); faces = np.zeros((len(c['f']), 4), '<u2'); faces[:, :3] = c['f']; faces[:, 3] = c['surf']
                cv, cf = samap.col_tris(c); lo = cv.min(0) if len(cv) else np.array(c['bmin']); hi = cv.max(0) if len(cv) else np.array(c['bmax'])
                bmin = np.minimum(lo, c['bmin']); bmax = np.maximum(hi, c['bmax']); cen = np.array(c['sphere'][:3]); rad = max(c['sphere'][3], float(np.linalg.norm(cv - cen, axis=1).max()) if len(cv) else 0.)
                f.write(struct.pack('<5I', 1, len(v), len(faces), len(c['boxes']), len(c['spheres']))); f.write(struct.pack('<6f', *bmin, *bmax)); f.write(struct.pack('<4f', *cen, rad))
                f.write(v.tobytes()); f.write(faces.tobytes())
                for k in range(len(c['boxes'])): f.write(c['boxes'][k].astype('<f4').tobytes() + c['bsurf'][k].tobytes())
                for k in range(len(c['spheres'])): f.write(c['spheres'][k].astype('<f4').tobytes() + c['ssurf'][k].tobytes())
        for i in insts:
            o = inst[i]; dd = models[o['id']][5]
            fl = (1 if i in lod_children else 0) | (2 if (i in lod_children or dd > 300.) else 0) | (4 if dd < 2. else 0)                                                                           
            f.write(struct.pack('<I3f9fII', o['id'], *o['pos'], *game_rotation(o), pos_of.get(lod_of.get(i, -1), 0xFFFFFFFF), fl))
        for o in occ: f.write(struct.pack('<7f', *o[:7]) + struct.pack('<2f', *(list(o[7:9]) + [0, 0])[:2]))
    if not quiet: print(out, ': models', len(mlist), '(without readable mesh %d)' % sum(1 for m in mlist if models[m][3] is None), 'objects', len(insts), '(stand-ins %d)' % sum(1 for i in insts if i in lod_children), 'occluders', len(occ))
    return insts

if __name__ == '__main__':
    tid = int(sys.argv[1]); R = float(sys.argv[2]); k = int(sys.argv[4]) if len(sys.argv) > 4 else 0
    cand = [i for i, o in enumerate(inst) if o['id'] == tid]
    if not cand: sys.exit('model %d is not placed on the map' % tid)
    t = cand[k]; scene(inst[t]['pos'][:2], R, sys.argv[3], t)
