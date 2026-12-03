#!/usr/bin/env python3
"""Synthetic buildings, bridges and terrain for the collapse tests (GM02 format, as make_synthetic.py).
usage: make_structures.py outdir"""
import sys, struct, numpy as np
from pathlib import Path
out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)

class Mesh:
    def __init__(s): s.P = []; s.T = []; s.S = []; s.C = []; s.M = []                                                                                                
    def quad(s, a, b, c, d, surf, col, mat=0):
        o = len(s.P); s.P += [a, b, c, d]; s.C += [col] * 4; s.T += [[o, o + 1, o + 2], [o, o + 2, o + 3]]; s.S += [surf, surf]; s.M += [mat, mat]
    def box(s, x0, y0, z0, x1, y1, z1, surf, col, skip=(), mat=0, top=None, inward=False):
        """closed box seen from outside; skip: 0 -y, 1 +x, 2 +y, 3 -x, 4 top, 5 bottom"""
        c = [[x, y, z] for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        for f, q in enumerate([[0, 1, 5, 4], [1, 3, 7, 5], [3, 2, 6, 7], [2, 0, 4, 6], [4, 5, 7, 6], [0, 2, 3, 1]]):
            if f in skip: continue
            s.quad(*[c[i] for i in (q[::-1] if inward else q)], surf, (top if (f == 4 and top is not None) else col), mat)
    def grid(s, n, x0, y0, x1, y1, zf, surf, col):
        xs = np.linspace(x0, x1, n + 1); ys = np.linspace(y0, y1, n + 1); o = len(s.P)
        s.P += [[x, y, float(zf(x, y))] for y in ys for x in xs]; s.C += [col] * ((n + 1) * (n + 1))
        for j in range(n):
            for i in range(n):
                a = o + j * (n + 1) + i; b = a + 1; c = a + n + 1; d = c + 1; s.T += [[a, b, d], [a, d, c]]; s.S += [surf, surf]; s.M += [0, 0]

def write(name, col, pts, ren=None):
    """col: the collision mesh; ren: the visible mesh (default: the same)"""
    ren = ren or col
    pos = np.asarray(ren.P, 'f4'); tri = np.asarray(ren.T, 'u2'); nv, nt = len(pos), len(tri)
    uv = (pos[:, :2] / 8).astype('f4'); pre = np.zeros((nv, 4), 'u1'); pre[:, :3] = np.asarray(ren.C, 'u1'); pre[:, 3] = 255; night = (pre * 0.45).astype('u1'); night[:, 3] = 255
    cp = np.asarray(col.P, 'f4'); ctri = np.asarray(col.T, 'u2'); q = np.round(cp * 128).astype('<i2')
    ct = np.zeros((len(ctri), 8), 'u1'); ct[:, :6] = np.ascontiguousarray(ctri[:, [0, 2, 1]]).astype('<u2').view('u1').reshape(len(ctri), 6); ct[:, 6] = np.asarray(col.S, 'u1'); ct[:, 7] = 0x60
    allp = np.vstack([pos, cp]); bmin = allp.min(0); bmax = allp.max(0); cen = (bmin + bmax) / 2; rad = float(np.linalg.norm(allp - cen, axis=1).max())
    with open(out / (name + '.bin'), 'wb') as g:
        g.write(b'GM02'); g.write(struct.pack('<6I', nv, nt, len(q), len(ct), 1, len(pts)))
        g.write(struct.pack('<6f', *bmin, *bmax)); g.write(struct.pack('<4f', *cen, rad))
        g.write(pos.tobytes()); g.write(uv.tobytes()); g.write(pre.tobytes()); g.write(night.tobytes())
        g.write(tri.astype('<u2').tobytes()); g.write(np.asarray(ren.M, '<u2').tobytes()); g.write(q.tobytes()); g.write(ct.tobytes()); g.write(np.asarray(pts, '<f4').tobytes())

WALL = (186, 160, 128); ROOF = (96, 92, 90); GLASS = (52, 70, 96); GREY = (150, 150, 150); GRASS = (90, 130, 70); ROCK = (120, 105, 90); ROAD = (70, 70, 74)
def shell(m, x0, y0, z0, x1, y1, z1, surf=0, col=WALL):
    m.box(x0, y0, z0, x1, y1, z1, surf, col, skip=(5,), top=ROOF, mat=0)
def windows(m, x0, y0, z0, x1, y1, z1):
    """rows of windows in front of the four walls: drawn only, not in the collision"""
    for z in np.arange(z0 + 1.2, z1 - 1.8, 3.0):
        for x in np.arange(x0 + 1.5, x1 - 2.0, 3.0):
            m.quad([x, y0 - .05, z], [x + 1.6, y0 - .05, z], [x + 1.6, y0 - .05, z + 1.5], [x, y0 - .05, z + 1.5], 0, GLASS, 1)
            m.quad([x + 1.6, y1 + .05, z], [x, y1 + .05, z], [x, y1 + .05, z + 1.5], [x + 1.6, y1 + .05, z + 1.5], 0, GLASS, 1)
        for y in np.arange(y0 + 1.5, y1 - 2.0, 3.0):
            m.quad([x1 + .05, y, z], [x1 + .05, y + 1.6, z], [x1 + .05, y + 1.6, z + 1.5], [x1 + .05, y, z + 1.5], 0, GLASS, 1)
            m.quad([x0 - .05, y + 1.6, z], [x0 - .05, y, z], [x0 - .05, y, z + 1.5], [x0 - .05, y + 1.6, z + 1.5], 0, GLASS, 1)
def around(x0, y0, x1, y1, z, n):
    """n points on the foot of the walls, going round"""
    per = 2 * (x1 - x0 + y1 - y0); pts = []
    for k in range(n):
        d = (k * 0.618034 % 1.0) * per                                             
        if d < x1 - x0: pts.append([x0 + d, y0, z])
        elif d < x1 - x0 + y1 - y0: pts.append([x1, y0 + d - (x1 - x0), z])
        elif d < 2 * (x1 - x0) + y1 - y0: pts.append([x1 - (d - (x1 - x0) - (y1 - y0)), y1, z])
        else: pts.append([x0, y1 - (d - 2 * (x1 - x0) - (y1 - y0)), z])
    return pts

c = Mesh(); shell(c, -6, -5, 0, 6, 5, 6); r = Mesh(); shell(r, -6, -5, 0, 6, 5, 6); windows(r, -6, -5, 0, 6, 5, 6); r.box(2, 1, 6, 3, 2, 7.5, 0, (110, 60, 50))                             
write('house', c, around(-6, -5, 6, 5, 1.2, 10), r)
                                        
c = Mesh(); shell(c, -15, -10, 0, 15, 10, 30); r = Mesh(); shell(r, -15, -10, 0, 15, 10, 30); windows(r, -15, -10, 0, 15, 10, 30); r.box(-3, -3, 30, 3, 3, 33, 0, (120, 120, 125))
write('block', c, around(-15, -10, 15, 10, 1.5, 16), r)
                                                                                         
c = Mesh(); shell(c, -30, -20, 0, 30, 20, 12); write('hall', c, around(-30, -20, 30, 20, 1.5, 20))
        
c = Mesh(); shell(c, -3, -2.5, 0, 3, 2.5, 3); write('shed', c, around(-3, -2.5, 3, 2.5, 1.0, 6))
                                                 
c = Mesh(); c.box(-6, -5, 0, 6, 5, 6, 0, WALL, skip=(4, 5)); write('walls', c, around(-6, -5, 6, 5, 1.2, 12))
                                               
c = Mesh(); c.box(-30, -5, 10, 30, 5, 11.2, 1, ROAD)
PIL = [(-20, -3), (-20, 3), (20, -3), (20, 3)]
for x, y in PIL: c.box(x - 1, y - 1, 0, x + 1, y + 1, 10, 7, GREY)
write('viaduct', c, [[x + 1, y, 3.0] for x, y in PIL] + [[0, 0, 11.2], [5, 2, 11.2]])
                                                       
step = lambda x, y: 10 + 8 * np.clip((x - 0.0) / 0.5, 0, 1)
c = Mesh(); c.grid(40, -40, -40, 40, 40, step, 37, ROCK)
write('cliff', c, [[0.25, y, 14.0] for y in (-20, -15, -10, -5, 0, 5, 10, 15, 20, 25)] + [[0.25, y, 12.0] for y in (-22, -17, -12, -7, -2, 3, 8, 13)])
                                    
c = Mesh(); c.box(-6, -1.5, 0, -3, 1.5, 8, 35, ROCK); c.box(3, -1.5, 0, 6, 1.5, 8, 35, ROCK); c.box(-6, -1.5, 8, 6, 1.5, 10, 35, ROCK)
write('arch', c, [[-3, 0, 2], [3, 0, 2], [-6, 0, 3], [6, 0, 3], [-4.5, 1.5, 4], [4.5, -1.5, 4]])
                                                          
c = Mesh(); c.box(-6, -1.5, 0, -3, 1.5, 8, 7, GREY); c.box(3, -1.5, 0, 6, 1.5, 8, 7, GREY); c.box(-6, -1.5, 8, 6, 1.5, 10, 7, GREY)
write('gate', c, [[-3, 0, 2], [3, 0, 2], [-6, 0, 3], [6, 0, 3], [-4.5, 1.5, 4], [4.5, -1.5, 4]])
                                                                                    
c = Mesh(); c.grid(8, -30, -30, 30, 30, lambda x, y: 0.0, 9, GRASS); shell(c, -6, -5, 0, 6, 5, 6)
write('landhouse', c, around(-6, -5, 6, 5, 1.2, 10))
                                                                                                                              
c = Mesh(); c.grid(7, -30, -30, 9, 30, lambda x, y: 0.0, 9, GRASS); c.grid(4, 9, -30, 30, 30, lambda x, y: -15.0, 9, GRASS)
for y in range(-30, 30, 6): c.quad((9, y, -15), (9, y + 6, -15), (9, y + 6, 0), (9, y, 0), 9, GRASS)
shell(c, -6, -5, 0, 6, 5, 6)
write('edgehouse_void', c, around(-6, -5, 6, 5, 1.2, 10))                                                                         
                                                              
c = Mesh(); shell(c, -16, -5, 0, -4, 5, 6); shell(c, 4, -5, 0, 16, 5, 9)
write('twohouses', c, around(-16, -5, -4, 5, 1.2, 10))
                                                                    
c = Mesh(); c.box(-25, -4, 0, 25, 4, 6, 7, GREY, skip=(1, 3), inward=True)
write('tunnel', c, [[x, -4, 2.0] for x in (-20, -12, -4, 4, 12, 20)] + [[x, 4, 2.0] for x in (-16, -8, 0, 8, 16)])
                                                                                                                 
c = Mesh(); c.box(-25, -4, 3, 25, 4, 9, 7, GREY, skip=(1, 3), inward=True); c.box(-25, -4.4, 0, 25, -4, 3, 7, GREY); c.box(-25, 4, 0, 25, 4.4, 3, 7, GREY)
write('tunnelhigh', c, [[x, -4.4, 1.5] for x in (-20, -12, -4, 4, 12, 20)] + [[x, 4.4, 1.5] for x in (-16, -8, 0, 8, 16)])
                                                                                                                
c = Mesh(); c.box(-30, -5, 10, 30, 5, 11.2, 1, ROAD, skip=(4,))
for x, y in PIL: c.box(x - 1, y - 1, 0, x + 1, y + 1, 10, 7, GREY)
write('underbridge', c, [[x + 1, y, 3.0] for x, y in PIL] + [[0, 0, 11.2], [5, 2, 11.2]])
                                                                                                                               
c = Mesh(); c.grid(6, -20, -20, 20, 20, lambda x, y: 0.0, 7, GREY); r = Mesh(); r.grid(6, -20, -20, 20, 20, lambda x, y: 0.0, 7, GREY)
NB = 12
def bp(i, j): th = np.pi * j / (NB // 2); ph = 2 * np.pi * i / NB; return [2.5 * np.sin(th) * np.cos(ph), 2.5 * np.sin(th) * np.sin(ph), 2.5 - 2.5 * np.cos(th)]
for j in range(NB // 2):
    for i in range(NB): r.quad(bp(i, j), bp(i + 1, j), bp(i + 1, j + 1), bp(i, j + 1), 7, ROCK)                           
write('ball', c, [[2.6, 0, 2.5]], r)
                                                                              
c = Mesh(); c.box(-20, -6, 10, 20, 6, 11.2, 1, ROAD); write('deckonly', c, [[x, 0, 11.2] for x in (-15, -10, -5, 0, 5, 10, 15)])

c = Mesh(); shell(c, -10, -6, 0, 10, 6, 2.8); c.quad([-10, -6, 0.05], [10, -6, 0.05], [10, 6, 0.05], [-10, 6, 0.05], 0, GREY)
write('shop', c, around(-10, -6, 10, 6, 1.2, 12))
                                                                                                           
c = Mesh(); shell(c, -14, -5, 0, -2, 5, 6); shell(c, 1, -5, 0, 13, 5, 9)
write('closehouses', c, [[-2, y, 1.2] for y in (-4, -2.4, -0.8, 0.8, 2.4, 4)])
                                                                                 
c = Mesh(); shell(c, -6, -5, 0, 6, 5, 6)
c.box(-9.4, -8.4, 0, -9, 8.4, 4.4, 7, GREY); c.box(9, -8.4, 0, 9.4, 8.4, 4.4, 7, GREY); c.box(-9.4, -8.4, 0, 9.4, -8, 4.4, 7, GREY); c.box(-9.4, 8, 0, 9.4, 8.4, 4.4, 7, GREY)
write('yardhouse', c, around(-6, -5, 6, 5, 1.2, 10))
                                                                                  
c = Mesh(); shell(c, -15, -10, 0, 15, 10, 30); write('blockhigh', c, around(-15, -10, 15, 10, 14.0, 16))

c = Mesh(); c.box(-20, -6, 0, 20, 6, 1.6, 1, ROAD); c.box(-20, -6.4, 0, 20, -6, 4.5, 7, GREY); c.box(-20, 6, 0, 20, 6.4, 4.5, 7, GREY)
write('slab', c, [[x, y, 1.6] for x in (-15, -9, -3, 3, 9, 15) for y in (-3, 3)] + [[x, -6.4, 1.2] for x in (-16, -8, 0, 8, 16)] + [[x, 6.4, 1.2] for x in (-12, -4, 4, 12)])
                                                                         
c = Mesh(); shell(c, -6, -5, 0, 6, 5, 6); write('roofhit', c, [[-3, -2, 6], [0, 0, 6], [3, 2, 6], [-3, 2, 6], [3, -2, 6], [0, -2.5, 6], [-1.5, 0, 6], [1.5, 0, 6], [0, 2.5, 6], [-3, 0, 6], [3, 0, 6], [1.5, -2, 6], [-1.5, 2, 6], [1.5, 2, 6]])

c = Mesh(); shell(c, 0, -5, 0, 12, 5, 6)
r = Mesh(); shell(r, 0, -5, 0, 12, 5, 6); o = len(r.P); r.P += [[-40, -40, 0], [40, -40, 0], [0.45, 80, 0], [-40, -40, 0], [0.45, -80, 0], [40, -40, 0]]; r.C += [GREY] * 6; r.T += [[o, o + 1, o + 2], [o + 3, o + 4, o + 5]]; r.S += [4, 4]; r.M += [0, 0]
write('forecourt', c, around(0, -5, 12, 5, 1.2, 10), r)
                                                                                                                           
c = Mesh(); shell(c, -6, -5, -3, 6, 5, 6); write('sunkhouse', c, around(-6, -5, 6, 5, 1.2, 10))
                                                                    
c = Mesh(); shell(c, -15, -15, 0, 15, 15, 90); write('tower', c, around(-15, -15, 15, 15, 1.5, 16))
print("structures written to", out)

c = Mesh(); shell(c, -28, -5, 0, -16, 5, 6); shell(c, 10, -5, 0, 22, 5, 9)
write('farhouses', c, around(-28, -5, -16, 5, 1.2, 10))
                                                                                                               
c = Mesh(); shell(c, -20, -14, -2, 20, 14, 9)
write('openhall', c, around(-20, -14, 20, 14, 1.2, 14))
                                                                                                                                     
c = Mesh(); shell(c, -5, -5, 0, 5, 5, 40)
r = Mesh(); r.box(-5, -5, 0, 5, 5, 40, 0, WALL, skip=(4,))
write('bigwall', c, around(-5, -5, 5, 5, 1.2, 12), r)

c = Mesh(); c.box(-26, -20, -0.4, 26, 20, 0, 0, GREY); shell(c, -20, -14, 0, 20, 14, 9)
write('slabhall_void', c, around(-20, -14, 20, 14, 1.2, 14))

c = Mesh(); shell(c, -28, -5, 0, -16, 5, 6); shell(c, 10, -5, 0, 22, 5, 9)
r = Mesh(); r.box(-28, -5, 0, -16, 5, 6, 0, WALL, skip=(0, 5), top=ROOF); r.box(10, -5, 0, 22, 5, 9, 0, WALL, skip=(0, 5), top=ROOF)
r.quad([-28, -5, 0], [22, -5, 0], [22, -5, 6], [-28, -5, 6], 0, WALL); r.quad([10, -5, 6], [22, -5, 6], [22, -5, 9], [10, -5, 9], 0, WALL)
write('farfront', c, around(-28, -5, -16, 5, 1.2, 10), r)
                                                                                                                     
c = Mesh(); shell(c, -15, -10, 0, 15, 10, 12)
write('onewallblock', c, [[x, -10, z] for z in (1.5, 4.5) for x in (-11, -5.5, 0, 5.5, 11)] + [[x, -10, 7.5] for x in (-8, 0, 8)])
