#!/usr/bin/env python3
"""SADestruction_model<id>.bin (written by F9 in the game) -> a model file for test/host_test, plus the blasts.
usage: dump_to_model.py SADestruction_model4550.bin out.bin [shots.txt]
The model is the object as it ORIGINALLY was; the blasts are given in its own coordinates (x y z type camx camy camz),
oldest first, and also become the model's test points."""
import sys, struct
import numpy as np

def main(src, dst, shots_path=None):
    d = open(src, 'rb').read()
    if d[:4] != b'SADD' or struct.unpack_from('<I', d, 4)[0] != 1: sys.exit('not a model file written by F9 (version 1)')
    model, flags = struct.unpack_from('<2I', d, 8); px, py, pz, c, s = struct.unpack_from('<5f', d, 16)
    nshot, snap_bytes, cnv, cnt, nsph = struct.unpack_from('<5I', d, 36)
    o = 64
    bounds = struct.unpack_from('<10f', d, o); o += 0x28                                                     
    shots = [struct.unpack_from('<3fI3fI', d, o + i * 32) for i in range(nshot)]; o += nshot * 32
    snap = d[o:o + snap_bytes]; o += snap_bytes
    cpos = np.frombuffer(d, '<f4', cnv * 3, o).reshape(-1, 3); o += cnv * 12
    ctri = np.frombuffer(d, '<u2', cnt * 3, o).reshape(-1, 3); o += cnt * 6
    caux = np.frombuffer(d, '<u2', cnt, o); o += cnt * 2
    o += nsph * 0x14
    nmat = struct.unpack_from('<I', d, o)[0]; o += 4
    names = [d[o + i * 32:o + i * 32 + 32].split(b'\0')[0].decode('latin1') for i in range(nmat)]
                                      
    nv, nt, nm, bits = struct.unpack_from('<4I', snap, 0); q = 32
    pos = np.frombuffer(snap, '<f4', nv * 3, q).reshape(-1, 3); q += nv * 12
    tri4 = np.frombuffer(snap, '<u2', nt * 4, q).reshape(-1, 4); q += nt * 8
    pre = np.full((nv, 4), 255, 'u1')
    if bits & 1: pre = np.frombuffer(snap, 'u1', nv * 4, q).reshape(-1, 4); q += nv * 4
    sets = (bits >> 1) & 3; uv = np.zeros((nv, 2), '<f4')
    if sets > 0: uv = np.frombuffer(snap, '<f4', nv * 2, q).reshape(-1, 2)
    q += sets * nv * 8
    if bits & 8: q += nv * 12
    night = None
    if bits & 16: night = np.frombuffer(snap, 'u1', nv * 4, q).reshape(-1, 4); q += nv * 4
                                                               
    def local(x, y, z): dx, dy = x - px, y - py; return (dx * c + dy * s, -dx * s + dy * c, z - pz)
    pts = np.array([local(*sh[0:3]) for sh in shots], '<f4').reshape(-1, 3)
    faces = np.zeros(cnt, dtype=[('t', '<u2', 3), ('s', 'u1'), ('l', 'u1')]); faces['t'] = ctri; faces['s'] = caux & 255; faces['l'] = caux >> 8
    with open(dst, 'wb') as g:
        g.write(b'GM02'); g.write(struct.pack('<6I', nv, nt, cnv, cnt, 1 if night is not None else 0, len(pts)))
        g.write(struct.pack('<10f', *bounds))
        g.write(pos.astype('<f4').tobytes()); g.write(uv.astype('<f4').tobytes()); g.write(pre.tobytes())
        if night is not None: g.write(night.tobytes())
        g.write(np.ascontiguousarray(tri4[:, :3]).tobytes()); g.write(np.ascontiguousarray(tri4[:, 3]).tobytes())
        g.write((cpos * 128).round().astype('<i2').tobytes()); g.write(faces.tobytes()); g.write(pts.tobytes())
    if shots_path:
        with open(shots_path, 'w') as g:
            for sh in shots:
                e = local(*sh[0:3]); cam = local(*sh[4:7]) if sh[7] else (0, 0, 0)
                g.write('%.3f %.3f %.3f %d %.3f %.3f %.3f %d\n' % (*e, sh[3], *cam, sh[7]))
    print('model %d (drawn %s back faces): visible mesh %d vertices / %d triangles, %d materials; collision %d / %d (boxes are triangles here), %d spheres; %d blasts' %
          (model, 'without' if flags & 0x40 else 'WITH', nv, nt, nm, cnv, cnt, nsph, nshot))
    print('textures:', ', '.join(n or '-' for n in names))

if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None)
