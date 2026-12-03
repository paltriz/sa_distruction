 

typedef struct {
    U32 id, txd, flags; char name[24];
    U32 hasR, rnv, rnt, night, nmat; float *pos, *uv; U8 *pre, *nightc; U16 *tri, *mat; char* names;
    U32 hasC, ncv, nct, nbox, nsph; float bbox[6], sph[4]; S16* cv; U8 *ct, *boxes, *sphs;
    U32 mi, cm, cd0, g0, *mats, placed, shared;       
} CityModel;
typedef struct { U32 model; float pos[3], R[9]; U32 lod, kind; U32 ent, flags0; CityModel* m; } CityInst;       
static CityModel* cityM; static CityInst* cityI; static U32 cityNM, cityNI, cityNO, cityTarget; static float* cityOcc; static int cityOn;
static char cityLog[4000][440]; static U32 cityLogN; static U32* cityFloat0;       

static void* city_take(FILE* f, size_t n) { void* p = malloc(n ? n : 1); if (fread(p, 1, n, f) != n) { printf("scene file too short\n"); exit(2); } return p; }
static int city_load(const char* path) {
    FILE* f = fopen(path, "rb"); char magic[4]; U32 h[4], i;
    if (!f || fread(magic, 1, 4, f) != 4 || memcmp(magic, "CTY2", 4) || fread(h, 4, 4, f) != 4) return 0;
    cityNM = h[0]; cityNI = h[1]; cityNO = h[2]; cityTarget = h[3];
    cityM = calloc(cityNM, sizeof(CityModel)); cityI = calloc(cityNI, sizeof(CityInst));
    for (i = 0; i < cityNM; i++) {
        CityModel* m = &cityM[i]; U32 r[5];
        if (fread(&m->id, 4, 1, f) != 1 || fread(m->name, 1, 24, f) != 24 || fread(&m->txd, 4, 1, f) != 1 || fread(&m->flags, 4, 1, f) != 1 || fread(&m->hasR, 4, 1, f) != 1) return 0;
        if (m->hasR) {
            if (fread(r, 4, 4, f) != 4) return 0;
            m->rnv = r[0]; m->rnt = r[1]; m->night = r[2]; m->nmat = r[3];
            m->pos = city_take(f, m->rnv * 12); m->uv = city_take(f, m->rnv * 8); m->pre = city_take(f, m->rnv * 4);
            if (m->night) m->nightc = city_take(f, m->rnv * 4);
            m->tri = city_take(f, m->rnt * 6); m->mat = city_take(f, m->rnt * 2); m->names = city_take(f, m->nmat * 32);
        }
        if (fread(&m->hasC, 4, 1, f) != 1) return 0;
        if (m->hasC) {
            if (fread(r, 4, 4, f) != 4 || fread(m->bbox, 4, 6, f) != 6 || fread(m->sph, 4, 4, f) != 4) return 0;
            m->ncv = r[0]; m->nct = r[1]; m->nbox = r[2]; m->nsph = r[3];
            m->cv = city_take(f, m->ncv * 6); m->ct = city_take(f, m->nct * 8); m->boxes = city_take(f, m->nbox * 0x1C); m->sphs = city_take(f, m->nsph * 0x14);
        }
    }
    for (i = 0; i < cityNI; i++) { if (fread(&cityI[i].model, 4, 1, f) != 1 || fread(cityI[i].pos, 4, 3, f) != 3 || fread(cityI[i].R, 4, 9, f) != 9 || fread(&cityI[i].lod, 4, 2, f) != 2) return 0; }
    cityOcc = city_take(f, cityNO * 36);
    fclose(f);
    return 1;
}
static CityModel* city_model(U32 id) { U32 i; for (i = 0; i < cityNM; i++) if (cityM[i].id == id) return &cityM[i]; return NULL; }
static U32 city_geometry(const CityModel* m) {
    U32 g = rw_geom_create(m->rnv, m->rnt, 1u | 2u | 4u | 8u | (1u << 16)), i, mt = peek32(g + 0x5C);
    for (i = 0; i < m->nmat; i++) rw_matlist_append(g + 0x20, m->mats[i]);
    for (i = 0; i < m->rnt; i++) { U32 a = peek32(g + 0x2C) + i * 8; w16(a, m->tri[i * 3]); w16(a + 2, m->tri[i * 3 + 1]); w16(a + 4, m->tri[i * 3 + 2]); w16(a + 6, m->mat[i]); }
    mem_write(peek32(mt + 0x14), m->pos, m->rnv * 12); mem_write(peek32(g + 0x30), m->pre, m->rnv * 4); mem_write(peek32(g + 0x34), m->uv, m->rnv * 8);
    if (m->night) { U32 night = game_malloc(m->rnv * 4), day = game_malloc(m->rnv * 4); mem_write(night, m->nightc, m->rnv * 4); mem_write(day, m->pre, m->rnv * 4); w32(g + VC_OFFSET, night); w32(g + VC_OFFSET + 4, day); wf(g + VC_OFFSET + 8, 0.25f); }
    else { w32(g + VC_OFFSET, 0); w32(g + VC_OFFSET + 4, 0); w32(g + VC_OFFSET + 8, 0); }
    w32(g + USAGE_OFF, 0x08); w32(g + FX_OFF, 0);
    { float cx = 0, cy = 0, cz = 0, r = 0; for (i = 0; i < m->rnv; i++) { cx += m->pos[i * 3]; cy += m->pos[i * 3 + 1]; cz += m->pos[i * 3 + 2]; } if (m->rnv) { cx /= m->rnv; cy /= m->rnv; cz /= m->rnv; }
      for (i = 0; i < m->rnv; i++) { float d = sqrtf((m->pos[i*3]-cx)*(m->pos[i*3]-cx) + (m->pos[i*3+1]-cy)*(m->pos[i*3+1]-cy) + (m->pos[i*3+2]-cz)*(m->pos[i*3+2]-cz)); if (d > r) r = d; }
      wf(mt + 4, cx); wf(mt + 8, cy); wf(mt + 0xC, cz); wf(mt + 0x10, r); }
    rw_geom_unlock(g);
    return g;
}
 
static U32 city_coldata(const CityModel* m) {
    U32 oS = 0x30, oB = oS + m->nsph * 0x14, oV = oB + m->nbox * 0x1C, vb = (m->ncv * 6 + 3) & ~3u, oT = oV + vb, size = oT + m->nct * 8, b = game_malloc(size);
    memset(sim + (b - SIM_BASE), 0, size);
    w16(b, m->nsph); w16(b + 2, m->nbox); w16(b + 4, m->nct);
    if (m->nsph) { w32(b + 8, b + oS); mem_write(b + oS, m->sphs, m->nsph * 0x14); }
    if (m->nbox) { w32(b + 0xC, b + oB); mem_write(b + oB, m->boxes, m->nbox * 0x1C); }
    if (m->nct) { w32(b + 0x14, b + oV); w32(b + 0x18, b + oT); mem_write(b + oV, m->cv, m->ncv * 6); mem_write(b + oT, m->ct, m->nct * 8); }
    return b;
}
static void city_build(void) {
    U32 i, k, cap = cityNI + 16;
    reset_sim(); vg_set = 0; cityOn = 1;
    w32(ADDR_EXTRA_VC_OFFSET, VC_OFFSET); w32(ADDR_2DFX_OFFSET, FX_OFF);
    wf(ADDR_CAMERA_MATRIX + 0x14, 1.f); wf(ADDR_CAMERA_MATRIX + 0x30, 10.f);
    A_pool = sim_alloc(0x14, 'p'); A_storage = sim_alloc(cap * BUILDING_SIZE, 'p'); A_flags = sim_alloc(cap, 'p');
    memset(sim + (A_storage - SIM_BASE), 0, cap * BUILDING_SIZE); memset(sim + (A_flags - SIM_BASE), 0x80, cap);
    w32(A_pool, A_storage); w32(A_pool + 4, A_flags); w32(A_pool + 8, cap); w32(ADDR_BUILDING_POOL, A_pool);
    for (i = 0; i < cityNM; i++) {
        CityModel* m = &cityM[i];
        m->mi = sim_alloc(0x24, 'i'); memset(sim + (m->mi - SIM_BASE), 0, 0x24); w32(ADDR_MODEL_INFO_PTRS + m->id * 4, m->mi);
        w16(m->mi + 0x0A, m->txd); w16(m->mi + 0x12, m->flags);
        if (m->hasC) {
            m->cm = sim_alloc(0x30, 'c'); memset(sim + (m->cm - SIM_BASE), 0, 0x30); w32(m->mi + 0x14, m->cm);
            mem_write(m->cm, m->bbox, 24); mem_write(m->cm + 0x18, m->sph, 16); w8(m->cm + 0x29, 1 | 2 | 4);
            if (m->nct || m->nbox || m->nsph) { m->cd0 = city_coldata(m); w32(m->cm + 0x2C, m->cd0); }
        }
        if (m->hasR) {
            m->mats = malloc(m->nmat * 4);
            for (k = 0; k < m->nmat; k++) {
                U32 mat = sim_alloc(0x20, 'm'), tex = sim_alloc(0x58, 't'); memset(sim + (mat - SIM_BASE), 0, 0x20); memset(sim + (tex - SIM_BASE), 0, 0x58);
                mem_write(tex + 0x10, m->names + k * 32, 32); w32(tex + 0x54, 1); w32(mat, tex); m->mats[k] = mat;
            }
            m->g0 = city_geometry(m); w32(m->mi + 0x1C, make_atomic(m->g0)); rw_geom_destroy(m->g0);
        }
    }
    for (i = 0; i < cityNI; i++) {
        CityInst* in = &cityI[i]; U32 e = A_storage + i * BUILDING_SIZE; float tilt = acosf(in->R[8] > 1.f ? 1.f : (in->R[8] < -1.f ? -1.f : in->R[8]));
        in->m = city_model(in->model); in->ent = e; in->m->placed++;
        w8(A_flags + i, i & 0x7F);
        wf(e + 4, in->pos[0]); wf(e + 8, in->pos[1]); wf(e + 0xC, in->pos[2]); wf(e + 0x10, atan2f(in->R[1], in->R[0])); w16(e + 0x22, in->model); w8(e + 0x36, 1);
        in->flags0 = 0x04u | ((in->kind & 4u) ? 0u : 0x80u) | ((in->m->cd0 && !(in->kind & 2u)) ? 1u : 0u); w32(e + 0x1C, in->flags0);
        if (in->m->hasR) w32(e + 0x18, make_atomic(peek32(peek32(in->m->mi + 0x1C) + 0x18)));
        if (tilt > 0.01f) {       
            U32 mx = sim_alloc(0x48, 'X'); memset(sim + (mx - SIM_BASE), 0, 0x48); w32(e + 0x14, mx);
            wf(mx, in->R[0]); wf(mx + 4, in->R[1]); wf(mx + 8, in->R[2]); wf(mx + 0x10, in->R[3]); wf(mx + 0x14, in->R[4]); wf(mx + 0x18, in->R[5]);
            wf(mx + 0x20, in->R[6]); wf(mx + 0x24, in->R[7]); wf(mx + 0x28, in->R[8]); wf(mx + 0x30, in->pos[0]); wf(mx + 0x34, in->pos[1]); wf(mx + 0x38, in->pos[2]);
        }
    }

    for (i = 0; i < cityNI; i++) {
        CityInst* in = &cityI[i], *lod;
        if (in->lod >= cityNI) continue;
        lod = &cityI[in->lod]; w32(in->ent + 0x30, lod->ent); w8(lod->ent + 0x34, peek8(lod->ent + 0x34) + 1);
    }
    for (i = 0; i < cityNI; i++) {
        CityInst* in = &cityI[i], *lod;
        if (in->lod >= cityNI) continue;
        lod = &cityI[in->lod];
        if (peek8(lod->ent + 0x34) == 1u && in->m->cm && lod->m->cm != in->m->cm && !lod->m->cd0) { w32(lod->m->mi + 0x14, in->m->cm); lod->m->cm = in->m->cm; lod->m->shared = 1; }
    }
     
    for (i = 0; i < cityNO && i < 1000u; i++) {
        const float* o = cityOcc + i * 9; U32 a = ADDR_OCCLUDERS + i * OCCLUDER_SIZE;
        w16(a, (U32)(S16)lrintf(o[0] * 4.f)); w16(a + 2, (U32)(S16)lrintf(o[1] * 4.f)); w16(a + 4, (U32)(S16)lrintf((o[2] + 0.5f * o[5]) * 4.f));
        w16(a + 6, (U32)(S16)(floorf(fabsf(o[4])) * 4.f)); w16(a + 8, (U32)(S16)(floorf(fabsf(o[3])) * 4.f)); w16(a + 10, (U32)(S16)(floorf(fabsf(o[5])) * 4.f));
        w8(a + 12, (U32)lrintf((fmodf(o[6] + 180.f + 3600.f, 360.f)) * 256.f / 360.f) & 255u); w8(a + 13, 128); w8(a + 14, 128); w16(a + 16, i ? i - 1u : 0xFFFFu);
    }
    w32(ADDR_NUM_OCCLUDERS, cityNO < 1000u ? cityNO : 1000u);
}
 
static int city_los(const Vec3* from, const Vec3* to, U8* cp, U32* ent) {
    Vec3 d = { to->x - from->x, to->y - from->y, to->z - from->z }, hit; float len = sqrtf(gm_dot(d, d)), best; U32 i, hitEnt = 0, ignore = peek32(ADDR_IGNORE_ENTITY);
    if (len < 1e-6f) return 0;
    d.x /= len; d.y /= len; d.z /= len; best = len;
    for (i = 0; i < cityNI; i++) {
        const CityInst* in = &cityI[i]; const U8 *cm, *cd; Vec3 o, ol, dl; float t0 = 0.f, t1 = best, lo[3], hi[3]; int ax, miss = 0; U32 k, nt_, nb_, ns_; const U8 *pV, *pT;
        if (!in->m->cm || in->ent == ignore) continue;
        if (!(*(const U32*)(sim + (in->ent + 0x1C - SIM_BASE)) & 1u)) continue;       
        cm = sim + (in->m->cm - SIM_BASE); if (!*(const U32*)(cm + 0x2C)) continue;
        o.x = from->x - in->pos[0]; o.y = from->y - in->pos[1]; o.z = from->z - in->pos[2];
        ol.x = o.x * in->R[0] + o.y * in->R[1] + o.z * in->R[2]; ol.y = o.x * in->R[3] + o.y * in->R[4] + o.z * in->R[5]; ol.z = o.x * in->R[6] + o.y * in->R[7] + o.z * in->R[8];
        dl.x = d.x * in->R[0] + d.y * in->R[1] + d.z * in->R[2]; dl.y = d.x * in->R[3] + d.y * in->R[4] + d.z * in->R[5]; dl.z = d.x * in->R[6] + d.y * in->R[7] + d.z * in->R[8];
        memcpy(lo, cm, 12); memcpy(hi, cm + 12, 12);
        { const float o3[3] = { ol.x, ol.y, ol.z }, d3[3] = { dl.x, dl.y, dl.z };
          for (ax = 0; ax < 3 && !miss; ax++) {
              if (fabsf(d3[ax]) < 1e-9f) { if (o3[ax] < lo[ax] - 0.05f || o3[ax] > hi[ax] + 0.05f) miss = 1; continue; }
              { float ta = (lo[ax] - 0.05f - o3[ax]) / d3[ax], tb = (hi[ax] + 0.05f - o3[ax]) / d3[ax]; if (ta > tb) { float x = ta; ta = tb; tb = x; } if (ta > t0) t0 = ta; if (tb < t1) t1 = tb; if (t0 > t1) miss = 1; }
          }
          if (miss) continue;
          planes_make(*(const U32*)(cm + 0x2C));       
          cd = sim + (*(const U32*)(cm + 0x2C) - SIM_BASE); ns_ = *(const U16*)cd; nb_ = *(const U16*)(cd + 2); nt_ = *(const U16*)(cd + 4);
          if (nt_) { pV = sim + (*(const U32*)(cd + 0x14) - SIM_BASE); pT = sim + (*(const U32*)(cd + 0x18) - SIM_BASE);
              for (k = 0; k < nt_; k++) { Vec3 q[3]; U32 j; float t;
                  for (j = 0; j < 3; j++) { const S16* v = (const S16*)(pV + (U32)(*(const U16*)(pT + k * 8 + j * 2)) * 6); q[j].x = v[0] / 128.f; q[j].y = v[1] / 128.f; q[j].z = v[2] / 128.f; }
                  t = gm_ray_tri(ol, dl, q[0], q[1], q[2]); if (t >= 0.f && t < best) { best = t; hitEnt = in->ent; } } }
          if (nb_) { const U8* pB = sim + (*(const U32*)(cd + 0xC) - SIM_BASE);
              for (k = 0; k < nb_; k++) { float b[6], ta0 = 0.f, tb1 = best; int ms = 0; memcpy(b, pB + k * 0x1C, 24);
                  for (ax = 0; ax < 3 && !ms; ax++) {
                      if (fabsf(d3[ax]) < 1e-9f) { if (o3[ax] < b[ax] || o3[ax] > b[ax + 3]) ms = 1; continue; }
                      { float ta = (b[ax] - o3[ax]) / d3[ax], tb = (b[ax + 3] - o3[ax]) / d3[ax]; if (ta > tb) { float x = ta; ta = tb; tb = x; } if (ta > ta0) ta0 = ta; if (tb < tb1) tb1 = tb; if (ta0 > tb1) ms = 1; }
                  }
                  if (!ms) { float th = ta0 > 0.f ? ta0 : tb1; if (th < best) { best = th; hitEnt = in->ent; } } } }       
          if (ns_) { const U8* pS = sim + (*(const U32*)(cd + 8) - SIM_BASE);
              for (k = 0; k < ns_; k++) { float s[4], bq, cq, disc, t; Vec3 oc; memcpy(s, pS + k * 0x14, 16); oc.x = ol.x - s[0]; oc.y = ol.y - s[1]; oc.z = ol.z - s[2];
                  bq = gm_dot(oc, dl); cq = gm_dot(oc, oc) - s[3] * s[3]; disc = bq * bq - cq; if (disc < 0.f) continue;
                  t = -bq - sqrtf(disc); if (t < 0.f) t = -bq + sqrtf(disc); if (t >= 0.f && t < best) { best = t; hitEnt = in->ent; } } } }
    }
    if (!hitEnt) return 0;
    hit.x = from->x + d.x * best; hit.y = from->y + d.y * best; hit.z = from->z + d.z * best; memcpy(cp, &hit, 12); *ent = hitEnt;
    if (getenv("HOST_LOSDBG")) { U32 q; for (q = 0; q < cityNI; q++) if (cityI[q].ent == hitEnt) { printf("LOS (%.1f %.1f %.1f)->(%.1f) hits model %u at %.2f\n", from->x, from->y, from->z, to->z, cityI[q].m->id, hit.z); break; } }
    return 1;
}
static U8* cityGround0; static U32 cityLost, cityColGap, cityColCmp;
static void city_probe(const char* when);
void host_probe_hook(const char* when) { if (cityNI) city_probe(when); }
static void city_probe(const char* when) {       
    const char* e = getenv("HOST_PROBE"); float x, y; int n;
    while (e && sscanf(e, "%f,%f%n", &x, &y, &n) == 2) { Vec3 a = { x, y, getenv("HOST_PROBEZ") ? (float)atof(getenv("HOST_PROBEZ")) : 200.f }, b = { x, y, getenv("HOST_PROBEZ2") ? (float)atof(getenv("HOST_PROBEZ2")) : -100.f }; U8 cp[0x2c]; U32 ent = 0, q, mid = 0; memset(cp, 0, sizeof(cp));
        if (city_los(&a, &b, cp, &ent)) { for (q = 0; q < cityNI; q++) if (cityI[q].ent == ent) mid = cityI[q].model; printf("PROBE %s (%.1f %.1f): ground %.2f of model %u\n", when, x, y, f32(cp + 8), mid); } else printf("PROBE %s (%.1f %.1f): NOTHING\n", when, x, y);
        if (cityTarget < cityNI && getenv("HOST_PROBECM")) { const CityInst* t = &cityI[cityTarget]; U32 cm = t->m->cm, cd = cm ? peek32(cm + 0x2C) : 0; printf("PROBE   target flags %#x cm %#x cd %#x tris %u boxes %u bbox %.1f %.1f %.1f .. %.1f %.1f %.1f\n", peek32(t->ent + 0x1C), cm, cd, cd ? peek16(cd + 4) : 0, cd ? peek16(cd + 2) : 0, f32(sim + (cm - SIM_BASE)), f32(sim + (cm - SIM_BASE) + 4), f32(sim + (cm - SIM_BASE) + 8), f32(sim + (cm - SIM_BASE) + 12), f32(sim + (cm - SIM_BASE) + 16), f32(sim + (cm - SIM_BASE) + 20)); }
        if (cityTarget < cityNI) { const CityInst* t = &cityI[cityTarget]; float d[3] = { x - t->pos[0], y - t->pos[1], 0.f }; printf("PROBE   local to the target: %.2f %.2f\n", d[0] * t->R[0] + d[1] * t->R[1], d[0] * t->R[3] + d[1] * t->R[4]); }
        e += n; if (*e == ';') e++; else break; }
}
 
typedef struct { float x0, y0, step; U32 nx, ny; float* z; U16* who; } CityMap;
static U8* city_ground_grid(const CityMap* m, U32* n) {       
    U32 nx = m->nx / 4u + 1u, ny = m->ny / 4u + 1u, i, j; U8* g = calloc(nx * ny, 1); *n = nx * ny;
    for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) { Vec3 a = { m->x0 + 4.f * (float)i, m->y0 + 4.f * (float)j, 400.f }, b = a; U8 cp[0x2c]; U32 e = 0; b.z = -200.f; g[j * nx + i] = (U8)city_los(&a, &b, cp, &e); }
    return g;
}
static void city_map(CityMap* mp) {
    U32 i, k, n = mp->nx * mp->ny;
    for (i = 0; i < n; i++) { mp->z[i] = -1e30f; mp->who[i] = 0xFFFF; }
    for (i = 0; i < cityNI; i++) {
        const CityInst* in = &cityI[i]; U32 at, g, t, pT, pV; const U8 *T, *V;
        if (!(peek32(in->ent + 0x1C) & 0x80u) || (in->kind & 1u)) continue;       
        at = peek32(in->ent + 0x18); if (!at) continue;
        g = peek32(at + 0x18); t = peek32(g + 0x10); pT = peek32(g + 0x2C); pV = peek32(peek32(g + 0x5C) + 0x14); T = sim + (pT - SIM_BASE); V = sim + (pV - SIM_BASE);
        for (k = 0; k < t; k++) {
            float p[3][3], w[3][3], x0, x1, y0, y1, den; int j, a, b, i0, i1, j0, j1;
            for (j = 0; j < 3; j++) { memcpy(p[j], V + (U32)(*(const U16*)(T + k * 8 + j * 2)) * 12, 12);
                w[j][0] = in->pos[0] + p[j][0] * in->R[0] + p[j][1] * in->R[3] + p[j][2] * in->R[6]; w[j][1] = in->pos[1] + p[j][0] * in->R[1] + p[j][1] * in->R[4] + p[j][2] * in->R[7]; w[j][2] = in->pos[2] + p[j][0] * in->R[2] + p[j][1] * in->R[5] + p[j][2] * in->R[8]; }
            x0 = fminf(w[0][0], fminf(w[1][0], w[2][0])); x1 = fmaxf(w[0][0], fmaxf(w[1][0], w[2][0])); y0 = fminf(w[0][1], fminf(w[1][1], w[2][1])); y1 = fmaxf(w[0][1], fmaxf(w[1][1], w[2][1]));
            i0 = (int)ceilf((x0 - mp->x0) / mp->step); i1 = (int)floorf((x1 - mp->x0) / mp->step); j0 = (int)ceilf((y0 - mp->y0) / mp->step); j1 = (int)floorf((y1 - mp->y0) / mp->step);
            if (i0 < 0) i0 = 0; if (j0 < 0) j0 = 0; if (i1 >= (int)mp->nx) i1 = (int)mp->nx - 1; if (j1 >= (int)mp->ny) j1 = (int)mp->ny - 1;
            den = (w[1][1] - w[2][1]) * (w[0][0] - w[2][0]) + (w[2][0] - w[1][0]) * (w[0][1] - w[2][1]);
            if (fabsf(den) < 1e-9f) continue;
            for (b = j0; b <= j1; b++) for (a = i0; a <= i1; a++) {
                float X = mp->x0 + a * mp->step, Y = mp->y0 + b * mp->step, u = ((w[1][1] - w[2][1]) * (X - w[2][0]) + (w[2][0] - w[1][0]) * (Y - w[2][1])) / den, v = ((w[2][1] - w[0][1]) * (X - w[2][0]) + (w[0][0] - w[2][0]) * (Y - w[2][1])) / den, z;
                if (u < -1e-5f || v < -1e-5f || u + v > 1.00001f) continue;
                z = u * w[0][2] + v * w[1][2] + (1.f - u - v) * w[2][2];
                if (z > mp->z[b * mp->nx + a]) { mp->z[b * mp->nx + a] = z; mp->who[b * mp->nx + a] = (U16)i; }
            }
        }
    }
}
 
static void city_dump(const char* path) {
    U32 i, k, tv = 0, tt = 0; FILE* f = fopen(path, "wb"); float *P, *Cc, *em; int* T;
    if (!f) return;
    for (i = 0; i < cityNI; i++) { U32 at = peek32(cityI[i].ent + 0x18), g; if (!at || !(peek32(cityI[i].ent + 0x1C) & 0x80u) || (cityI[i].kind & 1u)) continue; g = peek32(at + 0x18); tv += peek32(g + 0x14); tt += peek32(g + 0x10); }
    P = malloc(tv * 12 + 12); T = malloc(tt * 12 + 12); Cc = malloc(tt * 12 + 12); em = calloc(tt + 1, 4); tv = tt = 0;
    for (i = 0; i < cityNI; i++) {
        const CityInst* in = &cityI[i]; U32 at = peek32(in->ent + 0x18), g, v, t, pT, pV, pC;
        if (!at || !(peek32(in->ent + 0x1C) & 0x80u) || (in->kind & 1u)) continue;
        g = peek32(at + 0x18); v = peek32(g + 0x14); t = peek32(g + 0x10); pT = peek32(g + 0x2C); pV = peek32(peek32(g + 0x5C) + 0x14); pC = peek32(g + 0x30);
        for (k = 0; k < v; k++) { float p[3]; mem_read(pV + k * 12, p, 12);
            P[(tv + k) * 3] = in->pos[0] + p[0] * in->R[0] + p[1] * in->R[3] + p[2] * in->R[6]; P[(tv + k) * 3 + 1] = in->pos[1] + p[0] * in->R[1] + p[1] * in->R[4] + p[2] * in->R[7]; P[(tv + k) * 3 + 2] = in->pos[2] + p[0] * in->R[2] + p[1] * in->R[5] + p[2] * in->R[8]; }
        for (k = 0; k < t; k++) { int j; float c[3] = { 0, 0, 0 };
            for (j = 0; j < 3; j++) { U32 x = peek16(pT + k * 8 + j * 2); T[(tt + k) * 3 + j] = (int)(tv + x); c[0] += peek8(pC + x * 4) / 765.f; c[1] += peek8(pC + x * 4 + 1) / 765.f; c[2] += peek8(pC + x * 4 + 2) / 765.f; }
            if (peek16(pT + k * 8 + 6) >= in->m->nmat) { float q = (c[0] + c[1] + c[2]) / 3.f; c[0] = q * 1.10f; c[1] = q * 0.92f; c[2] = q * 0.72f; }       
            { const char* tn = getenv("HOST_TINT"); int q = 0;       
              static const float pal[6][3] = { {1.f,.25f,.2f}, {.2f,.8f,.25f}, {.25f,.4f,1.f}, {1.f,.85f,.1f}, {.9f,.2f,.9f}, {.1f,.85f,.85f} };
              while (tn && *tn) { if ((U32)atoi(tn) == in->m->id) { float q3 = 0.45f + 0.55f * (c[0] + c[1] + c[2]) / 3.f; c[0] = pal[q % 6][0] * q3; c[1] = pal[q % 6][1] * q3; c[2] = pal[q % 6][2] * q3; break; } q++; tn = strchr(tn, ','); if (tn) tn++; } }
            Cc[(tt + k) * 3] = c[0]; Cc[(tt + k) * 3 + 1] = c[1]; Cc[(tt + k) * 3 + 2] = c[2]; }
        tv += v; tt += t;
    }
    fwrite(&tv, 4, 1, f); fwrite(&tt, 4, 1, f); fwrite(P, 12, tv, f); fwrite(T, 12, tt, f); fwrite(Cc, 12, tt, f); fwrite(em, 4, tt, f); fclose(f);
    free(P); free(T); free(Cc); free(em);
}
 
static void city_check(const char* what) {
    U32 i, k;
    for (i = 0; i < cityNM; i++) {
        const CityModel* m = &cityM[i]; U32 at, g, v, t, pT, pV, nm, cd;
        if (m->hasR) {
            Alloc* al; at = peek32(m->mi + 0x1C); g = peek32(at + 0x18); al = find_alloc(g);
            CHECK(al && al->live && al->tag == 'G', "%s: model %u has no live geometry", what, m->id);
            if (!al || !al->live) continue;
            v = peek32(g + 0x14); t = peek32(g + 0x10); pT = peek32(g + 0x2C); pV = peek32(peek32(g + 0x5C) + 0x14); nm = peek32(g + 0x24);
            CHECK(t >= 1 && v >= 3 && t <= g_meshLimit && v <= g_meshLimit, "%s: model %u mesh size %u vertices, %u triangles", what, m->id, v, t);
            CHECK(peek16(g + 0xE) == 1u + m->placed, "%s: model %u geometry refcount %u, expected %u", what, m->id, peek16(g + 0xE), 1u + m->placed);
            CHECK(nm == m->nmat || nm == m->nmat + 1, "%s: model %u material count %u (was %u)", what, m->id, nm, m->nmat);
            for (k = 0; k < t; k++) { int j; for (j = 0; j < 3; j++) CHECK(peek16(pT + k * 8 + j * 2) < v, "%s: model %u triangle index out of range", what, m->id); CHECK(peek16(pT + k * 8 + 6) < nm, "%s: model %u material index out of range", what, m->id); }
            for (k = 0; k < v; k++) { float p[3]; mem_read(pV + k * 12, p, 12); CHECK(p[0] == p[0] && p[1] == p[1] && p[2] == p[2] && fabsf(p[0]) < 2000.f && fabsf(p[1]) < 2000.f && fabsf(p[2]) < 2000.f, "%s: model %u vertex is no number or far away", what, m->id); }
        }
        if (m->cm && !m->shared && (cd = peek32(m->cm + 0x2C)) != 0) {
            U32 nt_ = peek16(cd + 4), pT2 = peek32(cd + 0x18), pV2 = peek32(cd + 0x14); Alloc* al = find_alloc(cd);
            CHECK(al && al->live && al->addr == cd, "%s: model %u collision block is not a live allocation", what, m->id);
            if (al && nt_) { CHECK(pT2 >= cd && pT2 + nt_ * 8 <= cd + al->size && pV2 >= cd && pV2 < cd + al->size, "%s: model %u collision arrays lie outside its block", what, m->id);
                for (k = 0; k < nt_; k++) { int j; for (j = 0; j < 3; j++) CHECK(pV2 + (peek16(pT2 + k * 8 + j * 2) + 1u) * 6u <= pT2 || pV2 > pT2, "%s: model %u collision index out of range", what, m->id); } }
        }
    }
}

static U32 city_floating(U32 ii) {
    const CityInst* in = &cityI[ii]; U32 at = peek32(in->ent + 0x18), g, t, pT, pV, k, n = 0, top = 0, nfl = 0; const float CELL = 2.f; float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f }; U32 nx, ny, nz, i, j; U8* cell; U32* stack;
    if (!at || ent_gone(in->ent)) return 0;
    g = peek32(at + 0x18); t = peek32(g + 0x10); pT = peek32(g + 0x2C); pV = peek32(peek32(g + 0x5C) + 0x14);
    for (k = 0; k < peek32(g + 0x14); k++) { float p[3], w[3]; mem_read(pV + k * 12, p, 12);
        w[0] = in->pos[0] + p[0] * in->R[0] + p[1] * in->R[3] + p[2] * in->R[6]; w[1] = in->pos[1] + p[0] * in->R[1] + p[1] * in->R[4] + p[2] * in->R[7]; w[2] = in->pos[2] + p[0] * in->R[2] + p[1] * in->R[5] + p[2] * in->R[8];
        for (j = 0; j < 3; j++) { if (w[j] < lo[j]) lo[j] = w[j]; if (w[j] > hi[j]) hi[j] = w[j]; } }
    if (!(hi[0] >= lo[0])) return 0;
    nx = (U32)((hi[0] - lo[0]) / CELL) + 3u; ny = (U32)((hi[1] - lo[1]) / CELL) + 3u; nz = (U32)((hi[2] - lo[2]) / CELL) + 3u;
    if ((double)nx * ny * nz > 6e7) return 0;
    cell = calloc(nx * ny * nz, 1); stack = malloc(nx * ny * nz * 4);
#define CF(a, b, c) cell[((c) * ny + (b)) * nx + (a)]
    for (k = 0; k < t; k++) { float w[3][3], e = 0.f; U32 q, m, heap = peek16(pT + k * 8 + 6) >= in->m->nmat;
        for (j = 0; j < 3; j++) { float p[3]; mem_read(pV + peek16(pT + k * 8 + j * 2) * 12, p, 12);
            w[j][0] = in->pos[0] + p[0] * in->R[0] + p[1] * in->R[3] + p[2] * in->R[6]; w[j][1] = in->pos[1] + p[0] * in->R[1] + p[1] * in->R[4] + p[2] * in->R[7]; w[j][2] = in->pos[2] + p[0] * in->R[2] + p[1] * in->R[5] + p[2] * in->R[8]; }
        for (j = 0; j < 3; j++) { float d = sqrtf((w[j][0]-w[(j+1)%3][0])*(w[j][0]-w[(j+1)%3][0]) + (w[j][1]-w[(j+1)%3][1])*(w[j][1]-w[(j+1)%3][1]) + (w[j][2]-w[(j+1)%3][2])*(w[j][2]-w[(j+1)%3][2])); if (d > e) e = d; }
        m = (U32)(e / (0.45f * CELL)) + 1u; if (m > 400u) m = 400u;
        for (q = 0; q <= m; q++) for (i = 0; q + i <= m; i++) { float u = (float)q / (float)m, v = (float)i / (float)m, x = w[0][0] + (w[1][0]-w[0][0]) * u + (w[2][0]-w[0][0]) * v, y = w[0][1] + (w[1][1]-w[0][1]) * u + (w[2][1]-w[0][1]) * v, z = w[0][2] + (w[1][2]-w[0][2]) * u + (w[2][2]-w[0][2]) * v;
            U8* c = &CF((U32)((x - lo[0]) / CELL) + 1u, (U32)((y - lo[1]) / CELL) + 1u, (U32)((z - lo[2]) / CELL) + 1u); *c |= heap ? 3u : 1u; } }
     
    for (j = 1; j + 1 < ny; j++) for (i = 1; i + 1 < nx; i++) for (k = 1; k + 1 < nz; k++) {
        U8* c = &CF(i, j, k);
        if (!(*c & 1u)) continue;
        if (!(*c & 2u) && !(CF(i, j, k - 1) & 1u)) { Vec3 from = { lo[0] + ((float)i - 0.5f) * CELL, lo[1] + ((float)j - 0.5f) * CELL, lo[2] + ((float)k - 0.5f) * CELL }, to = from; U8 cp[0x2c]; U32 e = 0, was = peek32(ADDR_IGNORE_ENTITY);
            to.z -= 4.f + 0.5f * CELL; w32(ADDR_IGNORE_ENTITY, in->ent); if (city_los(&from, &to, cp, &e)) *c |= 2u; w32(ADDR_IGNORE_ENTITY, was); }
        if (*c & 2u) { *c |= 4u; stack[top++] = (k * ny + j) * nx + i; }
    }
    while (top) { U32 c = stack[--top], ci = c % nx, cj = (c / nx) % ny, ck = c / (nx * ny); int a, b, d;
        for (d = -1; d <= 1; d++) for (b = -1; b <= 1; b++) for (a = -1; a <= 1; a++) { U32 x = ci + a, y = cj + b, z = ck + d; U8* q;
            if (x >= nx || y >= ny || z >= nz) continue;
            q = &CF(x, y, z); if ((*q & 1u) && !(*q & 4u)) { *q |= 4u; stack[top++] = (z * ny + y) * nx + x; } } }
    for (k = 0; k < nx * ny * nz; k++) if ((cell[k] & 5u) == 1u) { nfl++;
        if (getenv("HOST_FLOAT") && nfl <= 400u) printf("FLOATCELL %u %.1f %.1f %.1f\n", in->model, lo[0] + ((float)(k % nx) - 0.5f) * CELL, lo[1] + ((float)((k / nx) % ny) - 0.5f) * CELL, lo[2] + ((float)(k / (nx * ny)) - 0.5f) * CELL); }
#undef CF
    (void)n; free(cell); free(stack);
    return nfl;
}
static int city_logged(U32 from, const char* needle) { U32 i; for (i = from; i < cityLogN; i++) if (strstr(cityLog[i], needle)) return 1; return 0; }
static void city_run(U32* now, U32 frames, int untilIdle) {
    U32 f;
    static U32 fd; const char* fe = getenv("HOST_FRAMES");       
    for (f = 0; f < frames; f++) { *now += 33; w32(ADDR_TIME_MS, *now); frame_tick(0);
        if (fe && g_anim.phase && (fd++ % 15u) == 0u && fd < 600u) { char nm[300]; snprintf(nm, sizeof(nm), "%s_f%03u.bin", fe, fd / 15u); city_dump(nm); }
        if (untilIdle && f > 3 && !g_nJob && !g_anim.phase && !g_nCrackQ) break; }
}
static int city_stripped(U32 model) { char tag[64]; snprintf(tag, sizeof(tag), "model=%u (decoration) hangs on it in part", model); return city_logged(0, tag); }
static int run_city(const char* script, const char* dump) {
    static const char* const limName[5] = { "holes", "float", "stillup", "ghost", "steep" };
    FILE* sf = fopen(script, "r"); char line[400], nm[500], what[32]; U32 now = 5000, slot = 0, i, k, shotLog = 0, nShots = 0, lim[5] = { 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu }, minFell = 0, minOff = 0, minApron = 0, f10Off = 0, myBox = 0xFFFFFFFFu; static U8 occ0[1000 * OCCLUDER_SIZE]; CityMap m0, m1; int before = fails, haveRegion = 0; U32 mustStand[8], nStands = 0;
    const CityInst* tg; const CityModel* tm; float mg = 30.f, rg[4] = { 0, 0, 0, 0 };
    if (!sf) { perror(script); return 0; }
    test_collapse = 1; city_build(); w32(ADDR_TIME_MS, now); g_occDebug = getenv("HOST_OCC") != NULL; g_platDebug = getenv("HOST_PLAT") != NULL; g_carryDebug = getenv("HOST_CARRY") ? (U32)atoi(getenv("HOST_CARRY")) : 0u; mem_read(ADDR_OCCLUDERS, occ0, peek32(ADDR_NUM_OCCLUDERS) * OCCLUDER_SIZE);
    tg = &cityI[cityTarget < cityNI ? cityTarget : 0]; tm = tg->m;

    if (fgets(line, sizeof(line), sf) && sscanf(line, "region %f %f %f %f", &rg[0], &rg[1], &rg[2], &rg[3]) == 4) haveRegion = 1; else rewind(sf);
    m0.step = m1.step = 1.f;
    if (haveRegion) { m0.x0 = rg[0] + 0.31f; m0.y0 = rg[1] + 0.37f; m0.nx = (U32)(rg[2] - rg[0]) + 1u; m0.ny = (U32)(rg[3] - rg[1]) + 1u; }
    else { float sx = tm->bbox[3] - tm->bbox[0], sy = tm->bbox[4] - tm->bbox[1], sz = sx > sy ? sx : sy; m0.x0 = tg->pos[0] + 0.5f * (tm->bbox[0] + tm->bbox[3]) - 0.5f * sz - mg + 0.31f; m0.y0 = tg->pos[1] + 0.5f * (tm->bbox[1] + tm->bbox[4]) - 0.5f * sz - mg + 0.37f; m0.nx = m0.ny = (U32)(sz + 2.f * mg) + 1u; }
    m1.x0 = m0.x0; m1.y0 = m0.y0; m1.nx = m0.nx; m1.ny = m0.ny;
    m0.z = malloc(m0.nx * m0.ny * 4); m0.who = malloc(m0.nx * m0.ny * 2); m1.z = malloc(m0.nx * m0.ny * 4); m1.who = malloc(m0.nx * m0.ny * 2);
    city_map(&m0); city_check("scene as loaded");
    cityFloat0 = calloc(cityNI, 4);
    for (i = 0; i < cityNI; i++) if (!(cityI[i].kind & 1u) && cityI[i].m->hasC && cityI[i].m->hasR && (!cityI[i].m->cd0 || cityI[i].m->bbox[5] - cityI[i].m->bbox[2] >= 3.5f)       
        && cityI[i].pos[0] + cityI[i].m->sph[3] > m0.x0 && cityI[i].pos[0] - cityI[i].m->sph[3] < m0.x0 + (float)m0.nx && cityI[i].pos[1] + cityI[i].m->sph[3] > m0.y0 && cityI[i].pos[1] - cityI[i].m->sph[3] < m0.y0 + (float)m0.ny) cityFloat0[i] = (strstr(cityI[i].m->name, "wire") || strstr(cityI[i].m->name, "cable")) ? 0u : city_floating(i) + 1u;       
    city_probe("before");
    { U32 ng; cityGround0 = city_ground_grid(&m0, &ng); }
    if (dump) { snprintf(nm, sizeof(nm), "%s_before.bin", dump); city_dump(nm); }
    printf("%s: %u models, %u objects, %u view-blocking boxes", name, cityNM, cityNI, cityNO);
    if (cityTarget < cityNI) printf("; the building under test: model %u (%s) at (%.1f, %.1f, %.1f)", tm->id, tm->name, tg->pos[0], tg->pos[1], tg->pos[2]);
    printf("\n");
    while (fgets(line, sizeof(line), sf)) {
        char cmd[32] = ""; float x, y, z; U32 n = 0, type = 2;
        line[strcspn(line, "\r\n")] = 0;
        if (sscanf(line, "%31s", cmd) != 1 || cmd[0] == '#') continue;
        if (!strcmp(cmd, "f5")) { g_f5Pressed = 1; frame_tick(0); g_f5Pressed = 0; }
        else if (!strcmp(cmd, "f8")) { frame_tick(1); city_check("F8 in between"); }
        else if (!strcmp(cmd, "collateral")) g_collateral = 1;       
        else if (!strcmp(cmd, "f10")) {       
            U32 nOcc = peek32(ADDR_NUM_OCCLUDERS), on = 0, q;
            g_f10Pressed = 1; frame_tick(0); g_f10Pressed = 0;
            for (q = 0; q < nOcc; q++) { U32 a = ADDR_OCCLUDERS + q * OCCLUDER_SIZE; if (peek16(a + 6) | peek16(a + 8) | peek16(a + 10)) on++; }
            f10Off = !f10Off;       
            if (f10Off) CHECK(on == 0u && city_logged(0, "F10: the game's view-blocking boxes are OFF"), "F10 pressed: %u view-blocking boxes are still there", on);
            else { U32 down = 0, w; for (w = 0; w < cityLogN; w++) { const char* q = strstr(cityLog[w], " view-blocking box"); if (q && strstr(q, "stood in it: switched off")) { const char* d = q; while (d > cityLog[w] && d[-1] >= '0' && d[-1] <= '9') d--; down += (U32)atoi(d); } }
                CHECK(on + down == nOcc && on > 0u, "F10 pressed again: %u boxes are back, %u went with collapses, of %u (the boxes of what has come down must stay off, all others must be back)", on, down, nOcc); }
        }
        else if (!strcmp(cmd, "box")) {       
            float b[7] = { 0, 0, 0, 0, 0, 0, 0 }; U32 nOcc = peek32(ADDR_NUM_OCCLUDERS), a = ADDR_OCCLUDERS + nOcc * OCCLUDER_SIZE;
            if (sscanf(line, "%*s %f %f %f %f %f %f %f", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &b[6]) < 6 || nOcc >= 1000u || nShots) { printf("  (box: x y z-of-its-foot width length height [turned by degrees], before the first shot)\n"); fails++; continue; }
            w16(a, (U32)(S16)lrintf(b[0] * 4.f)); w16(a + 2, (U32)(S16)lrintf(b[1] * 4.f)); w16(a + 4, (U32)(S16)lrintf((b[2] + 0.5f * b[5]) * 4.f));
            w16(a + 6, (U32)(S16)(b[4] * 4.f)); w16(a + 8, (U32)(S16)(b[3] * 4.f)); w16(a + 10, (U32)(S16)(b[5] * 4.f));
            w8(a + 12, (U32)lrintf((fmodf(b[6] + 3600.f, 360.f)) * 256.f / 360.f) & 255u); w8(a + 13, 128); w8(a + 14, 128); w16(a + 16, nOcc ? nOcc - 1u : 0xFFFFu);
            w32(ADDR_NUM_OCCLUDERS, nOcc + 1u); myBox = nOcc;
            mem_read(ADDR_OCCLUDERS, occ0, (nOcc + 1u) * OCCLUDER_SIZE);
        }
        else if (!strcmp(cmd, "boxstate") && sscanf(line, "%*s %31s", what) == 1) { U32 a = ADDR_OCCLUDERS + myBox * OCCLUDER_SIZE; int on = (peek16(a + 6) | peek16(a + 8) | peek16(a + 10)) != 0;
            CHECK(myBox != 0xFFFFFFFFu && on == !strcmp(what, "on"), "after shot %u the view-blocking box of this script is %s (expected: %s)", nShots, on ? "on" : "off", what); }
        else if (!strcmp(cmd, "stands") && sscanf(line, "%*s %u", &n) == 1) { if (nStands < 8u) mustStand[nStands++] = n; }       
        else if (!strcmp(cmd, "max") && sscanf(line, "%*s %31s %u", what, &n) == 2) { for (k = 0; k < 5u; k++) if (!strcmp(what, limName[k])) lim[k] = n; }
        else if (!strcmp(cmd, "min") && sscanf(line, "%*s %31s %u", what, &n) == 2) { if (!strcmp(what, "fell")) minFell = n; if (!strcmp(what, "boxesoff")) minOff = n; if (!strcmp(what, "apron")) minApron = n; }
        else if (!strcmp(cmd, "hits") && sscanf(line, "%*s %u", &n) == 1) g_hitsPercent = n;
        else if (!strcmp(cmd, "frames") && sscanf(line, "%*s %u", &n) == 1) city_run(&now, n, 0);
        else if (!strcmp(cmd, "shot") && sscanf(line, "%*s %f %f %f %u", &x, &y, &z, &type) >= 3) {
            Vec3 E = { x, y, z }; shotLog = cityLogN; nShots++;
            explode(slot % 16u, type, E, 100.f + (float)slot); slot++; city_run(&now, 6000, 1);
            CHECK(!g_anim.phase && !g_nJob, "shot %u: the collapse did not end", nShots);
            city_check(line);
        }
        else if (!strcmp(cmd, "quick") && sscanf(line, "%*s %f %f %f %u", &x, &y, &z, &type) >= 3) {       
            Vec3 E = { x, y, z }; if (!nShots) shotLog = cityLogN; nShots++;
            explode(slot % 16u, type, E, 100.f + (float)slot); slot++; city_run(&now, 15, 0);
        }
        else if (!strcmp(cmd, "dump")) { char dn[64]; if (dump && sscanf(line, "%*s %63s", dn) == 1) { snprintf(nm, sizeof(nm), "%s_%s.bin", dump, dn); city_dump(nm); } }       
        else if (!strcmp(cmd, "expect")) { const char* t = line + 6; while (*t == ' ') t++; CHECK(city_logged(shotLog, t), "after shot %u the log does not say: %s", nShots, t); }
        else if (!strcmp(cmd, "somewhere")) { const char* t = line + 9; while (*t == ' ') t++; CHECK(city_logged(0, t), "the log does not say (anywhere up to shot %u): %s", nShots, t); }
        else if (!strcmp(cmd, "nowhere")) { const char* t = line + 7; while (*t == ' ') t++; CHECK(!city_logged(0, t), "the log says (somewhere up to shot %u): %s", nShots, t); }
        else if (!strcmp(cmd, "never")) { const char* t = line + 5; while (*t == ' ') t++; CHECK(!city_logged(shotLog, t), "after shot %u the log says: %s", nShots, t); }
        else printf("  (script line not understood: %s)\n", line);
    }
    fclose(sf);
    city_map(&m1);
    if (dump) { snprintf(nm, sizeof(nm), "%s_after.bin", dump); city_dump(nm); }

    { U32 holes = 0, was = 0, hx0 = 0xFFFF, hx1 = 0, hy0 = 0xFFFF, hy1 = 0, sunk = 0, roofAll = 0, upAll = 0, floatAll = 0, steep = 0, apron = 0; FILE* hf = NULL; static U32 roof[4096], up[4096]; static U8 fell[20000];
      if (dump) { snprintf(nm, sizeof(nm), "%s_holes.txt", dump); hf = fopen(nm, "w"); }
      memset(roof, 0, sizeof(roof)); memset(up, 0, sizeof(up)); memset(fell, 0, sizeof(fell));
      for (i = 0; i < cityLogN; i++) { const char* q = strstr(cityLog[i], "COLLAPSE model="); if (q && atoi(q + 15) < 20000) fell[atoi(q + 15)] = 1; }
      for (i = 0; i < m0.nx * m0.ny; i++) {
          float X = m0.x0 + (float)(i % m0.nx) * m0.step, Y = m0.y0 + (float)(i / m0.nx) * m0.step; U32 w = m0.who[i];
          if (m0.z[i] < -1e29f) continue;
          was++;
          if (m1.z[i] < -1e29f) { holes++; if (hf) fprintf(hf, "%.2f %.2f %.2f gone %u\n", X, Y, m0.z[i], w < cityNI ? cityI[w].model : 0u); if (i % m0.nx < hx0) hx0 = i % m0.nx; if (i % m0.nx > hx1) hx1 = i % m0.nx; if (i / m0.nx < hy0) hy0 = i / m0.nx; if (i / m0.nx > hy1) hy1 = i / m0.nx; }
          else if (m1.z[i] < m0.z[i] - 3.f && w < cityNI && !fell[cityI[w].model] && !ent_gone(cityI[w].ent) && !city_stripped(cityI[w].model)) { sunk++; if (hf) fprintf(hf, "%.2f %.2f %.2f sunk to %.2f %u\n", X, Y, m0.z[i], m1.z[i], cityI[w].model); }       
          if (w < cityNI && w < 4096u && fell[cityI[w].model] && cityI[w].m->hasC && m0.z[i] > cityI[w].pos[2] + cityI[w].m->bbox[2] + 10.f) { roof[w]++; if (m1.z[i] > m0.z[i] - 2.f) up[w]++; }
      }
      if (hf) fclose(hf);
      printf("%s: seen from above, of %u places where something was drawn %u now show NOTHING", name, was, holes);
      if (holes) printf(" (between x %.0f..%.0f, y %.0f..%.0f)", m0.x0 + hx0 * m0.step, m0.x0 + hx1 * m0.step, m0.y0 + hy0 * m0.step, m0.y0 + hy1 * m0.step);
      printf("; at %u places something that did not come down is gone or lies 3 m lower\n", sunk);
      city_probe("after");
      {    

          U32 i2, gap = 0, cmp = 0, colHigh = 0, visHigh4 = 0;
          for (i2 = 0; i2 < m1.nx * m1.ny; i2 += 2u) { U32 w = m1.who[i2]; float X = m1.x0 + (float)(i2 % m1.nx) * m1.step, Y = m1.y0 + (float)(i2 / m1.nx) * m1.step; Vec3 a = { X, Y, 500.f }, b = { X, Y, -300.f }; U8 cp[0x2c]; U32 e = 0;
              if (w >= cityNI || !fell[cityI[w].model] || m1.z[i2] < -1e29f) continue;
              if ((i2 / m1.nx) & 1u) continue;
              cmp++; if (!city_los(&a, &b, cp, &e)) { gap++; continue; }
              { float d = f32(cp + 8) - m1.z[i2]; if (d > 1.5f) { gap++; colHigh++; if (getenv("HOST_COLGAP")) printf("COLGAP (%.1f %.1f): drawn %.2f, collision %.2f (%u)\n", X, Y, m1.z[i2], f32(cp + 8), cityI[w].model); } else if (d < -1.5f) { gap++; if (d < -4.f) visHigh4++; if (getenv("HOST_COLGAP")) printf("COLGAP (%.1f %.1f): drawn %.2f, collision %.2f (%u)\n", X, Y, m1.z[i2], f32(cp + 8), cityI[w].model); } } }
          printf("%s: the heap as drawn against the heap as collision, at %u places: %u differ by more than 1.5 m (%u: the collision is HIGHER - an invisible wall; %u: what is drawn is 4 m and more higher - a slab one walks through)\n", name, cmp, gap, colHigh, visHigh4); cityColGap = gap; cityColCmp = cmp;
          CHECK((gap - colHigh) * 40u <= cmp + 40u, "one sinks into what is drawn of the heap at %u of %u places (more than 2.5 %%)", gap - colHigh, cmp); }
      { U32 ng, q, lost = 0; U8* g1 = city_ground_grid(&m0, &ng); for (q = 0; q < ng; q++) if (cityGround0[q] && !g1[q]) { lost++; if (getenv("HOST_LOSTDBG")) { U32 nx4 = m0.nx / 4u + 1u; printf("LOST ground at (%.1f %.1f)\n", m0.x0 + 4.f * (float)(q % nx4), m0.y0 + 4.f * (float)(q / nx4)); } } free(g1); free(cityGround0); cityGround0 = NULL;
        printf("%s: the ground one can stand on (collision, every 4 m): lost at %u of %u places\n", name, lost, ng); cityLost = lost; }
      for (i = 0; i < cityNI; i++) if (cityFloat0[i]) { U32 f1 = city_floating(i), f0 = cityFloat0[i] - 1u;
          if (f1 > f0 + 2u) { floatAll += f1 - f0; printf("%s:   model %u (%s)%s: %u cells of 2 m of it hang in the AIR now (before: %u)\n", name, cityI[i].model, cityI[i].m->name, fell[cityI[i].model] ? "" : ", which did not come down", f1, f0); } }
      for (i = 0; i < cityNI && i < 4096u; i++) if (fell[cityI[i].model] && roof[i]) { printf("%s:   model %u (%s): of %u places that stood 10 m and more above its foot, %u still stand\n", name, cityI[i].model, cityI[i].m->name, roof[i], up[i]); roofAll += roof[i]; upAll += up[i]; }
       
      for (i = 0; i < cityNI; i++) { const CityInst* in = &cityI[i]; U32 at = peek32(in->ent + 0x18), g, t, pT, pV, q;
          if (!at || !fell[in->model] || (in->kind & 1u)) continue;
          g = peek32(at + 0x18); t = peek32(g + 0x10); pT = peek32(g + 0x2C); pV = peek32(peek32(g + 0x5C) + 0x14);
          for (q = 0; q < t; q++) { float p[3][3], lo, hi; Vec3 e1, e2, nr; int j;
              if (peek16(pT + q * 8 + 6) < in->m->nmat) continue;
              for (j = 0; j < 3; j++) mem_read(pV + peek16(pT + q * 8 + j * 2) * 12, p[j], 12);
              lo = fminf(p[0][2], fminf(p[1][2], p[2][2])); hi = fmaxf(p[0][2], fmaxf(p[1][2], p[2][2]));
              e1.x = p[1][0] - p[0][0]; e1.y = p[1][1] - p[0][1]; e1.z = p[1][2] - p[0][2]; e2.x = p[2][0] - p[0][0]; e2.y = p[2][1] - p[0][1]; e2.z = p[2][2] - p[0][2]; nr = gm_cross(e1, e2);
              if (hi - lo > 6.f && nr.z * nr.z > 0.0025f * gm_dot(nr, nr)) { steep++; if (getenv("HOST_STEEP") && (steep <= 12u || hi - lo > 10.f)) printf("STEEP model %u: local (%.1f %.1f %.1f) z %.1f..%.1f, world (%.1f %.1f)\n", in->m->id, (p[0][0] + p[1][0] + p[2][0]) / 3.f, (p[0][1] + p[1][1] + p[2][1]) / 3.f, (p[0][2] + p[1][2] + p[2][2]) / 3.f, lo, hi, in->pos[0] + (p[0][0] + p[1][0] + p[2][0]) / 3.f, in->pos[1] + (p[0][1] + p[1][1] + p[2][1]) / 3.f); } else if (hi - lo > 20.f) apron++; } }
      printf("CITYRESULT %s holes=%u sunk=%u roof=%u stillup=%u float=%u steep=%u apron=%u nocol=%u colgap=%u/%u\n", name, holes, sunk, roofAll, upAll, floatAll, steep, apron, cityLost, cityColGap, cityColCmp);
      CHECK(cityLost == 0u, "at %u places there was ground to stand on and now there is none: one falls through the world", cityLost);
      CHECK(apron >= minApron, "%u triangles of rubble hang down from the rim of a heap over a hole in the land (at least %u expected)", apron, minApron);
      CHECK(steep <= lim[4], "%u triangles of rubble are stretched over more than 6 m of height (at most %u expected)", steep, lim[4]);
      { U32 nf = 0; for (i = 0; i < 20000u; i++) nf += fell[i];
        CHECK(holes <= lim[0], "seen from above %u places show nothing where something was drawn (at most %u expected)", holes, lim[0]);
        CHECK(floatAll <= lim[1], "%u cells of 2 m hang in the air (at most %u expected)", floatAll, lim[1]);
        CHECK(upAll <= lim[2], "at %u places a building that came down still stands 10 m high (at most %u expected)", upAll, lim[2]);
        CHECK(nf >= minFell, "%u models came down (at least %u expected)", nf, minFell); } }

    { U32 nOcc = peek32(ADDR_NUM_OCCLUDERS), left = 0, off = 0, ghost = 0;
      for (i = 0; i < nOcc; i++) { U32 a = ADDR_OCCLUDERS + i * OCCLUDER_SIZE; float cx, cy, cz, len, wid, hgt, an, sn, cs; U32 in = 0, low = 0; int p, q;
          if (!(peek16(a + 6) | peek16(a + 8) | peek16(a + 10))) { off++; continue; }
          left++;
          cx = 0.25f * (float)(S16)peek16(a); cy = 0.25f * (float)(S16)peek16(a + 2); cz = 0.25f * (float)(S16)peek16(a + 4); len = 0.25f * (float)(S16)peek16(a + 6); wid = 0.25f * (float)(S16)peek16(a + 8); hgt = 0.25f * (float)(S16)peek16(a + 10);
          an = (float)(signed char)peek8(a + 12) * (6.2831853f / 256.f); sn = sinf(an); cs = cosf(an);
          for (q = -2; q <= 2; q++) for (p = -2; p <= 2; p++) { float ox = 0.2f * wid * (float)p, oy = 0.2f * len * (float)q, X = cx + ox * cs - oy * sn, Y = cy + ox * sn + oy * cs; int gi = (int)((X - m0.x0) / m0.step + 0.5f), gj = (int)((Y - m0.y0) / m0.step + 0.5f);
              if (gi < 0 || gj < 0 || gi >= (int)m0.nx || gj >= (int)m0.ny) continue;
              in++; if (m0.z[gj * m0.nx + gi] > -1e29f && m1.z[gj * m0.nx + gi] < m0.z[gj * m0.nx + gi] - 5.f && m1.z[gj * m0.nx + gi] < cz) { low++; if (g_occDebug && low <= 3u) printf("      box %u (centre z %.1f, height %.1f): at (%.1f, %.1f) the scene was at %.1f (model %u), now at %.1f (model %u)\n", i, cz, hgt, X, Y, m0.z[gj * m0.nx + gi], cityI[m0.who[gj * m0.nx + gi]].model, m1.z[gj * m0.nx + gi], m1.who[gj * m0.nx + gi] < cityNI ? cityI[m1.who[gj * m0.nx + gi]].model : 0u); } }
          if (in && low * 4u >= in) { ghost++; printf("%s:   a view-blocking box is STILL THERE where a building came down: at (%.0f, %.0f), %.0f x %.0f m, %.0f m high - %u of %u places in it are down\n", name, cx, cy, wid, len, hgt, low, in); } }
      printf("%s: view-blocking boxes switched off %u, left %u, of those standing where a building came down: %u\n", name, off, left, ghost);
      printf("CITYOCC %s off=%u left=%u ghost=%u\n", name, off, left, ghost);
      CHECK(ghost <= lim[3], "%u view-blocking boxes still stand where a building came down (at most %u expected)", ghost, lim[3]);
      CHECK(off >= minOff, "%u view-blocking boxes switched off (at least %u expected)", off, minOff); }
     
    frame_tick(1);
    for (i = 0; i < cityNM; i++) { const CityModel* m = &cityM[i];
        { char tag[80]; snprintf(tag, sizeof(tag), "model=%u knocked over as physics object, collision spheres added", m->id); if (city_logged(0, tag)) continue; }       
        if (m->cm && !m->shared) CHECK(peek32(m->cm + 0x2C) == m->cd0, "after F8 model %u has another collision block than at the start", m->id);
        if (m->hasR) { U32 g = peek32(peek32(m->mi + 0x1C) + 0x18); CHECK(peek32(g + 0x14) == m->rnv && peek32(g + 0x10) == m->rnt && !memcmp(sim + (peek32(peek32(g + 0x5C) + 0x14) - SIM_BASE), m->pos, m->rnv * 12), "after F8 the mesh of model %u is not the original one", m->id); } }
    for (i = 0; i < cityNI; i++) CHECK(peek32(cityI[i].ent + 0x1C) == cityI[i].flags0, "after F8 object %u (model %u) has flags %#x, at the start %#x", i, cityI[i].model, peek32(cityI[i].ent + 0x1C), cityI[i].flags0);
    for (i = 0; i < peek32(ADDR_NUM_OCCLUDERS); i++) { U32 a = ADDR_OCCLUDERS + i * OCCLUDER_SIZE; CHECK(peek16(a + 6) | peek16(a + 8) | peek16(a + 10), "after F8 view-blocking box %u is still switched off", i);
        CHECK(!memcmp(sim + (a - SIM_BASE), occ0 + i * OCCLUDER_SIZE, OCCLUDER_SIZE), "after F8 view-blocking box %u is not what it was at the start", i); }
    CHECK(kept_count() == 0, "after F8 %ld blocks are still kept", kept_count());
    city_check("after F8"); (void)k;
    printf("%s city %s (%d checks)\n", name, fails == before ? "ok" : "FAILED", checks);
    return fails == before;
}
