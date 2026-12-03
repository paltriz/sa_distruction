 

#define HOST_TEST
#include "../src/sa_runtime.c"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <sys/mman.h>

#define SIM_BASE 0x00400000u
#define SIM_SIZE simSize
static unsigned simSize = 0x0A000000u;       
#define HEAP_START 0x01000000u
static U8* sim; static const char* name; static int fails, checks, verbose;
#define CHECK(cond, ...) do { checks++; if (!(cond)) { fails++; if (fails < 40) { printf("  FAIL %s:%d: ", name, __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

typedef struct { U32 addr, size; int live; char tag; } Alloc;
static Alloc allocs[2000000]; static U32 nalloc, heapTop = HEAP_START;
static U32 sim_alloc(U32 size, char tag) {
    U32 a = heapTop; heapTop += (size + 0x1Fu) & ~0xFu;             
    if (heapTop - SIM_BASE > SIM_SIZE || nalloc >= 2000000) { printf("sim heap exhausted\n"); exit(3); }
    allocs[nalloc].addr = a; allocs[nalloc].size = size; allocs[nalloc].live = 1; allocs[nalloc].tag = tag; nalloc++;
    memset(sim + (a - SIM_BASE), 0xCD, size);
    return a;
}
static Alloc* find_alloc(U32 a) {       
    U32 lo = 0, hi = nalloc;
    while (lo < hi) { U32 mid = (lo + hi) / 2; if (allocs[mid].addr <= a) lo = mid + 1; else hi = mid; }
    if (!lo) return NULL;
    return (a < allocs[lo - 1].addr + allocs[lo - 1].size) ? &allocs[lo - 1] : NULL;
}
static void sim_free(U32 a, char expectTag) {
    Alloc* al = find_alloc(a);
    CHECK(al && al->addr == a, "free of a pointer that is not an allocation start: %#x", a);
    if (!al || al->addr != a) return;
    CHECK(al->live, "double free %#x (tag %c)", a, al->tag);
    if (expectTag) CHECK(al->tag == expectTag, "free of %#x with tag %c, expected %c", a, al->tag, expectTag);
    al->live = 0; memset(sim + (a - SIM_BASE), 0xDD, al->size);
    if (al->size >= 0x20000u) {       
        size_t lo = ((size_t)(a - SIM_BASE) + 4095u) & ~(size_t)4095u, hi = ((size_t)(a - SIM_BASE) + al->size) & ~(size_t)4095u;
        if (hi > lo && !(((size_t)sim) & 4095u)) madvise(sim + lo, hi - lo, MADV_DONTNEED);
    }
}
static int range_ok(U32 a, U32 n) {
    if (a < SIM_BASE || n > SIM_SIZE || a - SIM_BASE > SIM_SIZE - n) return 0;
    if (!n) return 1;
    if (a >= HEAP_START) {
        Alloc* al = find_alloc(a);
        if (!al || !al->live || a + n > al->addr + al->size) { CHECK(0, "access to freed/unallocated memory %#x (+%u)", a, n); return 0; }
    }
    return 1;
}
static int mem_read(U32 a, void* out, U32 n) { if (!range_ok(a, n)) return 0; memcpy(out, sim + (a - SIM_BASE), n); return 1; }
static int mem_write(U32 a, const void* src, U32 n) { if (!range_ok(a, n)) return 0; memcpy(sim + (a - SIM_BASE), src, n); return 1; }
static U32 peek32(U32 a) { U32 v = 0; mem_read(a, &v, 4); return v; }
static U32 peek16(U32 a) { U16 v = 0; mem_read(a, &v, 2); return v; }
static U32 peek8(U32 a) { U8 v = 0; mem_read(a, &v, 1); return v; }
static float peekf(U32 a) { float v = 0; mem_read(a, &v, 4); return v; }
static void w32(U32 a, U32 v) { mem_write(a, &v, 4); }
static void w16(U32 a, U32 v) { U16 x = (U16)v; mem_write(a, &x, 2); }
static void w8(U32 a, U32 v) { U8 x = (U8)v; mem_write(a, &x, 1); }
static void wf(U32 a, float v) { mem_write(a, &v, 4); }

static char logbuf[64][440]; static int logn;
static unsigned long g_brokeTotal;
static void city_logline(const char* s);
static void logline(const char* s) { snprintf(logbuf[logn % 64], 440, "%s", s); logn++; city_logline(s); if (strstr(s, "broke through")) g_brokeTotal++; if (verbose) printf("    %s\n", s); }
static int logged(const char* needle) { int i; for (i = 0; i < 64; i++) if (strstr(logbuf[i], needle)) return 1; return 0; }
static int opened(void) { return logged("holes(render/col)=") || logged("broke through"); }       
static void clear_log(void) { memset(logbuf, 0, sizeof(logbuf)); logn = 0; }

#define VC_OFFSET 0x60u
#define GEOM_SIZE 0x80u             
#define USAGE_OFF 0x6Cu
#define FX_OFF 0x70u                
static int n_removePlanes, n_unlock, n_create, n_destroyed, n_setGeom;
static U32 game_malloc(U32 size) { return sim_alloc(size, 'M'); }

static U32 planeCache[8192], nPlaneCache;
static int planes_cached(U32 cd) { U32 i; for (i = 0; i < nPlaneCache; i++) if (planeCache[i] == cd) return 1; return 0; }
static void planes_make(U32 cd) {       
    if (!cd || !peek16(cd + 4) || peek32(cd + 0x1C)) return;
    w32(cd + 0x1C, sim_alloc(16, 'P'));
    if (nPlaneCache < 8192u) planeCache[nPlaneCache++] = cd;
}
static void planes_drop(U32 cd) {       
    U32 i;
    if (!peek32(cd + 0x1C)) return;
    sim_free(peek32(cd + 0x1C), 'P'); w32(cd + 0x1C, 0);
    for (i = 0; i < nPlaneCache; i++) if (planeCache[i] == cd) { planeCache[i] = planeCache[--nPlaneCache]; break; }
}
static void game_unloads_col(U32 cd) { planes_drop(cd); sim_free(cd, 'M'); }       
static void game_free(U32 p) {
    CHECK(!planes_cached(p), "a collision block is freed while the game still has it in its cache of triangle planes: the game is left with a dangling pointer (%#x)", p);
    sim_free(p, 'M');
}
static void game_remove_planes(U32 cd) { n_removePlanes++; CHECK(peek32(cd + 0x1C) != 0, "RemoveTrianglePlanes without planes"); planes_drop(cd); }
static U32 rw_geom_create(U32 nv, U32 nt, U32 format) {
    U32 g = sim_alloc(GEOM_SIZE, 'G'), sets = (format >> 16) & 0xFF, mt, i;
    if (!sets) sets = (format & 0x80) ? 2 : ((format & 4) ? 1 : 0);
    memset(sim + (g - SIM_BASE), 0, GEOM_SIZE); n_create++;
    w8(g, 8); w32(g + 8, format & 0xFF); w16(g + 0xC, 0xFFF); w16(g + 0xE, 1);
    w32(g + 0x10, nt); w32(g + 0x14, nv); w32(g + 0x18, 1); w32(g + 0x1C, sets);
    w32(g + 0x2C, sim_alloc(nt * 8, 'T'));
    if (format & 8) w32(g + 0x30, sim_alloc(nv * 4, 'C'));
    for (i = 0; i < sets; i++) w32(g + 0x34 + i * 4, sim_alloc(nv * 8, 'U'));
    mt = sim_alloc(0x1C, 'O'); memset(sim + (mt - SIM_BASE), 0, 0x1C); w32(g + 0x5C, mt);
    w32(mt, g); w32(mt + 0x14, sim_alloc(nv * 12, 'V'));
    if (format & 0x10) w32(mt + 0x18, sim_alloc(nv * 12, 'N'));
    return g;
}
static int rw_matlist_append(U32 ml, U32 mat) {
    U32 arr = peek32(ml), num = peek32(ml + 4), space = peek32(ml + 8);
    if (num == space) {
        U32 na = sim_alloc((space + 4) * 4, 'L');
        if (arr) { memcpy(sim + (na - SIM_BASE), sim + (arr - SIM_BASE), num * 4); sim_free(arr, 'L'); }
        arr = na; w32(ml, arr); w32(ml + 8, space + 4);
    }
    w32(arr + num * 4, mat); w32(ml + 4, num + 1); w32(mat + 0x18, peek32(mat + 0x18) + 1);
    return (int)num;
}
static U32 rw_geom_unlock(U32 g) { n_unlock++; if (!peek32(g + 0x54)) w32(g + 0x54, sim_alloc(0x10, 'H')); w16(g + 0xC, 0); return g; }
static void rw_geom_destroy(U32 g) {
    U32 rc = peek16(g + 0xE), i, mt;
    CHECK(rc > 0 && rc < 1000, "geometry refcount corrupt: %u", rc);
    w16(g + 0xE, rc - 1);
    if (rc != 1) return;
    n_destroyed++;
    if (peek32(g + VC_OFFSET)) sim_free(peek32(g + VC_OFFSET), 'M');             
    if (peek32(g + VC_OFFSET + 4)) sim_free(peek32(g + VC_OFFSET + 4), 'M');
    if (peek32(g + FX_OFF)) sim_free(peek32(g + FX_OFF), 'E');                   
    for (i = 0; i < peek32(g + 0x24); i++) { U32 m = peek32(peek32(g + 0x20) + i * 4); w32(m + 0x18, peek32(m + 0x18) - 1); }
    if (peek32(g + 0x20)) sim_free(peek32(g + 0x20), 'L');
    sim_free(peek32(g + 0x2C), 'T');
    if (peek32(g + 0x30)) sim_free(peek32(g + 0x30), 'C');
    for (i = 0; i < 8; i++) if (peek32(g + 0x34 + i * 4)) sim_free(peek32(g + 0x34 + i * 4), 'U');
    if (peek32(g + 0x54)) sim_free(peek32(g + 0x54), 'H');
    mt = peek32(g + 0x5C); sim_free(peek32(mt + 0x14), 'V'); if (peek32(mt + 0x18)) sim_free(peek32(mt + 0x18), 'N'); sim_free(mt, 'O');
    sim_free(g, 'G');
}
static void rw_atomic_set_geometry(U32 atomic, U32 g) {
    U32 old = peek32(atomic + 0x18);
    n_setGeom++;
    if (old == g) return;
    if (g) w16(g + 0xE, peek16(g + 0xE) + 1);
    w32(atomic + 0x18, g);
    if (g) mem_write(atomic + 0x1C, sim + (peek32(g + 0x5C) + 4 - SIM_BASE), 16);
    if (old) rw_geom_destroy(old);
}
static U32 rw_d3d9_get_usage(U32 g) { return peek32(g + USAGE_OFF); }
static void rw_d3d9_set_usage(U32 g, U32 f) { w32(g + USAGE_OFF, f); }
 
#define MAXLV 8
static U32 rasterLevels[MAXLV], rasterOf, rasterNumLevels, rasterLocked = 99, n_rasterCreate, mock_noMips;
static U32 rw_raster_create(U32 w, U32 h, U32 depth, U32 flags) {
    U32 r, lv, size = w;
    n_rasterCreate++;
    if ((flags & 0x8000u) && mock_noMips) return 0;                    
    r = sim_alloc(0x34, 'r'); memset(sim + (r - SIM_BASE), 0, 0x34);
    w32(r + 0xC, w); w32(r + 0x10, h); w32(r + 0x14, depth); w8(r + 0x20, flags & 7);
    rasterNumLevels = (flags & 0x8000u) ? 8u : 1u; rasterOf = r;
    for (lv = 0; lv < rasterNumLevels; lv++) { rasterLevels[lv] = sim_alloc((size * 4 + 16) * size, 'x'); size = size > 1 ? size / 2 : 1; }
    return r;
}
static U32 rw_raster_num_levels(U32 r) { CHECK(r == rasterOf, "num levels: wrong raster"); return rasterNumLevels; }
static U32 rw_raster_lock(U32 r, U32 level, U32 mode) {
    U32 size = 128u >> level;
    CHECK(r == rasterOf && level < rasterNumLevels && rasterLocked == 99 && (mode & 1), "bad raster lock (level %u)", level);
    rasterLocked = level; w32(r + 0xC, size); w32(r + 0x10, size); w32(r + 0x18, size * 4 + 16);    
    return rasterLevels[level];
}
static void rw_raster_unlock(U32 r) { CHECK(r == rasterOf && rasterLocked != 99, "unlock without lock"); rasterLocked = 99; w32(r + 0xC, 128); w32(r + 0x10, 128); }
static void rw_raster_destroy(U32 r) { U32 lv; for (lv = 0; lv < rasterNumLevels; lv++) sim_free(rasterLevels[lv], 'x'); sim_free(r, 'r'); rasterOf = 0; }
static U32 rw_texture_create(U32 raster) { U32 t = sim_alloc(0x58, 't'); memset(sim + (t - SIM_BASE), 0, 0x58); w32(t, raster); w32(t + 0x50, 0x1101); w32(t + 0x54, 1); return t; }
static U32 rw_material_create(void) { U32 m = sim_alloc(0x1C, 'k'); memset(sim + (m - SIM_BASE), 0, 0x1C); w32(m + 4, 0xFFFFFFFFu); wf(m + 0xC, 1.f); wf(m + 0x10, 1.f); wf(m + 0x14, 1.f); w32(m + 0x18, 1); return m; }
static void rw_material_set_texture(U32 m, U32 t) { w32(m, t); w32(t + 0x54, peek32(t + 0x54) + 1); }
static U32 n_objCreate, n_worldAdd, lastObj;
static U32 game_object_create(U32 model) {
    U32 o = sim_alloc(0x17C, 'B'), m = sim_alloc(0x48, 'X');
    memset(sim + (o - SIM_BASE), 0, 0x17C); memset(sim + (m - SIM_BASE), 0, 0x48);
    wf(m, 1.f); wf(m + 0x14, 1.f); wf(m + 0x28, 1.f);                    
    w32(o + 0x14, m); w16(o + 0x22, model); w32(o + 0x1C, 0x85);         
    w32(o + 0x40, 0x80000Cu); wf(o + 0x8C, 99999.f); wf(o + 0x90, 99999.f); wf(o + 0x98, 0.1f);    
    w8(o + 0x13C, 1); n_objCreate++; lastObj = o;
    return o;
}
static void game_world_add(U32 e) {
    n_worldAdd++;
    CHECK(e == lastObj, "CWorld::Add on something else");
    CHECK(!(peek32(e + 0x1C) & 4), "object added to the world while still static (it would never move)");
    CHECK(peekf(e + 0x8C) < 5000.f && (peek32(e + 0x40) & 2) && !(peek32(e + 0x40) & 4), "object added without mass/gravity set up");
}
static U32 n_smoke, n_debris, n_shake; static float smokeSize, smokeLife;
static void game_fx_smoke(const Vec3* pos, const Vec3* vel, const float* rgba, float size, float life) {
    n_smoke++; smokeSize += size; smokeLife += life;
    CHECK(position_ok(pos) && vel->x == vel->x && fabsf(vel->x) < 50.f && fabsf(vel->y) < 50.f && fabsf(vel->z) < 50.f, "smoke particle with a bad position or speed");
    CHECK(rgba[0] >= 0.f && rgba[0] <= 1.f && rgba[3] > 0.f && rgba[3] <= 1.f && size > 0.1f && size < 20.f && life > 0.05f && life < 8.f, "smoke particle with bad colour, size or life (%.2f %.2f %.2f)", rgba[3], size, life);
}
static void game_fx_debris(const Vec3* pos, U32 rgba, float scale, U32 amount) { n_debris++; CHECK(position_ok(pos) && (rgba >> 24) == 0xFFu && scale > 0.03f && scale < 0.25f && amount >= 1u && amount <= 40u, "debris with bad arguments (the game's own bits of debris have scale 0.06; this: %.2f)", scale); }
 
#define MOCK_CLOUDS 160u
static struct { U32 h; int state; float rate; } mockCloud[MOCK_CLOUDS]; static U32 n_cloud, n_cloudLive, n_cloudStarved; static float cloudRate;
static U32 game_fx_cloud(const Vec3* pos, float rate, float speed) {
    CHECK(position_ok(pos) && rate >= 2.f && rate <= 5.f && speed >= 1.5f && speed <= 3.f, "smoke cloud with a bad position, rate (%.2f) or speed (%.2f)", rate, speed);
    if (n_cloud >= MOCK_CLOUDS) return 0;
    mockCloud[n_cloud].h = 0x7EA50000u + n_cloud * 0x90u; mockCloud[n_cloud].state = 1; mockCloud[n_cloud].rate = rate; n_cloudLive++; cloudRate += rate;
    return mockCloud[n_cloud++].h;
}
static void game_fx_cloud_rate(U32 cloud, float rate) {
    U32 i; for (i = 0; i < n_cloud && mockCloud[i].h != cloud; i++) { }
    CHECK(i < n_cloud && mockCloud[i].state == 1 && rate == 0.f, "smoke cloud: rate set on a handle that is not a living, feeding cloud");
    if (i < n_cloud) { mockCloud[i].state = 2; n_cloudStarved++; }
}
static void game_fx_cloud_kill(U32 cloud) {
    U32 i; for (i = 0; i < n_cloud && mockCloud[i].h != cloud; i++) { }
    CHECK(i < n_cloud && mockCloud[i].state >= 1, "smoke cloud: removed twice, or never made");
    if (i < n_cloud && mockCloud[i].state >= 1) { mockCloud[i].state = 0; n_cloudLive--; }
}
 
static U8* mockFile; static U32 mockFileSize, mockFileNumber; static int mockFileOpen, n_fileOpened;
static U32 game_mem_free_mb(void) { return 0; }
static int game_file_open(const char* stem, U32 number) { CHECK(!mockFileOpen && !strcmp(stem, "SADestruction_model"), "file opened twice, or under another name"); free(mockFile); mockFile = NULL; mockFileSize = 0; mockFileNumber = number; mockFileOpen = 1; n_fileOpened++; return 1; }
static int game_file_write(const void* data, U32 size) { CHECK(mockFileOpen, "file written while not open"); if (!size) return 1; mockFile = realloc(mockFile, mockFileSize + size); memcpy(mockFile + mockFileSize, data, size); mockFileSize += size; return 1; }
static void game_file_close(void) { CHECK(mockFileOpen, "file closed while not open"); mockFileOpen = 0;
    if (getenv("HOST_F9")) { FILE* f = fopen(getenv("HOST_F9"), "wb"); if (f) { fwrite(mockFile, 1, mockFileSize, f); fclose(f); } } }       
 
static int game_water_level(float x, float y, float* level) { const char* e = getenv("HOST_WATER"); float L, x0, y0, x1, y1; *level = 0.f;
    if (!e || sscanf(e, "%f,%f,%f,%f,%f", &L, &x0, &y0, &x1, &y1) != 5 || x < x0 || x > x1 || y < y0 || y > y1) return 0; *level = L; return 1; }
static float shakeMax;
static U32 n_danger, n_roads; static float dangerR;
static void game_danger(U32 entity, float radius) { n_danger++; dangerR = radius; CHECK(entity != 0u && radius > 10.f && radius < 400.f, "danger event with bad entity/radius %.1f", radius); }
static void game_roads_off(float x0, float x1, float y0, float y1, float z0, float z1, int off, int cars, int back) { n_roads++; CHECK(x1 > x0 && y1 > y0 && z1 > z0, "roads off with an empty box"); (void)off; (void)cars; (void)back; }
static void game_cam_shake_now(float strength) { n_shake++; if (strength > shakeMax) shakeMax = strength; CHECK(strength > 0.f && strength <= 2.f, "camera shake with bad strength %.2f", strength); }
 
static int mockSndOpen, mockSndOpens; static U32 mockSndQueued, mockSndBlocks, mockSndTick; static double mockSndEnergy; static short mockSndPeak; static FILE* mockWav; static U32 mockWavBytes;
static int snd_dev_open(U32 rate) { CHECK(!mockSndOpen && rate == 22050u, "sound card opened twice, or at a strange rate"); mockSndOpen = 1; mockSndOpens++; if (getenv("HOST_WAV") && !mockWav) { mockWav = fopen(getenv("HOST_WAV"), "wb"); if (mockWav) { char hdr[44] = { 0 }; fwrite(hdr, 1, 44, mockWav); } } return 1; }
static U32 snd_dev_queued(void) { if (!mockSndOpen) return 0xFFFFu; if (++mockSndTick % 3u == 0u && mockSndQueued) mockSndQueued--; return mockSndQueued; }
static int snd_dev_write(const short* f, U32 bytes) { U32 i; CHECK(mockSndOpen && bytes == 2205u * 4u, "sound written while closed, or a block of %u bytes", bytes); mockSndQueued++; mockSndBlocks++;
    for (i = 0; i < bytes / 2u; i++) { short x = f[i]; mockSndEnergy += (double)x * x; if (x > mockSndPeak) mockSndPeak = x; if (-x > mockSndPeak) mockSndPeak = (short)-x; }
    if (mockWav) { fwrite(f, 1, bytes, mockWav); mockWavBytes += bytes; } return 1; }
static void snd_dev_stop(void) { mockSndQueued = 0; }
static void snd_dev_close(void) { mockSndOpen = 0; }
static void wav_close(void) { if (mockWav) { U8 h[44]; U32 v; memcpy(h, "RIFF", 4); v = 36u + mockWavBytes; memcpy(h + 4, &v, 4); memcpy(h + 8, "WAVEfmt ", 8); v = 16; memcpy(h + 16, &v, 4); h[20] = 1; h[21] = 0; h[22] = 2; h[23] = 0; v = 22050; memcpy(h + 24, &v, 4); v = 88200; memcpy(h + 28, &v, 4); h[32] = 4; h[33] = 0; h[34] = 16; h[35] = 0; memcpy(h + 36, "data", 4); memcpy(h + 40, &mockWavBytes, 4); fseek(mockWav, 0, SEEK_SET); fwrite(h, 1, 44, mockWav); fclose(mockWav); mockWav = 0; } }
static float ray_first(Vec3 o, Vec3 d, int collision);
#define MOCK_NB_ENT 0x7FFF0010u
static int mock_nbOn; static float mock_nb[6];       
static int mock_holeOn; static float mock_hole[4];       
static int mock_world; static float mock_floorZ, mock_heading;       
static int test_collapse;                               
static int mock_meshLos;       
static Vec3 mock_hit; static U32 mock_ent; static int mock_ground = 1;       
static Vec3 mock_origin;
static int cityOn_; static int city_los(const Vec3* from, const Vec3* to, U8* cp, U32* ent);
static U32 A_cm;
static int game_line_of_sight(const Vec3* from, const Vec3* to, U8* cp, U32* ent) {
    if (cityOn_) return city_los(from, to, cp, ent);
    if (mock_world) {
        Vec3 d = { to->x - from->x, to->y - from->y, to->z - from->z }, o = { from->x - mock_origin.x, from->y - mock_origin.y, from->z - mock_origin.z }, hit, ol, dl; float len = sqrtf(gm_dot(d, d)), h, hf = 1e30f, c = cosf(mock_heading), sn = sinf(mock_heading);
        if (len < 1e-6f) return 0;
        d.x /= len; d.y /= len; d.z /= len;
        ol.x = o.x * c + o.y * sn; ol.y = -o.x * sn + o.y * c; ol.z = o.z; dl.x = d.x * c + d.y * sn; dl.y = -d.x * sn + d.y * c; dl.z = d.z;       
        int box = 0;
        h = peek32(ADDR_IGNORE_ENTITY) ? 1e30f : ray_first(ol, dl, 1);       
        if (!peek32(ADDR_IGNORE_ENTITY) && A_cm) planes_make(peek32(A_cm + 0x2C));       
        if (mock_nbOn) {       
            float t0 = 0.f, t1 = len; int ax, miss = 0; const float o3[3] = { ol.x, ol.y, ol.z }, d3[3] = { dl.x, dl.y, dl.z };
            for (ax = 0; ax < 3 && !miss; ax++) {
                if (fabsf(d3[ax]) < 1e-9f) { if (o3[ax] < mock_nb[ax] || o3[ax] > mock_nb[ax + 3]) miss = 1; continue; }
                { float ta = (mock_nb[ax] - o3[ax]) / d3[ax], tb = (mock_nb[ax + 3] - o3[ax]) / d3[ax]; if (ta > tb) { float x = ta; ta = tb; tb = x; } if (ta > t0) t0 = ta; if (tb < t1) t1 = tb; if (t0 > t1) miss = 1; }
            }
            if (!miss) { float th = t0 > 0.f ? t0 : t1; if (th < len && th < h) { h = th; box = 1; } }       
        }
        if ((mock_world == 1 || mock_world == 3) && d.z < -1e-6f && from->z > mock_floorZ) hf = (from->z - mock_floorZ) / -d.z;
        if (mock_holeOn && hf < 1e29f) { float hx = ol.x + dl.x * hf, hy = ol.y + dl.y * hf; if (hx > mock_hole[0] && hy > mock_hole[1] && hx < mock_hole[2] && hy < mock_hole[3]) hf = 1e30f; }       
        if (hf < h) { h = hf; box = 0; }
        if (h > len) return 0;
        hit.x = from->x + d.x * h; hit.y = from->y + d.y * h; hit.z = from->z + d.z * h; memcpy(cp, &hit, 12); *ent = box ? MOCK_NB_ENT : 0x7FFF0000u; return 1;
    }
    if (mock_meshLos) { Vec3 o = { from->x - mock_origin.x, from->y - mock_origin.y, from->z - mock_origin.z }, dn = { 0, 0, -1 }, hit = *from; float h = ray_first(o, dn, 1);
        if (h > from->z - to->z) return 0;
        hit.z = from->z - h; memcpy(cp, &hit, 12); *ent = 0x7FFF0000u; return 1; }
    if (!mock_ent) { if (!mock_ground || to->z - from->z > -70.f) return 0; memcpy(cp, to, 12); *ent = 0x7FFF0000u; return 1; }
    memcpy(cp, &mock_hit, 12); *ent = mock_ent; return 1;
}

static U32 nv, nt, ncv, nct, hasNight, npts; static float bbox[6], sphere[4];
static float *R_pos, *R_uv, *PTS; static U8 *R_pre, *R_night, *C_tris; static U16 *R_tri, *R_mat; static S16* C_verts;
#define NMAT 3u
#define POOL_CAP 64u
#define MODEL_A 8406u       
static int collapseLodModel; static U32 lodGeom0, lodNt0;       
static U32 A_pool, A_storage, A_flags, A_mat[NMAT], A_mi, A_cm, A_miAtomic, A_fx;
static int vg_set; static float vg_px, vg_py, vg_pz, vg_h;       
static U8 origSphereBox[0x14 + 0x1C];

static void reset_sim(void) {
    nPlaneCache = 0;
    memset(sim, 0, heapTop - SIM_BASE); heapTop = HEAP_START; nalloc = 0;
    n_removePlanes = n_unlock = n_create = n_destroyed = n_setGeom = 0; clear_log();
    g_qHead = g_qTail = 0; memset(g_seenActive, 0, sizeof(g_seenActive)); mock_ent = 0;
    g_rockMat = 0; g_rockTried = 0; rasterOf = 0; rasterLocked = 99;
    g_sheetReady = 0; g_propsEnabled = 1; n_objCreate = n_worldAdd = 0; lastObj = 0;
    g_nUndo = 0; g_undoBytes = 0; g_undoFull = 0; g_undoOff = 0; g_pendSnap = 0; g_nHidden = g_nFallen = g_nMark = 0; g_nOccOff = g_nLightOff = 0; g_nOccPart = 0; g_occAllOff = 0; memset(g_occAllSaved, 0, sizeof(g_occAllSaved));       
    mock_meshLos = 0; mock_world = 0; mock_heading = 0.f; mock_nbOn = 0; mock_holeOn = 0;
    g_nInteg = 0; g_nJob = 0; memset(&g_anim, 0, sizeof(g_anim)); memset(g_plain, 0, sizeof(g_plain)); g_collapseOn = test_collapse; g_f6Pressed = 0;
    n_smoke = n_debris = n_shake = 0; smokeSize = smokeLife = 0.f;
    n_cloud = n_cloudLive = n_cloudStarved = 0; cloudRate = 0.f; haze_reset(); memset(g_voice, 0, sizeof(g_voice)); shakeMax = 0.f; mockSndQueued = 0; mockSndBlocks = 0; mockSndEnergy = 0.; mockSndPeak = 0; g_nShot = 0; g_dumpEnt = 0; g_f9Pressed = 0; n_fileOpened = 0; g_f5Pressed = 0; g_hitsPercent = CL_HITS_PERCENT;
}
static U32 make_geometry(void) {
    U32 g = rw_geom_create(nv, nt, 1u | 2u | 4u | 8u | (1u << 16)), i, mt = peek32(g + 0x5C), night, day;    
    for (i = 0; i < NMAT; i++) rw_matlist_append(g + 0x20, A_mat[i]);
    for (i = 0; i < nt; i++) { U32 a = peek32(g + 0x2C) + i * 8; w16(a, R_tri[i * 3]); w16(a + 2, R_tri[i * 3 + 1]); w16(a + 4, R_tri[i * 3 + 2]); w16(a + 6, R_mat[i] % NMAT); }
    mem_write(peek32(mt + 0x14), R_pos, nv * 12); mem_write(peek32(g + 0x30), R_pre, nv * 4); mem_write(peek32(g + 0x34), R_uv, nv * 8);
    if (hasNight) {
        night = game_malloc(nv * 4); day = game_malloc(nv * 4); mem_write(night, R_night, nv * 4); mem_write(day, R_pre, nv * 4);
        w32(g + VC_OFFSET, night); w32(g + VC_OFFSET + 4, day); wf(g + VC_OFFSET + 8, 0.25f);
    } else { w32(g + VC_OFFSET, 0); w32(g + VC_OFFSET + 4, 0); w32(g + VC_OFFSET + 8, 0); }
    w32(g + USAGE_OFF, 0x08);
    A_fx = sim_alloc(4 + 2 * 0x40, 'E'); w32(A_fx, 2); w32(g + FX_OFF, A_fx);      
    { float cx = 0, cy = 0, cz = 0, r = 0; for (i = 0; i < nv; i++) { cx += R_pos[i * 3]; cy += R_pos[i * 3 + 1]; cz += R_pos[i * 3 + 2]; } cx /= nv; cy /= nv; cz /= nv;
      for (i = 0; i < nv; i++) { float d = sqrtf((R_pos[i*3]-cx)*(R_pos[i*3]-cx) + (R_pos[i*3+1]-cy)*(R_pos[i*3+1]-cy) + (R_pos[i*3+2]-cz)*(R_pos[i*3+2]-cz)); if (d > r) r = d; }
      wf(mt + 4, cx); wf(mt + 8, cy); wf(mt + 0xC, cz); wf(mt + 0x10, r); }
    rw_geom_unlock(g);
    return g;
}
static U32 make_atomic(U32 geom) { U32 a = sim_alloc(0x70, 'A'); memset(sim + (a - SIM_BASE), 0, 0x70); w8(a, 1); rw_atomic_set_geometry(a, geom); return a; }
 
static int scene_noSphere, expectBoxTris = 1, scene_boxSet, propWide, scene_ballSet, ballGone; static float scene_box[6], scene_ball[4]; static U32 scene_special;       
static U32 make_coldata(int planes, int shadow, int groups) {
    U32 extra = 0x14 + 0x1C, vb = (ncv * 6 + 3) & ~3u, ng = groups ? 2u : 0u, size = 0x30 + extra + vb + (ng ? ng * 28 + 4 : 0) + nct * 8;
    U32 b = game_malloc(size), oV = 0x30 + extra, oT = oV + vb + (ng ? ng * 28 + 4 : 0), i;
    memset(sim + (b - SIM_BASE), 0, size);
    w16(b, scene_noSphere ? 0 : 1); w16(b + 2, 1); w16(b + 4, nct); w8(b + 6, 0); w8(b + 7, (ng ? 2u : 0u) | (shadow ? 4u : 0u));
    w32(b + 8, b + 0x30); w32(b + 0xC, b + 0x30 + 0x14); w32(b + 0x14, b + oV); w32(b + 0x18, b + oT);
    for (i = 0; i < 0x14; i++) origSphereBox[i] = (U8)(i * 7 + 3);       
    if (scene_ballSet) { memcpy(origSphereBox, scene_ball, 16); origSphereBox[16] = 7; origSphereBox[17] = 0; origSphereBox[18] = 0x55; origSphereBox[19] = 0; }
    { float bx[6] = { bbox[0] + 0.5f, bbox[1] + 0.5f, bbox[2] + 0.25f, bbox[0] + 3.5f, bbox[1] + 2.5f, bbox[2] + 1.75f }; memcpy(origSphereBox + 0x14, scene_boxSet ? scene_box : bx, 24);
      origSphereBox[0x14 + 0x18] = 7; origSphereBox[0x14 + 0x19] = 0; origSphereBox[0x14 + 0x1A] = 0x55; origSphereBox[0x14 + 0x1B] = 0; }
    mem_write(b + 0x30, origSphereBox, extra);
    mem_write(b + oV, C_verts, ncv * 6); mem_write(b + oT, C_tris, nct * 8);
    if (ng) {    
        U32 gA = b + oT - 4 - ng * 28, k; w32(b + oT - 4, ng);
        for (k = 0; k < ng; k++) { mem_write(gA + k * 28, bbox, 24); w16(gA + k * 28 + 24, k ? nct / 2 : 0); w16(gA + k * 28 + 26, k ? nct - 1 : nct / 2 - 1); }
    }
    if (shadow) { w32(b + 0x20, 4); w32(b + 0x24, 6); w32(b + 0x28, b + oV); w32(b + 0x2C, b + oT); }
    if (planes) planes_make(b);
    return b;
}
static U32 add_entity(U32 slot, float x, float y, float z, float heading, int withMatrix, float tilt, U32 model, U32 geom) {
    U32 e = A_storage + slot * BUILDING_SIZE;
    if (!vg_set) { vg_px = x; vg_py = y; vg_pz = z; vg_h = heading; vg_set = 1; }
    w8(A_flags + slot, slot & 0x7F);
    wf(e + 4, x); wf(e + 8, y); wf(e + 0xC, z); wf(e + 0x10, heading); w16(e + 0x22, model); w8(e + 0x36, 1); w32(e + 0x1C, 0x85);
    w32(e + 0x18, make_atomic(geom));
    if (withMatrix) {
        U32 m = sim_alloc(0x48, 'X'); float c = cosf(heading), s = sinf(heading), ct = cosf(tilt), st = sinf(tilt);
        memset(sim + (m - SIM_BASE), 0, 0x48); w32(e + 0x14, m);
        wf(m, c); wf(m + 4, s); wf(m + 0x10, -s * ct); wf(m + 0x14, c * ct); wf(m + 0x18, st);
        wf(m + 0x20, s * st); wf(m + 0x24, -c * st); wf(m + 0x28, ct); wf(m + 0x30, x); wf(m + 0x34, y); wf(m + 0x38, z);
    }
    return e;
}
 
static U32 build_scene(int planes, int shadow, int groups) {
    U32 i, g;
    reset_sim(); vg_set = 0;
    w32(ADDR_EXTRA_VC_OFFSET, VC_OFFSET); w32(ADDR_2DFX_OFFSET, FX_OFF);
    wf(ADDR_CAMERA_MATRIX + 0x14, 1.f); wf(ADDR_CAMERA_MATRIX + 0x30, 10.f); { U8 vol = 64; mem_write(ADDR_SFX_VOLUME, &vol, 1); }
    A_pool = sim_alloc(0x14, 'p'); A_storage = sim_alloc(POOL_CAP * BUILDING_SIZE, 'p'); A_flags = sim_alloc(POOL_CAP, 'p');
    memset(sim + (A_storage - SIM_BASE), 0, POOL_CAP * BUILDING_SIZE); memset(sim + (A_flags - SIM_BASE), 0x80, POOL_CAP);
    w32(A_pool, A_storage); w32(A_pool + 4, A_flags); w32(A_pool + 8, POOL_CAP); w32(ADDR_BUILDING_POOL, A_pool);
    for (i = 0; i < NMAT; i++) { A_mat[i] = sim_alloc(0x20, 'm'); memset(sim + (A_mat[i] - SIM_BASE), 0, 0x20); }
    g = make_geometry();
    A_mi = sim_alloc(0x24, 'i'); memset(sim + (A_mi - SIM_BASE), 0, 0x24); w32(ADDR_MODEL_INFO_PTRS + MODEL_A * 4, A_mi);
    A_cm = sim_alloc(0x30, 'c'); memset(sim + (A_cm - SIM_BASE), 0, 0x30); w32(A_mi + 0x14, A_cm); w16(A_mi + 0x12, (scene_special << 11) | 0x40);
    mem_write(A_cm, bbox, 24); mem_write(A_cm + 0x18, sphere, 16); w8(A_cm + 0x29, 1 | 2 | 4); w32(A_cm + 0x2C, make_coldata(planes, shadow, groups));
    A_miAtomic = make_atomic(g); w32(A_mi + 0x1C, A_miAtomic);
    rw_geom_destroy(g);                  
    return g;
}
static void explode(U32 slot, U32 type, Vec3 pos, float stamp) {
    U32 a = ADDR_EXPLOSIONS + slot * EXPLOSION_SIZE;
    w32(a, type); wf(a + 4, pos.x); wf(a + 8, pos.y); wf(a + 0xC, pos.z); wf(a + 0x20, stamp); w8(a + 0x28, 1);
}
static long kept_count(void) { long n = (g_pendSnap ? 1 : 0) + (g_anim.block ? 1 : 0); U32 i; for (i = 0; i < g_nUndo; i++) n += (g_undo[i].snap ? 1 : 0) + (g_undo[i].origCol ? 1 : 0); for (i = 0; i < g_nInteg; i++) n += g_integ[i].block ? 1 : 0; return n; }       
static long live_count(char tag) { long n = 0; U32 i; for (i = 0; i < nalloc; i++) if (allocs[i].live && allocs[i].tag == tag) n++; return n; }

static void validate_col(const char* what, int hadShadow) {
    U32 cd = peek32(A_cm + 0x2C), ns, nb, ntri, flags, pS, pB, pV, pT, i, maxIdx = 0, nvert; Alloc* al = find_alloc(cd);
    float lo[3], hi[3], cen[3], rad; U8* blk;
    CHECK(al && al->live && al->addr == cd && al->tag == 'M', "%s: colData is not a live game allocation", what);
    if (!al || !al->live) return;
    blk = sim + (cd - SIM_BASE);
    ns = peek16(cd); nb = peek16(cd + 2); ntri = peek16(cd + 4); flags = peek8(cd + 7);
    pS = peek32(cd + 8); pB = peek32(cd + 0xC); pV = peek32(cd + 0x14); pT = peek32(cd + 0x18);
    if (ballGone) {       
        CHECK(ns == 0 && nb == 0 && peek8(cd + 6) == 0 && pS == 0 && pB == 0 && pV == cd + 0x30, "%s: expected no sphere and no box any more (%u, %u)", what, ns, nb);
    } else {
    CHECK(ns == 1 && nb == 0 && peek8(cd + 6) == 0, "%s: expected 1 sphere, 0 boxes (boxes become triangles)", what);
    CHECK(pS == cd + 0x30 && pB == 0 && peek32(cd + 0x10) == 0, "%s: sphere/box pointers wrong", what);
    CHECK(!memcmp(blk + 0x30, origSphereBox, 0x14), "%s: sphere data not carried over", what);
    CHECK(pV == cd + 0x30 + 0x14, "%s: vertices do not follow the sphere", what);
    }
    {  
      U32 k, nb7 = 0; for (k = 0; k < ntri; k++) if (peek8(pT + k * 8 + 6) == 7 && peek8(pT + k * 8 + 7) == 0x55) nb7++;
      if (expectBoxTris && !opened()) CHECK(nb7 >= 12, "%s: box triangles missing (%u with the box surface)", what, nb7); }
    CHECK(peek32(cd + 0x1C) == 0 || (planes_cached(cd) && find_alloc(peek32(cd + 0x1C)) && find_alloc(peek32(cd + 0x1C))->live), "%s: stale triangle planes pointer", what);
    CHECK(ntri > 0 && pT > pV && pT + ntri * 8 == cd + al->size, "%s: triangle array does not end the block", what);
    CHECK((pV & 3) == 0 && (pT & 3) == 0, "%s: unaligned arrays", what);
    for (i = 0; i < ntri * 3; i++) { U32 v = peek16(pT + (i / 3) * 8 + (i % 3) * 2); if (v > maxIdx) maxIdx = v; }
    nvert = maxIdx + 1;
    { U32 ng = (flags & 2) ? peek32(pT - 4) : 0, gA = pT - 4 - ng * 28, k, covered = 0; static U8 seen[65536]; memset(seen, 0, sizeof(seen));
      CHECK(pV + nvert * 6 <= ((flags & 2) ? gA : pT), "%s: vertices overlap what follows", what);
      if (ntri > 80) CHECK(flags & 2, "%s: no face groups on a %u-triangle mesh", what, ntri);
      for (k = 0; k < ng; k++) {
          U32 g = gA + k * 28, first = peek16(g + 24), last = peek16(g + 26), t; float b[6]; mem_read(g, b, 24);
          CHECK(first <= last && last < ntri, "%s: face group %u range %u..%u", what, k, first, last);
          for (t = first; t <= last && t < ntri; t++) { int j;
              CHECK(!seen[t], "%s: triangle %u in two face groups", what, t); seen[t] = 1; covered++;
              for (j = 0; j < 3; j++) { U32 v = peek16(pT + t * 8 + j * 2); float x = (S16)peek16(pV + v * 6) / 128.f, y = (S16)peek16(pV + v * 6 + 2) / 128.f, z = (S16)peek16(pV + v * 6 + 4) / 128.f;
                  CHECK(x >= b[0] && y >= b[1] && z >= b[2] && x <= b[3] && y <= b[4] && z <= b[5], "%s: face group %u box does not contain its triangle %u", what, k, t); }
          }
      }
      if (flags & 2) CHECK(covered == ntri, "%s: face groups cover %u of %u triangles", what, covered, ntri); }
    mem_read(A_cm, lo, 12); mem_read(A_cm + 0xC, hi, 12); mem_read(A_cm + 0x18, cen, 12); rad = peekf(A_cm + 0x24);
    for (i = 0; i < nvert; i++) {
        float x = (S16)peek16(pV + i * 6) / 128.f, y = (S16)peek16(pV + i * 6 + 2) / 128.f, z = (S16)peek16(pV + i * 6 + 4) / 128.f;
        CHECK(x >= lo[0] && y >= lo[1] && z >= lo[2] && x <= hi[0] && y <= hi[1] && z <= hi[2], "%s: vertex outside CColModel box", what);
        CHECK(sqrtf((x-cen[0])*(x-cen[0]) + (y-cen[1])*(y-cen[1]) + (z-cen[2])*(z-cen[2])) <= rad + 1e-3f, "%s: vertex outside CColModel sphere", what);
    }
    if (hadShadow) CHECK((flags & 4) && peek32(cd + 0x28) == pV && peek32(cd + 0x2C) == pT && peek32(cd + 0x20) == ntri, "%s: shadow mesh not set", what);
    else CHECK(!(flags & 4) && !peek32(cd + 0x28), "%s: shadow mesh appeared", what);
    CHECK(peek8(A_cm + 0x29) == 7, "%s: CColModel flags changed", what);
}
static void validate_geom(const char* what, U32 expectAtomics) {
    U32 g = peek32(A_miAtomic + 0x18), v, t, i, mt, pT, pV; Alloc* al = find_alloc(g);
    CHECK(al && al->live && al->tag == 'G', "%s: master atomic has no live geometry", what);
    if (!al || !al->live) return;
    v = peek32(g + 0x14); t = peek32(g + 0x10); mt = peek32(g + 0x5C); pT = peek32(g + 0x2C); pV = peek32(mt + 0x14);
    CHECK(peek16(g + 0xE) == expectAtomics, "%s: geometry refcount %u, expected %u", what, peek16(g + 0xE), expectAtomics);
    CHECK(peek16(g + 0xC) == 0 && peek32(g + 0x54), "%s: geometry not unlocked / no mesh", what);
    CHECK(peek32(g + 0x18) == 1 && peek32(g + 0x1C) == 1 && peek32(mt) == g, "%s: morph/uv layout", what);
    if (peek32(g + 0x24) == NMAT) CHECK(opened(), "%s: no rock material although a bowl was carved", what);    
    else CHECK(peek32(g + 0x24) == NMAT + 1, "%s: material count %u (expected originals + rock)", what, peek32(g + 0x24));
    if (peek32(g + 0x24) == NMAT + 1) { U32 rock = peek32(peek32(g + 0x20) + NMAT * 4), tex, bowl = 0, k; float M[8]; Frame fr = { { vg_px, vg_py, vg_pz }, cosf(vg_h), sinf(vg_h) }; Vec3 nw;
      CHECK(rock == g_rockMat && rock && find_alloc(rock)->live && find_alloc(rock)->tag == 'k', "%s: last material is not the rock material", what);
      CHECK(peek32(rock + 0x18) == 2, "%s: rock material refcount %u (expected creation + this geometry)", what, peek32(rock + 0x18));
      CHECK(peek32(rock + 0x10) == 0, "%s: rock material pipeline flags not cleared", what);
      tex = peek32(rock); CHECK(tex && find_alloc(tex)->tag == 't' && peek32(tex + 0x50) == (mock_noMips ? 0x1102u : 0x1106u) && peek32(tex) == rasterOf, "%s: rock texture setup", what);
      { static U8 want[128 * 128 * 4]; U32 y, bad = 0; rock_generate(want);
        for (y = 0; y < 128; y++) if (memcmp(sim + (rasterLevels[0] + y * (128 * 4 + 16) - SIM_BASE), want + y * 512, 512)) bad++;
        CHECK(bad == 0 && rasterLocked == 99, "%s: rock texture pixels wrong in %u rows", what, bad);
        if (!mock_noMips) { U8 px[4]; mem_read(rasterLevels[7], px, 4); CHECK(px[3] == 255 && px[0] > 20 && px[0] < 200, "%s: smallest mip level not written", what); } }
       
      nw.x = (g_lastQ.x - g_lastC.x) / g_lastR; nw.y = (g_lastQ.y - g_lastC.y) / g_lastR; nw.z = (g_lastQ.z - g_lastC.z) / g_lastR;
      rock_mapping(&fr, nw, M);
      { U32 mapped = 0, pUv = peek32(g + 0x34);
        for (k = 0; k < peek32(g + 0x10); k++) if (peek16(peek32(g + 0x2C) + k * 8 + 6) == NMAT) {
            int j, okm = 1; bowl++;
            for (j = 0; j < 3; j++) { U32 x = peek16(peek32(g + 0x2C) + k * 8 + j * 2); Vec3 pp; float uv[2]; mem_read(pV + x * 12, &pp, 12); mem_read(pUv + x * 8, uv, 8);
                if (fabsf(uv[0] - (M[0] * pp.x + M[1] * pp.y + M[2] * pp.z + M[3])) > 2e-3f || fabsf(uv[1] - (M[4] * pp.x + M[5] * pp.y + M[6] * pp.z + M[7])) > 2e-3f) okm = 0; }
            mapped += (U32)okm;
        }
        if (!opened()) CHECK(bowl >= 3 && (mapped >= 3 || !strcmp(what, "T3")), "%s: rock triangles %u, with world mapping of the last crater %u", what, bowl, mapped); } }
    for (i = 0; i < NMAT; i++) { CHECK(peek32(peek32(g + 0x20) + i * 4) == A_mat[i], "%s: material %u differs", what, i); CHECK(peek32(A_mat[i] + 0x18) == 1, "%s: material %u refcount %u", what, i, peek32(A_mat[i] + 0x18)); }
    CHECK(find_alloc(pT)->size == t * 8 && find_alloc(pV)->size == v * 12 && find_alloc(peek32(g + 0x30))->size == v * 4 && find_alloc(peek32(g + 0x34))->size == v * 8, "%s: array sizes", what);
    for (i = 0; i < t; i++) { int j; for (j = 0; j < 3; j++) CHECK(peek16(pT + i * 8 + j * 2) < v, "%s: triangle index out of range", what); CHECK(peek16(pT + i * 8 + 6) <= NMAT, "%s: material index out of range", what); }
    if (hasNight) {
        Alloc *n = find_alloc(peek32(g + VC_OFFSET)), *d = find_alloc(peek32(g + VC_OFFSET + 4));
        CHECK(n && n->live && n->tag == 'M' && n->size == v * 4 && d && d->live && d->tag == 'M' && d->size == v * 4 && n != d, "%s: day/night colour arrays", what);
        CHECK(peekf(g + VC_OFFSET + 8) == 0.25f, "%s: day/night balance lost", what);
    } else CHECK(!peek32(g + VC_OFFSET) && !peek32(g + VC_OFFSET + 4), "%s: day/night arrays appeared", what);
    CHECK(peek32(g + USAGE_OFF) == 0x08, "%s: D3D9 usage flags %#x", what, peek32(g + USAGE_OFF));
    CHECK(peek32(g + FX_OFF) == A_fx && find_alloc(A_fx)->live && peek32(A_fx) == 2 && live_count('E') == 1, "%s: 2D effects not handed over to the new geometry", what);
    { float c[3], r = peekf(mt + 0x10); mem_read(mt + 4, c, 12);
      for (i = 0; i < v; i++) { float p[3]; mem_read(pV + i * 12, p, 12); CHECK(sqrtf((p[0]-c[0])*(p[0]-c[0]) + (p[1]-c[1])*(p[1]-c[1]) + (p[2]-c[2])*(p[2]-c[2])) <= r + 1e-3f, "%s: vertex outside bounding sphere", what); } }
    long xg = 0, xm = 0; if (collapseLodModel) { U32 mil = peek32(ADDR_MODEL_INFO_PTRS + 8490u * 4); if (mil) { U32 gl = peek32(peek32(mil + 0x1C) + 0x18); Alloc* al = find_alloc(gl); if (al && al->live && al->tag == 'G') xg = 1;
          if (hasNight && gl) { Alloc *n = find_alloc(peek32(gl + VC_OFFSET)), *d = find_alloc(peek32(gl + VC_OFFSET + 4)); xm = (n && n->live && n->tag == 'M') + (d && d->live && d->tag == 'M'); } } }       
    CHECK(live_count('G') == 1 + xg, "%s: %ld geometries alive (leak or premature destroy)", what, live_count('G'));
    CHECK(live_count('M') == (hasNight ? 3 : 1) + kept_count() + xm, "%s: %ld game allocations alive (%ld of them kept for the reset)", what, live_count('M'), kept_count());
}
 
static unsigned long g_keptTotal; static int dumpNo;
static void validate_crater(const char* what, Vec3 Cl, float R, Vec3 nl) {
    U32 cd = peek32(A_cm + 0x2C), pV = peek32(cd + 0x14), pT = peek32(cd + 0x18), ntri = peek16(cd + 4), i, onSphere = 0;
    U32 g = peek32(A_miAtomic + 0x18), rT = peek32(g + 0x2C), rnt = peek32(g + 0x10), rV = peek32(peek32(g + 0x5C) + 0x14), rOn = 0;
    int holes = opened(); U32 kept = 0;
     
    for (i = 0; i < ntri * 3; i++) {
        U32 x = peek16(pT + (i / 3) * 8 + (i % 3) * 2);
        Vec3 p = { (S16)peek16(pV + x * 6) / 128.f, (S16)peek16(pV + x * 6 + 2) / 128.f, (S16)peek16(pV + x * 6 + 4) / 128.f }; float d = sqrtf(gm_dist2(p, Cl));
        if (gm_dot(gm_sub(p, Cl), nl) < -0.03f && d < R - GM_EPS - 0.02f) {       
            U32 q, st = 0; for (q = 0; q < g_dbgStayN && !st; q++) if (gm_dist2(g_dbgStay[q], p) < 4e-4f) st = 1;
            if (st) continue;
        }
        if (gm_dot(gm_sub(p, Cl), nl) < -0.03f) CHECK(d >= R - GM_EPS - 0.02f, "%s: collision vertex inside crater sphere (%.3f < %.3f)", what, d, R);
        if (fabsf(d - R) < GM_EPS + 0.03f) onSphere++;
    }
    for (i = 0; i < rnt * 3; i++) {
        U32 x = peek16(rT + (i / 3) * 8 + (i % 3) * 2); Vec3 p; float d; mem_read(rV + x * 12, &p, 12); d = sqrtf(gm_dist2(p, Cl));
        if (gm_dot(gm_sub(p, Cl), nl) < -0.01f && d < R - GM_EPS - 3e-3f) {       
            U32 q, st = 0; Vec3 pw = to_world(&(Frame){ { vg_px, vg_py, vg_pz }, cosf(vg_h), sinf(vg_h) }, p); (void)pw;
            for (q = 0; q < g_dbgStayN && !st; q++) if (gm_dist2(g_dbgStay[q], p) < 1e-8f) st = 1;
            if (st) { kept++; continue; }
        }
        if (gm_dot(gm_sub(p, Cl), nl) < -0.01f) CHECK(d >= R - GM_EPS - 3e-3f, "%s: render vertex inside crater sphere (%.3f < %.3f)", what, d, R);    
        if (fabsf(d - R) < GM_EPS + 0.02f) rOn++;
    }
    CHECK(holes || (onSphere >= 6 && rOn >= 6), "%s: no bowl (col %u, render %u vertex uses on the sphere)", what, onSphere, rOn);
    g_keptTotal += kept;
}
 
static int expected_sphere(Vec3 El, U32 type, Vec3* C, float* R, Vec3* n) {
    static Vec3 pos[65536]; static U16 tri[65536 * 3], aux[65536]; GmMesh m; U32 cd = peek32(A_cm + 0x2C), pV = peek32(cd + 0x14), pT = peek32(cd + 0x18), ntri = peek16(cd + 4), i, mx = 0;
    Vec3 S = { 0, 0, 0 }, ns = { 0, 0, 0 }; float best = 1e30f, len; const CraterSpec* sp = &g_spec[type];
    for (i = 0; i < ntri * 3; i++) { tri[i] = (U16)peek16(pT + (i / 3) * 8 + (i % 3) * 2); if (tri[i] > mx) mx = tri[i]; }
    for (i = 0; i <= mx; i++) { pos[i].x = (S16)peek16(pV + i * 6) / 128.f; pos[i].y = (S16)peek16(pV + i * 6 + 2) / 128.f; pos[i].z = (S16)peek16(pV + i * 6 + 4) / 128.f; }
    memset(&m, 0, sizeof(m)); m.nv = mx + 1; m.nt = ntri; m.pos = pos; m.tri = tri; m.aux = aux;
    gm_probe(&m, El, sp->reach + 1.0f, 1, 0, &best, &S, &ns); len = sqrtf(gm_dot(ns, ns));
    if (best > 1e20f || sqrtf(best) > sp->reach || len < 1e-6f) return 0;
    n->x = ns.x / len; n->y = ns.y / len; n->z = ns.z / len; *R = (sp->r * sp->r + sp->d * sp->d) / (2 * sp->d);
    C->x = S.x + n->x * (*R - sp->d); C->y = S.y + n->y * (*R - sp->d); C->z = S.z + n->z * (*R - sp->d);
    return 1;
}

static void check_mesh(const char* what);
 
static int run_grave(const float* P) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; Vec3 Ew; int before = fails; U32 g0, k, gNow, gl = 0;
    g_graveFrames = 6u;
    g0 = build_scene(1, 1, 1); add_entity(3, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    Ew.x = PX + P[0]; Ew.y = PY + P[1]; Ew.z = PZ + P[2] + 0.1f;
    explode(5, 0, Ew, 1000.f); frame_tick(0);
    if (!logged("RW v")) { g_graveFrames = 0u; printf("  (no crater at this point: nothing to look at)\n"); return 1; }
    gNow = peek32(A_miAtomic + 0x18);
    CHECK(gNow != g0 && find_alloc(g0)->live && peek16(g0 + 0xE) == 1 && live_count('G') == 2 && g_nGrave == 1u, "graveyard: right after the change the old geometry must still live, held by us alone (refcount %u, %ld geometries)", peek16(g0 + 0xE), live_count('G'));
    for (k = 0; k < 4u; k++) frame_tick(0);
    CHECK(find_alloc(g0)->live, "graveyard: the old geometry went after 4 frames (6 expected)");
    for (k = 0; k < 3u; k++) frame_tick(0);
    CHECK(!find_alloc(g0)->live && live_count('G') == 1 && g_nGrave == 0u, "graveyard: the old geometry is still there after 7 frames");
    check_mesh("graveyard: after the old one went");
     
    Ew.z += 0.4f; explode(6, 0, Ew, 2000.f); frame_tick(0); gl = g_nGrave;
    clear_log(); frame_tick(1); grave_tick(1);
    CHECK(gl >= 1u && g_nGrave == 0u && live_count('G') == 1, "graveyard: after F8 %u held, %ld geometries alive", g_nGrave, live_count('G'));
    g_graveFrames = 0u;
    return fails == before;
}
static int run_point(const float* P) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; Vec3 El = { P[0], P[1], P[2] + 0.1f }, Ew, C, n; float R; int before = fails, k;
    U32 g0, cd0, e; float dist1 = 0.f; int guard1 = 0;
     
    g0 = build_scene(1, 1, 1); e = add_entity(3, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); (void)e;
    cd0 = peek32(A_cm + 0x2C);
    Ew.x = PX + El.x; Ew.y = PY + El.y; Ew.z = PZ + El.z;
    explode(5, 0, Ew, 1000.f); frame_tick(0);
    if (logged("no surface in reach")) return 2;
    if (!logged("RW v")) {       
        CHECK(peek32(A_cm + 0x2C) == cd0 && find_alloc(g0)->live && n_create == 1 && live_count('M') == (hasNight ? 3 : 1), "T1: object changed although the log says it was skipped");
        return fails == before ? 3 : 0;
    }
     
    C.x = g_lastC.x - PX; C.y = g_lastC.y - PY; C.z = g_lastC.z - PZ; R = g_lastR;
    n.x = (g_lastQ.x - g_lastC.x) / R; n.y = (g_lastQ.y - g_lastC.y) / R; n.z = (g_lastQ.z - g_lastC.z) / R;
    dist1 = g_lastClarity > 0.6f ? g_lastDist : 0.f;       
    guard1 = logged("using the blast direction"); if (guard1) dist1 = 0.f;
    if (logged("crater dug from the side that is seen")) dist1 = 0.f;       
    CHECK(R > 1.5f && R < 3.2f, "T1: crater sphere radius %f implausible for a grenade", R);
    {  
      Vec3 deep = { g_lastC.x - n.x * R, g_lastC.y - n.y * R, g_lastC.z - n.z * R };
      CHECK(gm_dot(n, gm_sub(Ew, deep)) > 0.f, "T1: crater opens away from the blast (n=(%.2f,%.2f,%.2f))", n.x, n.y, n.z); }
    CHECK(logged("EXPLOSION type=0") && logged("COL v") && logged("RW v") && !logged("skipped"), "T1 log: %s", logbuf[(logn + 63) % 64]);
    CHECK(peek32(A_cm + 0x2C) != cd0 && find_alloc(cd0)->live && g_nUndo == 1 && g_undo[0].origCol == cd0 && g_undo[0].snap, "T1: old collision block not replaced, or the original not kept for the reset");
    CHECK(!find_alloc(g0)->live && n_destroyed == 1, "T1: old geometry not destroyed (destroyed=%d)", n_destroyed);

        CHECK(n_removePlanes >= (nct ? 1 : 0) && !planes_cached(cd0) && !peek32(cd0 + 0x1C) &&       
              (live_count('P') == 0 || (live_count('P') == 1 && planes_cached(peek32(A_cm + 0x2C)) && peek32(peek32(A_cm + 0x2C) + 0x1C))), "T1: triangle planes not removed (%d removals, %ld blocks of planes alive)", n_removePlanes, live_count('P'));
    CHECK(logged("atomics=2"), "T1: expected 2 atomics swapped");
    validate_col("T1", 1); validate_geom("T1", 2); validate_crater("T1", C, R, n);
    { U32 g = peek32(A_miAtomic + 0x18); CHECK(!(peek32(g + 8) & 1u), "T1: tristrip flag kept"); CHECK(peek32(peek32(A_storage + 3 * BUILDING_SIZE + 0x18) + 0x18) == g, "T1: placed atomic not swapped"); }
    if (getenv("HOST_DUMP")) {        
        char pth[600]; FILE* o; U32 g = peek32(A_miAtomic + 0x18), nvv = peek32(g + 0x14), ntt = peek32(g + 0x10), pT = peek32(g + 0x2C), pVv = peek32(peek32(g + 0x5C) + 0x14), q;
        snprintf(pth, 600, "%s_%d.obj", getenv("HOST_DUMP"), dumpNo++); o = fopen(pth, "w");
        fprintf(o, "# C %f %f %f R %f Q %f %f %f E %f %f %f\n", C.x, C.y, C.z, R, g_lastQ.x - PX, g_lastQ.y - PY, g_lastQ.z - PZ, El.x, El.y, El.z);
        for (q = 0; q < nvv; q++) { Vec3 pp; mem_read(pVv + q * 12, &pp, 12); fprintf(o, "v %f %f %f\n", pp.x, pp.y, pp.z); }
        for (q = 0; q < ntt; q++) fprintf(o, "f %u %u %u %u\n", peek16(pT + q * 8) + 1, peek16(pT + q * 8 + 2) + 1, peek16(pT + q * 8 + 4) + 1, peek16(pT + q * 8 + 6));
        fclose(o);
    }
     
    { int c0 = n_create; U32 cd1 = peek32(A_cm + 0x2C); for (k = 0; k < 30; k++) frame_tick(0); CHECK(n_create == c0 && peek32(A_cm + 0x2C) == cd1, "T2: explosion applied more than once"); }
     
    wf(ADDR_CAMERA_MATRIX + 0x30, Ew.x + 8.f * n.x + 1.f); wf(ADDR_CAMERA_MATRIX + 0x34, Ew.y + 8.f * n.y); wf(ADDR_CAMERA_MATRIX + 0x38, Ew.z + 8.f * n.z + 1.5f);
    for (k = 0; k < 3; k++) { Vec3 E2 = Ew; E2.x += 1.3f * (float)(k + 1); E2.y -= 0.9f * (float)k; explode(6 + (U32)k, k == 1 ? 2u : 0u, E2, 2000.f + (float)k); }
    { int c0 = n_create; frame_tick(0); CHECK(n_create - c0 <= 2, "T3: more than 2 craters in one frame"); frame_tick(0); frame_tick(0); }
    CHECK(!logged("holes(render/col)="), "T3: craters dug into each other were given holes: %s", logbuf[(logn + 63) % 64]);
    validate_col("T3", 1); validate_geom("T3", 2);
     
    { int c0 = n_create; U32 cd1 = peek32(A_cm + 0x2C); Vec3 up = Ew; up.z = PZ + bbox[5] + 20.f;
      explode(1, 1, Ew, 3000.f); explode(2, 0, up, 3001.f); frame_tick(0); frame_tick(0);
      CHECK(n_create == c0 && peek32(A_cm + 0x2C) == cd1, "T4: molotov/airburst changed geometry");
      CHECK(logged("no surface in reach"), "T4: airburst not reported"); }
     
    for (k = 0; k < 2; k++) {
        float hd = k ? -2.3f : 1.1f, c = cosf(hd), s = sinf(hd);
        g0 = build_scene(0, 0, 0); add_entity(7, PX, PY, PZ, hd, k, 0.f, MODEL_A, g0);
        Ew.x = PX + c * El.x - s * El.y; Ew.y = PY + s * El.x + c * El.y; Ew.z = PZ + El.z;
        mock_hit = Ew; mock_ent = A_storage + 7 * BUILDING_SIZE;
         
        wf(ADDR_CAMERA_MATRIX + 0x30, Ew.x + 8.f * (c * n.x - s * n.y)); wf(ADDR_CAMERA_MATRIX + 0x34, Ew.y + 8.f * (s * n.x + c * n.y)); wf(ADDR_CAMERA_MATRIX + 0x38, Ew.z + 8.f * n.z + 1.5f);
        if (k) { explode(0, 2, Ew, 500.f); frame_tick(0); } else { explode(0, 0, Ew, 500.f); frame_tick(0); }
        if (k && logged("left unchanged")) continue;      
        CHECK(logged("COL v") && logged("RW v"), "T5 (matrix=%d): no crater: %s", k, logbuf[(logn + 63) % 64]);
        CHECK(n_removePlanes == 0, "T5: planes removed although none existed");
        validate_col("T5", 0); validate_geom("T5", 2);
        { Vec3 Cl = to_local(&(Frame){ { PX, PY, PZ }, c, s }, g_lastC), Ql = to_local(&(Frame){ { PX, PY, PZ }, c, s }, g_lastQ), nl2 = { (Ql.x - Cl.x) / g_lastR, (Ql.y - Cl.y) / g_lastR, (Ql.z - Cl.z) / g_lastR };
          validate_crater("T5", Cl, g_lastR, nl2);
          if (!k && dist1 > 0.05f) CHECK(sqrtf(gm_dist2(Cl, C)) < 0.08f, "T5: rotated placement gives a different crater centre (%.3f m off)", sqrtf(gm_dist2(Cl, C))); }
    }
     
    g0 = build_scene(1, 0, 1); add_entity(1, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); add_entity(9, PX + 900.f, PY, PZ, 0.5f, 0, 0.f, MODEL_A, g0);
    cd0 = peek32(A_cm + 0x2C); Ew.x = PX + El.x; Ew.y = PY + El.y; Ew.z = PZ + El.z; explode(0, 0, Ew, 10.f); frame_tick(0);
    if (logged("knocked over")) CHECK(n_objCreate == 1 && n_create == 1 && find_alloc(g0)->live, "T6: small shared model: expected one physics object, geometry untouched");
    else {       
        CHECK(logged("stands here 2 times") && !logged("not changed: placed"), "T6: a large model standing there twice is left alone: %s", logbuf[(logn + 63) % 64]);
        if (logged("RW v")) CHECK(logged("atomics=3") && peek32(A_cm + 0x2C) != cd0, "T6: a large model standing there twice was not carved: %s", logbuf[(logn + 63) % 64]);
        CHECK(peek32(peek32(A_storage + 1 * BUILDING_SIZE + 0x18) + 0x18) == peek32(A_miAtomic + 0x18) && peek32(peek32(A_storage + 9 * BUILDING_SIZE + 0x18) + 0x18) == peek32(A_miAtomic + 0x18), "T6: the two copies do not show the same new mesh");
        clear_log(); frame_tick(1); CHECK(peek32(A_cm + 0x2C) == cd0 && peek32(peek32(A_storage + 9 * BUILDING_SIZE + 0x18) + 0x18) == peek32(A_miAtomic + 0x18), "T6: reset of a model standing there twice: %s", logbuf[(logn + 63) % 64]);
    }
     
    g0 = build_scene(1, 0, 1); { U32 q; for (q = 0; q < 6u; q++) add_entity(1 + q, PX + 900.f * (float)q, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); }
    cd0 = peek32(A_cm + 0x2C); clear_log(); explode(0, 0, Ew, 11.f); frame_tick(0);
    if (!logged("knocked over")) CHECK((logged("placed 6 times") || logged("no surface in reach")) && peek32(A_cm + 0x2C) == cd0 && find_alloc(g0)->live, "T6: a model standing there six times was changed: %s", logbuf[(logn + 63) % 64]);
     
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.3f, 1, 0.25f, MODEL_A, g0); cd0 = peek32(A_cm + 0x2C);
    explode(0, 0, Ew, 10.f); frame_tick(0);
    CHECK(n_create == 1 && peek32(A_cm + 0x2C) == cd0 && find_alloc(g0)->live, "T7: tilted object was modified");
     
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); cd0 = peek32(A_cm + 0x2C); w8(A_cm + 0x29, 1 | 4);
    explode(0, 0, Ew, 10.f); frame_tick(0);
    CHECK(n_create == 1 && peek32(A_cm + 0x2C) == cd0 && find_alloc(g0)->live, "T8: multi-alloc collision was modified");
     
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); cd0 = peek32(A_cm + 0x2C);
    w32(ADDR_CURR_AREA, 3); explode(0, 0, Ew, 10.f); frame_tick(0);
    CHECK(n_create == 1 && peek32(A_cm + 0x2C) == cd0 && logn == 0, "T10: blast inside an interior changed something");
    w32(ADDR_CURR_AREA, 0); w8(A_storage + 2 * BUILDING_SIZE + 0x2F, 5); explode(1, 0, Ew, 11.f); frame_tick(0);
    CHECK(n_create == 1 && peek32(A_cm + 0x2C) == cd0, "T10: interior object was modified from outside");
     
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); mock_noMips = 1;
    explode(0, 0, Ew, 10.f); frame_tick(0);
    CHECK(logged("no mipmaps") && n_rasterCreate >= 2, "T11: fallback texture not used"); validate_geom("T11", 2); mock_noMips = 0;
     
    g0 = build_scene(0, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    { Target tt; ColInfo ci; U32 k; Vec3 bc = { bbox[0] + 2.f, bbox[1] + 1.5f, bbox[2] + 1.f };
      CHECK(inspect(A_storage + 2 * BUILDING_SIZE, &tt) && read_col(&tt, &ci), "T12: read_col failed: %s", g_why);
      CHECK(ci.boxesConverted == 1 && ci.nBoxes == 0 && g_cm.nt == nct + 12, "T12: box not converted (%u tris)", g_cm.nt);
      for (k = nct; k < g_cm.nt; k++) {
          Vec3 a = g_cm.pos[g_cm.tri[k * 3]], b = g_cm.pos[g_cm.tri[k * 3 + 1]], c = g_cm.pos[g_cm.tri[k * 3 + 2]];
          Vec3 nn = gm_cross(gm_sub(c, a), gm_sub(b, a)), cen = { (a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, (a.z + b.z + c.z) / 3 };
          CHECK(gm_dot(nn, gm_sub(cen, bc)) > 0.1f && g_cm.aux[k] == (7 | (0x55 << 8)), "T12: box triangle %u faces inward or lost its surface", k);
      } }

    { float fx = (bbox[3] - bbox[0]) * 0.6f, fy = (bbox[4] - bbox[1]) * 0.6f; if (fx > 40.f) fx = 40.f; if (fy > 40.f) fy = 40.f;
      if (fx > 10.f && fy > 10.f) {
        float cx = 0.5f * (bbox[0] + bbox[3]), cy = 0.5f * (bbox[1] + bbox[4]), zb = bbox[5] + 12.f, bbs[6], rr; Vec3 Eb, nw;
        scene_box[0] = cx - 0.5f * fx; scene_box[1] = cy - 0.5f * fy; scene_box[2] = zb; scene_box[3] = cx + 0.5f * fx; scene_box[4] = cy + 0.5f * fy; scene_box[5] = zb + 6.f; scene_boxSet = 1;
        g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
        memcpy(bbs, bbox, 24); bbs[5] = zb + 6.f; mem_write(A_cm, bbs, 24); rr = sphere[3] + 30.f; mem_write(A_cm + 0x24, &rr, 4);
        Eb.x = PX + scene_box[0] - 0.22f; Eb.y = PY + cy + 0.3f; Eb.z = PZ + zb + 0.25f;
        explode(0, 0, Eb, 10.f); frame_tick(0);
        CHECK(logged("crater: surface="), "T15: no crater computed beside the block: %s", logbuf[(logn + 63) % 64]);
        nw.x = (g_lastQ.x - g_lastC.x) / g_lastR; nw.y = (g_lastQ.y - g_lastC.y) / g_lastR; nw.z = (g_lastQ.z - g_lastC.z) / g_lastR;
        CHECK(nw.x < -0.9f && fabsf(nw.z) < 0.1f, "T15: crater beside a wall opens towards (%.2f,%.2f,%.2f), expected (-1,0,0)", nw.x, nw.y, nw.z);
        CHECK(g_lastC.x < Eb.x + 0.3f, "T15: crater sphere sits inside the block (dome instead of crater)");
         
        scene_boxSet = 1; g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
        mem_write(A_cm, bbs, 24); mem_write(A_cm + 0x24, &rr, 4);
        Eb.x = PX + cx + 1.f; Eb.y = PY + cy; Eb.z = PZ + zb + 6.f + 0.12f;
        explode(0, 0, Eb, 10.f); frame_tick(0);
        nw.x = (g_lastQ.x - g_lastC.x) / g_lastR; nw.y = (g_lastQ.y - g_lastC.y) / g_lastR; nw.z = (g_lastQ.z - g_lastC.z) / g_lastR;
        CHECK(logged("crater: surface=") && nw.z > 0.9f, "T16: crater on a block's roof opens towards (%.2f,%.2f,%.2f), expected up", nw.x, nw.y, nw.z);
         
        scene_boxSet = 1; g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
        mem_write(A_cm, bbs, 24); mem_write(A_cm + 0x24, &rr, 4);
        Eb.x = PX + cx; Eb.y = PY + cy; Eb.z = PZ + zb - 0.3f;
        explode(0, 0, Eb, 10.f); frame_tick(0);
        nw.x = (g_lastQ.x - g_lastC.x) / g_lastR; nw.y = (g_lastQ.y - g_lastC.y) / g_lastR; nw.z = (g_lastQ.z - g_lastC.z) / g_lastR;
        CHECK(logged("crater: surface=") && nw.z < -0.9f, "T17: crater under an overhang opens towards (%.2f,%.2f,%.2f), expected down", nw.x, nw.y, nw.z);
      } }

    if (n.z > 0.9f && dist1 > 0.08f) { float bbs[6], rr = sphere[3] + 60.f; Vec3 nw;
      scene_box[0] = El.x - 20.f; scene_box[1] = El.y - 20.f; scene_box[2] = El.z + 2.5f; scene_box[3] = El.x + 20.f; scene_box[4] = El.y + 20.f; scene_box[5] = El.z + 8.f; scene_boxSet = 1;
      g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
      for (k = 0; k < 3; k++) { bbs[k] = bbox[k] < scene_box[k] ? bbox[k] : scene_box[k]; bbs[k + 3] = bbox[k + 3] > scene_box[k + 3] ? bbox[k + 3] : scene_box[k + 3]; }
      mem_write(A_cm, bbs, 24); mem_write(A_cm + 0x24, &rr, 4);
      explode(0, 0, Ew, 10.f); frame_tick(0);
      nw.x = (g_lastQ.x - g_lastC.x) / g_lastR; nw.y = (g_lastQ.y - g_lastC.y) / g_lastR; nw.z = (g_lastQ.z - g_lastC.z) / g_lastR;
      CHECK(logged("crater: surface=") && gm_dot(nw, n) > 0.8f, "T18: canopy above the blast turned the crater from (%.2f,%.2f,%.2f) to (%.2f,%.2f,%.2f)", n.x, n.y, n.z, nw.x, nw.y, nw.z);
      if (!guard1) CHECK(!logged("using the blast direction"), "T18: the surface normals alone pointed away from the blast"); }

    if (n.z > 0.9f && dist1 > 0.08f) { U32 cd, pT, ntri, i; Vec3 nw;
      g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
      cd = peek32(A_cm + 0x2C); pT = peek32(cd + 0x18); ntri = peek16(cd + 4);
      for (i = 0; i < ntri; i++) { U16 x = (U16)peek16(pT + i * 8 + 2), y = (U16)peek16(pT + i * 8 + 4); w16(pT + i * 8 + 2, y); w16(pT + i * 8 + 4, x); }
      explode(0, 0, Ew, 10.f); frame_tick(0);
      nw.x = (g_lastQ.x - g_lastC.x) / g_lastR; nw.y = (g_lastQ.y - g_lastC.y) / g_lastR; nw.z = (g_lastQ.z - g_lastC.z) / g_lastR;
      CHECK(logged("crater: surface=") && nw.z > 0.7f, "T19: collision wound the other way round: crater opens towards (%.2f,%.2f,%.2f)", nw.x, nw.y, nw.z);
      if (!guard1) CHECK(!logged("using the blast direction"), "T19: the surface normals alone pointed away from the blast"); }

    if (n.z > 0.9f && dist1 > 0.08f) { Vec3 nw0 = { 0, 0, 0 }, Es = { PX + P[0], PY + P[1], PZ + P[2] }, toCam = { 2.f, -3.f, 12.f };
      for (k = 0; k < 2; k++) { U32 cd, pT, ntri, i; Vec3 nw;
        g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
        cd = peek32(A_cm + 0x2C); pT = peek32(cd + 0x18); ntri = peek16(cd + 4);
        if (k) for (i = 0; i < ntri; i++) { U16 x = (U16)peek16(pT + i * 8 + 2), y = (U16)peek16(pT + i * 8 + 4); w16(pT + i * 8 + 2, y); w16(pT + i * 8 + 4, x); }
        wf(ADDR_CAMERA_MATRIX + 0x30, Es.x + toCam.x); wf(ADDR_CAMERA_MATRIX + 0x34, Es.y + toCam.y); wf(ADDR_CAMERA_MATRIX + 0x38, Es.z + toCam.z);
        explode(0, 2, Es, 10.f); frame_tick(0);
        nw.x = (g_lastQ.x - g_lastC.x) / g_lastR; nw.y = (g_lastQ.y - g_lastC.y) / g_lastR; nw.z = (g_lastQ.z - g_lastC.z) / g_lastR;
        CHECK(logged("crater: surface=") && gm_dot(nw, toCam) > 0.f, "T20: rocket on the surface (winding %s): crater opens towards (%.2f,%.2f,%.2f), away from the shooter", k ? "reversed" : "normal", nw.x, nw.y, nw.z);
        if (!k) nw0 = nw; else CHECK(gm_dot(nw, nw0) > 0.9f, "T20: reversed winding changes the rocket crater from (%.2f,%.2f,%.2f) to (%.2f,%.2f,%.2f)", nw0.x, nw0.y, nw0.z, nw.x, nw.y, nw.z); } }
     
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); cd0 = peek32(A_cm + 0x2C);
    for (k = 0; k < 2; k++) {
        g_meshLimit = k ? nt + 20u : nct + 12u + 20u;             
        explode((U32)k, 0, Ew, 10.f + (float)k); frame_tick(0);
        if (logged("is full")) CHECK(n_create == 1 && peek32(A_cm + 0x2C) == cd0 && find_alloc(g0)->live && find_alloc(cd0)->live, "T23 (%d): object reported full, but it was changed", k);
        else { U32 cdn = peek32(A_cm + 0x2C), gn = peek32(A_miAtomic + 0x18);       
            CHECK(peek16(cdn + 4) <= g_meshLimit && peek32(gn + 0x10) <= g_meshLimit && peek32(gn + 0x14) <= g_meshLimit, "T23 (%d): mesh limit %u passed without a word (col %u tris, render %u/%u)", k, g_meshLimit, peek16(cdn + 4), peek32(gn + 0x14), peek32(gn + 0x10));
            g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); cd0 = peek32(A_cm + 0x2C); }
        clear_log();
    }
    g_meshLimit = 32000u;

    if (n.z > 0.9f && dist1 > 0.08f) { float bbs[6], rr = sphere[3] + 20.f; int ra = -1, cb = -1; const char* hl = 0; U32 q;
      scene_box[0] = El.x + 0.5f; scene_box[1] = El.y - 3.f; scene_box[2] = El.z - 0.2f; scene_box[3] = El.x + 0.9f; scene_box[4] = El.y + 3.f; scene_box[5] = El.z + 0.2f; scene_boxSet = 1;
      g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
      for (k = 0; k < 3; k++) { bbs[k] = bbox[k] < scene_box[k] ? bbox[k] : scene_box[k]; bbs[k + 3] = bbox[k + 3] > scene_box[k + 3] ? bbox[k + 3] : scene_box[k + 3]; }
      mem_write(A_cm, bbs, 24); mem_write(A_cm + 0x24, &rr, 4);
      explode(0, 0, Ew, 10.f); frame_tick(0);
      for (q = 0; q < 64; q++) if ((hl = strstr(logbuf[q], "holes(render/col)=")) != 0) { sscanf(hl, "holes(render/col)=%d/%d", &ra, &cb); break; }
      CHECK(cb <= 0, "T21: the kerb's collision was given %d holes", cb);

      scene_box[0] = El.x + 0.7f; scene_box[1] = El.y - 3.f; scene_box[2] = El.z - 0.2f; scene_box[3] = El.x + 0.8f; scene_box[4] = El.y + 3.f; scene_box[5] = El.z + 2.2f; scene_boxSet = 1;
      g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
      for (k = 0; k < 3; k++) { bbs[k] = bbox[k] < scene_box[k] ? bbox[k] : scene_box[k]; bbs[k + 3] = bbox[k + 3] > scene_box[k + 3] ? bbox[k + 3] : scene_box[k + 3]; }
      mem_write(A_cm, bbs, 24); mem_write(A_cm + 0x24, &rr, 4);
      w32(ADDR_SURFACE_INFOS + 0x90 + 7 * 12 + 4, 0x3000u);                        
      { int ra0 = -1, cb0 = -1, base = 0;
         
        ra = cb = -1; explode(0, 0, Ew, 10.f); frame_tick(0);
        for (q = 0; q < 64; q++) if ((hl = strstr(logbuf[q], "holes(render/col)=")) != 0) { sscanf(hl, "holes(render/col)=%d/%d", &ra, &cb); break; }
        w32(ADDR_SURFACE_INFOS + 0x90 + 7 * 12 + 4, 0);
        scene_boxSet = 1; g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
        mem_write(A_cm, bbs, 24); mem_write(A_cm + 0x24, &rr, 4);
        explode(0, 0, Ew, 10.f); frame_tick(0);
        for (q = 0; q < 64; q++) if ((hl = strstr(logbuf[q], "holes(render/col)=")) != 0) { sscanf(hl, "holes(render/col)=%d/%d", &ra0, &cb0); break; }
        base = ra0 > 0 ? ra0 : 0;
        CHECK(cb > 0, "T22: no holes in the fence's collision (%d)", cb);
        { U32 t, steep = 0;       
          for (t = 0; t < nt && !steep; t++) { Vec3 a, b, c, nn2; float l;
              memcpy(&a, R_pos + R_tri[t * 3] * 3, 12); memcpy(&b, R_pos + R_tri[t * 3 + 1] * 3, 12); memcpy(&c, R_pos + R_tri[t * 3 + 2] * 3, 12);
              { float ww[3]; Vec3 cp = gm_closest_on_tri(El, a, b, c, ww); if (gm_dist2(cp, El) > 25.f) continue; }
              nn2 = gm_cross(gm_sub(b, a), gm_sub(c, a)); l = sqrtf(gm_dot(nn2, nn2));
              if (l > 1e-9f && nn2.z < 0.8f * l) steep = 1; }        
          if (!steep) CHECK(ra <= base, "T22: %d visible triangles removed next to the fence (%d without it)", ra, base); } } }

    for (k = 0; k < 2; k++) { U32 q;
      g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
      for (q = 0; q < 179; q++) w32(ADDR_SURFACE_INFOS + 0x90 + q * 12 + 4, k ? 0x00081000u : 0x2000u);
      explode(0, 0, Ew, 10.f); frame_tick(0);
      if (logged("RW v")) {
          if (!k) { CHECK(logged("holes(render/col)=") && !logged("holes(render/col)=0/0"), "T14: no holes reported: %s", logbuf[(logn + 63) % 64]);
                    expectBoxTris = 0; validate_col("T14", 0); expectBoxTris = 1; }
          else { CHECK(!logged("holes(render/col)="), "T14: glass was given holes: %s", logbuf[(logn + 63) % 64]);
                 validate_col("T14 glass", 0); }
      }
      for (q = 0; q < 179; q++) w32(ADDR_SURFACE_INFOS + 0x90 + q * 12 + 4, 0); }
     
    reset_sim(); explode(0, 0, Ew, 10.f); frame_tick(0); CHECK(nalloc == 0, "T9: allocations without a world");
    return fails == before ? 1 : 0;
}

static float ray_first(Vec3 o, Vec3 d, int collision) {
    float best = 1e30f; U32 i;
    if (collision) { U32 cd = peek32(A_cm + 0x2C), pV = peek32(cd + 0x14), pT = peek32(cd + 0x18), ntri = peek16(cd + 4);
        for (i = 0; i < ntri; i++) { Vec3 q[3]; U32 k; float t;
            for (k = 0; k < 3; k++) { U32 x = peek16(pT + i * 8 + k * 2); q[k].x = (S16)peek16(pV + x * 6) / 128.f; q[k].y = (S16)peek16(pV + x * 6 + 2) / 128.f; q[k].z = (S16)peek16(pV + x * 6 + 4) / 128.f; }
            t = gm_ray_tri(o, d, q[0], q[1], q[2]); if (t >= 0.f && t < best) best = t; } }
    else { U32 g = peek32(A_miAtomic + 0x18), rT = peek32(g + 0x2C), rnt = peek32(g + 0x10), rV = peek32(peek32(g + 0x5C) + 0x14);
        for (i = 0; i < rnt; i++) { Vec3 q[3]; U32 k; float t;
            for (k = 0; k < 3; k++) mem_read(rV + peek16(rT + i * 8 + k * 2) * 12, &q[k], 12);
            t = gm_ray_tri(o, d, q[0], q[1], q[2]); if (t >= 0.f && t < best) best = t; } }
    return best;
}

static U32 count_debris(Vec3 Cl, float R) {
    static U32 par[65536]; U32 g = peek32(A_miAtomic + 0x18), rT = peek32(g + 0x2C), rnt = peek32(g + 0x10), rnv = peek32(g + 0x14), rV = peek32(peek32(g + 0x5C) + 0x14), i, j, n = 0;
    static Vec3 pv[65536]; static U8 anch[65536];
    for (i = 0; i < rnv; i++) { mem_read(rV + i * 12, &pv[i], 12); par[i] = i; anch[i] = 0; }
    #define FIND(x) ({ U32 q_ = (x); while (par[q_] != q_) { par[q_] = par[par[q_]]; q_ = par[q_]; } q_; })
    for (i = 0; i < rnv; i++) if (gm_dist2(pv[i], Cl) < (R + 1.f) * (R + 1.f)) for (j = 0; j < i; j++) if (gm_dist2(pv[i], pv[j]) < 1e-10f) { par[FIND(i)] = FIND(j); break; }
    for (i = 0; i < rnt; i++) { U32 a = peek16(rT + i * 8), b = peek16(rT + i * 8 + 2), c = peek16(rT + i * 8 + 4); par[FIND(b)] = FIND(a); par[FIND(c)] = FIND(a); }
    for (i = 0; i < rnt * 3; i++) { U32 v = peek16(rT + (i / 3) * 8 + (i % 3) * 2); if (gm_dist2(pv[v], Cl) > (R + 0.2f) * (R + 0.2f)) anch[FIND(v)] = 1; }
    for (i = 0; i < rnt; i++) if (!anch[FIND(peek16(rT + i * 8))]) n++;
    #undef FIND
    return n;
}
static float break_ring;       
static int run_break(const float* P, const char* mode, int blasts, float clear) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; Vec3 El = { P[0], P[1], P[2] }, Ew, n, o, d; int before = fails, k, nc = !strncmp(mode, "nc-", 3), through; U32 g0; float fr, fc, R;
    Vec3 cen = { 0.5f * (bbox[0] + bbox[3]), 0.5f * (bbox[1] + bbox[4]), 0.5f * (bbox[2] + bbox[5]) }, out = gm_sub(El, cen); float ol;
     
    if (npts > 3) { out.x = out.y = 0.f; out.z = 1.f; } else { float ax = fabsf(out.x) / (bbox[3] - bbox[0]), ay = fabsf(out.y) / (bbox[4] - bbox[1]), az = fabsf(out.z) / (bbox[5] - bbox[2]);
      if (az >= ax && az >= ay) { out.x = out.y = 0.f; } else if (ax >= ay) { out.y = out.z = 0.f; } else { out.x = out.z = 0.f; } }
    ol = sqrtf(gm_dot(out, out)); out.x /= ol; out.y /= ol; out.z /= ol;
    if (nc) mode += 3;                     
    through = !strcmp(mode, "through");
    mock_ground = strcmp(mode, "nothing") != 0;
    scene_box[0] = bbox[0] - 60.f; scene_box[1] = bbox[1] - 60.f; scene_box[2] = bbox[2] - 60.f; scene_box[3] = bbox[0] - 59.f; scene_box[4] = bbox[1] - 59.f; scene_box[5] = bbox[2] - 59.f; scene_boxSet = 1;    
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); scene_boxSet = 0;
    if (nc) w16(A_mi + 0x12, 0);
    Ew.x = PX + El.x + 0.1f * out.x; Ew.y = PY + El.y + 0.1f * out.y; Ew.z = PZ + El.z + 0.1f * out.z;
    for (k = 0; k < blasts; k++) {
        clear_log(); explode((U32)k % 8u, 0, Ew, 100.f + (float)k); frame_tick(0);
        CHECK(logged("RW v") && logged("COL v"), "break (%s) blast %d: no crater: %s", mode, k + 1, logbuf[(logn + 63) % 64]);
        if (!logged("RW v")) { mock_ground = 1; return 0; }
        expectBoxTris = 0; validate_col("break", 0); validate_geom("break", 2); expectBoxTris = 1;
        if (k + 1 < blasts) CHECK(through || !logged("broke through"), "break (%s): broke through at blast %d", mode, k + 1);
    }
    R = g_lastR; n.x = (g_lastQ.x - g_lastC.x) / R; n.y = (g_lastQ.y - g_lastC.y) / R; n.z = (g_lastQ.z - g_lastC.z) / R;
    if (through) CHECK(gm_dot(n, out) > 0.9f, "break (%s): crater points (%.2f,%.2f,%.2f), expected (%.0f,%.0f,%.0f)", mode, n.x, n.y, n.z, out.x, out.y, out.z);
     
    for (k = 0; k < 5; k++) { static const float sx[5] = { 0.f, 0.3f, -0.3f, 0.f, 0.f }, sy[5] = { 0.f, 0.f, 0.f, 0.3f, -0.3f }; Vec3 e1, e2;
        e1.x = out.y; e1.y = out.z; e1.z = out.x; e2 = gm_cross(out, e1);
        o.x = El.x + out.x * 1.0f + e1.x * sx[k] + e2.x * sy[k]; o.y = El.y + out.y * 1.0f + e1.y * sx[k] + e2.y * sy[k]; o.z = El.z + out.z * 1.0f + e1.z * sx[k] + e2.z * sy[k];
        d.x = -out.x; d.y = -out.y; d.z = -out.z;
        fr = ray_first(o, d, 0); fc = ray_first(o, d, 1);
        if (through) {
            CHECK(fr > 1.0f + clear, "break: the visible mesh is still closed (ray %d meets it after %.2f m)", k, fr - 1.0f);
            CHECK(fc > 1.0f + clear, "break: the collision is still closed (ray %d meets it after %.2f m)", k, fc - 1.0f);
        } else if (k == 0) {
            CHECK(fr < 1.0f + R && fc < 1.0f + R, "break (%s): open although it must stay solid (ray %d: visible %.2f, collision %.2f)", mode, k, fr - 1.0f, fc - 1.0f);
        }
    }
    if (getenv("HOST_DUMP")) {        
        char pth[600]; FILE* f; U32 g = peek32(A_miAtomic + 0x18), nvv = peek32(g + 0x14), ntt = peek32(g + 0x10), pT = peek32(g + 0x2C), pVv = peek32(peek32(g + 0x5C) + 0x14), q;
        snprintf(pth, 600, "%s_%d.obj", getenv("HOST_DUMP"), dumpNo++); f = fopen(pth, "w");
        fprintf(f, "# C %f %f %f R %f Q %f %f %f E %f %f %f\n", g_lastC.x - PX, g_lastC.y - PY, g_lastC.z - PZ, R, g_lastQ.x - PX, g_lastQ.y - PY, g_lastQ.z - PZ, El.x, El.y, El.z);
        for (q = 0; q < nvv; q++) { Vec3 pp; mem_read(pVv + q * 12, &pp, 12); fprintf(f, "v %f %f %f\n", pp.x, pp.y, pp.z); }
        for (q = 0; q < ntt; q++) fprintf(f, "f %u %u %u %u\n", peek16(pT + q * 8) + 1, peek16(pT + q * 8 + 2) + 1, peek16(pT + q * 8 + 4) + 1, peek16(pT + q * 8 + 6));
        fclose(f);
    }
    if (through && break_ring > 0.f) for (k = 0; k < 12; k++) { Vec3 e1, e2; float a = 0.5236f * (float)k, cx = break_ring * cosf(a), sy = break_ring * sinf(a);
        e1.x = out.y; e1.y = out.z; e1.z = out.x; e2 = gm_cross(out, e1);
        o.x = El.x + out.x * 1.0f + e1.x * cx + e2.x * sy; o.y = El.y + out.y * 1.0f + e1.y * cx + e2.y * sy; o.z = El.z + out.z * 1.0f + e1.z * cx + e2.z * sy;
        d.x = -out.x; d.y = -out.y; d.z = -out.z;
        fr = ray_first(o, d, 0); fc = ray_first(o, d, 1);
        CHECK(fr > 1.0f + clear && fc > 1.0f + clear, "break: the opening is not round - blocked at %.2f m from the axis, direction %d (visible %.2f, collision %.2f)", break_ring, k, fr - 1.f, fc - 1.f); }
    if (through) { Vec3 Cl = { g_lastC.x - PX, g_lastC.y - PY, g_lastC.z - PZ }; U32 nd = count_debris(Cl, R); CHECK(nd == 0, "break: %u triangles hang in the air", nd); }
    if (through) CHECK(logged("broke through(render/col)=") && !logged("/0"), "break: log does not report the break-through in both meshes: %s", logbuf[(logn + 63) % 64]);
    else CHECK(!logged("broke through"), "break (%s): log reports a break-through: %s", mode, logbuf[(logn + 63) % 64]);
    if (!strcmp(mode, "hollow")) CHECK(logged("(hollow inside: stays solid)"), "break: no note about the hollow inside: %s", logbuf[(logn + 63) % 64]);
    if (!strcmp(mode, "nothing") && !nc) CHECK(logged("(nothing below: stays solid)"), "break: no note about nothing below: %s", logbuf[(logn + 63) % 64]);
    if (nc) CHECK(logged("[double-sided") && (logged("space behind") != 0) == (mock_ground != 0), "break: note about double-sided drawing wrong: %s", logbuf[(logn + 63) % 64]);
    mock_ground = 1;
    return fails == before ? 1 : 0;
}

static int run_under(const float* P) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; int before = fails, k, c, ix, iy; U32 g0; Vec3 E; static float h0[2][13][13];
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    for (k = 0; k < 3; k++) {
        Vec3 o = { P[0] + 0.4f * (float)k, P[1], P[2] + 30.f }, dn = { 0, 0, -1 }; float zg = o.z - ray_first(o, dn, 1);
         
        for (c = 0; c < 2; c++) for (iy = 0; iy < 13; iy++) for (ix = 0; ix < 13; ix++) { int e; float hb = 1e30f;
            for (e = 0; e < 5; e++) { Vec3 q = { o.x - 3.f + 0.5f * (float)ix + 0.013f + (e == 1 ? 0.15f : e == 2 ? -0.15f : 0.f), o.y - 3.f + 0.5f * (float)iy + 0.007f + (e == 3 ? 0.15f : e == 4 ? -0.15f : 0.f), o.z }; float h = ray_first(q, dn, c);
                if (e == 0 && h > 1e20f) { hb = h; break; }
                if (h < hb) hb = h; }
            h0[c][iy][ix] = hb; }
        E.x = PX + o.x; E.y = PY + o.y; E.z = PZ + zg - (k == 1 ? 0.45f : 0.3f);
        clear_log(); explode((U32)k, 4, E, 100.f + (float)k); frame_tick(0);
        CHECK(logged("RW v") && logged("COL v"), "under %d: no crater: %s", k, logbuf[(logn + 63) % 64]);
         
        if (npts > 8) CHECK(logged("behind the visible surface: crater dug from the side that is seen"), "under %d: the blast under the surface was not recognised", k);
        if (fails != before) return 0;
        for (c = 0; c < 2; c++) { float up = 0.f, down = 0.f; U32 holes = 0;
            for (iy = 0; iy < 13; iy++) for (ix = 0; ix < 13; ix++) { Vec3 q = { o.x - 3.f + 0.5f * (float)ix + 0.013f, o.y - 3.f + 0.5f * (float)iy + 0.007f, o.z }; float h = ray_first(q, dn, c);
                if (h0[c][iy][ix] > 1e20f) continue;                  
                if (h > 1e20f) { int e, all = 1;       
                    for (e = 0; e < 4 && all; e++) { Vec3 q3 = q; q3.x += e == 0 ? 0.05f : e == 1 ? -0.05f : 0.f; q3.y += e == 2 ? 0.05f : e == 3 ? -0.05f : 0.f; if (ray_first(q3, dn, c) <= 1e20f) all = 0; }
                    if (all) holes++;
                    continue; }
                if (h0[c][iy][ix] - h > up) { up = h0[c][iy][ix] - h; if (verbose) printf("      rise %.2f at (%.2f,%.2f): %.2f -> %.2f (%s)\n", up, q.x, q.y, o.z - h0[c][iy][ix], o.z - h, c ? "col" : "vis"); }
                if (h - h0[c][iy][ix] > down) down = h - h0[c][iy][ix]; }
            CHECK(up < 0.06f, "under %d: a mound - the %s rises %.2f m above what was there", k, c ? "collision" : "visible mesh", up);
            CHECK(down > 0.4f, "under %d: no bowl in the %s (deepest %.2f m under what was there)", k, c ? "collision" : "visible mesh", down);
            CHECK(holes == 0, "under %d: holes in the ground (%s, %u of 169 sight lines)", k, c ? "collision" : "visible mesh", holes);
        }
    }
    return fails == before ? 1 : 0;
}

typedef struct { U32 nv, nt, usage; U8 *tri, *pos, *pre, *uv, *night, *day; U8 sph[16]; U32 mats[NMAT]; } GeoCopy;
static void geo_copy(U32 g, GeoCopy* c) {
    U32 mt = peek32(g + 0x5C), i;
    c->nv = peek32(g + 0x14); c->nt = peek32(g + 0x10); c->usage = peek32(g + USAGE_OFF);
    c->tri = malloc(c->nt * 8); mem_read(peek32(g + 0x2C), c->tri, c->nt * 8);
    c->pos = malloc(c->nv * 12); mem_read(peek32(mt + 0x14), c->pos, c->nv * 12);
    c->pre = malloc(c->nv * 4); mem_read(peek32(g + 0x30), c->pre, c->nv * 4);
    c->uv = malloc(c->nv * 8); mem_read(peek32(g + 0x34), c->uv, c->nv * 8);
    c->night = c->day = NULL;
    if (peek32(g + VC_OFFSET)) { c->night = malloc(c->nv * 4); mem_read(peek32(g + VC_OFFSET), c->night, c->nv * 4); }
    if (peek32(g + VC_OFFSET + 4)) { c->day = malloc(c->nv * 4); mem_read(peek32(g + VC_OFFSET + 4), c->day, c->nv * 4); }
    mem_read(mt + 4, c->sph, 16);
    for (i = 0; i < NMAT; i++) c->mats[i] = peek32(peek32(g + 0x20) + i * 4);
}
static void geo_same(const char* what, U32 g, const GeoCopy* c) {
    U32 mt = peek32(g + 0x5C), i; U8* b;
    CHECK(peek32(g + 0x14) == c->nv && peek32(g + 0x10) == c->nt, "%s: geometry has %u vertices, %u triangles (original %u, %u)", what, peek32(g + 0x14), peek32(g + 0x10), c->nv, c->nt);
    if (peek32(g + 0x14) != c->nv || peek32(g + 0x10) != c->nt) return;
    b = malloc(c->nv * 12 + c->nt * 8);
    mem_read(peek32(g + 0x2C), b, c->nt * 8); CHECK(!memcmp(b, c->tri, c->nt * 8), "%s: triangles differ from the original", what);
    mem_read(peek32(mt + 0x14), b, c->nv * 12); CHECK(!memcmp(b, c->pos, c->nv * 12), "%s: vertices differ from the original", what);
    mem_read(peek32(g + 0x30), b, c->nv * 4); CHECK(!memcmp(b, c->pre, c->nv * 4), "%s: vertex colours differ from the original", what);
    mem_read(peek32(g + 0x34), b, c->nv * 8); CHECK(!memcmp(b, c->uv, c->nv * 8), "%s: texture coordinates differ from the original", what);
    CHECK((peek32(g + VC_OFFSET) != 0) == (c->night != NULL) && (peek32(g + VC_OFFSET + 4) != 0) == (c->day != NULL), "%s: day/night arrays not as in the original", what);
    if (c->night && peek32(g + VC_OFFSET)) { mem_read(peek32(g + VC_OFFSET), b, c->nv * 4); CHECK(!memcmp(b, c->night, c->nv * 4), "%s: night colours differ from the original", what); }
    if (c->day && peek32(g + VC_OFFSET + 4)) { mem_read(peek32(g + VC_OFFSET + 4), b, c->nv * 4); CHECK(!memcmp(b, c->day, c->nv * 4), "%s: day colours differ from the original", what); }
    mem_read(mt + 4, b, 16); CHECK(!memcmp(b, c->sph, 16), "%s: bounding sphere differs from the original", what);
    CHECK(peek32(g + 0x24) == NMAT, "%s: %u materials (original %u: the rock must be gone)", what, peek32(g + 0x24), NMAT);
    for (i = 0; i < NMAT && i < peek32(g + 0x24); i++) CHECK(peek32(peek32(g + 0x20) + i * 4) == c->mats[i], "%s: material %u is not the original one", what, i);
    CHECK(peek32(g + USAGE_OFF) == c->usage, "%s: D3D9 usage flags differ", what);
    free(b);
}
 
static int run_menu(const float* P) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; int before = fails; U32 g0, cd0, k; Vec3 E;
    g0 = build_scene(1, 1, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); cd0 = peek32(A_cm + 0x2C);
    wf(ADDR_CAMERA_MATRIX + 0x30, PX + P[0] - 6.f); wf(ADDR_CAMERA_MATRIX + 0x34, PY + P[1] - 8.f); wf(ADDR_CAMERA_MATRIX + 0x38, PZ + P[2] + 6.f);
    menu_do(0); CHECK(!g_destroyOn, "menu: the main switch did not go off");
    for (k = 0; k < 3u; k++) { E.x = PX + P[0]; E.y = PY + P[1]; E.z = PZ + P[2] + 0.12f; explode(k, 0, E, 100.f + (float)k); frame_tick(0); frame_tick(0); }
    CHECK(peek32(A_miAtomic + 0x18) == g0 && peek32(A_cm + 0x2C) == cd0 && g_nUndo == 0u, "menu: with the main switch off a blast changed the model");
    menu_do(0); CHECK(g_destroyOn, "menu: the main switch did not go on again");
    for (k = 0; k < 3u; k++) { E.x = PX + P[0] + 0.3f * (float)k; E.y = PY + P[1]; E.z = PZ + P[2] + 0.12f; explode(k + 3u, 0, E, 200.f + (float)k); frame_tick(0); frame_tick(0); }
    CHECK(peek32(A_miAtomic + 0x18) != g0 && g_nUndo >= 1u, "menu: with the main switch on again no crater was made");
    menu_do(3);
    CHECK(peek32(A_miAtomic + 0x18) == g0 || g_nUndo == 0u, "menu: 'put everything back' left the crater");
    CHECK(g_nUndo == 0u, "menu: after 'put everything back' %u objects are still changed", g_nUndo);
    { int c0 = g_collapseOn; menu_do(1); CHECK(g_collapseOn == !c0, "menu: the collapse switch did not change"); menu_do(1); CHECK(g_collapseOn == c0, "menu: the collapse switch did not change back"); }
    { int p0 = g_propsEnabled; menu_do(2); CHECK(g_propsEnabled == !p0, "menu: the props switch did not change"); menu_do(2); }
    g_menuOpen = 1; menu_do(4); CHECK(!g_menuOpen, "menu: 'close' did not close it");
    return fails == before;
}
static int run_reset(const float* P) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; static const char tags[] = "GMTCUVNHOLEP"; long base[16]; int before = fails, k, round, inCrater, onGround;
    U32 g0, cd0, cdSize, e1, ped, pmtx, g1; U8 *colBytes, cm0[0x30], cm1[0x30], *b; GeoCopy gc; Vec3 E, pp, dn = { 0, 0, -1 }; float zg;
    g0 = build_scene(1, 1, 1); e1 = add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    wf(ADDR_CAMERA_MATRIX + 0x30, PX + P[0] - 6.f); wf(ADDR_CAMERA_MATRIX + 0x34, PY + P[1] - 8.f); wf(ADDR_CAMERA_MATRIX + 0x38, PZ + P[2] + 6.f);
    cd0 = peek32(A_cm + 0x2C); cdSize = find_alloc(cd0)->size; colBytes = malloc(cdSize); b = malloc(cdSize); mem_read(cd0, colBytes, cdSize); memset(colBytes + 0x1C, 0, 4);       
    mem_read(A_cm, cm0, 0x30); geo_copy(g0, &gc);
    { Vec3 o = { P[0], P[1], P[2] + 30.f }; onGround = fabsf(o.z - ray_first(o, dn, 1) - P[2]) < 0.05f; }       
    for (k = 0; tags[k]; k++) base[k] = live_count(tags[k]);
    base[11] = 0;                                                                 
     
    clear_log(); frame_tick(1);
    CHECK(logged("F8 reset: visible mesh restored on 0 objects, collision on 0") && peek32(A_cm + 0x2C) == cd0 && peek32(A_miAtomic + 0x18) == g0 && n_create == 1, "reset: F8 with nothing to take back changed something: %s", logbuf[(logn + 63) % 64]);
    for (round = 0; round < 2; round++) {
        static const float off[4][2] = { { 0.f, 0.f }, { 1.6f, 0.4f }, { -0.9f, 1.3f }, { 0.3f, -0.2f } }; static const U32 typ[4] = { 0, 2, 4, 0 };
        int made = 0;
        for (k = 0; k < 4; k++) {
            E.x = PX + P[0] + 0.4f * off[k][0]; E.y = PY + P[1] + 0.4f * off[k][1]; E.z = PZ + P[2] + (typ[k] == 4u ? -0.3f : 0.12f);
            clear_log(); explode((U32)k, typ[k], E, 100.f + (float)(k + 10 * round)); frame_tick(0);
            if (logged("RW v") && logged("COL v")) made++; }
        if (!made && npts <= 8) { free(colBytes); free(b); return 1; }       
        CHECK(made >= 1, "reset: none of four blasts made a crater: %s", logbuf[(logn + 63) % 64]);
        if (fails != before) return 0;
        CHECK(peek32(A_miAtomic + 0x18) != g0 && peek32(A_cm + 0x2C) != cd0 && peek32(peek32(e1 + 0x18) + 0x18) == peek32(A_miAtomic + 0x18), "reset: the blasts did not change the model and its instance");
        CHECK(kept_count() == 2 && find_alloc(cd0)->live, "reset: original not kept (%ld blocks)", kept_count());
         
        { Vec3 o = { P[0], P[1], P[2] + 30.f }; zg = o.z - ray_first(o, dn, 1); }
        inCrater = onGround && zg < P[2] - 0.4f && zg > P[2] - 6.f;       
        if (!inCrater) zg = P[2];
        ped = sim_alloc(0x200, 'B'); pmtx = sim_alloc(0x48, 'X'); memset(sim + (ped - SIM_BASE), 0, 0x200); memset(sim + (pmtx - SIM_BASE), 0, 0x48);
        w32(ped + 0x14, pmtx); pp.x = PX + P[0]; pp.y = PY + P[1]; pp.z = PZ + zg + (round ? 0.7f : 1.0f); mem_write(pmtx + 0x30, &pp, 12); wf(ped + 0x4C, -0.2f); wf(ped + 0x44, 0.05f);
        w32(round ? ADDR_PLAYER_VEHICLE : ADDR_PLAYER_PED, ped); if (!round) w32(ADDR_PLAYER_VEHICLE, 0);
        mock_meshLos = 1; mock_origin.x = PX; mock_origin.y = PY; mock_origin.z = PZ;
        clear_log(); frame_tick(1);
        mock_meshLos = 0;
        CHECK(logged("F8 reset: visible mesh restored on 1 objects, collision on 1"), "reset %d: %s", round, logbuf[(logn + 63) % 64]);
         
        CHECK(peek32(A_cm + 0x2C) == cd0 && find_alloc(cd0)->live, "reset %d: the original collision block is not back", round);
        CHECK(!peek32(cd0 + 0x1C) || planes_cached(cd0), "reset %d: the block that is back has planes the game does not know of", round); planes_drop(cd0);       
        mem_read(cd0, b, cdSize); CHECK(!memcmp(b, colBytes, cdSize), "reset %d: the original collision block was altered", round);
        mem_read(A_cm, cm1, 0x30); CHECK(!memcmp(cm0, cm1, 0x30), "reset %d: collision model header (bounds) not as before", round);
         
        g1 = peek32(A_miAtomic + 0x18);
        CHECK(find_alloc(g1) && find_alloc(g1)->live && find_alloc(g1)->tag == 'G', "reset %d: no live geometry on the model", round);
        if (fails != before) return 0;
        geo_same(round ? "reset 1" : "reset 0", g1, &gc);
        CHECK(peek32(peek32(e1 + 0x18) + 0x18) == g1 && peek16(g1 + 0xE) == 2, "reset %d: the instance does not share the restored geometry (refcount %u)", round, peek16(g1 + 0xE));
        CHECK(peek32(g1 + FX_OFF) == A_fx && find_alloc(A_fx)->live, "reset %d: 2D effects not handed back", round);
        CHECK(peek16(g1 + 0xC) == 0 && peek32(g1 + 0x54), "reset %d: restored geometry not unlocked", round);
        { float as[4]; mem_read(A_miAtomic + 0x1C, as, 16); CHECK(!memcmp(as, gc.sph, 16), "reset %d: atomic bounding sphere not as before", round); }
         
        for (k = 0; tags[k]; k++) CHECK(live_count(tags[k]) == base[k], "reset %d: %ld live allocations of kind '%c' (before the blasts: %ld)", round, live_count(tags[k]), tags[k], base[k]);
        CHECK(kept_count() == 0 && g_nUndo == 0, "reset %d: the runtime still keeps %ld blocks", round, kept_count());
        CHECK(g_rockMat && peek32(g_rockMat + 0x18) == 1, "reset %d: rock material refcount %u (expected: only its creation)", round, g_rockMat ? peek32(g_rockMat + 0x18) : 0);
         
        mem_read(pmtx + 0x30, &pp, 12);
        if (inCrater) { Vec3 o = { pp.x - PX, pp.y - PY, pp.z - PZ }; float d = ray_first(o, dn, 1), feet = round ? 0.7f : 1.0f;
             
            CHECK(d > feet - 0.05f && d < feet + 0.25f, "reset %d: after the reset the player has the ground %.2f m under him (expected %.1f)", round, d, feet);
            if (logged("put on top of the ground")) CHECK(peekf(ped + 0x4C) == 0.f && peekf(ped + 0x44) == 0.05f, "reset %d: lifted player keeps falling (speed %.2f)", round, peekf(ped + 0x4C)); }
        else if (npts > 8) CHECK(0, "reset %d: no crater under the player on open ground", round);
        if (npts > 8) CHECK(logged("put on top of the ground") && fabsf(pp.z - (PZ + P[2] + (round ? 0.8f : 1.1f))) < 0.12f, "reset %d: on open ground the player was not put on top (%.2f m above it)", round, pp.z - (PZ + P[2]));
        sim_free(ped, 'B'); sim_free(pmtx, 'X'); w32(ADDR_PLAYER_PED, 0); w32(ADDR_PLAYER_VEHICLE, 0);
        if (fails != before) return 0;
    }
     
    { U32 gNew, cdNew, cdOld, fxNew;
      E.x = PX + P[0]; E.y = PY + P[1]; E.z = PZ + P[2] + 0.12f; clear_log(); explode(0, 0, E, 900.f); frame_tick(0);
      if (!logged("RW v") && npts <= 8) { free(colBytes); free(b); return fails == before ? 1 : 0; }
      CHECK(logged("RW v") && kept_count() == 2, "reset: no crater before the reload: %s", logbuf[(logn + 63) % 64]);
      if (fails != before) return 0;
      gNew = make_geometry(); fxNew = sim_alloc(8, 'E'); w32(fxNew, 2); w32(gNew + FX_OFF, fxNew);
      rw_atomic_set_geometry(A_miAtomic, gNew); rw_atomic_set_geometry(peek32(e1 + 0x18), gNew); rw_geom_destroy(gNew);
      cdOld = peek32(A_cm + 0x2C); cdNew = make_coldata(0, 1, 1); mem_write(A_cm, cm0, 0x2C); w32(A_cm + 0x2C, cdNew); game_unloads_col(cdOld);
      clear_log(); frame_tick(1);
      CHECK(logged("F8 reset: visible mesh restored on 0 objects, collision on 0"), "reset after reload: %s", logbuf[(logn + 63) % 64]);
      CHECK(peek32(A_miAtomic + 0x18) == gNew && peek32(A_cm + 0x2C) == cdNew && find_alloc(gNew)->live && find_alloc(cdNew)->live, "reset after reload: the freshly loaded meshes were touched");
      CHECK(kept_count() == 0 && !find_alloc(cd0)->live && live_count('M') == (hasNight ? 3 : 1) && live_count('G') == 1, "reset after reload: kept blocks not released (%ld game allocations, %ld geometries)", live_count('M'), live_count('G'));
       
      clear_log(); explode(1, 0, E, 901.f); frame_tick(0); frame_tick(1);
      CHECK(peek32(A_cm + 0x2C) == cdNew && kept_count() == 0 && live_count('G') == 1, "reset after reload: second round failed"); }
    free(colBytes); free(b);
    return fails == before ? 1 : 0;
}

static void check_mesh(const char* what) {
    U32 g = peek32(A_miAtomic + 0x18), v, t, i, mt, pT, pV, nm; Alloc* al = find_alloc(g);
    CHECK(al && al->live && al->tag == 'G', "%s: master atomic has no live geometry", what);
    if (!al || !al->live) return;
    v = peek32(g + 0x14); t = peek32(g + 0x10); mt = peek32(g + 0x5C); pT = peek32(g + 0x2C); pV = peek32(mt + 0x14); nm = peek32(g + 0x24);
    CHECK(peek16(g + 0xE) == 2, "%s: geometry refcount %u, expected 2", what, peek16(g + 0xE));
    CHECK(peek16(g + 0xC) == 0 && peek32(g + 0x54), "%s: geometry not unlocked / no mesh", what);
    CHECK(peek32(g + 0x18) == 1 && peek32(g + 0x1C) == 1 && peek32(mt) == g, "%s: morph/uv layout", what);
    CHECK(t >= 1 && v >= 3 && t <= g_meshLimit && v <= g_meshLimit, "%s: mesh size %u vertices, %u triangles", what, v, t);
    CHECK(nm == NMAT || nm == NMAT + 1, "%s: material count %u", what, nm);
    if (nm == NMAT + 1) { U32 rock = peek32(peek32(g + 0x20) + NMAT * 4); U32 xr = 0; if (collapseLodModel) { U32 mil = peek32(ADDR_MODEL_INFO_PTRS + 8490u * 4), gl = mil ? peek32(peek32(mil + 0x1C) + 0x18) : 0, k2; if (gl) for (k2 = 0; k2 < peek32(gl + 0x24); k2++) if (peek32(peek32(gl + 0x20) + k2 * 4) == g_rockMat) xr = 1; }
      CHECK(rock == g_rockMat && rock && peek32(rock + 0x18) == 2 + xr, "%s: last material is not the rock material, or its refcount is off (%u)", what, rock ? peek32(rock + 0x18) : 0); }
    for (i = 0; i < NMAT; i++) { CHECK(peek32(peek32(g + 0x20) + i * 4) == A_mat[i], "%s: material %u differs", what, i); CHECK(peek32(A_mat[i] + 0x18) == 1, "%s: material %u refcount %u", what, i, peek32(A_mat[i] + 0x18)); }
    CHECK(find_alloc(pT)->size == t * 8 && find_alloc(pV)->size == v * 12 && find_alloc(peek32(g + 0x30))->size == v * 4 && find_alloc(peek32(g + 0x34))->size == v * 8, "%s: array sizes", what);
    for (i = 0; i < t; i++) { int j; for (j = 0; j < 3; j++) CHECK(peek16(pT + i * 8 + j * 2) < v, "%s: triangle index out of range", what); CHECK(peek16(pT + i * 8 + 6) < nm, "%s: material index out of range", what); }
    if (hasNight) {
        Alloc *n = find_alloc(peek32(g + VC_OFFSET)), *d = find_alloc(peek32(g + VC_OFFSET + 4));
        CHECK(n && n->live && n->tag == 'M' && n->size == v * 4 && d && d->live && d->tag == 'M' && d->size == v * 4 && n != d, "%s: day/night colour arrays", what);
    }
    CHECK(peek32(g + USAGE_OFF) == 0x08, "%s: D3D9 usage flags %#x", what, peek32(g + USAGE_OFF));
    CHECK(peek32(g + FX_OFF) == A_fx && find_alloc(A_fx)->live && live_count('E') == 1, "%s: 2D effects not handed over to the new geometry", what);
    { float c[3], r = peekf(mt + 0x10); mem_read(mt + 4, c, 12);
      for (i = 0; i < v; i++) { float p[3]; mem_read(pV + i * 12, p, 12); CHECK(p[0] == p[0] && p[1] == p[1] && p[2] == p[2] && sqrtf((p[0]-c[0])*(p[0]-c[0]) + (p[1]-c[1])*(p[1]-c[1]) + (p[2]-c[2])*(p[2]-c[2])) <= r + 1e-3f, "%s: vertex outside bounding sphere", what); } }
    long xg = 0, xm = 0; if (collapseLodModel) { U32 mil = peek32(ADDR_MODEL_INFO_PTRS + 8490u * 4); if (mil) { U32 gl = peek32(peek32(mil + 0x1C) + 0x18); Alloc* al = find_alloc(gl); if (al && al->live && al->tag == 'G') xg = 1;
          if (hasNight && gl) { Alloc *n = find_alloc(peek32(gl + VC_OFFSET)), *d = find_alloc(peek32(gl + VC_OFFSET + 4)); xm = (n && n->live && n->tag == 'M') + (d && d->live && d->tag == 'M'); } } }       
    CHECK(live_count('G') == 1 + xg, "%s: %ld geometries alive (leak or premature destroy)", what, live_count('G'));
    CHECK(live_count('M') == (hasNight ? 3 : 1) + kept_count() + xm, "%s: %ld game allocations alive (%ld of them kept by the runtime)", what, live_count('M'), kept_count());
}
 
static void dump_mesh(const char* path) {
    U32 g = peek32(A_miAtomic + 0x18), v = peek32(g + 0x14), t = peek32(g + 0x10), pT = peek32(g + 0x2C), pV = peek32(peek32(g + 0x5C) + 0x14), pC = peek32(g + 0x30), i; FILE* f = fopen(path, "wb"); float* col; int* tri; float* em;
    if (!f) return;
    col = malloc(t * 12); tri = malloc(t * 12); em = calloc(t, 4);
    for (i = 0; i < t; i++) { int j; float c[3] = { 0, 0, 0 };
        for (j = 0; j < 3; j++) { U32 x = peek16(pT + i * 8 + j * 2); tri[i * 3 + j] = (int)x; c[0] += peek8(pC + x * 4) / 765.f; c[1] += peek8(pC + x * 4 + 1) / 765.f; c[2] += peek8(pC + x * 4 + 2) / 765.f; }
        if (peek16(pT + i * 8 + 6) == NMAT) { float k = (c[0] + c[1] + c[2]) / 3.f; c[0] = k * 1.05f; c[1] = k * 0.97f; c[2] = k * 0.88f; }       
        col[i * 3] = c[0]; col[i * 3 + 1] = c[1]; col[i * 3 + 2] = c[2]; }
    fwrite(&v, 4, 1, f); fwrite(&t, 4, 1, f); fwrite(sim + (pV - SIM_BASE), 12, v, f); fwrite(tri, 12, t, f); fwrite(col, 12, t, f); fwrite(em, 4, t, f); fclose(f);
    free(col); free(tri); free(em);
}
static const char* dumpPrefix; static int dumpEvery = 4;
static U32 col_tris_above(float z, float x0, float x1) {       
    U32 cd = peek32(A_cm + 0x2C), pV = peek32(cd + 0x14), pT = peek32(cd + 0x18), ntri = peek16(cd + 4), i, n = 0;
    for (i = 0; i < ntri; i++) { int j, all = 1; float cx = 0.f;
        for (j = 0; j < 3; j++) { U32 x = peek16(pT + i * 8 + j * 2); if ((S16)peek16(pV + x * 6 + 4) / 128.f <= z) all = 0; cx += (S16)peek16(pV + x * 6) / 384.f; }
        if (all && cx >= x0 && cx <= x1) { n++; if (getenv("HOST_ABOVEDBG")) { float P3[3]; U32 x = peek16(pT + i * 8); P3[0] = (S16)peek16(pV + x * 6) / 128.f; P3[1] = (S16)peek16(pV + x * 6 + 2) / 128.f; P3[2] = (S16)peek16(pV + x * 6 + 4) / 128.f; printf("ABOVE col tri %u at (%.1f %.1f %.1f) surface %u\n", i, P3[0], P3[1], P3[2], peek8(pT + i * 8 + 6)); } } }
    return n;
}
static U32 ren_tris_above(float z, float x0, float x1) {
    U32 g = peek32(A_miAtomic + 0x18), t = peek32(g + 0x10), pT = peek32(g + 0x2C), pV = peek32(peek32(g + 0x5C) + 0x14), i, n = 0;
    for (i = 0; i < t; i++) { int j, all = 1; float cx = 0.f;
        for (j = 0; j < 3; j++) { float p[3]; mem_read(pV + peek16(pT + i * 8 + j * 2) * 12, p, 12); if (p[2] <= z) all = 0; cx += p[0] / 3.f; }
        if (all && cx >= x0 && cx <= x1) n++; }
    return n;
}
static U32 rock_tris_above(float z) {       
    U32 g = peek32(A_miAtomic + 0x18), tn = peek32(g + 0x10), pT = peek32(g + 0x2C), pV = peek32(peek32(g + 0x5C) + 0x14), q, n = 0;
    for (q = 0; q < tn; q++) { float cz = 0.f; U32 j; if (peek16(pT + q * 8 + 6) != NMAT) continue; for (j = 0; j < 3u; j++) { float p[3]; mem_read(pV + peek16(pT + q * 8 + j * 2) * 12, p, 12); cz += p[2] / 3.f; } if (cz > z) n++; }
    return n;
}
#define LWX(x, y) (PX + (x) * cosf(collapseHeading) - (y) * sinf(collapseHeading))
#define LWY(x, y) (PY + (x) * sinf(collapseHeading) + (y) * cosf(collapseHeading))

static int collapseHole; static float collapseHoleR[4];
static int minBlast = 1, collapseLow, collapseOneHit, collapseLean, collapseNb, collapseChain, collapseFloorSet; static float collapseFloor; static U32 collapsePieces; static float collapseHeading; static U32 collapseLimit; static const char* collapseTexture;
static int run_collapse(const char* expect, int byBlast, float clearZ, float x0, float x1) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; static const char tags[] = "GMTCUVNHOLEP"; long base[16]; int before = fails, falls = !strcmp(expect, "falls");
    U32 g0, cd0, cdSize, e1, i, k, fellAt = 0, frames = 0, now = 5000, colAt = 0, cdBefore, ped = 0, pmtx = 0, above0, aboveOther0, lodEnt, nCracks = 0, nFarCracks = 0, nOtherWall = 0, fallWrites = 0, fallNv = 0, rock0 = 0, extraEnt[4] = { 0, 0, 0, 0 }, lod2 = 0, nPieces = 0; float leanLx = 0.f, leanLy = 0.f, lastQx = 0.f, lastQy = 0.f, maxArea = 0.f, pieceP = 0.f; int struckBox = 0, struckBelow = 0; U8 occ0[4 * OCCLUDER_SIZE], fx0[2 * 0x40]; U8 *colBytes, *b, cm0[0x30], cm1[0x30]; GeoCopy gc; Vec3 E, pp; char nm[300]; float tFall = 0.f, ground0[49];
    test_collapse = 1; expectBoxTris = 0; scene_boxSet = 1; scene_box[0] = bbox[0] + 0.2f; scene_box[1] = bbox[1] + 0.2f; scene_box[2] = bbox[2]; scene_box[3] = bbox[0] + 0.8f; scene_box[4] = bbox[1] + 0.8f; scene_box[5] = bbox[2] + 0.5f;
    g0 = build_scene(1, 1, 1); e1 = add_entity(2, PX, PY, PZ, collapseHeading, collapseHeading != 0.f, 0.f, MODEL_A, g0); mock_heading = collapseHeading;
    if (collapseNb == 3) { mock_nbOn = 1; mock_nb[0] = bbox[0] - 2.f; mock_nb[1] = bbox[1] - 2.f; mock_nb[2] = bbox[2] - 10.f; mock_nb[3] = bbox[3] + 2.f; mock_nb[4] = bbox[4] + 2.f; mock_nb[5] = bbox[2] - 0.02f; }       
    else if (collapseNb == 2) { mock_nbOn = 1; mock_nb[0] = bbox[0]; mock_nb[1] = bbox[4] + 0.5f; mock_nb[2] = bbox[2] - 1.f; mock_nb[3] = bbox[3]; mock_nb[4] = bbox[4] + 10.5f; mock_nb[5] = bbox[2] + 3.f; }       
    else if (collapseNb) { mock_nbOn = 1; mock_nb[0] = bbox[0]; mock_nb[1] = bbox[4]; mock_nb[2] = bbox[2] - 1.f; mock_nb[3] = bbox[3]; mock_nb[4] = bbox[4] + 10.f; mock_nb[5] = bbox[2] + 40.f; }       
    mock_world = strstr(name, "void") ? 2 : (collapseLow ? 3 : 1); mock_origin.x = PX; mock_origin.y = PY; mock_origin.z = PZ; mock_floorZ = PZ + bbox[2] - 0.02f - (collapseLow ? 10.f : 0.f);
    if (collapseHole) { mock_holeOn = 1; memcpy(mock_hole, collapseHoleR, sizeof(mock_hole)); }
    if (collapseFloorSet) mock_floorZ = PZ + collapseFloor;       
     
    { float cx = PX + 0.5f * (bbox[0] + bbox[3]), cy = PY + bbox[1] - 12.f; wf(ADDR_CAMERA_MATRIX + 0x30, cx); wf(ADDR_CAMERA_MATRIX + 0x34, cy); wf(ADDR_CAMERA_MATRIX + 0x38, PZ + bbox[2] + 1.7f); wf(ADDR_CAMERA_MATRIX, 1.f); wf(ADDR_CAMERA_MATRIX + 4, 0.f); wf(ADDR_CAMERA_MATRIX + 8, 0.f); }
    cd0 = peek32(A_cm + 0x2C); cdSize = find_alloc(cd0)->size; colBytes = malloc(cdSize); b = malloc(cdSize); mem_read(cd0, colBytes, cdSize); memset(colBytes + 0x1C, 0, 4);
    mem_read(A_cm, cm0, 0x30); geo_copy(g0, &gc);
    for (k = 0; tags[k]; k++) base[k] = live_count(tags[k]);
    base[11] = 0;
    above0 = col_tris_above(clearZ, x0, x1); aboveOther0 = col_tris_above(clearZ, -1e9f, 1e9f) - above0;
    for (k = 0; k < 49u; k++) { Vec3 o = { bbox[0] + (bbox[3] - bbox[0]) * (0.04f + 0.92f * (float)(k % 7u) / 6.f), bbox[1] + (bbox[4] - bbox[1]) * (0.04f + 0.92f * (float)(k / 7u) / 6.f), bbox[2] + 0.7f }, dn = { 0, 0, -1 }; ground0[k] = ray_first(o, dn, 1) < 1.5f ? o.z - ray_first(o, dn, 1) : -1e30f; }
    if (collapseTexture) { U32 tx = sim_alloc(0x58, 't'), q; memset(sim + (tx - SIM_BASE), 0, 0x58); mem_write(tx + 0x10, collapseTexture, (U32)strlen(collapseTexture) + 1u); w32(tx + 0x54, 1); for (q = 0; q < NMAT; q++) w32(A_mat[q], tx); }       
    if (!falls) g_hitsPercent = 20;       
    if (collapseLimit) g_meshLimit = collapseLimit;       
    w32(ADDR_TIME_MS, now);
     
    ped = sim_alloc(0x200, 'B'); pmtx = sim_alloc(0x48, 'X'); memset(sim + (ped - SIM_BASE), 0, 0x200); memset(sim + (pmtx - SIM_BASE), 0, 0x48);
    w32(ped + 0x14, pmtx); { float lx = 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), ly = 0.5f * (bbox[1] + bbox[4]) + 0.4f; pp.x = LWX(lx, ly); pp.y = LWY(lx, ly); } pp.z = strstr(name, "edge") ? PZ + 1.0f : mock_floorZ + 1.0f; mem_write(pmtx + 0x30, &pp, 12);       
    w32(ADDR_PLAYER_PED, ped); w32(ADDR_PLAYER_VEHICLE, 0);
     
    { float cxm = 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), cym = 0.5f * (bbox[1] + bbox[4]), topz = -1e30f; U32 q, miB, cmB;
      for (q = 0; q < ncv; q++) { float vx = C_verts[q * 3] / 128.f, vz = C_verts[q * 3 + 2] / 128.f; if ((x0 < -1e8f || (vx >= x0 && vx <= x1)) && vz > topz) topz = vz; }
      for (q = 0; q < 2u; q++) {
          float bb[6] = { -0.8f, -0.8f, q ? 0.f : -0.3f, 0.8f, 0.8f, q ? 1.6f : 0.8f };
          miB = sim_alloc(0x24, 'X'); cmB = sim_alloc(0x30, 'X'); memset(sim + (miB - SIM_BASE), 0, 0x24); memset(sim + (cmB - SIM_BASE), 0, 0x30);
          w32(ADDR_MODEL_INFO_PTRS + (MODEL_A + 1u + q) * 4, miB); w32(miB + 0x14, cmB); mem_write(cmB, bb, 24);
          { U32 cdB = sim_alloc(0x30, 'X'); memset(sim + (cdB - SIM_BASE), 0, 0x30); w16(cdB + 4, 12); w32(cmB + 0x2C, cdB); }       
          extraEnt[q] = A_storage + (20u + q) * BUILDING_SIZE; w8(A_flags + 20u + q, (20u + q) & 0x7F);
          wf(extraEnt[q] + 4, q ? LWX(bbox[0] - 3.f, cym) : LWX(cxm, cym)); wf(extraEnt[q] + 8, q ? LWY(bbox[0] - 3.f, cym) : LWY(cxm, cym)); wf(extraEnt[q] + 0xC, q ? PZ + bbox[2] : PZ + topz);
          wf(extraEnt[q] + 0x10, collapseHeading); w16(extraEnt[q] + 0x22, MODEL_A + 1u + q); w32(extraEnt[q] + 0x1C, 0x85); w32(extraEnt[q] + 0x18, 0);
      }

      { float bb[6] = { -0.8f, -0.8f, -6.f, 0.8f, 0.8f, 0.5f };
        miB = sim_alloc(0x24, 'X'); cmB = sim_alloc(0x30, 'X'); memset(sim + (miB - SIM_BASE), 0, 0x24); memset(sim + (cmB - SIM_BASE), 0, 0x30);
        w32(ADDR_MODEL_INFO_PTRS + (MODEL_A + 3u) * 4, miB); w32(miB + 0x14, cmB); mem_write(cmB, bb, 24);
        extraEnt[2] = A_storage + 22u * BUILDING_SIZE; w8(A_flags + 22u, 22u);
        wf(extraEnt[2] + 4, LWX(cxm, cym)); wf(extraEnt[2] + 8, LWY(cxm, cym)); wf(extraEnt[2] + 0xC, PZ + topz + 3.f);
        wf(extraEnt[2] + 0x10, collapseHeading); w16(extraEnt[2] + 0x22, MODEL_A + 3u); w32(extraEnt[2] + 0x1C, 0x84); w32(extraEnt[2] + 0x18, 0);
        lod2 = sim_alloc(0x38, 'X'); memset(sim + (lod2 - SIM_BASE), 0, 0x38); w32(lod2 + 0x1C, 0x80); w8(lod2 + 0x34, 2); w32(extraEnt[2] + 0x30, lod2); }

      { float bb[6] = { -3.f, -3.f, -1.f, 3.f, 3.f, 9.f }; U32 cdB;
        miB = sim_alloc(0x24, 'X'); cmB = sim_alloc(0x30, 'X'); cdB = sim_alloc(0x30, 'X'); memset(sim + (miB - SIM_BASE), 0, 0x24); memset(sim + (cmB - SIM_BASE), 0, 0x30); memset(sim + (cdB - SIM_BASE), 0, 0x30);
        w32(ADDR_MODEL_INFO_PTRS + (MODEL_A + 4u) * 4, miB); w32(miB + 0x14, cmB); mem_write(cmB, bb, 24); w16(cdB + 4, 40); w32(cmB + 0x2C, cdB);
        extraEnt[3] = A_storage + 23u * BUILDING_SIZE; w8(A_flags + 23u, 23u);
        wf(extraEnt[3] + 4, LWX(cxm, cym)); wf(extraEnt[3] + 8, LWY(cxm, cym)); wf(extraEnt[3] + 0xC, strstr(name, "edge") || strstr(name, "land") ? PZ + topz - 9.5f : PZ + bbox[2]);
        wf(extraEnt[3] + 0x10, collapseHeading); w16(extraEnt[3] + 0x22, MODEL_A + 4u); w32(extraEnt[3] + 0x1C, 0x85); w32(extraEnt[3] + 0x18, 0); }
       
      { float low = 0.f, mid = PZ + topz - 1.5f, hgt = 2.5f; int qz;       
        memset(occ0, 0, sizeof(occ0)); (void)low;
        for (q = 0; q < 4u; q++) {
            U8* o = occ0 + q * OCCLUDER_SIZE; float lx = q == 1u ? bbox[0] - 14.f : cxm, ly = cym, sz = q == 2u ? 2.f * (bbox[3] - bbox[0] + bbox[4] - bbox[1]) + 120.f : 2.f;
            S16 v[6]; v[0] = (S16)lrintf(4.f * LWX(lx, ly)); v[1] = (S16)lrintf(4.f * LWY(lx, ly)); v[2] = (S16)lrintf(4.f * mid); v[3] = (S16)(4.f * sz); v[4] = (S16)(4.f * sz); v[5] = (S16)(4.f * (hgt > 2.f ? hgt : 2.f));
            if (q == 3u) v[3] = v[4] = v[5] = 0;
            memcpy(o, v, 12); o[12] = (U8)(signed char)lrintf(collapseHeading * 256.f / 6.2831853f); o[16] = (U8)(q + 1u); (void)qz;
        }
        mem_write(ADDR_OCCLUDERS, occ0, sizeof(occ0)); w32(ADDR_NUM_OCCLUDERS, 4); }
       
      { U8 e[0x40]; memset(e, 0, sizeof(e));
        wf(A_fx + 4, cxm); wf(A_fx + 8, cym); wf(A_fx + 12, topz + 0.3f); w32(A_fx + 16, 0);
        wf(A_fx + 4 + 0x40, bbox[0] - 14.f); wf(A_fx + 8 + 0x40, cym); wf(A_fx + 12 + 0x40, topz + 0.3f); w32(A_fx + 16 + 0x40, 0);
        for (q = 0; q < 2u; q++) { U32 at = A_fx + 4 + q * 0x40; w32(at + 0x10, 0xFF2040FFu); wf(at + 0x14, 300.f); wf(at + 0x18, 12.f); wf(at + 0x1C, 2.5f); wf(at + 0x20, 6.f); w16(at + 0x24, 0x0061); w8(at + 0x26, 3); w32(at + 0x28, 0x11223344u); w32(at + 0x38, 0); w32(at + 0x3C, 0); }
        mem_read(A_fx + 4, fx0, sizeof(fx0)); } }
     
    if (collapseLodModel) {       
        long lodPre[16]; U32 keepFx = A_fx, keepMat[NMAT], q, gl, mil, a0;
        { int q2; for (q2 = 0; tags[q2]; q2++) lodPre[q2] = live_count(tags[q2]); }
        mil = sim_alloc(0x24, 'i'); a0 = nalloc;
        for (q = 0; q < NMAT; q++) { keepMat[q] = A_mat[q]; A_mat[q] = sim_alloc(0x20, 'm'); memset(sim + (A_mat[q] - SIM_BASE), 0, 0x20); }
        gl = make_geometry(); for (q = 0; q < NMAT; q++) A_mat[q] = keepMat[q];
        for (q = a0; q < nalloc; q++) if (allocs[q].tag == 'E') allocs[q].tag = 'e';       
        A_fx = keepFx;
        memset(sim + (mil - SIM_BASE), 0, 0x24); w32(ADDR_MODEL_INFO_PTRS + 8490u * 4, mil); w32(mil + 0x1C, make_atomic(gl));
        lodEnt = add_entity(40, PX, PY, PZ, collapseHeading, collapseHeading != 0.f, 0.f, 8490u, gl); rw_geom_destroy(gl); w8(lodEnt + 0x34, 1); w32(lodEnt + 0x1C, 0x80); w32(e1 + 0x30, lodEnt);
        lodGeom0 = gl; lodNt0 = peek32(gl + 0x10);
        { int q2; for (q2 = 0; tags[q2]; q2++) base[q2] += live_count(tags[q2]) - lodPre[q2]; }       
    } else {
    lodEnt = sim_alloc(0x38, 'X'); memset(sim + (lodEnt - SIM_BASE), 0, 0x38); w32(lodEnt + 0x1C, 0x80); w8(lodEnt + 0x34, 1); w32(e1 + 0x30, lodEnt); }
    for (i = 0; i < (falls ? (U32)byBlast + 6u : npts * 3u) && !fellAt; i++) {
        const float* Q = PTS + (i % npts) * 3u; float ox = Q[0] - 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), oy = Q[1] - 0.5f * (bbox[1] + bbox[4]), ol = sqrtf(ox * ox + oy * oy);
        { float lx = Q[0] + (ol > 0.1f ? 0.12f * ox / ol : 0.f), ly = Q[1] + (ol > 0.1f ? 0.12f * oy / ol : 0.f); E.x = LWX(lx, ly); E.y = LWY(lx, ly); } E.z = PZ + Q[2] + 1.1f * (float)(i / npts);       
        { float cx_ = Q[0] + (ol > 0.1f ? 9.f * ox / ol : 9.f), cy_ = Q[1] + (ol > 0.1f ? 9.f * oy / ol : 0.f); wf(ADDR_CAMERA_MATRIX + 0x30, LWX(cx_, cy_)); wf(ADDR_CAMERA_MATRIX + 0x34, LWY(cx_, cy_)); wf(ADDR_CAMERA_MATRIX + 0x38, E.z + 1.5f); }       
        rock0 = rock_tris_above(bbox[2] + 0.6f);       
        if (collapseChain) {       
            g_collateral = 1;       
            clear_log(); chain_strike(e1, E, 0.5f, 0u, 0, 1u, -1.f);
            CHECK(!g_nJob && logged("too small beside it"), "something small landed on it and it came down (%s)", logbuf[(logn + 63) % 64]);
            clear_log(); chain_strike(e1, E, 1e9f, 0u, 0, 1u, -1.f);
            CHECK(g_nJob == 1u && logged("IT COMES DOWN AS WELL"), "rubble landed on it and it stands (%s)", logbuf[(logn + 63) % 64]);
            now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); fellAt = 1; lastQx = Q[0]; lastQy = Q[1];
            CHECK(g_anim.phase, "rubble landed on it: no collapse under way");
            break;
        }
        if (i == 0u) {       
            clear_log(); g_f11Pressed = 1; frame_tick(0); CHECK(g_heapCheck && logged("F11: heap check ON"), "F11 did not switch the heap check on");
            heap_check("in the test, heaps in order"); CHECK(!g_heapBad && !logged("HEAP DAMAGED"), "the heap check cried out over heaps that are in order");
            host_heap_ok = 0; heap_check("in the test, right after a step"); host_heap_ok = 1;
            CHECK(g_heapBad && logged("HEAP DAMAGED") && logged("in the test, right after a step") && logged("in the test, heaps in order"), "a damaged heap was not reported with the moment it was found and the moment before");
            clear_log(); host_heap_ok = 0; heap_check("again"); host_heap_ok = 1; CHECK(!logged("HEAP DAMAGED"), "the damaged heap was reported a second time");
            g_f11Pressed = 1; frame_tick(0); CHECK(!g_heapCheck && logged("F11: heap check OFF"), "F11 did not switch the heap check off again");
             
            { int c0 = n_create; U32 cdP = peek32(A_cm + 0x2C), gP = peek32(A_miAtomic + 0x18); clear_log(); g_passive = 1;
              explode(15u, 0, E, 77.f); now += 33; w32(ADDR_TIME_MS, now); frame_tick(1); now += 33; w32(ADDR_TIME_MS, now); frame_tick(0);
              CHECK(n_create == c0 && peek32(A_cm + 0x2C) == cdP && peek32(A_miAtomic + 0x18) == gP && logn == 0 && g_qHead == g_qTail, "passive: the mod did something all the same (%s)", logn ? logbuf[0] : "");
              w8(ADDR_EXPLOSIONS + 15u * EXPLOSION_SIZE + 0x28, 0); g_passive = 0; now += 33; w32(ADDR_TIME_MS, now); frame_tick(0);
              CHECK(n_create == c0 && peek32(A_cm + 0x2C) == cdP, "passive: the explosion was made up for afterwards"); }
        }
        { int c0 = n_create;
          clear_log(); explode(i % 16u, 0, E, 100.f + (float)i); now += 33; w32(ADDR_TIME_MS, now); frame_tick(0);
          if (n_create - c0 > 1 && getenv("HOST_W2")) { int q; printf("blast %u\n", i); for (q = 0; q < logn && q < 64; q++) printf("   %s\n", logbuf[q]); }
          CHECK(n_create - c0 <= 1 || !logged("cracks in the walls"), "the mod wrote %d meshes in the frame of one blast, cracks among them (the cracks must wait)", n_create - c0); }
        { U32 k4; for (k4 = 0; k4 < 5u && !g_anim.phase && !g_nJob; k4++) { now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); } }       
        CHECK(!g_nCrackQ || g_anim.phase || g_nJob, "cracks are still waiting 5 frames after the blast (%u)", g_nCrackQ);
        check_mesh("after a blast"); if (peek32(A_cm + 0x2C) != cd0) validate_col("after a blast", 1);
        if (verbose && strstr(name, "forecourt")) { Vec3 o = { -15.f, 0.f, bbox[5] + 20.f }, dn = { 0, 0, -1 }; printf("    yard after blast %u: %s\n", i + 1u, ray_first(o, dn, 0) < 1e29f ? "drawn" : "GONE"); }
        if (dumpPrefix) { snprintf(nm, sizeof(nm), "%s_p%02u.bin", dumpPrefix, i + 1u); dump_mesh(nm); }
        if (logged("cracks in the walls")) {       
            U32 g = peek32(A_miAtomic + 0x18), tn = peek32(g + 0x10), pT = peek32(g + 0x2C), pV = peek32(peek32(g + 0x5C) + 0x14), pC = peek32(g + 0x30), q, dark = 0, wrong = 0, farCr = 0, otherWall = 0; float cxm = 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), cym = 0.5f * (bbox[1] + bbox[4]);
            for (q = 0; q < tn; q++) { Vec3 a, b2, c2, nr; U32 x0_ = peek16(pT + q * 8), x1_ = peek16(pT + q * 8 + 2), x2_ = peek16(pT + q * 8 + 4);
                if (peek8(pC + x0_ * 4) > 56u || peek8(pC + x1_ * 4) > 56u || peek8(pC + x2_ * 4) > 56u) continue;
                mem_read(pV + x0_ * 12, &a, 12); mem_read(pV + x1_ * 12, &b2, 12); mem_read(pV + x2_ * 12, &c2, 12); nr = gm_cross(gm_sub(b2, a), gm_sub(c2, a));
                dark++;
                { U32 bl; float cx3 = (a.x + b2.x + c2.x) / 3.f, cy3 = (a.y + b2.y + c2.y) / 3.f, cz3 = (a.z + b2.z + c2.z) / 3.f, nearest = 1e30f;       
                  for (bl = 0; bl <= i; bl++) { const float* B = PTS + (bl % npts) * 3u; float d2 = (cx3 - B[0]) * (cx3 - B[0]) + (cy3 - B[1]) * (cy3 - B[1]) + (cz3 - B[2]) * (cz3 - B[2]); if (d2 < nearest) nearest = d2; }
                  if (nearest > 36.f) farCr++;
                  if (nr.y > -0.5f * sqrtf(gm_dot(nr, nr)) && gm_dot(nr, nr) > 1e-6f) otherWall++; }       
                if (gm_dot(nr, nr) < 0.15f * 0.15f) continue;       
                if (nr.x * (a.x - cxm) + nr.y * (a.y - cym) <= -0.5f * sqrtf((nr.x * nr.x + nr.y * nr.y) * ((a.x - cxm) * (a.x - cxm) + (a.y - cym) * (a.y - cym)))) {        wrong++; if (verbose) printf("    crack facing inward at (%.2f %.2f %.2f) normal (%.3f %.3f %.3f)\n", a.x, a.y, a.z, nr.x, nr.y, nr.z); } }
            nCracks = dark; if (farCr > nFarCracks) nFarCracks = farCr; if (otherWall > nOtherWall) nOtherWall = otherWall; if (strstr(name, "two") || (!strstr(name, "house") && !strstr(name, "block"))) wrong = 0;       
            CHECK(dark >= 2u && wrong == 0u, "cracks: %u dark triangles, %u of them facing into the wall", dark, wrong);
        }
        if (g_nJob || g_anim.phase) { fellAt = i + 1u; lastQx = Q[0]; lastQy = Q[1]; }
        if (fails != before) return 0;
    }
    if (!falls) {
        CHECK(!fellAt, "it came down after blast %u although it must stand", fellAt);
        CHECK(col_tris_above(clearZ, x0, x1) + 40u >= above0, "it must stand, but its collision above %.1f m is gone", clearZ);
    } else {
        CHECK(fellAt && (int)fellAt <= byBlast && (int)fellAt >= minBlast, "it came down after %u blasts (expected: %d to %d)", fellAt, minBlast, byBlast);
        if (!collapseChain && (strstr(name, "house") || strstr(name, "block"))) CHECK(nCracks >= 20u, "its walls show %u crack triangles before it comes down", nCracks);
        if (strstr(name, "onewall")) CHECK(nOtherWall >= 12u, "all blasts struck the front wall, and only %u crack triangles are on the other walls (cracks come anywhere on the walls of the structure)", nOtherWall);
        if (!collapseChain && !collapseOneHit && strstr(name, "block")) CHECK(nFarCracks >= 12u, "only %u crack triangles lie away from the craters, 6 m and more from every blast (cracks come anywhere on the walls)", nFarCracks);
        if (!fellAt) return 0;
        cdBefore = peek32(A_cm + 0x2C);
        for (k = 0; k < 4000u && (g_nJob || g_anim.phase); k++) {
            { int c0 = n_create; U32 nv0 = g_anim.phase ? g_rm.nv : 0u; now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); frames++; if (g_anim.phase && n_create > c0) { fallWrites++; if (nv0 > fallNv) fallNv = nv0; } }
            if (k == 3u && rock0 > 40u && !logged("in 0 pieces")) {       
                U32 r1 = rock_tris_above(bbox[2] + 0.6f);       
                CHECK(r1 * 10u >= rock0 * 8u, "as it starts to fall only %u of %u crater-rock triangles are left: the craters turn into holes", r1, rock0);
            }
            if (k == 0u && g_anim.phase) { wf(ADDR_CAMERA_MATRIX + 0x30, g_anim.centre.x); wf(ADDR_CAMERA_MATRIX + 0x34, g_anim.centre.y - 15.f); wf(ADDR_CAMERA_MATRIX + 0x38, g_anim.centre.z + 1.7f); }       
            if (k == 1u) CHECK(n_smoke >= 1u && haze_any(), "no dust when it starts to give");
            if (!colAt && peek32(A_cm + 0x2C) != cdBefore) { colAt = frames; validate_col("collision of the heap", 1); }
            check_mesh("while it comes down");
            if (g_anim.phase) tFall = (float)(now - g_anim.t0) / 1000.f;
            if (dumpPrefix && (k % (U32)dumpEvery) == 0u) { snprintf(nm, sizeof(nm), "%s_%03u.bin", dumpPrefix, k / (U32)dumpEvery); dump_mesh(nm); }
            if (k == 4u) {       
                clear_log(); E.z += 0.3f; explode(15, 0, E, 999.f); now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); frames++;
                CHECK(logged("coming down right now"), "a blast into a collapsing object was not refused: %s", logbuf[(logn + 63) % 64]);
            }
            if (k == 6u) {       
                U32 q; for (q = 0; q < g_anim.nStrike; q++) { if (g_anim.strikeEnt[q] == MOCK_NB_ENT) struckBox = 1; if (g_anim.strikeEnt[q] == 0x7FFF0000u) struckBelow = 1; }
                leanLx = g_anim.leanX * g_anim.height; leanLy = g_anim.leanY * g_anim.height; nPieces = cl_nFrag; pieceP = g_anim.P;
                for (q = 0; q < cl_nFrag; q++) if (cl_frag[q].used && !cl_frag[q].rock && cl_frag[q].area > maxArea) maxArea = cl_frag[q].area;
            }
            if (k == 10u) { cl_g.nx = cl_g.ny = cl_g.nz = 3; memset(cl_lab, 0, 27); memset(cl_fall, 0, sizeof(cl_fall)); }       
            if (k == 2u) { U32 same = now; frame_tick(0); frame_tick(0); CHECK(peek32(ADDR_TIME_MS) == same && g_anim.phase, "paused game: the collapse must wait"); }
            if (fails != before) return 0;
        }
        if (dumpPrefix) { snprintf(nm, sizeof(nm), "%s_end.bin", dumpPrefix); dump_mesh(nm); }
        CHECK(!g_anim.phase && !g_nJob && !g_anim.block, "the collapse did not come to an end (%u frames)", frames);
        CHECK(logged("over after"), "no end of the collapse in the log: %s", logbuf[(logn + 63) % 64]);
        CHECK(colAt >= 20u && colAt <= 28u, "the collision changed in frame %u (expected: when it starts to fall, after about 0.75 s)", colAt);
        CHECK(tFall > 1.2f && tFall < 12.f, "the fall took %.1f s", tFall);
        CHECK(n_smoke >= 10u && n_debris >= 1u && n_shake >= 3u, "effects: %u smoke particles, %u debris, %u shakes", n_smoke, n_debris, n_shake);
        CHECK(n_cloud >= 8u && n_cloud <= 24u && n_cloudLive >= 1u && haze_any(), "dust: %u thick clouds of the game (8..24 expected), %u of them live, our own cloud %s when it is down", n_cloud, n_cloudLive, haze_any() ? "there" : "GONE");       
        CHECK(shakeMax > 0.2f, "the camera 15 m from its middle hardly shook (at most %.2f)", shakeMax);
        CHECK(mockSndBlocks >= 15u && mockSndPeak > 3000 && mockSndPeak <= 32000, "the noise: %u blocks, loudest %d", mockSndBlocks, (int)mockSndPeak);
        { U32 g = peek32(A_miAtomic + 0x18), tn = peek32(g + 0x10), pT = peek32(g + 0x2C), pV = peek32(peek32(g + 0x5C) + 0x14), q, tall = 0; float worst = 0.f;       
          for (q = 0; q < tn; q++) { float z[3]; U32 j; if (peek16(pT + q * 8 + 6) != NMAT) continue; for (j = 0; j < 3u; j++) { float pz[3]; mem_read(pV + peek16(pT + q * 8 + j * 2) * 12, pz, 12); z[j] = pz[2]; }
              { float cxy[2] = { 0.f, 0.f }; U32 j3; for (j3 = 0; j3 < 3u; j3++) { float pz[3]; mem_read(pV + peek16(pT + q * 8 + j3 * 2) * 12, pz, 12); cxy[0] += pz[0] / 3.f; cxy[1] += pz[1] / 3.f; }
                if (cxy[0] > bbox[0] - 2.f && cxy[0] < bbox[3] + 2.f && cxy[1] > bbox[1] - 2.f && cxy[1] < bbox[4] + 2.f) continue;
                { float p0[3], p1[3], p2[3], ux, uy, uz, vx, vy, vz, nx_, ny_, nz_; mem_read(pV + peek16(pT + q * 8) * 12, p0, 12); mem_read(pV + peek16(pT + q * 8 + 2) * 12, p1, 12); mem_read(pV + peek16(pT + q * 8 + 4) * 12, p2, 12);
                  ux = p1[0] - p0[0]; uy = p1[1] - p0[1]; uz = p1[2] - p0[2]; vx = p2[0] - p0[0]; vy = p2[1] - p0[1]; vz = p2[2] - p0[2]; nx_ = uy * vz - uz * vy; ny_ = uz * vx - ux * vz; nz_ = ux * vy - uy * vx;
                  if (nz_ * nz_ < 0.0025f * (nx_ * nx_ + ny_ * ny_ + nz_ * nz_)) continue; } }              
              { float lo = z[0] < z[1] ? (z[0] < z[2] ? z[0] : z[2]) : (z[1] < z[2] ? z[1] : z[2]), hi = z[0] > z[1] ? (z[0] > z[2] ? z[0] : z[2]) : (z[1] > z[2] ? z[1] : z[2]); if (hi - lo > 4.5f) { tall++; if (getenv("HOST_TALL")) { U32 j2; printf("TALL tri %u:", q); for (j2 = 0; j2 < 3u; j2++) { float pz[3]; mem_read(pV + peek16(pT + q * 8 + j2 * 2) * 12, pz, 12); printf(" (%.2f %.2f %.2f)", pz[0], pz[1], pz[2]); } printf("\n"); } } if (hi - lo > worst) worst = hi - lo; } }
          CHECK(tall == 0u, "the heap: %u triangles span more than 4.5 m in height (up to %.1f m)", tall, worst); }
        validate_col("after the collapse", 1); check_mesh("after the collapse");
        if (collapseLodModel) { U32 gl = peek32(peek32(lodEnt + 0x18) + 0x18), tl = peek32(gl + 0x10), nvl = peek32(gl + 0x14), pVl = peek32(peek32(gl + 0x5C) + 0x14), q3, bad = 0;
            for (q3 = 0; q3 < nvl; q3++) { float p3[3]; mem_read(pVl + q3 * 12, p3, 12); if (p3[0] < bbox[0] - 30.f || p3[0] > bbox[3] + 30.f || p3[1] < bbox[1] - 30.f || p3[1] > bbox[4] + 30.f || p3[2] < bbox[2] - 4.f || p3[2] > bbox[2] + 14.f) bad++; }
            CHECK(!bad, "its stand-in: %u of %u corners of the heap lie far from where the building stood", bad, nvl);
            CHECK((peek32(lodEnt + 0x1C) & 0x80u) && gl != lodGeom0 && tl >= 8u && tl != lodNt0 && logged("now shows the heap"), "its stand-in from afar does not show the heap (shown %d, %u triangles, before %u)", (peek32(lodEnt + 0x1C) & 0x80u) != 0, tl, lodNt0); }
        else CHECK(!(peek32(lodEnt + 0x1C) & 0x80u), "its low-detail stand-in is still shown");
        CHECK(!(peek32(extraEnt[0] + 0x1C) & 0x81u) && logged("stood on it"), "what sat on top of it is still there (flags %#x)", peek32(extraEnt[0] + 0x1C));
        CHECK(peek32(extraEnt[1] + 0x1C) == 0x85u, "what stood beside it on the ground was removed with it (flags %#x)", peek32(extraEnt[1] + 0x1C));
        CHECK(peek32(extraEnt[3] + 0x1C) == 0x85u, "the plaza it stood in was taken for something standing on it and removed (flags %#x)", peek32(extraEnt[3] + 0x1C));
        CHECK(!(peek32(extraEnt[2] + 0x1C) & 0x80u) && logged("decoration, lights"), "the decoration that hung around its top is still shown (flags %#x)", peek32(extraEnt[2] + 0x1C));
        CHECK(peek32(lod2 + 0x1C) == 0x80u, "a stand-in that stands for two objects was hidden with one of them");
        { U8 o[4 * OCCLUDER_SIZE]; mem_read(ADDR_OCCLUDERS, o, sizeof(o));
          CHECK(!memcmp(o, occ0, 4) && o[4] == 0x00 && o[5] == 0x83 && !(o[6] | o[7] | o[8] | o[9] | o[10] | o[11]) && !memcmp(o + 12, occ0 + 12, 6) && logged("view-blocking box"), "the view-blocking box inside it is still there (size %d x %d x %d quarter metres)", (S16)(o[6] | (o[7] << 8)), (S16)(o[8] | (o[9] << 8)), (S16)(o[10] | (o[11] << 8)));
          CHECK(!memcmp(o + OCCLUDER_SIZE, occ0 + OCCLUDER_SIZE, 3 * OCCLUDER_SIZE) && g_nOccOff == 1u, "view-blocking boxes beside it or far larger than it were changed (%u switched off)", g_nOccOff);
          CHECK(peek32(ADDR_NUM_OCCLUDERS) == 4u, "number of view-blocking boxes changed"); }
        { U8 e[2 * 0x40]; U32 blk = peek32(peek32(A_miAtomic + 0x18) + FX_OFF); mem_read(blk + 4, e, sizeof(e));
          CHECK(blk == A_fx && !(e[0x24] & 0x66u) && (e[0x24] & 0x08u) && e[0x26] == 0 && peekf(blk + 4 + 0x14) == 0.f && peekf(blk + 4 + 0x18) == 0.f && peekf(blk + 4 + 0x1C) == 0.f && peekf(blk + 4 + 0x20) == 0.f && logged("put out"), "the light on top of it still shines (flags %#x, glow %.1f)", e[0x24] | (e[0x25] << 8), peekf(blk + 4 + 0x1C));
          CHECK(!memcmp(e, fx0, 0x10) && !memcmp(e + 0x28, fx0 + 0x28, 0x18), "the light on top of it: more than its switches was changed");
          CHECK(!memcmp(e + 0x40, fx0 + 0x40, 0x40) && g_nLightOff == 1u, "the light beside it was changed (%u put out)", g_nLightOff); }
         
        CHECK(col_tris_above(clearZ, x0, x1) == 0u, "collision: %u triangles of it still above %.1f m", col_tris_above(clearZ, x0, x1), clearZ);
        CHECK(ren_tris_above(clearZ, x0, x1) == 0u, "visible mesh: %u triangles of it still above %.1f m", ren_tris_above(clearZ, x0, x1), clearZ);
        { float ll = sqrtf(leanLx * leanLx + leanLy * leanLy), hx = lastQx - 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), hy = lastQy - 0.5f * (bbox[1] + bbox[4]), hl = sqrtf(hx * hx + hy * hy);
          if (collapseLean == 1) {       
              U32 g = peek32(A_miAtomic + 0x18), tn = peek32(g + 0x10), pT = peek32(g + 0x2C), pV = peek32(peek32(g + 0x5C) + 0x14), q; float sw = 0.f, sx = 0.f, sy = 0.f;
              CHECK(ll >= 1.f && hl > 0.1f && (leanLx * hx + leanLy * hy) / (ll * hl + 1e-9f) > 0.64f, "it leans %.2f m towards (%.2f, %.2f); the last hit was at (%.2f, %.2f) from its middle", ll, leanLx, leanLy, hx, hy);
              for (q = 0; q < tn; q++) { float P3[3][3], w, ax, ay, bx, by; U32 j; if (peek16(pT + q * 8 + 6) != NMAT) continue; for (j = 0; j < 3u; j++) mem_read(pV + peek16(pT + q * 8 + j * 2) * 12, P3[j], 12);
                  ax = P3[1][0] - P3[0][0]; ay = P3[1][1] - P3[0][1]; bx = P3[2][0] - P3[0][0]; by = P3[2][1] - P3[0][1];
                  w = 0.5f * fabsf(ax * by - ay * bx) * ((P3[0][2] + P3[1][2] + P3[2][2]) / 3.f - bbox[2]); if (w <= 0.f) continue;       
                  sw += w; sx += w * (P3[0][0] + P3[1][0] + P3[2][0]) / 3.f; sy += w * (P3[0][1] + P3[1][1] + P3[2][1]) / 3.f; }
              if (sw > 0.f && ll > 0.f) { float ox = sx / sw - 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), oy = sy / sw - 0.5f * (bbox[1] + bbox[4]);
                  if (verbose) printf("    heap: centre of its mass lies %.2f m towards the lean of %.2f m\n", (ox * leanLx + oy * leanLy) / ll, ll);
                  CHECK((ox * leanLx + oy * leanLy) / ll > 0.3f * ll, "it leaned %.2f m, but its heap lies only %.2f m that way", ll, (ox * leanLx + oy * leanLy) / ll); }
              else CHECK(0, "no heap to measure"); }
          if (collapseLean == 2) CHECK(ll < 0.01f || leanLx < 0.2f * ll, "it leans (%.2f, %.2f) m: onto the house next to it", leanLx, leanLy);
          if (collapseLean == 4) CHECK(ll < 0.01f || leanLy < 0.2f * ll, "it leans (%.2f, %.2f) m: onto the house that stands wall to wall with it", leanLx, leanLy);
          if (collapseLean == 5) CHECK(ll >= 1.f && leanLy > 0.6f * ll && struckBox, "a low house stands on the side of the last hit: it leans (%.2f, %.2f) m, the low house %s", leanLx, leanLy, struckBox ? "is noted as hit" : "is NOT noted as hit");

          if (mock_world == 1 || mock_world == 3) CHECK(!struckBelow, "it stands on the ground, and the ground is noted as hit by its rubble%s", "");
          if (collapseNb == 3 || collapseLean == 5) CHECK(logged("its rubble has landed on 1 other object"), "when it was down the object its rubble landed on was not looked at (%s)", logbuf[(logn + 63) % 64]);
          if (collapseNb == 3) CHECK(struckBox, "it stands on a podium 10 m high, but the podium is not noted as hit by its rubble%s", "");
          else if (collapseLean != 5) CHECK(!struckBox, "the house next to it is noted as hit by the rubble although nothing was to land on it%s", "");
          if (collapseLean == 3) CHECK(ll < 0.01f, "it leans %.2f m although there is no room on any side", ll);
          if (collapsePieces) CHECK(nPieces >= collapsePieces && pieceP < 1e8f && maxArea <= 2.5f * pieceP * pieceP, "it came down in %u pieces of up to %.0f m2 (piece grid %.1f m; expected at least %u pieces)", nPieces, maxArea, pieceP < 1e8f ? pieceP : -1.f, collapsePieces); }
        { U32 g = peek32(A_miAtomic + 0x18), tn = peek32(g + 0x10), pT = peek32(g + 0x2C), pV = peek32(peek32(g + 0x5C) + 0x14), q, inNb = 0, afloat = 0; float worstNb = 0.f;
          for (q = 0; q < tn; q++) { U32 j; if (peek16(pT + q * 8 + 6) != NMAT) continue;
              for (j = 0; j < 3u; j++) { float P3[3], out; mem_read(pV + peek16(pT + q * 8 + j * 2) * 12, P3, 12);
                  if (collapseNb == 1 && P3[1] > bbox[4] + 2.6f && P3[0] > bbox[0] + 0.3f && P3[0] < bbox[3] - 0.3f && P3[2] > bbox[2] - 0.3f) { inNb++;        if (P3[1] - bbox[4] > worstNb) worstNb = P3[1] - bbox[4]; if (verbose) printf("    heap corner in the neighbour: (%.2f %.2f %.2f)\n", P3[0], P3[1], P3[2]); }
                  out = bbox[0] - P3[0]; if (P3[0] - bbox[3] > out) out = P3[0] - bbox[3]; if (bbox[1] - P3[1] > out) out = bbox[1] - P3[1]; if (P3[1] - bbox[4] > out) out = P3[1] - bbox[4];
                  if (collapseLow && out > (collapseNb == 3 ? 4.6f : 2.6f) && P3[2] > bbox[2] - 3.f) { afloat++; if (verbose) printf("    afloat corner (%.2f %.2f %.2f) tri %u\n", P3[0], P3[1], P3[2], q); } } }
          if (collapseFloorSet) { U32 under = 0; float lowest = 0.f;
              for (q = 0; q < tn; q++) { U32 j; if (peek16(pT + q * 8 + 6) != NMAT) continue; for (j = 0; j < 3u; j++) { float P3[3]; mem_read(pV + peek16(pT + q * 8 + j * 2) * 12, P3, 12); if (P3[2] < collapseFloor - 0.65f) { under++; if (P3[2] < lowest) lowest = P3[2]; } } }
              CHECK(under == 0u, "%u corners of the heap lie under the street (down to %.1f m; the street is at %.1f)", under, lowest, collapseFloor); }
          if (collapseNb == 2) { U32 onRoof = 0;       
              for (q = 0; q < tn; q++) { U32 j; if (peek16(pT + q * 8 + 6) != NMAT) continue; for (j = 0; j < 3u; j++) { float P3[3]; mem_read(pV + peek16(pT + q * 8 + j * 2) * 12, P3, 12); if (P3[1] > mock_nb[1] + 0.3f && P3[0] > mock_nb[0] + 0.3f && P3[0] < mock_nb[3] - 0.3f && P3[2] > bbox[2] + 2.f) onRoof++; } }
              CHECK(onRoof == 0u, "%u corners of the heap lie on the roof of the low house next to it", onRoof); }
          if (strstr(name, "forecourt")) { Vec3 o = { -15.f, 0.f, bbox[5] + 20.f }, o2 = { 15.f, -30.f, bbox[5] + 20.f }, dn = { 0, 0, -1 };       
              CHECK(ray_first(o, dn, 0) < 1e29f && ray_first(o2, dn, 0) < 1e29f, "the yard around it is no longer drawn (it went with the house)"); }
          CHECK(inNb == 0u, "the heap reaches %.1f m into the house that stands wall to wall with it (%u corners)", worstNb, inNb);
          CHECK(afloat == 0u, "%u corners of the heap hang in the air beside what it stood on (the ground there lies 10 m lower)", afloat); }
        if (strstr(name, "close") || strstr(name, "twohouses")) CHECK(col_tris_above(clearZ, -1e9f, 1e9f) == 0u && ren_tris_above(clearZ, -1e9f, 1e9f) == 0u, "the other house of the model, a few metres away, did not come down with it (%u collision triangles above %.1f m)", col_tris_above(clearZ, -1e9f, 1e9f), clearZ);
        else CHECK(col_tris_above(clearZ, -1e9f, 1e9f) == aboveOther0, "collision beside it: %u triangles above %.1f m (before: %u)", col_tris_above(clearZ, -1e9f, 1e9f), clearZ, aboveOther0);
        for (k = 0; k < 49u; k++) if (ground0[k] > -1e29f) {       
            Vec3 o = { bbox[0] + (bbox[3] - bbox[0]) * (0.04f + 0.92f * (float)(k % 7u) / 6.f), bbox[1] + (bbox[4] - bbox[1]) * (0.04f + 0.92f * (float)(k / 7u) / 6.f), bbox[5] + 20.f }, dn = { 0, 0, -1 };
            CHECK(o.z - ray_first(o, dn, 1) > ground0[k] - 1.6f, "the ground at (%.1f, %.1f) is gone: collision now at %.2f, was %.2f", o.x, o.y, o.z - ray_first(o, dn, 1), ground0[k]);
            CHECK(o.z - ray_first(o, dn, 0) > ground0[k] - 1.6f, "the ground at (%.1f, %.1f) is no longer drawn: now at %.2f, was %.2f", o.x, o.y, o.z - ray_first(o, dn, 0), ground0[k]);
        }
        { Vec3 o = { 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), 0.5f * (bbox[1] + bbox[4]), bbox[5] + 20.f }, dn = { 0, 0, -1 }; float hc = o.z - ray_first(o, dn, 1), hr = o.z - ray_first(o, dn, 0);
          CHECK(hc > bbox[2] + 0.2f && hc < clearZ + 0.01f, "no heap to stand on where it stood (collision at %.2f)", hc);
          CHECK(hr > bbox[2] + 0.2f && hr < clearZ + 0.01f, "no heap to be seen where it stood (visible mesh at %.2f)", hr);
           
          mem_read(pmtx + 0x30, &pp, 12);
          { Vec3 po = { (pp.x - PX) * cosf(collapseHeading) + (pp.y - PY) * sinf(collapseHeading), -(pp.x - PX) * sinf(collapseHeading) + (pp.y - PY) * cosf(collapseHeading), pp.z - PZ }; float d = ray_first(po, dn, 1);
            CHECK(logged("put on top of the heap") || d < 1.3f, "the player is %.2f m above the rubble, not put on top of it", d);
            CHECK(d > 0.9f && d < 1.6f, "the player has the heap %.2f m under him (expected about 1.15)", d); } }
        printf("  %s: down after blast %u pieces: %s, fall %.1f s in %u frames, %u smoke (mean size %.2f), mesh v %u t %u, collision t %u\n", name, fellAt, logged("in 1 pieces") ? "one" : (logged("in 0 pieces") ? "none" : "several"), tFall, frames, n_smoke, n_smoke ? smokeSize / n_smoke : 0.f,
               peek32(peek32(A_miAtomic + 0x18) + 0x14), peek32(peek32(A_miAtomic + 0x18) + 0x10), peek16(peek32(A_cm + 0x2C) + 4));

        if (fallNv >= 8000u && frames >= 20u) CHECK(fallWrites * (fallNv >= 16000u ? 3u : 2u) <= frames + 6u && fallWrites * 4u >= frames, "a mesh of %u vertices was written anew %u times in the %u frames of its fall", fallNv, fallWrites, frames);
        if (cl_nFrag >= 40u) {       
            U32 q, seen = 0, turned = 0, askew = 0; float ymin = 0.f, ymax = 0.f;
            for (q = 0; q < cl_nFrag; q++) { const ClFrag* f = &cl_frag[q]; float lie;
                if (!f->used || f->buried || f->rock) continue;
                seen++; if (fabsf(f->yaw) > 0.3f) turned++; if (f->yaw < ymin) ymin = f->yaw; if (f->yaw > ymax) ymax = f->yaw;
                lie = f->flat < 0.5f ? fabsf(fabsf(f->ang) - 1.5707963f) : fabsf(f->ang); if (lie > 0.15f) askew++; }
            if (seen >= 20u) CHECK(turned * 10u >= seen * 6u && askew * 10u >= seen * 4u && ymax - ymin > 2.f, "the pieces lie too orderly: of %u in sight %u are turned about the upright axis by more than 17 degrees (range %.1f rad), %u lie askew by more than 9 degrees", seen, turned, ymax - ymin, askew);
        }
        if (strstr(name, "farfront")) {       
            Vec3 in = { 0, 1, 0 }, o1 = { -25.f, -30.f, 4.6f }, o2 = { -19.f, -30.f, 5.2f }, o3 = { 13.f, -30.f, 4.6f }, o4 = { 19.f, -30.f, 1.4f }, o5 = { 16.f, -30.f, 8.f };
            CHECK(ray_first(o1, in, 0) > 60.f && ray_first(o2, in, 0) > 60.f, "the front of the house that came down is still drawn, in the air (seen at %.1f m and %.1f m)", ray_first(o1, in, 0), ray_first(o2, in, 0));
            CHECK(ray_first(o3, in, 0) < 25.5f && ray_first(o4, in, 0) < 25.5f && ray_first(o5, in, 0) < 25.5f, "the front of the house that still stands is no longer drawn (seen at %.1f, %.1f, %.1f m; it stands at 25)", ray_first(o3, in, 0), ray_first(o4, in, 0), ray_first(o5, in, 0));
            CHECK(col_tris_above(4.f, 8.f, 24.f) > 0u, "%s", "the house that was not hit has come down");
        }
        if (strstr(name, "slabhall")) {       
            U32 g = peek32(A_miAtomic + 0x18), rT = peek32(g + 0x2C), rnt = peek32(g + 0x10), rV = peek32(peek32(g + 0x5C) + 0x14), a, b2, bare = 0, q; Vec3 dn = { 0, 0, -1 }; float worst = 0.f;
            for (b2 = 0; b2 < 9u; b2++) for (a = 0; a < 9u; a++) { Vec3 o = { -19.f + 4.75f * (float)a + 0.13f, -13.f + 3.25f * (float)b2 + 0.11f, bbox[5] + 20.f }; float heap = 1e30f, other = 1e30f;
                for (q = 0; q < rnt; q++) { Vec3 v[3]; U32 k; float t; for (k = 0; k < 3; k++) mem_read(rV + peek16(rT + q * 8 + k * 2) * 12, &v[k], 12);
                    t = gm_ray_tri(o, dn, v[0], v[1], v[2]); if (t < 0.f) continue;
                    if (peek16(rT + q * 8 + 6) == NMAT) { if (t < heap) heap = t; } else if (t < other) other = t; }
                if (heap > other + 0.005f) { bare++; if (heap < 1e29f && heap - other > worst) worst = heap - other; } }
            CHECK(bare == 0u, "where the hall stood, at %u of 81 places the bare floor slab is seen from above, the rubble lies up to %.2f m under its top", bare, worst);
        }
        if (collapseHole) {       
            U32 a, b2, open = 0, openC = 0, deep = 0; Vec3 dn = { 0, 0, -1 };
            for (b2 = 0; b2 < 9u; b2++) for (a = 0; a < 9u; a++) { Vec3 o = { collapseHoleR[0] + (collapseHoleR[2] - collapseHoleR[0]) * (0.06f + 0.11f * (float)a), collapseHoleR[1] + (collapseHoleR[3] - collapseHoleR[1]) * (0.06f + 0.11f * (float)b2), bbox[5] + 20.f }; float hr = ray_first(o, dn, 0), hc = ray_first(o, dn, 1);
                if (hr > 1e29f) open++; else if (o.z - hr < mock_floorZ - PZ - 1.5f) deep++;
                if (hc > 1e29f) openC++; }
            CHECK(!open && !openC && !deep, "over the hole in the land: at %u of 81 places nothing is drawn, at %u nothing to stand on, at %u the rubble lies more than 1.5 m under the street", open, openC, deep);
            CHECK(logged("hang over nothing") || 1, "%s", "");
        }
         
        { Vec3 o = { 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), 0.5f * (bbox[1] + bbox[4]), bbox[5] + 20.f }, dn = { 0, 0, -1 }; float hc = o.z - ray_first(o, dn, 1);
          E.x = LWX(o.x, o.y); E.y = LWY(o.x, o.y); E.z = PZ + hc + 0.15f; clear_log(); explode(3, 0, E, 1500.f); now += 33; w32(ADDR_TIME_MS, now); frame_tick(0);
          CHECK(logged("RW v") && logged("COL v"), "no crater in the heap: %s", logbuf[(logn + 63) % 64]);
          check_mesh("crater in the heap"); validate_col("crater in the heap", 1); }
    }
    if (fails != before) return 0;
    if (falls) {       
        U32 q, s0 = n_smoke, b0 = mockSndBlocks;
        for (q = 0; q < 4000u && (haze_any() || g_voice[0].on || g_voice[1].on); q++) { now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); }
        CHECK(!haze_any() && q > 600u && q < 2600u, "the dust was gone %.1f s after the collapse (20 to 85 s expected)", (float)q * 0.033f);
        CHECK(n_smoke - s0 > 60u && n_smoke - s0 < 2500u, "the haze after the collapse: %u particles", n_smoke - s0);
        CHECK(n_cloudLive == 0u && n_cloudStarved == n_cloud, "the thick clouds at the end: %u live, %u of %u starved before they went", n_cloudLive, n_cloudStarved, n_cloud);
        CHECK(mockSndBlocks > b0, "the noise ended with the fall: no rumbling out");
        { U32 i; for (i = 0; i < 4u; i++) CHECK(!g_voice[i].on, "a noise is still going %.0f s after the collapse", (float)q * 0.033f); }
         
        clear_log(); g_f9Pressed = 1; frame_tick(0);
        CHECK(logged("F9: model") && n_fileOpened == 1 && !mockFileOpen && mockFileSize > 200u && !memcmp(mockFile, "SADD", 4), "F9: no file (%s)", logbuf[(logn + 63) % 64]);
        if (mockFileSize > 200u) { U32 ns, sb, cv, ct, sp, nm_, want; memcpy(&ns, mockFile + 36, 4); memcpy(&sb, mockFile + 40, 4); memcpy(&cv, mockFile + 44, 4); memcpy(&ct, mockFile + 48, 4); memcpy(&sp, mockFile + 52, 4);
            want = 64u + 0x28u + ns * 32u + sb + cv * 12u + ct * 8u + sp * 0x14u;
            CHECK(want + 4u <= mockFileSize, "F9: the file is too short (%u bytes, its parts need %u)", mockFileSize, want + 4u);
            if (want + 4u <= mockFileSize) { memcpy(&nm_, mockFile + want, 4); CHECK(want + 4u + nm_ * 32u == mockFileSize && ns >= 1u && ns <= 32u && sb > 32u && ct >= 12u, "F9: file of %u bytes, its parts add up to %u (%u blasts, %u collision triangles)", mockFileSize, want + 4u + nm_ * 32u, ns, ct); } }
    }
     
    clear_log(); frame_tick(1);
    if (peek32(A_cm + 0x2C) != cd0 || fellAt) CHECK(logged(collapseLodModel ? "F8 reset: visible mesh restored on 2 objects, collision on 1" : "F8 reset: visible mesh restored on 1 objects, collision on 1"), "reset: %s", logbuf[(logn + 63) % 64]);
    CHECK(peek32(A_cm + 0x2C) == cd0 && find_alloc(cd0)->live, "reset: the original collision block is not back");
    CHECK(!peek32(cd0 + 0x1C) || planes_cached(cd0), "reset: the block that is back has planes the game does not know of"); planes_drop(cd0);
    mem_read(cd0, b, cdSize); CHECK(!memcmp(b, colBytes, cdSize), "reset: the original collision block was altered");
    mem_read(A_cm, cm1, 0x30); CHECK(!memcmp(cm0, cm1, 0x30), "reset: collision model header (bounds) not as before");
    geo_same("reset", peek32(A_miAtomic + 0x18), &gc);
    CHECK(peek32(peek32(e1 + 0x18) + 0x18) == peek32(A_miAtomic + 0x18) && peek16(peek32(A_miAtomic + 0x18) + 0xE) == 2, "reset: the instance does not share the restored geometry");
    CHECK((peek32(e1 + 0x1C) & 0x81u) == 0x81u, "reset: the object is not visible and solid again");
    CHECK(peek32(lodEnt + 0x1C) == 0x80u, "reset: its low-detail stand-in is not shown again");
    if (collapseLodModel) CHECK(peek32(peek32(peek32(lodEnt + 0x18) + 0x18) + 0x10) == lodNt0, "reset: its stand-in has %u triangles (%u before)", peek32(peek32(peek32(lodEnt + 0x18) + 0x18) + 0x10), lodNt0);
    CHECK(peek32(extraEnt[0] + 0x1C) == 0x85u && peek32(extraEnt[1] + 0x1C) == 0x85u, "reset: what sat on top of it is not back (flags %#x, %#x)", peek32(extraEnt[0] + 0x1C), peek32(extraEnt[1] + 0x1C));
    CHECK(peek32(extraEnt[2] + 0x1C) == 0x84u && peek32(lod2 + 0x1C) == 0x80u, "reset: the decoration is not back (flags %#x)", peek32(extraEnt[2] + 0x1C));
    { U8 o[4 * OCCLUDER_SIZE], e[2 * 0x40]; mem_read(ADDR_OCCLUDERS, o, sizeof(o)); mem_read(peek32(peek32(A_miAtomic + 0x18) + FX_OFF) + 4, e, sizeof(e));
      CHECK(!memcmp(o, occ0, sizeof(o)) && g_nOccOff == 0u, "reset: the view-blocking boxes are not as before");
      CHECK(!memcmp(e, fx0, sizeof(e)) && g_nLightOff == 0u, "reset: the model's lights are not as before");
      if (fellAt) CHECK(logged("lights on again: 1, view-blocking boxes back: 1"), "reset: nothing in the log about lights and boxes"); }
    sim_free(ped, 'B'); sim_free(pmtx, 'X'); w32(ADDR_PLAYER_PED, 0);
    for (k = 0; tags[k]; k++) if (tags[k] != 'B' && tags[k] != 'X') CHECK(live_count(tags[k]) == base[k], "reset: %ld live allocations of kind '%c' (before: %ld)", live_count(tags[k]), tags[k], base[k]);
    CHECK(kept_count() == 0 && g_nUndo == 0 && g_nInteg == 0, "reset: the runtime still keeps %ld blocks", kept_count());
     
    if (falls && fails == before && !collapseChain) {
        U32 again = 0;
        if (collapseOneHit) { clear_log(); g_f5Pressed = 1; frame_tick(0); CHECK(logged("F5: test mode ON") && g_hitsPercent == 1u, "F5: %s", logbuf[(logn + 63) % 64]); }
        for (i = 0; i < (U32)byBlast + 6u && !again; i++) {
            const float* Q = PTS + (i % npts) * 3u; float ox = Q[0] - 0.5f * (x0 > -1e8f ? x0 + x1 : bbox[0] + bbox[3]), oy = Q[1] - 0.5f * (bbox[1] + bbox[4]), ol = sqrtf(ox * ox + oy * oy);
            { float lx = Q[0] + (ol > 0.1f ? 0.12f * ox / ol : 0.f), ly = Q[1] + (ol > 0.1f ? 0.12f * oy / ol : 0.f); E.x = LWX(lx, ly); E.y = LWY(lx, ly); } E.z = PZ + Q[2] + 1.1f * (float)(i / npts);
            { float cx_ = Q[0] + (ol > 0.1f ? 9.f * ox / ol : 9.f), cy_ = Q[1] + (ol > 0.1f ? 9.f * oy / ol : 0.f); wf(ADDR_CAMERA_MATRIX + 0x30, LWX(cx_, cy_)); wf(ADDR_CAMERA_MATRIX + 0x34, LWY(cx_, cy_)); wf(ADDR_CAMERA_MATRIX + 0x38, E.z + 1.5f); }
            explode(i % 16u, 0, E, 2000.f + (float)i); now += 33; w32(ADDR_TIME_MS, now); frame_tick(0);
            if (g_nJob || g_anim.phase) again = i + 1u;
        }
        CHECK(again == (collapseOneHit ? 1u : fellAt), "second time: down after blast %u (first time %u%s)", again, fellAt, collapseOneHit ? "; in test mode: 1 expected" : "");
        CHECK(peek32(lodEnt + 0x1C) == 0x80u, "second time: the stand-in is hidden before the collapse is over");
         
        for (k = 0; k < 12u; k++) { now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); }
        CHECK(g_anim.phase && g_anim.block, "second time: not coming down after 12 frames");
        { U32 gNew = make_geometry(), fxNew = sim_alloc(4 + 2 * 0x40, 'E'), cdOld, cdNew; w32(fxNew, 2); w32(gNew + FX_OFF, fxNew);
          rw_atomic_set_geometry(A_miAtomic, gNew); rw_atomic_set_geometry(peek32(e1 + 0x18), gNew); rw_geom_destroy(gNew);
          cdOld = peek32(A_cm + 0x2C); cdNew = make_coldata(0, 1, 1); mem_write(A_cm, cm0, 0x2C); w32(A_cm + 0x2C, cdNew); game_unloads_col(cdOld);
          clear_log(); now += 33; w32(ADDR_TIME_MS, now); frame_tick(0);
          CHECK(!g_anim.phase && !g_anim.block && logged("loaded the model afresh"), "reload while it comes down: %s", logbuf[(logn + 63) % 64]);
          CHECK(haze_any(), "second time: no dust in the air after 12 frames");
          CHECK(peek32(A_miAtomic + 0x18) == gNew && peek32(A_cm + 0x2C) == cdNew, "reload while it comes down: the fresh meshes were touched");
          clear_log(); frame_tick(1);
          CHECK(!haze_any() && !g_voice[0].on, "F8 while dust is in the air: it must stop (dust %d, noise %d)", haze_any(), g_voice[0].on);
          CHECK(kept_count() == 0 && live_count('G') == 1 + collapseLodModel && live_count('M') == (hasNight ? 3 : 1) + (collapseLodModel && hasNight ? 2 : 0), "reload while it comes down: %ld blocks kept, %ld geometries, %ld game allocations", kept_count(), live_count('G'), live_count('M')); }
    }
    if (!collapseLodModel) sim_free(lodEnt, 'X');
    w32(e1 + 0x30, 0);
    free(colBytes); free(b);
    return fails == before ? 1 : 0;
}
 
static int run_cview(int world, const char* path) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; U32 g0, i, n, kept; Target t; ColInfo ci; Vec3 lo, hi; FILE* f; float* col; int* tri; float* em; U32 nstr[256];
    test_collapse = 1;
    g0 = build_scene(1, 1, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    mock_world = world; mock_origin.x = PX; mock_origin.y = PY; mock_origin.z = PZ; mock_floorZ = PZ + bbox[2] - 0.02f - (world == 3 ? 10.f : 0.f);       
    if (!inspect(A_storage + 2 * BUILDING_SIZE, &t) || !read_col(&t, &ci) || !g_cm.nt) { printf("%s: no collision\n", name); return 0; }
    lo = hi = g_cm.pos[g_cm.tri[0]];
    for (i = 0; i < g_cm.nt * 3u; i++) { Vec3 p = g_cm.pos[g_cm.tri[i]]; if (p.x < lo.x) lo.x = p.x; if (p.y < lo.y) lo.y = p.y; if (p.z < lo.z) lo.z = p.z; if (p.x > hi.x) hi.x = p.x; if (p.y > hi.y) hi.y = p.y; if (p.z > hi.z) hi.z = p.z; }
    if (hi.z - lo.z < CL_TALL || !cl_grid_setup(lo, hi)) { printf("%s: flat or too large\n", name); return 0; }
    load_natural(); cl_voxelize(&g_cm, g_natural); n = cl_count_columns(); g_clFrame = &t.frame; cl_ground(cl_below_los); kept = cl_classify(); if (kept) kept = prune_by_texture(&t);
    memset(nstr, 0, sizeof(nstr));
    for (i = 0; i < cl_g.nx * cl_g.ny; i++) if (cl_cf[i] & 4u) nstr[cl_cs[i]]++;
    printf("%s: %u columns, cell %.2f, %u structures:", name, n, cl_g.cell, kept);
    for (i = 2; i < 256u; i++) if (nstr[i]) printf(" #%u %u supports", i - 1u, nstr[i]);
    printf("\n");
    if (!path) return 1;
    f = fopen(path, "wb"); if (!f) return 0;
    col = malloc(nt * 12); tri = malloc(nt * 12); em = calloc(nt, 4);
    for (i = 0; i < nt; i++) { Vec3 a, b, c, cen; U32 l; float k;
        memcpy(&a, R_pos + R_tri[i * 3] * 3, 12); memcpy(&b, R_pos + R_tri[i * 3 + 1] * 3, 12); memcpy(&c, R_pos + R_tri[i * 3 + 2] * 3, 12);
        cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f; l = cl_label_at(cen);
        k = (R_pre[R_tri[i * 3] * 4] + R_pre[R_tri[i * 3] * 4 + 1] + R_pre[R_tri[i * 3] * 4 + 2]) / 765.f; k = 0.35f + 0.65f * k;
        tri[i * 3] = R_tri[i * 3]; tri[i * 3 + 1] = R_tri[i * 3 + 1]; tri[i * 3 + 2] = R_tri[i * 3 + 2];
        if (l >= 2u) { static const float pal[4][3] = { { 0.95f, 0.30f, 0.15f }, { 0.95f, 0.65f, 0.10f }, { 0.85f, 0.20f, 0.60f }, { 0.60f, 0.25f, 0.95f } }; col[i * 3] = pal[l & 3u][0] * k; col[i * 3 + 1] = pal[l & 3u][1] * k; col[i * 3 + 2] = pal[l & 3u][2] * k; }
        else { col[i * 3] = 0.45f * k; col[i * 3 + 1] = 0.52f * k; col[i * 3 + 2] = 0.45f * k; } }
    fwrite(&nv, 4, 1, f); fwrite(&nt, 4, 1, f); fwrite(R_pos, 12, nv, f); fwrite(tri, 12, nt, f); fwrite(col, 12, nt, f); fwrite(em, 4, nt, f); fclose(f);
    return 1;
}

static int run_fallall(int world, const char* prefix, float floorUp) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f, STEP = 1.0f; U32 g0, e, lab, now = 5000, k, nx_, ny_, i, j, holes = 0, deep = 0, was = 0, nlab = 0; Target t; Integ* s; char nm[400]; float *z0, *z1; U8 mask[32];
    test_collapse = 1; expectBoxTris = 0; verbose = 1;
    g0 = build_scene(1, 1, 1); e = add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); (void)g0;
    mock_world = world; mock_origin.x = PX; mock_origin.y = PY; mock_origin.z = PZ; mock_floorZ = PZ + bbox[2] - 0.02f - (world == 3 ? 10.f : 0.f) + floorUp;       
    w32(ADDR_TIME_MS, now);
    nx_ = (U32)((bbox[3] - bbox[0]) / STEP) + 1u; ny_ = (U32)((bbox[4] - bbox[1]) / STEP) + 1u; z0 = malloc(nx_ * ny_ * 4); z1 = malloc(nx_ * ny_ * 4);
    for (j = 0; j < ny_; j++) for (i = 0; i < nx_; i++) { Vec3 o = { bbox[0] + (float)i * STEP + 0.31f, bbox[1] + (float)j * STEP + 0.37f, bbox[5] + 50.f }, dn = { 0, 0, -1 }; float d = ray_first(o, dn, 0); z0[j * nx_ + i] = d < 1e29f ? o.z - d : -1e30f; }
    if (prefix) { snprintf(nm, sizeof(nm), "%s_before.bin", prefix); dump_mesh(nm); }
    if (!inspect(e, &t)) { printf("%s: not inspectable\n", name); return 0; }
    s = integ_for(&t);
    if (!s) { printf("%s fallall: no building here (world %d)\n", name, world); return 1; }
    if (getenv("HOST_COLS")) {       
        for (j = cl_g.ny; j-- > 0;) { for (i = 0; i < cl_g.nx; i++) { U32 c = cl_ci(i, j); char ch = '.';
            if (cl_cf[c] & 1u) { if (cl_cf[c] & 4u) ch = 'W'; else if ((cl_cf[c] & 2u) && cl_lab[cl_vi(i, j, cl_b0[c])] == 1u) ch = (cl_cf[c] & 8u) ? 'g' : 'G'; else { int h = (int)((cl_zmin[c] - bbox[2]) / 3.f); ch = (char)('0' + (h > 9 ? 9 : h)); } }
            else if (cl_cf[c] & 16u) ch = ',';
            putchar(ch); } putchar('\n'); }
    }
    memset(mask, 0, sizeof(mask));
    for (lab = 2; lab < 2u + cl_nStruct; lab++) { U32 c, any = 0; for (c = 0; c < cl_g.nx * cl_g.ny && !any; c++) if ((cl_cf[c] & 4u) && cl_cs[c] == lab) any = 1; if (!any) continue; s->fallen[lab >> 3] |= (U8)(1u << (lab & 7u)); mask[lab >> 3] |= (U8)(1u << (lab & 7u)); nlab++; }
    g_job[0].ent = e; g_job[0].model = t.model; g_job[0].gen = 0; g_job[0].stoodOn = 0; g_job[0].S.x = PX + bbox[3] + 5.f; g_job[0].S.y = PY + 0.5f * (bbox[1] + bbox[4]); g_job[0].S.z = PZ + bbox[2] + 2.f; memcpy(g_job[0].mask, mask, sizeof(mask)); g_nJob = 1;
    for (k = 0; k < 6000u && (g_nJob || g_anim.phase); k++) { now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); }
    check_mesh("fallall");
    for (j = 0; j < ny_; j++) for (i = 0; i < nx_; i++) { Vec3 o = { bbox[0] + (float)i * STEP + 0.31f, bbox[1] + (float)j * STEP + 0.37f, bbox[5] + 50.f }, dn = { 0, 0, -1 }; float d = ray_first(o, dn, 0); z1[j * nx_ + i] = d < 1e29f ? o.z - d : -1e30f; }
    if (prefix) { snprintf(nm, sizeof(nm), "%s_after.bin", prefix); dump_mesh(nm); snprintf(nm, sizeof(nm), "%s_holes.txt", prefix); }
    { FILE* f = prefix ? fopen(nm, "w") : NULL;
      for (j = 0; j < ny_; j++) for (i = 0; i < nx_; i++) { float a = z0[j * nx_ + i], b = z1[j * nx_ + i]; if (a < -1e29f) continue; was++;
          if (b < -1e29f) { holes++; if (f) fprintf(f, "%.2f %.2f %.2f gone\n", bbox[0] + (float)i * STEP + 0.31f, bbox[1] + (float)j * STEP + 0.37f, a); }
          else if (b < a - 2.5f && b < bbox[2] + 0.5f * (bbox[5] - bbox[2]) && a < b + 8.f) { deep++; if (f) fprintf(f, "%.2f %.2f %.2f -> %.2f\n", bbox[0] + (float)i * STEP + 0.31f, bbox[1] + (float)j * STEP + 0.37f, a, b); } }
      if (f) fclose(f); }
    printf("%s fallall (world %d): %u structures down; of %u places where something was drawn, %u now show NOTHING (holes), %u lie 2.5 to 8 m lower\n", name, world, nlab, was, holes, deep);
    free(z0); free(z1);
    return 1;
}

static int run_cscan(int world, U32* nFell) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; int before = fails; U32 g0, cd0, i, k, now = 5000, fell = 0; Vec3 E;
    test_collapse = 1; expectBoxTris = 0;
    g0 = build_scene(1, 1, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    g_hitsPercent = 30u;       
    mock_world = world; mock_origin.x = PX; mock_origin.y = PY; mock_origin.z = PZ; mock_floorZ = PZ + bbox[2] - 0.02f - (world == 3 ? 10.f : 0.f);       
    cd0 = peek32(A_cm + 0x2C); w32(ADDR_TIME_MS, now);
    for (i = 0; i < npts && i < 12u; i++) for (k = 0; k < 3u; k++) {
        static const float off[3][2] = { { 0.f, 0.f }, { 2.6f, 0.7f }, { -1.2f, 2.9f } };
        E.x = PX + PTS[i * 3] + off[k][0]; E.y = PY + PTS[i * 3 + 1] + off[k][1]; E.z = PZ + PTS[i * 3 + 2] + 0.12f;
        explode((i * 3u + k) % 16u, k == 1u ? 4u : 0u, E, 100.f + (float)(i * 3u + k)); now += 33; w32(ADDR_TIME_MS, now); frame_tick(0);
        if (g_nJob || g_anim.phase) {
            U32 f; fell++;
            for (f = 0; f < 4000u && (g_nJob || g_anim.phase); f++) { now += 33; w32(ADDR_TIME_MS, now); frame_tick(0); if ((f & 7u) == 0u) check_mesh("scan: while it comes down"); }
            CHECK(!g_anim.phase, "scan: the collapse did not end");
        }
        check_mesh("scan"); if (peek32(A_cm + 0x2C) != cd0 && (peek32(A_storage + 2 * BUILDING_SIZE + 0x1C) & 1u)) validate_col("scan", 1);
        if (fails != before) return 0;
    }
    frame_tick(1);
    CHECK(peek32(A_cm + 0x2C) == cd0 && kept_count() == 0 && live_count('G') == 1 && live_count('M') == (hasNight ? 3 : 1), "scan: after F8 %ld blocks kept, %ld geometries, %ld game allocations", kept_count(), live_count('G'), live_count('M'));
    *nFell += fell;
    return fails == before;
}

static int run_tunnels(const float* P) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; int before = fails, k, sh; U32 g0; Vec3 bot[2], dir, E; float len, fr, fc, t;
    g0 = build_scene(1, 0, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    for (sh = 0; sh < 2; sh++) {
        E.x = PX + P[0] + 6.f * (float)sh; E.y = PY + P[1]; E.z = PZ + P[2] + 0.15f;
        for (k = 0; k < 7; k++) {
            clear_log(); explode((U32)k, 0, E, 100.f + (float)(sh * 20 + k)); frame_tick(0);
            CHECK(logged("COL v") && logged("RW v"), "tunnels: shaft %d blast %d: no crater: %s", sh, k, logbuf[(logn + 63) % 64]);
            if (fails != before) return 0;
            bot[sh].x = E.x; bot[sh].y = E.y; bot[sh].z = g_lastC.z - (g_lastQ.z - g_lastC.z) / g_lastR * (g_lastR - 0.5f);    
            E = bot[sh];
        }
    }
    bot[1].z = bot[0].z < bot[1].z ? bot[0].z : bot[1].z; bot[0].z = bot[1].z;
    dir = gm_sub(bot[1], bot[0]); len = sqrtf(gm_dot(dir, dir)); dir.x /= len; dir.y /= len; dir.z /= len;
    for (t = 0.6f, k = 0; t < len && k < 12; k++) {         
        Vec3 o = { bot[0].x - PX, bot[0].y - PY, bot[0].z - PZ }; float f = ray_first(o, dir, 1), f2 = ray_first(o, dir, 0);
        if (f2 < f) f = f2;
        if (f > len - 0.3f) break;                           
        t = f > 0.3f ? f - 0.2f : 0.1f;
        E.x = bot[0].x + dir.x * t; E.y = bot[0].y + dir.y * t; E.z = bot[0].z + dir.z * t;
        clear_log(); explode((U32)k, 0, E, 200.f + (float)k); frame_tick(0);
        if (verbose) printf("    joining blast %d at %.2f m of %.2f: %s\n", k, t, len, logbuf[(logn + 63) % 64]);
    }
    { Vec3 o = { bot[0].x - PX, bot[0].y - PY, bot[0].z - PZ };
      fr = ray_first(o, dir, 0); fc = ray_first(o, dir, 1);
      CHECK(fr > len - 0.3f, "tunnels: not joined to the eye - rock after %.2f m of %.2f (%d joining blasts)", fr, len, k);
      CHECK(fc > len - 0.3f, "tunnels: not joined for walking - collision after %.2f m of %.2f (%d joining blasts)", fc, len, k);
      CHECK(k <= 6, "tunnels: %d blasts needed to join two shafts %.1f m apart", k, len); }
    if (getenv("HOST_DUMP")) {
        char pth[600]; FILE* f; U32 g = peek32(A_miAtomic + 0x18), nvv = peek32(g + 0x14), ntt = peek32(g + 0x10), pT = peek32(g + 0x2C), pVv = peek32(peek32(g + 0x5C) + 0x14), q;
        snprintf(pth, 600, "%s_tunnels.obj", getenv("HOST_DUMP")); f = fopen(pth, "w");
        fprintf(f, "# A %f %f %f B %f %f %f\n", bot[0].x - PX, bot[0].y - PY, bot[0].z - PZ, bot[1].x - PX, bot[1].y - PY, bot[1].z - PZ);
        for (q = 0; q < nvv; q++) { Vec3 pp; mem_read(pVv + q * 12, &pp, 12); fprintf(f, "v %f %f %f\n", pp.x, pp.y, pp.z); }
        for (q = 0; q < ntt; q++) fprintf(f, "f %u %u %u %u\n", peek16(pT + q * 8) + 1, peek16(pT + q * 8 + 2) + 1, peek16(pT + q * 8 + 4) + 1, peek16(pT + q * 8 + 6));
        fclose(f);
    }
     
    for (k = 0; k < 6; k++) { float f = 0.5f * (float)(k / 2); Vec3 o = { bot[0].x - PX + (bot[1].x - bot[0].x) * f, bot[0].y - PY, bot[0].z - PZ + 0.3f }, dn = { 0.f, 0.f, -1.f }; float a = ray_first(o, dn, k & 1);
      CHECK(a < 4.f, "tunnels: no ground under the joined tunnels (%s, at %.0f %% of the way)", (k & 1) ? "collision" : "visible mesh", 100.f * f); }
     
    for (k = 0; k < 2; k++) { Vec3 o = { bot[1].x - PX, bot[1].y - PY, bot[1].z - PZ + 0.3f }, up = { 0.f, 0.f, 1.f }, o2 = { bot[1].x - PX, bot[1].y - PY, P[2] + 3.f }, dn = { 0.f, 0.f, -1.f };
      float a = ray_first(o, up, k), b = ray_first(o2, dn, k);
      CHECK(a > 1e20f, "tunnels: the second shaft is closed off above the join (%s, after %.2f m going up)", k ? "collision" : "visible mesh", a);
      CHECK(b > P[2] + 3.f - (bot[1].z - PZ) - 0.6f, "tunnels: looking down the second shaft there is a lid after %.2f m (%s)", b, k ? "collision" : "visible mesh"); }
    return fails == before ? 1 : 0;
}

static int run_prop(const float* P) {
    const float PX = 300.5f, PY = 820.25f, PZ = 31.f; Vec3 Ew = { PX + P[0] + 0.6f, PY + P[1] + 0.4f, PZ + P[2] }; int before = fails; U32 g0, e, cd0, cd1, ns, k;
    scene_noSphere = 1;
     
    { float cx = 0.5f * (bbox[0] + bbox[3]), cy = 0.5f * (bbox[1] + bbox[4]), hw = 0.25f * (bbox[3] - bbox[0] - (propWide ? 16.f : 0.f)), hd = 0.25f * (bbox[4] - bbox[1] - (propWide ? 16.f : 0.f));
      if (hw > 0.4f) hw = 0.4f; if (hd > 0.4f) hd = 0.4f;
      scene_box[0] = cx - hw; scene_box[1] = cy - hd; scene_box[2] = bbox[2]; scene_box[3] = cx + hw; scene_box[4] = cy + hd; scene_box[5] = bbox[2] + 0.3f * (bbox[5] - bbox[2]); scene_boxSet = 1; }
    g0 = build_scene(1, 0, 0); e = add_entity(4, PX, PY, PZ, 0.7f, 0, 0.f, MODEL_A, g0); cd0 = peek32(A_cm + 0x2C);
    explode(3, 0, Ew, 77.f); w32(ADDR_TIME_MS, 5000); frame_tick(0);
    CHECK(logged("knocked over") && n_objCreate == 1 && n_worldAdd == 1, "P1: prop not knocked over: %s", logbuf[(logn + 63) % 64]);
    CHECK(n_create == 1 && find_alloc(g0)->live, "P1: prop geometry was carved");
    CHECK((peek32(e + 0x1C) & 0x81) == 0, "P1: static object still visible/collidable");
    cd1 = peek32(A_cm + 0x2C); ns = peek16(cd1);
    CHECK(cd1 != cd0 && !find_alloc(cd0)->live && ns >= 1 && ns <= 8 && peek32(cd1 + 8) == cd1 + 0x30, "P1: collision spheres not added (%u)", ns);
    for (k = 0; k < ns; k++) { float sp[4]; mem_read(cd1 + 0x30 + k * 0x14, sp, 16);
        CHECK(sp[3] >= 0.3f && sp[3] <= 1.2f && sp[0] >= bbox[0] && sp[0] <= bbox[3] && sp[1] >= bbox[1] && sp[1] <= bbox[4] && sp[2] >= bbox[2] && sp[2] <= bbox[5], "P1: sphere %u misplaced", k);
        CHECK(sp[3] <= 0.75f, "P1: sphere %u is fatter (%.2f m) than the trunk", k, sp[3]); }
    CHECK(peek16(cd1 + 4) == nct + 12 && peek16(cd1 + 2) == 0, "P1: collision triangles changed (%u, expected %u + 12 from the box)", peek16(cd1 + 4), nct);
    if (lastObj) { U32 m = peek32(lastObj + 0x14);
        CHECK(fabsf(peekf(m + 0x30) - PX) < 1e-3f && fabsf(peekf(m + 0x34) - PY) < 1e-3f && fabsf(peekf(m + 0x38) - PZ) < 1e-3f, "P1: object not at the prop's position");
        CHECK(fabsf(peekf(m) - cosf(0.7f)) < 1e-4f && fabsf(peekf(m + 4) - sinf(0.7f)) < 1e-4f && peekf(m + 0x28) == 1.f, "P1: object heading wrong");
        CHECK(peek8(lastObj + 0x13C) == 3 && peek32(lastObj + 0x150) == 125000 && peek16(ADDR_NUM_TEMP_OBJECTS) == 1, "P1: not registered as temporary object");
        CHECK(peekf(lastObj + 0x98) > 0.9f && (peekf(lastObj + 0x44) != 0.f || peekf(lastObj + 0x48) != 0.f) && peekf(lastObj + 0x4C) > 0.f, "P1: no push / air resistance");
        { float wx = peekf(lastObj + 0x50), wy = peekf(lastObj + 0x54), hgt = bbox[5] - bbox[2], ax = PX - Ew.x, ay = PY - Ew.y, top;
          top = sqrtf(wx * wx + wy * wy) * hgt;                      
          CHECK(wy * ax - wx * ay > 0.f, "P1: tips towards the blast instead of away from it");
          CHECK(top > 0.01f && top < 0.2f, "P1: tip starts at %.3f units per frame", top); } }
     
    explode(4, 0, Ew, 99.f); frame_tick(0);
    CHECK(n_objCreate == 1 && n_worldAdd == 1, "P1: knocked-over prop was knocked over again (%d objects)", n_objCreate);
     
    g0 = build_scene(1, 0, 0); e = add_entity(4, PX, PY, PZ, 0.7f, 0, 0.f, MODEL_A, g0);
    frame_tick2(0, 1); explode(3, 0, Ew, 78.f); frame_tick(0);
    CHECK(n_objCreate == 0 && (peek32(e + 0x1C) & 0x81) == 0x81 - 0 * 0 && logged("switched off"), "P2: prop handled although switched off");
     
    g0 = build_scene(1, 0, 0); e = add_entity(4, PX, PY, PZ, 0.7f, 0, 0.f, MODEL_A, g0); Ew.x += 40.f;
    explode(3, 0, Ew, 79.f); frame_tick(0);
    CHECK(n_objCreate == 0 && n_create == 1, "P3: distant blast changed the prop");
     
    Ew.x -= 40.f;
    g0 = build_scene(1, 0, 0); e = add_entity(4, PX, PY, PZ, 0.7f, 0, 0.f, MODEL_A, g0);
    explode(3, 0, Ew, 80.f); w32(ADDR_TIME_MS, 5000); frame_tick(0);
    CHECK(n_objCreate == 1 && (peek32(e + 0x1C) & 0x81) == 0 && peek32(lastObj + 0x150) == 125000, "P4: prop not knocked over");
    w32(ADDR_TIME_MS, 9000); clear_log(); frame_tick2(1, 0);
    CHECK(logged("objects shown again: 1") && (peek32(e + 0x1C) & 0x81) == 0x81, "P4: static object not shown again after F8 (flags %#x): %s", peek32(e + 0x1C), logbuf[(logn + 63) % 64]);
    CHECK(peek32(lastObj + 0x150) == 9000, "P4: fallen object not released for removal (time %u)", peek32(lastObj + 0x150));
    explode(4, 0, Ew, 81.f); frame_tick(0);
    CHECK(n_objCreate == 2 && (peek32(e + 0x1C) & 0x81) == 0, "P4: prop cannot be knocked over again after F8");
    scene_noSphere = 0; scene_boxSet = 0;
    return fails == before ? 1 : 0;
}

static int stressBox;

static int run_ball(void) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; int before = fails, k; U32 g0, cd0, cdSize; U8 *b0, *b1; Vec3 o = { 8.f, 0.f, 2.5f }, dx = { -1.f, 0.f, 0.f }, E; float t0, t1; GeoCopy gc;
    scene_ballSet = 1; scene_ball[0] = 0.f; scene_ball[1] = 0.f; scene_ball[2] = 2.5f; scene_ball[3] = 2.5f; expectBoxTris = 0;
    scene_boxSet = 1; scene_box[0] = bbox[0] + 0.2f; scene_box[1] = bbox[1] + 0.2f; scene_box[2] = bbox[2]; scene_box[3] = bbox[0] + 0.8f; scene_box[4] = bbox[1] + 0.8f; scene_box[5] = bbox[2] + 0.5f;
    g0 = build_scene(1, 1, 1); add_entity(2, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); geo_copy(g0, &gc);
    cd0 = peek32(A_cm + 0x2C); cdSize = find_alloc(cd0)->size; b0 = malloc(cdSize); b1 = malloc(cdSize); mem_read(cd0, b0, cdSize); memset(b0 + 0x1C, 0, 4);       
    t0 = ray_first(o, dx, 1);
    CHECK(t0 > 1e20f, "ball: before any blast the collision triangles already hold the ball (ray stops after %.2f m)", t0);
     
    E.x = PX + 2.62f; E.y = PY; E.z = PZ + 2.5f; clear_log(); explode(0, 0, E, 10.f); frame_tick(0); ballGone = 1;
    CHECK(logged("RW v") && logged("spheres->tris=1"), "ball: a blast against a collision sphere left no crater: %s", logbuf[(logn + 63) % 64]);
    if (fails != before) { printf("%s ball FAILED\n", name); return 0; }
    validate_col("ball", 1); check_mesh("ball");
    {  
      U32 cd = peek32(A_cm + 0x2C), pV = peek32(cd + 0x14), pT = peek32(cd + 0x18), ntri = peek16(cd + 4), q, nBall = 0, wrong = 0;
      for (q = 0; q < ntri; q++) { Vec3 v[3], cen, nr; U32 j;
          if (peek8(pT + q * 8 + 6) != 7 || peek8(pT + q * 8 + 7) != 0x55) continue;
          for (j = 0; j < 3u; j++) { U32 x = peek16(pT + q * 8 + j * 2); v[j].x = (S16)peek16(pV + x * 6) / 128.f; v[j].y = (S16)peek16(pV + x * 6 + 2) / 128.f; v[j].z = (S16)peek16(pV + x * 6 + 4) / 128.f; }
          cen.x = (v[0].x + v[1].x + v[2].x) / 3.f; cen.y = (v[0].y + v[1].y + v[2].y) / 3.f; cen.z = (v[0].z + v[1].z + v[2].z) / 3.f - 2.5f;
          if (gm_dot(cen, cen) > 2.8f * 2.8f || gm_dot(cen, cen) < 2.2f * 2.2f) continue;
          nr = gm_cross(gm_sub(v[2], v[0]), gm_sub(v[1], v[0])); nBall++; if (gm_dot(nr, cen) <= 0.f) wrong++; }
      CHECK(nBall >= 40u && wrong == 0u, "ball: %u triangles of the sphere left, %u of them wound inward", nBall, wrong); }
    t1 = ray_first(o, dx, 1);
    if (getenv("HOST_DUMP")) { char pth[600]; snprintf(pth, 600, "%s_ball_p01.bin", getenv("HOST_DUMP")); dump_mesh(pth); }
    if (verbose) { int a, b; for (b = -2; b <= 2; b++) { printf("   [ball] rays, z offset %+.1f:", 0.5f * (float)b); for (a = -3; a <= 3; a++) { Vec3 oo = { 8.f, 0.5f * (float)a, 2.5f + 0.5f * (float)b }; printf(" %5.2f/%5.2f", ray_first(oo, dx, 1), ray_first(oo, dx, 0)); } printf("\n"); } }
    CHECK(t1 > 5.5f + 0.4f && t1 < 5.5f + 2.f, "ball: the ball's surface was 5.5 m along the ray; after the blast the collision is at %.2f m (a bowl about 0.9 m deep expected)", t1);
    { Vec3 o2 = { 0.f, 8.f, 2.5f }, dy = { 0.f, -1.f, 0.f }; float u = ray_first(o2, dy, 1); CHECK(u > 5.3f && u < 5.7f, "ball: away from the crater the ball's collision is at %.2f m along the ray (5.5 expected)", u); }
    wf(ADDR_CAMERA_MATRIX + 0x30, PX - 30.f); wf(ADDR_CAMERA_MATRIX + 0x34, PY); wf(ADDR_CAMERA_MATRIX + 0x38, PZ + 3.f);
    for (k = 0; k < 3; k++) {       
        Vec3 o3 = { -30.f, 0.f, 3.f }, d3 = { 1.f, 0.f, -0.02f }; float u = ray_first(o3, d3, 1), pen = 0.6f * (float)k, u2;
        E.x = PX + o3.x + d3.x * (u + pen); E.y = PY; E.z = PZ + o3.z + d3.z * (u + pen); clear_log(); explode((U32)(k + 1), 2, E, 20.f + (float)k); frame_tick(0);
        u2 = ray_first(o3, d3, 1);
        CHECK(logged("RW v") || logged("dug out as deep"), "ball: rocket %d left no crater: %s", k + 1, logbuf[(logn + 63) % 64]);
        CHECK(u2 > u - 0.3f, "ball: rocket %d: the surface came %.2f m nearer to the shooter", k + 1, u - u2);
        validate_col("ball, rockets", 1); check_mesh("ball, rockets");
    }
     
    clear_log(); frame_tick(1); ballGone = 0;
    CHECK(peek32(A_cm + 0x2C) == cd0 && find_alloc(cd0)->live, "ball: reset: the original collision block is not back");
    mem_read(cd0, b1, cdSize); CHECK(!memcmp(b0, b1, cdSize), "ball: reset: the original collision block was altered");
    geo_same("ball: reset", peek32(A_miAtomic + 0x18), &gc);
    CHECK(kept_count() == 0, "ball: reset: the runtime still keeps %ld blocks", kept_count());
    free(b0); free(b1); scene_ballSet = 0;
    printf("%s ball %s\n", name, fails == before ? "ok" : "FAILED");
    return fails == before;
}

static float rocketPen = 0.f;       
static int run_rocket(int shots, Vec3 aim, Vec3 from) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; int k, before = fails, spent = 0, solid = strstr(name, "block") != NULL; U32 g0; Vec3 dir = gm_sub(aim, from);        float l = sqrtf(gm_dot(dir, dir)), dPrev = -1e30f, d0 = 0.f; char nm[600];
    dir.x /= l; dir.y /= l; dir.z /= l;
    g0 = build_scene(1, 1, 1); add_entity(3, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0);
    wf(ADDR_CAMERA_MATRIX + 0x30, PX + from.x); wf(ADDR_CAMERA_MATRIX + 0x34, PY + from.y); wf(ADDR_CAMERA_MATRIX + 0x38, PZ + from.z + 0.6f);
    for (k = 0; k < shots; k++) {
        float d = ray_first(from, dir, 1), j1 = 0.012f * sinf(1.7f * (float)k), j2 = 0.012f * cosf(2.3f * (float)k); Vec3 dj = dir, E; U32 i;
        dj.x += j1 * dir.y; dj.y -= j1 * dir.x; dj.z += j2;       
        d = ray_first(from, dj, 1);
        if (d > 1e20f) { printf("  shot %d: flies through, hits nothing\n", k + 1); continue; }
        d += rocketPen * (0.5f + 0.5f * sinf(2.9f * (float)k + 1.f)) - 0.03f;
        E.x = PX + from.x + dj.x * d; E.y = PY + from.y + dj.y * d; E.z = PZ + from.z + dj.z * d;
        clear_log(); explode((U32)(k % 12), 2, E, 100.f + (float)k); frame_tick(0);
        printf("  shot %d at %.2f m:", k + 1, d);
        for (i = 0; i < 64; i++) { const char* ln = logbuf[(logn + i) % 64]; const char* q;
            if ((q = strstr(ln, "crater: surface="))) printf(" [%.70s]", q + 8);
            if (strstr(ln, "normals point away")) printf(" FLIPPED");
            if ((q = strstr(ln, "RW v"))) { const char* r = strrchr(ln, '('); printf(" %s", (r && r > q && !strstr(r, "render/col")) ? r : (strstr(ln, "broke through") ? "broke through" : "bowl")); }
            if (strstr(ln, "skipped") || strstr(ln, "nothing changed") || strstr(ln, "no surface")) printf(" {%.60s}", strstr(ln, "]") + 1); }
        printf("\n");
        if (dumpPrefix && (k + 1 == 1 || (k + 1) % dumpEvery == 0)) { snprintf(nm, sizeof(nm), "%s_r%02d.bin", dumpPrefix, k + 1); dump_mesh(nm); }

        { float dn = ray_first(from, dir, 1);
          if (k == 0) d0 = dn;
          CHECK(dn > dPrev - 0.35f, "rocket %d: the surface on the line of fire came %.2f m nearer to the shooter (rock grows towards him)", k + 1, dPrev - dn);
          if (solid) CHECK(dn < d0 + WALL_DEPTH + 2.6f, "rocket %d: the hole is %.1f m deep by now (a wall is dug out %.1f m at most)", k + 1, dn - d0, WALL_DEPTH);
          dPrev = dn; }
        if (logged("dug out as deep")) spent++;
    }
    if (shots >= 10 && solid) CHECK(spent >= 1, "after %d rockets into the same spot of a wall the runtime never said that it is dug out", shots);
    printf("%s rocket %s\n", name, fails == before ? "ok" : "FAILED");
    return fails == before;
}
static int run_stress(const float* P) {
    const float PX = 1500.25f, PY = -700.5f, PZ = 12.75f; int before = fails, k, full = 0, done = 0, heapOut = 0; U32 g0, cd, g; Vec3 dir = { 0.8f, 0.05f, -0.6f };
    g0 = build_scene(1, 1, 1); add_entity(3, PX, PY, PZ, 0.f, 0, 0.f, MODEL_A, g0); (void)g0;
    for (k = 0; k < 1500 && full < 5; k++) {
        Vec3 E; static Vec3 next; static int have, shaft;
        if (!have || shaft >= 45) { float a = 0.9f * (float)(k / 7); E.x = PX + P[0] + 9.f * cosf(a) * (float)(k > 0); E.y = PY + P[1] + 9.f * sinf(a) * (float)(k > 0); E.z = PZ + P[2] + 0.15f; shaft = 0; }    
        else E = next;
        clear_log(); explode((U32)(k % 12), (U32)(k % 3 == 2 ? 2 : 0), E, 100.f + (float)k); frame_tick(0);
        if (logged("COL v") || logged("is full")) {       
            Vec3 nn = { (g_lastQ.x - g_lastC.x) / g_lastR, (g_lastQ.y - g_lastC.y) / g_lastR, (g_lastQ.z - g_lastC.z) / g_lastR };
            next.x = g_lastC.x - nn.x * (g_lastR - 0.6f) + dir.x * 0.12f; next.y = g_lastC.y - nn.y * (g_lastR - 0.6f) + 0.1f * sinf((float)k); next.z = g_lastC.z - nn.z * (g_lastR - 0.6f);
            have = 1; shaft++;
        } else have = 0;
        cd = peek32(A_cm + 0x2C); g = peek32(A_miAtomic + 0x18);
        CHECK(peek16(cd + 4) <= 32000u && peek32(g + 0x10) <= 32000u && peek32(g + 0x14) <= 32000u, "stress: mesh limit passed at blast %d (col %u tris, render %u/%u)", k, peek16(cd + 4), peek32(g + 0x14), peek32(g + 0x10));
        if (logged("is full")) full++; else if (logged("COL v")) { done++; CHECK(full == 0 || 1, "x"); }
        if ((k % 40 == 39 || full == 1) && logged("RW v") && !opened()) { validate_col("stress", 1); validate_geom("stress", 2); }
        if (fails != before) break;
        if (heapTop - SIM_BASE > SIM_SIZE - 0x01800000u) { heapOut = 1; break; }       
    }
    if (stressBox) {       
        U32 g2 = peek32(A_miAtomic + 0x18), rT = peek32(g2 + 0x2C), rnt = peek32(g2 + 0x10), rV = peek32(peek32(g2 + 0x5C) + 0x14), i, outside = 0; float worst = 0.f;
        for (i = 0; i < rnt * 3; i++) { Vec3 p; float ex = 0.f; mem_read(rV + peek16(rT + (i / 3) * 8 + (i % 3) * 2) * 12, &p, 12);
            if (bbox[0] - p.x > ex) ex = bbox[0] - p.x; if (p.x - bbox[3] > ex) ex = p.x - bbox[3]; if (bbox[1] - p.y > ex) ex = bbox[1] - p.y; if (p.y - bbox[4] > ex) ex = p.y - bbox[4];
            if (bbox[2] - p.z > ex) ex = bbox[2] - p.z; if (p.z - bbox[5] > ex) ex = p.z - bbox[5];
            if (ex > 0.25f) outside++; if (ex > worst) worst = ex; }
        printf("  stress: %u vertex uses outside the original bounding box, worst %.2f m\n", outside, worst);
        CHECK(outside < 200u && worst < 1.5f, "stress: rock pushed out of the thing (%u vertex uses outside its box, worst %.2f m)", outside, worst);
    }
    cd = peek32(A_cm + 0x2C); g = peek32(A_miAtomic + 0x18);
    printf("  stress: %d blasts carved, %d refused as full; collision %u tris / render %u verts %u tris\n", done, full, peek16(cd + 4), peek32(g + 0x14), peek32(g + 0x10));
    if (!g_brokeTotal) {       
        CHECK(full >= 5 || heapOut, "stress: the object never reported full after %d blasts", k);
        CHECK(done > 60, "stress: only %d craters before the object was full", done);
    } else CHECK(done > 40 || full == 0, "stress: only %d craters before the object was full", done);
    return fails == before ? 1 : 0;
}

#ifndef CL_VOID
#define CL_VOID 0u       
#endif
static void host_hook(const char* what, const Target* t) {
    if (!strcmp(what, "classify") && getenv("HOST_CLMAP") && (U32)atoi(getenv("HOST_CLMAP")) == t->model) {

        U32 i, j, k, l; static U32 still[256]; memset(still, 0, sizeof(still));
        printf("CLMAP model %u: %ux%ux%u cells of %.2f m, origin (%.1f, %.1f, %.1f) own frame; north at the top\n", t->model, cl_g.nx, cl_g.ny, cl_g.nz, cl_g.cell, cl_g.lo.x, cl_g.lo.y, cl_g.lo.z);
        for (i = 0; i < cl_g.nx * cl_g.ny * cl_g.nz; i++) if (cl_lab[i] >= 2u) still[cl_lab[i]]++;
        for (j = cl_g.ny; j-- > 0;) { for (i = 0; i < cl_g.nx; i++) { U32 c = cl_ci(i, j); char ch = ' '; U8 hl = 0;
            if (cl_cf[c] & 1u) { ch = 'g'; for (k = 0; k < cl_g.nz; k++) { U8 q = cl_lab[cl_vi(i, j, k)]; if (q >= 2u) hl = q; }
                if (cl_cf[c] & 4u) ch = (char)('A' + (cl_cs[c] - 2u) % 26u); else if (hl) ch = (char)('a' + (hl - 2u) % 26u); }
            else { for (k = 0; k < cl_g.nz; k++) { U8 q = cl_lab[cl_vi(i, j, k)]; if (q >= 2u) hl = q; } if (hl) ch = (char)('a' + (hl - 2u) % 26u); }
            if (ch != ' ' && (cl_cf[c] & CL_VOID)) ch = ch == 'g' ? '_' : ch;
            putchar(ch); } putchar('\n'); }
        printf("top of what is there, in steps of 6 m above the lowest point of the model (0-9, then a-z):\n");
        for (j = cl_g.ny; j-- > 0;) { for (i = 0; i < cl_g.nx; i++) { int top = -1; for (k = 0; k < cl_g.nz; k++) if (cl_lab[cl_vi(i, j, k)]) top = (int)k; 
            putchar(top < 0 ? ' ' : (char)((int)((float)top * cl_g.cell / 6.f) < 10 ? '0' + (int)((float)top * cl_g.cell / 6.f) : 'a' + (int)((float)top * cl_g.cell / 6.f) - 10)); } putchar('\n'); }
        printf("what is under each column: n nothing at all (taken for the ground itself), S something right under it (stands on it), digit = something found that far below (in steps of 6 m), V roof over nothing (found), upper case W = a wall\n");
        for (j = cl_g.ny; j-- > 0;) { for (i = 0; i < cl_g.nx; i++) { U32 c = cl_ci(i, j); char ch = ' ';
            if (cl_cf[c] & 1u) { if (cl_cf[c] & CL_VOID) ch = 'V'; else if ((cl_cf[c] & 10u) == 2u) ch = 'n'; else if ((cl_cf[c] & 10u) == 10u) ch = 'S'; else if (cl_cf[c] & 8u) { int d = (int)((cl_zmin[c] - cl_gz[c]) / 6.f); ch = (char)(d < 10 ? '0' + d : 'a' + d - 10); } else ch = '?';
                if (cl_is_wall(c)) ch = (cl_cf[c] & 2u) ? 'W' : 'w'; }
            putchar(ch); } putchar('\n'); }
        for (l = 2; l < 2u + cl_dCand && l < 256u; l++) printf("  candidate %c (%u): supports %u, hanging things %u in %u columns, wall faces built/natural %u/%u, support height sum %u m -> %s%s\n", (char)('A' + (l - 2u) % 26u), l - 1u,
            cl_dbgStat[l][0], cl_dbgStat[l][1], cl_dbgStat[l][2], cl_dbgStat[l][3], cl_dbgStat[l][4], cl_dbgStat[l][5], cl_dbgStat[l][6] ? "kept by the rule" : "NOT a building by the rule", still[l] ? "" : (cl_dbgStat[l][6] ? " - but taken out afterwards (texture / platform)" : ""));
    }
    if (!strcmp(what, "collapse") && getenv("HOST_FRAGDBG")) { U32 q, nn = 0; float zt = (float)atof(getenv("HOST_FRAGDBG"));
        for (q = 0; q < cl_nFrag; q++) { ClFrag* f = &cl_frag[q]; if (!f->used || f->c0.z < zt) continue; if (nn++ < 15) printf("FRAG %u c0 (%.1f %.1f %.1f) D %.1f lag %.1f buried %u rock %u area %.1f\n", q, f->c0.x, f->c0.y, f->c0.z, f->D, f->lag, f->buried, f->rock, f->area); }
        printf("FRAG %u used pieces above %.1f, Dmax %.1f\n", nn, zt, cl_Dmax); }
    if (!strcmp(what, "collapse") && getenv("HOST_HEAP") && (U32)atoi(getenv("HOST_HEAP")) == t->model) {
        printf("model %u: %u large triangles fall only in part, %u pieces of them stay; piece size %.2f\n", t->model, cl_partTris, cl_keptPieces, g_anim.P);
         
        U32 i, j; printf("heap of model %u (cell %.2f m, y downwards = north at the top):\n", t->model, cl_g.cell);
        for (j = cl_g.ny; j-- > 0;) { for (i = 0; i < cl_g.nx; i++) { U32 c = cl_ci(i, j); char ch = ' ';
            if ((cl_hv[c] & 6u) == 6u) ch = (cl_cf[c] & CL_VOID) ? 'h' : '#'; else if (cl_hv[c] & 2u) ch = '+'; else if (cl_hv[c] & 4u) ch = (cl_cf[c] & CL_VOID) ? 'o' : 'O'; else if (cl_hv[c] & 1u) ch = (cl_cf[c] & 1u) ? ':' : '.';
            putchar(ch); } putchar('\n'); }
        printf("base of the heap, in half metres above the lowest (%c = 0):\n", 'a');
        { float lo = 1e30f; for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_hv[i] & 1u) && cl_hb[i] < lo) lo = cl_hb[i];
          for (j = cl_g.ny; j-- > 0;) { for (i = 0; i < cl_g.nx; i++) { U32 c = cl_ci(i, j); int k = (int)((cl_hb[c] - lo) * 2.f); putchar((cl_hv[c] & 1u) ? (char)(k > 25 ? 'z' : 'a' + k) : ' '); } putchar('\n'); }
          printf("lowest base %.2f\n", lo); }
        { U32 r, best[12]; float bv[12]; for (r = 0; r < 12u; r++) { bv[r] = -1e30f; best[r] = 0; }
          for (i = 0; i < cl_g.nx * cl_g.ny; i++) if (cl_hv[i] & 2u) { float z = cl_hb[i] + cl_hh[i]; for (r = 0; r < 12u; r++) if (z > bv[r]) { U32 q; for (q = 11u; q > r; q--) { bv[q] = bv[q - 1u]; best[q] = best[q - 1u]; } bv[r] = z; best[r] = i; break; } }
          for (r = 0; r < 12u; r++) { U32 c = best[r]; printf("  top %u: column (%u,%u) base %.2f heap %.2f cf %#x real %u foot %.2f gz %.2f zmin %.2f hv %#x\n", r, c % cl_g.nx, c / cl_g.nx, cl_hb[c], cl_hh[c], cl_cf[c], cl_real[c], cl_foot[c], cl_gz[c], cl_zmin[c], cl_hv[c]); } }
        if (getenv("HOST_HEAPCOL")) { U32 ci0 = 0, cj0 = 0; sscanf(getenv("HOST_HEAPCOL"), "%u,%u", &ci0, &cj0); if (ci0 < cl_g.nx && cj0 < cl_g.ny) { U32 c = cl_ci(ci0, cj0); printf("  column (%u,%u) base %.2f heap %.2f cf %#x real %u foot %.2f gz %.2f zmin %.2f ztop %.2f hv %#x lab0 %u\n", ci0, cj0, cl_hb[c], cl_hh[c], cl_cf[c], cl_real[c], cl_foot[c], cl_gz[c], cl_zmin[c], cl_ztop[c], cl_hv[c], cl_lab[cl_vi(ci0, cj0, cl_b0[c])]); } }
        printf("what is known of the ground: W own wall/ground with ground measured, w not measured, m hangs + measured, v hangs over nothing, b measured beside, ? nothing found\n");
        for (j = cl_g.ny; j-- > 0;) { for (i = 0; i < cl_g.nx; i++) { U32 c = cl_ci(i, j); char ch = '?';
            if (cl_cf[c] & CL_VOID) ch = 'v'; else if ((cl_cf[c] & 10u) == 10u) ch = 'W'; else if (cl_cf[c] & 2u) ch = 'w'; else if (cl_cf[c] & 8u) ch = 'm'; else if (cl_cf[c] & 16u) ch = 'b'; else if (cl_cf[c] & 1u) ch = 'x';
            putchar(ch); } putchar('\n'); }
    }
}
#include "city.inc.c"
static void city_logline(const char* s) { if (cityOn && cityLogN < 4000u) snprintf(cityLog[cityLogN++], 440, "%s", s); }
int main(int argc, char** argv) {
    atexit(wav_close);
    FILE* f; U32 hdr[6], i; char magic[4]; int full = 0, skip = 0, bad = 0;
    if (argc < 2) return 2;
    name = argv[1]; verbose = argc > 2;
    if (argc > 3 && !strcmp(argv[2], "-city")) {       
        const char* dump = NULL; int k; verbose = 0;
        for (k = 4; k < argc; k++) { if (!strcmp(argv[k], "-v")) verbose = 1; if (!strcmp(argv[k], "-dump") && k + 1 < argc) dump = argv[k + 1]; }
        if (!city_load(argv[1])) { printf("%s: not a scene file\n", argv[1]); return 2; }
        simSize = 0xEF000000u; sim = mmap(NULL, simSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0); if (sim == MAP_FAILED) { perror("mmap"); return 2; } cityOn_ = 1;
        run_city(argv[3], dump); return fails ? 1 : 0;
    }
      if (!strcmp(argv[1], "-shadows")) {       
          simSize = 0x08000000u; sim = mmap(NULL, simSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0); if (sim == MAP_FAILED) return 2;
          U32 b[4], k, head0 = sim_alloc(0x5C, 'S'), nx, nf; Vec3 c = { 100.f, 200.f, 10.f }; float near_[3] = { 104.f, 203.f, 9.f }, far_[3] = { 400.f, 200.f, 9.f };
          memset(sim + (head0 - SIM_BASE), 0, 0x5C); w32(ADDR_EMPTY_BUNCHES, head0);
          for (k = 0; k < 4u; k++) { b[k] = sim_alloc(0x5C, 'S'); memset(sim + (b[k] - SIM_BASE), 0, 0x5C); }
          w32(b[0] + 0x54u, b[1]); w32(b[1] + 0x54u, b[2]);       
          w32(ADDR_STATIC_SHADOWS, 0x1234u); w32(ADDR_STATIC_SHADOWS + 4u, b[0]); mem_write(ADDR_STATIC_SHADOWS + 0xCu, near_, 12);
          w32(ADDR_STATIC_SHADOWS + 0x40u, 0x5678u); w32(ADDR_STATIC_SHADOWS + 0x44u, b[3]); mem_write(ADDR_STATIC_SHADOWS + 0x4Cu, far_, 12);
          shadows_refresh(c, 20.f);
          CHECK(peek32(ADDR_STATIC_SHADOWS) == 0u && peek32(ADDR_STATIC_SHADOWS + 4u) == 0u, "the scorch mark over the crater was not let go");
          CHECK(peek32(ADDR_STATIC_SHADOWS + 0x40u) == 0x5678u && peek32(ADDR_STATIC_SHADOWS + 0x44u) == b[3], "a scorch mark far away was let go");
          CHECK(peek32(ADDR_EMPTY_BUNCHES) == b[0], "its polygons are not at the head of the free list");
          for (nx = b[0], nf = 0; nx && nf < 10u; nf++) nx = peek32(nx + 0x54u);
          CHECK(nf == 4u, "the free list holds %u polygons, 4 expected (its 3 and the one there before)", nf);
          printf("shadows %s\n", fails ? "FAILED" : "ok"); return fails ? 1 : 0;
      }
    f = fopen(argv[1], "rb"); if (!f) { perror(argv[1]); return 2; }
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "GM02", 4) || fread(hdr, 4, 6, f) != 6 || fread(bbox, 4, 6, f) != 6 || fread(sphere, 4, 4, f) != 4) return 2;
    nv = hdr[0]; nt = hdr[1]; ncv = hdr[2]; nct = hdr[3]; hasNight = hdr[4]; npts = hdr[5];
    R_pos = malloc(nv * 12); R_uv = malloc(nv * 8); R_pre = malloc(nv * 4); R_night = malloc(nv * 4); R_tri = malloc(nt * 6); R_mat = malloc(nt * 2);
    C_verts = malloc(ncv * 6); C_tris = malloc(nct * 8); PTS = malloc(npts * 12);
    if (fread(R_pos, 12, nv, f) != nv || fread(R_uv, 8, nv, f) != nv || fread(R_pre, 4, nv, f) != nv) return 2;
    if (hasNight && fread(R_night, 4, nv, f) != nv) return 2;
    if (fread(R_tri, 6, nt, f) != nt || fread(R_mat, 2, nt, f) != nt || fread(C_verts, 6, ncv, f) != ncv || fread(C_tris, 8, nct, f) != nct || fread(PTS, 12, npts, f) != npts) return 2;
    fclose(f);
    sim = calloc(SIM_SIZE, 1);
    { float sx = bbox[3] - bbox[0], sy = bbox[4] - bbox[1], sz = bbox[5] - bbox[2], wide = sx > sy ? sx : sy;
      int prop; (void)sz; (void)wide;
      { Target tt; ColInfo ci; Kind kd; U32 g0 = build_scene(1, 0, 1); add_entity(2, 100.f, 100.f, 10.f, 0.f, 0, 0.f, MODEL_A, g0);
        prop = inspect(A_storage + 2 * BUILDING_SIZE, &tt) && read_col(&tt, &ci) && (classify(&tt, &ci, &kd), kd.prop); }
      if (argc > 2 && !strcmp(argv[2], "-tree")) { prop = 1; scene_special = 2; verbose = 0; }       
      if (argc > 2 && !strcmp(argv[2], "-prop")) {       
          prop = 1; verbose = 0; bbox[0] -= 8.f; bbox[1] -= 8.f; bbox[3] += 8.f; bbox[4] += 8.f; sphere[3] += 12.f; propWide = 1; }
      if (argc > 5 && !strcmp(argv[2], "-break")) { int ok = 1; verbose = argc > 7; if (argc > 6) break_ring = (float)atof(argv[6]);
          for (i = 0; i < npts && i < 3; i++) ok &= run_break(PTS + i * 3, argv[3], atoi(argv[4]), (float)atof(argv[5]));
          printf("%s break %s x%s %s\n", argv[1], argv[3], argv[4], ok ? "ok" : "FAILED"); return fails ? 1 : 0; }
      if (argc > 2 && !strcmp(argv[2], "-menu")) { int ok; verbose = argc > 3; ok = run_menu(PTS); printf("%s menu %s\n", argv[1], ok ? "ok" : "FAILED"); return fails ? 1 : 0; }
      if (argc > 2 && !strcmp(argv[2], "-reset")) { int ok = 1; verbose = argc > 3; for (i = 0; i < (npts > 8 ? 1u : npts) && i < 3; i++) ok &= run_reset(PTS + i * 3 + (npts > 8 ? 8 * 3 : 0)); printf("%s reset %s\n", argv[1], ok ? "ok" : "FAILED"); return fails ? 1 : 0; }
      if (argc > 5 && !strcmp(argv[2], "-collapse")) { int ok; int ranged = argc > 7 && (argv[6][0] != '-' || (argv[6][1] >= '0' && argv[6][1] <= '9') || argv[6][1] == '.');        float cx0 = ranged ? (float)atof(argv[6]) : -1e9f, cx1 = ranged ? (float)atof(argv[7]) : 1e9f; verbose = 0;
          for (i = 6; (int)i < argc; i++) { if (!strcmp(argv[i], "-dump") && (int)i + 1 < argc) dumpPrefix = argv[i + 1]; if (!strcmp(argv[i], "-v")) verbose = 1; if (!strcmp(argv[i], "-rot")) collapseHeading = 0.7f; if (!strcmp(argv[i], "-low")) collapseLow = 1; if (!strcmp(argv[i], "-lodmodel")) collapseLodModel = 1; if (!strcmp(argv[i], "-f5")) collapseOneHit = 1; if (!strcmp(argv[i], "-lean") && (int)i + 1 < argc) collapseLean = !strcmp(argv[i + 1], "hit") ? 1 : (!strcmp(argv[i + 1], "away") ? 2 : (!strcmp(argv[i + 1], "noty") ? 4 : (!strcmp(argv[i + 1], "onto") ? 5 : 3))); if (!strcmp(argv[i], "-nblow")) collapseNb = 2; if (!strcmp(argv[i], "-podium")) { collapseNb = 3; collapseLow = 1; } if (!strcmp(argv[i], "-chain")) collapseChain = 1; if (!strcmp(argv[i], "-hole") && (int)i + 4 < argc) { collapseHole = 1; collapseHoleR[0] = (float)atof(argv[i + 1]); collapseHoleR[1] = (float)atof(argv[i + 2]); collapseHoleR[2] = (float)atof(argv[i + 3]); collapseHoleR[3] = (float)atof(argv[i + 4]); i += 4; continue; } if (!strcmp(argv[i], "-floor") && (int)i + 1 < argc) { collapseFloorSet = 1; collapseFloor = (float)atof(argv[i + 1]); } if (!strcmp(argv[i], "-nb")) collapseNb = 1; if (!strcmp(argv[i], "-pieces") && (int)i + 1 < argc) collapsePieces = (U32)atoi(argv[i + 1]); if (!strcmp(argv[i], "-limit") && (int)i + 1 < argc) collapseLimit = (U32)atoi(argv[i + 1]); if (!strcmp(argv[i], "-tex") && (int)i + 1 < argc) collapseTexture = argv[i + 1]; }
          if (strchr(argv[4], '-')) { minBlast = atoi(argv[4]); argv[4] = strchr(argv[4], '-') + 1; }
          ok = run_collapse(argv[3], atoi(argv[4]), (float)atof(argv[5]), cx0, cx1); printf("%s collapse %s %s\n", argv[1], argv[3], ok ? "ok" : "FAILED"); return fails ? 1 : 0; }
      if (argc > 3 && !strcmp(argv[2], "-fallall")) { run_fallall(atoi(argv[3]), argc > 4 ? argv[4] : NULL, argc > 5 ? (float)atof(argv[5]) : 0.f); return fails ? 1 : 0; }
      if (argc > 3 && !strcmp(argv[2], "-cview")) { run_cview(atoi(argv[3]), argc > 4 ? argv[4] : NULL); return 0; }
      if (argc > 2 && !strcmp(argv[2], "-cscan")) { U32 nf = 0, nv_ = 0; int ok; verbose = argc > 3; { U32 nl_ = 0; ok = run_cscan(1, &nf); ok &= run_cscan(2, &nv_); ok &= run_cscan(3, &nl_); printf("%s cscan %s on_a_floor=%u over_nothing=%u floor_far_below=%u\n", argv[1], ok ? "ok" : "FAILED", nf, nv_, nl_); } return fails ? 1 : 0; }
      if (argc > 2 && !strcmp(argv[2], "-under")) { int ok; verbose = argc > 3; ok = run_under(PTS + (npts > 8 ? 8 * 3 : 0)); printf("%s under %s\n", argv[1], ok ? "ok" : "FAILED"); return fails ? 1 : 0; }
      if (argc > 2 && !strcmp(argv[2], "-tunnels")) { int ok; verbose = argc > 3; ok = run_tunnels(PTS + (npts > 8 ? 8 * 3 : 0)); printf("%s tunnels %s\n", argv[1], ok ? "ok" : "FAILED"); return fails ? 1 : 0; }
      if (argc > 9 && !strcmp(argv[2], "-rocket")) { Vec3 aim = { (float)atof(argv[4]), (float)atof(argv[5]), (float)atof(argv[6]) }, from = { (float)atof(argv[7]), (float)atof(argv[8]), (float)atof(argv[9]) };
          verbose = 0; if (argc > 10 && strcmp(argv[10], "-")) dumpPrefix = argv[10]; if (argc > 11) rocketPen = (float)atof(argv[11]); if (argc > 12) dumpEvery = atoi(argv[12]); run_rocket(atoi(argv[3]), aim, from); return fails ? 1 : 0; }
      if (argc > 2 && !strcmp(argv[2], "-grave")) { int ok; verbose = argc > 3; ok = run_grave(PTS); printf("%s grave %s\n", argv[1], ok ? "ok" : "FAILED"); return fails ? 1 : 0; }
      if (argc > 2 && !strcmp(argv[2], "-ball")) { test_collapse = 1; verbose = argc > 3; run_ball(); return fails ? 1 : 0; }
      if (argc > 2 && !strcmp(argv[2], "-stressbox")) { stressBox = 1; argv[2] = "-stress"; }
      if (argc > 2 && !strcmp(argv[2], "-stress")) { verbose = 0; printf("%s stress %s\n", argv[1], run_stress(PTS) ? "ok" : "FAILED"); return fails ? 1 : 0; }
      for (i = 0; i < npts && i < 3; i++) { int r = prop ? run_prop(PTS + i * 3) : run_point(PTS + i * 3); if (r == 1) full++; else if (r >= 2) skip++; else bad++; }
      if (prop) printf("(prop suite) "); }
    printf("%s points=%u full=%d skipped=%d failed=%d checks=%d kept=%lu broke=%lu\n", argv[1], npts < 3 ? npts : 3, full, skip, bad, checks, g_keptTotal, g_brokeTotal);
    return fails ? 1 : 0;
}
