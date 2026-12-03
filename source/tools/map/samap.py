#!/usr/bin/env python3
"""GTA SA map data, read-only: gta3.img (VER2), IDE, IPL (text and binary), COL (1/2/3), for the offline tests of SA Destruction."""
import struct, os, sys, pickle, math
import numpy as np
                                                                                              
GAME = os.environ.get('SA_GAME', '.')
IMG = os.environ.get('SA_IMG', os.path.join(GAME, 'models', 'gta3.img'))
MAPS = os.environ.get('SA_MAPS', os.path.join(GAME, 'data', 'maps'))
OBJECT_DAT = os.environ.get('SA_OBJECT_DAT', os.path.join(GAME, 'data', 'object.dat'))
CACHE = os.environ.get('SA_CACHE', 'samap_cache.pkl')

class Img:
    def __init__(self, path=IMG):
        self.f = open(path, 'rb'); hd = self.f.read(8)
        assert hd[:4] == b'VER2', hd[:4]
        n = struct.unpack('<I', hd[4:])[0]; d = self.f.read(n * 32); self.ent = {}; self.order = []
        for i in range(n):
            off, sz, sz2 = struct.unpack_from('<IHH', d, i * 32); name = d[i * 32 + 8:i * 32 + 32].split(b'\0')[0].decode('latin1').lower()
            self.ent[name] = (off * 2048, (sz or sz2) * 2048); self.order.append(name)
    def read(self, name):
        off, sz = self.ent[name.lower()]; self.f.seek(off); return self.f.read(sz)

def parse_ide(path):
    """-> {id: (model, txd, drawdist, flags)}"""
    out = {}; sec = None
    for line in open(path, encoding='latin1'):
        s = line.split('#')[0].strip()
        if not s: continue
        if s.lower() in ('objs', 'tobj', 'anim', 'path', '2dfx', 'txdp', 'hier', 'cars', 'peds', 'weap'): sec = s.lower(); continue
        if s.lower() == 'end': sec = None; continue
        if sec in ('objs', 'tobj', 'anim'):
            p = [x.strip() for x in s.split(',')]
            try:
                i = int(p[0])
                if sec == 'anim': out[i] = (p[1].lower(), p[2].lower(), float(p[4]), int(p[5]), sec)
                else:
                                                                           
                    nums = p[3:]; flags = int(nums[-1]) if sec == 'objs' else int(nums[-3]); dd = float(nums[-2]) if sec == 'objs' else float(nums[-4])
                    out[i] = (p[1].lower(), p[2].lower(), dd, flags, sec)
            except Exception as e: pass
    return out

def all_ide():
    ids = {}
    for root, _, files in os.walk(MAPS):
        for f in files:
            if f.lower().endswith('.ide'):
                for k, v in parse_ide(os.path.join(root, f)).items(): ids[k] = v + (f.lower(),)
    return ids

def parse_ipl_text(path):
    out = []; sec = None
    for line in open(path, encoding='latin1'):
        s = line.split('#')[0].strip()
        if not s: continue
        if s.lower() in ('inst', 'cull', 'path', 'grge', 'enex', 'pick', 'jump', 'tcyc', 'auzo', 'mult', 'cars', 'occl', 'zone'): sec = s.lower(); continue
        if s.lower() == 'end': sec = None; continue
        if sec == 'inst':
            p = [x.strip() for x in s.split(',')]
            try: out.append(dict(id=int(p[0]), name=p[1].lower(), interior=int(p[2]), pos=tuple(float(x) for x in p[3:6]), rot=tuple(float(x) for x in p[6:10]), lod=int(p[10])))
            except Exception: pass
    return out

def parse_ipl_occl(path):
    out = []; sec = None
    for line in open(path, encoding='latin1'):
        s = line.split('#')[0].strip()
        if not s: continue
        if s.lower() == 'occl': sec = 'occl'; continue
        if s.lower() == 'end': sec = None; continue
        if sec == 'occl':
            try: out.append(tuple(float(x) for x in s.replace(',', ' ').split()))
            except Exception: pass
    return out

def parse_ipl_bin(b):
    if b[:4] != b'bnry': return []
    n = struct.unpack_from('<I', b, 4)[0]; off = struct.unpack_from('<I', b, 28)[0]; out = []
    for i in range(n):
        x, y, z, qx, qy, qz, qw, mid, inter, lod = struct.unpack_from('<7f3i', b, off + i * 40)
        out.append(dict(id=mid, name=None, interior=inter, pos=(x, y, z), rot=(qx, qy, qz, qw), lod=lod))
    return out

def heading_of(rot):
    """the game's heading (rotation about z) of an IPL quaternion; tilt = how far its up axis is from vertical"""
    qx, qy, qz, qw = rot
                                                                                      
    qx, qy, qz = -qx, -qy, -qz
    r00 = 1 - 2 * (qy * qy + qz * qz); r10 = 2 * (qx * qy + qz * qw); r22 = 1 - 2 * (qx * qx + qy * qy)
    return math.atan2(r10, r00), math.acos(max(-1, min(1, r22)))

BOX_TRIS = [(0,2,1),(1,2,3),(4,5,6),(5,7,6),(0,1,4),(1,5,4),(2,6,3),(3,6,7),(0,4,2),(2,4,6),(1,3,5),(3,7,5)]
def parse_col_archive(b):
    """-> list of dict(name, bmin, bmax, sphere, v (n,3) float, f (m,3) int, surf (m,) int [light in bits 8..15], boxes (k,6) float, bsurf (k,4) u8, spheres (j,4) float, ssurf (j,4) u8)"""
    out = []; p = 0
    while p + 8 <= len(b) and b[p:p + 4] in (b'COLL', b'COL2', b'COL3', b'COL4'):
        ver = b[p:p + 4]; sz = struct.unpack_from('<I', b, p + 4)[0] + 8; r = b[p:p + sz]; p += sz
        name = r[8:30].split(b'\0')[0].decode('latin1').lower(); mid = struct.unpack_from('<H', r, 30)[0]
        try:
            boxes = []; bsurf = []; sphs = []; ssurf = []
            if ver == b'COLL':
                q = 32; rad, cx, cy, cz = struct.unpack_from('<4f', r, q); q += 16; bmin = struct.unpack_from('<3f', r, q); q += 12; bmax = struct.unpack_from('<3f', r, q); q += 12
                ns = struct.unpack_from('<I', r, q)[0]; q += 4
                for i in range(ns): rr, x, y, z = struct.unpack_from('<4f', r, q); sphs.append((x, y, z, rr)); ssurf.append(tuple(r[q + 16:q + 20])); q += 20
                q += 4                                        
                nb = struct.unpack_from('<I', r, q)[0]; q += 4
                for i in range(nb): boxes.append(struct.unpack_from('<6f', r, q)); bsurf.append(tuple(r[q + 24:q + 28])); q += 28
                nv = struct.unpack_from('<I', r, q)[0]; q += 4; v = np.frombuffer(r, '<f4', nv * 3, q).reshape(nv, 3).astype('f4'); q += nv * 12
                nf = struct.unpack_from('<I', r, q)[0]; q += 4; fa = np.frombuffer(r, '<u4', nf * 4, q).reshape(nf, 4) if nf else np.zeros((0, 4), 'u4')
                f = fa[:, :3].astype('i4'); surf = ((fa[:, 3] & 255) | (((fa[:, 3] >> 16) & 255) << 8)).astype('i4'); sph = (cx, cy, cz, rad)
            else:
                bmin = struct.unpack_from('<3f', r, 32); bmax = struct.unpack_from('<3f', r, 44); sph = struct.unpack_from('<4f', r, 56)
                ns, nb, nf = struct.unpack_from('<3H', r, 72); osph, obox, olin, ov, ot, opl = struct.unpack_from('<6I', r, 84)
                for i in range(ns): q = osph + 4 + i * 20; sphs.append(struct.unpack_from('<4f', r, q)); ssurf.append(tuple(r[q + 16:q + 20]))
                for i in range(nb): q = obox + 4 + i * 28; boxes.append(struct.unpack_from('<6f', r, q)); bsurf.append(tuple(r[q + 24:q + 28]))
                if nf:
                    fa = np.frombuffer(r, '<u2', nf * 4, ot + 4).reshape(nf, 4); f = fa[:, :3].astype('i4'); surf = fa[:, 3].astype('i4')
                    nv = int(f.max()) + 1; v = np.frombuffer(r, '<i2', nv * 3, ov + 4).reshape(nv, 3).astype('f4') / 128.
                else: f = np.zeros((0, 3), 'i4'); surf = np.zeros(0, 'i4'); v = np.zeros((0, 3), 'f4')
            out.append(dict(name=name, id=mid, bmin=bmin, bmax=bmax, sphere=sph, v=v, f=f, surf=surf, boxes=np.array(boxes, 'f4').reshape(-1, 6), bsurf=np.array(bsurf, 'u1').reshape(-1, 4),
                            spheres=np.array(sphs, 'f4').reshape(-1, 4), ssurf=np.array(ssurf, 'u1').reshape(-1, 4), ver=ver.decode()))
        except Exception as e:
            out.append(dict(name=name, id=mid, error=repr(e)))
    return out

def col_tris(c):
    """faces and boxes of a collision model as one triangle soup: v (n,3), f (m,3)"""
    v = c['v']; f = c['f']
    if len(c['boxes']):
        bv = []; bf = []
        for bx in c['boxes']:
            base = len(v) + len(bv)
            for k in range(8): bv.append((bx[3] if k & 1 else bx[0], bx[4] if k & 2 else bx[1], bx[5] if k & 4 else bx[2]))
            for t in BOX_TRIS: bf.append((base + t[0], base + t[1], base + t[2]))
        v = np.vstack([v, np.array(bv, 'f4')]); f = np.vstack([f, np.array(bf, 'i4')])
    return v, f

def build_cache(path=CACHE):
    img = Img(); ids = all_ide(); byname = {v[0]: k for k, v in ids.items()}
    inst = []; occl = []
    for root, _, files in os.walk(MAPS):
        for f in files:
            if f.lower().endswith('.ipl'):
                for it in parse_ipl_text(os.path.join(root, f)): it['src'] = f; inst.append(it)
                if not f.lower().endswith('int.ipl'):                                                                       
                    for o in parse_ipl_occl(os.path.join(root, f)): occl.append(o)
    for n in img.order:
        if n.endswith('.ipl'):
            for it in parse_ipl_bin(img.read(n)): it['src'] = n; it['name'] = ids.get(it['id'], ('?',))[0]; inst.append(it)
    cols = {}; errs = 0
    for n in img.order:
        if n.endswith('.col'):
            for c in parse_col_archive(img.read(n)):
                if 'error' in c: errs += 1; continue
                c['file'] = n; cols[c['name']] = c
    pickle.dump(dict(ids=ids, inst=inst, cols=cols, occl=occl), open(path, 'wb'), protocol=4)
    print('ide objects', len(ids), 'instances', len(inst), 'col models', len(cols), 'col errors', errs, 'occluders', len(occl))

def load_cache(path=CACHE):
    if not os.path.exists(path): build_cache(path)
    return pickle.load(open(path, 'rb'))

if __name__ == '__main__':
    if sys.argv[1] == 'index':
        img = Img(); import collections; c = collections.Counter(n.rsplit('.', 1)[-1] for n in img.order); s = collections.Counter()
        for n in img.order: s[n.rsplit('.', 1)[-1]] += img.ent[n][1]
        for k in c: print(k, c[k], s[k] >> 20, 'MB')
    elif sys.argv[1] == 'cache': build_cache()
