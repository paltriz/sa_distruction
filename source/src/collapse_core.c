 

#ifndef CL_CORE_INCLUDED
#define CL_CORE_INCLUDED

#define CL_MAX_VOX 262144u
#define CL_MAX_COL 16384u
#define CL_MAX_LOS 2500u          
#define CL_MAX_STRUCT 250u
#define CL_MAX_FRAG 6000u
#define CL_STATIC_FRAG CL_MAX_FRAG
#define CL_CELL_MIN 1.5f
#define CL_CELL_MAX 4.0f
#define CL_MARGIN 7u              
#define CL_RUBBLE 0.45f          
#define CL_HEAP_MAX 10.f        
#define CL_TALL 2.2f              
#define CL_ISLAND 12u             
#define CL_HITS_PERCENT 100u      
#define CL_WHOLE 1e9f
#define CL_V_STATIC 0xFFFFu
#define CL_V_HEAP 0xFFFEu

typedef struct { Vec3 lo; float cell; U32 nx, ny, nz; } ClGrid;
typedef float (*ClBelow)(Vec3 p, float reach);      

static ClGrid cl_g;
static U8 cl_lab[CL_MAX_VOX];             
static float cl_gz[CL_MAX_COL];           
static float cl_zmin[CL_MAX_COL], cl_ztop[CL_MAX_COL];       
static U8 cl_cf[CL_MAX_COL];              
static U8 cl_cs[CL_MAX_COL];              
static U8 cl_b0[CL_MAX_COL], cl_b1[CL_MAX_COL];              
static U8 cl_nat[CL_MAX_COL], cl_art[CL_MAX_COL];            
static U32 cl_nStruct;
static int cl_lenient;                    
static U8 cl_fall[256];                   
static U32 cl_stack[CL_MAX_VOX];
static U8 cl_tmp[CL_MAX_COL]; static U16 cl_ulIdx[CL_MAX_COL + 2u * CL_MAX_COL / 64u]; static float cl_ulz[CL_MAX_COL];       

static U32 cl_vi(U32 i, U32 j, U32 k) { return (k * cl_g.ny + j) * cl_g.nx + i; }
static U32 cl_ci(U32 i, U32 j) { return j * cl_g.nx + i; }
static int cl_cell_of(Vec3 p, int* i, int* j, int* k) {
    float fx = (p.x - cl_g.lo.x) / cl_g.cell, fy = (p.y - cl_g.lo.y) / cl_g.cell, fz = (p.z - cl_g.lo.z) / cl_g.cell;
    if (!(fx >= 0.f && fy >= 0.f && fz >= 0.f)) return 0;
    *i = (int)fx; *j = (int)fy; *k = (int)fz;
    return *i < (int)cl_g.nx && *j < (int)cl_g.ny && *k < (int)cl_g.nz;
}
static U32 cl_hash(U32 a, U32 b, U32 c) {
    U32 h = (a + 0x9E3779B1u) * 0x85EBCA6Bu; h ^= h >> 13; h = (h ^ (b + 0x7F4A7C15u)) * 0xC2B2AE35u; h ^= h >> 16; h = (h ^ (c + 0x165667B1u)) * 0x27D4EB2Fu; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12;
    return h;
}
static float cl_rnd(U32 h) { return (float)(h & 0xFFFFu) / 65535.f; }       
static float cl_abs(float a) { return a < 0.f ? -a : a; }
static float cl_atan(float x) {       
    float a = cl_abs(x), r = a <= 1.f ? a * (0.7853982f + 0.273f * (1.f - a)) : 1.5707963f - (1.f / a) * (0.7853982f + 0.273f * (1.f - 1.f / a));
    return x < 0.f ? -r : r;
}

static int cl_grid_setup(Vec3 lo, Vec3 hi) {
    float cell = CL_CELL_MIN, fx = 0.f, fy = 0.f, fz = 0.f; U32 it;
    if (!(hi.x >= lo.x && hi.y >= lo.y && hi.z >= lo.z)) return 0;
    for (it = 0; it < 16u; it++) {
        fx = (hi.x - lo.x) / cell + (float)(2u * CL_MARGIN + 1u); fy = (hi.y - lo.y) / cell + (float)(2u * CL_MARGIN + 1u); fz = (hi.z - lo.z) / cell + 3.f;
        if (fx * fy <= (float)CL_MAX_COL && fx * fy * fz <= (float)CL_MAX_VOX && fz <= 250.f) break;
        cell *= 1.2f;
    }
    if (it == 16u || cell > CL_CELL_MAX) return 0;
    cl_g.cell = cell; cl_g.nx = (U32)fx; cl_g.ny = (U32)fy; cl_g.nz = (U32)fz;
    cl_g.lo.x = lo.x - (float)CL_MARGIN * cell; cl_g.lo.y = lo.y - (float)CL_MARGIN * cell; cl_g.lo.z = lo.z - cell;
    return 1;
}

static float cl_vlo[CL_MAX_VOX], cl_vhi[CL_MAX_VOX];       
static void cl_voxelize(const GmMesh* m, const U8* natural) {
    U32 t, i, j, n, pass, nc = cl_g.nx * cl_g.ny;
    memset(cl_lab, 0, cl_g.nx * cl_g.ny * cl_g.nz);
    for (i = 0; i < cl_g.nx * cl_g.ny * cl_g.nz; i++) { cl_vlo[i] = 1e30f; cl_vhi[i] = -1e30f; }
    for (i = 0; i < nc; i++) { cl_zmin[i] = 1e30f; cl_ztop[i] = -1e30f; cl_cf[i] = 0; cl_cs[i] = 0; cl_gz[i] = 0.f; cl_nat[i] = cl_art[i] = 0; }
    for (pass = 0; pass < 2u; pass++) {
        if (pass == 1u) {       
            U32 k;
            for (j = 0; j < cl_g.ny; j++) for (i = 0; i < cl_g.nx; i++) {
                U32 c = cl_ci(i, j);
                for (k = 0; k < cl_g.nz && !cl_lab[cl_vi(i, j, k)]; k++) { }
                if (k == cl_g.nz) continue;
                cl_b0[c] = (U8)k;

                while (k + 1u < cl_g.nz && cl_lab[cl_vi(i, j, k + 1u)]) {
                    U32 lo_ = cl_vi(i, j, k), up = cl_vi(i, j, k + 1u);
                    if (cl_lab[lo_] != 0xFF && cl_lab[up] != 0xFF && cl_vlo[up] - cl_vhi[lo_] > (0.6f * cl_g.cell + 0.1f > 2.2f ? 0.6f * cl_g.cell + 0.1f : 2.2f)) break;
                    k++;
                }
                cl_b1[c] = (U8)k; cl_cf[c] = 1;
            }
        }
        for (t = 0; t < m->nt; t++) {
            Vec3 a = m->pos[m->tri[t * 3]], b = m->pos[m->tri[t * 3 + 1]], c = m->pos[m->tri[t * 3 + 2]], nr = gm_cross(gm_sub(b, a), gm_sub(c, a));
            float l = gm_sqrt(gm_dot(nr, nr)), e2 = gm_dist2(a, b), f; int steep = l > 1e-9f && cl_abs(nr.z) < 0.5f * l, plumb = l > 1e-9f && cl_abs(nr.z) < 0.12f * l;       
            f = gm_dist2(b, c); if (f > e2) e2 = f; f = gm_dist2(c, a); if (f > e2) e2 = f;
            n = (U32)(gm_sqrt(e2) / (0.45f * cl_g.cell)) + 1u; if (n > 700u) n = 700u;
            for (i = 0; i <= n; i++) for (j = 0; i + j <= n; j++) {
                float u = (float)i / (float)n, v = (float)j / (float)n; Vec3 p; int ci, cj, ck; U32 idx, col;
                p.x = a.x + (b.x - a.x) * u + (c.x - a.x) * v; p.y = a.y + (b.y - a.y) * u + (c.y - a.y) * v; p.z = a.z + (b.z - a.z) * u + (c.z - a.z) * v;
                if (!cl_cell_of(p, &ci, &cj, &ck)) continue;
                idx = cl_vi((U32)ci, (U32)cj, (U32)ck); col = cl_ci((U32)ci, (U32)cj);
                if (!pass) { if (steep) cl_lab[idx] = 0xFF; else if (!cl_lab[idx]) cl_lab[idx] = 0xFE; if (p.z < cl_zmin[col]) cl_zmin[col] = p.z; if (p.z < cl_vlo[idx]) cl_vlo[idx] = p.z; if (p.z > cl_vhi[idx]) cl_vhi[idx] = p.z; }
                else if ((cl_cf[col] & 1u) && (U32)ck >= cl_b0[col] && (U32)ck <= cl_b1[col]) {
                    if (p.z > cl_ztop[col]) cl_ztop[col] = p.z;
                    if (steep) { U8* cnt = (!plumb || (natural && natural[m->aux[t] & 0xFFu])) ? &cl_nat[col] : &cl_art[col]; if (*cnt < 255u) (*cnt)++; }
                }
            }
        }
    }
}
static U32 cl_count_columns(void) { U32 i, n = 0; for (i = 0; i < cl_g.nx * cl_g.ny; i++) if (cl_cf[i] & 1u) n++; return n; }

static float cl_seaZ = -1e30f;       
static float cl_belowZ = -1e30f;     
static U32 cl_dDeep; static U32 cl_dCols, cl_dGround, cl_dFoot, cl_dCand, cl_dSup, cl_dHang, cl_dArt, cl_dNat;       
static void cl_ground(ClBelow below) {
    U32 i, j, n = cl_count_columns(), st = 1;
    while (n / (st * st) > CL_MAX_LOS) st++;
    for (j = 0; j < cl_g.ny; j += st) for (i = 0; i < cl_g.nx; i += st) {
        U32 a, b, pc = 0xFFFFFFFFu; Vec3 p; float d = -1.f, pz = 0.f;
        for (b = j; b < j + st && b < cl_g.ny && pc == 0xFFFFFFFFu; b++) for (a = i; a < i + st && a < cl_g.nx; a++) if (cl_cf[cl_ci(a, b)] & 1u) { pc = cl_ci(a, b); break; }
        if (pc == 0xFFFFFFFFu) continue;
        p.x = cl_g.lo.x + ((float)(pc % cl_g.nx) + 0.5f) * cl_g.cell; p.y = cl_g.lo.y + ((float)(pc / cl_g.nx) + 0.5f) * cl_g.cell; p.z = pz = cl_zmin[pc] - 0.05f;
        d = below(p, 300.f);
        for (b = j; b < j + st && b < cl_g.ny; b++) for (a = i; a < i + st && a < cl_g.nx; a++) {
            U32 c = cl_ci(a, b); float gap;
            if (!(cl_cf[c] & 1u)) continue;
            if (d < 0.f) { if (cl_belowZ > -1e29f && cl_zmin[c] > cl_belowZ + 2.f) { cl_cf[c] |= 8u; cl_gz[c] = cl_belowZ; } else { cl_cf[c] |= 2u; cl_gz[c] = cl_zmin[c]; } continue; }        
            gap = cl_zmin[c] - 0.05f - (pz - d);
            if (gap < 0.f) { cl_cf[c] |= 2u; cl_gz[c] = cl_zmin[c]; continue; }      
            cl_gz[c] = pz - d; cl_cf[c] |= 8u; if (gap < 0.75f) cl_cf[c] |= 2u;
        }
    }

    cl_dCols = n; cl_dGround = 0; cl_dFoot = 0;
    for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_cf[i] & 3u) == 3u) cl_dGround++;

    { U32 nm = 0, nd = 0;
      for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_cf[i] & 9u) == 9u && !(cl_cf[i] & 2u)) { nm++; if (cl_gz[i] < cl_seaZ || cl_zmin[i] - cl_gz[i] > 25.f) nd++; }
      cl_dDeep = nm >= 8u && nd * 2u > nm; }
    if (!cl_dGround && cl_lenient < 2) {       
        float low = 1e30f; U32 k;
        for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_cf[i] & 1u) && cl_zmin[i] < low) low = cl_zmin[i];
        for (i = 0; i < cl_g.nx * cl_g.ny; i++) {
            U32 steep = 0, len;
            if (!(cl_cf[i] & 1u) || cl_zmin[i] >= low + 0.75f || cl_ztop[i] - cl_zmin[i] < CL_TALL) continue;
            len = (U32)cl_b1[i] - cl_b0[i] + 1u;
            for (k = cl_b0[i]; k <= cl_b1[i]; k++) if (cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, k)] == 0xFF) steep++;
            if (steep * 2u >= len) cl_dFoot++;
        }
        if (cl_dFoot >= 3u) {

            for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_cf[i] & 1u) && cl_zmin[i] < low + 0.75f) { cl_cf[i] |= 2u; if (!cl_dDeep || !(cl_cf[i] & 8u)) cl_gz[i] = cl_zmin[i]; }
             
            if (!cl_dDeep) for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_cf[i] & 1u) && !(cl_cf[i] & 2u) && cl_gz[i] < low) cl_gz[i] = low;
        } else cl_dFoot = 0;
    }
}

#define CL_VOID 32u
static float cl_ref[CL_MAX_COL]; static U8 cl_hq[CL_MAX_COL]; static U32 cl_dVoid;
static int cl_is_wall(U32 c) {
    U32 k, steep = 0, len = (U32)cl_b1[c] - cl_b0[c] + 1u;
    if (cl_ztop[c] - cl_zmin[c] < CL_TALL) return 0;
    for (k = cl_b0[c]; k <= cl_b1[c]; k++) if (cl_lab[cl_vi(c % cl_g.nx, c / cl_g.nx, k)] == 0xFF) steep++;
    return steep * 2u >= len;
}

#ifdef HOST_TEST
static int cl_dbgHang;
#endif
static U16 cl_plate[CL_MAX_COL]; static U16 cl_plOk[CL_MAX_COL], cl_plAll[CL_MAX_COL]; static U8 cl_plWeak[CL_MAX_COL];
#define CL_ANNEX 6.f       
static float cl_col_top(U32 c) {       
    U32 k = cl_g.nz;
    while (k-- > 0u) if (cl_lab[cl_vi(c % cl_g.nx, c / cl_g.nx, k)]) return cl_g.lo.z + (float)(k + 1u) * cl_g.cell;
    return -1e30f;
}
static void cl_hanging(void) {
    const U32 nx = cl_g.nx, ny = cl_g.ny, nc = nx * ny; U32 c, head = 0, tail = 0, n, nPlates = 0; int di, dj, again;
    cl_dVoid = 0;
     
    for (c = 0; c < nc; c++) {
        cl_hq[c] = 0; cl_ref[c] = 0.f; cl_plate[c] = 0;
        if (!(cl_cf[c] & 1u)) continue;
        if ((cl_cf[c] & 10u) == 2u && !cl_is_wall(c)) cl_hq[c] = 2;
        else if (!(cl_cf[c] & 2u)) cl_hq[c] = 3;
    }
     
    for (c = 0; c < nc; c++) {
        U32 top = 0, q, rim = 0, drop = 0, maybe = 0, abut = 0; float zlo = 1e30f, zhi = -1e30f; int weak = 0;
        if (cl_hq[c] != 2u && cl_hq[c] != 3u) continue;
        cl_stack[top++] = c; cl_hq[c] += 2u;                                   
        for (q = 0; q < top; q++) {
            U32 p = cl_stack[q], pi = p % nx, pj = p / nx; int edge = 0;
            int leans = 0;
            if (cl_hq[p] == 4u) maybe++;
            if (cl_zmin[p] < zlo) zlo = cl_zmin[p]; if (cl_zmin[p] > zhi) zhi = cl_zmin[p];
            for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
                int a = (int)pi + di, b = (int)pj + dj;
                if (!di && !dj) continue;
                if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) { edge = 1; continue; }
                n = cl_ci((U32)a, (U32)b);
                if (cl_hq[n] == 4u || cl_hq[n] == 5u) continue;
                 
                if ((cl_cf[n] & 1u) && cl_zmin[n] <= cl_zmin[p] - CL_TALL && cl_col_top(n) >= cl_zmin[p] + CL_TALL) leans = 1;
                if ((cl_hq[n] == 2u || cl_hq[n] == 3u) && cl_abs(cl_zmin[n] - cl_zmin[p]) <= 1.5f) { cl_hq[n] += 2u; cl_stack[top++] = n; continue; }
                if (!di || !dj) edge = 1;
            }
            abut += (U32)leans;
            if (!edge) continue;
            rim++;
             
            { int found = 0;
              for (dj = -2; dj <= 2 && !found; dj++) for (di = -2; di <= 2; di++) {
                  int a = (int)pi + di, b = (int)pj + dj;
                  if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue;
                  n = cl_ci((U32)a, (U32)b);
                  if ((cl_cf[n] & 1u) ? cl_zmin[n] <= cl_zmin[p] - CL_TALL : ((cl_cf[n] & 16u) && cl_gz[n] <= cl_zmin[p] - CL_TALL)) { found = 1; break; }       
              }
              drop += (U32)found; }
        }

        if (maybe && !(drop * 10u >= rim * 6u && drop >= 3u) && zhi - zlo <= 1.5f && (abut >= 3u || (drop >= 3u && drop * 3u >= rim))) weak = 1;
#ifdef HOST_TEST
        if (cl_dbgHang && top >= 12u) { extern int printf(const char*, ...); printf("PLATE at column (%u,%u): %u columns (%u with nothing under them), rim %u, drop along %u, leans against a taller part at %u, level %.1f..%.1f -> %s\n", c % nx, c / nx, top, maybe, rim, drop, abut, zlo, zhi, !maybe ? "hangs anyway" : (drop * 10u >= rim * 6u && drop >= 3u) ? "roof (drop)" : weak ? "roof if high enough (leans)" : "ground"); }
#endif
        if (maybe && ((drop * 10u >= rim * 6u && drop >= 3u) || weak) && nPlates < 65534u) { nPlates++; cl_plWeak[nPlates] = (U8)weak; } else maybe = 0;
        for (q = 0; q < top; q++) {
            U32 p = cl_stack[q];
            if (cl_hq[p] == 4u && maybe) { cl_hq[p] = 7u; cl_plate[p] = (U16)nPlates; } else cl_hq[p] = 6u;
        }
    }
    if (!nPlates) return;
     
    do {
        again = 0;
        for (c = 0; c < nc; c++) {
            int on = 0;
            if (cl_hq[c] || (cl_cf[c] & 11u) != 3u) continue;                 
            for (dj = -1; dj <= 1 && !on; dj++) for (di = -1; di <= 1; di++) {
                int a = (int)(c % nx) + di, b = (int)(c / nx) + dj;
                if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue;
                n = cl_ci((U32)a, (U32)b);
                if ((cl_hq[n] == 7u || cl_hq[n] == 8u) && cl_abs(cl_zmin[n] - cl_zmin[c]) <= 1.5f) { on = 1; break; }
            }
            if (on) { cl_hq[c] = 8u; again = 1; }
        }
    } while (again);

    for (c = 0; c < nc; c++) {
        if (!(cl_cf[c] & 1u) || cl_hq[c] == 7u || cl_hq[c] == 8u) continue;
        if (cl_cf[c] & 8u) cl_ref[c] = cl_gz[c];
        else if (cl_cf[c] & 2u) cl_ref[c] = cl_zmin[c];
        else continue;
        cl_tmp[c] = 1; cl_stack[tail++] = c;
    }
    for (c = 0; c < nc; c++) if (!(cl_cf[c] & 1u) || cl_hq[c] == 7u || cl_hq[c] == 8u || !((cl_cf[c] & 8u) || (cl_cf[c] & 2u))) cl_tmp[c] = 0;
    if (!tail) return;                                                         
    while (head < tail) {
        U32 q = cl_stack[head++], qi = q % nx, qj = q / nx;
        for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
            int a = (int)qi + di, b = (int)qj + dj;
            if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue;
            n = cl_ci((U32)a, (U32)b);
            if (cl_tmp[n] || !(cl_cf[n] & 1u)) continue;
            cl_tmp[n] = 1; cl_ref[n] = cl_ref[q]; cl_stack[tail++] = n;
        }
    }
     
    for (c = 0; c <= nPlates; c++) cl_plOk[c] = cl_plAll[c] = 0;
    for (c = 0; c < nc; c++) if (cl_hq[c] == 7u) { U16 pl = cl_plate[c]; if (cl_plAll[pl] < 65535u) cl_plAll[pl]++; if (cl_tmp[c] && (cl_plWeak[pl] ? cl_zmin[c] > cl_ref[c] + CL_ANNEX && cl_ref[c] > cl_seaZ : cl_zmin[c] > cl_ref[c] + CL_TALL) && cl_plOk[pl] < 65535u) cl_plOk[pl]++; }
    for (c = 0; c < nc; c++) {
        if (cl_hq[c] == 7u) { U16 pl = cl_plate[c]; if (!(cl_tmp[c] && (U32)cl_plOk[pl] * 2u > (U32)cl_plAll[pl])) continue; }
        else if (cl_hq[c] == 8u) { if (!(cl_tmp[c] && cl_zmin[c] > cl_ref[c] + CL_TALL)) continue; }
        else continue;
        cl_cf[c] = (U8)((cl_cf[c] & ~2u) | CL_VOID); cl_gz[c] = cl_ref[c] < cl_zmin[c] ? cl_ref[c] : cl_zmin[c]; cl_dVoid++;
    }
#ifdef HOST_TEST
    if (cl_dbgHang) { extern int printf(const char*, ...); U32 pl; for (pl = 1; pl <= nPlates; pl++) if (cl_plAll[pl] >= 12u) printf("PLATE %u%s: %u of %u columns lie high enough above the level it stands on -> %s\n", pl, cl_plWeak[pl] ? " (leans)" : "", cl_plOk[pl], cl_plAll[pl], (U32)cl_plOk[pl] * 2u > (U32)cl_plAll[pl] ? "ROOF" : "ground"); }
#endif
    memset(cl_tmp, 0, nc);
}
 
static void cl_unhang(void) {
    U32 c;
    for (c = 0; c < cl_g.nx * cl_g.ny; c++)
        if ((cl_cf[c] & CL_VOID) && cl_lab[cl_vi(c % cl_g.nx, c / cl_g.nx, cl_b0[c])] == 1u) { cl_cf[c] = (U8)((cl_cf[c] & ~CL_VOID) | 2u); cl_gz[c] = cl_zmin[c]; if (cl_dVoid) cl_dVoid--; }
}

#ifdef HOST_TEST
static U32 cl_dbgStat[256][7];       
#endif
static U32 cl_classify(void) {
    const U32 nx = cl_g.nx, ny = cl_g.ny, nz = cl_g.nz, nvox = nx * ny * nz; U32 i, j, k, c, s = 0, v;
    cl_hanging();
    for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) {
        U32 len, steep = 0;
        c = cl_ci(i, j);
        if (!(cl_cf[c] & 1u)) continue;
        len = (U32)cl_b1[c] - cl_b0[c] + 1u;
        for (k = cl_b0[c]; k <= cl_b1[c]; k++) if (cl_lab[cl_vi(i, j, k)] == 0xFF) steep++;
        if ((cl_cf[c] & 2u) && !(cl_ztop[c] - cl_zmin[c] >= CL_TALL && steep * 2u >= len))
            for (k = cl_b0[c]; k <= cl_b1[c]; k++) cl_lab[cl_vi(i, j, k)] = 1;
    }

    for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) {
        int di, dj, step = 0;
        c = cl_ci(i, j);
        if (!(cl_cf[c] & 1u) || cl_lab[cl_vi(i, j, cl_b0[c])] == 1u) continue;
        for (dj = -1; dj <= 1 && !step; dj++) for (di = -1; di <= 1; di++) {
            int a = (int)i + di, b = (int)j + dj; U32 nc;
            if ((!di && !dj) || a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue;
            nc = cl_ci((U32)a, (U32)b);
            if (!(cl_cf[nc] & 1u) || cl_lab[cl_vi((U32)a, (U32)b, cl_b0[nc])] != 1u) continue;
            if ((U32)cl_b1[nc] + 1u >= cl_b1[c] && cl_b0[nc] <= (U32)cl_b1[c] + 1u && cl_b0[nc] > cl_b0[c]) { step = 1; break; }       
        }
        if (step) cl_tmp[c] = 2; else cl_tmp[c] = 0;
    }
    for (c = 0; c < nx * ny; c++) if ((cl_cf[c] & 1u) && cl_lab[cl_vi(c % nx, c / nx, cl_b0[c])] != 1u && cl_tmp[c] == 2u) for (k = cl_b0[c]; k <= cl_b1[c]; k++) cl_lab[cl_vi(c % nx, c / nx, k)] = 1;
    for (v = 0; v < nvox; v++) if (cl_lab[v] >= 0xFEu) cl_lab[v] = 0xFF;
     
    memset(cl_tmp, 0, nx * ny);
    for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) {
        U32 n = 0, top = 0, q; int touches = 0;
        c = cl_ci(i, j);
        if (cl_tmp[c] || !(cl_cf[c] & 1u) || cl_lab[cl_vi(i, j, cl_b0[c])] != 1u) continue;
        cl_stack[top++] = c; cl_tmp[c] = 1;
        while (n < top) {
            U32 cc = cl_stack[n++], ci = cc % nx, cj = cc / nx; int di, dj, dk;
            for (k = cl_b0[cc]; k <= cl_b1[cc] && !touches; k++)
                for (dk = -1; dk <= 1 && !touches; dk++) for (dj = -1; dj <= 1 && !touches; dj++) for (di = -1; di <= 1; di++) {
                    int a = (int)ci + di, b = (int)cj + dj, e = (int)k + dk;
                    if (a < 0 || b < 0 || e < 0 || a >= (int)nx || b >= (int)ny || e >= (int)nz) continue;
                    if (cl_lab[cl_vi((U32)a, (U32)b, (U32)e)] == 0xFFu) { touches = 1; break; }
                }
            for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
                int a = (int)ci + di, b = (int)cj + dj; U32 nc;
                if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue;
                nc = cl_ci((U32)a, (U32)b);
                if (cl_tmp[nc] || !(cl_cf[nc] & 1u) || cl_lab[cl_vi((U32)a, (U32)b, cl_b0[nc])] != 1u) continue;
                cl_tmp[nc] = 1; cl_stack[top++] = nc;
            }
        }
        if (top < CL_ISLAND && touches)
            for (q = 0; q < top; q++) { U32 cc = cl_stack[q]; for (k = cl_b0[cc]; k <= cl_b1[cc]; k++) cl_lab[cl_vi(cc % nx, cc / nx, k)] = 0xFF; }
    }
     
    for (v = 0; v < nvox; v++) {
        U32 top = 0; U8 lab;
        if (cl_lab[v] != 0xFFu) continue;
        lab = (U8)(s < CL_MAX_STRUCT ? 2u + s : 1u);
        if (s < CL_MAX_STRUCT) s++;
        cl_lab[v] = lab; cl_stack[top++] = v;
        while (top) {
            U32 w = cl_stack[--top], wi = w % nx, wj = (w / nx) % ny, wk = w / (nx * ny); int di, dj, dk;
            for (dk = -1; dk <= 1; dk++) for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
                int a = (int)wi + di, b = (int)wj + dj, e = (int)wk + dk; U32 x;
                if (a < 0 || b < 0 || e < 0 || a >= (int)nx || b >= (int)ny || e >= (int)nz) continue;
                x = cl_vi((U32)a, (U32)b, (U32)e);
                if (cl_lab[x] == 0xFFu) { cl_lab[x] = lab; cl_stack[top++] = x; }
            }
        }
    }
    for (c = 0; c < nx * ny; c++) {
        U8 l;
        if ((cl_cf[c] & 3u) != 3u) continue;
        l = cl_lab[cl_vi(c % nx, c / nx, cl_b0[c])];
        if (l >= 2u) { cl_cf[c] |= 4u; cl_cs[c] = l; }
    }
    cl_nStruct = s;
     
    {
        static U32 sup[256], hang[256], nat[256], art[256], hangc[256]; static float suph[256]; static U8 seen[256]; U32 kept = 0, l;
        memset(sup, 0, sizeof(sup)); memset(hang, 0, sizeof(hang)); memset(nat, 0, sizeof(nat)); memset(art, 0, sizeof(art)); memset(hangc, 0, sizeof(hangc)); memset(suph, 0, sizeof(suph));
        for (c = 0; c < nx * ny; c++) {
            U32 prev = 0;
            if (!(cl_cf[c] & 1u)) continue;
            if (cl_cf[c] & 4u) { sup[cl_cs[c]]++; nat[cl_cs[c]] += cl_nat[c]; art[cl_cs[c]] += cl_art[c]; suph[cl_cs[c]] += cl_ztop[c] - cl_zmin[c]; }
            memset(seen, 0, sizeof(seen));
            for (k = 0; k < nz; k++) {
                l = cl_lab[cl_vi(c % nx, c / nx, k)];
                if (l < 2u || ((cl_cf[c] & 4u) && k >= cl_b0[c] && k <= cl_b1[c])) { prev = 0; continue; }
                if (l != prev) hang[l]++;
                if (!seen[l]) { seen[l] = 1; hangc[l]++; }
                prev = l;
            }
        }
        cl_dCand = s; cl_dSup = cl_dHang = cl_dArt = cl_dNat = 0;
#ifdef HOST_TEST
        for (l = 2; l < 2u + s; l++) { cl_dbgStat[l][0] = sup[l]; cl_dbgStat[l][1] = hang[l]; cl_dbgStat[l][2] = hangc[l]; cl_dbgStat[l][3] = art[l]; cl_dbgStat[l][4] = nat[l]; cl_dbgStat[l][5] = (U32)suph[l]; cl_dbgStat[l][6] = 0; }
#endif
        for (l = 2; l < 2u + s; l++) {

#ifdef HOST_TEST
            if ((cl_lenient >= 2 && sup[l] + hangc[l] >= 4u) || (sup[l] >= 3u && hang[l] >= 2u && hang[l] * 10u >= sup[l] * 3u && (hangc[l] <= sup[l] * 60u || (suph[l] >= 6.f * (float)sup[l] && hangc[l] <= sup[l] * 400u)) && (cl_lenient || art[l] >= 2u * nat[l]))) cl_dbgStat[l][6] = 1;
#endif
            if (cl_lenient >= 2 && sup[l] + hangc[l] >= 4u) { kept++; continue; }
            if (sup[l] >= 3u && hang[l] >= 2u && hang[l] * 10u >= sup[l] * 3u && (hangc[l] <= sup[l] * 60u || (suph[l] >= 6.f * (float)sup[l] && hangc[l] <= sup[l] * 400u)) && (cl_lenient || art[l] >= 2u * nat[l])) { kept++; continue; }
            if (sup[l] + hang[l] > cl_dSup + cl_dHang) { cl_dSup = sup[l]; cl_dHang = hang[l]; cl_dArt = art[l]; cl_dNat = nat[l]; }
            sup[l] = 0;
        }
        for (v = 0; v < nvox; v++) if (cl_lab[v] >= 2u && !sup[cl_lab[v]]) cl_lab[v] = 1;
        for (c = 0; c < nx * ny; c++) if ((cl_cf[c] & 4u) && !sup[cl_cs[c]]) { cl_cf[c] &= (U8)~4u; cl_cs[c] = 0; }
        cl_unhang();
        return kept;
    }
}

static void cl_integrity(U32 lab, const Vec3* hc, const float* hr, U32 nh, U32* total, U32* outer, U32* cut) {
    const U32 nx = cl_g.nx, ny = cl_g.ny; U32 c, h, tot = 0, out = 0, cu = 0; float cell = cl_g.cell;
    for (c = 0; c < nx * ny; c++) {
        float cx, cy, z0, z1; int hit = 0;
        if (!(cl_cf[c] & 4u) || cl_cs[c] != lab) continue;
        tot++;
        { U32 i = c % nx, j = c / nx;
          if (!i || !j || i + 1u >= nx || j + 1u >= ny || !((cl_cf[c - 1u] & 4u) && cl_cs[c - 1u] == lab) || !((cl_cf[c + 1u] & 4u) && cl_cs[c + 1u] == lab)
              || !((cl_cf[c - nx] & 4u) && cl_cs[c - nx] == lab) || !((cl_cf[c + nx] & 4u) && cl_cs[c + nx] == lab)) out++; }
        cx = cl_g.lo.x + ((float)(c % nx) + 0.5f) * cell; cy = cl_g.lo.y + ((float)(c / nx) + 0.5f) * cell;
        z0 = cl_zmin[c]; z1 = cl_ztop[c];
        for (h = 0; h < nh && !hit; h++) {
            float r = hr[h] + 0.6f * cell, d2 = (cx - hc[h].x) * (cx - hc[h].x) + (cy - hc[h].y) * (cy - hc[h].y), vr;
            if (d2 > r * r) continue;
            vr = gm_sqrt(r * r - d2);
            if (hc[h].z + vr >= z0 && hc[h].z - vr <= z1) hit = 1;
        }
        cu += (U32)hit;
    }

    if (!cu && tot) for (h = 0; h < nh && !cu; h++) {
        float r = hr[h] + 0.6f * cell; int i0 = (int)((hc[h].x - r - cl_g.lo.x) / cell), i1 = (int)((hc[h].x + r - cl_g.lo.x) / cell), j0 = (int)((hc[h].y - r - cl_g.lo.y) / cell), j1 = (int)((hc[h].y + r - cl_g.lo.y) / cell),
              k0 = (int)((hc[h].z - r - cl_g.lo.z) / cell), k1 = (int)((hc[h].z + r - cl_g.lo.z) / cell), a, b, e;
        if (i0 < 0) i0 = 0; if (j0 < 0) j0 = 0; if (k0 < 0) k0 = 0; if (i1 >= (int)nx) i1 = (int)nx - 1; if (j1 >= (int)ny) j1 = (int)ny - 1; if (k1 >= (int)cl_g.nz) k1 = (int)cl_g.nz - 1;
        for (e = k0; e <= k1 && !cu; e++) for (b = j0; b <= j1 && !cu; b++) for (a = i0; a <= i1; a++) {
            float dx, dy, dz;
            if (cl_lab[cl_vi((U32)a, (U32)b, (U32)e)] != lab) continue;
            { U32 col = cl_ci((U32)a, (U32)b); if ((cl_cf[col] & 10u) && cl_g.lo.z + ((float)e + 0.5f) * cell < cl_gz[col] + 2.f) continue; }
            dx = cl_g.lo.x + ((float)a + 0.5f) * cell - hc[h].x; dy = cl_g.lo.y + ((float)b + 0.5f) * cell - hc[h].y; dz = cl_g.lo.z + ((float)e + 0.5f) * cell - hc[h].z;
            if (dx * dx + dy * dy + dz * dz <= r * r) { cu = 1; break; }
        }
    }
    *total = tot; *outer = out; *cut = cu;
}

typedef struct {
    Vec3 c0;                    
    float dx, dy, D;            
    float ax, ay, ang;          
    float yaw;                  
    float area, flat;           
    float lag;                  
    Vec3 nsum;
    U8 buried, used; U16 pad;
    float lx, ly;               
    float top;                  
    U32 rock;                   
} ClFrag;
static ClFrag cl_frag[CL_MAX_FRAG + 1u]; static U32 cl_nFrag;
static U32 cl_fkey[16384]; static U16 cl_fidx[16384];
static U16 cl_vfrag[GM_MAXV];              
static float cl_vfin[GM_MAXV];             
static float cl_vbas[GM_MAXV];             
static U8 cl_vgs[GM_MAXV];                 
static U16 cl_vown[GM_MAXV]; static U8 cl_vstatic[GM_MAXV];
static U32 cl_mk[65536]; static U16 cl_mv[65536]; static U32 cl_mcount;
static U8 cl_dead[GM_MAXT];
#define CL_CORE 0       
static U32 cl_keptOrig;       
static U16 cl_ford[CL_MAX_FRAG];
static float cl_hh[CL_MAX_COL], cl_hb[CL_MAX_COL], cl_ht[CL_MAX_COL]; static U8 cl_hv[CL_MAX_COL];       
static U16 cl_hvx[CL_MAX_COL + 600u];      
static U8 cl_hsq[CL_MAX_COL + 600u];       
static U8 cl_xguess[CL_MAX_COL];           
static U8 cl_xfoot[CL_MAX_COL];            
static float cl_Dmax, cl_heapArea, cl_heapTop, cl_fallTop; static Vec3 cl_centre; static U32 cl_fallTris, cl_heapV0, cl_heapV1, cl_stumpTris;
static int cl_overflow, cl_coreCut; static U32 cl_debrisMade, cl_coreTris, cl_debrisVis; static float cl_coreB[CL_MAX_COL], cl_coreT[CL_MAX_COL];              
static U32 cl_keptPieces, cl_partTris;       

static U32 cl_label_at(Vec3 p) {
    int i, j, k, di, dj, dk; U32 best = 0; float bd = 1e30f;
    if (!cl_cell_of(p, &i, &j, &k)) {
         
        float fx = (p.x - cl_g.lo.x) / cl_g.cell, fy = (p.y - cl_g.lo.y) / cl_g.cell, fz = (p.z - cl_g.lo.z) / cl_g.cell;
        i = fx < 0.f ? 0 : (fx >= (float)cl_g.nx ? (int)cl_g.nx - 1 : (int)fx); j = fy < 0.f ? 0 : (fy >= (float)cl_g.ny ? (int)cl_g.ny - 1 : (int)fy); k = fz < 0.f ? 0 : (fz >= (float)cl_g.nz ? (int)cl_g.nz - 1 : (int)fz);
    } else if (cl_lab[cl_vi((U32)i, (U32)j, (U32)k)]) return cl_lab[cl_vi((U32)i, (U32)j, (U32)k)];
    for (dk = -2; dk <= 2; dk++) for (dj = -2; dj <= 2; dj++) for (di = -2; di <= 2; di++) {
        int a = i + di, b = j + dj, e = k + dk; U32 l; Vec3 c; float d;
        if (a < 0 || b < 0 || e < 0 || a >= (int)cl_g.nx || b >= (int)cl_g.ny || e >= (int)cl_g.nz) continue;
        l = cl_lab[cl_vi((U32)a, (U32)b, (U32)e)];
        if (!l) continue;
        c.x = cl_g.lo.x + ((float)a + 0.5f) * cl_g.cell; c.y = cl_g.lo.y + ((float)b + 0.5f) * cl_g.cell; c.z = cl_g.lo.z + ((float)e + 0.5f) * cl_g.cell;
        d = gm_dist2(p, c);
        if (d < bd - 1e-4f || (d < bd + 1e-4f && l > best)) { bd = d; best = l; }
    }
    return best;
}
 
static int cl_allFall;       
static int cl_fbOk; static int cl_fb[4]; static float cl_fbFoot; static U8 cl_encl[CL_MAX_COL];       
static void cl_fall_box(void) {
    U32 i, k; cl_fb[0] = cl_fb[1] = 1 << 30; cl_fb[2] = cl_fb[3] = -1;
    for (i = 0; i < cl_g.nx * cl_g.ny; i++) for (k = 0; k < cl_g.nz; k++) { U32 x = cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, k)]; if (x >= 2u && cl_fall[x]) { int a = (int)(i % cl_g.nx), b = (int)(i / cl_g.nx); if (a < cl_fb[0]) cl_fb[0] = a; if (b < cl_fb[1]) cl_fb[1] = b; if (a > cl_fb[2]) cl_fb[2] = a; if (b > cl_fb[3]) cl_fb[3] = b; break; } }
    cl_fbFoot = 1e30f;       
    for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_cf[i] & 1u) && (cl_cf[i] & 10u)) for (k = 0; k < cl_g.nz; k++) { U32 x = cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, k)]; if (x >= 2u && cl_fall[x]) { if (cl_gz[i] < cl_fbFoot) cl_fbFoot = cl_gz[i]; break; } }
    cl_fbOk = 1;
}
static int cl_falls(Vec3 p) {
    U32 l = cl_label_at(p); int i = -1, j = -1, k = -1, di, dj;
    if (cl_allFall) return 1;
    if (l >= 2u && l != 0xFFu) return cl_fall[l];
    if (l == 0xFFu) l = 1u;       

    if (cl_cell_of(p, &i, &j, &k) || (l == 0u && p.z > cl_g.lo.z + (float)cl_g.nz * cl_g.cell)) {
        U32 c; float gz;
        if (l == 0u && (i < 0 || j < 0 || i >= (int)cl_g.nx || j >= (int)cl_g.ny)) {       
            float fx = (p.x - cl_g.lo.x) / cl_g.cell, fy = (p.y - cl_g.lo.y) / cl_g.cell; if (fx < 0.f || fy < 0.f || fx >= (float)cl_g.nx || fy >= (float)cl_g.ny) return 0; i = (int)fx; j = (int)fy; }
        c = cl_ci((U32)i, (U32)j); gz = (cl_cf[c] & 3u) || (cl_cf[c] & 24u) ? cl_gz[c] : cl_g.lo.z;
        if (!cl_fbOk) cl_fall_box();
        if (cl_fbFoot < gz) gz = cl_fbFoot;       
        if (p.z < gz + 6.f) { if (l) return 0; goto near; }
         
        if (cl_fb[2] >= 0 && i >= cl_fb[0] - 1 && i <= cl_fb[2] + 1 && j >= cl_fb[1] - 1 && j <= cl_fb[3] + 1) {
            if (l == 0u || p.z > cl_fbFoot + 12.f) return 1;       
            for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
                int a = i + di, b = j + dj; U32 e;
                if (a < 0 || b < 0 || a >= (int)cl_g.nx || b >= (int)cl_g.ny) continue;
                for (e = 0; e < cl_g.nz; e++) { U32 x = cl_lab[cl_vi((U32)a, (U32)b, e)]; if (x >= 2u && cl_fall[x]) return 1; }
            }
            if (cl_encl[c]) return 1;       
        }
        if (l) return 0;
    }
    if (l) return 0;
  near:
     
    if (!cl_cell_of(p, &i, &j, &k)) return 0;
    for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
        int a = i + di, b = j + dj; U32 e;
        if (a < 0 || b < 0 || a >= (int)cl_g.nx || b >= (int)cl_g.ny) continue;
        for (e = 0; e < cl_g.nz; e++) { U32 x = cl_lab[cl_vi((U32)a, (U32)b, e)]; if (x >= 2u && cl_fall[x]) return 1; }
    }
    return 0;
}

static float cl_leanX, cl_leanY;

static int cl_tri_falls(Vec3 a, Vec3 b, Vec3 c) {
    Vec3 cen, lo = a, hi = a, q; int n = 0, f0; float big = 3.f * cl_g.cell;
    cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
    f0 = cl_falls(cen);
    if (b.x < lo.x) lo.x = b.x; if (b.y < lo.y) lo.y = b.y; if (b.z < lo.z) lo.z = b.z; if (b.x > hi.x) hi.x = b.x; if (b.y > hi.y) hi.y = b.y; if (b.z > hi.z) hi.z = b.z;
    if (c.x < lo.x) lo.x = c.x; if (c.y < lo.y) lo.y = c.y; if (c.z < lo.z) lo.z = c.z; if (c.x > hi.x) hi.x = c.x; if (c.y > hi.y) hi.y = c.y; if (c.z > hi.z) hi.z = c.z;
    if (!(hi.x - lo.x > big || hi.y - lo.y > big || hi.z - lo.z > big)) return f0;
    q.x = 0.5f * (cen.x + a.x); q.y = 0.5f * (cen.y + a.y); q.z = 0.5f * (cen.z + a.z); n += cl_falls(q);
    q.x = 0.5f * (cen.x + b.x); q.y = 0.5f * (cen.y + b.y); q.z = 0.5f * (cen.z + b.z); n += cl_falls(q);
    q.x = 0.5f * (cen.x + c.x); q.y = 0.5f * (cen.y + c.y); q.z = 0.5f * (cen.z + c.z); n += cl_falls(q);
    if (f0 && n == 3) return 1;
    if (!f0 && !n) return 0;
    return (f0 && n >= 2) ? 3 : 2;
}

static U8 cl_real[CL_MAX_COL], cl_blk[CL_MAX_COL]; static float cl_heapCap;
static U16 cl_hdist[CL_MAX_COL]; static float cl_foot[CL_MAX_COL];
static void cl_heap_field(float lx, float ly) {
    const U32 nx = cl_g.nx, ny = cl_g.ny, nz = cl_g.nz; U32 i, j, k, pass, nval = 0, rounds, nfoot = 0; float cell = cl_g.cell, sx = 0.f, sy = 0.f, sn = 0.f, low = 1e30f, footHi; int more = 0;
    cl_fallTop = -1e30f; cl_leanX = lx; cl_leanY = ly; cl_fall_box();
     
    { U32 head = 0, tail = 0;
      for (i = 0; i < nx * ny; i++) { cl_tmp[i] = 0; if ((cl_cf[i] & 4u) && cl_fall[cl_cs[i]] && (cl_cf[i] & 10u)) { cl_foot[i] = (cl_cf[i] & 8u) ? cl_gz[i] : cl_zmin[i]; cl_tmp[i] = 1; cl_stack[tail++] = i; nfoot++; } }
      while (head < tail) { U32 q = cl_stack[head++]; int di, dj; for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) { int a = (int)(q % nx) + di, b = (int)(q / nx) + dj; U32 n2; if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b); if (cl_tmp[n2]) continue; cl_tmp[n2] = 1; cl_foot[n2] = cl_foot[q]; cl_stack[tail++] = n2; } }
      if (!nfoot) for (i = 0; i < nx * ny; i++) cl_foot[i] = 1e30f;
      memset(cl_tmp, 0, nx * ny); }

    { U32 head = 0, tail = 0;
      memset(cl_encl, 1, nx * ny);
      for (i = 0; i < nx * ny; i++) { U32 a = i % nx, b = i / nx; if ((a == 0u || b == 0u || a == nx - 1u || b == ny - 1u) && !(cl_cf[i] & 1u)) { cl_encl[i] = 0; cl_stack[tail++] = i; } }
      while (head < tail) { U32 q = cl_stack[head++]; int di, dj; for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) { int a = (int)(q % nx) + di, b = (int)(q / nx) + dj; U32 n2; if ((di && dj) || a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b); if (!cl_encl[n2] || (cl_cf[n2] & 1u)) continue; cl_encl[n2] = 0; cl_stack[tail++] = n2; } }
      for (i = 0; i < nx * ny; i++) if (cl_cf[i] & 1u) cl_encl[i] = 0; }
    for (i = 0; i < nx * ny; i++) {
        footHi = cl_foot[i];
        cl_hh[i] = 0.f; cl_hv[i] = 0; cl_hb[i] = 0.f; cl_real[i] = 0; cl_blk[i] = 0;
        if (cl_encl[i]) { cl_hb[i] = footHi < 1e29f ? footHi : cl_gz[i]; cl_hv[i] = 1u | 4u; continue; }       
        if (cl_xguess[i] && !(cl_cf[i] & 1u)) continue;
        if (cl_cf[i] & 1u) {
            U32 k2, fallsHere = 0; int real;
            for (k2 = 0; k2 < nz && !fallsHere; k2++) { U32 l = cl_lab[cl_vi(i % nx, i / nx, k2)]; if (l >= 2u && cl_fall[l]) fallsHere = 1; }
            real = (cl_cf[i] & 8u) || ((cl_cf[i] & 2u) && !(cl_cf[i] & CL_VOID) && (!fallsHere || cl_lab[cl_vi(i % nx, i / nx, cl_b0[i])] == 1u || cl_is_wall(i)));
            if (real && !(cl_cf[i] & 8u) && cl_gz[i] > cl_fbFoot + 12.f && (int)(i % nx) >= cl_fb[0] - 1 && (int)(i % nx) <= cl_fb[2] + 1 && (int)(i / nx) >= cl_fb[1] - 1 && (int)(i / nx) <= cl_fb[3] + 1) real = 0;       
            if (real && (cl_cf[i] & 8u) && !(cl_cf[i] & 4u) && cl_gz[i] > footHi + 2.5f) real = 0;
            cl_hb[i] = cl_gz[i]; cl_hv[i] = 1; cl_real[i] = (U8)real;

            if ((cl_cf[i] & 3u) == 3u && !(cl_cf[i] & 8u) && cl_lab[cl_vi(i % nx, i / nx, cl_b0[i])] == 1u && cl_ztop[i] > cl_gz[i] && cl_ztop[i] - cl_zmin[i] <= 2.5f) cl_hb[i] = cl_ztop[i];
        } else if (cl_cf[i] & 16u) {
            if (cl_gz[i] > footHi + 2.5f) { cl_blk[i] = 1; continue; }       
            cl_hb[i] = cl_gz[i]; cl_hv[i] = 1; cl_real[i] = 1;
        }
    }

    { U32 c; static U8 fillMe[CL_MAX_COL]; memset(fillMe, 0, nx * ny);
      for (c = 0; c < nx * ny; c++) {
          int di, dj, nearFall = 0, nearStreet = 0; float fh = cl_foot[c];
          if ((cl_cf[c] & 1u) || cl_encl[c] || cl_blk[c] || fh > 1e29f) continue;
          if ((cl_hv[c] & 1u) && cl_hb[c] > fh - 2.5f) continue;       
          for (dj = -2; dj <= 2 && !nearFall; dj++) for (di = -2; di <= 2; di++) { int a = (int)(c % nx) + di, b = (int)(c / nx) + dj; U32 k2, n2; if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b); if (!(cl_cf[n2] & 1u)) continue; for (k2 = 0; k2 < nz; k2++) { U32 l = cl_lab[cl_vi((U32)a, (U32)b, k2)]; if (l >= 2u && cl_fall[l]) { nearFall = 1; break; } } if (nearFall) break; }
          if (!nearFall) continue;
          for (dj = -4; dj <= 4 && !nearStreet; dj++) for (di = -4; di <= 4; di++) { int a = (int)(c % nx) + di, b = (int)(c / nx) + dj; U32 n2; if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b); if ((cl_cf[n2] & 1u) || !(cl_hv[n2] & 1u) || !cl_real[n2]) continue; if (cl_abs(cl_hb[n2] - fh) < 1.5f) { nearStreet = 1; break; } }
          if (nearStreet) fillMe[c] = 1;
      }
      for (c = 0; c < nx * ny; c++) if (fillMe[c]) { cl_hb[c] = cl_foot[c]; cl_hv[c] = 1u | 4u; cl_real[c] = 0; cl_blk[c] = 0; } }

    { U32 c; const int R = (int)(30.f / cell) + 1;
      for (c = 0; c < nx * ny; c++) cl_ht[c] = cl_hb[c];
      for (c = 0; c < nx * ny; c++) {
          int di, dj, bad = 0;
          if (!cl_real[c] || !(cl_hv[c] & 1u)) continue;
          if (cl_dFoot && (cl_cf[c] & 2u)) continue;       
          for (dj = -R; dj <= R && !bad; dj++) for (di = -R; di <= R; di++) { int a = (int)(c % nx) + di, b = (int)(c / nx) + dj; U32 n2; float d;
              if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b);
              if (!cl_real[n2] || !(cl_hv[n2] & 1u)) continue;
              d = gm_sqrt((float)(di * di + dj * dj)) * cell;
              if (cl_ht[c] > cl_ht[n2] + 3.f + 0.5f * d) { bad = 1; break; } }
          if (bad) cl_tmp[c] = 1;
      }

      { U32 c2; memset(cl_hdist, 0, nx * ny * sizeof(U16));
        for (c2 = 0; c2 < nx * ny; c2++) {
            U32 head = 0, tail = 0, q;
            if (!cl_tmp[c2] || cl_hdist[c2]) continue;
            cl_stack[tail++] = c2; cl_hdist[c2] = 1;
            while (head < tail) { U32 x = cl_stack[head++]; int di, dj;
                for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) { int a = (int)(x % nx) + di, b = (int)(x / nx) + dj; U32 n2;
                    if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b);
                    if (cl_hdist[n2] || !cl_real[n2] || !(cl_hv[n2] & 1u) || cl_abs(cl_ht[n2] - cl_ht[x]) > 1.f) continue;
                    cl_hdist[n2] = 1; cl_stack[tail++] = n2; } }
            if (tail >= 8u) for (q = 0; q < tail; q++) cl_tmp[cl_stack[q]] = 0;
        }
        memset(cl_hdist, 0, nx * ny * sizeof(U16)); }
      for (c = 0; c < nx * ny; c++) if (cl_tmp[c]) { cl_real[c] = 0; cl_tmp[c] = 0; } }
    for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) {
        U32 c = cl_ci(i, j), n = 0; float top = -1e30f;
        for (k = 0; k < nz; k++) {
            U32 l = cl_lab[cl_vi(i, j, k)]; float h, fx, fy; int a, b;
            if (l < 2u || !cl_fall[l]) continue;
            n++; top = cl_g.lo.z + ((float)k + 1.f) * cell; if (top > cl_fallTop) cl_fallTop = top;
            h = cl_g.lo.z + ((float)k + 0.5f) * cell - cl_gz[c]; if (h < 0.f) h = 0.f;
            fx = (float)i + 0.5f + lx * h / cell; fy = (float)j + 0.5f + ly * h / cell;
            a = (int)fx; b = (int)fy;
            if (fx < 1.f) a = 1; if (fy < 1.f) b = 1; if (a > (int)nx - 2) a = (int)nx - 2; if (b > (int)ny - 2) b = (int)ny - 2;       

            if (a != (int)i || b != (int)j) {
                int steps = (cl_abs((float)(a - (int)i)) > cl_abs((float)(b - (int)j)) ? (int)cl_abs((float)(a - (int)i)) : (int)cl_abs((float)(b - (int)j))) * 2, q, la = (int)i, lb = (int)j;
                for (q = 1; q <= steps; q++) {
                    int wa = (int)((float)i + 0.5f + ((float)a - (float)i) * (float)q / (float)steps), wb = (int)((float)j + 0.5f + ((float)b - (float)j) * (float)q / (float)steps); U32 wc;
                    if (wa < 1 || wb < 1 || wa > (int)nx - 2 || wb > (int)ny - 2) break;
                    wc = cl_ci((U32)wa, (U32)wb);
                    if ((cl_hv[wc] & 1u) && cl_hb[wc] > cl_gz[c] + 2.5f) break;
                    la = wa; lb = wb;
                }
                a = la; b = lb;
            }
            cl_hh[cl_ci((U32)a, (U32)b)] += CL_RUBBLE * cell;
        }
        if (n) {
            float span = top - cl_gz[c], extra = 0.05f * span;
            if (extra > 1.5f) extra = 1.5f; if (extra < 0.f) extra = 0.f;
            cl_hh[c] += extra;
            if (cl_gz[c] < low) low = cl_gz[c];
            cl_hv[c] |= 4u;
            sx += cl_g.lo.x + ((float)i + 0.5f) * cell; sy += cl_g.lo.y + ((float)j + 0.5f) * cell; sn += 1.f;
        }
    }
    cl_centre.x = sn > 0.f ? sx / sn : 0.f; cl_centre.y = sn > 0.f ? sy / sn : 0.f; cl_centre.z = 0.f;
    for (i = 0; i < nx * ny; i++) if (cl_xfoot[i] || cl_xguess[i]) cl_hv[i] |= 4u;       
     
    for (pass = 0; pass < CL_MARGIN + 1u || (more && pass < 200u); pass++) {       
        more = 0;
        for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) {
            U32 c = cl_ci(i, j); float s = 0.f, n = 0.f; int di, dj;
            cl_tmp[c] = cl_hv[c]; cl_ht[c] = cl_hb[c];
            if (cl_hv[c] || cl_blk[c]) continue;
            if (cl_xguess[c]) more = 1;
            for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
                int a = (int)i + di, b = (int)j + dj;
                if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny || !cl_hv[cl_ci((U32)a, (U32)b)]) continue;
                s += cl_hb[cl_ci((U32)a, (U32)b)]; n += 1.f;
            }
            if (n > 0.f) { cl_ht[c] = s / n; cl_tmp[c] = 1; }
        }
        for (i = 0; i < nx * ny; i++) { cl_hv[i] = cl_tmp[i]; cl_hb[i] = cl_ht[i]; }
    }

    { U32 c, q2;
      memset(cl_tmp, 0, nx * ny);
      for (c = 0; c < nx * ny; c++) {
          static U32 rimL[2048]; static U8 rimM[CL_MAX_COL]; U32 head = 0, tail = 0, nr = 0, r2; float rim = 1e30f;
          if (cl_tmp[c] || cl_real[c] || !(cl_hv[c] & 1u)) continue;
          cl_stack[tail++] = c; cl_tmp[c] = 1;
          while (head < tail) { U32 q = cl_stack[head++]; int di, dj;
              for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) { int a = (int)(q % nx) + di, b = (int)(q / nx) + dj; U32 n2;
                  if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b);
                  if (!(cl_hv[n2] & 1u)) continue;
                  if (cl_real[n2]) { if (cl_hb[n2] < rim) rim = cl_hb[n2]; if (!rimM[n2] && nr < 2048u) { rimM[n2] = 1; rimL[nr++] = n2; } continue; }
                  if (cl_tmp[n2]) continue; cl_tmp[n2] = 1; cl_stack[tail++] = n2; } }

          for (q2 = 0; q2 < tail; q2++) { U32 x = cl_stack[q2];
              if (rim > 1e29f) { cl_hv[x] = 0; cl_hh[x] = 0.f; continue; }
              { float sw = 0.f, sz = 0.f; int xi = (int)(x % nx), xj = (int)(x / nx);
                for (r2 = 0; r2 < nr; r2++) { int dx = (int)(rimL[r2] % nx) - xi, dy = (int)(rimL[r2] / nx) - xj; float w = 1.f / ((float)(dx * dx + dy * dy) + 0.5f); w *= w; sw += w; sz += w * cl_hb[rimL[r2]]; }
                cl_hb[x] = sw > 0.f ? sz / sw : rim; } }
          for (r2 = 0; r2 < nr; r2++) rimM[rimL[r2]] = 0;
      }
      memset(cl_tmp, 0, nx * ny); }
     
    { U32 head = 0, tail = 0, c;
      for (c = 0; c < nx * ny; c++) { cl_tmp[c] = (U8)((cl_hv[c] & 1u) && cl_real[c]); if (cl_tmp[c]) cl_stack[tail++] = c; }
      while (head < tail) { U32 q = cl_stack[head++]; int di, dj; for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) { int a = (int)(q % nx) + di, b = (int)(q / nx) + dj; U32 n2; if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue; n2 = cl_ci((U32)a, (U32)b); if (cl_tmp[n2] || !(cl_hv[n2] & 1u)) continue; cl_tmp[n2] = 1; cl_stack[tail++] = n2; } }
      for (c = 0; c < nx * ny; c++) if (!cl_tmp[c]) { cl_hv[c] = 0; cl_hh[c] = 0.f; } }
    for (i = 0; i < nx * ny; i++) cl_hv[i] = (U8)((cl_hv[i] & ~8u) | (cl_real[i] ? 0u : 8u));       

    rounds = 3u + (U32)((cl_fallTop - low) / 8.f); if (rounds > 14u) rounds = 14u;
    for (pass = 0; pass < rounds; pass++) {
        for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) {
            U32 c = cl_ci(i, j); float s = 0.f, w = 0.f; int di, dj;
            for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
                int a = (int)i + di, b = (int)j + dj; U32 q;
                if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) { w += 1.f; continue; }
                q = cl_ci((U32)a, (U32)b);
                if ((cl_hv[q] & 1u) && (cl_hv[c] & 1u) && cl_abs(cl_hb[q] - cl_hb[c]) > 2.5f) continue;
                s += cl_hh[q]; w += 1.f;
            }
            cl_ht[c] = w > 0.f ? s / w : cl_hh[c];
        }
        for (i = 0; i < nx * ny; i++) cl_hh[i] = cl_ht[i];
    }

    { U32 nfp = 0, pass2; float A;
      for (i = 0; i < nx * ny; i++) if ((cl_hv[i] & 5u) == 5u) nfp++;
      A = (float)nfp * cell * cell; cl_heapCap = 0.3f * gm_sqrt(A); if (cl_heapCap < 2.5f) cl_heapCap = 2.5f; if (cl_heapCap > CL_HEAP_MAX) cl_heapCap = CL_HEAP_MAX;
      for (i = 0; i < nx * ny; i++) cl_hdist[i] = (cl_hv[i] & 1u) && (cl_hh[i] >= 0.25f || (cl_hv[i] & 4u)) ? 60000u : 0u;
      for (pass2 = 0; pass2 < 2u; pass2++) {       
          U32 q; for (q = 0; q < nx * ny; q++) {
              U32 c = pass2 ? nx * ny - 1u - q : q, ci0 = c % nx, cj0 = c / nx; int di, dj; U32 best = cl_hdist[c];
              if (!best) continue;
              for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) { int a = (int)ci0 + di, b = (int)cj0 + dj; U32 dd;
                  if (!di && !dj) continue;
                  dd = (di && dj) ? 14u : 10u;
                  if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) { if (dd < best) best = dd; continue; }
                  if (cl_hdist[cl_ci((U32)a, (U32)b)] + dd < best) best = cl_hdist[cl_ci((U32)a, (U32)b)] + dd; }
              cl_hdist[c] = (U16)best; } }
      for (i = 0; i < nx * ny; i++) { float lim = 0.8f + 0.6f * (float)cl_hdist[i] * 0.1f * cell; if (lim > cl_heapCap) lim = cl_heapCap; if (cl_hh[i] > lim) cl_hh[i] = lim; }

      for (i = 0; i < nx * ny; i++) {
          int di, dj, drop = 0; U32 ci0 = i % nx, cj0 = i / nx;
#ifdef HOST_TEST
          { extern char* getenv(const char*); if (getenv("HOST_NODROP")) { cl_hdist[i] = 60000u; continue; } }
#endif
          if (!(cl_hv[i] & 1u)) { cl_hdist[i] = 0; continue; }
          for (dj = -1; dj <= 1 && !drop; dj++) for (di = -1; di <= 1; di++) { int a = (int)ci0 + di, b = (int)cj0 + dj; U32 n;
              if ((!di && !dj) || a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue;
              n = cl_ci((U32)a, (U32)b); if ((cl_hv[n] & 1u) && cl_hb[n] < cl_hb[i] - 3.f) { drop = 1; break; } }
          cl_hdist[i] = drop ? 0u : 60000u; }
      for (pass2 = 0; pass2 < 2u; pass2++) {
          U32 q; for (q = 0; q < nx * ny; q++) {
              U32 c = pass2 ? nx * ny - 1u - q : q, ci0 = c % nx, cj0 = c / nx; int di, dj; U32 best = cl_hdist[c];
              if (!best) continue;
              for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) { int a = (int)ci0 + di, b = (int)cj0 + dj; U32 dd;
                  if (!di && !dj) continue;
                  dd = (di && dj) ? 14u : 10u;
                  if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) continue;
                  if (cl_hdist[cl_ci((U32)a, (U32)b)] + dd < best) best = cl_hdist[cl_ci((U32)a, (U32)b)] + dd; }
              cl_hdist[c] = (U16)best; } }
      for (i = 0; i < nx * ny; i++) if (cl_hdist[i] < 60000u) { float lim = 0.8f + 0.6f * (float)cl_hdist[i] * 0.1f * cell; if (cl_hh[i] > lim) cl_hh[i] = lim; } }
    cl_heapTop = 0.f;
    for (i = 0; i < nx * ny; i++) {
        if (cl_hh[i] > cl_heapCap) cl_hh[i] = cl_heapCap;
        if ((cl_hv[i] & 4u) && cl_hh[i] < 0.35f) cl_hh[i] = 0.35f;       
        else if ((cl_hv[i] & 1u) && cl_hh[i] < 0.3f) {       
            int di, dj, nearFoot = 0, rr = cl_real[i] ? 1 : 2;       
            for (dj = -rr; dj <= rr && !nearFoot; dj++) for (di = -rr; di <= rr; di++) { int a = (int)(i % nx) + di, b = (int)(i / nx) + dj; if (a >= 0 && b >= 0 && a < (int)nx && b < (int)ny && (cl_hv[cl_ci((U32)a, (U32)b)] & 4u)) { nearFoot = 1; break; } }
            if (nearFoot) cl_hh[i] = 0.3f; }
        if (cl_hh[i] >= 0.25f && (cl_hv[i] & 1u)) { cl_hv[i] |= 2u; nval++; if (cl_hh[i] > cl_heapTop) cl_heapTop = cl_hh[i]; } else cl_hh[i] = 0.f;
    }
    cl_heapArea = (float)nval * cell * cell;
}
 
static int cl_base_at(float x, float y, float* z) {
    float fx = (x - cl_g.lo.x) / cl_g.cell, fy = (y - cl_g.lo.y) / cl_g.cell; U32 c;
    if (!(fx >= 0.f && fy >= 0.f) || (U32)fx >= cl_g.nx || (U32)fy >= cl_g.ny) return 0;
    c = cl_ci((U32)fx, (U32)fy);
    if (!(cl_hv[c] & 1u)) return 0;
    *z = cl_hb[c];
    return 1;
}
 
static int cl_heap_at(float x, float y, float* z) {
    float fx = (x - cl_g.lo.x) / cl_g.cell, fy = (y - cl_g.lo.y) / cl_g.cell; U32 c;
    if (!(fx >= 0.f && fy >= 0.f) || (U32)fx >= cl_g.nx || (U32)fy >= cl_g.ny) return 0;
    c = cl_ci((U32)fx, (U32)fy);
    if (!(cl_hv[c] & 1u)) return 0;
    *z = cl_hb[c] + cl_hh[c];
    return 1;
}

static U32 cl_kitFrag = CL_V_STATIC;      
static int cl_kit_vtx(GmMesh* m, Vec3 p, Vec3 n, U32 rgb) {
    U32 v = m->nv, k, d;
    if (v >= GM_MAXV) return -1;
    m->pos[v] = p;
    for (k = 0; k < m->nf; k++) {
        float* a = m->fa[k]; U32 dim = m->fdim[k];
        if ((int)k == m->normalAttr) { a[v * 3] = n.x; a[v * 3 + 1] = n.y; a[v * 3 + 2] = n.z; }
        else if (dim == 2u) { a[v * 2] = (p.x + 0.7f * p.y) * 0.31f; a[v * 2 + 1] = (p.z + 0.4f * p.y) * 0.31f; }
        else for (d = 0; d < dim; d++) a[v * dim + d] = 0.f;
    }
    for (k = 0; k < m->nb; k++) {       
        U8* c = m->ba[k] + v * 4u; float f = k == 1u ? 0.55f : 1.f;
        c[0] = (U8)((float)((rgb >> 16) & 255u) * f); c[1] = (U8)((float)((rgb >> 8) & 255u) * f); c[2] = (U8)((float)(rgb & 255u) * f); c[3] = 255;
    }
    cl_vfrag[v] = (U16)cl_kitFrag;
    m->nv = v + 1u;
    return (int)v;
}
 
static int cl_kit_tri(GmMesh* m, U32 a, U32 b, U32 c, Vec3 inside, U16 aux) {
    Vec3 n = gm_cross(gm_sub(m->pos[b], m->pos[a]), gm_sub(m->pos[c], m->pos[a])), cen;
    cen.x = (m->pos[a].x + m->pos[b].x + m->pos[c].x) / 3.f; cen.y = (m->pos[a].y + m->pos[b].y + m->pos[c].y) / 3.f; cen.z = (m->pos[a].z + m->pos[b].z + m->pos[c].z) / 3.f;
    if (gm_dot(n, gm_sub(cen, inside)) < 0.f) { U32 x = b; b = c; c = x; }
    if (gm_add_tri(m, a, b, c, aux, 0) < 0) return -1;
    if (m->flag) m->flag[m->nt - 1u] = 0;
    return 0;
}
 
static int cl_kit_box(GmMesh* m, U32 limit, Vec3 c, Vec3 ax, Vec3 ay, Vec3 az, U32 rgb, float jit, U32 seed, U16 aux) {
    static const U8 quad[6][4] = { { 0, 2, 6, 4 }, { 1, 5, 7, 3 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 1, 3, 2 }, { 4, 6, 7, 5 } };
    U32 v[8], i; int r;
    if (m->nv + 8u > limit || m->nt + 12u > limit || m->nv + 8u > GM_MAXV || m->nt + 12u > GM_MAXT) return -1;
    for (i = 0; i < 8u; i++) {
        U32 h = cl_hash(seed, i, 0xB0Bu); float s0 = (i & 1u) ? 1.f : -1.f, s1 = (i & 2u) ? 1.f : -1.f, s2 = (i & 4u) ? 1.f : -1.f, j0, j1, j2; Vec3 p, n; float l;
        j0 = 1.f + jit * (cl_rnd(h) - 0.5f) * 2.f; j1 = 1.f + jit * (cl_rnd(h >> 8) - 0.5f) * 2.f; j2 = 1.f + jit * (cl_rnd(h >> 16) - 0.5f) * 2.f;
        p.x = c.x + ax.x * s0 * j0 + ay.x * s1 * j1 + az.x * s2 * j2; p.y = c.y + ax.y * s0 * j0 + ay.y * s1 * j1 + az.y * s2 * j2; p.z = c.z + ax.z * s0 * j0 + ay.z * s1 * j1 + az.z * s2 * j2;
        n = gm_sub(p, c); l = gm_sqrt(gm_dot(n, n)); if (l > 1e-6f) { n.x /= l; n.y /= l; n.z /= l; } else { n.x = 0.f; n.y = 0.f; n.z = 1.f; }
        { U32 sh = 0xF0F0F0u & (cl_hash(seed, i, 0x5ADu) & 0x0F0F0Fu); U32 cc = rgb; (void)sh;       
          float f = 0.86f + 0.28f * cl_rnd(cl_hash(seed, i, 0x7D7u)); U32 rr = (U32)((float)((cc >> 16) & 255u) * f), gg = (U32)((float)((cc >> 8) & 255u) * f), bb = (U32)((float)(cc & 255u) * f);
          if (rr > 255u) rr = 255u; if (gg > 255u) gg = 255u; if (bb > 255u) bb = 255u; cc = (rr << 16) | (gg << 8) | bb;
          r = cl_kit_vtx(m, p, n, cc); }
        if (r < 0) return -1;
        v[i] = (U32)r;
    }
    for (i = 0; i < 6u; i++) {
        if (cl_kit_tri(m, v[quad[i][0]], v[quad[i][1]], v[quad[i][2]], c, aux) < 0) return -1;
        if (cl_kit_tri(m, v[quad[i][0]], v[quad[i][2]], v[quad[i][3]], c, aux) < 0) return -1;
    }
    return 0;
}
static Vec3 cl_v3(float x, float y, float z) { Vec3 v; v.x = x; v.y = y; v.z = z; return v; }
static Vec3 cl_vs(Vec3 a, float s) { a.x *= s; a.y *= s; a.z *= s; return a; }
static Vec3 cl_vadd(Vec3 a, Vec3 b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
static Vec3 cl_vnorm(Vec3 a) { float l = gm_sqrt(gm_dot(a, a)); if (l > 1e-9f) { a.x /= l; a.y /= l; a.z /= l; } return a; }
 
static void cl_kit_frame(Vec3 d, Vec3* s, Vec3* u) {
    Vec3 up = cl_v3(0.f, 0.f, 1.f);
    if (d.z > 0.9f || d.z < -0.9f) up = cl_v3(1.f, 0.f, 0.f);
    *s = cl_vnorm(gm_cross(up, d)); *u = gm_cross(d, *s);
}
#define CL_RGB(r, g, b) (((U32)(r) << 16) | ((U32)(g) << 8) | (U32)(b))
 
static int cl_kit_beam(GmMesh* m, U32 limit, Vec3 c, Vec3 d, float len, float h, U32 seed, U16 aux) {
    Vec3 s, u; U32 h1 = cl_hash(seed, 3u, 0xBEA1u); U32 rgb = (h1 & 1u) ? CL_RGB(92, 64, 46) : CL_RGB(74, 70, 68);       
    cl_kit_frame(d, &s, &u);
    if (cl_kit_box(m, limit, c, cl_vs(d, 0.5f * len), cl_vs(s, 0.025f), cl_vs(u, 0.5f * h), rgb, 0.f, seed, aux) < 0) return -1;
    if (cl_kit_box(m, limit, cl_vadd(c, cl_vs(u, 0.5f * h)), cl_vs(d, 0.5f * len), cl_vs(s, 0.45f * h), cl_vs(u, 0.025f), rgb, 0.f, seed + 1u, aux) < 0) return -1;
    return cl_kit_box(m, limit, cl_vadd(c, cl_vs(u, -0.5f * h)), cl_vs(d, 0.5f * len), cl_vs(s, 0.45f * h), cl_vs(u, 0.025f), rgb, 0.f, seed + 2u, aux);
}
 
static int cl_kit_bar(GmMesh* m, U32 limit, Vec3 a, Vec3 b, float r, U32 rgb, U16 aux) {
    Vec3 d = cl_vnorm(gm_sub(b, a)), s, u, mid = cl_vs(cl_vadd(a, b), 0.5f); U32 v[6], i; int x;
    if (m->nv + 6u > limit || m->nt + 6u > limit || m->nv + 6u > GM_MAXV || m->nt + 6u > GM_MAXT) return -1;
    cl_kit_frame(d, &s, &u);
    for (i = 0; i < 3u; i++) {
        float sn, cs; Vec3 o; sincos_f(2.0943951f * (float)i, &sn, &cs); o = cl_vadd(cl_vs(s, cs * r), cl_vs(u, sn * r));
        if ((x = cl_kit_vtx(m, cl_vadd(a, o), cl_vnorm(o), rgb)) < 0) return -1; v[i] = (U32)x;
        if ((x = cl_kit_vtx(m, cl_vadd(b, o), cl_vnorm(o), rgb)) < 0) return -1; v[i + 3u] = (U32)x;
    }
    for (i = 0; i < 3u; i++) {
        U32 j = (i + 1u) % 3u; Vec3 in = cl_vs(cl_vadd(m->pos[v[i]], m->pos[v[j + 3u]]), 0.5f), axisPt;
        float t = gm_dot(gm_sub(in, a), d); axisPt = cl_vadd(a, cl_vs(d, t)); (void)mid;
        if (cl_kit_tri(m, v[i], v[j], v[j + 3u], axisPt, aux) < 0 || cl_kit_tri(m, v[i], v[j + 3u], v[i + 3u], axisPt, aux) < 0) return -1;
    }
    return 0;
}
static int cl_kit_rod(GmMesh* m, U32 limit, Vec3 a, Vec3 d, float len, U32 seed, U16 aux) {
    U32 h = cl_hash(seed, 5u, 0x40Du); Vec3 s, u, d2, m1, b; float l1 = len * (0.35f + 0.4f * cl_rnd(h)), l2 = len - l1, bend = 0.25f + 0.9f * cl_rnd(h >> 8);
    cl_kit_frame(d, &s, &u);
    d2 = cl_vnorm(cl_vadd(d, cl_vadd(cl_vs(s, bend * (cl_rnd(h >> 16) - 0.5f) * 2.f), cl_vs(u, -bend))));
    m1 = cl_vadd(a, cl_vs(d, 0.5f * l1)); b = cl_vadd(a, cl_vs(d, l1)); (void)m1;
    if (cl_kit_bar(m, limit, a, b, 0.025f, CL_RGB(66, 52, 42), aux) < 0) return -1;
    return cl_kit_bar(m, limit, b, cl_vadd(b, cl_vs(d2, l2)), 0.025f, CL_RGB(66, 52, 42), aux);
}
static U32 cl_kit_concrete(U32 seed) {       
    U32 h = cl_hash(seed, 7u, 0xC0Cu); float g = 112.f + 70.f * cl_rnd(h), w = (cl_rnd(h >> 8) - 0.5f) * 14.f;
    return CL_RGB((U32)(g + w), (U32)g, (U32)(g - w));
}
 
static int cl_kitCoarse;       
static int cl_kit_thing(GmMesh* m, U32 limit, Vec3 p, int kind, float sz, U32 seed, U16 aux) {
    U32 h = cl_hash(seed, 11u, 0x7A1Bu); float yaw = 6.2831853f * cl_rnd(h), tilt = (cl_rnd(h >> 8) - 0.5f) * 1.1f, sy, cy, st, ct; Vec3 d, s, u;
    if (kind == 2) tilt *= 0.5f;       
    sincos_f(yaw, &sy, &cy); sincos_f(tilt, &st, &ct);
    d = cl_v3(cy * ct, sy * ct, st); cl_kit_frame(d, &s, &u);
    if (kind == 0) return cl_kit_box(m, limit, p, cl_vs(d, 0.5f * sz), cl_vs(s, 0.5f * sz * (0.6f + 0.5f * cl_rnd(h >> 16))), cl_vs(u, 0.5f * sz * (0.5f + 0.4f * cl_rnd(h >> 20))), cl_kit_concrete(seed), 0.45f, seed, aux);
    if (kind == 1) {
        float w = sz * (0.5f + 0.4f * cl_rnd(h >> 16)), th = 0.11f + 0.06f * cl_rnd(h >> 4); int r;
        r = cl_kit_box(m, limit, p, cl_vs(d, 0.5f * sz), cl_vs(s, 0.5f * w), cl_vs(u, th), cl_kit_concrete(seed), 0.18f, seed, aux);
        if (0 && r == 0 && (h & 0x300000u) && !cl_kitCoarse) {       
            U32 k, nr = 1u + ((h >> 22) & 1u);
            for (k = 0; k < nr && r == 0; k++) { float t = ((float)k + 0.5f) / (float)nr - 0.5f; Vec3 a = cl_vadd(cl_vadd(p, cl_vs(d, 0.5f * sz * 0.95f)), cl_vs(s, t * w)); r = cl_kit_rod(m, limit, a, cl_vnorm(cl_vadd(d, cl_vs(u, 0.3f))), 0.6f + 1.4f * cl_rnd(cl_hash(seed, k, 0x9Eu)), seed * 7u + k, aux); }
        }
        return r;
    }
    if (kind == 2) { float th = 0.28f + 0.2f * cl_rnd(h >> 16); return cl_kitCoarse ? cl_kit_box(m, limit, p, cl_vs(d, 0.5f * sz), cl_vs(s, 0.5f * th), cl_vs(u, 0.5f * th), cl_kit_concrete(seed), 0.f, seed, aux) : cl_kit_beam(m, limit, p, d, sz, th, seed, aux); }
    if (cl_kitCoarse) return 0;       
    { U32 k, nr = 2u + (h >> 28) % 3u; int r = 0;
      for (k = 0; k < nr && r == 0; k++) { U32 hk = cl_hash(seed, k, 0x3EBu); Vec3 dk = cl_vnorm(cl_vadd(d, cl_v3((cl_rnd(hk) - 0.5f) * 0.6f, (cl_rnd(hk >> 8) - 0.5f) * 0.6f, (cl_rnd(hk >> 16) - 0.3f) * 0.8f)));
          r = cl_kit_rod(m, limit, cl_vadd(p, cl_v3((cl_rnd(hk >> 4) - 0.5f) * 0.4f, (cl_rnd(hk >> 12) - 0.5f) * 0.4f, 0.f)), dk, sz * (0.6f + 0.5f * cl_rnd(hk >> 20)), hk, aux); }
      return r; }
}

static ClFrag* cl_frag_get(int I, int J, int K, U32* index) {
    U32 key = ((U32)I & 0x3FFu) | (((U32)J & 0x3FFu) << 10) | (((U32)K & 0x3FFu) << 20), h = (key * 2654435761u) >> 18;
    for (;;) {
        if (cl_fkey[h] == key) { *index = cl_fidx[h]; return &cl_frag[cl_fidx[h]]; }
        if (cl_fkey[h] == 0xFFFFFFFFu) {
            if (cl_nFrag >= CL_MAX_FRAG) { *index = cl_nFrag - 1u; return &cl_frag[cl_nFrag - 1u]; }       
            cl_fkey[h] = key; cl_fidx[h] = (U16)cl_nFrag; memset(&cl_frag[cl_nFrag], 0, sizeof(ClFrag)); *index = cl_nFrag;
            return &cl_frag[cl_nFrag++];
        }
        h = (h + 1u) & 16383u;
    }
}

static float cl_stump_height(int I, int J, float P, U32 seed, float* gz) {
    const U32 r = (U32)(P / cl_g.cell + 0.5f); U32 a, b, h; float g = 1e30f; int any = 0;
    if (I < 0 || J < 0 || !r) return 0.f;
    for (b = (U32)J * r; b < ((U32)J + 1u) * r && b < cl_g.ny; b++) for (a = (U32)I * r; a < ((U32)I + 1u) * r && a < cl_g.nx; a++) {
        U32 c = cl_ci(a, b);
        if ((cl_cf[c] & 4u) && cl_fall[cl_cs[c]]) { any = 1; if (cl_gz[c] < g) g = cl_gz[c]; }
    }
    if (!any) return 0.f;
    if (!cl_fbOk) cl_fall_box();
    if (g > cl_fbFoot + 6.f) return 0.f;       
    h = cl_hash((U32)I, (U32)J, seed ^ 0x51u);
    *gz = g;
    return cl_rnd(h) < 0.35f ? 0.f : 0.4f + 2.6f * cl_rnd(h >> 16);
}

#define CL_TLIM(b) ((b)->limit + cl_fallTris < GM_MAXT - 8u ? (b)->limit + cl_fallTris : GM_MAXT - 8u)
typedef struct { U32 n; U16 v[12]; } ClPoly;
#define CL_MAX_PIECES 6000u      
static ClPoly cl_pa[CL_MAX_PIECES], cl_pb[CL_MAX_PIECES]; static U8 cl_ps[CL_MAX_PIECES + 2u];
static float cl_axis(Vec3 p, int a) { return a == 0 ? p.x : (a == 1 ? p.y : p.z); }

static U32 cl_ek[131072]; static U16 cl_ev[131072]; static U32 cl_ecount;
static int cl_cut_poly(GmMesh* m, const ClPoly* in, int a, float c, ClPoly* lo, ClPoly* hi, int shared) {
    U32 i;
    lo->n = hi->n = 0;
    for (i = 0; i < in->n; i++) {
        U32 v0 = in->v[i], v1 = in->v[(i + 1u) % in->n]; float d0 = cl_axis(m->pos[v0], a) - c, d1 = cl_axis(m->pos[v1], a) - c;
        int s0 = d0 > 1e-4f ? 1 : (d0 < -1e-4f ? -1 : 0), s1 = d1 > 1e-4f ? 1 : (d1 < -1e-4f ? -1 : 0);
        if (s0 <= 0 && lo->n < 12u) lo->v[lo->n++] = (U16)v0;
        if (s0 >= 0 && hi->n < 12u) hi->v[hi->n++] = (U16)v0;
        if (s0 * s1 < 0) {
            float t = d0 / (d0 - d1), w[2]; U32 idx[2], key = v0 < v1 ? (v0 << 16) | v1 : (v1 << 16) | v0, h = (key * 2654435761u) >> 15; Vec3 p, p0 = m->pos[v0], p1 = m->pos[v1]; int nvx = -1;
            if (shared) for (;;) { if (cl_ek[h] == key) { nvx = cl_ev[h]; break; } if (cl_ek[h] == 0xFFFFFFFFu) break; h = (h + 1u) & 131071u; }
            if (nvx < 0) {
                p.x = p0.x + (p1.x - p0.x) * t; p.y = p0.y + (p1.y - p0.y) * t; p.z = p0.z + (p1.z - p0.z) * t;
                if (a == 0) p.x = c; else if (a == 1) p.y = c; else p.z = c;
                idx[0] = v0; idx[1] = v1; w[0] = 1.f - t; w[1] = t;
                nvx = gm_add_vertex(m, p, idx, w, 2);
                if (nvx < 0) return -1;
                cl_vown[nvx] = 0; cl_vstatic[nvx] = 0;
                if (shared && cl_ecount < 98000u) { cl_ek[h] = key; cl_ev[h] = (U16)nvx; cl_ecount++; }
            }
            if (lo->n < 12u) lo->v[lo->n++] = (U16)nvx;
            if (hi->n < 12u) hi->v[hi->n++] = (U16)nvx;
        }
    }
    return 0;
}
 
static int cl_map(GmMesh* m, U32 f, U32 v) {
    U32 key, h, idx[1]; float w[1]; int nvx;
    if (cl_vown[v] == f + 1u) return (int)v;
    if (!cl_vown[v] && !cl_vstatic[v]) { cl_vown[v] = (U16)(f + 1u); return (int)v; }
    key = (f << 16) | v; h = (key * 2654435761u) >> 16;
    for (;;) {
        if (cl_mk[h] == key) return cl_mv[h];
        if (cl_mk[h] == 0xFFFFFFFFu) break;
        h = (h + 1u) & 65535u;
    }
    if (cl_mcount > 49000u) return -1;
    idx[0] = v; w[0] = 1.f;
    nvx = gm_add_vertex(m, m->pos[v], idx, w, 1);
    if (nvx < 0) return -1;
    cl_vown[nvx] = (U16)(f + 1u); cl_vstatic[nvx] = 0;
    cl_mk[h] = key; cl_mv[h] = (U16)nvx; cl_mcount++;
    return nvx;
}

typedef struct {
    int collision;              
    U16 heapAux;                
    U32 seed;
    U32 rockAux;                
    float leanX, leanY;         
    float P;                    
    U32 limit;                  
    int noHeap;
} ClBuild;

static int cl_shatter(GmMesh* m, U32 t, const ClBuild* b) {
    U32 n = 1, nb, q, a; const float P = b->P; U16 aux = m->aux[t];
    const int room = (!b->collision && (U32)aux == b->rockAux) || (b->collision && (aux & 0xFFu) == 6u);       
    cl_pa[0].n = 3; cl_pa[0].v[0] = m->tri[t * 3]; cl_pa[0].v[1] = m->tri[t * 3 + 1]; cl_pa[0].v[2] = m->tri[t * 3 + 2];
    for (a = 0; a < 3u; a++) {
        float lo = a == 0 ? cl_g.lo.x : (a == 1 ? cl_g.lo.y : cl_g.lo.z);
        nb = 0;
        for (q = 0; q < n; q++) {
            ClPoly cur = cl_pa[q], lp, hp; float mn = 1e30f, mx = -1e30f; U32 i; int k0, k1, k;
            for (i = 0; i < cur.n; i++) { float x = cl_axis(m->pos[cur.v[i]], (int)a); if (x < mn) mn = x; if (x > mx) mx = x; }
            k0 = (int)((mn - lo) / P + 1e-4f); k1 = (int)((mx - lo) / P - 1e-4f);
            if (mn < lo) k0 = -1;
            for (k = k0 + 1; k <= k1 && cur.n >= 3u; k++) {
                if (nb + (n - q) + 2u >= CL_MAX_PIECES) break;                        
                if (m->nv + 16u > b->limit) { cl_overflow = 1; return -1; }
                if (cl_cut_poly(m, &cur, (int)a, lo + (float)k * P, &lp, &hp, 1) < 0) { cl_overflow = 1; return -1; }
                if (lp.n >= 3u) cl_pb[nb++] = lp;
                cur = hp;
            }
            if (cur.n >= 3u && nb < CL_MAX_PIECES) cl_pb[nb++] = cur;
        }
        memcpy(cl_pa, cl_pb, nb * sizeof(ClPoly)); n = nb;
    }
     
    nb = 0;
    for (q = 0; q < n; q++) {
        ClPoly cur = cl_pa[q], lp, hp; Vec3 cen = { 0.f, 0.f, 0.f }, nr = { 0.f, 0.f, 0.f }, p0 = m->pos[cur.v[0]]; U32 i; float inv = 1.f / (float)cur.n, mn = 1e30f, mx = -1e30f, gz = 0.f, sh;
        for (i = 0; i < cur.n; i++) { Vec3 x = m->pos[cur.v[i]]; cen.x += x.x * inv; cen.y += x.y * inv; if (x.z < mn) mn = x.z; if (x.z > mx) mx = x.z; }
        for (i = 1; i + 1u < cur.n; i++) { Vec3 c = gm_cross(gm_sub(m->pos[cur.v[i]], p0), gm_sub(m->pos[cur.v[i + 1u]], p0)); nr.x += c.x; nr.y += c.y; nr.z += c.z; }
        cl_ps[nb] = 0;
        if (!room && P < CL_WHOLE && nr.z * nr.z * 4.f < gm_dot(nr, nr) && (sh = cl_stump_height((int)((cen.x - cl_g.lo.x) / P), (int)((cen.y - cl_g.lo.y) / P), P, b->seed, &gz)) > 0.f && mn < gz + sh - 0.05f && mn > gz - 2.f) {
            if (mx <= gz + sh + 0.05f) cl_ps[nb] = 1;
            else if (nb + 2u < CL_MAX_PIECES) {
                if (m->nv + 16u > b->limit || cl_cut_poly(m, &cur, 2, gz + sh, &lp, &hp, 0) < 0) { cl_overflow = 1; return -1; }
                if (lp.n >= 3u) { cl_pb[nb] = lp; cl_ps[nb] = 1; nb++; cl_ps[nb] = 0; }
                cur = hp;
                if (cur.n < 3u) continue;
            }
        }
        if (nb < CL_MAX_PIECES) cl_pb[nb++] = cur;
    }
    for (q = 0; q < nb; q++) {
        const ClPoly* p = &cl_pb[q]; Vec3 cen = { 0.f, 0.f, 0.f }, nr = { 0.f, 0.f, 0.f }, p0 = m->pos[p->v[0]]; U32 i, fi = 0; float area, inv = 1.f / (float)p->n; int I, J, K, stump = cl_ps[q]; ClFrag* f; U16 mv[12];
        for (i = 0; i < p->n; i++) { Vec3 x = m->pos[p->v[i]]; cen.x += x.x * inv; cen.y += x.y * inv; cen.z += x.z * inv; }
        for (i = 1; i + 1u < p->n; i++) { Vec3 c = gm_cross(gm_sub(m->pos[p->v[i]], p0), gm_sub(m->pos[p->v[i + 1u]], p0)); nr.x += c.x; nr.y += c.y; nr.z += c.z; }
        area = 0.5f * gm_sqrt(gm_dot(nr, nr));
        if (area < 1e-6f) continue;
        I = (int)((cen.x - cl_g.lo.x) / P); J = (int)((cen.y - cl_g.lo.y) / P); K = (int)((cen.z - cl_g.lo.z) / P);
        if (cen.x < cl_g.lo.x) I = 0; if (cen.y < cl_g.lo.y) J = 0; if (cen.z < cl_g.lo.z) K = 0;
        if (m->nv + 16u > b->limit || m->nt + 2u * p->n > CL_TLIM(b)) { cl_overflow = 1; return -1; }
        if (!room && !stump && cl_dead[t] == 2u && !cl_falls(cen)) {       
            cl_keptPieces++;
            for (i = 0; i < p->n; i++) { int x = b->collision ? (int)p->v[i] : cl_map(m, CL_STATIC_FRAG, p->v[i]); if (x < 0) { cl_overflow = 1; return -1; } mv[i] = (U16)x; }
            for (i = 1; i + 1u < p->n; i++) if (gm_add_tri(m, mv[0], mv[i], mv[i + 1u], aux, t) < 0) { cl_overflow = 1; return -1; }
            continue;
        }
        if (stump) {
            for (i = 0; i < p->n; i++) { int x = b->collision ? (int)p->v[i] : cl_map(m, CL_STATIC_FRAG, p->v[i]); if (x < 0) { cl_overflow = 1; return -1; } mv[i] = (U16)x; }
            for (i = 1; i + 1u < p->n; i++) {
                if (gm_add_tri(m, mv[0], mv[i], mv[i + 1u], aux, t) < 0) { cl_overflow = 1; return -1; }
                if (!b->collision && gm_add_tri(m, mv[0], mv[i + 1u], mv[i], aux, t) < 0) { cl_overflow = 1; return -1; }       
                cl_stumpTris++;
            }
            continue;
        }
        if (b->collision) continue;                      
        f = cl_frag_get(I, J, K, &fi);
        for (i = 0; i < p->n; i++) { int x = cl_map(m, fi, p->v[i]); if (x < 0) { cl_overflow = 1; return -1; } mv[i] = (U16)x; }
        for (i = 1; i + 1u < p->n; i++) if (gm_add_tri(m, mv[0], mv[i], mv[i + 1u], aux, t) < 0) { cl_overflow = 1; return -1; }
        f->c0.x += cen.x * area; f->c0.y += cen.y * area; f->c0.z += cen.z * area; f->area += area; f->flat += 0.5f * cl_abs(nr.z);
        f->nsum.x += nr.x; f->nsum.y += nr.y; f->nsum.z += nr.z; f->used = 1;
    }
    return 0;
}

static int cl_build(GmMesh* m, const ClBuild* b) {
    const U32 nt0 = m->nt, nv0 = m->nv; U32 t, k, n, i, j; const U32 nx = cl_g.nx, ny = cl_g.ny;
    cl_fbOk = 0; cl_nFrag = 0; cl_mcount = 0; cl_overflow = 0; cl_coreCut = 0; cl_debrisMade = 0; cl_coreTris = 0; cl_fallTris = 0; cl_stumpTris = 0; cl_Dmax = 0.f; cl_heapV0 = cl_heapV1 = 0; cl_keptPieces = cl_partTris = 0;
    memset(cl_fkey, 0xFF, sizeof(cl_fkey)); memset(cl_mk, 0xFF, sizeof(cl_mk)); memset(cl_ek, 0xFF, sizeof(cl_ek)); cl_ecount = 0;
    memset(cl_vown, 0, sizeof(cl_vown)); memset(cl_vstatic, 0, nv0);
    memset(&cl_frag[CL_STATIC_FRAG], 0, sizeof(ClFrag));
    for (t = 0; t < nt0; t++) {
        Vec3 a = m->pos[m->tri[t * 3]], bb = m->pos[m->tri[t * 3 + 1]], c = m->pos[m->tri[t * 3 + 2]], cen;
        cen.x = (a.x + bb.x + c.x) / 3.f; cen.y = (a.y + bb.y + c.y) / 3.f; cen.z = (a.z + bb.z + c.z) / 3.f;
        { int r = cl_tri_falls(a, bb, c);

          if (!r && ((!b->collision && (U32)m->aux[t] == b->rockAux) || (b->collision && (m->aux[t] & 0xFFu) == 6u))) {
              int ci, cj, ck; if (!cl_fbOk) cl_fall_box();

              if (cl_fb[2] >= 0 && cen.z > cl_fbFoot + 0.5f && cl_cell_of(cen, &ci, &cj, &ck) && ci >= cl_fb[0] && ci <= cl_fb[2] && cj >= cl_fb[1] && cj <= cl_fb[3]) r = 3; }
#ifdef HOST_TEST
          { extern char* getenv(const char*); if (getenv("HOST_ROOMDBG") && ((!b->collision && (U32)m->aux[t] == b->rockAux) || (b->collision && (m->aux[t] & 0xFFu) == 6u))) printf("ROOMTRI %s t %u cen (%.1f %.1f %.1f) r %d fbFoot %.1f fb %d\n", b->collision ? "COL" : "VIS", t, cen.x, cen.y, cen.z, r, cl_fbFoot, cl_fb[2]); }
#endif
          if (r >= 2) r = (b->P > 0.f && b->P < CL_WHOLE && (U32)m->aux[t] != b->rockAux) ? 2 : (r == 3);       
          cl_dead[t] = (U8)r; if (r == 2) cl_partTris++; }
        if (cl_dead[t]) cl_fallTris++; else for (k = 0; k < 3u; k++) cl_vstatic[m->tri[t * 3 + k]] = 1;
    }
#ifdef HOST_TEST
    { extern char* getenv(const char*); float px, py; const char* e = getenv("HOST_TRIAT");
      if (e && sscanf(e, "%f,%f", &px, &py) == 2) for (t = 0; t < nt0; t++) { Vec3 a = m->pos[m->tri[t * 3]], bb = m->pos[m->tri[t * 3 + 1]], c = m->pos[m->tri[t * 3 + 2]];
          float d1 = (px - bb.x) * (a.y - bb.y) - (a.x - bb.x) * (py - bb.y), d2 = (px - c.x) * (bb.y - c.y) - (bb.x - c.x) * (py - c.y), d3 = (px - a.x) * (c.y - a.y) - (c.x - a.x) * (py - a.y);
          if ((d1 < 0 || d2 < 0 || d3 < 0) && (d1 > 0 || d2 > 0 || d3 > 0)) continue;
          { Vec3 cen; int ci, cj, ck, in; U32 cc; cen.x = (a.x + bb.x + c.x) / 3.f; cen.y = (a.y + bb.y + c.y) / 3.f; cen.z = (a.z + bb.z + c.z) / 3.f; in = cl_cell_of(cen, &ci, &cj, &ck); cc = in ? cl_ci((U32)ci, (U32)cj) : 0;
            printf("TRIAT %s tri %u z %.2f dead %u label %u cell %d,%d,%d cf %#x gz %.2f fbFoot %.2f\n", b->collision ? "COL" : "VIS", t, cen.z, cl_dead[t], cl_label_at(cen), ci, cj, ck, in ? cl_cf[cc] : 0, in ? cl_gz[cc] : 0.f, cl_fbFoot); } } }
    { extern char* getenv(const char*); extern double atof(const char*); if (getenv("HOST_TRIDBG") && !b->collision) { float zt = (float)atof(getenv("HOST_TRIDBG")); U32 nd = 0, nk = 0, shown = 0;
        for (t = 0; t < nt0; t++) { Vec3 a = m->pos[m->tri[t * 3]], bb = m->pos[m->tri[t * 3 + 1]], c = m->pos[m->tri[t * 3 + 2]], cen; cen.x = (a.x + bb.x + c.x) / 3.f; cen.y = (a.y + bb.y + c.y) / 3.f; cen.z = (a.z + bb.z + c.z) / 3.f;
            if (cen.z < zt) continue; if (cl_dead[t]) nd++; else { nk++; if (shown++ < 8) { int ci, cj, ck; U32 l = cl_label_at(cen); int in = cl_cell_of(cen, &ci, &cj, &ck); printf("TRIDBG stays: cen (%.1f %.1f %.1f) label %u in grid %d cell %d %d %d cf %#x gz %.1f\n", cen.x, cen.y, cen.z, l, in, ci, cj, ck, in ? cl_cf[cl_ci((U32)ci, (U32)cj)] : 0, in ? cl_gz[cl_ci((U32)ci, (U32)cj)] : 0.f); } } }
        printf("TRIDBG above %.1f: %u fall, %u stay; grid z %.1f .. %.1f\n", zt, nd, nk, cl_g.lo.z, cl_g.lo.z + (float)cl_g.nz * cl_g.cell); } }
#endif
    if (!cl_fallTris) return 0;

    if (!b->collision) {
        memset(cl_xfoot, 0, nx * ny);
        for (t = 0; t < nt0; t++) {
            Vec3 a, bb, c; float e2, f; U32 n2, p, q;
            if (!cl_dead[t]) continue;
            a = m->pos[m->tri[t * 3]]; bb = m->pos[m->tri[t * 3 + 1]]; c = m->pos[m->tri[t * 3 + 2]];
            { Vec3 nr = gm_cross(gm_sub(bb, a), gm_sub(c, a)); if (nr.z * nr.z < 0.25f * gm_dot(nr, nr)) continue; }       
            e2 = gm_dist2(a, bb); f = gm_dist2(bb, c); if (f > e2) e2 = f; f = gm_dist2(c, a); if (f > e2) e2 = f;
            n2 = (U32)(gm_sqrt(e2) / (0.45f * cl_g.cell)) + 1u; if (n2 > 300u) n2 = 300u;
            for (p = 0; p <= n2; p++) for (q = 0; p + q <= n2; q++) {
                float u = (float)p / (float)n2, v = (float)q / (float)n2, fx, fy; Vec3 w;
                w.x = a.x + (bb.x - a.x) * u + (c.x - a.x) * v; w.y = a.y + (bb.y - a.y) * u + (c.y - a.y) * v; w.z = a.z + (bb.z - a.z) * u + (c.z - a.z) * v;
                fx = (w.x - cl_g.lo.x) / cl_g.cell; fy = (w.y - cl_g.lo.y) / cl_g.cell;
                if (!(fx >= 0.f && fy >= 0.f) || (U32)fx >= nx || (U32)fy >= ny) continue;
                if (cl_dead[t] == 2u && !cl_falls(w)) continue;       
                cl_xfoot[cl_ci((U32)fx, (U32)fy)] = 1;
            }
        }
    }
    cl_heap_field(b->leanX, b->leanY);
    if (b->P > 0.f) for (t = 0; t < nt0; t++) {
        if (!cl_dead[t]) continue;
        if ((U32)m->aux[t] != b->rockAux) { if (cl_shatter(m, t, b) < 0) return -1; continue; }
        if (b->collision) continue;

        { Vec3 a = m->pos[m->tri[t * 3]], bb = m->pos[m->tri[t * 3 + 1]], c = m->pos[m->tri[t * 3 + 2]], cen, nr = gm_cross(gm_sub(bb, a), gm_sub(c, a)); float area = 0.5f * gm_sqrt(gm_dot(nr, nr)), tz; int I, J, x; U32 fi = 0, q; U16 mv[3]; ClFrag* f;
          if (area < 1e-6f) continue;
          cen.x = (a.x + bb.x + c.x) / 3.f; cen.y = (a.y + bb.y + c.y) / 3.f; cen.z = (a.z + bb.z + c.z) / 3.f;
          I = b->P < CL_WHOLE ? (int)((cen.x - cl_g.lo.x) / b->P) : 0; J = b->P < CL_WHOLE ? (int)((cen.y - cl_g.lo.y) / b->P) : 0;
          if (I < 0) I = 0; if (J < 0) J = 0;
          if (m->nv + 16u > b->limit || m->nt + 2u > CL_TLIM(b)) { cl_overflow = 1; return -1; }
          f = cl_frag_get(I, J, 0x3FF, &fi);
          for (q = 0; q < 3u; q++) { x = cl_map(m, fi, m->tri[t * 3 + q]); if (x < 0) { cl_overflow = 1; return -1; } mv[q] = (U16)x; }
          if (gm_add_tri(m, mv[0], mv[1], mv[2], m->aux[t], t) < 0) { cl_overflow = 1; return -1; }
          tz = a.z > bb.z ? (a.z > c.z ? a.z : c.z) : (bb.z > c.z ? bb.z : c.z);
          if (!f->used || tz > f->top) f->top = tz;
          f->c0.x += cen.x * area; f->c0.y += cen.y * area; f->c0.z += cen.z * area; f->area += area; f->used = 1; f->rock = 1; }
    }
#ifdef HOST_TEST
    { extern char* getenv(const char*); if (getenv("HOST_DEADDBG") && !b->collision) { U32 hist[64], q, nd = 0; float zlo = 1e30f, zhi = -1e30f; memset(hist, 0, sizeof(hist));
        for (q = 0; q < nt0; q++) if (cl_dead[q]) { Vec3 a = m->pos[m->tri[q * 3]]; nd++; hist[m->aux[q] & 63u]++; if (a.z < zlo) zlo = a.z; if (a.z > zhi) zhi = a.z; }
        printf("DEADDBG %u dead of %u, z %.1f..%.1f, rockAux %u; by aux:", nd, nt0, zlo, zhi, b->rockAux); for (q = 0; q < 64u; q++) if (hist[q]) printf(" %u:%u", q, hist[q]); printf("\n"); } }
#endif

    n = 0; cl_keptOrig = 0;
    for (t = 0; t < m->nt; t++) {
        if (t < nt0 && cl_dead[t]) continue;
        if (t < nt0) cl_keptOrig++;
        if (n != t) { m->tri[n * 3] = m->tri[t * 3]; m->tri[n * 3 + 1] = m->tri[t * 3 + 1]; m->tri[n * 3 + 2] = m->tri[t * 3 + 2]; m->aux[n] = m->aux[t]; if (m->flag) m->flag[n] = m->flag[t]; }
        n++;
    }
    m->nt = n;
#ifdef HOST_TEST
    { extern char* getenv(const char*); if (getenv("HOST_COLDBG")) { U32 c2; float hmax = 0.f, hsum = 0.f; U32 hn = 0; for (c2 = 0; c2 < nx * ny; c2++) if (cl_hv[c2] & 2u) { if (cl_hh[c2] > hmax) hmax = cl_hh[c2]; hsum += cl_hh[c2]; hn++; }
        printf("COLDBG cl_build %s: kept %u of %u (fall %u), allFall %d, heap columns %u, height max %.2f mean %.2f, cap %.2f, P %.2f\n", b->collision ? "COL" : "VIS", n, nt0, cl_fallTris, cl_allFall, hn, hmax, hn ? hsum / (float)hn : 0.f, cl_heapCap, b->P); } }
#endif
#ifdef HOST_TEST
    { extern char* getenv(const char*); if (getenv("HOST_ROOMDBG") && b->collision) { U32 q, c6 = 0; for (q = 0; q < m->nt; q++) if ((m->aux[q] & 0xFFu) == 6u) { Vec3 a = m->pos[m->tri[q * 3]]; if (a.z > 4.6f) c6++; } printf("ROOMDBG COL after dead removal: %u surface-6 tris with a corner above 4.6 (of %u)\n", c6, m->nt); } }
#endif
    if (m->nt > b->limit) { cl_overflow = 1; return -1; }
    if (b->P <= 0.f) { gm_compact(m); memset(cl_vown, 0, sizeof(cl_vown)); }       
    for (i = 0; i < m->nv; i++) cl_vfrag[i] = (U16)((cl_vown[i] && cl_vown[i] != CL_STATIC_FRAG + 1u) ? cl_vown[i] - 1u : CL_V_STATIC);
     
    if (!b->noHeap) {
        U32 step = 1, hx, hy, cells = 0;
        for (i = 0; i < nx * ny; i++) if (cl_hv[i] & 2u) cells++;
        while (cells / (step * step) > 2500u) step++;
        hx = (nx + step - 1u) / step; hy = (ny + step - 1u) / step;
        if ((hx + 1u) * (hy + 1u) > CL_MAX_COL + 600u) return -1;
        cl_heapV0 = m->nv;
        for (j = 0; j <= hy; j++) for (i = 0; i <= hx; i++) {
             
            float sh = 0.f, sb = 0.f, nb = 0.f, nall = 0.f; int a, c, rim = 0, guess = 0; U32 v; Vec3 p;
            cl_hvx[j * (hx + 1u) + i] = 0xFFFFu;
            for (c = (int)(j * step) - (int)step; c < (int)(j * step + step); c++) for (a = (int)(i * step) - (int)step; a < (int)(i * step + step); a++) {
                U32 col;
                nall += 1.f;
                if (a < 0 || c < 0 || a >= (int)nx || c >= (int)ny) { rim = 1; continue; }
                col = cl_ci((U32)a, (U32)c);
                if (cl_hv[col] & 2u) { sh += cl_hh[col]; sb += cl_hb[col]; nb += 1.f; if (cl_hv[col] & 8u) guess = 1; if (!(cl_hv[col] & 4u)) guess |= 2; } else { rim = 1; guess |= 2; }
            }
            if (nb < 1.f) continue;
            if (m->nv >= b->limit || m->nv >= GM_MAXV) { cl_overflow = 1; return -1; }
            v = m->nv++; cl_vgs[v] = (U8)((guess & 1) | ((guess & 2) ? 0 : 2));       
            p.x = cl_g.lo.x + (float)(i * step) * cl_g.cell; p.y = cl_g.lo.y + (float)(j * step) * cl_g.cell;
            if (!rim) { U32 h = cl_hash(i, j, b->seed ^ 0x3Cu); p.x += (cl_rnd(h) - 0.5f) * 0.7f * cl_g.cell * (float)step; p.y += (cl_rnd(h >> 8) - 0.5f) * 0.7f * cl_g.cell * (float)step; }       
            p.z = sb / nb;
            { float H = sh / nall, wv = H > 0.1f ? 1.8f / H : 0.75f, h;       
              if (wv < 0.45f) wv = 0.45f; if (wv > 0.75f) wv = 0.75f;
              h = rim ? -0.25f : H * (1.f + wv * (cl_rnd(cl_hash(i, j, b->seed ^ 0x99u)) - 0.444f));
               
              if (!rim && h > 0.45f) { h += 0.6f * cl_rnd(cl_hash(j, i, b->seed ^ 0x5EEDu)) - 0.15f; }
              cl_vbas[v] = p.z;
              cl_vfin[v] = p.z + h;
              if (b->collision) p.z = cl_vfin[v]; else p.z -= 0.3f; }                  
            m->pos[v] = p; cl_vfrag[v] = CL_V_HEAP; cl_hvx[j * (hx + 1u) + i] = (U16)v;
            for (k = 0; k < m->nf; k++) { U32 d; for (d = 0; d < m->fdim[k]; d++) m->fa[k][v * m->fdim[k] + d] = 0.f; }
            for (k = 0; k < m->nb; k++) { m->ba[k][v * 4] = m->ba[k][v * 4 + 1] = m->ba[k][v * 4 + 2] = 128; m->ba[k][v * 4 + 3] = 255; }
        }
         
        for (j = 0; j < hy; j++) for (i = 0; i < hx; i++) {
            U32 v00 = cl_hvx[j * (hx + 1u) + i], v10 = cl_hvx[j * (hx + 1u) + i + 1u], v01 = cl_hvx[(j + 1u) * (hx + 1u) + i], v11 = cl_hvx[(j + 1u) * (hx + 1u) + i + 1u]; int any = 0, foot = 0; U32 a, c;
            cl_hsq[j * hx + i] = 0;
            if (v00 == 0xFFFFu || v10 == 0xFFFFu || v01 == 0xFFFFu || v11 == 0xFFFFu) continue;
            for (c = j * step; c < (j + 1u) * step && c < ny; c++) for (a = i * step; a < (i + 1u) * step && a < nx; a++) { if (cl_hv[cl_ci(a, c)] & 2u) any = 1; if (cl_hv[cl_ci(a, c)] & 4u) foot = 1; }
            if (!any) continue;
             
            { float lo = cl_vbas[v00], hi = lo, lim = 1.3f * (float)step * cl_g.cell;       
              if (cl_vbas[v10] < lo) lo = cl_vbas[v10]; if (cl_vbas[v10] > hi) hi = cl_vbas[v10]; if (cl_vbas[v01] < lo) lo = cl_vbas[v01]; if (cl_vbas[v01] > hi) hi = cl_vbas[v01];
              if (cl_vbas[v11] < lo) lo = cl_vbas[v11]; if (cl_vbas[v11] > hi) hi = cl_vbas[v11];
              if (lim < 3.f) lim = 3.f;

              (void)foot;
              if (hi - lo > lim) { cl_hsq[j * hx + i] = 2; continue; } }       
            cl_hsq[j * hx + i] = 1;
        }
        for (j = 0; j < hy; j++) for (i = 0; i < hx; i++) {
            U32 v00 = cl_hvx[j * (hx + 1u) + i], v10 = cl_hvx[j * (hx + 1u) + i + 1u], v01 = cl_hvx[(j + 1u) * (hx + 1u) + i], v11 = cl_hvx[(j + 1u) * (hx + 1u) + i + 1u], e;
            if (cl_hsq[j * hx + i] == 2u) {       
                U32 vv[4], q, src[4]; float low2 = 1e30f; src[0] = v00; src[1] = v10; src[2] = v11; src[3] = v01;
                for (q = 0; q < 4u; q++) if (cl_vbas[src[q]] < low2) low2 = cl_vbas[src[q]];
                if (m->nv + 4u > b->limit || m->nv + 4u > GM_MAXV || m->nt + 2u > b->limit || m->nt + 2u > GM_MAXT) { cl_overflow = 1; return -1; }
                for (q = 0; q < 4u; q++) {
                    U32 v = m->nv++, kk; Vec3 pp = m->pos[src[q]];
                    pp.z = low2 + 0.15f; cl_vfin[v] = pp.z; cl_vbas[v] = low2; cl_vgs[v] = cl_vgs[src[q]]; cl_vfrag[v] = CL_V_HEAP;
                    if (!b->collision) pp.z = low2 - 0.3f;
                    m->pos[v] = pp; vv[q] = v;
                    for (kk = 0; kk < m->nf; kk++) { U32 d; for (d = 0; d < m->fdim[kk]; d++) m->fa[kk][v * m->fdim[kk] + d] = m->fa[kk][src[q] * m->fdim[kk] + d]; }
                    for (kk = 0; kk < m->nb; kk++) { m->ba[kk][v * 4] = m->ba[kk][v * 4 + 1] = m->ba[kk][v * 4 + 2] = 128; m->ba[kk][v * 4 + 3] = 255; }
                }
                if (b->collision) { gm_add_tri(m, vv[0], vv[2], vv[1], b->heapAux, 0); gm_add_tri(m, vv[0], vv[3], vv[2], b->heapAux, 0); }
                else { gm_add_tri(m, vv[0], vv[1], vv[2], b->heapAux, 0); gm_add_tri(m, vv[0], vv[2], vv[3], b->heapAux, 0); }
                if (m->flag) { m->flag[m->nt - 1u] = 0; m->flag[m->nt - 2u] = 0; }
                continue;
            }
            if (cl_hsq[j * hx + i] != 1u) continue;
            if (m->nt + 2u > b->limit || m->nt + 2u > GM_MAXT) { cl_overflow = 1; return -1; }
             
            if ((i + j) & 1u) {
                if (b->collision) { gm_add_tri(m, v00, v11, v10, b->heapAux, 0); gm_add_tri(m, v00, v01, v11, b->heapAux, 0); }
                else { gm_add_tri(m, v00, v10, v11, b->heapAux, 0); gm_add_tri(m, v00, v11, v01, b->heapAux, 0); }
            } else {
                if (b->collision) { gm_add_tri(m, v00, v01, v10, b->heapAux, 0); gm_add_tri(m, v10, v01, v11, b->heapAux, 0); }
                else { gm_add_tri(m, v00, v10, v01, b->heapAux, 0); gm_add_tri(m, v10, v11, v01, b->heapAux, 0); }
            }
            if (m->flag) { m->flag[m->nt - 1u] = 0; m->flag[m->nt - 2u] = 0; }

            for (e = 0; e < 4u; e++) {
                static const int nbr[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } }; int a2 = (int)i + nbr[e][0], b2 = (int)j + nbr[e][1]; U32 va, vb, q, bot[2], ns = 0; float depth[2] = { 25.f, 25.f };
                if (a2 >= 0 && b2 >= 0 && a2 < (int)hx && b2 < (int)hy) ns = cl_hsq[(U32)b2 * hx + (U32)a2];
                if (ns == 1u) continue;
                va = e == 0u ? v00 : (e == 1u ? v10 : (e == 2u ? v11 : v01)); vb = e == 0u ? v10 : (e == 1u ? v11 : (e == 2u ? v01 : v00));
                if (ns == 2u) {       
                    float low2 = 1e30f; U32 qa, qb, lowGuess = 0;
                    for (qb = 0; qb < 2u; qb++) for (qa = 0; qa < 2u; qa++) { U32 vv = cl_hvx[((U32)b2 + qb) * (hx + 1u) + (U32)a2 + qa]; if (vv != 0xFFFFu && cl_vbas[vv] < low2) { low2 = cl_vbas[vv]; lowGuess = cl_vgs[vv] & 1u; } }
                    if (low2 > 1e29f) continue;
                    if (!lowGuess && !(cl_vgs[va] & cl_vgs[vb] & 2u)) continue;       
                    depth[0] = cl_vbas[va] - low2 + 0.3f; depth[1] = cl_vbas[vb] - low2 + 0.3f;
                    if (depth[0] < 0.8f && depth[1] < 0.8f) continue;       
                    if (depth[0] < 0.3f) depth[0] = 0.3f; if (depth[1] < 0.3f) depth[1] = 0.3f;
                } else if (!(cl_vgs[va] & cl_vgs[vb] & 1u)) continue;
                if (m->nv + 2u > b->limit || m->nv + 2u > GM_MAXV || m->nt + 4u > b->limit || m->nt + 4u > GM_MAXT) { cl_overflow = 1; return -1; }
                for (q = 0; q < 2u; q++) {
                    U32 src = q ? vb : va, v = m->nv++, kk; Vec3 pp = m->pos[src];
                    pp.z = cl_vbas[src] - depth[q]; m->pos[v] = pp; cl_vfrag[v] = CL_V_HEAP; cl_vfin[v] = pp.z; cl_vbas[v] = pp.z; cl_vgs[v] = 1; bot[q] = v;
                    for (kk = 0; kk < m->nf; kk++) { U32 d; for (d = 0; d < m->fdim[kk]; d++) m->fa[kk][v * m->fdim[kk] + d] = 0.f; }
                    for (kk = 0; kk < m->nb; kk++) { m->ba[kk][v * 4] = m->ba[kk][v * 4 + 1] = m->ba[kk][v * 4 + 2] = 128; m->ba[kk][v * 4 + 3] = 255; }
                }
                gm_add_tri(m, va, vb, bot[1], b->heapAux, 0); gm_add_tri(m, va, bot[1], bot[0], b->heapAux, 0);
                if (m->flag) { m->flag[m->nt - 1u] = 0; m->flag[m->nt - 2u] = 0; }
                if (!b->collision) { gm_add_tri(m, vb, va, bot[1], b->heapAux, 0); gm_add_tri(m, bot[1], va, bot[0], b->heapAux, 0); if (m->flag) { m->flag[m->nt - 1u] = 0; m->flag[m->nt - 2u] = 0; } }       
            }
        }

        if (!b->collision) for (j = 0; j < hy; j++) for (i = 0; i < hx; i++) {
            U32 sq = cl_hsq[j * hx + i], e, c4[4]; float base = 1e30f;
            if (sq != 1u && sq != 2u) continue;
            c4[0] = cl_hvx[j * (hx + 1u) + i]; c4[1] = cl_hvx[j * (hx + 1u) + i + 1u]; c4[2] = cl_hvx[(j + 1u) * (hx + 1u) + i + 1u]; c4[3] = cl_hvx[(j + 1u) * (hx + 1u) + i];
            for (e = 0; e < 4u; e++) if (c4[e] != 0xFFFFu && cl_vbas[c4[e]] < base) base = cl_vbas[c4[e]];
            if (base > 1e29f) continue;
            if (sq == 1u) { U32 g4 = 0; for (e = 0; e < 4u; e++) if (c4[e] != 0xFFFFu && (cl_vgs[c4[e]] & 1u)) g4 = 1; if (!g4) continue; }       
            for (e = 0; e < 4u; e++) {
                static const int nbr[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } }; int a2 = (int)i + nbr[e][0], b2 = (int)j + nbr[e][1]; U32 ns = 0, a, c, n = 0, q, vv[4]; float nbz = 0.f; Vec3 pa, pb;
                if (a2 >= 0 && b2 >= 0 && a2 < (int)hx && b2 < (int)hy) ns = cl_hsq[(U32)b2 * hx + (U32)a2];
                if (ns == 1u || a2 < 0 || b2 < 0 || a2 >= (int)hx || b2 >= (int)hy) continue;
                for (c = (U32)b2 * step; c < ((U32)b2 + 1u) * step && c < ny; c++) for (a = (U32)a2 * step; a < ((U32)a2 + 1u) * step && a < nx; a++) { U32 col = cl_ci(a, c); if ((cl_hv[col] & 1u) && cl_real[col]) { nbz += cl_hb[col]; n++; } }
                if (!n) continue;
                nbz /= (float)n;
                if (nbz < base + 0.8f || nbz > base + 30.f) continue;
                if (m->nv + 4u > b->limit || m->nv + 4u > GM_MAXV || m->nt + 4u > b->limit || m->nt + 4u > GM_MAXT) { cl_overflow = 1; return -1; }
                pa = m->pos[c4[e]]; pb = m->pos[c4[(e + 1u) & 3u]];
                for (q = 0; q < 4u; q++) {
                    U32 v = m->nv++, kk; Vec3 pp = q & 1u ? pb : pa;
                    pp.z = q < 2u ? base - 0.3f : nbz + 0.05f;
                    m->pos[v] = pp; cl_vfrag[v] = CL_V_HEAP; cl_vfin[v] = pp.z; cl_vbas[v] = pp.z; cl_vgs[v] = 1; vv[q] = v;
                    if (q >= 2u) m->pos[v].z = base - 0.3f;       
                    for (kk = 0; kk < m->nf; kk++) { U32 d; for (d = 0; d < m->fdim[kk]; d++) m->fa[kk][v * m->fdim[kk] + d] = 0.f; }
                    for (kk = 0; kk < m->nb; kk++) { m->ba[kk][v * 4] = m->ba[kk][v * 4 + 1] = m->ba[kk][v * 4 + 2] = 128; m->ba[kk][v * 4 + 3] = 255; }
                }
                gm_add_tri(m, vv[0], vv[1], vv[3], b->heapAux, 0); gm_add_tri(m, vv[0], vv[3], vv[2], b->heapAux, 0);
                gm_add_tri(m, vv[0], vv[3], vv[1], b->heapAux, 0); gm_add_tri(m, vv[0], vv[2], vv[3], b->heapAux, 0);       
                if (m->flag) { m->flag[m->nt - 1u] = m->flag[m->nt - 2u] = m->flag[m->nt - 3u] = m->flag[m->nt - 4u] = 0; }
            }
        }

        {

            for (j = 0; j < hy; j++) for (i = 0; i < hx; i++) {
                float flat; U32 c4[4] = { cl_hvx[j * (hx + 1u) + i], cl_hvx[j * (hx + 1u) + i + 1u], cl_hvx[(j + 1u) * (hx + 1u) + i + 1u], cl_hvx[(j + 1u) * (hx + 1u) + i] }, q, vv[4];
                if (c4[0] == 0xFFFFu || c4[1] == 0xFFFFu || c4[2] == 0xFFFFu || c4[3] == 0xFFFFu) continue;
                if (m->nv + 4u > b->limit || m->nv + 4u > GM_MAXV || m->nt + 2u > b->limit || m->nt + 2u > GM_MAXT) break;
                { float zlo = 1e30f, zhi = -1e30f; for (q = 0; q < 4u; q++) { if (cl_vbas[c4[q]] < zlo) zlo = cl_vbas[c4[q]]; if (cl_vbas[c4[q]] > zhi) zhi = cl_vbas[c4[q]]; } flat = zhi - zlo > 3.f ? zlo : 1e30f; }       
                for (q = 0; q < 4u; q++) {
                    U32 v = m->nv++, kk; Vec3 pp = m->pos[c4[q]]; pp.z = (flat < 1e29f ? flat : cl_vbas[c4[q]]) - 0.6f;
                    m->pos[v] = pp; cl_vfrag[v] = CL_V_HEAP; cl_vfin[v] = pp.z; cl_vbas[v] = pp.z; cl_vgs[v] = 1; vv[q] = v;
                    for (kk = 0; kk < m->nf; kk++) { U32 d; for (d = 0; d < m->fdim[kk]; d++) m->fa[kk][v * m->fdim[kk] + d] = 0.f; }
                    for (kk = 0; kk < m->nb; kk++) { m->ba[kk][v * 4] = m->ba[kk][v * 4 + 1] = m->ba[kk][v * 4 + 2] = 128; m->ba[kk][v * 4 + 3] = 255; }
                }
                gm_add_tri(m, vv[0], vv[1], vv[2], b->heapAux, 0); gm_add_tri(m, vv[0], vv[2], vv[3], b->heapAux, 0);
                if (m->flag) { m->flag[m->nt - 1u] = m->flag[m->nt - 2u] = 0; }
            }

            { float zu = 1e30f; U32 c, i0 = nx, i1 = 0, j0 = ny, j1 = 0, nc = 0;
              for (c = 0; c < nx * ny; c++) if ((cl_hv[c] & 3u) == 3u) { U32 a = c % nx, bb = c / nx; if (cl_hb[c] < zu) zu = cl_hb[c]; if (a < i0) i0 = a; if (a > i1) i1 = a; if (bb < j0) j0 = bb; if (bb > j1) j1 = bb; }
#ifdef HOST_TEST
              { extern char* getenv(const char*); if (getenv("HOST_NOUNDER2")) zu = 1e30f; }
#endif
              for (c = 0; c < nx * ny; c++) cl_tmp[c] = 0;
              if (zu < 1e29f) for (c = 0; c < nx * ny; c++) {
                  U32 a = c % nx, bb = c / nx, ci = a / step, cj = bb / step; int di, dj, near_;
                  { U32 c4[4] = { cl_hvx[cj * (hx + 1u) + ci], cl_hvx[cj * (hx + 1u) + ci + 1u], cl_hvx[(cj + 1u) * (hx + 1u) + ci + 1u], cl_hvx[(cj + 1u) * (hx + 1u) + ci] };
                    if (c4[0] != 0xFFFFu && c4[1] != 0xFFFFu && c4[2] != 0xFFFFu && c4[3] != 0xFFFFu) continue; }       

                  cl_ulz[c] = (cl_hv[c] & 1u) ? cl_hb[c] - 0.6f : zu - 0.6f;
                  if (0 && (cl_hv[c] & 1u) && (cl_hb[c] > zu + 2.5f || cl_hb[c] < zu - 1.5f)) continue;       
                  near_ = (a >= i0 && a <= i1 && bb >= j0 && bb <= j1);
                  for (dj = -4; dj <= 4 && !near_; dj++) for (di = -4; di <= 4; di++) { int x = (int)a + di, y = (int)bb + dj; U32 c2; if (x < 0 || y < 0 || x >= (int)nx || y >= (int)ny) continue; c2 = cl_ci((U32)x, (U32)y); if (cl_xfoot[c2] || (cl_cf[c2] & 4u) || (cl_hv[c2] & 2u)) { near_ = 1; break; } }
                  if (near_) { cl_tmp[c] = 1; nc++; } }
              if (nc) {       
                  U32 c3, pass; for (pass = 0; pass < 3u; pass++) for (c3 = 0; c3 < nx * ny; c3++) if (cl_tmp[c3] && !(cl_hv[c3] & 1u)) {
                      int ea, eb, x0 = (int)(c3 % nx), y0 = (int)(c3 / nx); float sum = 0.f; U32 nn = 0;
                      for (eb = -1; eb <= 1; eb++) for (ea = -1; ea <= 1; ea++) { int x = x0 + ea, y = y0 + eb; U32 c4; if ((!ea && !eb) || x < 0 || y < 0 || x >= (int)nx || y >= (int)ny) continue; c4 = cl_ci((U32)x, (U32)y); if (cl_tmp[c4] && ((cl_hv[c4] & 1u) || (pass && (cl_hv[c4] & 128u)))) { sum += cl_ulz[c4]; nn++; } }
                      if (nn) { cl_ulz[c3] = sum / (float)nn; cl_hv[c3] |= 128u; } }
                  for (c3 = 0; c3 < nx * ny; c3++) cl_hv[c3] &= (U8)~128u; }
              if (nc) {       
                  U32 a, bb, nxc = nx + 1u; float zq = zu - 0.6f;
                  for (c = 0; c < nxc * (ny + 1u) && c < CL_MAX_COL + 2u * CL_MAX_COL / 64u; c++) cl_ulIdx[c] = 0xFFFFu;
                  for (c = 0; c < nx * ny; c++) if (cl_tmp[c]) {
                      U32 q, vv[4]; a = c % nx; bb = c / nx;
                      for (q = 0; q < 4u; q++) {
                          U32 ca = (q == 1u || q == 2u) ? a + 1u : a, cb = (q >= 2u) ? bb + 1u : bb, key = cb * nxc + ca;
                          if (key >= CL_MAX_COL + 2u * CL_MAX_COL / 64u) { vv[q] = 0xFFFFu; break; }
                          { int ea, eb, apart = 0;       
                            for (eb = -1; eb <= 0; eb++) for (ea = -1; ea <= 0; ea++) { int x = (int)ca + ea, y = (int)cb + eb; U32 c2; if (x < 0 || y < 0 || x >= (int)nx || y >= (int)ny) continue; c2 = cl_ci((U32)x, (U32)y); if (cl_tmp[c2] && ab(cl_ulz[c2] - cl_ulz[c]) > 3.f) apart = 1; }       
                            if (apart) {
                                U32 v, kk; Vec3 pp;
                                if (m->nv + 1u > b->limit || m->nv + 1u > GM_MAXV) { vv[q] = 0xFFFFu; break; }
                                v = m->nv++; pp.x = cl_g.lo.x + (float)ca * cl_g.cell; pp.y = cl_g.lo.y + (float)cb * cl_g.cell; pp.z = cl_ulz[c];
                                m->pos[v] = pp; cl_vfrag[v] = CL_V_HEAP; cl_vfin[v] = pp.z; cl_vbas[v] = pp.z; cl_vgs[v] = 1;
                                for (kk = 0; kk < m->nf; kk++) { U32 d; for (d = 0; d < m->fdim[kk]; d++) m->fa[kk][v * m->fdim[kk] + d] = 0.f; }
                                for (kk = 0; kk < m->nb; kk++) { m->ba[kk][v * 4] = m->ba[kk][v * 4 + 1] = m->ba[kk][v * 4 + 2] = 128; m->ba[kk][v * 4 + 3] = 255; }
                                vv[q] = (U16)v; continue; } }
                          if (cl_ulIdx[key] == 0xFFFFu) {
                              U32 v, kk; Vec3 pp;
                              if (m->nv + 1u > b->limit || m->nv + 1u > GM_MAXV) { vv[q] = 0xFFFFu; break; }
                              v = m->nv++; pp.x = cl_g.lo.x + (float)ca * cl_g.cell; pp.y = cl_g.lo.y + (float)cb * cl_g.cell; pp.z = zq;
                              { int ea, eb; float lowest = 1e30f;       
                                for (eb = -1; eb <= 0; eb++) for (ea = -1; ea <= 0; ea++) { int x = (int)ca + ea, y = (int)cb + eb; U32 c2; if (x < 0 || y < 0 || x >= (int)nx || y >= (int)ny) continue; c2 = cl_ci((U32)x, (U32)y); if (cl_tmp[c2] && cl_ulz[c2] < lowest) lowest = cl_ulz[c2]; }
                                if (lowest < 1e29f) pp.z = lowest; }
                              m->pos[v] = pp; cl_vfrag[v] = CL_V_HEAP; cl_vfin[v] = pp.z; cl_vbas[v] = pp.z; cl_vgs[v] = 1;
                              for (kk = 0; kk < m->nf; kk++) { U32 d; for (d = 0; d < m->fdim[kk]; d++) m->fa[kk][v * m->fdim[kk] + d] = 0.f; }
                              for (kk = 0; kk < m->nb; kk++) { m->ba[kk][v * 4] = m->ba[kk][v * 4 + 1] = m->ba[kk][v * 4 + 2] = 128; m->ba[kk][v * 4 + 3] = 255; }
                              cl_ulIdx[key] = (U16)v; }
                          vv[q] = cl_ulIdx[key]; }
                      if (q < 4u || m->nt + 2u > b->limit || m->nt + 2u > GM_MAXT) break;
                      gm_add_tri(m, vv[0], vv[1], vv[2], b->heapAux, 0); gm_add_tri(m, vv[0], vv[2], vv[3], b->heapAux, 0);
                      if (m->flag) { m->flag[m->nt - 1u] = m->flag[m->nt - 2u] = 0; }
                      { static const int nb4[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } }; U32 e;       
                        for (e = 0; e < 4u; e++) { int x = (int)a + nb4[e][0], y = (int)bb + nb4[e][1]; U32 c2, va, vb, sk[4], k2; float zlo;
                            if (x < 0 || y < 0 || x >= (int)nx || y >= (int)ny) continue; c2 = cl_ci((U32)x, (U32)y);
                            if (!cl_tmp[c2] || cl_ulz[c2] > cl_ulz[c] - 1e30f) continue;       
                            zlo = cl_ulz[c2] - 0.2f; va = vv[e]; vb = vv[(e + 1u) & 3u];
                            if (m->nv + 4u > b->limit || m->nv + 4u > GM_MAXV || m->nt + 4u > b->limit || m->nt + 4u > GM_MAXT) break;
                            for (k2 = 0; k2 < 4u; k2++) { U32 v = m->nv++, kk; Vec3 pp = m->pos[k2 < 2u ? (k2 ? vb : va) : (k2 == 2u ? vb : va)]; if (k2 >= 2u) pp.z = zlo;
                                m->pos[v] = pp; cl_vfrag[v] = CL_V_HEAP; cl_vfin[v] = pp.z; cl_vbas[v] = pp.z; cl_vgs[v] = 1; sk[k2] = v;
                                for (kk = 0; kk < m->nf; kk++) { U32 d; for (d = 0; d < m->fdim[kk]; d++) m->fa[kk][v * m->fdim[kk] + d] = 0.f; }
                                for (kk = 0; kk < m->nb; kk++) { m->ba[kk][v * 4] = m->ba[kk][v * 4 + 1] = m->ba[kk][v * 4 + 2] = 128; m->ba[kk][v * 4 + 3] = 255; } }
                            gm_add_tri(m, sk[0], sk[1], sk[2], b->heapAux, 0); gm_add_tri(m, sk[0], sk[2], sk[3], b->heapAux, 0);
                            gm_add_tri(m, sk[0], sk[2], sk[1], b->heapAux, 0); gm_add_tri(m, sk[0], sk[3], sk[2], b->heapAux, 0);       
                            if (m->flag) { m->flag[m->nt - 1u] = m->flag[m->nt - 2u] = m->flag[m->nt - 3u] = m->flag[m->nt - 4u] = 0; } } }
                  } }
              for (c = 0; c < nx * ny; c++) cl_tmp[c] = 0; }
        }
#ifdef HOST_TEST
        { extern char* getenv(const char*); extern int sscanf(const char*, const char*, ...); const char* e = getenv("HOST_CELLAT"); float px, py; int nn;
          while (e && !b->collision && sscanf(e, "%f,%f%n", &px, &py, &nn) == 2) { float fx = (px - cl_g.lo.x) / cl_g.cell, fy = (py - cl_g.lo.y) / cl_g.cell;
              if (fx >= 0.f && fy >= 0.f && (U32)fx < nx && (U32)fy < ny) { U32 c = cl_ci((U32)fx, (U32)fy), ci = (U32)fx / step, cj = (U32)fy / step; U32 c4[4] = { cl_hvx[cj * (hx + 1u) + ci], cl_hvx[cj * (hx + 1u) + ci + 1u], cl_hvx[(cj + 1u) * (hx + 1u) + ci + 1u], cl_hvx[(cj + 1u) * (hx + 1u) + ci] };
                  printf("CELLAT local (%.1f %.1f) cell %u,%u: cf %#x hv %#x hb %.2f hh %.2f gz %.2f xfoot %u real %u coarse corners %u %u %u %u\n", px, py, (U32)fx, (U32)fy, cl_cf[c], cl_hv[c], cl_hb[c], cl_hh[c], cl_gz[c], cl_xfoot[c], cl_real[c], c4[0] != 0xFFFFu, c4[1] != 0xFFFFu, c4[2] != 0xFFFFu, c4[3] != 0xFFFFu); }
              else printf("CELLAT local (%.1f %.1f): outside the grid (%u x %u, cell %.2f, lo %.1f %.1f)\n", px, py, nx, ny, cl_g.cell, cl_g.lo.x, cl_g.lo.y);
              e += nn; if (*e == ';') e++; else break; } }
#endif
        cl_heapV1 = m->nv;

#ifdef HOST_TEST
        { extern char* getenv(const char*); if (getenv("HOST_NODEBRIS")) goto nodebris; }
#endif
        if (cl_heapArea > 6.f && (!b->collision || cl_debrisVis)) {       
            U32 want = (U32)(cl_heapArea / 6.f), room, made = 0, tries = 0, v0, t0, vv; U32 lim = b->limit - b->limit / 10u;       
            if (want > 420u) want = 420u; if (want < 4u) want = 4u;
            if (b->collision && want > cl_debrisVis) want = cl_debrisVis;
            cl_kitCoarse = b->collision;
            room = m->nt + 400u < lim ? (lim - m->nt - 400u) / 30u : 0u; if (want > room) want = room;
            room = m->nv + 400u < lim ? (lim - m->nv - 400u) / 30u : 0u; if (want > room) want = room;
            while (made < want && tries < want * 6u) {
                U32 h = cl_hash(tries++, b->seed, 0xDEB5u), c = (U32)(cl_rnd(h) * (float)(nx * ny)) % (nx * ny), kindR = (h >> 16) % 100u; float z, sz, bury; int kind; Vec3 p;
                if (!(cl_hv[c] & 2u) || ((cl_hv[c] & 4u) == 0u && (h & 0x80000000u))) continue;       
                p.x = cl_g.lo.x + ((float)(c % nx) + cl_rnd(h >> 4)) * cl_g.cell; p.y = cl_g.lo.y + ((float)(c / nx) + cl_rnd(h >> 9)) * cl_g.cell;
                if (!cl_heap_at(p.x, p.y, &z)) continue;
                kind = kindR < 45u ? 0 : (kindR < 72u ? 1 : 2);       
                sz = kind == 0 ? 0.35f + 1.5f * cl_rnd(h >> 13) * cl_rnd(h >> 21) : (kind == 1 ? 1.1f + 2.2f * cl_rnd(h >> 13) : (kind == 2 ? 3.f + 8.f * cl_rnd(h >> 13) : 1.8f + 2.5f * cl_rnd(h >> 13)));
                if (kind >= 2 && cl_hh[c] < 0.6f) { kind = 0; sz = 0.35f + 1.5f * cl_rnd(h >> 13) * cl_rnd(h >> 21); }       
                bury = kind == 2 ? 0.3f * cl_rnd(h >> 2) : 0.25f * sz;
                p.z = z - bury - 0.08f;
                v0 = m->nv; t0 = m->nt; cl_kitFrag = CL_V_HEAP;
                if (cl_kit_thing(m, lim, p, kind, sz, h, b->heapAux) < 0) { m->nv = v0; m->nt = t0; break; }
                { int off = 0; U32 cx, cy; float hs = kind == 2 ? 0.55f * sz : 1.0f * sz;       
                  for (cx = 0; cx < 3u && !off; cx++) for (cy = 0; cy < 3u && !off; cy++) { float fx = (p.x + hs * ((float)cx - 1.f) - cl_g.lo.x) / cl_g.cell, fy = (p.y + hs * ((float)cy - 1.f) - cl_g.lo.y) / cl_g.cell; if (!(fx >= 0.f && fy >= 0.f) || (U32)fx >= nx || (U32)fy >= ny || !(cl_hv[cl_ci((U32)fx, (U32)fy)] & 2u) || ab(cl_hb[cl_ci((U32)fx, (U32)fy)] - cl_hb[c]) > 2.5f) off = 1; }       
                  if (off) { m->nv = v0; m->nt = t0; continue; } }
                { float lo = 1e30f; for (vv = v0; vv < m->nv; vv++) if (m->pos[vv].z < lo) lo = m->pos[vv].z;       
                  if (lo < cl_hb[c] - 0.4f) for (vv = v0; vv < m->nv; vv++) m->pos[vv].z += cl_hb[c] - 0.4f - lo; }
                for (vv = v0; vv < m->nv; vv++) { float rise = cl_hh[c] + 1.2f + (kind == 2 ? 0.5f * sz : 0.6f * sz); cl_vfin[vv] = m->pos[vv].z; cl_vbas[vv] = cl_hb[c]; cl_vgs[vv] = 2; if (!b->collision) m->pos[vv].z -= rise; }
#ifdef HOST_TEST
                { extern char* getenv(const char*); if (getenv("HOST_TALL")) { float lo = 1e30f, hi = -1e30f; for (vv = v0; vv < m->nv; vv++) { if (cl_vfin[vv] < lo) lo = cl_vfin[vv]; if (cl_vfin[vv] > hi) hi = cl_vfin[vv]; } if (hi - lo > 4.f) printf("THING kind %d size %.2f at (%.2f %.2f %.2f) z %.2f..%.2f\n", kind, sz, p.x, p.y, p.z, lo, hi); } }
#endif
                made++;
            }
            cl_kitFrag = CL_V_STATIC; cl_kitCoarse = 0; if (!b->collision) cl_debrisMade = cl_debrisVis = made;
#ifdef HOST_TEST
            { extern char* getenv(const char*); if (getenv("HOST_COLDBG")) printf("COLDBG kit %s: %u things (wanted %u, tries %u), mesh t %u\n", b->collision ? "COL" : "VIS", made, want, tries, m->nt); }
#endif
        }
#ifdef HOST_TEST
        nodebris: ;
#endif
    }
    if (b->collision || !cl_nFrag) return (int)cl_fallTris;

    if (CL_CORE && b->P > 0.f && b->P < CL_WHOLE) {

        static const int dir[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        U32 lim = b->limit - b->limit / 20u, c, d; const float in = cl_g.cell * 0.35f, ia = cl_g.cell * 0.02f; int full = 0;       
         
        for (c = 0; c < nx * ny; c++) { U32 k, k0 = cl_g.nz, k1 = 0; cl_coreB[c] = 1e30f; cl_coreT[c] = -1e30f;
            for (k = 0; k < cl_g.nz; k++) { U32 l = cl_lab[cl_vi(c % nx, c / nx, k)]; if (l >= 2u && cl_fall[l]) { if (k0 == cl_g.nz) k0 = k; k1 = k; } }
            if (k0 == cl_g.nz) continue;
            cl_coreB[c] = cl_g.lo.z + (float)k0 * cl_g.cell; cl_coreT[c] = cl_g.lo.z + (float)(k1 + 1u) * cl_g.cell - 0.5f;
            if ((cl_cf[c] & 1u) && cl_coreB[c] < cl_gz[c]) cl_coreB[c] = cl_gz[c];
            if (cl_coreT[c] < cl_coreB[c] + 1.f) cl_coreT[c] = -1e30f; }
        for (d = 0; d < 5u && !full; d++) {
            U32 outer = d < 2u ? ny : nx, inner = d < 2u ? nx : ny, o, i;       
            if (d == 4u) { outer = ny; inner = nx; }
            for (o = 0; o < outer && !full; o++) {
                float lo = 0.f, zt = 0.f; U32 run = 0, start = 0;
                for (i = 0; i <= inner && !full; i++) {
                    int need = 0; float lo2 = 0.f, zt2 = 0.f; U32 cc = 0;
                    if (i < inner) {
                        U32 ci = d < 2u ? i : o, cj = d < 2u ? o : i; if (d == 4u) { ci = i; cj = o; }
                        cc = cl_ci(ci, cj);
                        if (cl_coreT[cc] > -1e29f) {
                            if (d < 4u) { int a = (int)ci + dir[d][0], bb = (int)cj + dir[d][1]; float nb = -1e30f;
                                if (a >= 0 && bb >= 0 && a < (int)nx && bb < (int)ny) nb = cl_coreT[cl_ci((U32)a, (U32)bb)];

                                if (nb < cl_coreT[cc] - 2.5f) { need = 1; lo2 = nb > cl_coreB[cc] ? nb : cl_coreB[cc]; zt2 = cl_coreT[cc]; } }
                            else { need = 1; lo2 = cl_coreB[cc]; zt2 = cl_coreT[cc]; } } }
                    if (need && run && lo2 > lo - 0.05f && lo2 < lo + 0.05f && zt2 > zt - 0.05f && zt2 < zt + 0.05f) { run++; continue; }
                    if (run) {       
                        Vec3 q[4]; U32 vq[4], e; float x0, x1, y0, y1, area; int I, J; U32 fi = 0; ClFrag* f; Vec3 ctr;
                        if (d < 2u) {       
                            float xw = cl_g.lo.x + ((float)o + (d == 0u ? 1.f : 0.f)) * cl_g.cell - (float)dir[d][0] * in;
                            y0 = cl_g.lo.y + (float)start * cl_g.cell + ia; y1 = cl_g.lo.y + (float)(start + run) * cl_g.cell - ia;
                            q[0] = cl_v3(xw, y0, lo); q[1] = cl_v3(xw, y1, lo); q[2] = cl_v3(xw, y1, zt); q[3] = cl_v3(xw, y0, zt); area = (zt - lo) * (y1 - y0);
                            ctr = cl_v3(xw, 0.5f * (y0 + y1), 0.5f * (lo + zt));
                        } else if (d < 4u) {       
                            float yw = cl_g.lo.y + ((float)o + (d == 2u ? 1.f : 0.f)) * cl_g.cell - (float)dir[d][1] * in;
                            x0 = cl_g.lo.x + (float)start * cl_g.cell + ia; x1 = cl_g.lo.x + (float)(start + run) * cl_g.cell - ia;
                            q[0] = cl_v3(x0, yw, lo); q[1] = cl_v3(x1, yw, lo); q[2] = cl_v3(x1, yw, zt); q[3] = cl_v3(x0, yw, zt); area = (zt - lo) * (x1 - x0);
                            ctr = cl_v3(0.5f * (x0 + x1), yw, 0.5f * (lo + zt));
                        } else {       
                            x0 = cl_g.lo.x + (float)start * cl_g.cell + ia; x1 = cl_g.lo.x + (float)(start + run) * cl_g.cell - ia; y0 = cl_g.lo.y + (float)o * cl_g.cell + ia; y1 = cl_g.lo.y + ((float)o + 1.f) * cl_g.cell - ia;
                            q[0] = cl_v3(x0, y0, zt); q[1] = cl_v3(x1, y0, zt); q[2] = cl_v3(x1, y1, zt); q[3] = cl_v3(x0, y1, zt); area = (x1 - x0) * (y1 - y0);
                            ctr = cl_v3(0.5f * (x0 + x1), 0.5f * (y0 + y1), zt);
                        }
                        I = (int)((ctr.x - cl_g.lo.x) / b->P); J = (int)((ctr.y - cl_g.lo.y) / b->P); if (I < 0) I = 0; if (J < 0) J = 0;
                        f = cl_frag_get(I, J, 0x3FE, &fi); cl_kitFrag = fi;
                        if (m->nv + 4u > lim || m->nt + 4u > lim) { full = 1; break; }
                        for (e = 0; e < 4u; e++) { int r = cl_kit_vtx(m, q[e], cl_v3(0.f, 0.f, 1.f), CL_RGB(70, 67, 62)); if (r < 0) { full = 1; break; } vq[e] = (U32)r; }
                        if (full) break;
                        {    
                            Vec3 nn = gm_cross(gm_sub(q[1], q[0]), gm_sub(q[2], q[0])), out = d < 4u ? cl_v3((float)dir[d][0], (float)dir[d][1], 0.f) : cl_v3(0.f, 0.f, 1.f);
                            if (gm_dot(nn, out) >= 0.f) { gm_add_tri(m, vq[0], vq[1], vq[2], b->heapAux, 0); gm_add_tri(m, vq[0], vq[2], vq[3], b->heapAux, 0); }
                            else { gm_add_tri(m, vq[0], vq[2], vq[1], b->heapAux, 0); gm_add_tri(m, vq[0], vq[3], vq[2], b->heapAux, 0); }
                            if (m->flag) { m->flag[m->nt - 1u] = m->flag[m->nt - 2u] = 0; } }
                        f->c0.x += ctr.x * area; f->c0.y += ctr.y * area; f->c0.z += ctr.z * area; f->area += area; f->used = 1; f->rock = 1;
                        if (!f->top || zt > f->top) f->top = zt;
                        cl_coreTris += 2u;
                        run = 0;
                    }
                    if (need) { run = 1; start = i; lo = lo2; zt = zt2; }
                }
            }
        }
        cl_kitFrag = CL_V_STATIC; cl_coreCut = full;
    }
     
    {
        float covered = 0.f; U32 gap;
        for (i = 0; i < cl_nFrag; i++) {
            ClFrag* f = &cl_frag[i]; U32 h = cl_hash(i, b->seed, 0x77u), h2 = cl_hash(i, b->seed, 0x1234u); float zh = 0.f, ox, oy, ol, push, l; int known;
            cl_ford[i] = (U16)i;
            if (f->area < 1e-6f) { f->used = 0; f->buried = 1; continue; }
            f->c0.x /= f->area; f->c0.y /= f->area; f->c0.z /= f->area; f->flat /= f->area;
            { float g0 = cl_g.lo.z + cl_g.cell, hg; cl_base_at(f->c0.x, f->c0.y, &g0); hg = f->c0.z - g0; if (hg < 0.f) hg = 0.f; f->lx = b->leanX * hg; f->ly = b->leanY * hg; }       
            if (f->rock) {                   
                float zb = 0.f; int kn = cl_heap_at(f->c0.x + f->lx, f->c0.y + f->ly, &zb);
                f->D = kn ? f->top - zb + 0.4f : f->top - cl_g.lo.z + 1.f; if (f->D < 0.5f) f->D = 0.5f;
                f->buried = 1; f->ang = 0.f; f->dx = f->dy = 0.f; f->ax = 1.f; f->ay = 0.f; f->lag = 0.f; f->flat = 0.f;
                continue;
            }
            if (b->P >= CL_WHOLE) {          
                float zb = 0.f; int kn = cl_heap_at(f->c0.x + f->lx, f->c0.y + f->ly, &zb);
                f->D = kn ? cl_fallTop - zb + 1.f : cl_fallTop - cl_g.lo.z; if (f->D < 1.f) f->D = 1.f;
                f->buried = 1; f->ang = 0.f; f->dx = f->dy = 0.f; f->ax = 1.f; f->ay = 0.f; f->lag = 0.f;
                continue;
            }
            f->yaw = 0.f;
            ox = f->c0.x - cl_centre.x; oy = f->c0.y - cl_centre.y; ol = gm_sqrt(ox * ox + oy * oy);
            if (ol > 1e-3f) { ox /= ol; oy /= ol; } else { ox = 1.f; oy = 0.f; }
            known = cl_heap_at(f->c0.x + f->lx, f->c0.y + f->ly, &zh);
            push = known ? 0.08f * (f->c0.z - zh) : 0.f; if (push > 3.f) push = 3.f; if (push < 0.f) push = 0.f;
            push *= cl_rnd(h >> 4);
            f->dx = (cl_rnd(h) - 0.5f) * 1.6f * b->P + ox * push; f->dy = (cl_rnd(h >> 16) - 0.5f) * 1.6f * b->P + oy * push;       
            known = cl_heap_at(f->c0.x + f->lx + f->dx, f->c0.y + f->ly + f->dy, &zh);

            { float g0 = 0.f, g1 = 0.f;
              if (known && cl_base_at(f->c0.x, f->c0.y, &g0) && cl_base_at(f->c0.x + f->lx + f->dx, f->c0.y + f->ly + f->dy, &g1) && g1 > g0 + 2.5f) {
                  f->lx = f->ly = 0.f; f->dx = (cl_rnd(h) - 0.5f) * 0.3f * cl_g.cell; f->dy = (cl_rnd(h >> 16) - 0.5f) * 0.3f * cl_g.cell;
                  known = cl_heap_at(f->c0.x + f->dx, f->c0.y + f->dy, &zh);
                  if (known && cl_base_at(f->c0.x + f->dx, f->c0.y + f->dy, &g1) && g1 > g0 + 2.5f) { f->dx = f->dy = 0.f; known = cl_heap_at(f->c0.x, f->c0.y, &zh); }
              } }
            if (!known) { f->D = 400.f; f->buried = 1; f->ang = 0.6f; f->ax = 1.f; f->ay = 0.f; continue; }       
            f->D = f->c0.z - (zh + 0.06f + 0.5f * cl_rnd(h2));
            {  
              float tx = f->c0.x + f->lx + f->dx, ty = f->c0.y + f->ly + f->dy, zx0 = zh, zx1 = zh, zy0 = zh, zy1 = zh, gx, gy, gl, jit = 0.7f * (cl_rnd(h2 >> 4) - 0.5f), prop = 0.f; U32 h3 = cl_hash(h2, i, 0x7A11u);

              f->yaw = (cl_rnd(h3) - 0.5f) * ((h3 & 0x30000u) ? 2.2f : 6.2f);
              if (((h3 >> 20) & 3u) == 0u) { prop = 0.45f + 0.6f * cl_rnd(h3 >> 8); if (b->P > 2.5f) prop *= 2.5f / b->P; }       
              cl_heap_at(tx - cl_g.cell, ty, &zx0); cl_heap_at(tx + cl_g.cell, ty, &zx1); cl_heap_at(tx, ty - cl_g.cell, &zy0); cl_heap_at(tx, ty + cl_g.cell, &zy1);
              gx = (zx1 - zx0) / (2.f * cl_g.cell); gy = (zy1 - zy0) / (2.f * cl_g.cell); gl = gm_sqrt(gx * gx + gy * gy);
              if (gl > 1.2f) { gx *= 1.2f / gl; gy *= 1.2f / gl; gl = 1.2f; }
              if (f->flat < 0.5f) {           
                  float nx_ = f->nsum.x, ny_ = f->nsum.y, sl; l = gm_sqrt(nx_ * nx_ + ny_ * ny_);
                  if (l > 1e-6f) { nx_ /= l; ny_ /= l; } else { nx_ = 1.f; ny_ = 0.f; }
                  f->ax = -ny_; f->ay = nx_;
                  sl = gx * nx_ + gy * ny_;                           
                  f->ang = -(1.5707963f + cl_atan(sl)) + jit + prop;
              } else if (gl > 0.02f) {        
                  f->ax = -gy / gl; f->ay = gx / gl; f->ang = -cl_atan(gl) + jit - prop;
              } else { sincos_f(6.2831853f * cl_rnd(h3 >> 12), &f->ay, &f->ax); f->ang = jit - prop; }
              if (prop > 0.f) f->D -= 0.25f * b->P * prop; }       
            if (f->D < 0.f) { f->D = 0.f; f->buried = 1; f->ang = 0.f; f->dx = f->dy = 0.f; f->lx = f->ly = 0.f; }       
            f->lag = f->D > 0.6f ? 0.3f * cl_rnd(h2 >> 12) : 0.f;
#ifdef HOST_TEST
            { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_FRAGDBG")) printf("FRAG%d %u c0 (%.1f %.1f %.1f) area %.1f flat %.2f D %.2f zh %.2f known %d buried %d dx %.1f dy %.1f ang %.2f top %.1f\n", b->collision, i, f->c0.x, f->c0.y, f->c0.z, f->area, f->flat, f->D, zh, known, f->buried, f->dx, f->dy, f->ang, f->top); }
#endif
        }
         
        for (gap = cl_nFrag / 2u; gap > 0u; gap /= 2u)
            for (i = gap; i < cl_nFrag; i++) { U16 x = cl_ford[i]; for (j = i; j >= gap && cl_frag[cl_ford[j - gap]].c0.z < cl_frag[x].c0.z; j -= gap) cl_ford[j] = cl_ford[j - gap]; cl_ford[j] = x; }

        { U32 pass; float share[2] = { 0.5f, 0.75f };
          for (i = 0; i < cl_nFrag; i++) cl_frag[i].pad = 0;
          for (pass = 0; pass < 2u; pass++) for (i = 0; i < cl_nFrag; i++) {
              ClFrag* f = &cl_frag[cl_ford[i]];
              if (!f->used || f->buried || f->pad || (pass == 0u) != (f->flat < 0.5f)) continue;
              if (covered > share[pass] * cl_heapArea) continue;
              covered += f->area; f->pad = 1;
              if (f->D > cl_Dmax) cl_Dmax = f->D;
          }
          for (i = 0; i < cl_nFrag; i++) { ClFrag* f = &cl_frag[i]; if (f->used && !f->buried && !f->pad) { f->buried = 1; f->D += 0.5f * b->P + 0.6f; } } }
        for (i = 0; i < cl_nFrag; i++) if (cl_frag[i].used && cl_frag[i].buried && cl_frag[i].D < 399.f && cl_frag[i].D > cl_Dmax) cl_Dmax = cl_frag[i].D;

        if (!b->collision) {
            U32 nt1 = m->nt, lim = b->limit - b->limit / 20u, q;
            for (q = 0; q < nt1 && m->nt < lim; q++) {
                U32 fi = cl_vfrag[m->tri[q * 3]];
                if (fi >= CL_MAX_FRAG || !cl_frag[fi].used || cl_frag[fi].buried || cl_frag[fi].rock) continue;
                if (gm_add_tri(m, m->tri[q * 3], m->tri[q * 3 + 2], m->tri[q * 3 + 1], m->aux[q], q) < 0) break;
            }
        }
    }
    return (int)cl_fallTris;
}

static void cl_pose(GmMesh* m, float d, float g) {
    U32 v, lastF = 0xFFFFFFFFu; float fall = 0.f, u = 0.f, sn = 0.f, cs = 1.f, ysn = 0.f, ycs = 1.f, wl = 0.f; const ClFrag* f = 0;
    for (v = 0; v < m->nv; v++) {
        U32 fi = cl_vfrag[v]; Vec3 p, r; float k;
        if (fi == CL_V_STATIC) continue;
        if (fi == CL_V_HEAP) { m->pos[v].z += (cl_vfin[v] - m->pos[v].z) * g; continue; }
        if (fi != lastF) {
            float L;
            float w;
            lastF = fi; f = &cl_frag[fi];
            fall = d - f->lag; if (fall < 0.f) fall = 0.f; if (fall > f->D) fall = f->D;
            L = f->D < 2.5f ? f->D : 2.5f;
            u = L > 1e-3f ? (fall - (f->D - L)) / L : 0.f;
            if (u < 0.f) u = 0.f; if (u > 1.f) u = 1.f;
            u = u * u * (3.f - 2.f * u);
             
            w = f->D > 1e-3f ? fall / f->D : 0.f; wl = w;
            sincos_f(f->ang * (0.12f * w * w + 0.88f * u), &sn, &cs);
            sincos_f(f->yaw * (0.3f * w * w + 0.7f * u), &ysn, &ycs);
        }
        p = gm_sub(m->pos[v], f->c0);
         
        k = (f->ax * p.x + f->ay * p.y) * (1.f - cs);
        r.x = p.x * cs + (f->ay * p.z) * sn + f->ax * k;
        r.y = p.y * cs + (-f->ax * p.z) * sn + f->ay * k;
        r.z = p.z * cs + (f->ax * p.y - f->ay * p.x) * sn;
        if (f->yaw != 0.f) { float x = r.x * ycs - r.y * ysn, y = r.x * ysn + r.y * ycs; r.x = x; r.y = y; }
        m->pos[v].x = f->c0.x + r.x + f->dx * u + f->lx * wl; m->pos[v].y = f->c0.y + r.y + f->dy * u + f->ly * wl; m->pos[v].z = f->c0.z + r.z - fall;
        if (m->normalAttr >= 0) {
            float* nn = m->fa[m->normalAttr] + v * 3; Vec3 q; q.x = nn[0]; q.y = nn[1]; q.z = nn[2];
            k = (f->ax * q.x + f->ay * q.y) * (1.f - cs);
            nn[0] = q.x * cs + (f->ay * q.z) * sn + f->ax * k; nn[1] = q.y * cs + (-f->ax * q.z) * sn + f->ay * k; nn[2] = q.z * cs + (f->ax * q.y - f->ay * q.x) * sn;
            if (f->yaw != 0.f) { float x = nn[0] * ycs - nn[1] * ysn, y = nn[0] * ysn + nn[1] * ycs; nn[0] = x; nn[1] = y; }
        }
    }
}
 
static U32 cl_finalize(GmMesh* m) {
    U32 t, n = 0;
    for (t = 0; t < m->nt; t++) {
        U32 fi = cl_vfrag[m->tri[t * 3]];
        if (fi < CL_MAX_FRAG && cl_frag[fi].buried) continue;
        if (n != t) { m->tri[n * 3] = m->tri[t * 3]; m->tri[n * 3 + 1] = m->tri[t * 3 + 1]; m->tri[n * 3 + 2] = m->tri[t * 3 + 2]; m->aux[n] = m->aux[t]; if (m->flag) m->flag[n] = m->flag[t]; }
        n++;
    }
    t = m->nt - n; m->nt = n;
    return t;
}
#endif
