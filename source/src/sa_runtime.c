 

typedef unsigned int   U32;
typedef unsigned short U16;
typedef unsigned char  U8;
typedef short          S16;
typedef struct { float x, y, z; } Vec3;

#define ADDR_CALL_GAME_PROCESS 0x53E981u  
#define ADDR_GAME_PROCESS      0x53BEE0u
#define ADDR_LINE_OF_SIGHT     0x56BA00u  
#define ADDR_REMOVE_TRI_PLANES 0x416400u  
#define ADDR_MEM_MALLOC        0x72F420u  
#define ADDR_MEM_FREE          0x72F430u  
#define ADDR_GEOM_CREATE       0x74CA90u  
#define ADDR_GEOM_DESTROY      0x74CCC0u  
#define ADDR_GEOM_UNLOCK       0x74C800u  
#define ADDR_MATLIST_APPEND    0x74E350u  
#define ADDR_ATOMIC_SET_GEOM   0x749D40u  
#define ADDR_D3D9_SET_USAGE    0x7588B0u  
#define ADDR_D3D9_GET_USAGE    0x7588D0u  
#define ADDR_MODEL_INFO_PTRS   0xA9B0C8u  
#define ADDR_BUILDING_POOL     0xB74498u  
#define ADDR_EXPLOSIONS        0xC88950u  
#define ADDR_EXTRA_VC_OFFSET   0x8D12BCu  
#define ADDR_IGNORE_ENTITY     0xB7CD68u  
#define ADDR_OCCLUDERS         0xC73FA0u  
#define ADDR_NUM_OCCLUDERS     0xC73F98u  
#define OCCLUDER_SIZE          0x12u
#define ADDR_2DFX_OFFSET       0xC3A1E0u  
#define ADDR_SURFACE_INFOS     0xB79538u  
#define ADDR_OBJECT_CREATE     0x5A1F60u  
#define ADDR_WORLD_ADD         0x563220u  
#define ADDR_NUM_TEMP_OBJECTS  0xBB4A70u  
#define ADDR_TIME_MS           0xB7CB84u  
#define ADDR_CURR_AREA         0xB72914u  
#define ADDR_RASTER_CREATE     0x7FB230u  
#define ADDR_RASTER_LOCK       0x7FB2D0u  
#define ADDR_RASTER_UNLOCK     0x7FAEC0u  
#define ADDR_RASTER_DESTROY    0x7FB020u  
#define ADDR_RASTER_NUM_LEVELS 0x7FB160u  
#define ADDR_TEXTURE_CREATE    0x7F37C0u  
#define ADDR_MATERIAL_CREATE   0x74D990u  
#define ADDR_MATERIAL_SET_TEX  0x74DBC0u  
#define ADDR_CAMERA_MATRIX     (0xB6F028u + 0x974u)
#define ADDR_PLAYER_PED        0xB6F5F0u  
#define ADDR_PLAYER_VEHICLE    0xBA18FCu  
#define ADDR_FX                 0xA9AE00u  
#define ADDR_FX_ADD_PARTICLE   0x4AA440u  
#define ADDR_FXMAN              0xA9AE80u  
#define ADDR_FXMAN_CREATE       0x4A9BE0u  
#define ADDR_FXSYS_PLAY         0x4AA2F0u  
#define ADDR_FXSYS_KILL         0x4AA3F0u  
#define ADDR_FXSYS_RATE         0x4AA6F0u  
#define ADDR_FXSYS_TIME         0x4AA710u  
#define ADDR_FX_ADD_DEBRIS     0x49F750u  
#define ADDR_CAMERA            0xB6F028u  
#define ADDR_CAM_SHAKE_NOPOS   0x50A970u  
#define ADDR_SFX_VOLUME        0xBA6797u  
#define ADDR_EXE_SIGNATURE     0x401000u
#define SIG_10US_COMPACT       0x53EC8B55u
#define SIG_10US_HOODLUM       0x16197BE9u

#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define NUM_EXPLOSIONS 16u
#define EXPLOSION_SIZE 0x7Cu
#define BUILDING_SIZE  0x38u
#define MAX_CAND       16u
#define MAX_SRC_V      60000u      
#define MAX_SRC_T      60000u

static U32 g_meshLimit = 32000u;
static const char g_fullText[] = "this object is full: it cannot take any more craters (mesh limit reached)";
#define FULL_TEXT g_fullText
#define MAX_EXTRA      65536u      
#define MAX_GROUPS     6000u
#define MAX_HOLE_TRIS  1500u       
#define PROP_MAX_WIDTH 10.0f       
#define SHARED_MAX 4u              
#define PROP_THIN_WIDTH 5.0f       
#define GROUP_CELL     8.0f        
#define GROUP_MAX_TRIS 48u
#define CRATERS_PER_FRAME 2u
#define ROCK_TILE_M 4.0f           

static int  mem_read(U32 addr, void* out, U32 n);
static int  mem_write(U32 addr, const void* src, U32 n);
static void logline(const char* s);
static int  game_line_of_sight(const Vec3* from, const Vec3* to, U8* colPoint, U32* entity);
static void game_remove_planes(U32 colData);
static U32  game_malloc(U32 size);
static void game_free(U32 ptr);
static U32  rw_geom_create(U32 numVerts, U32 numTris, U32 format);
static void rw_geom_destroy(U32 geom);
static U32  rw_geom_unlock(U32 geom);
static int  rw_matlist_append(U32 matList, U32 material);
static void rw_atomic_set_geometry(U32 atomic, U32 geom);
static U32  rw_d3d9_get_usage(U32 geom);
static void rw_d3d9_set_usage(U32 geom, U32 flags);
static U32  rw_raster_create(U32 w, U32 h, U32 depth, U32 flags);
static U32  rw_raster_lock(U32 raster, U32 level, U32 mode);       
static void rw_raster_unlock(U32 raster);
static void rw_raster_destroy(U32 raster);
static U32  rw_raster_num_levels(U32 raster);
static U32  rw_texture_create(U32 raster);
static U32  rw_material_create(void);
static void rw_material_set_texture(U32 material, U32 texture);
static U32  game_object_create(U32 model);
static void game_world_add(U32 entity);
static U8 g_modelFell[20000];       
static int g_passive;             
static const char* g_step;       
static void game_fx_smoke(const Vec3* pos, const Vec3* vel, const float* rgba, float size, float life);
static void game_fx_debris(const Vec3* pos, U32 rgba, float scale, U32 amount);
 
static int  game_water_level(float x, float y, float* level);       
static void game_cam_shake_now(float strength);       
static void game_danger(U32 entity, float radius);       
static void game_roads_off(float x0, float x1, float y0, float y1, float z0, float z1, int off, int cars, int back);       
static int  snd_dev_open(U32 rate);       
static U32  snd_dev_queued(void);          
static int  snd_dev_write(const short* frames, U32 bytes);
static void snd_dev_stop(void);
static void snd_dev_close(void);
static U32  game_mem_free_mb(void);       
static U32  game_fx_cloud(const Vec3* pos, float rate, float speed);       
static void game_fx_cloud_rate(U32 cloud, float rate);        
static void game_fx_cloud_kill(U32 cloud);
static int  game_file_open(const char* stem, U32 number);     
static int  game_file_write(const void* data, U32 size);
static void game_file_close(void);
 
static U32   peek32(U32 addr);
static U32   peek16(U32 addr);
static U32   peek8(U32 addr);
static float peekf(U32 addr);

#ifdef HOST_TEST
#include <string.h>
#else
#define WINAPI __stdcall
#define DLLIMPORT __declspec(dllimport)
#define MAX_PATH 260
DLLIMPORT U32   WINAPI GetModuleFileNameA(void*, char*, U32);
DLLIMPORT int   WINAPI DisableThreadLibraryCalls(void*);
DLLIMPORT int   WINAPI CloseHandle(void*);
DLLIMPORT void* WINAPI CreateFileA(const char*, U32, U32, void*, U32, U32, void*);
DLLIMPORT U32   WINAPI GetFileAttributesA(const char*);
DLLIMPORT int   WINAPI WriteFile(void*, const void*, U32, U32*, void*);
DLLIMPORT U32   WINAPI SetFilePointer(void*, long, long*, U32);
DLLIMPORT void* WINAPI GetCurrentProcess(void);
DLLIMPORT U32   WINAPI GetCurrentProcessId(void);
DLLIMPORT int   WINAPI ReadProcessMemory(void*, const void*, void*, U32, U32*);
DLLIMPORT int   WINAPI WriteProcessMemory(void*, void*, const void*, U32, U32*);
DLLIMPORT int   WINAPI VirtualProtect(void*, U32, U32, U32*);
DLLIMPORT int   WINAPI FlushInstructionCache(void*, const void*, U32);
DLLIMPORT void* WINAPI GetForegroundWindow(void);
DLLIMPORT U32   WINAPI GetWindowThreadProcessId(void*, U32*);
DLLIMPORT short WINAPI GetAsyncKeyState(int);
DLLIMPORT void* WINAPI SetUnhandledExceptionFilter(void*);
DLLIMPORT void  WINAPI GlobalMemoryStatus(void*);
int _fltused = 0;
void* __cdecl memset(void*, int, unsigned int);
void* __cdecl memcpy(void*, const void*, unsigned int);
#endif

#include "crater_core.c"
#include "rock_texture.c"

static U32 slen(const char* s) { U32 n = 0; while (s[n] && n < 950) n++; return n; }
static int cat(char* s, int p, int cap, const char* t) { while (*t && p < cap - 1) s[p++] = *t++; s[p] = 0; return p; }
static int dec(char* s, int p, int cap, U32 n) {
    char b[12]; int j = 0;
    do { b[j++] = (char)('0' + n % 10); n /= 10; } while (n && j < 11);
    while (j && p < cap - 1) s[p++] = b[--j];
    s[p] = 0; return p;
}
static int hex(char* s, int p, int cap, U32 n) {
    static const char d[] = "0123456789ABCDEF"; int i;
    p = cat(s, p, cap, "0x");
    for (i = 28; i >= 0 && p < cap - 1; i -= 4) s[p++] = d[(n >> i) & 15];
    s[p] = 0; return p;
}
static U32 u32(const U8* b) { return (U32)b[0] | ((U32)b[1] << 8) | ((U32)b[2] << 16) | ((U32)b[3] << 24); }
static U32 u16(const U8* b) { return (U32)b[0] | ((U32)b[1] << 8); }
static float f32(const U8* b) { union { U32 d; float f; } u; u.d = u32(b); return u.f; }
static void put32(U8* b, U32 v) { b[0] = (U8)v; b[1] = (U8)(v >> 8); b[2] = (U8)(v >> 16); b[3] = (U8)(v >> 24); }
static void put16(U8* b, U32 v) { b[0] = (U8)v; b[1] = (U8)(v >> 8); }
static void putf(U8* b, float f) { union { U32 d; float f; } u; u.f = f; put32(b, u.d); }
static float ab(float x) { return x < 0.f ? -x : x; }
static int number_f(char* s, int p, int cap, float f) {
    U32 a, frac;
    if (f != f || ab(f) > 1000000.f) return cat(s, p, cap, "INVALID");
    if (f < 0) { p = cat(s, p, cap, "-"); f = -f; }
    a = (U32)f; frac = (U32)((f - (float)a) * 100.f + 0.5f);
    if (frac >= 100) { a++; frac = 0; }
    p = dec(s, p, cap, a); p = cat(s, p, cap, ".");
    if (frac < 10) p = cat(s, p, cap, "0");
    return dec(s, p, cap, frac);
}
static int vprint(char* s, int p, int cap, const Vec3* v) {
    p = cat(s, p, cap, "("); p = number_f(s, p, cap, v->x);
    p = cat(s, p, cap, ","); p = number_f(s, p, cap, v->y);
    p = cat(s, p, cap, ","); p = number_f(s, p, cap, v->z);
    return cat(s, p, cap, ")");
}
static int position_ok(const Vec3* v) {
    return v->x == v->x && v->y == v->y && v->z == v->z &&
           ab(v->x) < 12000.f && ab(v->y) < 12000.f && ab(v->z) < 10000.f;
}
static int close(float a, float b, float tolerance) { return ab(a - b) < tolerance; }
static void sincos_f(float a, float* s, float* c) {
    const float PI = 3.14159265f, TWO_PI = 6.28318531f;
    float sign = 1.f, x2;
    while (a > PI) a -= TWO_PI;
    while (a < -PI) a += TWO_PI;
    if (a > PI * 0.5f) { a = PI - a; sign = -1.f; }
    else if (a < -PI * 0.5f) { a = -PI - a; sign = -1.f; }
    x2 = a * a;
    *s = a * (1.f + x2 * (-1.f / 6.f + x2 * (1.f / 120.f + x2 * (-1.f / 5040.f + x2 * (1.f / 362880.f)))));
    *c = sign * (1.f + x2 * (-0.5f + x2 * (1.f / 24.f + x2 * (-1.f / 720.f + x2 * (1.f / 40320.f + x2 * (-1.f / 3628800.f))))));
}
static const char* g_why = "";
static void stage(const char* what) { char m[120]; int p = cat(m, 0, 120, "[v4.4]     stage: "); cat(m, p, 120, what); logline(m); }

typedef struct { Vec3 pos; float c, s; } Frame;        
static int entity_frame(U32 ent, Frame* f) {
    U8 e[0x38], mat[0x40];
    U32 m;
    if (!mem_read(ent, e, sizeof(e))) { g_why = "entity not readable"; return 0; }
    m = u32(e + 0x14);
    if (m) {
        float rx, ry, rz, fx, fy, fz, ux, uy, uz;
        if (!mem_read(m, mat, sizeof(mat))) { g_why = "entity matrix not readable"; return 0; }
        rx = f32(mat); ry = f32(mat + 4); rz = f32(mat + 8);
        fx = f32(mat + 0x10); fy = f32(mat + 0x14); fz = f32(mat + 0x18);
        ux = f32(mat + 0x20); uy = f32(mat + 0x24); uz = f32(mat + 0x28);
        if (!close(uz, 1.f, .02f) || ab(ux) > .02f || ab(uy) > .02f || ab(rz) > .02f || ab(fz) > .02f) { g_why = "object is tilted"; return 0; }
        if (!close(rx, fy, .02f) || !close(ry, -fx, .02f) || !close(rx * rx + ry * ry, 1.f, .04f)) { g_why = "object is scaled"; return 0; }
        f->c = rx; f->s = ry;
        f->pos.x = f32(mat + 0x30); f->pos.y = f32(mat + 0x34); f->pos.z = f32(mat + 0x38);
    } else {
        float heading = f32(e + 0x10);
        if (heading != heading || ab(heading) > 100.f) { g_why = "invalid heading"; return 0; }
        sincos_f(heading, &f->s, &f->c);
        f->pos.x = f32(e + 4); f->pos.y = f32(e + 8); f->pos.z = f32(e + 0xC);
    }
    if (!position_ok(&f->pos)) { g_why = "invalid position"; return 0; }
    return 1;
}
static Vec3 to_local(const Frame* f, Vec3 w) {
    float dx = w.x - f->pos.x, dy = w.y - f->pos.y; Vec3 l;
    l.x = dx * f->c + dy * f->s; l.y = -dx * f->s + dy * f->c; l.z = w.z - f->pos.z;
    return l;
}
static Vec3 to_world(const Frame* f, Vec3 l) {
    Vec3 w;
    w.x = f->pos.x + l.x * f->c - l.y * f->s; w.y = f->pos.y + l.x * f->s + l.y * f->c; w.z = f->pos.z + l.z;
    return w;
}
static Vec3 dir_local(const Frame* f, Vec3 d) { Vec3 l; l.x = d.x * f->c + d.y * f->s; l.y = -d.x * f->s + d.y * f->c; l.z = d.z; return l; }
static Vec3 dir_world(const Frame* f, Vec3 d) { Vec3 w; w.x = d.x * f->c - d.y * f->s; w.y = d.x * f->s + d.y * f->c; w.z = d.z; return w; }

typedef struct {
    U32 entity, model, atomic, geom, modelInfo, colModel, colData;
    Frame frame;
} Target;

static int model_indestructible(U32 model) {
    return (model >= 11484u && model <= 11489u) || (model >= 11539u && model <= 11541u) || model == 11623u || model == 16376u;
}

#include "harbour_ids.h"
static int id_in(const unsigned short* list, U32 n, U32 model) {
    U32 lo = 0, hi = n;
    while (lo < hi) { U32 mid = (lo + hi) / 2u; if (list[mid] == model) return 1; if (list[mid] < model) lo = mid + 1u; else hi = mid; }
    return 0;
}
static int model_harbour(U32 model) { return id_in(g_harbourIds, sizeof(g_harbourIds) / sizeof(g_harbourIds[0]), model); }
static int model_landscape(U32 model) { return id_in(g_landIds, sizeof(g_landIds) / sizeof(g_landIds[0]), model); }       
static int inspect(U32 ent, Target* t) {
    U8 e[0x38], atom[0x20], cm[0x30];
    U32 mi = 0;
    if (!entity_frame(ent, &t->frame)) return 0;
    if (!mem_read(ent, e, sizeof(e))) { g_why = "entity not readable"; return 0; }
    t->entity = ent; t->model = u16(e + 0x22);
    if (t->model < 1u || t->model > 19999u) { g_why = "model id out of range"; return 0; }
    if (model_indestructible(t->model)) { g_why = "the dam: indestructible"; return 0; }
    if (model_harbour(t->model)) { g_why = "a dock, pier, quay or ship of the harbour: left alone"; return 0; }
    t->atomic = u32(e + 0x18);
    if (!t->atomic || !mem_read(t->atomic, atom, sizeof(atom))) { g_why = "render object not loaded"; return 0; }
    if (atom[0] != 1) { g_why = "render object is not a single atomic"; return 0; }
    t->geom = u32(atom + 0x18);
    if (!t->geom) { g_why = "no geometry"; return 0; }
    if (!mem_read(ADDR_MODEL_INFO_PTRS + t->model * 4u, &mi, 4) || !mi) { g_why = "no model info"; return 0; }
    t->modelInfo = mi;
    if (!mem_read(mi + 0x14, &t->colModel, 4) || !t->colModel || !mem_read(t->colModel, cm, sizeof(cm))) { g_why = "no collision model"; return 0; }
    t->colData = u32(cm + 0x2c);
    if (!t->colData) { g_why = "collision data not loaded"; return 0; }
    if (!(cm[0x29] & 2u)) { g_why = "collision data is not a single allocation"; return 0; }
    return 1;
}

static Vec3 g_cPos[GM_MAXV]; static U16 g_cTri[GM_MAXT * 3]; static U16 g_cAux[GM_MAXT];
static Vec3 g_rPos[GM_MAXV]; static U16 g_rTri[GM_MAXT * 3]; static U16 g_rAux[GM_MAXT];
static float g_rUv0[GM_MAXV * 2], g_rUv1[GM_MAXV * 2], g_rNrm[GM_MAXV * 3];
static U8 g_rPre[GM_MAXV * 4], g_rNight[GM_MAXV * 4], g_rDay[GM_MAXV * 4];
static U8 g_io[GM_MAXT * 8];                      
static U8 g_extra[MAX_EXTRA];
static U8 g_groups[MAX_GROUPS * 28];
static U16 g_sortKey[GM_MAXT]; static U16 g_sortTri[GM_MAXT * 3]; static U16 g_sortAux[GM_MAXT];
static U32 g_bucket[4097];
static U8 g_cFlag[GM_MAXT], g_rFlag[GM_MAXT];
static Vec3 g_holeTri[MAX_HOLE_TRIS * 3]; static U32 g_nHoleTri;
static U8 g_sheet[256]; static int g_sheetReady;
static GmMesh g_cm, g_rm;
 
static void load_sheet_surfaces(void) {
    U32 i;
    if (g_sheetReady) return;
    g_sheetReady = 1;

    for (i = 0; i < 179u; i++) g_sheet[i] = (peek32(ADDR_SURFACE_INFOS + 0x90u + i * 12u + 4u) & 0x00002000u) ? 1 : 0;
}

typedef struct {
    U32 nSpheres, nBoxes, nLines, flags, extraBytes, planes, boxesConverted, spheresConverted;
    U32 pSpheres, pBoxes, pLines, pVerts, pTris;
} ColInfo;

static int g_sphereTris;       
static int read_col(const Target* t, ColInfo* ci) {
    static const U8 quad[6][4] = { {1,3,7,5}, {0,4,6,2}, {2,6,7,3}, {0,1,5,4}, {4,5,7,6}, {0,2,3,1} };    
    U8 h[0x30]; U32 nt, nv = 0, i, k, maxIndex = 0, nBoxes;
    if (!mem_read(t->colData, h, sizeof(h))) { g_why = "collision header not readable"; return 0; }
    ci->nSpheres = u16(h); nBoxes = u16(h + 2); nt = u16(h + 4); ci->nLines = h[6]; ci->flags = h[7];
    ci->pSpheres = u32(h + 8); ci->pBoxes = u32(h + 0xC); ci->pLines = u32(h + 0x10);
    ci->pVerts = u32(h + 0x14); ci->pTris = u32(h + 0x18); ci->planes = u32(h + 0x1C);
    ci->nBoxes = 0;
    if (ci->flags & 1u) { g_why = "collision uses disks"; return 0; }
    if (nt > MAX_SRC_T || (nt && (!ci->pVerts || !ci->pTris)) || (nBoxes && !ci->pBoxes)) { g_why = "collision mesh unusable"; return 0; }
    if (!nt && !nBoxes && !ci->nSpheres) { g_why = "collision has no shapes"; return 0; }
    ci->extraBytes = ci->nSpheres * 0x14u + ci->nLines * 0x20u;
    if (ci->extraBytes > MAX_EXTRA || nBoxes * 0x1Cu > MAX_EXTRA) { g_why = "too many collision primitives"; return 0; }
    if ((ci->nSpheres && !ci->pSpheres) || (ci->nLines && !ci->pLines)) { g_why = "collision primitive pointers missing"; return 0; }
    if (nt) {
        if (!mem_read(ci->pTris, g_io, nt * 8u)) { g_why = "collision triangles not readable"; return 0; }
        for (i = 0; i < nt; i++) {
            U32 a = u16(g_io + i * 8), b = u16(g_io + i * 8 + 2), c = u16(g_io + i * 8 + 4);
            g_cTri[i * 3] = (U16)a; g_cTri[i * 3 + 1] = (U16)b; g_cTri[i * 3 + 2] = (U16)c;
            g_cAux[i] = (U16)u16(g_io + i * 8 + 6);
            if (a > maxIndex) maxIndex = a; if (b > maxIndex) maxIndex = b; if (c > maxIndex) maxIndex = c;
        }
        nv = maxIndex + 1;
        if (nv > MAX_SRC_V) { g_why = "collision mesh too large"; return 0; }
        if (!mem_read(ci->pVerts, g_io, nv * 6u)) { g_why = "collision vertices not readable"; return 0; }
        for (i = 0; i < nv; i++) {
            g_cPos[i].x = (float)(S16)u16(g_io + i * 6) / 128.f;
            g_cPos[i].y = (float)(S16)u16(g_io + i * 6 + 2) / 128.f;
            g_cPos[i].z = (float)(S16)u16(g_io + i * 6 + 4) / 128.f;
        }
    }
    if (nBoxes) {
        if (nv + nBoxes * 8u > MAX_SRC_V || nt + nBoxes * 12u > MAX_SRC_T) { g_why = "collision mesh too large"; return 0; }
        if (!mem_read(ci->pBoxes, g_io, nBoxes * 0x1Cu)) { g_why = "collision boxes not readable"; return 0; }
        for (i = 0; i < nBoxes; i++) {
            const U8* bx = g_io + i * 0x1Cu; U16 aux = (U16)(bx[0x18] | (bx[0x1A] << 8));
            float lo[3], hi[3];
            lo[0] = f32(bx); lo[1] = f32(bx + 4); lo[2] = f32(bx + 8); hi[0] = f32(bx + 12); hi[1] = f32(bx + 16); hi[2] = f32(bx + 20);
            for (k = 0; k < 8; k++) {
                g_cPos[nv + k].x = (k & 1u) ? hi[0] : lo[0]; g_cPos[nv + k].y = (k & 2u) ? hi[1] : lo[1]; g_cPos[nv + k].z = (k & 4u) ? hi[2] : lo[2];
                if (!position_ok(&g_cPos[nv + k]) || ab(g_cPos[nv + k].x) > 255.f || ab(g_cPos[nv + k].y) > 255.f || ab(g_cPos[nv + k].z) > 255.f) { g_why = "collision box out of range"; return 0; }
            }
            for (k = 0; k < 6; k++) {
                U32 a = nv + quad[k][0], b = nv + quad[k][1], c = nv + quad[k][2], d = nv + quad[k][3];
                 
                g_cTri[nt * 3] = (U16)a; g_cTri[nt * 3 + 1] = (U16)c; g_cTri[nt * 3 + 2] = (U16)b; g_cAux[nt++] = aux;
                g_cTri[nt * 3] = (U16)a; g_cTri[nt * 3 + 1] = (U16)d; g_cTri[nt * 3 + 2] = (U16)c; g_cAux[nt++] = aux;
            }
            nv += 8;
        }
    }
    ci->boxesConverted = nBoxes; ci->spheresConverted = 0;

    if (g_sphereTris && ci->nSpheres && ci->nSpheres <= 64u && nv + ci->nSpheres * 42u <= MAX_SRC_V && nt + ci->nSpheres * 80u <= MAX_SRC_T && mem_read(ci->pSpheres, g_io, ci->nSpheres * 0x14u)) {
        static const float T = 1.6180340f;
        static const float iv[12][3] = { {-1,T,0}, {1,T,0}, {-1,-T,0}, {1,-T,0}, {0,-1,T}, {0,1,T}, {0,-1,-T}, {0,1,-T}, {T,0,-1}, {T,0,1}, {-T,0,-1}, {-T,0,1} };
        static const U8 ifc[20][3] = { {0,11,5}, {0,5,1}, {0,1,7}, {0,7,10}, {0,10,11}, {1,5,9}, {5,11,4}, {11,10,2}, {10,7,6}, {7,1,8}, {3,9,4}, {3,4,2}, {3,2,6}, {3,6,8}, {3,8,9}, {4,9,5}, {2,4,11}, {6,2,10}, {8,6,7}, {9,8,1} };    
        int sane = 1, big = 0;
        for (i = 0; i < ci->nSpheres; i++) {
            const U8* sp = g_io + i * 0x14u; Vec3 c; float r = f32(sp + 12);
            c.x = f32(sp); c.y = f32(sp + 4); c.z = f32(sp + 8);
            if (!position_ok(&c) || !(r > 0.05f && r < 60.f) || ab(c.x) + r > 250.f || ab(c.y) + r > 250.f || ab(c.z) + r > 250.f) sane = 0;
            if (r >= 1.f) big = 1;
        }
        if (sane && big) {
            for (i = 0; i < ci->nSpheres; i++) {
                const U8* sp = g_io + i * 0x14u; Vec3 c, u[42]; float r = f32(sp + 12) * 1.03f; U16 aux = (U16)(sp[16] | (sp[18] << 8)); U8 mid[12][12]; U32 nu = 12, f, e;
                c.x = f32(sp); c.y = f32(sp + 4); c.z = f32(sp + 8);
                for (k = 0; k < 12; k++) { u[k].x = iv[k][0]; u[k].y = iv[k][1]; u[k].z = iv[k][2]; }
                memset(mid, 0xFF, sizeof(mid));
                for (f = 0; f < 20u; f++) for (e = 0; e < 3u; e++) {
                    U32 a = ifc[f][e], b = ifc[f][(e + 1u) % 3u];
                    if (mid[a][b] == 0xFFu) { u[nu].x = u[a].x + u[b].x; u[nu].y = u[a].y + u[b].y; u[nu].z = u[a].z + u[b].z; mid[a][b] = mid[b][a] = (U8)nu++; }
                }
                for (k = 0; k < 42; k++) { float l = gm_sqrt(gm_dot(u[k], u[k])); g_cPos[nv + k].x = c.x + u[k].x * r / l; g_cPos[nv + k].y = c.y + u[k].y * r / l; g_cPos[nv + k].z = c.z + u[k].z * r / l; }
                for (f = 0; f < 20u; f++) {
                    U32 a = ifc[f][0], b = ifc[f][1], cc = ifc[f][2], ab_ = mid[a][b], bc = mid[b][cc], ca = mid[cc][a]; U32 q[4][3], j;
                    q[0][0] = a; q[0][1] = ab_; q[0][2] = ca; q[1][0] = b; q[1][1] = bc; q[1][2] = ab_; q[2][0] = cc; q[2][1] = ca; q[2][2] = bc; q[3][0] = ab_; q[3][1] = bc; q[3][2] = ca;
                     
                    for (j = 0; j < 4u; j++) { g_cTri[nt * 3] = (U16)(nv + q[j][0]); g_cTri[nt * 3 + 1] = (U16)(nv + q[j][2]); g_cTri[nt * 3 + 2] = (U16)(nv + q[j][1]); g_cAux[nt++] = aux; }
                }
                nv += 42;
            }
            ci->spheresConverted = ci->nSpheres; ci->nSpheres = 0; ci->extraBytes = ci->nLines * 0x20u;
        }
    }
    memset(&g_cm, 0, sizeof(g_cm));
    g_cm.nv = nv; g_cm.nt = nt; g_cm.pos = g_cPos; g_cm.tri = g_cTri; g_cm.aux = g_cAux; g_cm.normalAttr = -1;
    g_cm.flag = g_cFlag; memset(g_cFlag, 0, nt);
    return 1;
}
static S16 quant(float v) {
    float q = v * 128.f; int i = (int)(q < 0.f ? q - 0.5f : q + 0.5f);
    if (i > 32767) i = 32767; if (i < -32767) i = -32767;
    return (S16)i;
}

static U32 build_groups(GmMesh* m) {
    Vec3 lo = m->pos[m->tri[0]], hi = lo; U32 t, k, n = 0, start;
    float cell;
    for (t = 0; t < m->nt * 3; t++) {
        Vec3 p = m->pos[m->tri[t]];
        if (p.x < lo.x) lo.x = p.x; if (p.y < lo.y) lo.y = p.y; if (p.x > hi.x) hi.x = p.x; if (p.y > hi.y) hi.y = p.y;
    }
    cell = GROUP_CELL;
    while ((hi.x - lo.x) / cell >= 64.f || (hi.y - lo.y) / cell >= 64.f) cell *= 2.f;
    memset(g_bucket, 0, sizeof(g_bucket));
    for (t = 0; t < m->nt; t++) {
        Vec3 a = m->pos[m->tri[t * 3]], b = m->pos[m->tri[t * 3 + 1]], c = m->pos[m->tri[t * 3 + 2]];
        U32 cx = (U32)(((a.x + b.x + c.x) / 3.f - lo.x) / cell), cy = (U32)(((a.y + b.y + c.y) / 3.f - lo.y) / cell);
        if (cx > 63) cx = 63; if (cy > 63) cy = 63;
        g_sortKey[t] = (U16)(cy * 64 + cx); g_bucket[g_sortKey[t] + 1]++;
    }
    for (k = 0; k < 4096; k++) g_bucket[k + 1] += g_bucket[k];
    for (t = 0; t < m->nt; t++) {
        U32 d = g_bucket[g_sortKey[t]]++;
        g_sortTri[d * 3] = m->tri[t * 3]; g_sortTri[d * 3 + 1] = m->tri[t * 3 + 1]; g_sortTri[d * 3 + 2] = m->tri[t * 3 + 2];
        g_sortAux[d] = m->aux[t];
    }
     
    memcpy(m->tri, g_sortTri, m->nt * 6u); memcpy(m->aux, g_sortAux, m->nt * 2u);
    start = 0;
    for (k = 0; k < 4096 && start < m->nt; k++) {
        U32 end = g_bucket[k];
        while (start < end) {
            U32 last = start + GROUP_MAX_TRIS - 1, i; Vec3 bl, bh; U8* g;
            if (last >= end) last = end - 1;
            if (n >= MAX_GROUPS) return 0;
            bl = m->pos[m->tri[start * 3]]; bh = bl;
            for (i = start * 3; i < (last + 1) * 3; i++) {
                Vec3 p = m->pos[m->tri[i]];
                if (p.x < bl.x) bl.x = p.x; if (p.y < bl.y) bl.y = p.y; if (p.z < bl.z) bl.z = p.z;
                if (p.x > bh.x) bh.x = p.x; if (p.y > bh.y) bh.y = p.y; if (p.z > bh.z) bh.z = p.z;
            }
            g = g_groups + n * 28;
            putf(g, bl.x - 0.02f); putf(g + 4, bl.y - 0.02f); putf(g + 8, bl.z - 0.02f);
            putf(g + 12, bh.x + 0.02f); putf(g + 16, bh.y + 0.02f); putf(g + 20, bh.z + 0.02f);
            put16(g + 24, start); put16(g + 26, last);
            n++; start = last + 1;
        }
    }
    return n;
}

static U32 g_statCv0, g_statCv1, g_statCt0, g_statCt1, g_statGroups;
static ColInfo g_ci; static U32 g_nGroups;
static U32 g_statHoleC, g_statHoleR;
static U32 g_statShell, g_statShellC;         
#ifdef HOST_TEST
static Vec3 g_dbgStay[16000]; static U32 g_dbgStayN;      
#endif

#define MAX_UNDO 512u
#define UNDO_MAX_BYTES (96u * 1024u * 1024u)
typedef struct { U32 model, snap, snapBytes, curGeom, origCol, curCol; U8 bounds[0x28]; U32 keptOrig; } Undo;       
static Undo g_undo[MAX_UNDO]; static U32 g_nUndo, g_undoBytes; static int g_undoOff, g_undoFull;
static U32 g_pendSnap, g_pendBytes, g_pendGeom;        
static Undo* undo_find(U32 model) { U32 i; for (i = 0; i < g_nUndo; i++) if (g_undo[i].model == model) return &g_undo[i]; return 0; }
static Undo* undo_for(U32 model) {
    Undo* u = undo_find(model);
    if (u) return u;
    if (g_nUndo >= MAX_UNDO) {
        if (!g_undoFull) { g_undoFull = 1; logline("[v4.4] very many objects changed: the ones changed from now on cannot be reset with F8 (they become whole again when the game loads them afresh)."); }
        return 0;
    }
    u = &g_undo[g_nUndo++]; memset(u, 0, sizeof(*u)); u->model = model;
    return u;
}
static void col_after_cut(GmMesh* m, Vec3 C, float R, Vec3 Q, GmStats* st);
 
static int col_finish(void) {
    U32 i, off;
    for (i = 0; i < g_cm.nv; i++) {              
        g_cPos[i].x = (float)quant(g_cPos[i].x) / 128.f; g_cPos[i].y = (float)quant(g_cPos[i].y) / 128.f; g_cPos[i].z = (float)quant(g_cPos[i].z) / 128.f;
    }
#ifdef HOST_TEST
    { extern char* getenv(const char*); if (getenv("HOST_COLDBG")) printf("COLDBG built v %u t %u\n", g_cm.nv, g_cm.nt); }
#endif
    gm_drop_degenerate(&g_cm);
    gm_compact(&g_cm);
#ifdef HOST_TEST
    { extern char* getenv(const char*); if (getenv("HOST_COLDBG")) printf("COLDBG kept v %u t %u\n", g_cm.nv, g_cm.nt); }
#endif
    if (g_cm.nv > g_meshLimit || g_cm.nt > g_meshLimit) { g_why = FULL_TEXT; return -1; }
    if (g_cm.nt < 1) return 2;                   
    g_nGroups = g_cm.nt > 80 ? build_groups(&g_cm) : 0;
     
    off = 0;
    if (g_ci.nSpheres) { if (!mem_read(g_ci.pSpheres, g_extra + off, g_ci.nSpheres * 0x14u)) { g_why = "collision spheres not readable"; return -1; } off += g_ci.nSpheres * 0x14u; }
    if (g_ci.nLines) { if (!mem_read(g_ci.pLines, g_extra + off, g_ci.nLines * 0x20u)) { g_why = "collision lines not readable"; return -1; } }
    return 1;
}
#define ROOMS 0       
static int g_roomWanted; static Vec3 g_roomP, g_roomD; static float g_roomR, g_roomDims[5]; static U32 g_roomMade; static int g_roomDimsOk;       
static int room_build(GmMesh* m, const GmMesh* probe, Vec3 P, Vec3 din, float R, const float* box, U32 limit, U16 aux);
typedef struct { U32 entity; Vec3 lo, hi; } RoomMade;       
#define ROOMS_KEPT 64u
static RoomMade g_rooms[ROOMS_KEPT]; static U32 g_nRooms;
static int room_known(U32 entity, Vec3 q) { U32 i; for (i = 0; i < ROOMS_KEPT; i++) { const RoomMade* r = &g_rooms[i]; if (r->entity == entity && q.x > r->lo.x && q.x < r->hi.x && q.y > r->lo.y && q.y < r->hi.y && q.z > r->lo.z && q.z < r->hi.z) return 1; } return 0; }
static void room_note(U32 entity, const Vec3* c, U32 n) { RoomMade* r = &g_rooms[g_nRooms++ % ROOMS_KEPT]; U32 i; r->entity = entity; r->lo = r->hi = c[0];
    for (i = 1; i < n; i++) { if (c[i].x < r->lo.x) r->lo.x = c[i].x; if (c[i].y < r->lo.y) r->lo.y = c[i].y; if (c[i].z < r->lo.z) r->lo.z = c[i].z; if (c[i].x > r->hi.x) r->hi.x = c[i].x; if (c[i].y > r->hi.y) r->hi.y = c[i].y; if (c[i].z > r->hi.z) r->hi.z = c[i].z; }
    r->lo.x -= 0.4f; r->lo.y -= 0.4f; r->lo.z -= 0.4f; r->hi.x += 0.4f; r->hi.y += 0.4f; r->hi.z += 0.4f; }
static Vec3 room_dir(void) { Vec3 d = gm_shell_n, z0 = { 0.f, 0.f, 0.f }; d.z = 0.f; if (gm_dot(d, d) < 0.09f) { d = gm_shell_d; d.z = 0.f; }
    { Vec3 w = gm_shell_d; w.z = 0.f; if (gm_dot(w, w) > 1e-6f && gm_dot(d, w) < 0.3f * gm_sqrt(gm_dot(d, d) * gm_dot(w, w))) return z0; }       
    return d; }       
static int prepare_col(const Target* t, Vec3 C, float R, Vec3 Q, float h, float depth, int sheetsOnly) {
    GmStats st; U32 i; int r;
    if (!read_col(t, &g_ci)) return -1;
    g_statCv0 = g_cm.nv; g_statCt0 = g_cm.nt;
     
    g_nHoleTri = 0; (void)depth;
    if (gm_mark_thin(&g_cm, C, R, 0.f, 1, g_sheet))
        for (i = 0; i < g_cm.nt && g_nHoleTri < MAX_HOLE_TRIS; i++) if (g_cFlag[i]) {
            g_holeTri[g_nHoleTri * 3] = g_cPos[g_cTri[i * 3]]; g_holeTri[g_nHoleTri * 3 + 1] = g_cPos[g_cTri[i * 3 + 1]]; g_holeTri[g_nHoleTri * 3 + 2] = g_cPos[g_cTri[i * 3 + 2]];
            g_nHoleTri++;
        }
    if (sheetsOnly) return 1;
    gm_after_cut = col_after_cut;
    r = gm_crater(&g_cm, C, R, Q, h, 1.f, 0, 0, &st);
    gm_after_cut = 0;
    if (r < 0) { g_why = FULL_TEXT; return -1; }
#ifdef HOST_TEST
    for (i = 0; i < g_cm.nv && g_dbgStayN < 16000u; i++) if (gm_clamp[i] >= 0.f) g_dbgStay[g_dbgStayN++] = g_cPos[i];
#endif
    if (r == 0) return 0;
    g_statShellC = st.shell < st.holeTris ? st.shell : st.holeTris; g_statHoleC = st.holeTris - g_statShellC;
    if (g_roomWanted) { U8 cmb[0x18]; float box[6]; if (mem_read(t->colModel, cmb, sizeof(cmb))) { memcpy(box, cmb, 24);
        room_build(&g_cm, &g_cm, g_roomP, g_roomD, g_roomR, box, g_meshLimit - g_meshLimit / 4u, (U16)(6u | (g_cm.nt ? (g_cAux[0] & 0xFF00u) : 0u))); } }       
    return col_finish();
}

static void col_planes_off(U32 colData) { U32 pl = 0; if (colData && mem_read(colData + 0x1Cu, &pl, 4) && pl) game_remove_planes(colData); }
static void col_free(U32 colData) { col_planes_off(colData); game_free(colData); }

#define ADDR_STATIC_SHADOWS  0xC4A030u       
#define ADDR_EMPTY_BUNCHES   0xC403D8u       
static U32 g_shadowsFreed;
static void shadows_refresh(Vec3 c, float r) {
    U32 i;
    for (i = 0; i < 48u; i++) {
        U32 base = ADDR_STATIC_SHADOWS + i * 0x40u, poly = 0, it, nx = 0, head = 0, k, zero = 0; float pos[3];
        if (!mem_read(base + 4u, &poly, 4) || !poly || !mem_read(base + 0xCu, pos, 12)) continue;
        if ((pos[0] - c.x) * (pos[0] - c.x) + (pos[1] - c.y) * (pos[1] - c.y) > (r + 12.f) * (r + 12.f)) continue;
        for (it = poly, k = 0; k < 4000u && mem_read(it + 0x54u, &nx, 4) && nx; k++) it = nx;       
        if (nx || !mem_read(ADDR_EMPTY_BUNCHES, &head, 4)) continue;
        mem_write(it + 0x54u, &head, 4); mem_write(ADDR_EMPTY_BUNCHES, &poly, 4);       
        mem_write(base + 4u, &zero, 4); mem_write(base, &zero, 4); g_shadowsFreed++;
    }
}
static int commit_col(const Target* t) {
    const ColInfo ci = g_ci; U8 hdr[0x30], cm[0x30], cm0[0x28]; U32 i, nGroups = g_nGroups, size, off, base, oVerts, oGroups, oTris, vbytes;
    Vec3 lo, hi, cen; float radius, r2;
    int r;
    if (!mem_read(t->colModel, cm, sizeof(cm)) || u32(cm + 0x2c) != t->colData) { g_why = "collision model changed meanwhile"; return -1; }
    memcpy(cm0, cm, sizeof(cm0));

    vbytes = (g_cm.nv * 6u + 3u) & ~3u;
    oVerts = 0x30u + ci.extraBytes; oGroups = oVerts + vbytes; oTris = oGroups + (nGroups ? nGroups * 28u + 4u : 0u);
    size = oTris + g_cm.nt * 8u;
    base = game_malloc(size);
    if (!base) { g_why = "game allocator returned no memory"; return -1; }
    memset(hdr, 0, sizeof(hdr));
    put16(hdr, ci.nSpheres); put16(hdr + 2, ci.nBoxes); put16(hdr + 4, g_cm.nt); hdr[6] = (U8)ci.nLines;
    hdr[7] = (U8)((nGroups ? 2u : 0u) | (ci.flags & 4u));
    off = base + 0x30u;
    if (ci.nSpheres) { put32(hdr + 8, off); off += ci.nSpheres * 0x14u; }
    if (ci.nBoxes) { put32(hdr + 0xC, off); off += ci.nBoxes * 0x1Cu; }
    if (ci.nLines) { put32(hdr + 0x10, off); }
    put32(hdr + 0x14, base + oVerts); put32(hdr + 0x18, base + oTris);    
    if (ci.flags & 4u) {                                                    
        put32(hdr + 0x20, g_cm.nt); put32(hdr + 0x24, g_cm.nv); put32(hdr + 0x28, base + oVerts); put32(hdr + 0x2C, base + oTris);
    }
    lo.x = f32(cm); lo.y = f32(cm + 4); lo.z = f32(cm + 8); hi.x = f32(cm + 0xC); hi.y = f32(cm + 0x10); hi.z = f32(cm + 0x14);
    cen.x = f32(cm + 0x18); cen.y = f32(cm + 0x1C); cen.z = f32(cm + 0x20); radius = f32(cm + 0x24); r2 = radius * radius;
    memset(g_io, 0, vbytes);
    for (i = 0; i < g_cm.nv; i++) {
        Vec3 p = g_cPos[i]; float d2 = gm_dist2(p, cen);
        put16(g_io + i * 6, (U32)(U16)quant(p.x)); put16(g_io + i * 6 + 2, (U32)(U16)quant(p.y)); put16(g_io + i * 6 + 4, (U32)(U16)quant(p.z));
        if (p.x - 0.05f < lo.x) lo.x = p.x - 0.05f; if (p.y - 0.05f < lo.y) lo.y = p.y - 0.05f; if (p.z - 0.05f < lo.z) lo.z = p.z - 0.05f;
        if (p.x + 0.05f > hi.x) hi.x = p.x + 0.05f; if (p.y + 0.05f > hi.y) hi.y = p.y + 0.05f; if (p.z + 0.05f > hi.z) hi.z = p.z + 0.05f;
        if (d2 > r2) r2 = d2;
    }
    if (r2 > radius * radius) radius = gm_sqrt(r2) + 0.05f;
    r = mem_write(base, hdr, 0x30u) && (!ci.extraBytes || mem_write(base + 0x30u, g_extra, ci.extraBytes)) && mem_write(base + oVerts, g_io, vbytes);
    if (r && nGroups) { U8 n4[4]; put32(n4, nGroups); r = mem_write(base + oGroups, g_groups, nGroups * 28u) && mem_write(base + oTris - 4u, n4, 4); }
    if (r) {
        for (i = 0; i < g_cm.nt; i++) {
            put16(g_io + i * 8, g_cTri[i * 3]); put16(g_io + i * 8 + 2, g_cTri[i * 3 + 1]); put16(g_io + i * 8 + 4, g_cTri[i * 3 + 2]);
            put16(g_io + i * 8 + 6, g_cAux[i]);
        }
        r = mem_write(base + oTris, g_io, g_cm.nt * 8u);
    }
    if (!r) { game_free(base); g_why = "new collision block not writable"; return -1; }
     
    putf(cm, lo.x); putf(cm + 4, lo.y); putf(cm + 8, lo.z); putf(cm + 0xC, hi.x); putf(cm + 0x10, hi.y); putf(cm + 0x14, hi.z); putf(cm + 0x24, radius);
    col_planes_off(t->colData);       
    put32(cm + 0x2c, base);
    if (!mem_write(t->colModel, cm, sizeof(cm))) { game_free(base); g_why = "collision model not writable"; return -1; }
    {  
      Undo* u = undo_find(t->model); int keep = 0;
      if (!u && !g_undoOff) u = undo_for(t->model);
      if (u) {
          if (u->origCol && u->curCol != t->colData) { col_free(u->origCol); u->origCol = 0; }       
          if (!u->origCol && !g_undoOff) { u->origCol = t->colData; memcpy(u->bounds, cm0, sizeof(cm0)); keep = 1; }
          u->curCol = base;
      }
      if (!keep) col_free(t->colData); }
    g_statCv1 = g_cm.nv; g_statCt1 = g_cm.nt; g_statGroups = nGroups;
    { Vec3 cw = to_world(&t->frame, cen); shadows_refresh(cw, radius); }
    return 1;
}

typedef struct {
    U32 flags, nSets, nMat, pMat, pTri, pPre, pUv[2], pVerts, pNormals, morph, vcOffset, pNight, pDay, dnBalance;
    Vec3 sphC; float sphR;
} GeoInfo;
static int read_render(U32 geom, GeoInfo* gi) {
    U8 g[0x60], mt[0x1C], vc[12]; U32 nt, nv, i, k, off = 0;
    if (!mem_read(geom, g, sizeof(g))) { g_why = "geometry not readable"; return 0; }
    gi->flags = u32(g + 8); nt = u32(g + 0x10); nv = u32(g + 0x14); gi->nSets = u32(g + 0x1C);
    gi->pMat = u32(g + 0x20); gi->nMat = u32(g + 0x24); gi->pTri = u32(g + 0x2C); gi->pPre = u32(g + 0x30);
    gi->pUv[0] = u32(g + 0x34); gi->pUv[1] = u32(g + 0x38); gi->morph = u32(g + 0x5C);
    if (gi->flags & 0x01000000u) { g_why = "geometry is pre-instanced (no vertex data in memory)"; return 0; }
    if (u32(g + 0x18) != 1u) { g_why = "geometry has several morph targets"; return 0; }
    if (!nt || nt > MAX_SRC_T || nv < 3 || nv > MAX_SRC_V || !gi->pTri || !gi->morph) { g_why = "render mesh size outside limits"; return 0; }
    if (gi->nSets > 2) { g_why = "more than two UV sets"; return 0; }
    if (!gi->nMat || gi->nMat > 255 || !gi->pMat) { g_why = "material list unusable"; return 0; }
    if (!mem_read(gi->morph, mt, sizeof(mt)) || u32(mt) != geom) { g_why = "morph target invalid"; return 0; }
    gi->sphC.x = f32(mt + 4); gi->sphC.y = f32(mt + 8); gi->sphC.z = f32(mt + 0xC); gi->sphR = f32(mt + 0x10);
    gi->pVerts = u32(mt + 0x14); gi->pNormals = (gi->flags & 0x10u) ? u32(mt + 0x18) : 0;
    if (!gi->pVerts || !mem_read(gi->pVerts, g_rPos, nv * 12u)) { g_why = "render vertices not readable"; return 0; }
    if (!mem_read(gi->pTri, g_io, nt * 8u)) { g_why = "render triangles not readable"; return 0; }
    for (i = 0; i < nt; i++) {
        for (k = 0; k < 3; k++) { U32 v = u16(g_io + i * 8 + k * 2); if (v >= nv) { g_why = "render triangle index out of range"; return 0; } g_rTri[i * 3 + k] = (U16)v; }
        g_rAux[i] = (U16)u16(g_io + i * 8 + 6);
        if (g_rAux[i] >= gi->nMat) { g_why = "render material index out of range"; return 0; }
    }
    memset(&g_rm, 0, sizeof(g_rm));
    g_rm.nv = nv; g_rm.nt = nt; g_rm.pos = g_rPos; g_rm.tri = g_rTri; g_rm.aux = g_rAux; g_rm.normalAttr = -1;
    g_rm.flag = g_rFlag; memset(g_rFlag, 0, nt);
    for (k = 0; k < gi->nSets; k++) {
        float* dst = k ? g_rUv1 : g_rUv0;
        if (!gi->pUv[k] || !mem_read(gi->pUv[k], dst, nv * 8u)) { g_why = "texture coordinates not readable"; return 0; }
        g_rm.fa[g_rm.nf] = dst; g_rm.fdim[g_rm.nf] = 2; g_rm.nf++;
    }
    if (gi->pNormals) {
        if (!mem_read(gi->pNormals, g_rNrm, nv * 12u)) { g_why = "normals not readable"; return 0; }
        g_rm.normalAttr = (int)g_rm.nf; g_rm.fa[g_rm.nf] = g_rNrm; g_rm.fdim[g_rm.nf] = 3; g_rm.nf++;
    }
    if ((gi->flags & 8u) && gi->pPre) {
        if (!mem_read(gi->pPre, g_rPre, nv * 4u)) { g_why = "vertex colours not readable"; return 0; }
        g_rm.ba[g_rm.nb++] = g_rPre;
    } else gi->pPre = 0;
     
    gi->vcOffset = 0; gi->pNight = gi->pDay = 0; gi->dnBalance = 0;
    if (mem_read(ADDR_EXTRA_VC_OFFSET, &off, 4) && off >= 0x60u && off < 0x400u && mem_read(geom + off, vc, 12)) {
        gi->vcOffset = off; gi->pNight = u32(vc); gi->pDay = u32(vc + 4); gi->dnBalance = u32(vc + 8);
        if (gi->pNight) { if (!mem_read(gi->pNight, g_rNight, nv * 4u)) { g_why = "night colours not readable"; return 0; } g_rm.ba[g_rm.nb++] = g_rNight; }
        if (gi->pDay) { if (!mem_read(gi->pDay, g_rDay, nv * 4u)) { g_why = "day colours not readable"; return 0; } g_rm.ba[g_rm.nb++] = g_rDay; }
    }
    return 1;
}

static U32 g_rockMat; static int g_rockTried;
static U8 g_rockPix[ROCK_SIZE * ROCK_SIZE * 4u], g_rockMipA[ROCK_SIZE * ROCK_SIZE], g_rockMipB[ROCK_SIZE * ROCK_SIZE];
static U32 rock_raster(int withMips) {
    U8 r[0x34]; U32 raster, levels, lv, size = ROCK_SIZE, y; const U8* cur = g_rockPix; U8* next = g_rockMipA;
    raster = rw_raster_create(ROCK_SIZE, ROCK_SIZE, 32u, 0x04u | 0x0600u | (withMips ? 0x8000u : 0u));    
    if (!raster) return 0;
    if (!mem_read(raster, r, sizeof(r)) || u32(r + 0x14) != 32u) { rw_raster_destroy(raster); return 0; }
    levels = withMips ? rw_raster_num_levels(raster) : 1u;
    if (levels < 1u || levels > 8u) { rw_raster_destroy(raster); return 0; }
    for (lv = 0; lv < levels; lv++) {
        U32 px = rw_raster_lock(raster, lv, 1u | 4u), stride, ok = 1;         
        if (!px) { rw_raster_destroy(raster); return 0; }
        if (!mem_read(raster, r, sizeof(r))) ok = 0;
        stride = u32(r + 0x18);
        if (ok && (u32(r + 0xC) != size || stride < size * 4u)) ok = 0;       
        for (y = 0; ok && y < size; y++) ok = (U32)mem_write(px + y * stride, cur + y * size * 4u, size * 4u);
        rw_raster_unlock(raster);
        if (!ok) { rw_raster_destroy(raster); return 0; }
        if (size > 1u) { size = rock_halve(cur, size, next); cur = next; next = (next == g_rockMipA) ? g_rockMipB : g_rockMipA; }
    }
    return raster;
}
static U32 rock_material(void) {
    U32 raster, tex, mat, fa, zero = 0; int mips = 1;
    if (g_rockTried) return g_rockMat;
    g_rockTried = 1;
    stage("rock texture: generate");
    rock_generate(g_rockPix);
    stage("rock texture: raster");
    raster = rock_raster(1);
    if (!raster) { mips = 0; raster = rock_raster(0); }
    if (!raster) { logline("[v4.4] rock texture could not be created; craters keep the surrounding texture."); return 0; }
    stage("rock texture: texture + material");
    tex = rw_texture_create(raster);
    if (!tex) { rw_raster_destroy(raster); logline("[v4.4] RwTextureCreate failed; craters keep the surrounding texture."); return 0; }
    fa = (mips ? 6u : 2u) | 0x1100u;                  
    mem_write(tex + 0x50u, &fa, 4);
    mat = rw_material_create();
    if (!mat) { logline("[v4.4] RpMaterialCreate failed; craters keep the surrounding texture."); return 0; }
    rw_material_set_texture(mat, tex);
    mem_write(mat + 0x10u, &zero, 4);                 
    g_rockMat = mat;
    logline(mips ? "[v4.4] rock material ready (128x128, mipmapped)." : "[v4.4] rock material ready (128x128, no mipmaps).");
    return mat;
}

static void rock_mapping(const Frame* f, Vec3 n, float* M) {
    Vec3 aU = { 1, 0, 0 }, aV = { 0, 1, 0 }; float k = 1.f / ROCK_TILE_M, o;
    if (!(ab(n.z) >= ab(n.x) && ab(n.z) >= ab(n.y))) {
        aV.y = 0; aV.z = 1;
        if (ab(n.x) >= ab(n.y)) { aU.x = 0; aU.y = 1; }
    }
    M[0] = k * (aU.x * f->c + aU.y * f->s); M[1] = k * (-aU.x * f->s + aU.y * f->c); M[2] = k * aU.z;
    o = k * gm_dot(aU, f->pos); M[3] = o - (float)(int)o;
    M[4] = k * (aV.x * f->c + aV.y * f->s); M[5] = k * (-aV.x * f->s + aV.y * f->c); M[6] = k * aV.z;
    o = k * gm_dot(aV, f->pos); M[7] = o - (float)(int)o;
}

static U32 g_statRv0, g_statRv1, g_statRt0, g_statRt1, g_statAtomics, g_statWeld;
#define WELD_EPS 0.08f             
static U8 g_moved[GM_MAXV];

#define MAX_SHELL_TRIS 6000u
#define COL_AT_EPS 0.12f           
static Vec3 g_shellTri[MAX_SHELL_TRIS * 3]; static float g_shellBox[MAX_SHELL_TRIS * 6]; static U32 g_nShellTri;

static const Target* g_hookT; static int g_shellNote;       
static float g_hookDepth;
static int g_skipObj;                                       
static int g_veto;                                          
static U8 g_slab[20000]; static int g_hookRocky;                                               
static int g_scanOk, g_anyClamp; static Vec3 g_scanC; static float g_scanR;     
static void render_after_cut(GmMesh* m, Vec3 C, float R, Vec3 Q, GmStats* st) {
    U32 n, t; Vec3 dw; int nocull = 0;
    g_nShellTri = 0;
    g_anyClamp = 0; gm_sheet_mode = 0; g_veto = -1;
    { U8 point[0x2c]; U32 obj = 0; Vec3 ax, pb, pf, from, to; float rl = gm_sqrt(gm_dist2(Q, C)), sd = R - g_hookDepth;
      ax.x = (Q.x - C.x) / rl; ax.y = (Q.y - C.y) / rl; ax.z = (Q.z - C.z) / rl;
      pf.x = C.x - ax.x * (sd - 0.25f); pf.y = C.y - ax.y * (sd - 0.25f); pf.z = C.z - ax.z * (sd - 0.25f);       
      pb.x = C.x - ax.x * (sd + 0.3f); pb.y = C.y - ax.y * (sd + 0.3f); pb.z = C.z - ax.z * (sd + 0.3f);          
      if (peek16(g_hookT->modelInfo + 0x12u) & 0x40u) {

          Vec3 back; back.x = -ax.x; back.y = -ax.y; back.z = -ax.z;
          if (gm_enclosed(m, pf, back, 0, 0)) {       
              g_shellNote = 3;
               
              if (g_hookRocky && g_slab[g_hookT->model]) g_skipObj = 1;
              return;
          }
      } else {

          int ok = 1, side;
          nocull = 1;
          for (side = 0; side < 2 && ok; side++) {
              from = to_world(&g_hookT->frame, side ? pf : pb); to = from; to.z -= 150.f;
              memset(point, 0, sizeof(point)); obj = 0;
              ok = game_line_of_sight(&from, &to, point, &obj);
          }
          if (ok) { gm_sheet_mode = 1; gm_sheet_axis = ax; }
      } }
     
    gm_rock_aware_known = g_hookRocky && g_slab[g_hookT->model];
    n = gm_break(m, C, R, Q, 0);
    g_slab[g_hookT->model] = (U8)gm_far_side_seen;
    for (t = 0; t < m->nv; t++) if (gm_clamp[t] >= 0.f) { g_anyClamp = 1; break; }
    if (!n) return;

    if (!nocull) { Vec3 nw = dir_world(&g_hookT->frame, gm_shell_d); int enc = gm_enclosed(m, gm_shell_p, gm_shell_d, 0, 1);
        if (nw.z >= -0.5f && (enc || (gm_enc_nf < 3u && gm_enc_nb))) { g_veto = gm_thin_skin(m) ? 1 : 0; gm_unbreak(m, g_veto); g_shellNote = 1; return; } }       
     
    if (!nocull && gm_enclosed(m, gm_shell_p, gm_shell_d, 0, 1)) {
        Vec3 dl = gm_shell_d; U8 cmb[0x18]; int roomOk = 0;
        if (ROOMS && dl.x * dl.x + dl.y * dl.y > 0.5f * gm_dot(dl, dl) && mem_read(g_hookT->colModel, cmb, sizeof(cmb)) && f32(cmb + 20) - f32(cmb + 8) >= 5.f && !(g_hookT->model < 20000u && g_modelFell[g_hookT->model])) roomOk = 1;       
        if (!roomOk) { g_veto = gm_thin_skin(m) ? 1 : 0; gm_unbreak(m, g_veto); g_shellNote = 1; return; }       
        g_roomWanted = 1; g_roomP = gm_shell_p; g_roomD = room_dir(); g_roomR = R;
    }
     
    dw = dir_world(&g_hookT->frame, gm_shell_d);

    if (g_hookT->model < 20000u && g_modelFell[g_hookT->model]) { gm_unbreak(m, 2); g_veto = 2; g_shellNote = 2; g_roomWanted = 0; return; }
    { Vec3 nw = dir_world(&g_hookT->frame, gm_shell_n); if (nw.x * nw.x + nw.y * nw.y > 0.5f) dw = nw; }       
    if (dw.z < -0.5f) {
        U8 point[0x2c]; U32 obj = 0; Vec3 from = to_world(&g_hookT->frame, gm_shell_p), to;
        to.x = from.x + dw.x * 150.f; to.y = from.y + dw.y * 150.f; to.z = from.z + dw.z * 150.f;
        memset(point, 0, sizeof(point));
        if (!game_line_of_sight(&from, &to, point, &obj)) { gm_unbreak(m, 2); g_veto = 2; g_shellNote = 2; g_roomWanted = 0; return; }
    }
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_ROOMDBG")) printf("ROOMDBG model %u: n %u nocull %d dw (%.2f %.2f %.2f) wanted %d\n", g_hookT->model, n, nocull, dw.x, dw.y, dw.z, g_roomWanted); }
#endif
    if (ROOMS && !nocull && !g_roomWanted) {       
        U8 cmb[0x18];
        if (dw.x * dw.x + dw.y * dw.y > 0.5f * gm_dot(dw, dw) && mem_read(g_hookT->colModel, cmb, sizeof(cmb)) && f32(cmb + 20) - f32(cmb + 8) >= 5.f && f32(cmb + 12) - f32(cmb) < 150.f && f32(cmb + 16) - f32(cmb + 4) < 150.f && !(g_hookT->model < 20000u && g_modelFell[g_hookT->model])) {
#ifdef HOST_TEST
            { extern char* getenv(const char*); if (!getenv("HOST_NOROOM")) { g_roomWanted = 1; g_roomP = gm_shell_p; g_roomD = room_dir(); g_roomR = R; } }
#else
            g_roomWanted = 1; g_roomP = gm_shell_p; g_roomD = room_dir(); g_roomR = R;
#endif
        } }
    st->shell = n;
    for (t = 0; t < m->nt && g_nShellTri < MAX_SHELL_TRIS; t++) if (m->flag[t] == 2) {
        Vec3 a = m->pos[m->tri[t * 3]], b = m->pos[m->tri[t * 3 + 1]], c = m->pos[m->tri[t * 3 + 2]]; float* bb = g_shellBox + g_nShellTri * 6u;
        g_shellTri[g_nShellTri * 3] = a; g_shellTri[g_nShellTri * 3 + 1] = b; g_shellTri[g_nShellTri * 3 + 2] = c;
        bb[0] = (a.x < b.x ? (a.x < c.x ? a.x : c.x) : (b.x < c.x ? b.x : c.x)) - 0.3f; bb[3] = (a.x > b.x ? (a.x > c.x ? a.x : c.x) : (b.x > c.x ? b.x : c.x)) + 0.3f;
        bb[1] = (a.y < b.y ? (a.y < c.y ? a.y : c.y) : (b.y < c.y ? b.y : c.y)) - 0.3f; bb[4] = (a.y > b.y ? (a.y > c.y ? a.y : c.y) : (b.y > c.y ? b.y : c.y)) + 0.3f;
        bb[2] = (a.z < b.z ? (a.z < c.z ? a.z : c.z) : (b.z < c.z ? b.z : c.z)) - 0.3f; bb[5] = (a.z > b.z ? (a.z > c.z ? a.z : c.z) : (b.z > c.z ? b.z : c.z)) + 0.3f;
        g_nShellTri++;
    }
}
 
static void col_after_cut(GmMesh* m, Vec3 C, float R, Vec3 Q, GmStats* st) {
    U32 t, k;
    if (!g_scanOk || (!g_nShellTri && !g_anyClamp)) return;

    { U32 nn = gm_break_collect(&g_rm, C, R, Q, 0), v;
      for (v = 0; v < m->nv; v++) { gm_bnd[v] = 0; gm_seal[v] = 0; gm_next[v] = -1.f; gm_farv[v] = 0; if (gm_inside(m->pos[v], C, R, Q)) { float c = gm_break_point(&g_rm, nn, m->pos[v], COL_AT_EPS, C, Q); GM_KEEP(v, c); } }
      if (g_veto >= 0) { gm_unbreak(m, g_veto); return; }                  
      if (gm_break_split(m, &g_rm, &nn, COL_AT_EPS, C, R, Q, 0) < 0) { gm_break_failed = 1; return; } }
    for (t = 0; t < m->nt; t++) {
        Vec3 a, b, c, cen, n; float nl, w[3]; int c0, c1, c2;
        if (m->flag[t] || gm_far(m, t, C, R)) continue;
        a = m->pos[m->tri[t * 3]]; b = m->pos[m->tri[t * 3 + 1]]; c = m->pos[m->tri[t * 3 + 2]];
        c0 = gm_class(a, C, R); c1 = gm_class(b, C, R); c2 = gm_class(c, C, R);
        if (c0 < 0 || c1 < 0 || c2 < 0 || c0 + c1 + c2 == 0) continue;
        cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
        n = gm_cross(gm_sub(b, a), gm_sub(c, a)); nl = gm_sqrt(gm_dot(n, n));
        if (nl < 1e-12f) continue;
        for (k = 0; k < g_nShellTri; k++) {
            const float* bb = g_shellBox + k * 6u; Vec3 ha, hb, hc, hn, q; float hl, dp;
            if (cen.x < bb[0] || cen.x > bb[3] || cen.y < bb[1] || cen.y > bb[4] || cen.z < bb[2] || cen.z > bb[5]) continue;
            ha = g_shellTri[k * 3]; hb = g_shellTri[k * 3 + 1]; hc = g_shellTri[k * 3 + 2];
            hn = gm_cross(gm_sub(hb, ha), gm_sub(hc, ha)); hl = gm_sqrt(gm_dot(hn, hn));
            if (hl < 1e-12f) continue;
            dp = gm_dot(n, hn) / (nl * hl);
            if (dp > -0.7f && dp < 0.7f) continue;                                   
            q = gm_closest_on_tri(cen, ha, hb, hc, w);
            if (gm_dist2(cen, q) < 0.3f * 0.3f) { m->flag[t] = 2; st->shell++; break; }
        }
    }
}

static int render_prepare(const Target* t, Vec3 C, float R, GeoInfo* pgi, U32* pRock, U32* pRockIdx) {
    GeoInfo gi; U32 old = t->geom, i, rock, rockIdx = 0xFFFFu;
    if (!read_render(old, &gi)) return 0;
    g_statRv0 = g_rm.nv; g_statRt0 = g_rm.nt;

    gm_mark_thin(&g_rm, C, R, 0.f, 0, 0);
     
    rock = gi.nSets >= 1u ? rock_material() : 0u;
    if (rock) {
        for (i = 0; i < gi.nMat; i++) { U32 mat = 0; if (mem_read(gi.pMat + i * 4u, &mat, 4) && mat == rock) rockIdx = i; }
    }
    gm_solid_aux = rockIdx != 0xFFFFu ? rockIdx : 0xFFFFFFFFu;
    g_hookRocky = rockIdx != 0xFFFFu;
    if (g_nHoleTri) {
        for (i = 0; i < g_rm.nt; i++) {
            Vec3 pnt, a, b, c, n; float w[3], nl; U32 k;
            if (g_rFlag[i] || gm_far(&g_rm, i, C, R)) continue;
            a = g_rPos[g_rTri[i * 3]]; b = g_rPos[g_rTri[i * 3 + 1]]; c = g_rPos[g_rTri[i * 3 + 2]];
            pnt = gm_closest_on_tri(C, a, b, c, w);
            if (gm_dist2(pnt, C) >= R * R) continue;
            n = gm_cross(gm_sub(b, a), gm_sub(c, a)); nl = gm_sqrt(gm_dot(n, n));
            if (nl < 1e-12f || n.z > 0.7f * nl) continue;                            
            for (k = 0; k < g_nHoleTri; k++) {
                Vec3 ha = g_holeTri[k * 3], hb = g_holeTri[k * 3 + 1], hc = g_holeTri[k * 3 + 2], hn = gm_cross(gm_sub(hb, ha), gm_sub(hc, ha)), q; float hl = gm_sqrt(gm_dot(hn, hn)), dp;
                if (hl < 1e-12f) continue;
                dp = gm_dot(n, hn) / (nl * hl);
                if (dp > -0.8f && dp < 0.8f) continue;                               
                if (ab(gm_dot(hn, gm_sub(a, ha))) > 0.2f * hl || ab(gm_dot(hn, gm_sub(b, ha))) > 0.2f * hl || ab(gm_dot(hn, gm_sub(c, ha))) > 0.2f * hl) continue;    
                q = gm_closest_on_tri(pnt, ha, hb, hc, w);
                if (gm_dist2(pnt, q) < 0.35f * 0.35f) break;
            }
            if (k == g_nHoleTri) continue;

            { Vec3 cor[3]; U32 j, on = 0; cor[0] = a; cor[1] = b; cor[2] = c;
              for (j = 0; j < 3u; j++) {
                  for (k = 0; k < g_nHoleTri; k++) {
                      Vec3 q = gm_closest_on_tri(cor[j], g_holeTri[k * 3], g_holeTri[k * 3 + 1], g_holeTri[k * 3 + 2], w);
                      if (gm_dist2(cor[j], q) < 0.35f * 0.35f) { on++; break; }
                  }
                  if (on != j + 1u) break;
              }
              if (on == 3u) g_rFlag[i] = 1; }
        }
    }
    *pgi = gi; *pRock = rock; *pRockIdx = rockIdx;
    return 1;
}
 
static void shell_scan(const Target* t, Vec3 C, float R, Vec3 Q, float h) {
    GeoInfo gi; GmStats st; U32 rock, rockIdx;
    g_nShellTri = 0; g_shellNote = 0; g_scanOk = 0; g_anyClamp = 0;
    if (!render_prepare(t, C, R, &gi, &rock, &rockIdx)) return;
    g_hookT = t; gm_after_cut = render_after_cut; gm_stop_after_cut = 1;
    g_scanOk = gm_crater(&g_rm, C, R, Q, h, 1.f, 0, 0, &st) == 0;
    gm_after_cut = 0; gm_stop_after_cut = 0;
    g_scanC = C; g_scanR = R;
}

#define SNAP_HDR 32u
static U32 snap_bits(const GeoInfo* gi) { return (gi->pPre ? 1u : 0u) | (gi->nSets << 1) | (gi->pNormals ? 8u : 0u) | (gi->pNight ? 16u : 0u) | (gi->pDay ? 32u : 0u); }
static U32 snap_size(U32 nv, U32 nt, U32 bits) {
    return SNAP_HDR + nv * 12u + nt * 8u + ((bits & 1u) ? nv * 4u : 0u) + ((bits >> 1) & 3u) * nv * 8u + ((bits & 8u) ? nv * 12u : 0u) + ((bits & 16u) ? nv * 4u : 0u) + ((bits & 32u) ? nv * 4u : 0u);
}
 
static U32 snap_write(const GeoInfo* gi, U32 nMat, U32 extra, U32* pSize) {
    U32 nv = g_rm.nv, nt = g_rm.nt, bits = snap_bits(gi), size = snap_size(nv, nt, bits), b, off, i; U8 hdr[SNAP_HDR]; int r;
    b = game_malloc(size + extra);
    if (!b) return 0;
    put32(hdr, nv); put32(hdr + 4, nt); put32(hdr + 8, nMat); put32(hdr + 12, bits);
    putf(hdr + 16, gi->sphC.x); putf(hdr + 20, gi->sphC.y); putf(hdr + 24, gi->sphC.z); putf(hdr + 28, gi->sphR);
    for (i = 0; i < nt; i++) { put16(g_io + i * 8, g_rTri[i * 3]); put16(g_io + i * 8 + 2, g_rTri[i * 3 + 1]); put16(g_io + i * 8 + 4, g_rTri[i * 3 + 2]); put16(g_io + i * 8 + 6, g_rAux[i]); }
    off = b + SNAP_HDR;
    r = mem_write(b, hdr, SNAP_HDR) && mem_write(off, g_rPos, nv * 12u); off += nv * 12u;
    r = r && mem_write(off, g_io, nt * 8u); off += nt * 8u;
    if (bits & 1u) { r = r && mem_write(off, g_rPre, nv * 4u); off += nv * 4u; }
    if (gi->nSets > 0) { r = r && mem_write(off, g_rUv0, nv * 8u); off += nv * 8u; }
    if (gi->nSets > 1) { r = r && mem_write(off, g_rUv1, nv * 8u); off += nv * 8u; }
    if (bits & 8u) { r = r && mem_write(off, g_rNrm, nv * 12u); off += nv * 12u; }
    if (bits & 16u) { r = r && mem_write(off, g_rNight, nv * 4u); off += nv * 4u; }
    if (bits & 32u) { r = r && mem_write(off, g_rDay, nv * 4u); off += nv * 4u; }
    if (!r) { game_free(b); return 0; }
    *pSize = size;
    return b;
}
static void snapshot_take(U32 geom, const GeoInfo* gi) {
    U32 size = snap_size(g_rm.nv, g_rm.nt, snap_bits(gi)), b;
    if (g_undoBytes + size > UNDO_MAX_BYTES) { if (!g_undoFull) { g_undoFull = 1; logline("[v4.4] very many objects changed: the ones changed from now on cannot be reset with F8 (they become whole again when the game loads them afresh)."); } return; }
    b = snap_write(gi, gi->nMat, 0u, &size);
    if (!b) return;
    g_pendSnap = b; g_pendBytes = size; g_pendGeom = geom;
}

static U32 snapshot_load(U32 b, GeoInfo* gi) {
    U8 hdr[SNAP_HDR]; U32 nv, nt, nMat, bits, off, i; int r;
    if (!mem_read(b, hdr, SNAP_HDR)) return 0;
    nv = u32(hdr); nt = u32(hdr + 4); nMat = u32(hdr + 8); bits = u32(hdr + 12);
    if (bits != snap_bits(gi) || !nMat || nMat > gi->nMat || nv < 3u || nv > MAX_SRC_V || !nt || nt > MAX_SRC_T) return 0;
    off = b + SNAP_HDR;
    r = mem_read(off, g_rPos, nv * 12u); off += nv * 12u;
    r = r && mem_read(off, g_io, nt * 8u); off += nt * 8u;
    if (bits & 1u) { r = r && mem_read(off, g_rPre, nv * 4u); off += nv * 4u; }
    if (gi->nSets > 0) { r = r && mem_read(off, g_rUv0, nv * 8u); off += nv * 8u; }
    if (gi->nSets > 1) { r = r && mem_read(off, g_rUv1, nv * 8u); off += nv * 8u; }
    if (bits & 8u) { r = r && mem_read(off, g_rNrm, nv * 12u); off += nv * 12u; }
    if (bits & 16u) { r = r && mem_read(off, g_rNight, nv * 4u); off += nv * 4u; }
    if (bits & 32u) { r = r && mem_read(off, g_rDay, nv * 4u); off += nv * 4u; }
    if (!r) return 0;
    for (i = 0; i < nt; i++) {
        U32 k; for (k = 0; k < 3u; k++) { U32 v = u16(g_io + i * 8 + k * 2); if (v >= nv) return 0; g_rTri[i * 3 + k] = (U16)v; }
        g_rAux[i] = (U16)u16(g_io + i * 8 + 6);
        if (g_rAux[i] >= nMat) return 0;
    }
    g_rm.nv = nv; g_rm.nt = nt;
    gi->sphC.x = f32(hdr + 16); gi->sphC.y = f32(hdr + 20); gi->sphC.z = f32(hdr + 24); gi->sphR = f32(hdr + 28);
    return nMat;
}
static int write_geometry(const Target* t, const GeoInfo* pgi, U32 nMat, U32 rock, int restoring);
static U32 g_tickNo, g_meshWrites, g_meshWriteTick;       
static int apply_render(const Target* t, Vec3 C, float R, Vec3 Q, float h, float depth, const float* uvM) {
    GeoInfo gi; GmStats st; U32 i, rock = 0, rockIdx = 0xFFFFu, appendRock = 0; int r;
    (void)depth; (void)i;
    if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }
    if (!render_prepare(t, C, R, &gi, &rock, &rockIdx)) return -1;
    { Undo* u = undo_find(t->model);        
      if (u ? (!u->snap || u->curGeom != t->geom) : g_nUndo < MAX_UNDO) snapshot_take(t->geom, &gi); }
    g_hookT = t; gm_after_cut = render_after_cut;
    r = gm_crater(&g_rm, C, R, Q, h, 1.f, 0, g_moved, &st);
    gm_after_cut = 0;
#ifdef HOST_TEST
    if (r > 0) for (i = 0; i < g_rm.nv && g_dbgStayN < 16000u; i++) if (gm_clamp[i] >= 0.f) g_dbgStay[g_dbgStayN++] = g_rPos[i];
#endif
    if (r < 0) { g_why = FULL_TEXT; return -1; }
    if (r == 0) return 0;
    g_statShell = st.shell < st.holeTris ? st.shell : st.holeTris; g_statHoleR = st.holeTris - g_statShell;
     
    if (rock) {
        if (rockIdx == 0xFFFFu && gi.nMat < 255u) { rockIdx = gi.nMat; appendRock = 1; }
        if (rockIdx != 0xFFFFu && gm_bowl_material(&g_rm, g_moved, (U16)rockIdx, 0, uvM, &st) < 0) { g_why = FULL_TEXT; return -1; }
    }
    if (g_roomWanted && rock && rockIdx != 0xFFFFu) { U8 cmb[0x18]; float box[6]; if (mem_read(t->colModel, cmb, sizeof(cmb))) { memcpy(box, cmb, 24);
        if (room_build(&g_rm, 0, g_roomP, g_roomD, g_roomR, box, g_meshLimit - g_meshLimit / 4u, (U16)rockIdx)) { st.bowlTris++; g_roomMade++; } } }       
    if (!st.bowlTris) appendRock = 0;            
    if (rockIdx != 0xFFFFu) g_statWeld = gm_weld_short(&g_rm, C, R, rockIdx, WELD_EPS);
    gm_drop_degenerate(&g_rm);
    gm_compact(&g_rm);
    if (g_rm.nv > g_meshLimit || g_rm.nt > g_meshLimit) { g_why = FULL_TEXT; return -1; }
    if (g_rm.nt < 1) return 2;                   
    return write_geometry(t, &gi, gi.nMat, appendRock ? rock : 0u, 0);
}

#define MAX_GRAVE 64u
typedef struct { U32 geom, tick; } Grave;
static Grave g_grave[MAX_GRAVE]; static U32 g_nGrave;
#ifdef HOST_TEST
static U32 g_graveFrames = 0u;       
#else
static U32 g_graveFrames = 6u;
#endif
static void grave_bury(U32 i) { rw_geom_destroy(g_grave[i].geom); g_grave[i] = g_grave[--g_nGrave]; }
static void grave_hold(U32 geom) {
    U16 rc = 0;
    if (!geom || !mem_read(geom + 0xEu, &rc, 2) || !rc) return;
    if (g_nGrave == MAX_GRAVE) grave_bury(0);       
    rc++; mem_write(geom + 0xEu, &rc, 2);
    g_grave[g_nGrave].geom = geom; g_grave[g_nGrave].tick = g_tickNo; g_nGrave++;
}
static void grave_tick(int all) {       
    U32 i = 0;
    while (i < g_nGrave) { if (all || g_tickNo - g_grave[i].tick >= g_graveFrames) grave_bury(i); else i++; }
}
static int write_geometry(const Target* t, const GeoInfo* pgi, U32 nMat, U32 rock, int restoring) {
    const GeoInfo gi = *pgi; U8 g[0x60], mt[0x1C]; U32 old = t->geom, ng, i, format, morph, pVerts, pool, cap, storage, flagsArr, swapped = 0, miAtomic = 0, night = 0, day = 0;
    float r2; int r; const int appendRock = rock != 0u;
     
    format = (gi.flags & 0xFEu) | (gi.nSets << 16);
    ng = rw_geom_create(g_rm.nv, g_rm.nt, format);
    if (!ng || !mem_read(ng, g, sizeof(g))) { g_why = "RpGeometryCreate failed"; return -1; }
    morph = u32(g + 0x5C);
    if (u32(g + 0x14) != g_rm.nv || u32(g + 0x10) != g_rm.nt || u32(g + 0x18) != 1u || !u32(g + 0x2C) || !morph ||
        !mem_read(morph, mt, sizeof(mt)) || !(pVerts = u32(mt + 0x14)) ||
        (gi.pPre && !u32(g + 0x30)) || (gi.nSets > 0 && !u32(g + 0x34)) || (gi.nSets > 1 && !u32(g + 0x38)) || (gi.pNormals && !u32(mt + 0x18))) {
        rw_geom_destroy(ng); g_why = "new geometry does not have the expected layout"; return -1;
    }
     
    for (i = 0; i < nMat; i++) {
        U32 mat = 0;
        if (!mem_read(gi.pMat + i * 4u, &mat, 4) || !mat || rw_matlist_append(ng + 0x20u, mat) != (int)i) { rw_geom_destroy(ng); g_why = "material list could not be copied"; return -1; }
    }
    if (appendRock && rw_matlist_append(ng + 0x20u, rock) != (int)nMat) { rw_geom_destroy(ng); g_why = "rock material could not be added"; return -1; }
    for (i = 0; i < g_rm.nt; i++) {
        put16(g_io + i * 8, g_rTri[i * 3]); put16(g_io + i * 8 + 2, g_rTri[i * 3 + 1]); put16(g_io + i * 8 + 4, g_rTri[i * 3 + 2]);
        put16(g_io + i * 8 + 6, g_rAux[i]);
    }
    r = mem_write(u32(g + 0x2C), g_io, g_rm.nt * 8u) && mem_write(pVerts, g_rPos, g_rm.nv * 12u);
    if (r && gi.pPre) r = mem_write(u32(g + 0x30), g_rPre, g_rm.nv * 4u);
    if (r && gi.nSets > 0) r = mem_write(u32(g + 0x34), g_rUv0, g_rm.nv * 8u);
    if (r && gi.nSets > 1) r = mem_write(u32(g + 0x38), g_rUv1, g_rm.nv * 8u);
    if (r && gi.pNormals) r = mem_write(u32(mt + 0x18), g_rNrm, g_rm.nv * 12u);
    if (r && gi.vcOffset && (gi.pNight || gi.pDay)) {
         
        U8 vc[12];
        if (gi.pNight) { night = game_malloc(g_rm.nv * 4u); r = night && mem_write(night, g_rNight, g_rm.nv * 4u); }
        if (r && gi.pDay) { day = game_malloc(g_rm.nv * 4u); r = day && mem_write(day, g_rDay, g_rm.nv * 4u); }
        put32(vc, night); put32(vc + 4, day); put32(vc + 8, gi.dnBalance);
        if (!r || !mem_write(ng + gi.vcOffset, vc, 12)) {
             
            U8 zero[12]; memset(zero, 0, 12); mem_write(ng + gi.vcOffset, zero, 12);
            if (night) game_free(night); if (day) game_free(day); r = 0;
        }
    }
    if (r) {     
        r2 = gi.sphR * gi.sphR;
        for (i = 0; i < g_rm.nv && !restoring; i++) { float d2 = gm_dist2(g_rPos[i], gi.sphC); if (d2 > r2) r2 = d2; }       
        putf(mt + 4, gi.sphC.x); putf(mt + 8, gi.sphC.y); putf(mt + 0xC, gi.sphC.z); putf(mt + 0x10, r2 > gi.sphR * gi.sphR ? gm_sqrt(r2) + 0.05f : gi.sphR);
        r = mem_write(morph + 4u, mt + 4, 16);
    }
    if (!r) { rw_geom_destroy(ng); g_why = "new geometry not writable"; return -1; }
    rw_d3d9_set_usage(ng, rw_d3d9_get_usage(old));
    if (rw_geom_unlock(ng) != ng || !mem_read(ng + 0x54u, &i, 4) || !i) { rw_geom_destroy(ng); g_why = "RpGeometryUnlock built no mesh"; return -1; }

    {
        U32 off2 = 0, fx = 0, cur = 0, zero = 0;
        if (mem_read(ADDR_2DFX_OFFSET, &off2, 4) && off2 >= 0x60u && off2 < 0x400u && mem_read(old + off2, &fx, 4) && fx &&
            mem_read(ng + off2, &cur, 4) && !cur && mem_write(ng + off2, &fx, 4)) mem_write(old + off2, &zero, 4);
    }
    if (!restoring) {       
        Undo* u = undo_for(t->model);
        if (u) {
            if (u->snap && u->curGeom != old) { game_free(u->snap); g_undoBytes -= u->snapBytes; u->snap = 0; }       
            if (!u->snap && g_pendSnap && g_pendGeom == old) { u->snap = g_pendSnap; u->snapBytes = g_pendBytes; g_undoBytes += g_pendBytes; g_pendSnap = 0; }
            u->curGeom = ng;
        }
    }

    grave_hold(old);
     
    miAtomic = peek32(t->modelInfo + 0x1Cu);
    if (miAtomic && peek8(miAtomic) == 1u && peek32(miAtomic + 0x18u) == old) { rw_atomic_set_geometry(miAtomic, ng); swapped++; }
    pool = peek32(ADDR_BUILDING_POOL);
    if (pool) {
        storage = peek32(pool); flagsArr = peek32(pool + 4u); cap = peek32(pool + 8u);
        for (i = 0; storage && flagsArr && i < cap && i < 100000u; i++) {
            U32 ent = storage + i * BUILDING_SIZE, rw;
            if (peek8(flagsArr + i) & 0x80u) continue;
            rw = peek32(ent + 0x18u);
            if (rw && rw != miAtomic && peek8(rw) == 1u && peek32(rw + 0x18u) == old) { rw_atomic_set_geometry(rw, ng); swapped++; }
        }
    }
    rw_geom_destroy(ng);         
    if (!g_graveFrames) grave_tick(1);
    g_statRv1 = g_rm.nv; g_statRt1 = g_rm.nt; g_statAtomics = swapped;
    g_meshWrites++; g_meshWriteTick = g_tickNo;
    return 1;
}

typedef struct { float r, d, reach; } CraterSpec;       
static const CraterSpec g_spec[13] = {
    { 2.2f, 0.9f, 2.5f },    
    { 0.0f, 0.0f, 0.0f },    
    { 2.8f, 1.2f, 2.5f },    
    { 2.0f, 0.8f, 2.0f },    
    { 3.0f, 1.0f, 3.0f },    
    { 3.0f, 1.0f, 3.0f },    
    { 3.0f, 1.0f, 3.0f },    
    { 4.0f, 1.5f, 3.5f },    
    { 2.5f, 1.0f, 2.5f },    
    { 2.2f, 0.8f, 2.5f },    
    { 2.8f, 1.2f, 2.5f },    
    { 1.2f, 0.4f, 1.5f },    
    { 1.5f, 0.5f, 1.5f }     
};

static U32 find_candidates(Vec3 E, float range, U32* out) {
    U32 pool = peek32(ADDR_BUILDING_POOL), storage, flagsArr, cap, i, n = 0;
    if (!pool) return 0;
    storage = peek32(pool); flagsArr = peek32(pool + 4u); cap = peek32(pool + 8u);
    if (!storage || !flagsArr || cap > 100000u) return 0;
    for (i = 0; i < cap && n < MAX_CAND; i++) {
        U32 ent = storage + i * BUILDING_SIZE, model, mi, cm, mat, area; Vec3 p, bc, l; float br, dx, dy, c, s;
        if (peek8(flagsArr + i) & 0x80u) continue;                       
        if (!peek32(ent + 0x18u)) continue;                              
        if ((peek32(ent + 0x1Cu) & 0x81u) != 0x81u) continue;            
        area = peek8(ent + 0x2Fu);
        if (area != 0u && area != 13u) continue;                         
        model = peek16(ent + 0x22u);
        if (model < 1u || model > 19999u) continue;
        mi = peek32(ADDR_MODEL_INFO_PTRS + model * 4u);
        if (!mi) continue;
        cm = peek32(mi + 0x14u);
        if (!cm || !peek32(cm + 0x2Cu)) continue;                        
        mat = peek32(ent + 0x14u);
        if (mat) { p.x = peekf(mat + 0x30u); p.y = peekf(mat + 0x34u); p.z = peekf(mat + 0x38u); c = peekf(mat); s = peekf(mat + 4u); }
        else { p.x = peekf(ent + 4u); p.y = peekf(ent + 8u); p.z = peekf(ent + 0xCu); sincos_f(peekf(ent + 0x10u), &s, &c); }
         
        dx = E.x - p.x; dy = E.y - p.y;
        l.x = dx * c + dy * s; l.y = -dx * s + dy * c; l.z = E.z - p.z;
        bc.x = peekf(cm + 0x18u); bc.y = peekf(cm + 0x1Cu); bc.z = peekf(cm + 0x20u); br = peekf(cm + 0x24u) + range;
        if (!(gm_dist2(l, bc) < br * br)) continue;                      
        if (l.x < peekf(cm) - range || l.y < peekf(cm + 4u) - range || l.z < peekf(cm + 8u) - range ||
            l.x > peekf(cm + 0xCu) + range || l.y > peekf(cm + 0x10u) + range || l.z > peekf(cm + 0x14u) + range) continue;    
        out[n++] = ent;
    }
    return n;
}

static U32 g_craters;
static Vec3 g_lastC, g_lastQ; static float g_lastR;       
static float g_lastDist, g_lastClarity;    
static int g_propsEnabled = 1;                            
static void log_skip(U32 ent, const char* part) {
    char m[200]; int p = cat(m, 0, 200, "[v4.4]   model="); p = dec(m, p, 200, peek16(ent + 0x22u));
    p = cat(m, p, 200, " skipped ("); p = cat(m, p, 200, part); p = cat(m, p, 200, "): "); cat(m, p, 200, g_why); logline(m);
}

typedef struct { U32 instances, special; int prop, shared; float wide, tall, base; } Kind;
static U32 count_instances(U32 model) {
    U32 pool = peek32(ADDR_BUILDING_POOL), storage, flagsArr, cap, i, n = 0;
    if (!pool) return 0;
    storage = peek32(pool); flagsArr = peek32(pool + 4u); cap = peek32(pool + 8u);
    for (i = 0; storage && flagsArr && i < cap && i < 100000u; i++)
        if (!(peek8(flagsArr + i) & 0x80u) && peek16(storage + i * BUILDING_SIZE + 0x22u) == model && peek32(storage + i * BUILDING_SIZE + 0x18u)) n++;
    return n;
}

static void classify(const Target* t, const ColInfo* ci, Kind* k) {
    Vec3 lo = { 1e30f, 1e30f, 1e30f }, hi = { -1e30f, -1e30f, -1e30f }; float bx0 = 1e30f, bx1 = -1e30f, by0 = 1e30f, by1 = -1e30f, zcut; U32 i, pass; int tallThin, veg;
    for (pass = 0; pass < 2u; pass++) {
        zcut = lo.z + 0.4f * (hi.z - lo.z);
        for (i = 0; i < g_cm.nv; i++) {
            Vec3 p = g_cm.pos[i];
            if (!pass) { if (p.x < lo.x) lo.x = p.x; if (p.y < lo.y) lo.y = p.y; if (p.z < lo.z) lo.z = p.z; if (p.x > hi.x) hi.x = p.x; if (p.y > hi.y) hi.y = p.y; if (p.z > hi.z) hi.z = p.z; }
            else if (p.z <= zcut) { if (p.x < bx0) bx0 = p.x; if (p.x > bx1) bx1 = p.x; if (p.y < by0) by0 = p.y; if (p.y > by1) by1 = p.y; }
        }
        for (i = 0; i < ci->nSpheres && i < 64u; i++) {
            U32 a = ci->pSpheres + i * 0x14u; float x = peekf(a), y = peekf(a + 4u), z = peekf(a + 8u), r = peekf(a + 12u);
            if (!(r >= 0.f && r < 200.f)) continue;
            if (!pass) { if (x - r < lo.x) lo.x = x - r; if (y - r < lo.y) lo.y = y - r; if (z - r < lo.z) lo.z = z - r; if (x + r > hi.x) hi.x = x + r; if (y + r > hi.y) hi.y = y + r; if (z + r > hi.z) hi.z = z + r; }
            else if (z - r <= zcut) { if (x - r < bx0) bx0 = x - r; if (x + r > bx1) bx1 = x + r; if (y - r < by0) by0 = y - r; if (y + r > by1) by1 = y + r; }
        }
        if (!pass && !(hi.z >= lo.z)) {         
            U32 cm = t->colModel; lo.x = peekf(cm); lo.y = peekf(cm + 4u); lo.z = peekf(cm + 8u); hi.x = peekf(cm + 0xCu); hi.y = peekf(cm + 0x10u); hi.z = peekf(cm + 0x14u);
            bx0 = lo.x; bx1 = hi.x; by0 = lo.y; by1 = hi.y; break;
        }
    }
    k->wide = (hi.x - lo.x) > (hi.y - lo.y) ? (hi.x - lo.x) : (hi.y - lo.y);
    k->base = (bx1 - bx0) > (by1 - by0) ? (bx1 - bx0) : (by1 - by0);
    k->tall = hi.z - lo.z;
    k->special = (peek16(t->modelInfo + 0x12u) >> 11) & 0xFu;       
    veg = k->special == 1u || k->special == 2u;
     
    tallThin = k->tall > 2.f && k->base < PROP_THIN_WIDTH && k->tall > 1.5f * k->base && k->wide < PROP_MAX_WIDTH + 2.f;
    if (peek16(t->modelInfo + 0x12u) & 0x100u) { tallThin = 0; veg = 0; }       
    k->instances = count_instances(t->model);
    k->prop = veg || tallThin || (k->instances >= 2u && k->wide < PROP_MAX_WIDTH && !(peek16(t->modelInfo + 0x12u) & 0x100u));
    k->shared = !k->prop && k->instances > SHARED_MAX;
}
 
#define MAX_HIDDEN 256u
typedef struct { U32 ent, model, flags, lodFlags, gone; } Hidden;       
static Hidden g_hidden[MAX_HIDDEN]; static U32 g_nHidden;
#define MAX_FALLEN 128u
typedef struct { U32 obj, model, removeAt; } Fallen;
static Fallen g_fallen[MAX_FALLEN]; static U32 g_nFallen;
static U32 count_instances(U32 model);
static int read_render(U32 geom, GeoInfo* gi);
static void snapshot_take(U32 geom, const GeoInfo* gi);
static int write_geometry(const Target* t, const GeoInfo* pgi, U32 nMat, U32 rock, int restoring);

static int strip_entity(U32 ent) {
    Target t; GeoInfo gi; Undo* u; Vec3 lo, hi, mid; U32 i;
    if (!inspect(ent, &t) || count_instances(t.model) != 1u || !read_render(t.geom, &gi) || g_rm.nv < 3u || g_rm.nt < 1u) return 0;
    u = undo_find(t.model);
    if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }
    if (u ? (!u->snap || u->curGeom != t.geom) : g_nUndo < MAX_UNDO) snapshot_take(t.geom, &gi);
    if (!g_pendSnap && !(u && u->snap && u->curGeom == t.geom)) return 0;       
    lo = hi = g_rPos[0];
    for (i = 1; i < g_rm.nv; i++) { Vec3 p = g_rPos[i]; if (p.x < lo.x) lo.x = p.x; if (p.y < lo.y) lo.y = p.y; if (p.z < lo.z) lo.z = p.z; if (p.x > hi.x) hi.x = p.x; if (p.y > hi.y) hi.y = p.y; if (p.z > hi.z) hi.z = p.z; }
    mid.x = 0.5f * (lo.x + hi.x); mid.y = 0.5f * (lo.y + hi.y); mid.z = 0.5f * (lo.z + hi.z);
    g_rPos[0] = lo; g_rPos[1] = mid; g_rPos[2] = hi;       
    g_rTri[0] = 0; g_rTri[1] = 1; g_rTri[2] = 2; g_rAux[0] = g_rAux[0];
    g_rm.nv = 3; g_rm.nt = 1; if (g_rm.flag) g_rFlag[0] = 0;
    if (write_geometry(&t, &gi, gi.nMat, 0u, 0) < 0) { if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; } return 0; }
    return 1;
}
static void hide_entity2(U32 ent, int lodOnlyIfAlone) {
    U32 f = 0, lod = 0, lf = 0; U8 kids = 0; int withLod, stripped;
#ifdef HOST_TEST
    { extern char* getenv(const char*); stripped = getenv("HOST_NOSTRIP") ? 0 : strip_entity(ent); }
#else
    stripped = strip_entity(ent);
#endif
    withLod = !stripped && mem_read(ent + 0x30u, &lod, 4) && lod && mem_read(lod + 0x1Cu, &lf, 4) && (!lodOnlyIfAlone || (mem_read(lod + 0x34u, &kids, 1) && kids == 1u));
    if (g_nHidden < MAX_HIDDEN && mem_read(ent + 0x1Cu, &f, 4)) {       
        Hidden* h = &g_hidden[g_nHidden++];
        h->ent = ent; h->model = peek16(ent + 0x22u); h->flags = stripped ? (f & 0x01u) : f; h->lodFlags = withLod ? lf : 0u; h->gone = 1u;
    }
    if (mem_read(ent + 0x1Cu, &f, 4)) { f &= stripped ? ~0x01u : ~0x81u; mem_write(ent + 0x1Cu, &f, 4); }
    if (withLod) { lf &= ~0x80u; mem_write(lod + 0x1Cu, &lf, 4); }
}
static void hide_entity(U32 ent) { hide_entity2(ent, 0); }
 
static int ent_gone(U32 ent) {
    U32 fl = 0, i;
    if (!mem_read(ent + 0x1Cu, &fl, 4) || !(fl & 0x80u)) return 1;
#ifdef HOST_TEST
    { extern char* getenv(const char*); if (getenv("HOST_OLDGONE")) return 0; }
#endif
    for (i = 0; i < g_nHidden; i++) if (g_hidden[i].ent == ent && g_hidden[i].gone) return 1;
    return 0;
}

static int topple(const Target* t, Vec3 E) {
    U8 cm[0x30], mtx[0x40]; Vec3 lo, hi, away, com, v; float rad, len, c = t->frame.c, s = t->frame.s, f; U32 obj, mat, n = 0, i, u, added = 0; U16 cnt = 0;
    char m[200]; int p;
    if (!mem_read(t->colModel, cm, sizeof(cm))) { g_why = "collision model not readable"; return -1; }
    lo.x = f32(cm); lo.y = f32(cm + 4); lo.z = f32(cm + 8); hi.x = f32(cm + 0xC); hi.y = f32(cm + 0x10); hi.z = f32(cm + 0x14);
    if (!read_col(t, &g_ci)) return -1;
    if (g_ci.nSpheres == 0u) {

        float ax = 0.f, ay = 0.f, zmid = 0.5f * (lo.z + hi.z); U32 cntLow = 0;
        for (i = 0; i < g_cm.nv; i++) if (g_cm.pos[i].z <= zmid) { ax += g_cm.pos[i].x; ay += g_cm.pos[i].y; cntLow++; }
        rad = 0.f;
        if (cntLow) {
            ax /= (float)cntLow; ay /= (float)cntLow;
            for (i = 0; i < g_cm.nv; i++) if (g_cm.pos[i].z <= zmid) {
                float dx = g_cm.pos[i].x - ax, dy = g_cm.pos[i].y - ay, d = gm_sqrt(dx * dx + dy * dy);
                if (d > rad) rad = d;
            }
        } else { ax = 0.5f * (lo.x + hi.x); ay = 0.5f * (lo.y + hi.y); rad = 0.5f * ((hi.x - lo.x) < (hi.y - lo.y) ? (hi.x - lo.x) : (hi.y - lo.y)); }
        if (rad < 0.3f) rad = 0.3f; if (rad > 1.2f) rad = 1.2f;
        n = (U32)((hi.z - lo.z) / (1.6f * rad)) + 1u; if (n > 8u) n = 8u; if (n < 1u) n = 1u;
        for (i = 0; i < n; i++) {
            U8* sp = g_extra + i * 0x14u; float z = n > 1u ? lo.z + rad + (hi.z - lo.z - 2.f * rad) * (float)i / (float)(n - 1u) : 0.5f * (lo.z + hi.z);
            putf(sp, ax); putf(sp + 4, ay); putf(sp + 8, z); putf(sp + 12, rad);
            sp[16] = (U8)(g_cAux[0] & 0xFFu); sp[17] = 0; sp[18] = (U8)(g_cAux[0] >> 8); sp[19] = 0;
        }
        if (g_ci.nLines && !mem_read(g_ci.pLines, g_extra + n * 0x14u, g_ci.nLines * 0x20u)) { g_why = "collision lines not readable"; return -1; }
        g_ci.nSpheres = n; g_ci.extraBytes = n * 0x14u + g_ci.nLines * 0x20u;
        gm_drop_degenerate(&g_cm);
        if (g_cm.nt < 1u) { g_why = "collision mesh empty"; return -1; }
        g_nGroups = g_cm.nt > 80u ? build_groups(&g_cm) : 0u;
        g_undoOff = 1;              
        if (commit_col(t) < 0) { g_undoOff = 0; return -1; }
        g_undoOff = 0;
        added = n;
    }
    stage("prop: create object");
    obj = game_object_create(t->model);
    if (!obj || !mem_read(obj + 0x14u, &mat, 4) || !mat) { g_why = "CObject::Create gave no usable object"; return -1; }
     
    memset(mtx, 0, sizeof(mtx));
    putf(mtx, c); putf(mtx + 4, s); putf(mtx + 0x10, -s); putf(mtx + 0x14, c); putf(mtx + 0x28, 1.f);
    putf(mtx + 0x30, t->frame.pos.x); putf(mtx + 0x34, t->frame.pos.y); putf(mtx + 0x38, t->frame.pos.z);
    if (!mem_write(mat, mtx, 0x3Cu)) { g_why = "object matrix not writable"; return -1; }
     
    f = 400.f; mem_write(obj + 0x8Cu, &f, 4);
    f = 400.f * ((hi.z - lo.z) * (hi.z - lo.z) / 12.f + 1.f); mem_write(obj + 0x90u, &f, 4);         
    f = 0.97f; mem_write(obj + 0x98u, &f, 4); f = 0.1f; mem_write(obj + 0x9Cu, &f, 4);
    com.x = 0.5f * (lo.x + hi.x); com.y = 0.5f * (lo.y + hi.y); com.z = lo.z + 0.45f * (hi.z - lo.z); mem_write(obj + 0xA4u, &com, 12);
    u = peek32(obj + 0x40u); u |= 0x2u | 0x8u; u &= ~(0x4u | 0x40u | 0x800000u); mem_write(obj + 0x40u, &u, 4);    
    u = peek32(obj + 0x1Cu); u &= ~0x4u; mem_write(obj + 0x1Cu, &u, 4);                                          
    { U8 type = 3; mem_write(obj + 0x13Cu, &type, 1); }                                                           
    u = peek32(ADDR_TIME_MS) + 120000u; mem_write(obj + 0x150u, &u, 4);
    if (g_nFallen < MAX_FALLEN) { g_fallen[g_nFallen].obj = obj; g_fallen[g_nFallen].model = t->model; g_fallen[g_nFallen].removeAt = u; g_nFallen++; }
    cnt = (U16)(peek16(ADDR_NUM_TEMP_OBJECTS) + 1u); mem_write(ADDR_NUM_TEMP_OBJECTS, &cnt, 2);
    stage("prop: add to world");
    game_world_add(obj);
     
    away.x = t->frame.pos.x - E.x; away.y = t->frame.pos.y - E.y; away.z = 0.f; len = gm_sqrt(away.x * away.x + away.y * away.y);
    if (len < 0.05f) { away.x = 1.f; away.y = 0.f; } else { away.x /= len; away.y /= len; }
    v.x = away.x * 0.04f; v.y = away.y * 0.04f; v.z = 0.02f; mem_write(obj + 0x44u, &v, 12);
    f = hi.z - lo.z > 4.f ? 0.12f / (hi.z - lo.z) : 0.03f;        
    v.x = -away.y * f; v.y = away.x * f; v.z = 0.f; mem_write(obj + 0x50u, &v, 12);
    hide_entity(t->entity);
    p = cat(m, 0, 200, "[v4.4]   model="); p = dec(m, p, 200, t->model); p = cat(m, p, 200, " knocked over as physics object");
    if (added) { p = cat(m, p, 200, ", collision spheres added="); p = dec(m, p, 200, added); }
    logline(m);
    return 1;
}

static int blast_behind(const Target* t, Vec3 S, Vec3 n, Vec3 E, float R, float depth) {
    GeoInfo gi; U32 rock, rockIdx; Vec3 Sl = to_local(&t->frame, S), El = to_local(&t->frame, E), nl, q, back; float l; int side;
    nl = to_local(&t->frame, (Vec3){ S.x + n.x, S.y + n.y, S.z + n.z }); nl = gm_sub(nl, Sl); l = gm_sqrt(gm_dot(nl, nl));
    if (l < 1e-6f) return 0;
    nl.x /= l; nl.y /= l; nl.z /= l;
    g_why = "";
    if (!render_prepare(t, Sl, R, &gi, &rock, &rockIdx)) return 0;
    side = gm_side_at(&g_rm, Sl, nl, 0.4f);
    if (side == 0 || side == 1) return 0;
    back.x = -nl.x; back.y = -nl.y; back.z = -nl.z;
    if (!gm_enclosed(&g_rm, El, back, 0, 0)) return 0;
    gm_enclosed(&g_rm, El, nl, 0, 0);
    if (gm_enc_nf) return 0;
    l = 2.f * R - depth;
    q.x = Sl.x - nl.x * l; q.y = Sl.y - nl.y * l; q.z = Sl.z - nl.z * l;
    return !gm_enclosed(&g_rm, q, nl, 0, 0);
}
#define MAX_MARKS 256u
typedef struct { Vec3 c; float r; } Mark;
static Mark g_mark[MAX_MARKS]; static U32 g_nMark;       

#include "collapse_core.c"
static int g_collapseOn = 1;                      
static U32 g_hitsPercent = CL_HITS_PERCENT;       
static U8 g_plain[20000];                         
static U8 g_natural[256]; static int g_naturalReady;
static void load_natural(void) {                  
    static const U8 range[][2] = { {6,6}, {9,33}, {35,41}, {74,88}, {96,101}, {109,126}, {128,133}, {143,143}, {145,157}, {160,160}, {176,176} };
    U32 i, k;
    if (g_naturalReady) return;
    g_naturalReady = 1;
    for (i = 0; i < sizeof(range) / sizeof(range[0]); i++) for (k = range[i][0]; k <= range[i][1]; k++) g_natural[k] = 1;
}

#define MAX_INTEG 16u
typedef struct { U32 model, block, origCol, stamp, cols, onGround; U8 fallen[32]; U16 hits[256]; } Integ;              
static Integ g_integ[MAX_INTEG]; static U32 g_nInteg, g_integStamp;

#define CLB_HDR 32u
static U32 clb_save(void) {
    U32 nc = cl_g.nx * cl_g.ny, nvx = nc * cl_g.nz, size = CLB_HDR + nvx + nc * 4u + nc * 12u, b = game_malloc(size), off; U8 h[CLB_HDR]; int r;
    if (!b) return 0;
    putf(h, cl_g.lo.x); putf(h + 4, cl_g.lo.y); putf(h + 8, cl_g.lo.z); putf(h + 12, cl_g.cell);
    put32(h + 16, cl_g.nx); put32(h + 20, cl_g.ny); put32(h + 24, cl_g.nz); put32(h + 28, cl_nStruct);
    off = b + CLB_HDR;
    r = mem_write(b, h, CLB_HDR) && mem_write(off, cl_lab, nvx); off += nvx;
    r = r && mem_write(off, cl_cf, nc); off += nc;
    r = r && mem_write(off, cl_cs, nc); off += nc;
    r = r && mem_write(off, cl_b0, nc); off += nc;
    r = r && mem_write(off, cl_b1, nc); off += nc;
    r = r && mem_write(off, cl_gz, nc * 4u); off += nc * 4u;
    r = r && mem_write(off, cl_zmin, nc * 4u); off += nc * 4u;
    r = r && mem_write(off, cl_ztop, nc * 4u);
    if (!r) { game_free(b); return 0; }
    return b;
}
static int clb_load(U32 b) {
    U8 h[CLB_HDR]; U32 nc, nvx, off; int r;
    if (!b || !mem_read(b, h, CLB_HDR)) return 0;
    cl_g.lo.x = f32(h); cl_g.lo.y = f32(h + 4); cl_g.lo.z = f32(h + 8); cl_g.cell = f32(h + 12);
    cl_g.nx = u32(h + 16); cl_g.ny = u32(h + 20); cl_g.nz = u32(h + 24); cl_nStruct = u32(h + 28);
    if (!cl_g.nx || !cl_g.ny || !cl_g.nz || cl_g.nx > CL_MAX_COL || cl_g.ny > CL_MAX_COL || cl_g.nz > 250u || cl_nStruct > CL_MAX_STRUCT || !(cl_g.cell >= 1.f && cl_g.cell <= 8.f)) return 0;
    nc = cl_g.nx * cl_g.ny; nvx = nc * cl_g.nz;
    if (nc > CL_MAX_COL || nvx > CL_MAX_VOX) return 0;
    off = b + CLB_HDR;
    r = mem_read(off, cl_lab, nvx); off += nvx;
    r = r && mem_read(off, cl_cf, nc); off += nc;
    r = r && mem_read(off, cl_cs, nc); off += nc;
    r = r && mem_read(off, cl_b0, nc); off += nc;
    r = r && mem_read(off, cl_b1, nc); off += nc;
    r = r && mem_read(off, cl_gz, nc * 4u); off += nc * 4u;
    r = r && mem_read(off, cl_zmin, nc * 4u); off += nc * 4u;
    r = r && mem_read(off, cl_ztop, nc * 4u);
    return r;
}
static Integ* integ_find(U32 model) { U32 i; for (i = 0; i < g_nInteg; i++) if (g_integ[i].model == model) return &g_integ[i]; return 0; }
static void integ_free(Integ* s) {
    if (s->block) game_free(s->block);
    *s = g_integ[--g_nInteg];
}
static const Frame* g_clFrame;
 
static int los_without(U32 own, const Vec3* from, const Vec3* to, U8* point, U32* obj) {
    U32 was = 0, zero = 0; int hit;
    mem_read(ADDR_IGNORE_ENTITY, &was, 4); mem_write(ADDR_IGNORE_ENTITY, &own, 4);
    hit = game_line_of_sight(from, to, point, obj);
    mem_write(ADDR_IGNORE_ENTITY, was ? &was : &zero, 4);
    return hit;
}

static U32 g_groundRaised; static float g_groundRaisedBy;       
static void ground_in(const Target* t) {
    U32 i, j, n = cl_count_columns(), st = 1; const char* why = g_why;
    g_groundRaised = 0; g_groundRaisedBy = 0.f;
    while (n / (st * st) > CL_MAX_LOS) st++;
    for (j = 0; j < cl_g.ny; j += st) for (i = 0; i < cl_g.nx; i += st) {
        U32 a, b, pc = 0xFFFFFFFFu, obj = 0, tries; U8 point[0x2c]; Vec3 pl, from, to, hl; float h = 0.f, zlo; int found = 0;
        for (b = j; b < j + st && b < cl_g.ny && pc == 0xFFFFFFFFu; b++) for (a = i; a < i + st && a < cl_g.nx; a++) if (cl_cf[cl_ci(a, b)] & 1u) { pc = cl_ci(a, b); break; }
        if (pc == 0xFFFFFFFFu || cl_ztop[pc] - cl_zmin[pc] < CL_TALL) continue;       
        pl.x = cl_g.lo.x + ((float)(pc % cl_g.nx) + 0.5f) * cl_g.cell; pl.y = cl_g.lo.y + ((float)(pc / cl_g.nx) + 0.5f) * cl_g.cell; pl.z = cl_zmin[pc] + 4.f; zlo = cl_zmin[pc] - 0.5f;

        for (tries = 0; tries < 4u && pl.z > zlo + 0.2f; tries++) {
            from = to_world(&t->frame, pl); to = from; to.z -= pl.z - zlo; memset(point, 0, sizeof(point)); obj = 0;
            if (!los_without(t->entity, &from, &to, point, &obj)) break;
            hl.x = f32(point); hl.y = f32(point + 4); hl.z = f32(point + 8); h = to_local(&t->frame, hl).z; found = 1;
            pl.z = h - 0.4f;
        }
        if (!found) continue;
        for (b = j; b < j + st && b < cl_g.ny; b++) for (a = i; a < i + st && a < cl_g.nx; a++) {
            U32 c = cl_ci(a, b);
            if (!(cl_cf[c] & 1u) || h < cl_zmin[c] - 0.5f || h > cl_zmin[c] + 4.f || cl_ztop[c] < h + 1.5f) continue;       
            if ((cl_cf[c] & 2u) && h > cl_gz[c] + 0.3f) { g_groundRaised++; if (h - cl_gz[c] > g_groundRaisedBy) g_groundRaisedBy = h - cl_gz[c]; }
            cl_gz[c] = h; cl_cf[c] |= 10u;
        }
    }
    g_why = why;
}

static U8 g_near[CL_MAX_COL];
static void ground_beside(const Target* t) {
    U32 i, j, n = 0, st = 1, k; const char* why = g_why; const int R = (int)CL_MARGIN + 2;

    memset(g_near, 0, cl_g.nx * cl_g.ny);
    for (j = 0; j < cl_g.ny; j++) for (i = 0; i < cl_g.nx; i++) {
        int has = 0, a, b;
        for (k = 0; k < cl_g.nz && !has; k++) if (cl_lab[cl_vi(i, j, k)] >= 2u) has = 1;
        if (!has) continue;
        for (b = (int)j - R; b <= (int)j + R; b++) for (a = (int)i - R; a <= (int)i + R; a++) if (a >= 0 && b >= 0 && a < (int)cl_g.nx && b < (int)cl_g.ny) g_near[cl_ci((U32)a, (U32)b)] = 1;
    }
    for (i = 0; i < cl_g.nx * cl_g.ny; i++) if (!(cl_cf[i] & 1u) && g_near[i]) n++;
    while (n / (st * st) > CL_MAX_LOS) st++;
    for (j = 0; j < cl_g.ny; j += st) for (i = 0; i < cl_g.nx; i += st) {
        U32 a, b, pc = 0xFFFFFFFFu, obj = 0; U8 point[0x2c]; Vec3 pl, from, to, hl; float h;
        for (b = j; b < j + st && b < cl_g.ny && pc == 0xFFFFFFFFu; b++) for (a = i; a < i + st && a < cl_g.nx; a++) if (!(cl_cf[cl_ci(a, b)] & 1u) && g_near[cl_ci(a, b)]) { pc = cl_ci(a, b); break; }
        if (pc == 0xFFFFFFFFu) continue;
        pl.x = cl_g.lo.x + ((float)(pc % cl_g.nx) + 0.5f) * cl_g.cell; pl.y = cl_g.lo.y + ((float)(pc / cl_g.nx) + 0.5f) * cl_g.cell; pl.z = cl_g.lo.z + (float)cl_g.nz * cl_g.cell + 150.f;
        from = to_world(&t->frame, pl); to = from; to.z -= 150.f + (float)cl_g.nz * cl_g.cell + 80.f; memset(point, 0, sizeof(point));       
        if (!los_without(t->entity, &from, &to, point, &obj)) continue;
        hl.x = f32(point); hl.y = f32(point + 4); hl.z = f32(point + 8); h = to_local(&t->frame, hl).z;
        for (b = j; b < j + st && b < cl_g.ny; b++) for (a = i; a < i + st && a < cl_g.nx; a++) {
            U32 c = cl_ci(a, b);
            if ((cl_cf[c] & 1u) || !g_near[c]) continue;
            cl_gz[c] = h; cl_cf[c] |= 16u;
        }
    }
    g_why = why;
}

static void ground_ring(const Target* t) {
    U32 i, j, n = 0, st = 1; const char* why = g_why; const int R = 2;
    memset(g_near, 0, cl_g.nx * cl_g.ny);
    for (j = 0; j < cl_g.ny; j++) for (i = 0; i < cl_g.nx; i++) {
        int a, b;
        if (!(cl_cf[cl_ci(i, j)] & 1u)) continue;
        for (b = (int)j - R; b <= (int)j + R; b++) for (a = (int)i - R; a <= (int)i + R; a++) if (a >= 0 && b >= 0 && a < (int)cl_g.nx && b < (int)cl_g.ny && !(cl_cf[cl_ci((U32)a, (U32)b)] & 1u)) g_near[cl_ci((U32)a, (U32)b)] = 1;
    }
    for (i = 0; i < cl_g.nx * cl_g.ny; i++) if (g_near[i]) n++;
    while (n / (st * st) > CL_MAX_LOS) st++;
    for (j = 0; j < cl_g.ny; j += st) for (i = 0; i < cl_g.nx; i += st) {
        U32 a, b, pc = 0xFFFFFFFFu, obj = 0; U8 point[0x2c]; Vec3 pl, from, to, hl; float h;
        for (b = j; b < j + st && b < cl_g.ny && pc == 0xFFFFFFFFu; b++) for (a = i; a < i + st && a < cl_g.nx; a++) if (g_near[cl_ci(a, b)]) { pc = cl_ci(a, b); break; }
        if (pc == 0xFFFFFFFFu) continue;
        pl.x = cl_g.lo.x + ((float)(pc % cl_g.nx) + 0.5f) * cl_g.cell; pl.y = cl_g.lo.y + ((float)(pc / cl_g.nx) + 0.5f) * cl_g.cell; pl.z = cl_g.lo.z + (float)cl_g.nz * cl_g.cell + 150.f;
        from = to_world(&t->frame, pl); to = from; to.z -= 150.f + (float)cl_g.nz * cl_g.cell + 80.f; memset(point, 0, sizeof(point));
        if (!los_without(t->entity, &from, &to, point, &obj)) continue;
        hl.x = f32(point); hl.y = f32(point + 4); hl.z = f32(point + 8); h = to_local(&t->frame, hl).z;
        for (b = j; b < j + st && b < cl_g.ny; b++) for (a = i; a < i + st && a < cl_g.nx; a++) {
            U32 c = cl_ci(a, b);
            if (!g_near[c]) continue;
            cl_gz[c] = h; cl_cf[c] |= 16u;
        }
    }
    g_why = why;
}

#define PLAT_AREA 2500.f
#define PLAT_LAND 40u
#define PLAT_ALL 60u
#define PLAT_LEVEL 75u
#define PLAT_LEVEL_HA 50u       
#define PLAT_COMPACT 3u
#define QUAY_TOP 16.f
#define SEA_TOP 0.6f
#define TERRACE_STEP 4.f
static U32 g_platforms;
#ifdef HOST_TEST
static int g_platDebug;
#endif
static U32 platforms_out(U32 left, float zWorld) {
    static const int dir[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    static U32 rim[256], lvl[256], sea[256], low[256], unk[256], ncol[256]; static U16 hist[256][256]; static float topOf[256], hi[256], lo[256], deck[256]; U32 i, j, k, d, l;
    g_platforms = 0;
    if (!left) return 0;
    memset(rim, 0, sizeof(rim)); memset(lvl, 0, sizeof(lvl)); memset(sea, 0, sizeof(sea)); memset(low, 0, sizeof(low)); memset(unk, 0, sizeof(unk)); memset(ncol, 0, sizeof(ncol));
    for (l = 0; l < 256u; l++) { hi[l] = -1e30f; lo[l] = 1e30f; }

    memset(hist, 0, sizeof(hist));
    for (j = 0; j < cl_g.ny; j++) for (i = 0; i < cl_g.nx; i++) {
        U32 c = cl_ci(i, j), prev = 0;
        if (!(cl_cf[c] & 1u)) continue;
        for (k = cl_g.nz; k-- > 0u;) { U32 x = cl_lab[cl_vi(i, j, k)]; if (x >= 2u && x != prev && k < 256u) { U32 e, seenAbove = 0; for (e = k + 1u; e < cl_g.nz; e++) if (cl_lab[cl_vi(i, j, e)] == x) { seenAbove = 1; break; } if (!seenAbove && hist[x][k] < 0xFFFFu) hist[x][k]++; prev = x; } }
    }
    for (l = 2; l < 256u; l++) { U32 best = 0, at = 0; for (k = 0; k < 256u; k++) if (hist[l][k] > best) { best = hist[l][k]; at = k; } deck[l] = cl_g.lo.z + ((float)at + 1.f) * cl_g.cell; }
    for (j = 0; j < cl_g.ny; j++) for (i = 0; i < cl_g.nx; i++) {
        U32 c = cl_ci(i, j), nl = 0, labs[8];
        if (!(cl_cf[c] & 1u)) continue;
        for (k = 0; k < cl_g.nz; k++) { U32 x = cl_lab[cl_vi(i, j, k)], q; if (x < 2u) continue; for (q = 0; q < nl && labs[q] != x; q++) { } if (q == nl && nl < 8u) labs[nl++] = x; topOf[x] = cl_g.lo.z + ((float)k + 1.f) * cl_g.cell; }
        if (!nl) continue;
        { U32 q; for (q = 0; q < nl; q++) { ncol[labs[q]]++; if (topOf[labs[q]] > hi[labs[q]]) hi[labs[q]] = topOf[labs[q]]; if (cl_zmin[c] < lo[labs[q]]) lo[labs[q]] = cl_zmin[c]; } }
        for (d = 0; d < 4u; d++) {
            int a = (int)i + dir[d][0], b = (int)j + dir[d][1]; U32 n, q; float g; int known = 0, beside = 0;
            if (a < 0 || b < 0 || a >= (int)cl_g.nx || b >= (int)cl_g.ny) { for (q = 0; q < nl; q++) rim[labs[q]]++; continue; }
            n = cl_ci((U32)a, (U32)b); g = 0.f;
            if (!(cl_cf[n] & 1u)) { if (cl_cf[n] & 16u) { g = cl_gz[n]; known = 1; beside = 1; } }       
            else {
                int own = 0; for (k = 0; k < cl_g.nz && !own; k++) if (cl_lab[cl_vi((U32)a, (U32)b, k)] >= 2u) own = 1;
                if (own) continue;                                                           

                if ((cl_cf[n] & 2u) && cl_ztop[n] - cl_zmin[n] <= 2.5f) { g = cl_ztop[n]; known = 1; }
                else continue;                                                               
            }
            for (q = 0; q < nl; q++) {
                rim[labs[q]]++;
                if (known && g > deck[labs[q]] - 0.8f - cl_g.cell && g < deck[labs[q]] + TERRACE_STEP + 2.5f) lvl[labs[q]]++;       
                else if (beside && g + zWorld < SEA_TOP) sea[labs[q]]++;       
                else if (known && g > deck[labs[q]] - TERRACE_STEP - cl_g.cell && g <= deck[labs[q]] - 0.8f - cl_g.cell) low[labs[q]]++;
                else if (!known) unk[labs[q]]++;       
            }       
        }
    }
    for (l = 2; l < 2u + cl_nStruct && l < 256u; l++) {
        U32 v, any = 0;
#ifdef HOST_TEST
        if (g_platDebug && rim[l]) { extern int printf(const char*, ...); printf("PLATFORM structure %u: outline %u, level with the ground beside it %u (%u %%), the sea beside it %u (%u %%), one step down %u (%u %%), nothing %u, deck %.1f m over the sea, %u columns, %.1f m high\n", l - 1u, rim[l], lvl[l], lvl[l] * 100u / rim[l], sea[l], sea[l] * 100u / rim[l], low[l], low[l] * 100u / rim[l], unk[l], deck[l] + zWorld, ncol[l], hi[l] - lo[l]); }
#endif
        if (rim[l] < 8u || (float)ncol[l] * cl_g.cell * cl_g.cell < PLAT_AREA) continue;
        if (sea[l] * 10u >= rim[l]) {
            U32 water = sea[l] + unk[l], land = lvl[l] + low[l];
            if (!(land * 100u >= PLAT_LAND * rim[l] && (land + water) * 100u >= PLAT_ALL * rim[l]) &&
                !(water * 100u >= PLAT_ALL * rim[l] && deck[l] + zWorld <= QUAY_TOP && ncol[l] * 100u >= PLAT_COMPACT * rim[l] * rim[l])) continue;
        } else if (lvl[l] * 100u < PLAT_LEVEL * rim[l] && !(lvl[l] * 100u >= PLAT_LEVEL_HA * rim[l] && (float)ncol[l] * cl_g.cell * cl_g.cell >= 10000.f)) continue;
        for (v = 0; v < cl_g.nx * cl_g.ny * cl_g.nz; v++) if (cl_lab[v] == l) { cl_lab[v] = 1; any = 1; }
        if (any) { g_platforms++; if (left) left--; }
    }
    if (g_platforms) for (i = 0; i < cl_g.nx * cl_g.ny; i++) if ((cl_cf[i] & 4u) && cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, cl_b0[i])] < 2u) cl_cf[i] &= (U8)~4u;       
    return left;
}

static U32 g_clOwn;
static float cl_below_los(Vec3 p, float reach) {
    U8 point[0x2c]; U32 obj = 0; Vec3 from = to_world(g_clFrame, p), to = from;
    to.z -= reach; memset(point, 0, sizeof(point));
    return los_without(g_clOwn, &from, &to, point, &obj) ? from.z - f32(point + 8) : -1.f;
}

static int name_has(const char* name, const char* word) {
    U32 i, k;
    for (i = 0; i < 32u && name[i]; i++) { for (k = 0; word[k] && i + k < 32u && name[i + k] == word[k]; k++) { } if (!word[k]) return 1; }
    return 0;
}
static U32 prune_by_texture(const Target* t) {
    static const char* const words[] = { "rock", "cliff", "boulder", "stones", "skree", "scree", "mountain", "dirt", "grass", "mud", "sand" };
    static float nat[256], art[256], front[256], back[256], wf[256], wb[256]; static U8 natMat[256]; GeoInfo gi; U32 i, k, kept = 0, nc = cl_g.nx * cl_g.ny; const int culled = (peek16(t->modelInfo + 0x12u) & 0x40u) != 0;
    g_why = "";
    if (read_render(t->geom, &gi)) {
        for (i = 0; i < gi.nMat && i < 256u; i++) {
            U32 mat = 0, tex = 0; char name[33];
            natMat[i] = 0;
            if (!mem_read(gi.pMat + i * 4u, &mat, 4) || !mat || !mem_read(mat, &tex, 4) || !tex || !mem_read(tex + 0x10u, name, 32)) continue;
            name[32] = 0;
            for (k = 0; k < 32u; k++) if (name[k] >= 'A' && name[k] <= 'Z') name[k] = (char)(name[k] + 32);
            for (k = 0; k < sizeof(words) / sizeof(words[0]); k++) if (name_has(name, words[k])) natMat[i] = 1;
            if (name_has(name, "sandstone") || name_has(name, "sandbag")) natMat[i] = 0;       
        }
        memset(nat, 0, sizeof(nat)); memset(art, 0, sizeof(art)); memset(front, 0, sizeof(front)); memset(back, 0, sizeof(back)); memset(wf, 0, sizeof(wf)); memset(wb, 0, sizeof(wb));
        for (i = 0; i < g_rm.nt; i++) {
            Vec3 a = g_rPos[g_rTri[i * 3]], b = g_rPos[g_rTri[i * 3 + 1]], c = g_rPos[g_rTri[i * 3 + 2]], nr = gm_cross(gm_sub(b, a), gm_sub(c, a)), cen; float l = gm_sqrt(gm_dot(nr, nr)); int ci, cj, ck; U32 col, lab;
            if (l < 1e-6f || nr.z > 0.5f * l || nr.z < -0.5f * l) continue;                  
            cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
            if (!cl_cell_of(cen, &ci, &cj, &ck)) continue;
            col = cl_ci((U32)ci, (U32)cj); lab = cl_lab[cl_vi((U32)ci, (U32)cj, (U32)ck)];
            if (lab < 2u || !(cl_cf[col] & 4u) || cl_cs[col] != lab) continue;               
            if (g_rAux[i] < 256u && natMat[g_rAux[i]]) nat[lab] += l; else art[lab] += l;
            if (culled && lab < 256u) {       
                float h = gm_sqrt(nr.x * nr.x + nr.y * nr.y); int side;
                for (side = 0; side < 2 && h > 1e-6f; side++) {
                    float sg = (side ? -1.5f : 1.5f) * cl_g.cell / h; Vec3 q; int qi, qj, qk; U32 z, any = 0;
                    q.x = cen.x + nr.x * sg; q.y = cen.y + nr.y * sg; q.z = cen.z;
                    if (!cl_cell_of(q, &qi, &qj, &qk)) continue;
                    for (z = 0; z < cl_g.nz && !any; z++) if (cl_lab[cl_vi((U32)qi, (U32)qj, z)] == lab) any = 1;
                    if (any) { if (side) wb[lab] += l; else wf[lab] += l; }
                }
            }
        }
        if (culled) {
            static float hang[256], zUp[256], zDn[256]; memset(hang, 0, sizeof(hang)); memset(zUp, 0, sizeof(zUp)); memset(zDn, 0, sizeof(zDn));
            for (i = 0; i < nc; i++) { U32 z, seen = 0; for (z = 0; z < cl_g.nz; z++) { U32 lab = cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, z)]; if (lab >= 2u && lab < 256u && lab != seen && !((cl_cf[i] & 4u) && z >= cl_b0[i] && z <= cl_b1[i])) { hang[lab] += cl_g.cell * cl_g.cell; seen = lab; } } }
            for (i = 0; i < g_rm.nt; i++) {
                Vec3 a = g_rPos[g_rTri[i * 3]], b = g_rPos[g_rTri[i * 3 + 1]], c = g_rPos[g_rTri[i * 3 + 2]], nr = gm_cross(gm_sub(b, a), gm_sub(c, a)), cen; int ci, cj, ck; U32 col, lab;
                cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
                if (!cl_cell_of(cen, &ci, &cj, &ck)) continue;
                col = cl_ci((U32)ci, (U32)cj); lab = cl_lab[cl_vi((U32)ci, (U32)cj, (U32)ck)];
                if (lab < 2u || lab >= 256u || ((cl_cf[col] & 4u) && (U32)ck >= cl_b0[col] && (U32)ck <= cl_b1[col])) continue;    
                if (nr.z > 0.f) { front[lab] += 0.5f * nr.z; zUp[lab] += 0.5f * nr.z * cen.z; } else { back[lab] -= 0.5f * nr.z; zDn[lab] -= 0.5f * nr.z * cen.z; }      
            }
            for (k = 2; k < 256u; k++) front[k] = (hang[k] > 0.f && wf[k] > 2.f * wb[k] && back[k] > 0.5f * hang[k] && (back[k] > 2.f * front[k] || (front[k] < 1.5f * back[k] && zUp[k] / front[k] < zDn[k] / back[k] - 1.f))) ? 1.f : 0.f;
        }
        for (k = 2; k < 256u; k++) if (nat[k] > art[k] || front[k] > 0.5f) {
            for (i = 0; i < nc * cl_g.nz; i++) if (cl_lab[i] == k) cl_lab[i] = 1;
            for (i = 0; i < nc; i++) if ((cl_cf[i] & 4u) && cl_cs[i] == k) { cl_cf[i] &= (U8)~4u; cl_cs[i] = 0; }
        }
    }
    cl_unhang();
    memset(natMat, 0, sizeof(natMat));
    for (i = 0; i < nc; i++) if ((cl_cf[i] & 4u) && !natMat[cl_cs[i]]) { natMat[cl_cs[i]] = 1; kept++; }
    return kept;
}
#define MAX_STRIKES 8u
#define MAX_GEN 8u                 
typedef struct { float leanX, leanY; U32 nStrike, strikeEnt[MAX_STRIKES], gen, stoodOn; U8 strikePart[MAX_STRIKES];       
     Vec3 strikeAt[MAX_STRIKES]; float strikeArea[MAX_STRIKES], strikeGap[MAX_STRIKES]; int phase; U32 ent, model, geom, block, t0, lastMs, frame, every, lastWrite, nEmit, rnd, nFrag, pieces; float Dmax, size, P, height, dustDue; int colDone, stage; U8 mask[32]; Vec3 emit[48]; Vec3 centre; U32 keptOrig; } Anim;
static Anim g_anim; static float g_animBelowZ = -1e30f;
static int g_animAll;       
static U8 g_animFoot[CL_MAX_COL], g_animExtra[CL_MAX_COL];       
#ifdef HOST_TEST
static void host_hook(const char* what, const Target* t);
#endif

#define LAND_MAX 40u       
static U32 g_landShare;
static Integ* integ_for(const Target* t) {
    Undo* u = undo_find(t->model); Integ* s = integ_find(t->model); Target to; ColInfo ci; Vec3 lo, hi; U32 i, n, orig = 0;
    if (u && u->origCol) { if (u->curCol == t->colData) orig = u->origCol; }
    else if (!u || !u->curCol) orig = t->colData;       
    if (!orig) { if (s && !(g_anim.phase && g_anim.model == t->model)) integ_free(s); return 0; }
    if (s && s->origCol != orig) { integ_free(s); s = 0; }       
    if (s) { if (!clb_load(s->block)) { integ_free(s); return 0; } s->stamp = ++g_integStamp; return s; }
    if (g_plain[t->model]) return 0;
    to = *t; to.colData = orig;
    if (!read_col(&to, &ci) || !g_cm.nt) { g_plain[t->model] = 1; return 0; }
    lo = hi = g_cm.pos[g_cm.tri[0]];
    for (i = 0; i < g_cm.nt * 3u; i++) {
        Vec3 p = g_cm.pos[g_cm.tri[i]];
        if (p.x < lo.x) lo.x = p.x; if (p.y < lo.y) lo.y = p.y; if (p.z < lo.z) lo.z = p.z; if (p.x > hi.x) hi.x = p.x; if (p.y > hi.y) hi.y = p.y; if (p.z > hi.z) hi.z = p.z;
    }
    if (hi.z - lo.z < CL_TALL || !cl_grid_setup(lo, hi)) { g_plain[t->model] = 1; return 0; }       
    load_natural();
    cl_voxelize(&g_cm, g_natural);
    n = cl_count_columns();
    if (!n) { g_plain[t->model] = 1; return 0; }
    cl_seaZ = 0.6f - t->frame.pos.z;       
    g_clFrame = &t->frame; g_clOwn = t->entity; cl_ground(cl_below_los); ground_in(t); ground_ring(t);
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern int atoi(const char*); cl_dbgHang = getenv("HOST_CLMAP") && (U32)atoi(getenv("HOST_CLMAP")) == t->model; }
#endif
    { U32 kept = cl_classify(), left = kept ? (cl_lenient ? kept : prune_by_texture(t)) : 0u; char m[420]; int p;
      g_platforms = 0;
      if (left) { ground_beside(t); if (!cl_lenient) left = platforms_out(left, t->frame.pos.z); }       
      g_landShare = 0;
      if (left && model_landscape(t->model)) { g_landShare = 100u; left = 0; }       
      if (left && cl_lenient < 2) {       
          U32 c, k, occ = 0, inS = 0, flat = 0, nRing = 0, qh = 0, qt = 0; float ringZ = 0.f; static float rz[CL_MAX_COL]; static U32 rq[CL_MAX_COL]; (void)inS; (void)ringZ;

          for (c = 0; c < cl_g.nx * cl_g.ny; c++) { rz[c] = 1e30f; if (cl_cf[c] & 16u) { ringZ += cl_gz[c]; nRing++; rz[c] = cl_gz[c]; rq[qt++] = c; } }
          if (nRing) ringZ /= (float)nRing;
          while (qh < qt) { U32 q = rq[qh++], x = q % cl_g.nx, y = q / cl_g.nx, e;
              for (e = 0; e < 4u; e++) { int a = (int)x + (e == 0u) - (e == 1u), b = (int)y + (e == 2u) - (e == 3u); U32 n2;
                  if (a < 0 || b < 0 || a >= (int)cl_g.nx || b >= (int)cl_g.ny) continue; n2 = cl_ci((U32)a, (U32)b);
                  if (rz[n2] < 1e29f) continue; rz[n2] = rz[q]; rq[qt++] = n2; } }
          for (c = 0; c < cl_g.nx * cl_g.ny; c++) { int tall = 0; if (!(cl_cf[c] & 1u)) continue; occ++;
              { U32 k0 = cl_g.nz, k1 = 0, any = 0;
                for (k = 0; k < cl_g.nz; k++) { U32 l = cl_lab[cl_vi(c % cl_g.nx, c / cl_g.nx, k)]; if (!l) continue; if (k0 == cl_g.nz) k0 = k; k1 = k; if (l >= 2u) any = 1; }
                if (any) inS++;
                { float top = cl_g.lo.z + ((float)k1 + 0.5f) * cl_g.cell, base = rz[c] < 1e29f ? rz[c] : (((cl_cf[c] & 8u) && !(cl_cf[c] & 32u)) ? cl_gz[c] : cl_g.lo.z + (float)k0 * cl_g.cell); tall = k0 < cl_g.nz && top - base > 1.6f; }               if (!tall) flat++; } }       
          g_landShare = occ ? flat * 100u / occ : 0u;       
#ifdef HOST_TEST
          { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_LANDDBG")) printf("LANDDBG model %u: %u of %u columns in its structures, %u flat, -> %u %% ground\n", t->model, inS, occ, flat, g_landShare); }
#endif
          if (g_landShare > LAND_MAX) left = 0; }
      p = cat(m, 0, 420, "[v4.4]   model="); p = dec(m, p, 420, t->model); p = cat(m, p, 420, left ? " is a building for the collapse: " : " is no building for the collapse: ");
      p = dec(m, p, 420, cl_g.nx); p = cat(m, p, 420, "x"); p = dec(m, p, 420, cl_g.ny); p = cat(m, p, 420, "x"); p = dec(m, p, 420, cl_g.nz); p = cat(m, p, 420, " cells of "); p = number_f(m, p, 420, cl_g.cell);
      p = cat(m, p, 420, " m, "); p = dec(m, p, 420, cl_dCols); p = cat(m, p, 420, " columns, on the ground "); p = dec(m, p, 420, cl_dGround);
      if (cl_dFoot) { p = cat(m, p, 420, " (none: its lowest level taken as footing, "); p = dec(m, p, 420, cl_dFoot); p = cat(m, p, 420, " columns)"); }
      p = cat(m, p, 420, ", structures "); p = dec(m, p, 420, left); p = cat(m, p, 420, " of "); p = dec(m, p, 420, cl_dCand); p = cat(m, p, 420, " candidates");
      if (cl_lenient && left) p = cat(m, p, 420, cl_lenient >= 2 ? " (all of it: it stood on a building that has come down)" : " (taken for built whatever its walls look like: it is part of a building that has come down)");
      if (kept != left + g_platforms) { p = cat(m, p, 420, " ("); p = dec(m, p, 420, kept - left - g_platforms); p = cat(m, p, 420, " taken for rock or for a room seen from inside)"); }
      if (g_platforms) { p = cat(m, p, 420, " ("); p = dec(m, p, 420, g_platforms); p = cat(m, p, 420, " taken for ground: a large platform at the sea or level with the land round it - a quay, a pier, a terrace)"); }
      if (left && cl_dVoid) { p = cat(m, p, 420, "; "); p = dec(m, p, 420, cl_dVoid); p = cat(m, p, 420, " columns of its roof hang over nothing (a hole in the land): they come down with it"); }
      if (left && g_groundRaised) { p = cat(m, p, 420, "; its walls reach into the ground under "); p = dec(m, p, 420, g_groundRaised); p = cat(m, p, 420, " columns, up to "); p = number_f(m, p, 420, g_groundRaisedBy); p = cat(m, p, 420, " m (the rubble lies on the street, not under it)"); }
      if (g_landShare > LAND_MAX) { p = cat(m, p, 420, "; joined to the landscape ("); p = dec(m, p, 420, g_landShare); p = cat(m, p, 420, " % of its columns are ground, not building): no single object, it does not come down"); }
      if (!left && cl_dSup + cl_dHang) { p = cat(m, p, 420, "; largest candidate: stands on "); p = dec(m, p, 420, cl_dSup); p = cat(m, p, 420, " columns, "); p = dec(m, p, 420, cl_dHang);
          p = cat(m, p, 420, " hang, wall faces built/natural "); p = dec(m, p, 420, cl_dArt); p = cat(m, p, 420, "/"); p = dec(m, p, 420, cl_dNat); }
      logline(m);
#ifdef HOST_TEST
      host_hook("classify", t);
#endif
      if (!left) { g_plain[t->model] = 1; return 0; } }
    if (g_nInteg == MAX_INTEG) {                  
        U32 old = 0xFFFFFFFFu, at = MAX_INTEG;
        for (i = 0; i < g_nInteg; i++) if (!(g_anim.phase && g_anim.model == g_integ[i].model) && g_integ[i].stamp < old) { old = g_integ[i].stamp; at = i; }
        if (at == MAX_INTEG) return 0;
        integ_free(&g_integ[at]);
    }
    s = &g_integ[g_nInteg]; memset(s, 0, sizeof(*s));
    s->block = clb_save();
    if (!s->block) return 0;
    s->model = t->model; s->origCol = orig; s->stamp = ++g_integStamp; s->cols = cl_dCols; s->onGround = cl_dGround; g_nInteg++;
    return s;
}

#define WALL_DEPTH 3.5f
static int wall_spent(const Target* t, Vec3 Bl, Vec3 nl) {
    Undo* u = undo_find(t->model); Target to; ColInfo ci; U32 k, best = 0xFFFFFFFFu; float bd = (WALL_DEPTH + 40.f) * (WALL_DEPTH + 40.f), w[3], nn, along; Vec3 bp = Bl, a, b, c, n; const char* why = g_why; int r;
    Integ* in = integ_find(t->model);
    if (!u || !u->origCol || u->curCol != t->colData) return 0;       
    if (in) for (k = 0; k < sizeof(in->fallen); k++) if (in->fallen[k]) return 0;       
    to = *t; to.colData = u->origCol;
    r = read_col(&to, &ci); g_why = why;
    if (!r) return 0;
    for (k = 0; k < g_cm.nt; k++) {
        Vec3 q; float d;
        if (gm_far(&g_cm, k, Bl, gm_sqrt(bd))) continue;
        q = gm_closest_on_tri(Bl, g_cm.pos[g_cm.tri[k * 3]], g_cm.pos[g_cm.tri[k * 3 + 1]], g_cm.pos[g_cm.tri[k * 3 + 2]], w); d = gm_dist2(Bl, q);
        if (d < bd) { bd = d; best = k; bp = q; }
    }
    if (best == 0xFFFFFFFFu || bd <= WALL_DEPTH * WALL_DEPTH) return 0;
    a = g_cm.pos[g_cm.tri[best * 3]]; b = g_cm.pos[g_cm.tri[best * 3 + 1]]; c = g_cm.pos[g_cm.tri[best * 3 + 2]]; n = gm_cross(gm_sub(b, a), gm_sub(c, a));
    nn = gm_dot(n, n);
    if (nn < 1e-12f || n.z * n.z > 0.0676f * nn) return 0;             
    load_natural();
    if (g_natural[g_cm.aux[best] & 0xFFu]) return 0;
     
    along = gm_dot(n, nl) / gm_sqrt(nn);
    if (along * along < 0.25f) return 0;
    return ((Bl.x - bp.x) * n.x + (Bl.y - bp.y) * n.y + (Bl.z - bp.z) * n.z) * along < 0.f;
}

#define MAX_JOBS 16u
typedef struct { U32 ent, model, gen, stoodOn, upon; U8 mask[32]; Vec3 S; float belowZ; } Job;              
static Job g_job[MAX_JOBS]; static U32 g_nJob;

#define TOGETHER_M 12.f
static U8 g_tgNear[CL_MAX_COL]; static U8 g_tgTmp[CL_MAX_COL];
static U32 fall_together(Integ* s, U8* mask, U32 model) {
    const U32 nx = cl_g.nx, ny = cl_g.ny, nz = cl_g.nz, nc = nx * ny; U32 added = 0, c, k, r, R = (U32)(TOGETHER_M / cl_g.cell + 0.999f); int more = 1;
    while (more) {
        more = 0;
        for (c = 0; c < nc; c++) { g_tgNear[c] = 0; for (k = 0; k < nz; k++) { U32 l = cl_lab[cl_vi(c % nx, c / nx, k)]; if (l >= 2u && (mask[l >> 3] & (1u << (l & 7u)))) { g_tgNear[c] = 1; break; } } }
        for (r = 0; r < R; r++) {
            for (c = 0; c < nc; c++) { U32 i = c % nx, j = c / nx; g_tgTmp[c] = g_tgNear[c];
                if (!g_tgTmp[c]) g_tgTmp[c] = (U8)((i && g_tgNear[c - 1u]) || (i + 1u < nx && g_tgNear[c + 1u]) || (j && g_tgNear[c - nx]) || (j + 1u < ny && g_tgNear[c + nx])
                    || ((r & 1u) && ((i && j && g_tgNear[c - nx - 1u]) || (i + 1u < nx && j && g_tgNear[c - nx + 1u]) || (i && j + 1u < ny && g_tgNear[c + nx - 1u]) || (i + 1u < nx && j + 1u < ny && g_tgNear[c + nx + 1u])))); }       
            memcpy(g_tgNear, g_tgTmp, nc);
        }
        for (c = 0; c < nc; c++) {
            if (!g_tgNear[c] || !(cl_cf[c] & 1u)) continue;
            for (k = 0; k < nz; k++) { U32 l = cl_lab[cl_vi(c % nx, c / nx, k)]; char m[160]; int p;
                if (l < 2u || (mask[l >> 3] & (1u << (l & 7u))) || (s->fallen[l >> 3] & (1u << (l & 7u)))) continue;
                mask[l >> 3] |= (U8)(1u << (l & 7u)); s->fallen[l >> 3] |= (U8)(1u << (l & 7u)); added++; more = 1;
                if (added <= 4u) { p = cat(m, 0, 160, "[v4.4]   model="); p = dec(m, p, 160, model); p = cat(m, p, 160, " structure "); p = dec(m, p, 160, l - 1u); cat(m, p, 160, " stands next to it (the same building): it comes down with it"); logline(m); }
            }
        }
    }
    if (added > 4u) { char m[120]; int p = cat(m, 0, 120, "[v4.4]   ... and "); p = dec(m, p, 120, added - 4u); cat(m, p, 120, " more structures of it"); logline(m); }
    return added;
}

static U32 g_dmgModel, g_dmgLab;       
static float collapse_damage(U32 ent, Vec3 S, float rim) {
    Target t; Integ* s; U32 lab, total, outer, cut, nNew = 0, lines = 0; U8 mask[32]; char m[200]; int p; Vec3 Sl;
    float worst = 0.f;
    if (!g_collapseOn) return 0.f;
    g_why = "";
    if (!inspect(ent, &t) || g_plain[t.model]) return 0.f;
    if (g_anim.phase && g_anim.model == t.model) return 0.f;
    s = integ_for(&t);
    if (!s) return 0.f;
    Sl = to_local(&t.frame, S);
    memset(mask, 0, sizeof(mask));
    for (lab = 2; lab < 2u + cl_nStruct; lab++) {
        U32 need, have; int down;
        if (s->fallen[lab >> 3] & (1u << (lab & 7u))) continue;
        cl_integrity(lab, &Sl, &rim, 1u, &total, &outer, &cut);
        if (!total || !cut) continue;

        have = (U32)s->hits[lab] + 1u; if (have > 65535u) have = 65535u;
        s->hits[lab] = (U16)have;
        need = 4u + (U32)((float)outer * cl_g.cell / 5.f); if (need < 5u) need = 5u; if (need > 24u) need = 24u;
        need = (need * g_hitsPercent + 99u) / 100u;
        down = have >= need;
        if (!down && (float)have / (float)need > worst) { worst = (float)have / (float)need; g_dmgModel = t.model; g_dmgLab = lab; }
        if (lines++ < 3u || down) {
            p = cat(m, 0, 200, "[v4.4]   model="); p = dec(m, p, 200, t.model); p = cat(m, p, 200, " structure "); p = dec(m, p, 200, lab - 1u);
            p = cat(m, p, 200, " (outline "); p = dec(m, p, 200, (U32)((float)outer * cl_g.cell)); p = cat(m, p, 200, " m, stands on "); p = dec(m, p, 200, total); p = cat(m, p, 200, " columns): hit ");
            p = dec(m, p, 200, have); p = cat(m, p, 200, " of "); p = dec(m, p, 200, need);
            p = cat(m, p, 200, " (integrity "); p = dec(m, p, 200, down ? 0u : 100u - have * 100u / need); p = cat(m, p, 200, down ? " %) - IT COMES DOWN" : " %)"); logline(m);
        }
        if (down) { s->fallen[lab >> 3] |= (U8)(1u << (lab & 7u)); mask[lab >> 3] |= (U8)(1u << (lab & 7u)); nNew++; }
    }
    if (!nNew) return worst;
    fall_together(s, mask, t.model);
    if (g_nJob == MAX_JOBS) { logline("[v4.4]   too many collapses waiting: this one is not shown."); return 0.f; }
    g_job[g_nJob].ent = ent; g_job[g_nJob].model = t.model; g_job[g_nJob].gen = 0; g_job[g_nJob].stoodOn = 0; g_job[g_nJob].upon = 0; g_job[g_nJob].belowZ = -1e30f; g_job[g_nJob].S = S; memcpy(g_job[g_nJob].mask, mask, sizeof(mask)); g_nJob++;
    return 0.f;
}

#define COLLAPSE_JOLT 0.14f        
#define COLLAPSE_HOLD 0.75f        
#define COLLAPSE_ACCEL 6.0f        
static float anim_descent(float ts) {
    if (ts < 0.22f) { float u = ts / 0.22f; return COLLAPSE_JOLT * u * u * (3.f - 2.f * u); }
    if (ts < COLLAPSE_HOLD) return COLLAPSE_JOLT + 0.03f * (ts - 0.22f) / (COLLAPSE_HOLD - 0.22f);
    return COLLAPSE_JOLT + 0.03f + 0.5f * COLLAPSE_ACCEL * (ts - COLLAPSE_HOLD) * (ts - COLLAPSE_HOLD);
}
static float anim_rnd(void) { g_anim.rnd = g_anim.rnd * 1664525u + 1013904223u; return (float)((g_anim.rnd >> 8) & 0xFFFFu) / 65535.f; }
#include "collapse_fx.c"
static float room_ray(const GmMesh* m, Vec3 o, Vec3 d, float skip, float max) {       
    U32 k; float best = -1.f;
    for (k = 0; k < m->nt; k++) { float tt = gm_ray_tri(o, d, m->pos[m->tri[k * 3]], m->pos[m->tri[k * 3 + 1]], m->pos[m->tri[k * 3 + 2]]); if (tt > skip && tt < max && (best < 0.f || tt < best)) best = tt; }
    return best;
}

static float room_exit(Vec3 q, Vec3 d, const float* box) {
    float t = 1e30f, tx, ty;
    if (d.x > 1e-4f) { tx = (box[3] - q.x) / d.x; if (tx < t) t = tx; } else if (d.x < -1e-4f) { tx = (box[0] - q.x) / d.x; if (tx < t) t = tx; }
    if (d.y > 1e-4f) { ty = (box[4] - q.y) / d.y; if (ty < t) t = ty; } else if (d.y < -1e-4f) { ty = (box[1] - q.y) / d.y; if (ty < t) t = ty; }
    return t;
}
static int room_build(GmMesh* m, const GmMesh* probe, Vec3 P, Vec3 din, float R, const float* box, U32 limit, U16 aux) {
    Vec3 up = cl_v3(0.f, 0.f, 1.f), n, s, F, B, S0, S1, ins; float W, half, zf, zt, deep = 6.f, hit, lo_ = -1e30f, hi_ = 1e30f, foot = box[2]; U32 a, k, nf; int bad = 0;
    din.z = 0.f; if (gm_dot(din, din) < 1e-6f) return 0; din = cl_vnorm(din); n = cl_vs(din, -1.f); s = gm_cross(up, n);
    { float tb = room_exit(P, din, box); if (tb - 0.4f < deep) deep = tb - 0.4f; if (deep < 1.5f) return 0; }       
    W = 2.f * R + 2.5f; if (W < 5.f) W = 5.f; if (W > 9.f) W = 9.f; half = 0.5f * W;
    zf = foot + 3.4f * (float)(int)((P.z - R - foot) / 3.4f); if (zf < foot) zf = foot;       
    zt = foot + 3.4f * (float)((int)((P.z + R - foot) / 3.4f) + 1);
     
    if (!probe) { if (!g_roomDimsOk) return 0; deep = g_roomDims[0]; lo_ = g_roomDims[1]; hi_ = g_roomDims[2]; zf = g_roomDims[3]; zt = g_roomDims[4]; }
    else { float in_ = 1e30f, top_ = 1e30f;
      for (a = 0; a < 3u; a++) for (k = 0; k < 3u; k++) {       
          Vec3 o = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.7f)), cl_vs(s, R * (-0.5f + 0.5f * (float)a))), cl_vs(up, R * (-0.5f + 0.5f * (float)k)));
          hit = room_ray(probe, o, din, 0.8f, 60.f); if (hit > 0.f && hit + 0.7f < in_) in_ = hit + 0.7f; }       
      if (in_ < 1e29f && in_ - 0.2f < deep) deep = in_ - 0.2f;
#ifdef HOST_TEST
      { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_ROOMDBG")) printf("ROOMDBG build: P (%.1f %.1f %.1f) din (%.2f %.2f) R %.1f inward %.2f deep %.2f zf %.1f zt %.1f probe tris %u\n", P.x, P.y, P.z, din.x, din.y, R, in_, deep, zf, zt, probe->nt); }
#endif
      if (deep < 1.5f) return 0;
      for (a = 0; a < 3u; a++) { Vec3 o = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.3f + 0.5f * deep)), cl_vs(s, half * (-0.6f + 0.6f * (float)a))), cl_vs(up, 0.5f * (zf + zt)));
          hit = room_ray(probe, o, up, 0.1f, 400.f); if (hit > 0.f && 0.5f * (zf + zt) + hit < top_) top_ = 0.5f * (zf + zt) + hit;
          hit = room_ray(probe, o, cl_vs(s, -1.f), 0.1f, 400.f); if (hit > 0.f && -hit > lo_) lo_ = -hit;
          hit = room_ray(probe, o, s, 0.1f, 400.f); if (hit > 0.f && hit < hi_) hi_ = hit; }
      if (top_ < 1e29f && top_ - 0.2f < zt) zt = top_ - 0.2f;
      if (top_ > 1e29f || lo_ < -1e29f || hi_ > 1e29f || hi_ - lo_ > 40.f) return 0;              
      if (lo_ + 0.2f > -half) lo_ += 0.2f; else lo_ = -half;
      if (hi_ - 0.2f < half) hi_ -= 0.2f; else hi_ = half;
      if (zt > box[5] - 0.2f) zt = box[5] - 0.2f;
      { Vec3 q = cl_vadd(P, cl_vs(din, 0.5f * deep)); float th = room_exit(q, s, box), tl = room_exit(q, cl_vs(s, -1.f), box);       
        if (th - 0.3f < hi_) hi_ = th - 0.3f;
        if (-(tl - 0.3f) > lo_) lo_ = -(tl - 0.3f); }
#ifdef HOST_TEST
      { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_ROOMDBG")) printf("ROOMDBG   top %.2f -> zt %.1f (zf %.1f), sides %.2f..%.2f\n", top_, zt, zf, lo_, hi_); }
#endif

      { U32 tries; for (tries = 0; tries < 6u; tries++) { int out = 0; float zm = 0.5f * (zf + zt);
            Vec3 c0 = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.6f)), cl_vs(s, hi_ - 0.1f)), cl_vs(up, zm)), c1 = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, deep - 0.1f)), cl_vs(s, hi_ - 0.1f)), cl_vs(up, zm));
            if (room_ray(probe, c0, up, 0.1f, 400.f) < 0.f || room_ray(probe, c1, up, 0.1f, 400.f) < 0.f) { hi_ -= 0.5f; out = 1; }
            c0 = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.6f)), cl_vs(s, lo_ + 0.1f)), cl_vs(up, zm)); c1 = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, deep - 0.1f)), cl_vs(s, lo_ + 0.1f)), cl_vs(up, zm));
            if (room_ray(probe, c0, up, 0.1f, 400.f) < 0.f || room_ray(probe, c1, up, 0.1f, 400.f) < 0.f) { lo_ += 0.5f; out = 1; }
            if (!out) break; }
        if (tries == 6u) return 0; }
      if (hi_ - lo_ < 2.f || zt - zf < 2.2f) return 0; }
    if (probe) { Vec3 c[8]; U32 ci = 0;       
        if (room_known(g_hookT->entity, cl_vadd(cl_vadd(P, cl_vs(din, 0.8f)), cl_vs(up, 0.5f * (zf + zt))))) { g_roomDimsOk = 0; return 0; }
        g_roomDims[0] = deep; g_roomDims[1] = lo_; g_roomDims[2] = hi_; g_roomDims[3] = zf; g_roomDims[4] = zt; g_roomDimsOk = 1;
        for (a = 0; a < 2u; a++) for (k = 0; k < 2u; k++) { Vec3 q = cl_vadd(cl_vadd(P, cl_vs(din, a ? deep : 0.5f)), cl_vs(s, k ? hi_ : lo_)); c[ci] = cl_vadd(q, cl_vs(up, zf)); c[ci + 1u] = cl_vadd(q, cl_vs(up, zt)); ci += 2u; }
        room_note(g_hookT->entity, c, ci); }       
    nf = (U32)((zt - zf) / 3.4f) + 1u; if (nf > 12u) nf = 12u;
    if (m->nv + 24u + nf * 12u > limit || m->nt + 12u + nf * 6u > limit) return 0;
    F = cl_vadd(P, cl_vs(din, 0.5f)); B = cl_vadd(P, cl_vs(din, deep)); S0 = cl_vs(s, lo_); S1 = cl_vs(s, hi_);       
#define ROOM_QUAD(P0, P1, P2, P3, NRM, IN, RGB) do { Vec3 qq[4]; int rr[4]; U32 qk; qq[0] = (P0); qq[1] = (P1); qq[2] = (P2); qq[3] = (P3); \
        for (qk = 0; qk < 4u; qk++) { rr[qk] = cl_kit_vtx(m, qq[qk], (NRM), (RGB)); if (rr[qk] < 0) bad = 1; } \
        if (!bad && (cl_kit_tri(m, (U32)rr[0], (U32)rr[1], (U32)rr[2], (IN), aux) < 0 || cl_kit_tri(m, (U32)rr[0], (U32)rr[2], (U32)rr[3], (IN), aux) < 0)) bad = 1; } while (0)
     
    ins = cl_vadd(cl_vadd(B, cl_vs(din, 1.f)), cl_vs(s, 0.5f * (lo_ + hi_)));
    ROOM_QUAD(cl_vadd(cl_vadd(B, S0), cl_vs(up, zf)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zf)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zt)), n, ins, CL_RGB(92, 90, 86));
    ins = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.5f * deep)), cl_vs(s, lo_ - 1.f)), cl_vs(up, 0.5f * (zf + zt)));
    ROOM_QUAD(cl_vadd(cl_vadd(F, S0), cl_vs(up, zf)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zf)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zt)), cl_vadd(cl_vadd(F, S0), cl_vs(up, zt)), s, ins, CL_RGB(100, 98, 94));
    ins = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.5f * deep)), cl_vs(s, hi_ + 1.f)), cl_vs(up, 0.5f * (zf + zt)));
    ROOM_QUAD(cl_vadd(cl_vadd(F, S1), cl_vs(up, zf)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zf)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(F, S1), cl_vs(up, zt)), cl_vs(s, -1.f), ins, CL_RGB(100, 98, 94));
    ins = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.5f * deep)), cl_vs(s, 0.5f * (lo_ + hi_))), cl_vs(up, zt + 1.f));
    ROOM_QUAD(cl_vadd(cl_vadd(F, S0), cl_vs(up, zt)), cl_vadd(cl_vadd(F, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zt)), cl_vs(up, -1.f), ins, CL_RGB(80, 78, 74));
     
    for (k = 0; k < nf && !bad; k++) {
        float z0 = zf + 3.4f * (float)k, z1 = z0 + 0.25f;
        if (z1 > zt - 0.3f) break;
        ins = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.5f * deep)), cl_vs(s, 0.5f * (lo_ + hi_))), cl_vs(up, z0 - 1.f));
        ROOM_QUAD(cl_vadd(cl_vadd(F, S0), cl_vs(up, z1)), cl_vadd(cl_vadd(F, S1), cl_vs(up, z1)), cl_vadd(cl_vadd(B, S1), cl_vs(up, z1)), cl_vadd(cl_vadd(B, S0), cl_vs(up, z1)), up, ins, CL_RGB(122, 120, 114));
        ins = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, 0.5f * deep)), cl_vs(s, 0.5f * (lo_ + hi_))), cl_vs(up, z1 + 1.f));
        ROOM_QUAD(cl_vadd(cl_vadd(F, S0), cl_vs(up, z0)), cl_vadd(cl_vadd(F, S1), cl_vs(up, z0)), cl_vadd(cl_vadd(B, S1), cl_vs(up, z0)), cl_vadd(cl_vadd(B, S0), cl_vs(up, z0)), cl_vs(up, -1.f), ins, CL_RGB(80, 78, 74));
        ins = cl_vadd(cl_vadd(cl_vadd(P, cl_vs(din, -1.f)), cl_vs(s, 0.5f * (lo_ + hi_))), cl_vs(up, 0.5f * (z0 + z1)));
        ROOM_QUAD(cl_vadd(cl_vadd(F, S0), cl_vs(up, z0)), cl_vadd(cl_vadd(F, S1), cl_vs(up, z0)), cl_vadd(cl_vadd(F, S1), cl_vs(up, z1)), cl_vadd(cl_vadd(F, S0), cl_vs(up, z1)), n, ins, CL_RGB(60, 57, 54));
    }
#undef ROOM_QUAD
    return bad ? 0 : 1;
}
 
#define MAX_VOICES 4u
#define SND_BLOCK 2205u              
#define SND_AHEAD 3u                 
static Voice g_voice[MAX_VOICES];
static short g_sndBuf[SND_AHEAD + 1u][SND_BLOCK * 2u], g_sndTmp[SND_BLOCK * 2u];
static int g_sndState;               
static U32 g_sndNext, g_sndVoices;   
static float snd_master(void) {      
    U32 v = peek8(ADDR_SFX_VOLUME); return v <= 64u ? 0.4f * (float)v / 64.f : 0.4f;       
}
static void snd_tick(void) {
    U32 i, k, any = 0;
    for (i = 0; i < MAX_VOICES; i++) if (g_voice[i].on) any = 1;
    if (!any || g_sndState < 0) return;
    if (!g_sndState) { g_sndState = snd_dev_open(SND_RATE) ? 1 : -1; logline(g_sndState > 0 ? "[v4.4]   collapse noises: the sound card is open (22050 Hz stereo)" : "[v4.4]   collapse noises: NO sound card could be opened - collapses stay silent"); if (g_sndState < 0) return; }
    while (snd_dev_queued() < SND_AHEAD) {
        short* out = g_sndBuf[g_sndNext % (SND_AHEAD + 1u)]; float m = snd_master(); U32 most = 0; static float mix[SND_BLOCK * 2u];
        memset(out, 0, sizeof(g_sndBuf[0])); memset(mix, 0, sizeof(mix));
        for (i = 0; i < MAX_VOICES; i++) {
            U32 made; if (!g_voice[i].on) continue;
            made = snd_render(&g_voice[i], g_sndTmp, SND_BLOCK, m);
            for (k = 0; k < made * 2u; k++) mix[k] += (float)g_sndTmp[k] / 32768.f;
            if (made > most) most = made;
        }
        if (!most) break;
        for (k = 0; k < most * 2u; k++) { float x = mix[k]; if (!(x > -1e6f && x < 1e6f)) x = 0.f; x = x / (1.f + (x < 0.f ? -x : x)); out[k] = (short)(x * 26000.f); }       
        if (!snd_dev_write(out, SND_BLOCK * 4u)) break;       
        g_sndNext++;
    }
}
static void snd_stop_all(void) { memset(g_voice, 0, sizeof(g_voice)); if (g_sndState > 0) snd_dev_stop(); }
 
static int cam_where(Vec3* pos, Vec3* right) {
    U8 cm[0x40];
    if (!mem_read(ADDR_CAMERA_MATRIX, cm, sizeof(cm))) return 0;
    right->x = f32(cm); right->y = f32(cm + 4); right->z = f32(cm + 8); pos->x = f32(cm + 0x30); pos->y = f32(cm + 0x34); pos->z = f32(cm + 0x38);
    return position_ok(pos);
}
static void collapse_fx_start(const Anim* a, U32 now) {
    Vec3 cam, right; float dist = 60.f, side = 0.f, T1 = COLLAPSE_HOLD + gm_sqrt(2.f * (a->Dmax > 0.5f ? a->Dmax : 0.5f) / COLLAPSE_ACCEL); U32 i;
    haze_start(a, now, a->rnd ^ now);
    if (cam_where(&cam, &right)) {
        float dx = a->centre.x - cam.x, dy = a->centre.y - cam.y, dz = a->centre.z + 0.4f * a->height - cam.z, d = gm_sqrt(dx * dx + dy * dy + dz * dz);
        dist = d; if (d > 0.5f) side = (dx * right.x + dy * right.y + dz * right.z) / d;
    }
    { char m[120]; int p = cat(m, 0, 120, "[v4.4]   dust cloud, shaking; the noise from "); p = dec(m, p, 120, (U32)dist); cat(m, p, 120, dist > 250.f + 120.f * a->size ? " m away: too far to be heard" : " m away"); logline(m); }
    if (dist > 250.f + 120.f * a->size) return;       
    for (i = 0; i < MAX_VOICES && g_voice[i].on; i++) { }
    if (i == MAX_VOICES) i = (U32)(now % MAX_VOICES);       
    snd_voice_init(&g_voice[i], a->size, COLLAPSE_HOLD, T1, dist, side, a->rnd ^ (now * 2654435761u)); g_sndVoices++;
}
 
static void shake_tick(U32 now) {
    Vec3 cam, right; float best = 0.f; U32 i;
    if (!cam_where(&cam, &right)) return;
    for (i = 0; i < MAX_HAZE; i++) { Haze* h = &g_haze[i]; float ts, dx, dy, dz, d, s;
        if (!h->on || now < h->t0) continue;
        ts = (float)(now - h->t0) / 1000.f; if (ts > h->T1 + 3.f) continue;
        dx = h->c.x - cam.x; dy = h->c.y - cam.y; dz = h->c.z + 0.3f * h->H - cam.z; d = gm_sqrt(dx * dx + dy * dy + dz * dz) - 0.7f * h->R; if (d < 0.f) d = 0.f;
        s = shake_at(h->S, ts, h->T0, h->T1, d); if (s > best) best = s; }
    if (best > 0.02f) game_cam_shake_now(best);
}

#define LOD_N 24u
typedef struct { int ok; U32 nx, ny; Vec3 p[(LOD_N + 1u) * (LOD_N + 1u)]; U8 valid[(LOD_N + 1u) * (LOD_N + 1u)]; U8 rim[(LOD_N + 1u) * (LOD_N + 1u)]; } LodCap;
static LodCap g_lodCap;
static void lod_capture(const Target* t) {
    const U32 nx = cl_g.nx, ny = cl_g.ny; U32 step = 1, i, j, any = 0, i0 = nx, i1 = 0, j0 = ny, j1 = 0;
    g_lodCap.ok = 0;
    for (j = 0; j < ny; j++) for (i = 0; i < nx; i++) if (cl_hv[cl_ci(i, j)] & 6u) { any = 1; if (i < i0) i0 = i; if (i > i1) i1 = i; if (j < j0) j0 = j; if (j > j1) j1 = j; }
    if (!any) return;
    while ((i1 - i0 + 1u + step - 1u) / step > LOD_N || (j1 - j0 + 1u + step - 1u) / step > LOD_N) step++;
    g_lodCap.nx = (i1 - i0 + step) / step; g_lodCap.ny = (j1 - j0 + step) / step;
    for (j = 0; j <= g_lodCap.ny; j++) for (i = 0; i <= g_lodCap.nx; i++) {
        U32 k = j * (LOD_N + 1u) + i; int a, b, n = 0, out = 0; float z = 0.f; Vec3 l;
        for (b = (int)(j0 + j * step) - (int)step; b < (int)(j0 + j * step + step); b++) for (a = (int)(i0 + i * step) - (int)step; a < (int)(i0 + i * step + step); a++) {
            U32 c;
            if (a < 0 || b < 0 || a >= (int)nx || b >= (int)ny) { out = 1; continue; }
            c = cl_ci((U32)a, (U32)b);
            if (cl_hv[c] & 2u) { z += cl_hb[c] + cl_hh[c]; n++; } else if ((cl_hv[c] & 5u) == 5u) { z += cl_hb[c] + 0.3f; n++; } else out = 1;
        }
        g_lodCap.valid[k] = n > 0; g_lodCap.rim[k] = (U8)out;
        if (!n) continue;
        l.x = cl_g.lo.x + (float)(i0 + i * step) * cl_g.cell; l.y = cl_g.lo.y + (float)(j0 + j * step) * cl_g.cell; l.z = z / (float)n - (out ? 0.3f : 0.f);
        g_lodCap.p[k] = to_world(&t->frame, l);
    }
    g_lodCap.ok = 1;
}
static U32 count_placed(U32 model) {       
    U32 pool = peek32(ADDR_BUILDING_POOL), storage, flagsArr, cap, i, n = 0;
    if (!pool) return 0;
    storage = peek32(pool); flagsArr = peek32(pool + 4u); cap = peek32(pool + 8u);
    for (i = 0; storage && flagsArr && i < cap && i < 100000u; i++) if (!(peek8(flagsArr + i) & 0x80u) && peek16(storage + i * BUILDING_SIZE + 0x22u) == model) n++;
    return n;
}
 
static int lod_heap(U32 lod) {
    Target lt; GeoInfo gi; U8 atom[0x20]; U32 mi = 0, rock, rockIdx = 0xFFFFu, i, j, nMat, vi[(LOD_N + 1u) * (LOD_N + 1u)], made = 0; U16 aux; char m[200]; int p;
    if (!g_lodCap.ok) return 0;
    memset(&lt, 0, sizeof(lt));
    if (!entity_frame(lod, &lt.frame)) return 0;
    lt.entity = lod; lt.model = peek16(lod + 0x22u);
    if (lt.model < 1u || lt.model > 19999u || !mem_read(ADDR_MODEL_INFO_PTRS + lt.model * 4u, &mi, 4) || !mi) return 0;
    lt.modelInfo = mi; lt.atomic = peek32(lod + 0x18u);
    if (!lt.atomic || !mem_read(lt.atomic, atom, sizeof(atom)) || atom[0] != 1u || !(lt.geom = u32(atom + 0x18))) return 0;       
    if (count_placed(lt.model) != 1u) return 0;
    if (!read_render(lt.geom, &gi)) return 0;
    rock = gi.nSets >= 1u ? rock_material() : 0u;
    if (!rock) return 0;
    for (i = 0; i < gi.nMat; i++) { U32 mat = 0; if (mem_read(gi.pMat + i * 4u, &mat, 4) && mat == rock) rockIdx = i; }
    nMat = gi.nMat; aux = (U16)(rockIdx != 0xFFFFu ? rockIdx : nMat);
    { Undo* u = undo_find(lt.model); if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }
      if (u ? (!u->snap || u->curGeom != lt.geom) : g_nUndo < MAX_UNDO) snapshot_take(lt.geom, &gi); }
    g_rm.nv = 0; g_rm.nt = 0; cl_kitFrag = CL_V_STATIC;       
    for (j = 0; j <= g_lodCap.ny; j++) for (i = 0; i <= g_lodCap.nx; i++) {
        U32 k = j * (LOD_N + 1u) + i, h = cl_hash(i, j, 0x10Du); int r; U32 grey = 120u + (h & 31u);
        vi[k] = 0xFFFFFFFFu; if (!g_lodCap.valid[k]) continue;
        r = cl_kit_vtx(&g_rm, to_local(&lt.frame, g_lodCap.p[k]), cl_v3(0.f, 0.f, 1.f), CL_RGB(grey + 12u, grey + 6u, grey));
        if (r < 0) break; vi[k] = (U32)r;
    }
    for (j = 0; j < g_lodCap.ny; j++) for (i = 0; i < g_lodCap.nx; i++) {
        U32 a = vi[j * (LOD_N + 1u) + i], b = vi[j * (LOD_N + 1u) + i + 1u], c = vi[(j + 1u) * (LOD_N + 1u) + i + 1u], d = vi[(j + 1u) * (LOD_N + 1u) + i]; Vec3 below;
        if (a == 0xFFFFFFFFu || b == 0xFFFFFFFFu || c == 0xFFFFFFFFu || d == 0xFFFFFFFFu) continue;
        below = g_rm.pos[a]; below.z -= 50.f;
        if (cl_kit_tri(&g_rm, a, b, c, below, aux) < 0 || cl_kit_tri(&g_rm, a, c, d, below, aux) < 0) break;
        made += 2u;
         
        { static const int e4[4][4] = { { 0, 0, 1, 0 }, { 1, 0, 1, 1 }, { 1, 1, 0, 1 }, { 0, 1, 0, 0 } }, nb4[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } }; U32 e;
          for (e = 0; e < 4u; e++) {
              int ni = (int)i + nb4[e][0], nj = (int)j + nb4[e][1]; U32 p0, p1, q0, q1; Vec3 lo0, lo1, ctr;
              if (ni >= 0 && nj >= 0 && ni < (int)g_lodCap.nx && nj < (int)g_lodCap.ny) {
                  U32 x0 = (U32)nj * (LOD_N + 1u) + (U32)ni;
                  if (vi[x0] != 0xFFFFFFFFu && vi[x0 + 1u] != 0xFFFFFFFFu && vi[x0 + LOD_N + 1u] != 0xFFFFFFFFu && vi[x0 + LOD_N + 2u] != 0xFFFFFFFFu) continue; }
              p0 = vi[(j + (U32)e4[e][1]) * (LOD_N + 1u) + i + (U32)e4[e][0]]; p1 = vi[(j + (U32)e4[e][3]) * (LOD_N + 1u) + i + (U32)e4[e][2]];
              lo0 = g_rm.pos[p0]; lo0.z -= 3.f; lo1 = g_rm.pos[p1]; lo1.z -= 3.f;
              { int r0 = cl_kit_vtx(&g_rm, lo0, cl_v3(0.f, 0.f, 1.f), CL_RGB(110, 105, 98)), r1 = r0 < 0 ? -1 : cl_kit_vtx(&g_rm, lo1, cl_v3(0.f, 0.f, 1.f), CL_RGB(110, 105, 98)); if (r1 < 0) break; q0 = (U32)r0; q1 = (U32)r1; }
              ctr = cl_vs(cl_vadd(cl_vadd(g_rm.pos[a], g_rm.pos[b]), cl_vadd(g_rm.pos[c], g_rm.pos[d])), 0.25f); ctr.z -= 1.5f;
              if (cl_kit_tri(&g_rm, p0, p1, q1, ctr, aux) < 0 || cl_kit_tri(&g_rm, p0, q1, q0, ctr, aux) < 0) break;
              made += 2u;
          } }
    }
    if (made < 2u || write_geometry(&lt, &gi, nMat, rockIdx == 0xFFFFu ? rock : 0u, 0) <= 0) { if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; } return 0; }
    p = cat(m, 0, 200, "[v4.4]   its far-away stand-in (model "); p = dec(m, p, 200, lt.model); p = cat(m, p, 200, ") now shows the heap ("); p = dec(m, p, 200, g_rm.nt); cat(m, p, 200, " triangles)"); logline(m);
    return 1;
}
static void anim_free(void) { if (g_anim.block) game_free(g_anim.block); g_anim.block = 0; g_anim.phase = 0; }

static void heap_dress(const Target* t, const GeoInfo* gi, U32 seed) {
    float M[8], tint[3] = { 1.f, 0.97f, 0.92f }; Vec3 up = { 0.f, 0.f, 1.f }; U32 v, a = 0; U8 *pre = 0, *night = 0, *day = 0;
    if (gi->pPre) pre = g_rm.ba[a++];
    if (gi->pNight) night = g_rm.ba[a++];
    if (gi->pDay) day = g_rm.ba[a++];
    if (pre) {       
        float s[3] = { 0.f, 0.f, 0.f }, n = 0.f, mx;
        for (v = 0; v < cl_heapV0; v++) if (cl_vfrag[v] < CL_MAX_FRAG) { s[0] += pre[v * 4]; s[1] += pre[v * 4 + 1]; s[2] += pre[v * 4 + 2]; n += 1.f; }
        if (n > 8.f) { mx = s[0] > s[1] ? (s[0] > s[2] ? s[0] : s[2]) : (s[1] > s[2] ? s[1] : s[2]); if (mx > 1.f) { tint[0] = 0.82f + 0.18f * s[0] / mx; tint[1] = 0.82f + 0.18f * s[1] / mx; tint[2] = 0.82f + 0.18f * s[2] / mx; } }       
    }
    rock_mapping(&t->frame, up, M);
    for (v = cl_heapV0; v < cl_heapV1; v++) {
        Vec3 p = g_rPos[v]; U32 h = cl_hash(v, seed, 0x4D2u), c = 104u + (h & 47u), k;
        for (k = 0; k < gi->nSets; k++) { float* uv = (k ? g_rUv1 : g_rUv0) + v * 2u; uv[0] = M[0] * p.x + M[1] * p.y + M[3]; uv[1] = M[4] * p.x + M[5] * p.y + M[7] + p.z / ROCK_TILE_M; }       
        if (gi->pNormals) { g_rNrm[v * 3] = 0.f; g_rNrm[v * 3 + 1] = 0.f; g_rNrm[v * 3 + 2] = 1.f; }
        if (pre) { pre[v * 4] = (U8)((float)c * tint[0]); pre[v * 4 + 1] = (U8)((float)c * tint[1]); pre[v * 4 + 2] = (U8)((float)c * tint[2]); pre[v * 4 + 3] = 255; }
        if (day) { day[v * 4] = (U8)((float)c * tint[0]); day[v * 4 + 1] = (U8)((float)c * tint[1]); day[v * 4 + 2] = (U8)((float)c * tint[2]); day[v * 4 + 3] = 255; }
        if (night) { night[v * 4] = (U8)(c / 3u); night[v * 4 + 1] = (U8)(c / 3u); night[v * 4 + 2] = (U8)(c / 3u + 6u); night[v * 4 + 3] = 255; }
    }
}
static int anim_load(const GeoInfo* gi) {       
    GeoInfo g2 = *gi; U32 off, nv, nMat = snapshot_load(g_anim.block, &g2);
    if (!nMat) return 0;
    nv = g_rm.nv; off = g_anim.block + snap_size(nv, g_rm.nt, snap_bits(gi));
    if (g_anim.nFrag > CL_MAX_FRAG) return 0;
    cl_nFrag = g_anim.nFrag;
    return mem_read(off, cl_vfrag, nv * 2u) && mem_read(off + nv * 2u, cl_vfin, nv * 4u) && (!cl_nFrag || mem_read(off + nv * 6u, cl_frag, cl_nFrag * sizeof(ClFrag)));
}
static void fall_mask(const U8* mask) { U32 l; memset(cl_fall, 0, sizeof(cl_fall)); for (l = 2; l < 256u; l++) if (mask[l >> 3] & (1u << (l & 7u))) cl_fall[l] = 1; }

static float part_gap(U32 ent, Vec3 at);
static int g_overAbove;       
static int cl_over_falling2(Vec3 pl, float minUp) {
    int ci, cj, ck, di, dj; U32 k;
    if (!cl_cell_of(pl, &ci, &cj, &ck)) {       
        float fx = (pl.x - cl_g.lo.x) / cl_g.cell, fy = (pl.y - cl_g.lo.y) / cl_g.cell, top = cl_g.lo.z + (float)cl_g.nz * cl_g.cell;
        if (!g_overAbove || fx < 0.f || fy < 0.f || fx >= (float)cl_g.nx || fy >= (float)cl_g.ny || pl.z < top || pl.z > top + 4.f) return 0;
        ci = (int)fx; cj = (int)fy; }
    if (!cl_fbOk) cl_fall_box();
    for (dj = -1; dj <= 1; dj++) for (di = -1; di <= 1; di++) {
        int a = ci + di, b = cj + dj; U32 c; float gz;
        if ((di && dj) || a < 0 || b < 0 || a >= (int)cl_g.nx || b >= (int)cl_g.ny) continue;
        c = cl_ci((U32)a, (U32)b); gz = cl_gz[c] > cl_fbFoot + 12.f && !(cl_cf[c] & 8u) ? cl_fbFoot : cl_gz[c];       
        if (!(cl_cf[c] & 1u) || pl.z < gz + minUp) continue;
        if (cl_allFall) return 1;
        for (k = 0; k < cl_g.nz; k++) { U32 l = cl_lab[cl_vi((U32)a, (U32)b, k)]; if (l >= 2u && cl_fall[l]) return 1; }
    }
    return 0;
}
static int cl_over_falling(Vec3 pl) { return cl_over_falling2(pl, 1.5f); }

static U32 deco_strip(const Target* tb, U32 ent) {
    Target ta; GeoInfo gi; U32 t, n, gone = 0, mi = 0; Undo* u; U8 atom[0x20];
    memset(&ta, 0, sizeof(ta));
    if (!entity_frame(ent, &ta.frame)) return 0;
    ta.entity = ent; ta.model = peek16(ent + 0x22u); ta.atomic = peek32(ent + 0x18u);
    if (!ta.atomic || !mem_read(ta.atomic, atom, sizeof(atom)) || atom[0] != 1u || !(ta.geom = u32(atom + 0x18))) return 0;
    if (!mem_read(ADDR_MODEL_INFO_PTRS + ta.model * 4u, &mi, 4) || !mi) return 0;
    ta.modelInfo = mi;
    if (!read_render(ta.geom, &gi) || g_rm.nt < 2u) return 0;
    for (t = 0; t < g_rm.nt; t++) {
        Vec3 a = g_rPos[g_rTri[t * 3]], b = g_rPos[g_rTri[t * 3 + 1]], c = g_rPos[g_rTri[t * 3 + 2]], cen;
        cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
        g_rFlag[t] = (U8)cl_over_falling(to_local(&tb->frame, to_world(&ta.frame, cen)));
        gone += g_rFlag[t];
    }
    if (!gone || gone == g_rm.nt) return gone == g_rm.nt ? 0xFFFFFFFFu : 0u;       
    u = undo_find(ta.model);
    if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }
    if (u ? (!u->snap || u->curGeom != ta.geom) : g_nUndo < MAX_UNDO) snapshot_take(ta.geom, &gi);
    if (!g_pendSnap && !(u && u->snap && u->curGeom == ta.geom)) return 0;       
    for (t = 0, n = 0; t < g_rm.nt; t++) {
        if (g_rFlag[t]) continue;
        if (n != t) { g_rTri[n * 3] = g_rTri[t * 3]; g_rTri[n * 3 + 1] = g_rTri[t * 3 + 1]; g_rTri[n * 3 + 2] = g_rTri[t * 3 + 2]; g_rAux[n] = g_rAux[t]; }
        n++;
    }
    g_rm.nt = n; memset(g_rFlag, 0, n); gm_compact(&g_rm);
    if (write_geometry(&ta, &gi, gi.nMat, 0u, 0) < 0) { if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; } return 0; }
    return gone;
}
static int g_strikeFoot; static float g_strikeFootZ, g_strikeFallArea;       
static int strike_add(U32 ent, Vec3 at, float area, int part);
#ifdef HOST_TEST
static U32 g_carryDebug;
#endif
static void carried_hide(const Target* t) {
    U32 pool = peek32(ADDR_BUILDING_POOL), storage, flagsArr, cap, i, done = 0, part = 0; U8 cmT[0x30]; Vec3 cT; float rT, fallArea; const char* why = g_why;
    if (!pool || !mem_read(t->colModel, cmT, sizeof(cmT))) return;
    g_overAbove = 1;
    { U32 c, k2; fallArea = 0.f; for (c = 0; c < cl_g.nx * cl_g.ny; c++) for (k2 = 0; k2 < cl_g.nz; k2++) { U32 l = cl_lab[cl_vi(c % cl_g.nx, c / cl_g.nx, k2)]; if (l >= 2u && cl_fall[l]) { fallArea += cl_g.cell * cl_g.cell; break; } } }
    cT.x = f32(cmT + 0x18); cT.y = f32(cmT + 0x1C); cT.z = f32(cmT + 0x20); rT = f32(cmT + 0x24); cT = to_world(&t->frame, cT);
    storage = peek32(pool); flagsArr = peek32(pool + 4u); cap = peek32(pool + 8u);
    for (i = 0; storage && flagsArr && i < cap && i < 100000u && g_nHidden < MAX_HIDDEN; i++) {
        U32 ent = storage + i * BUILDING_SIZE, fl = 0, model, mi = 0, cmp = 0, a, b, n = 0, nUp = 0; U8 cm[0x28]; Frame fr; Vec3 lo, hi; float dx, dy; int deco;
        if ((peek8(flagsArr + i) & 0x80u) || ent == t->entity || !mem_read(ent + 0x1Cu, &fl, 4) || ent_gone(ent)) continue;       
        if (!entity_frame(ent, &fr)) continue;
        dx = fr.pos.x - cT.x; dy = fr.pos.y - cT.y;
        if (dx * dx + dy * dy > (rT + 150.f) * (rT + 150.f)) continue;
        model = peek16(ent + 0x22u);
        if (model < 1u || model > 19999u || model == t->model || !mem_read(ADDR_MODEL_INFO_PTRS + model * 4u, &mi, 4) || !mi || !mem_read(mi + 0x14u, &cmp, 4) || !cmp || !mem_read(cmp, cm, sizeof(cm))) continue;
        lo.x = f32(cm); lo.y = f32(cm + 4); lo.z = f32(cm + 8); hi.x = f32(cm + 0xC); hi.y = f32(cm + 0x10); hi.z = f32(cm + 0x14);
        if (!(hi.x >= lo.x && hi.y >= lo.y && hi.z >= lo.z) || hi.x - lo.x > 400.f || hi.y - lo.y > 400.f) continue;
        for (b = 0; b < 5u; b++) for (a = 0; a < 5u; a++) {
            Vec3 pl; pl.x = lo.x + (hi.x - lo.x) * (0.1f + 0.2f * (float)a); pl.y = lo.y + (hi.y - lo.y) * (0.1f + 0.2f * (float)b); pl.z = 0.5f * (lo.z + hi.z);
            if (cl_over_falling(to_local(&t->frame, to_world(&fr, pl)))) n++;
            pl.z = lo.z; if (cl_over_falling2(to_local(&t->frame, to_world(&fr, pl)), 1.f)) nUp++;
        }

#ifdef HOST_TEST
        if (g_carryDebug == model) { extern int printf(const char*, ...); printf("CARRY model %u on %u: n %u nUp %u, box z %.1f..%.1f, size %.0f x %.0f\n", model, t->model, n, nUp, lo.z + fr.pos.z, hi.z + fr.pos.z, hi.x - lo.x, hi.y - lo.y); }
#endif
        { U32 cd = peek32(cmp + 0x2Cu); deco = !cd || (peek16(cd) == 0u && peek16(cd + 2u) == 0u && peek16(cd + 4u) == 0u); }

        if (!deco && (fl & 1u) && !peek8(ent + 0x34u) && (hi.x - lo.x) * (hi.y - lo.y) >= 150.f && nUp < 10u && n < 15u) {
            Vec3 hitAt; int got = 0;
            for (b = 0; b < 5u && !got; b++) for (a = 0; a < 5u; a++) {
                Vec3 q, ql; int ci2, cj2, ck2; q.x = lo.x + (hi.x - lo.x) * (0.1f + 0.2f * (float)a); q.y = lo.y + (hi.y - lo.y) * (0.1f + 0.2f * (float)b); q.z = 0.5f * (lo.z + hi.z);
                ql = to_local(&t->frame, to_world(&fr, q)); ql.z = cl_g.lo.z + 0.5f * cl_g.cell;
                if (cl_cell_of(ql, &ci2, &cj2, &ck2)) { U32 kk; for (kk = 0; kk < cl_g.nz; kk++) { U32 l = cl_lab[cl_vi((U32)ci2, (U32)cj2, kk)]; if (l >= 2u && cl_fall[l]) { got = 1; hitAt = to_world(&fr, q); break; } } }
                if (got) break;
            }
#ifdef HOST_TEST
            if (g_carryDebug == model) { extern int printf(const char*, ...); printf("CARRY-5 model %u on %u: over it %d\n", model, t->model, got); }
#endif
            if (got) { Vec3 lw = to_world(&fr, lo), fw; if (!cl_fbOk) cl_fall_box(); fw = to_world(&t->frame, cl_v3(0.f, 0.f, cl_fbFoot < 1e29f ? cl_fbFoot : cl_g.lo.z));
                g_strikeFoot = lw.z < fw.z + 6.f;       
                strike_add(ent, hitAt, 1e9f, 5); g_strikeFoot = 0; }
        }

        if (n < 15u && nUp < 10u && hi.x - lo.x < 40.f && hi.y - lo.y < 40.f && cl_over_falling2(to_local(&t->frame, to_world(&fr, cl_v3(0.5f * (lo.x + hi.x), 0.5f * (lo.y + hi.y), lo.z))), 0.f)) {       
            U32 on = 0, any = 0;
            for (b = 0; b < 3u; b++) for (a = 0; a < 3u; a++) {
                Vec3 q, w, to; U8 point[0x2c]; U32 obj = 0;
                q.x = lo.x + (hi.x - lo.x) * (0.2f + 0.3f * (float)a); q.y = lo.y + (hi.y - lo.y) * (0.2f + 0.3f * (float)b); q.z = lo.z + 0.4f;
                w = to_world(&fr, q); to = w; to.z -= 3.4f; memset(point, 0, sizeof(point));
                if (los_without(ent, &w, &to, point, &obj)) { any++; if (obj == t->entity && cl_over_falling2(to_local(&t->frame, w), 0.f)) on++; }
            }
#ifdef HOST_TEST
            if (g_carryDebug == model) { extern int printf(const char*, ...); printf("CARRY-LOS model %u on %u: %u of %u lines meet it\n", model, t->model, on, any); }
#endif
            if (any && on * 2u > any) { if (deco || !(fl & 1u) || (hi.x - lo.x) * (hi.y - lo.y) < 150.f || hi.z - lo.z < 6.f) n = 25u; else nUp = 10u; }
        }
        if (!deco && nUp >= 10u && (hi.x - lo.x) * (hi.y - lo.y) > 20000.f && (hi.x - lo.x) * (hi.y - lo.y) > 4.f * fallArea) nUp = 0u;       
        if (!deco && nUp >= 10u && (fl & 1u) && !peek8(ent + 0x34u) && (hi.x - lo.x) * (hi.y - lo.y) >= 150.f && hi.z - lo.z >= 6.f) {       
            Vec3 pl; pl.x = 0.5f * (lo.x + hi.x); pl.y = 0.5f * (lo.y + hi.y); pl.z = lo.z;
            for (b = 0; b < 5u; b++) for (a = 0; a < 5u; a++) {
                Vec3 q; q.x = lo.x + (hi.x - lo.x) * (0.1f + 0.2f * (float)a); q.y = lo.y + (hi.y - lo.y) * (0.1f + 0.2f * (float)b); q.z = lo.z;
                if (cl_over_falling2(to_local(&t->frame, to_world(&fr, q)), 1.f)) { pl = q; a = b = 5u; }
            }
            if (g_anim.gen < MAX_GEN && strike_add(ent, to_world(&fr, pl), 1e9f, 3)) {
            if (part++ < 6u) { char m[200]; int p = cat(m, 0, 200, "[v4.4]   model="); p = dec(m, p, 200, model); p = cat(m, p, 200, " stands on it ("); p = dec(m, p, 200, nUp); cat(m, p, 200, " of 25 places under it): it has nothing to stand on any more and comes down after it"); logline(m); }
            continue; }
            n = 25u;       
        }

        if (!deco && nUp >= 15u && n < 15u) n = 15u;

        if (!deco && n >= 15u && nUp < 15u) {
            if (part++ < 4u) { char m[160]; int p = cat(m, 0, 160, "[v4.4]   model="); p = dec(m, p, 160, model); cat(m, p, 160, " lies round it on the ground: it stays"); logline(m); }
            continue;
        }
        if (deco && n < 1u) {       
            for (b = 0; b < 9u && !n; b++) for (a = 0; a < 9u; a++) { Vec3 q, ql; int ci2, cj2, ck2; q.x = lo.x + (hi.x - lo.x) * (0.05f + 0.1125f * (float)a); q.y = lo.y + (hi.y - lo.y) * (0.05f + 0.1125f * (float)b); q.z = 0.5f * (lo.z + hi.z);
                ql = to_local(&t->frame, to_world(&fr, q)); ql.z = cl_g.lo.z + 0.5f * cl_g.cell;
                if (cl_cell_of(ql, &ci2, &cj2, &ck2)) { U32 kk; for (kk = 0; kk < cl_g.nz; kk++) { U32 l = cl_lab[cl_vi((U32)ci2, (U32)cj2, kk)]; if (l >= 2u && cl_fall[l]) { n = 1u; break; } } }
                if (n) break; }
        }
        if (deco && nUp >= 15u) n = 25u;       
        if (deco && n >= 1u && n < 20u && count_instances(model) == 1u) {       
            U32 g = deco_strip(t, ent);
            if (g && g != 0xFFFFFFFFu) { if (part++ < 6u) { char m[200]; int p = cat(m, 0, 200, "[v4.4]   model="); p = dec(m, p, 200, model); p = cat(m, p, 200, " (decoration) hangs on it in part: that part of it goes with it ("); p = dec(m, p, 200, g); cat(m, p, 200, " triangles)"); logline(m); } continue; }
            if (g == 0xFFFFFFFFu) n = 25u;
        }
        if (n < (deco ? 8u : 15u)) {
            if (deco && n >= 3u && part++ < 4u) { char m[160]; int p = cat(m, 0, 160, "[v4.4]   model="); p = dec(m, p, 160, model); p = cat(m, p, 160, " (decoration) lies over it only in part ("); p = dec(m, p, 160, n); cat(m, p, 160, " of 25): it stays"); logline(m); }
            continue;
        }
        hide_entity2(ent, 1);
        if (done++ < 6u) { char m[160]; int p = cat(m, 0, 160, "[v4.4]   model="); p = dec(m, p, 160, model); cat(m, p, 160, deco ? " hung on it (decoration, lights): it goes with it" : " stood on it (or hung on it): it goes with it"); logline(m); }
    }
    if (done > 6u) { char m[120]; int p = cat(m, 0, 120, "[v4.4]   ... and "); p = dec(m, p, 120, done - 6u); cat(m, p, 120, " more objects that stood on it"); logline(m); }
    g_overAbove = 0; g_why = why;
}

static int bytes_eq(const U8* a, const U8* b, U32 n) { while (n--) if (*a++ != *b++) return 0; return 1; }
#define MAX_OCC_OFF 256u
#define MAX_OCC_PART 256u
#define MAX_OCC 1000u
typedef struct { U32 idx; U8 was[12]; } OccOff;
typedef struct { U16 idx, seen; } OccPart;       
static OccOff g_occOff[MAX_OCC_OFF]; static U32 g_nOccOff;
static OccPart g_occPart[MAX_OCC_PART]; static U32 g_nOccPart;
static U8 g_occAll[MAX_OCC][12]; static U8 g_occAllSaved[MAX_OCC]; static int g_occAllOff;       
#ifdef HOST_TEST
static int g_occDebug;
#endif
static void occ_switch_off(U8* off, const U8* o) { memcpy(off, o, 12); off[4] = 0x00; off[5] = 0x83; memset(off + 6, 0, 6); }       
static int occ_is_off(const U8* o) { return o[4] == 0x00 && o[5] == 0x83 && !(o[6] | o[7] | o[8] | o[9] | o[10] | o[11]); }
static void occluders_off(const Target* t) {
    U32 n = peek32(ADDR_NUM_OCCLUDERS), i, done = 0, q; const char* why = g_why;
    for (i = 0; i < n && i < MAX_OCC && g_nOccOff < MAX_OCC_OFF; i++) {
        U8 o[OCCLUDER_SIZE], off[12]; float cx, cy, cz, len, wid, hgt, sn, cs; U32 a, b, over = 0, bits = 0; OccPart* part = 0;
        if (!mem_read(ADDR_OCCLUDERS + i * OCCLUDER_SIZE, o, sizeof(o))) break;
        if (g_occAllOff && g_occAllSaved[i]) memcpy(o, g_occAll[i], 12);       
        if (!(o[6] | o[7] | o[8] | o[9] | o[10] | o[11])) continue;       
        cx = 0.25f * (float)(S16)(o[0] | (o[1] << 8)); cy = 0.25f * (float)(S16)(o[2] | (o[3] << 8)); cz = 0.25f * (float)(S16)(o[4] | (o[5] << 8));
        len = 0.25f * (float)(S16)(o[6] | (o[7] << 8)); wid = 0.25f * (float)(S16)(o[8] | (o[9] << 8)); hgt = 0.25f * (float)(S16)(o[10] | (o[11] << 8));       
        sincos_f((float)(signed char)o[12] * (6.2831853f / 256.f), &sn, &cs);
        for (b = 0; b < 3u; b++) for (a = 0; a < 3u; a++) {
            float ox = 0.3f * wid * ((float)a - 1.f), oy = 0.3f * len * ((float)b - 1.f); Vec3 w;
            w.x = cx + ox * cs - oy * sn; w.y = cy + ox * sn + oy * cs; w.z = cz + 0.5f * hgt;       
            if (cl_over_falling2(to_local(&t->frame, w), 0.5f)) bits |= 1u << (b * 3u + a);
        }

        { Vec3 cw = to_world(&t->frame, cl_centre); float dx = cw.x - cx, dy = cw.y - cy, lx = dx * cs + dy * sn, ly = -dx * sn + dy * cs;
          if (lx > -0.5f * wid - 1.f && lx < 0.5f * wid + 1.f && ly > -0.5f * len - 1.f && ly < 0.5f * len + 1.f && cw.z < cz + 0.5f * hgt + 2.f && cw.z > cz - 0.5f * hgt - 40.f && cl_heapArea > 0.15f * wid * len) bits |= 0x1FFu; }       
        if (!bits) continue;
        for (q = 0; q < g_nOccPart; q++) if (g_occPart[q].idx == i) { part = &g_occPart[q]; break; }
        if (part) bits |= part->seen;
        for (q = 0; q < 9u; q++) over += (bits >> q) & 1u;
#ifdef HOST_TEST
        if (g_occDebug) { char m[200]; int p = cat(m, 0, 200, "      occluder "); p = dec(m, p, 200, i); p = cat(m, p, 200, " at "); p = number_f(m, p, 200, cx); p = cat(m, p, 200, ", "); p = number_f(m, p, 200, cy); p = cat(m, p, 200, ", "); p = number_f(m, p, 200, cz);
            p = cat(m, p, 200, " size "); p = number_f(m, p, 200, wid); p = cat(m, p, 200, " x "); p = number_f(m, p, 200, len); p = cat(m, p, 200, ": over what has come down at "); p = dec(m, p, 200, over); cat(m, p, 200, " of 9 places"); logline(m); }
#endif
        if (over < 3u) {       
            if (!part && g_nOccPart < MAX_OCC_PART) { part = &g_occPart[g_nOccPart++]; part->idx = (U16)i; part->seen = 0; }
            if (part) part->seen = (U16)bits;
            continue;
        }
        g_occOff[g_nOccOff].idx = i; memcpy(g_occOff[g_nOccOff].was, o, 12);
        if (g_occAllOff && g_occAllSaved[i]) { g_occAllSaved[i] = 0; g_nOccOff++; done++; continue; }       
        occ_switch_off(off, o);
        if (mem_write(ADDR_OCCLUDERS + i * OCCLUDER_SIZE, off, 12)) { g_nOccOff++; done++; }
    }
    if (done) { char m[160]; int p = cat(m, 0, 160, "[v4.4]   "); p = dec(m, p, 160, done); cat(m, p, 160, done == 1u ? " view-blocking box of the game stood in it: switched off (what lies behind is drawn again)" : " view-blocking boxes of the game stood in it: switched off (what lies behind is drawn again)"); logline(m); }
    g_why = why;
}
static U32 occluders_restore(void) {
    U32 i, n = 0;
    for (i = 0; i < g_nOccOff; i++) {
        U8 o[12]; OccOff* k = &g_occOff[i];
        if (k->idx >= MAX_OCC || !mem_read(ADDR_OCCLUDERS + k->idx * OCCLUDER_SIZE, o, 12)) continue;
        if (!bytes_eq(o, k->was, 4) || !occ_is_off(o)) continue;       
        if (g_occAllOff) { memcpy(g_occAll[k->idx], k->was, 12); g_occAllSaved[k->idx] = 1; n++; continue; }       
        if (mem_write(ADDR_OCCLUDERS + k->idx * OCCLUDER_SIZE, k->was, 12)) n++;
    }
    g_nOccOff = 0; g_nOccPart = 0;
    return n;
}
 
static void occlusion_all(int off) {
    U32 n = peek32(ADDR_NUM_OCCLUDERS), i, done = 0; char m[200]; int p;
    if (n > MAX_OCC) n = MAX_OCC;
    if (off) {
        memset(g_occAllSaved, 0, sizeof(g_occAllSaved));
        for (i = 0; i < n; i++) {
            U8 o[12], w[12];
            if (!mem_read(ADDR_OCCLUDERS + i * OCCLUDER_SIZE, o, 12) || !(o[6] | o[7] | o[8] | o[9] | o[10] | o[11])) continue;
            memcpy(g_occAll[i], o, 12); occ_switch_off(w, o);
            if (mem_write(ADDR_OCCLUDERS + i * OCCLUDER_SIZE, w, 12)) { g_occAllSaved[i] = 1; done++; }
        }
        g_occAllOff = 1;
        p = cat(m, 0, 200, "[v4.4] F10: the game's view-blocking boxes are OFF, all "); p = dec(m, p, 200, done); cat(m, p, 200, " of them (everything in sight is drawn; F10 again switches them back on)."); logline(m);
    } else {
        for (i = 0; i < MAX_OCC; i++) {
            U8 o[12];
            if (!g_occAllSaved[i]) continue;
            g_occAllSaved[i] = 0;
            if (i >= n || !mem_read(ADDR_OCCLUDERS + i * OCCLUDER_SIZE, o, 12) || !bytes_eq(o, g_occAll[i], 4) || !occ_is_off(o)) continue;
            if (mem_write(ADDR_OCCLUDERS + i * OCCLUDER_SIZE, g_occAll[i], 12)) done++;
        }
        g_occAllOff = 0;
        p = cat(m, 0, 200, "[v4.4] F10: the game's view-blocking boxes are ON again ("); p = dec(m, p, 200, done); cat(m, p, 200, " switched back)."); logline(m);
    }
}

#define MAX_LIGHT_OFF 192u
typedef struct { U32 model, at; U8 was[0x30]; } LightOff;
static LightOff g_lightOff[MAX_LIGHT_OFF]; static U32 g_nLightOff;
static U32 model_fx_block(U32 model, U32* count) {
    U32 mi = 0, atomic, geom, off2 = 0, blk = 0, n = 0;
    *count = 0;
    if (!mem_read(ADDR_MODEL_INFO_PTRS + model * 4u, &mi, 4) || !mi) return 0;
    atomic = peek32(mi + 0x1Cu); if (!atomic || peek8(atomic) != 1u) return 0;
    geom = peek32(atomic + 0x18u); if (!geom) return 0;
    if (!mem_read(ADDR_2DFX_OFFSET, &off2, 4) || off2 < 0x60u || off2 >= 0x400u || !mem_read(geom + off2, &blk, 4) || !blk || !mem_read(blk, &n, 4) || n < 1u || n > 256u) return 0;
    *count = n; return blk;
}
static void lights_off(const Target* t) {
    U32 n = 0, blk = model_fx_block(t->model, &n), i, done = 0; const char* why = g_why;
    for (i = 0; blk && i < n && g_nLightOff < MAX_LIGHT_OFF; i++) {
        U8 e[0x40]; U32 at = blk + 4u + i * 0x40u; Vec3 pl; LightOff* k;
        if (!mem_read(at, e, sizeof(e))) break;
        if (u32(e + 0xC) != 0u) continue;       
        pl.x = f32(e); pl.y = f32(e + 4); pl.z = f32(e + 8);
        if (!cl_over_falling(pl)) continue;
        k = &g_lightOff[g_nLightOff]; k->model = t->model; k->at = at; memcpy(k->was, e + 0x10, 0x30);
         
        putf(e + 0x14, 0.f); putf(e + 0x18, 0.f); putf(e + 0x1C, 0.f); putf(e + 0x20, 0.f); put16(e + 0x24, 0x0008u); e[0x26] = 0;
        if (mem_write(at + 0x10u, e + 0x10, 0x18)) { g_nLightOff++; done++; }
    }
    if (done) { char m[120]; int p = cat(m, 0, 120, "[v4.4]   "); p = dec(m, p, 120, done); cat(m, p, 120, done == 1u ? " light of the model sat on it: put out" : " lights of the model sat on it: put out"); logline(m); }
    g_why = why;
}
static U32 lights_restore(void) {
    U32 i, n = 0;
    for (i = 0; i < g_nLightOff; i++) {
        LightOff* k = &g_lightOff[i]; U32 cnt = 0, blk = model_fx_block(k->model, &cnt); U8 e[0x28];
         
        if (!blk || k->at < blk + 4u || k->at >= blk + 4u + cnt * 0x40u || ((k->at - blk - 4u) & 0x3Fu) || !mem_read(k->at, e, sizeof(e))) continue;
        if (u32(e + 0xC) != 0u || peek16(k->at + 0x24u) != 0x0008u || f32(e + 0x14) != 0.f || f32(e + 0x1C) != 0.f || !bytes_eq(e + 0x10, k->was, 4)) continue;
        if (mem_write(k->at + 0x10u, k->was, 0x18)) n++;
    }
    g_nLightOff = 0;
    return n;
}

static float lean_reach(float x, float y, float dx, float dy) {
    float st, edge = 0.f; U32 k;
    for (st = 0.f; st < 400.f; st += 0.5f * cl_g.cell) {
        Vec3 q; int ci, cj, ck; q.x = x + dx * st; q.y = y + dy * st; q.z = cl_g.lo.z + 0.5f * cl_g.cell;
        if (!cl_cell_of(q, &ci, &cj, &ck)) break;
        for (k = 0; k < cl_g.nz; k++) { U32 l = cl_lab[cl_vi((U32)ci, (U32)cj, k)]; if (l >= 2u && cl_fall[l]) { edge = st; break; } }
    }
    return edge;
}
static int strike_add(U32 ent, Vec3 at, float area, int part) {       
    U32 i;
    if (!ent) return 1;
    for (i = 0; i < g_anim.nStrike; i++) if (g_anim.strikeEnt[i] == ent) { if (part == 5) return 1; if (g_anim.strikePart[i] == 5u || part > (int)g_anim.strikePart[i]) { g_anim.strikePart[i] = (U8)part; if (part == 1 && g_anim.strikeGap[i] < 0.f) g_anim.strikeGap[i] = part_gap(ent, at); } return 1; }       
    if (g_anim.nStrike == MAX_STRIKES) return 0;
    g_anim.strikeEnt[g_anim.nStrike] = ent; g_anim.strikeAt[g_anim.nStrike] = at; g_anim.strikeArea[g_anim.nStrike] = area; g_anim.strikePart[g_anim.nStrike] = (U8)part;
    g_anim.strikeGap[g_anim.nStrike] = (part == 1 || part == 5) ? part_gap(ent, at) : -1.f;       
    if (part == 5 && g_strikeFoot && g_anim.strikeGap[g_anim.nStrike] >= 24.f) g_anim.strikeGap[g_anim.nStrike] = 99.f;       
    g_anim.nStrike++;
    return 1;
}

static void lean_choose(const Target* t, Vec3 S, float* lx, float* ly) {
    static const float turn[8] = { 0.f, 0.7853982f, -0.7853982f, 1.5707963f, -1.5707963f, 2.3561945f, -2.3561945f, 3.1415927f };
    U32 nc = cl_g.nx * cl_g.ny, i, k, n = 0, d; float cx = 0.f, cy = 0.f, top = -1e30f, base = 1e30f, H, want, px, py, pl, best = 0.f, bx = 0.f, by = 0.f; Vec3 Sl = to_local(&t->frame, S); const char* why = g_why;
    *lx = *ly = 0.f;
    for (i = 0; i < nc; i++) {
        int any = 0;
        for (k = 0; k < cl_g.nz; k++) { U32 l = cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, k)]; if (l >= 2u && cl_fall[l]) { any = 1; if (cl_g.lo.z + ((float)k + 1.f) * cl_g.cell > top) top = cl_g.lo.z + ((float)k + 1.f) * cl_g.cell; } }
        if (!any) continue;
        cx += cl_g.lo.x + ((float)(i % cl_g.nx) + 0.5f) * cl_g.cell; cy += cl_g.lo.y + ((float)(i / cl_g.nx) + 0.5f) * cl_g.cell; n++;
        if (cl_gz[i] < base) base = cl_gz[i];
    }
    if (!n) return;
    cx /= (float)n; cy /= (float)n; H = top - base;
    want = 0.33f * H; if (want > ((float)CL_MARGIN - 2.f) * cl_g.cell) want = ((float)CL_MARGIN - 2.f) * cl_g.cell;
    if (H < 3.f || want < 1.f) return;
    px = Sl.x - cx; py = Sl.y - cy; pl = gm_sqrt(px * px + py * py);
    if (pl > 0.5f) { px /= pl; py /= pl; } else { px = 1.f; py = 0.f; }
    for (d = 0; d < 8u; d++) {
        float cs, sn, dx, dy, room[2] = { 1e30f, 1e30f }, wide[2], r; U32 h, lat, lowEnt = 0; int own = 0; Vec3 dw, lowAt = S;
        sincos_f(turn[d], &sn, &cs); dx = px * cs - py * sn; dy = px * sn + py * cs;
        dw.x = dx; dw.y = dy; dw.z = 0.f; dw = dir_world(&t->frame, dw);

        wide[0] = lean_reach(cx, cy, -dy, dx); wide[1] = lean_reach(cx, cy, dy, -dx);
        for (lat = 0; lat < 3u; lat++) {
            float off = lat == 0u ? 0.f : (lat == 1u ? 0.6f * wide[0] : -0.6f * wide[1]), ox = cx - dy * off, oy = cy + dx * off, edge = lean_reach(ox, oy, dx, dy);
            for (h = 0; h < 2u; h++) {       
                U8 point[0x2c]; U32 obj = 0; Vec3 from, to, a; float up = h ? (0.5f * H < 15.f ? 0.5f * H : 15.f) : 2.5f;
                a.x = ox + dx * (edge + 2.f); a.y = oy + dy * (edge + 2.f); a.z = base + up; from = to_world(&t->frame, a);
                to.x = from.x + dw.x * (want + 6.f); to.y = from.y + dw.y * (want + 6.f); to.z = from.z; memset(point, 0, sizeof(point));
                if (game_line_of_sight(&from, &to, point, &obj)) {
                    float hx = f32(point) - from.x, hy = f32(point + 4) - from.y; r = gm_sqrt(hx * hx + hy * hy);
                    if (r < want + 3.f && obj == t->entity) own = 1;
                    if (r < room[h]) { room[h] = r; if (!h) { lowEnt = obj; lowAt.x = f32(point); lowAt.y = f32(point + 4); lowAt.z = f32(point + 8); } }
                }

                a.x = ox + dx * (edge - 0.5f); a.y = oy + dy * (edge - 0.5f); from = to_world(&t->frame, a);
                to.x = from.x + dw.x * (want + 8.5f); to.y = from.y + dw.y * (want + 8.5f); to.z = from.z; memset(point, 0, sizeof(point)); obj = 0;
                if (los_without(t->entity, &from, &to, point, &obj)) {
                    float hx = f32(point) - from.x, hy = f32(point + 4) - from.y; r = gm_sqrt(hx * hx + hy * hy) - 2.5f; if (r < 0.f) r = 0.f;
                    if (r < room[h]) { room[h] = r; if (!h) { lowEnt = obj; lowAt.x = f32(point); lowAt.y = f32(point + 4); lowAt.z = f32(point + 8); } }
                }
            }
        }
        if (room[0] >= want + 3.f && room[1] >= want + 3.f) { *lx = dx * want / H; *ly = dy * want / H; g_why = why; return; }       
        if (room[1] >= want + 3.f && !own && lowEnt && lowEnt != t->entity) {       
            *lx = dx * want / H; *ly = dy * want / H; strike_add(lowEnt, lowAt, 1e9f, 0); g_why = why; return;
        }
        r = room[0] < room[1] ? room[0] : room[1];
        if (r - 3.f > best) { best = r - 3.f; bx = dx; by = dy; }
    }
    if (best >= 1.5f) { *lx = bx * best / H; *ly = by * best / H; }
    g_why = why;
}

static void stands_on(const Target* t) {
    U32 nc = cl_g.nx * cl_g.ny, i, n = 0, taken = 0, ents[5], k, best = 0, bestN = 0; Vec3 at[5]; const char* why = g_why; float area;
    for (i = 0; i < nc; i++) if ((cl_cf[i] & 4u) && cl_fall[cl_cs[i]]) n++;
    if (!n) return;

    { float foot = 1e30f, street = 1e30f;
      for (i = 0; i < nc; i++) { if ((cl_cf[i] & 4u) && cl_fall[cl_cs[i]] && cl_gz[i] < foot) foot = cl_gz[i]; if ((cl_cf[i] & 16u) && cl_gz[i] < street) street = cl_gz[i]; }
      if (street > 1e29f || foot - street < 2.5f) return; }
    area = 0.f; for (i = 0; i < nc; i++) { U32 kz; for (kz = 0; kz < cl_g.nz; kz++) { U32 l = cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, kz)]; if (l >= 2u && cl_fall[l]) { area += cl_g.cell * cl_g.cell; break; } } }
    for (i = 0, k = 0; i < nc && taken < 5u; i++) {
        U8 point[0x2c]; U32 obj = 0; Vec3 pl, from, to;
        if (!((cl_cf[i] & 4u) && cl_fall[cl_cs[i]])) continue;
        if ((k++ % ((n + 4u) / 5u)) != 0u) continue;       
        pl.x = cl_g.lo.x + ((float)(i % cl_g.nx) + 0.5f) * cl_g.cell; pl.y = cl_g.lo.y + ((float)(i / cl_g.nx) + 0.5f) * cl_g.cell; pl.z = cl_gz[i] + 0.8f;
        from = to_world(&t->frame, pl); to = from; to.z -= 2.5f; memset(point, 0, sizeof(point));
        ents[taken] = 0; at[taken] = from;
        if (los_without(t->entity, &from, &to, point, &obj) && obj) { ents[taken] = obj; at[taken].x = f32(point); at[taken].y = f32(point + 4); at[taken].z = f32(point + 8); }
        taken++;
    }
    for (i = 0; i < taken; i++) { U32 c = 0, j; if (!ents[i]) continue; for (j = 0; j < taken; j++) if (ents[j] == ents[i]) c++; if (c > bestN) { bestN = c; best = i; } }
    if (bestN * 2u >= taken && bestN) strike_add(ents[best], at[best], area, 2);
    g_why = why;
}

#define MAX_TOUCH 12u
#define PART_SHARE 20u
#define PART_GAP 3.f       
#define PART_RAYS 3u
 
static U32 falling_share(void) {
    U32 i, k, occ = 0, fall = 0;
    for (i = 0; i < cl_g.nx * cl_g.ny; i++) {
        if (!(cl_cf[i] & 1u)) continue;
        occ++;
        for (k = 0; k < cl_g.nz; k++) { U32 l = cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, k)]; if (l >= 2u && cl_fall[l]) { fall++; break; } }
    }
    return occ ? fall * 100u / occ : 0u;
}

#define MAX_TORN_PTS 200u
typedef struct { U32 ent, n, seen; Vec3 p[MAX_TORN_PTS], d[MAX_TORN_PTS]; } Torn;
static Torn g_torn[MAX_TOUCH]; static U32 g_nTorn;
static void torn_note(U32 ent, Vec3 p, Vec3 d) {
    U32 e; Torn* tr;
    for (e = 0; e < g_nTorn && g_torn[e].ent != ent; e++) { }
    if (e == g_nTorn) { if (g_nTorn == MAX_TOUCH) return; g_torn[g_nTorn].ent = ent; g_torn[g_nTorn].n = 0; g_torn[g_nTorn].seen = 0; g_nTorn++; }
    tr = &g_torn[e]; tr->seen++;
    if (tr->n < MAX_TORN_PTS) { tr->p[tr->n] = p; tr->d[tr->n] = d; tr->n++; }
    else { U32 k = cl_hash(tr->seen, ent, 0x70A2u) % tr->seen; if (k < MAX_TORN_PTS) { tr->p[k] = p; tr->d[k] = d; } }       
}
 
static float torn_ray(Vec3 o, Vec3 d, float skip, float max) {
    U32 k; float best = -1.f;
    for (k = 0; k < g_cm.nt; k++) { float tt = gm_ray_tri(o, d, g_cPos[g_cTri[k * 3]], g_cPos[g_cTri[k * 3 + 1]], g_cPos[g_cTri[k * 3 + 2]]); if (tt > skip && tt < max && (best < 0.f || tt < best)) best = tt; }
    return best;
}
static int torn_add(U32 ent, U32 fromModel) {
    Torn* tr = 0; Target t; GeoInfo gi; U32 i, e, rock, rockIdx = 0xFFFFu, lim, made = 0, nMat, fromTxd = 0, fmi = 0; U16 aux; char m[200]; int p, bad = 0;
    if (fromModel < 20000u && mem_read(ADDR_MODEL_INFO_PTRS + fromModel * 4u, &fmi, 4) && fmi) fromTxd = peek16(fmi + 0x0Au);
    for (e = 0; e < g_nTorn; e++) if (g_torn[e].ent == ent) tr = &g_torn[e];
    if (!tr || tr->n < 3u || !inspect(ent, &t)) return 0;
    if (peek16(t.modelInfo + 0x0Au) != fromTxd) {       
        U8 cmb[0x18]; float zlo = 1e30f;
        if (!mem_read(t.colModel, cmb, sizeof(cmb)) || f32(cmb + 20) - f32(cmb + 8) < 6.f || (f32(cmb + 12) - f32(cmb)) * (f32(cmb + 16) - f32(cmb + 4)) < 100.f) return 0;
        for (i = 0; i < tr->n; i++) { float z = to_local(&t.frame, tr->p[i]).z; if (z < zlo) zlo = z; }
        if (zlo > f32(cmb + 8) + 5.f) return 0;
    }
    if (!read_render(t.geom, &gi)) return 0;
    { Integ* s = integ_find(t.model); U32 b; if (s) for (b = 0; b < sizeof(s->fallen); b++) if (s->fallen[b]) return 0; }       
    if (g_anim.phase && g_anim.model == t.model) return 0;
    rock = gi.nSets >= 1u ? rock_material() : 0u;
    if (!rock) return 0;
    for (i = 0; i < gi.nMat; i++) { U32 mat = 0; if (mem_read(gi.pMat + i * 4u, &mat, 4) && mat == rock) rockIdx = i; }
    nMat = gi.nMat; aux = (U16)(rockIdx != 0xFFFFu ? rockIdx : nMat);
    { Undo* u = undo_find(t.model); if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }
      if (u ? (!u->snap || u->curGeom != t.geom) : g_nUndo < MAX_UNDO) snapshot_take(t.geom, &gi); }
    lim = g_meshLimit - g_meshLimit / 4u;
    cl_kitFrag = CL_V_STATIC;

    { U32 side; Vec3 up = cl_v3(0.f, 0.f, 1.f); U8 cmb[0x18]; int haveBox = mem_read(t.colModel, cmb, sizeof(cmb)), haveCol;
      { ColInfo ci; haveCol = read_col(&t, &ci) && g_cm.nt > 0u; }       
      for (side = 0; side < 4u && !bad; side++) {
          Vec3 n = cl_v3(side == 0 ? 1.f : (side == 1 ? -1.f : 0.f), side == 2 ? 1.f : (side == 3 ? -1.f : 0.f), 0.f), s = gm_cross(up, n); U32 cnt = 0; float smin = 1e30f, smax = -1e30f, zmin = 1e30f, zmax = -1e30f, off = 0.f, deep, ztop, ext;
          for (i = 0; i < tr->n; i++) { Vec3 pl = to_local(&t.frame, tr->p[i]), dl = dir_local(&t.frame, tr->d[i]); float a, z;
              if (gm_dot(dl, n) > -0.7f) continue;       
              a = gm_dot(pl, s); z = pl.z; off += gm_dot(pl, n); cnt++;
              if (a < smin) smin = a; if (a > smax) smax = a; if (z < zmin) zmin = z; if (z > zmax) zmax = z; }
#ifdef HOST_TEST
          { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_TORNDBG")) printf("TORN model %u side %u: cnt %u s %.1f..%.1f z %.1f..%.1f\n", t.model, side, cnt, smin, smax, zmin, zmax); }
#endif
          if (cnt < 3u || smax - smin < 2.f) continue;
#ifdef HOST_TEST
          { extern char* getenv(const char*); if (getenv("HOST_NOTORNBOX")) continue; }
#endif
          off = off / (float)cnt + 0.04f; smin -= 0.7f; smax += 0.7f; zmin -= 2.f; ztop = zmax + 0.8f;
#ifdef HOST_TEST
          { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_TORNDBG") && haveBox) printf("TORN   box lo (%.1f %.1f %.1f) hi (%.1f %.1f %.1f) zmin %.1f ztop %.1f\n", f32(cmb), f32(cmb + 4), f32(cmb + 8), f32(cmb + 12), f32(cmb + 16), f32(cmb + 20), zmin, ztop); }
#endif
          if (haveBox) { if (zmin + 2.f > f32(cmb + 8) + 5.f) continue; if (zmin < f32(cmb + 8) - 0.3f) zmin = f32(cmb + 8) - 0.3f; if (ztop > f32(cmb + 20) + 0.2f) ztop = f32(cmb + 20) + 0.2f; }       
           
          ext = 7.f;
          if (haveBox) { float lo_ = side == 0 ? f32(cmb) : (side == 1 ? f32(cmb + 12) : (side == 2 ? f32(cmb + 4) : f32(cmb + 16))); float e = side == 0 || side == 2 ? off - lo_ : lo_ - off; if (e < ext) ext = e; }
          deep = ext > 2.f ? ext : 2.f;

          { U32 nStrip = (U32)((smax - smin) / 4.f) + 1u, st; float wS; if (nStrip > 12u) nStrip = 12u; wS = (smax - smin) / (float)nStrip;
#define TORN_QUAD(P0, P1, P2, P3, NRM, IN, RGB) do { Vec3 qq[4]; int rr[4]; U32 qk; qq[0] = (P0); qq[1] = (P1); qq[2] = (P2); qq[3] = (P3); \
              for (qk = 0; qk < 4u; qk++) { rr[qk] = cl_kit_vtx(&g_rm, qq[qk], (NRM), (RGB)); if (rr[qk] < 0) bad = 1; } \
              if (!bad && (cl_kit_tri(&g_rm, (U32)rr[0], (U32)rr[1], (U32)rr[2], (IN), aux) < 0 || cl_kit_tri(&g_rm, (U32)rr[0], (U32)rr[2], (U32)rr[3], (IN), aux) < 0)) bad = 1; } while (0)
            for (st = 0; st < nStrip && !bad; st++) {
                float s0 = smin + wS * (float)st, s1 = s0 + wS, dp = deep, zt = ztop, zb = zmin; U32 a, bq, nf2; Vec3 F, B, S0, S1, ins;
                if (haveCol) {
                    float hit, in_ = 1e30f, top_ = 1e30f, bot_ = 1e30f;
                    for (a = 0; a < 3u; a++) for (bq = 0; bq < 4u; bq++) {       
                        Vec3 o = cl_vadd(cl_vadd(cl_vs(n, off - 0.15f), cl_vs(s, s0 + wS * (0.2f + 0.3f * (float)a))), cl_vs(up, zmin + 0.6f + (ztop - zmin - 1.f) * (float)bq / 3.f));
                        hit = torn_ray(o, cl_vs(n, -1.f), 0.3f, 60.f); if (hit > 0.f && hit < in_) in_ = hit; }
                    if (in_ < 1e29f && in_ - 0.45f < dp) dp = in_ - 0.45f;
                    if (dp < 1.2f) continue;       
                    for (a = 0; a < 3u; a++) for (bq = 0; bq < 2u; bq++) {       
                        Vec3 o = cl_vadd(cl_vadd(cl_vs(n, off - 0.3f - (dp - 0.6f) * (0.25f + 0.5f * (float)bq)), cl_vs(s, s0 + wS * (0.2f + 0.3f * (float)a))), cl_vs(up, 0.5f * (zmin + ztop)));
                        hit = torn_ray(o, up, 0.1f, 400.f); if (hit > 0.f && 0.5f * (zmin + ztop) + hit < top_) top_ = 0.5f * (zmin + ztop) + hit;
                        hit = torn_ray(o, cl_vs(up, -1.f), 0.1f, 400.f); if (hit > 0.f && 0.5f * (zmin + ztop) - hit < bot_) bot_ = 0.5f * (zmin + ztop) - hit; }
                    if (top_ < 1e29f && top_ - 0.2f < zt) zt = top_ - 0.2f;
                    if (bot_ < 1e29f && bot_ + 0.1f > zb) zb = bot_ + 0.1f;
                    if (zt - zb < 2.f) continue;
                }
                nf2 = (U32)((zt - zb) / 3.4f) + 1u; if (nf2 > 40u) nf2 = 40u;
                if (g_rm.nv + 24u + nf2 * 12u > lim || g_rm.nt + 12u + nf2 * 6u > lim) { bad = 1; break; }
                F = cl_vs(n, off); B = cl_vs(n, off - dp); S0 = cl_vs(s, s0); S1 = cl_vs(s, s1);
                 
                ins = cl_vadd(cl_vs(n, off - dp - 1.f), cl_vs(s, 0.5f * (s0 + s1)));
                TORN_QUAD(cl_vadd(cl_vadd(B, S0), cl_vs(up, zb)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zb)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zt)), n, ins, CL_RGB(96, 94, 90));
                 
                ins = cl_vadd(cl_vadd(cl_vs(n, off - 0.5f * dp), cl_vs(s, s0 - 1.f)), cl_vs(up, 0.5f * (zb + zt)));
                TORN_QUAD(cl_vadd(cl_vadd(F, S0), cl_vs(up, zb)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zb)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zt)), cl_vadd(cl_vadd(F, S0), cl_vs(up, zt)), s, ins, CL_RGB(104, 102, 98));
                ins = cl_vadd(cl_vadd(cl_vs(n, off - 0.5f * dp), cl_vs(s, s1 + 1.f)), cl_vs(up, 0.5f * (zb + zt)));
                TORN_QUAD(cl_vadd(cl_vadd(F, S1), cl_vs(up, zb)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zb)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(F, S1), cl_vs(up, zt)), cl_vs(s, -1.f), ins, CL_RGB(104, 102, 98));
                 
                ins = cl_vadd(cl_vadd(cl_vs(n, off - 0.5f * dp), cl_vs(s, 0.5f * (s0 + s1))), cl_vs(up, zt + 1.f));
                TORN_QUAD(cl_vadd(cl_vadd(F, S0), cl_vs(up, zt)), cl_vadd(cl_vadd(F, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(B, S1), cl_vs(up, zt)), cl_vadd(cl_vadd(B, S0), cl_vs(up, zt)), cl_vs(up, -1.f), ins, CL_RGB(84, 82, 78));
                 
                for (a = 0; a < nf2 && !bad; a++) {
                    float z0 = zb + 3.4f * (float)a, z1 = z0 + 0.25f; Vec3 fr = cl_vs(n, off + 0.02f);       
                    if (z1 > zt - 0.3f) break;
                    ins = cl_vadd(cl_vadd(cl_vs(n, off - 0.5f * dp), cl_vs(s, 0.5f * (s0 + s1))), cl_vs(up, z0 - 1.f));
                    TORN_QUAD(cl_vadd(cl_vadd(fr, S0), cl_vs(up, z1)), cl_vadd(cl_vadd(fr, S1), cl_vs(up, z1)), cl_vadd(cl_vadd(B, S1), cl_vs(up, z1)), cl_vadd(cl_vadd(B, S0), cl_vs(up, z1)), up, ins, CL_RGB(128, 126, 120));
                    ins = cl_vadd(cl_vadd(cl_vs(n, off - 0.5f * dp), cl_vs(s, 0.5f * (s0 + s1))), cl_vs(up, z1 + 1.f));
                    TORN_QUAD(cl_vadd(cl_vadd(fr, S0), cl_vs(up, z0)), cl_vadd(cl_vadd(fr, S1), cl_vs(up, z0)), cl_vadd(cl_vadd(B, S1), cl_vs(up, z0)), cl_vadd(cl_vadd(B, S0), cl_vs(up, z0)), cl_vs(up, -1.f), ins, CL_RGB(84, 82, 78));
                    ins = cl_vadd(cl_vadd(cl_vs(n, off - 1.f), cl_vs(s, 0.5f * (s0 + s1))), cl_vs(up, 0.5f * (z0 + z1)));
                    TORN_QUAD(cl_vadd(cl_vadd(fr, S0), cl_vs(up, z0)), cl_vadd(cl_vadd(fr, S1), cl_vs(up, z0)), cl_vadd(cl_vadd(fr, S1), cl_vs(up, z1)), cl_vadd(cl_vadd(fr, S0), cl_vs(up, z1)), n, ins, CL_RGB(60, 57, 54));
                }
                if (!bad) made++;
            }
#undef TORN_QUAD
          }
          if (!bad) made++;
      } }
    for (i = 0; i < tr->n && !bad; i++) {
        U32 h = cl_hash(i, t.model, 0x7041u); Vec3 pl = to_local(&t.frame, tr->p[i]), dl = dir_local(&t.frame, tr->d[i]), n, s, up = cl_v3(0.f, 0.f, 1.f), q[4]; U32 v[4], k; float w, hg, sn, cs, sag, L;
        dl.z = 0.f; dl = cl_vnorm(dl); n = cl_vs(dl, -1.f); s = gm_cross(up, n);
        if (g_rm.nv + 60u > lim || g_rm.nt + 60u > lim) break;
         
        w = 1.6f + 1.2f * cl_rnd(h); hg = 2.4f + 1.8f * cl_rnd(h >> 8);
        for (k = 0; k < 4u; k++) {
            U32 hk = cl_hash(h, k, 0x1E7u); float a = (k == 0u || k == 3u) ? -0.5f : 0.5f, b = k < 2u ? -0.5f : 0.5f;
            q[k] = cl_vadd(cl_vadd(cl_vadd(pl, cl_vs(n, 0.06f + 0.05f * cl_rnd(hk))), cl_vs(s, a * w + 0.35f * (cl_rnd(hk >> 4) - 0.5f))), cl_vs(up, b * hg + 0.5f * (cl_rnd(hk >> 12) - 0.5f)));
            { int r = cl_kit_vtx(&g_rm, q[k], n, CL_RGB(70 + (hk & 31u), 66 + (hk & 31u), 62 + (hk & 31u))); if (r < 0) { bad = 1; break; } v[k] = (U32)r; }
        }
        if (bad) break;
        if (cl_kit_tri(&g_rm, v[0], v[1], v[2], cl_vadd(pl, cl_vs(n, -1.f)), aux) < 0 || cl_kit_tri(&g_rm, v[0], v[2], v[3], cl_vadd(pl, cl_vs(n, -1.f)), aux) < 0) break;
        made++;
         
        if ((h >> 20) % 100u < 55u) {
            Vec3 dd, ss, uu, c, tip; float wid = 0.8f + 1.0f * cl_rnd(h >> 3);
            L = 0.4f + 1.9f * cl_rnd(h >> 5); sag = ((h >> 27) & 1u) ? 0.15f + 0.85f * cl_rnd(h >> 11) : 0.05f * cl_rnd(h >> 11);
            sincos_f(sag, &sn, &cs); dd = cl_vnorm(cl_vadd(cl_vs(n, cs), cl_vs(up, -sn)));
            ss = s; uu = gm_cross(dd, ss);
            c = cl_vadd(cl_vadd(pl, cl_vs(up, (cl_rnd(h >> 9) - 0.5f) * hg * 0.6f)), cl_vs(dd, 0.5f * L));
            if (cl_kit_box(&g_rm, lim, c, cl_vs(dd, 0.5f * L), cl_vs(ss, 0.5f * wid), cl_vs(uu, 0.11f), cl_kit_concrete(h), 0.22f, h, aux) < 0) break;
            tip = cl_vadd(c, cl_vs(dd, 0.5f * L));
            for (k = 0; k < 1u + ((h >> 14) % 3u); k++) {
                U32 hk = cl_hash(h, k, 0x5EE1u); Vec3 a0 = cl_vadd(tip, cl_vs(ss, (cl_rnd(hk) - 0.5f) * wid * 0.8f)), dr = cl_vnorm(cl_vadd(cl_vs(dd, 0.6f), cl_v3(0.f, 0.f, -0.4f - 0.8f * cl_rnd(hk >> 8))));
                if (cl_kit_rod(&g_rm, lim, a0, dr, 0.4f + 1.4f * cl_rnd(hk >> 16), hk, aux) < 0) { bad = 1; break; }
            }
            if (bad) break;
            if ((h >> 6) % 100u < 18u) {       
                Vec3 lc = cl_vadd(tip, cl_v3(0.f, 0.f, -0.5f - 0.6f * cl_rnd(h >> 15)));
                if (cl_kit_box(&g_rm, lim, lc, cl_v3(0.25f + 0.2f * cl_rnd(h), 0.f, 0.f), cl_v3(0.f, 0.22f, 0.f), cl_v3(0.f, 0.f, 0.2f), cl_kit_concrete(h * 3u), 0.45f, h * 5u, aux) < 0) break;
            }
        }
    }
    if (!made) { if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; } return 0; }
    if (write_geometry(&t, &gi, nMat, rockIdx == 0xFFFFu ? rock : 0u, 0) <= 0) { if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; } return 0; }
    p = cat(m, 0, 200, "[v4.4]   model="); p = dec(m, p, 200, t.model); p = cat(m, p, 200, " stood against model "); p = dec(m, p, 200, fromModel);
    p = cat(m, p, 200, peek16(t.modelInfo + 0x0Au) == fromTxd ? " (the same building): it stays, its torn face shows (" : ": it stays, the face it stood against torn ("); p = dec(m, p, 200, made); cat(m, p, 200, " places)"); logline(m);
    tr->n = 0;       
    return 1;
}
static void parts_touching(const Target* t) {
    static const int dir[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    const U32 nx = cl_g.nx, ny = cl_g.ny, nz = cl_g.nz, myTxd = peek16(t->modelInfo + 0x0Au); U32 i, j, k, d, q, nEnt = 0, ents[MAX_TOUCH], cnt[MAX_TOUCH], rays = 0, sparse = cl_count_columns() > 2500u; Vec3 at[MAX_TOUCH]; const char* why = g_why;

    { U32 share = falling_share();
      if (share < PART_SHARE) { char m[200]; int p = cat(m, 0, 200, "[v4.4]   (what comes down is "); p = dec(m, p, 200, share); cat(m, p, 200, " % of its model: the model is mostly ground, no other parts of a building are looked for)"); logline(m); return; } }
    g_nTorn = 0;
    for (j = 0; j < ny && rays < 4000u; j++) for (i = 0; i < nx && rays < 4000u; i++) {
        U32 c = cl_ci(i, j), k0 = nz, k1 = 0; float z0, z1; U32 n;
        for (k = 0; k < nz; k++) { U32 l = cl_lab[cl_vi(i, j, k)]; if (l >= 2u && cl_fall[l]) { if (k0 == nz) k0 = k; k1 = k; } }
        if (k0 == nz || (sparse && ((i + j) & 1u))) continue;
        z0 = cl_g.lo.z + (float)k0 * cl_g.cell; z1 = cl_g.lo.z + ((float)k1 + 1.f) * cl_g.cell;
        if ((cl_cf[c] & 1u) && z0 < cl_gz[c] + 1.f) z0 = cl_gz[c] + 1.f;       
        if (z1 < z0 + 0.5f) continue;
        n = 1u + (U32)((z1 - z0) / 6.f); if (n > 4u) n = 4u;
        for (d = 0; d < 4u; d++) {
            int a = (int)i + dir[d][0], b = (int)j + dir[d][1], inner = 0;
            if (a >= 0 && b >= 0 && a < (int)nx && b < (int)ny) for (k = 0; k < nz; k++) { U32 l = cl_lab[cl_vi((U32)a, (U32)b, k)]; if (l >= 2u && cl_fall[l]) { inner = 1; break; } }
            if (inner) continue;                                                 
            for (q = 0; q < n; q++) {
                U8 point[0x2c]; U32 obj = 0, e; Vec3 pl, from, to;
                pl.x = cl_g.lo.x + ((float)i + 0.5f) * cl_g.cell; pl.y = cl_g.lo.y + ((float)j + 0.5f) * cl_g.cell; pl.z = z0 + ((float)q + 0.5f) * (z1 - z0) / (float)n;
                from = to_world(&t->frame, pl); pl.x += (float)dir[d][0] * (0.5f * cl_g.cell + PART_GAP); pl.y += (float)dir[d][1] * (0.5f * cl_g.cell + PART_GAP); to = to_world(&t->frame, pl);
                memset(point, 0, sizeof(point)); rays++;
                if (!los_without(t->entity, &from, &to, point, &obj) || !obj || obj == t->entity) continue;
                { Vec3 hp, dw; hp.x = f32(point); hp.y = f32(point + 4); hp.z = f32(point + 8); dw = cl_vnorm(gm_sub(to, from)); torn_note(obj, hp, dw); }
                for (e = 0; e < nEnt && ents[e] != obj; e++) { }
                if (e == nEnt) { if (nEnt == MAX_TOUCH) continue; ents[nEnt] = obj; cnt[nEnt] = 0; at[nEnt].x = f32(point); at[nEnt].y = f32(point + 4); at[nEnt].z = f32(point + 8); nEnt++; }
                cnt[e]++;
            }
        }
    }
    for (i = 0; i < nEnt; i++) {
        U32 model = peek16(ents[i] + 0x22u), mi = 0;
        if (cnt[i] < PART_RAYS || model < 1u || model > 19999u || model == t->model || !mem_read(ADDR_MODEL_INFO_PTRS + model * 4u, &mi, 4) || !mi) continue;
        if (peek16(mi + 0x0Au) != myTxd) { strike_add(ents[i], at[i], 1e9f, 5); continue; }       
        strike_add(ents[i], at[i], 1e9f, 1);
    }
    g_why = why;
}

static U8 g_pgTri[MAX_SRC_T * 8u]; static S16 g_pgV[MAX_SRC_V * 3u]; static U8 g_pgBox[(MAX_EXTRA / 0x1Cu + 1u) * 0x1Cu];
static float part_gap(U32 ent, Vec3 at) {       
    Target t; U8 cm[0x18], h[0x30]; U32 a, b, k, n = 0, nt = 0, nv = 0, nb = 0; float sum = 0.f; Vec3 lo, hi, al;
    if (!inspect(ent, &t) || !mem_read(t.colModel, cm, sizeof(cm))) return -1.f;
    if (t.colData && mem_read(t.colData, h, sizeof(h))) {
        nt = u16(h + 4); nb = u16(h + 2);
        if (nt > MAX_SRC_T || !u32(h + 0x18) || !u32(h + 0x14) || !mem_read(u32(h + 0x18), g_pgTri, nt * 8u)) nt = 0;
        for (k = 0; k < nt * 3u; k++) { U32 x = u16(g_pgTri + (k / 3u) * 8u + (k % 3u) * 2u); if (x + 1u > nv) nv = x + 1u; }
        if (nt && (nv > MAX_SRC_V || !mem_read(u32(h + 0x14), g_pgV, nv * 6u))) nt = 0;
        if (nb * 0x1Cu > sizeof(g_pgBox) || !u32(h + 0xC) || !mem_read(u32(h + 0xC), g_pgBox, nb * 0x1Cu)) nb = 0;
    }
    lo.x = f32(cm); lo.y = f32(cm + 4); lo.z = f32(cm + 8); hi.x = f32(cm + 12); hi.y = f32(cm + 16); hi.z = f32(cm + 20); al = to_local(&t.frame, at);
    { float sx = hi.x - lo.x, sy = hi.y - lo.y; U32 nxs = (U32)(sx / 4.f) + 2u, nys = (U32)(sy / 4.f) + 2u; if (nxs > 40u) nxs = 40u; if (nys > 40u) nys = 40u;       
    for (b = 0; b < nys; b++) for (a = 0; a < nxs; a++) {
        U8 point[0x2c]; U32 obj = 0; Vec3 l, from, to; float under = 1e30f;
        if (n >= 24u) break;
        l.x = lo.x + sx * ((float)a + 0.5f) / (float)nxs; l.y = lo.y + sy * ((float)b + 0.5f) / (float)nys;
        if ((l.x - al.x) * (l.x - al.x) + (l.y - al.y) * (l.y - al.y) > 30.f * 30.f) continue;       
        for (k = 0; k < nt; k++) {       
            const S16 *q0 = g_pgV + 3u * u16(g_pgTri + k * 8u), *q1 = g_pgV + 3u * u16(g_pgTri + k * 8u + 2u), *q2 = g_pgV + 3u * u16(g_pgTri + k * 8u + 4u);
            float x0 = q0[0] / 128.f, y0 = q0[1] / 128.f, x1 = q1[0] / 128.f, y1 = q1[1] / 128.f, x2 = q2[0] / 128.f, y2 = q2[1] / 128.f, d, u, v, z;
            d = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0); if (d * d < 1e-8f) continue;
            u = ((l.x - x0) * (y2 - y0) - (x2 - x0) * (l.y - y0)) / d; v = ((x1 - x0) * (l.y - y0) - (l.x - x0) * (y1 - y0)) / d;
            if (u < 0.f || v < 0.f || u + v > 1.f) continue;
            z = q0[2] / 128.f + u * (q1[2] - q0[2]) / 128.f + v * (q2[2] - q0[2]) / 128.f; if (z < under) under = z; }
        for (k = 0; k < nb; k++) { const U8* bx = g_pgBox + k * 0x1Cu; if (l.x >= f32(bx) && l.x <= f32(bx + 12) && l.y >= f32(bx + 4) && l.y <= f32(bx + 16) && f32(bx + 8) < under) under = f32(bx + 8); }       
        if (under > 1e29f) { if (hi.x - lo.x > 40.f || hi.y - lo.y > 40.f) continue; under = lo.z; }       
        else if (under > lo.z + 6.f && hi.z - lo.z > 30.f) under = lo.z;       
        l.z = under - 0.05f; from = to_world(&t.frame, l); to = from; to.z -= 25.f; memset(point, 0, sizeof(point)); n++;       
        { int hitp = los_without(ent, &from, &to, point, &obj); sum += hitp ? from.z - f32(point + 8) : 25.f;
#ifdef HOST_TEST
          { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_GAP2")) printf("GAP2 sample (%.1f %.1f) under %.2f from z %.2f: %s %.2f\n", from.x, from.y, under, from.z, hitp ? "hit" : "nothing", hitp ? f32(point + 8) : 0.f); }
#endif
        }
    } }
    return n >= 3u ? sum / (float)n : -1.f;
}
 
static int part_hangs2(U32 ent, Vec3 at, float before) {
    float now;
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_GAP")) printf("GAP0 model %u: under it %.1f m before\n", peek16(ent + 0x22u), before); }
#endif
    if (before < 0.f || (before > 4.f && before < 24.f)) return 0;       
    now = part_gap(ent, at);
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_GAP")) printf("GAP model %u: under it %.1f m before, %.1f m now\n", peek16(ent + 0x22u), before, now); }
#endif
    if (now < 0.f) return 0;
    if (before <= 4.f) return now > before + 2.f;       
    if (before > 98.f) { if (now < 24.f) return 0; }       
    { Target tb; U8 cmb[0x18]; if (!inspect(ent, &tb) || !mem_read(tb.colModel, cmb, sizeof(cmb))) return 0;
      if (now < 24.f && (f32(cmb + 12) - f32(cmb) > 100.f || f32(cmb + 16) - f32(cmb + 4) > 100.f)) return 0; }       
    if (now >= 24.f) {
        Target tb; U8 cmb[0x18]; float L = 0.f;
        if (!inspect(ent, &tb) || !mem_read(tb.colModel, cmb, sizeof(cmb)) || (f32(cmb + 12) - f32(cmb) < 150.f && f32(cmb + 16) - f32(cmb + 4) < 150.f)) return 0;       
        return game_water_level(at.x, at.y, &L) && at.z > L + 5.f;
    }       
    return now < 24.f && now > 4.f;       
}
static void chain_strike2(U32 ent, Vec3 at, float area, U32 fromModel, int kind, U32 gen);

static int g_collateral = 0;       
static void chain_strike(U32 ent, Vec3 at, float area, U32 fromModel, int kind, U32 gen, float gap0) {
    int notAlone = 0;
    if (!g_collateral && (kind == 0 || kind == 2)) return;       
    if (kind == 5) {
        if (!g_collapseOn || !ent || (peek16(ent + 0x22u) < 20000u && g_modelFell[peek16(ent + 0x22u)])) return;       
        if (!part_hangs2(ent, at, gap0)) { torn_add(ent, fromModel); return; }       
        { char m2[160]; int p2 = cat(m2, 0, 160, "[v4.4]   model="); p2 = dec(m2, p2, 160, peek16(ent + 0x22u)); cat(m2, p2, 160, " stood against it and hangs in the air without it: it comes down as well"); logline(m2); }
        kind = 4;
    }
    if (kind == 1) {       
        if (!g_collapseOn || !ent) return;
        if (peek16(ent + 0x22u) < 20000u && g_modelFell[peek16(ent + 0x22u)]) return;       
        {    
            Target tp; int alone = 0;
            if (inspect(ent, &tp)) { cl_lenient = 0; alone = integ_for(&tp) != 0; }
            if (alone) { const Integ* s = integ_find(tp.model);       
                if (s && s->cols && s->onGround * 10u >= s->cols) { torn_add(ent, fromModel); return; } }
            if (alone && !part_hangs2(ent, at, gap0)) { torn_add(ent, fromModel); return; }
            notAlone = !alone;
            { char m2[160]; int p2 = cat(m2, 0, 160, "[v4.4]   model="); p2 = dec(m2, p2, 160, peek16(ent + 0x22u)); cat(m2, p2, 160, alone ? " (a part of the same building) would hang in the air without it: it comes down as well" : " (a part of the same building) cannot stand on its own: it comes down as well"); logline(m2); } }
            if (notAlone) { Target tq; U8 cmq[0x18]; if (inspect(ent, &tq) && mem_read(tq.colModel, cmq, sizeof(cmq))) {
                float up = to_world(&tq.frame, cl_v3(0.f, 0.f, f32(cmq + 8))).z - g_strikeFootZ, fp = (f32(cmq + 12) - f32(cmq)) * (f32(cmq + 16) - f32(cmq + 4));
                if (up > 6.f) kind = 3;
                else if (fp > 3.f * g_strikeFallArea && fp > 400.f) {       
                    char m3[160]; int p3 = cat(m3, 0, 160, "[v4.4]   model="); p3 = dec(m3, p3, 160, peek16(ent + 0x22u)); cat(m3, p3, 160, " is far larger than what came down: it stays after all, torn"); logline(m3);
                    torn_add(ent, fromModel); return; } } }       
             
    }
    chain_strike2(ent, at, area, fromModel, kind, gen);
}
static void chain_strike2(U32 ent, Vec3 at, float area, U32 fromModel, int kind, U32 gen) {
    const int stood = kind >= 3, part = kind == 1 || stood;       
    Target t; ColInfo ci; Kind kd; Integ* s; U32 lab, total, outer, cut, nNew = 0, v, nvx; U8 mask[32]; char m[240]; int p; Vec3 Al; float reach = stood ? 1e6f : (part ? 6.f : 3.5f); const char* why = g_why;
    if (!g_collapseOn || !ent) return;
    g_why = "";
    if (ent_gone(ent) || peek8(ent + 0x34u)) { g_why = why; return; }       
    if (!inspect(ent, &t) || t.model == fromModel || (g_anim.phase && g_anim.model == t.model)) { g_why = why; return; }
    if (g_plain[t.model] && !part) { g_why = why; return; }
    if (!read_col(&t, &ci)) { if (kind == 3) goto gone; g_why = why; return; }
    if (kind == 0) { U8 cmb[0x18];       
        if (mem_read(t.colModel, cmb, sizeof(cmb)) && (f32(cmb + 12) - f32(cmb) > 200.f || f32(cmb + 16) - f32(cmb + 4) > 200.f)) {
            p = cat(m, 0, 240, "[v4.4]   model="); p = dec(m, p, 240, t.model); cat(m, p, 240, " is under the rubble, but 200 m across and more: land, not a building - it stays"); logline(m); g_why = why; return; } }
    classify(&t, &ci, &kd);
    if (kd.prop || kd.shared) { if (kind == 3) goto gone; g_why = why; return; }
     
    if (part) { cl_lenient = stood ? 2 : 1; if (g_plain[t.model] && !integ_find(t.model)) g_plain[t.model] = 0; }
    s = integ_for(&t);
    cl_lenient = 0;
    if (!s) {
        if (kind == 3) goto gone;
        p = cat(m, 0, 240, "[v4.4]   model="); p = dec(m, p, 240, t.model); cat(m, p, 240, stood ? " stood on it in part and is no building: it stays as it is" : (part ? " stands against it and is no building: it stays as it is" : " under the rubble is no building: it stays as it is")); logline(m); g_why = why; return; }
    Al = to_local(&t.frame, at); nvx = cl_g.nx * cl_g.ny * cl_g.nz;
    memset(mask, 0, sizeof(mask));
    for (lab = 2; lab < 2u + cl_nStruct; lab++) {
        float cols = 0.f; U32 c, kz;
        if (s->fallen[lab >> 3] & (1u << (lab & 7u))) continue;
        cl_integrity(lab, &Al, &reach, 1u, &total, &outer, &cut);
        if (!stood && (!total || !cut)) continue;       
        for (c = 0; c < cl_g.nx * cl_g.ny; c++) for (kz = 0; kz < cl_g.nz; kz++) if (cl_lab[cl_vi(c % cl_g.nx, c / cl_g.nx, kz)] == lab) { cols += 1.f; break; }
        if (stood) { p = cat(m, 0, 240, "[v4.4]   model "); p = dec(m, p, 240, t.model); p = cat(m, p, 240, " stood on model "); p = dec(m, p, 240, fromModel); p = cat(m, p, 240, ", which has come down: structure "); p = dec(m, p, 240, lab - 1u); }
        else if (part) { p = cat(m, 0, 240, "[v4.4]   model "); p = dec(m, p, 240, t.model); p = cat(m, p, 240, " is another part of the building that model "); p = dec(m, p, 240, fromModel); p = cat(m, p, 240, " belongs to (it stands against it, drawn with the same textures), structure "); p = dec(m, p, 240, lab - 1u); }
        else { p = cat(m, 0, 240, "[v4.4]   the rubble of model "); p = dec(m, p, 240, fromModel); p = cat(m, p, 240, " has come down on model "); p = dec(m, p, 240, t.model); p = cat(m, p, 240, ", structure "); p = dec(m, p, 240, lab - 1u); }
        if (!part && area < 0.1f * cols * cl_g.cell * cl_g.cell) { p = cat(m, p, 240, ": too small beside it ("); p = dec(m, p, 240, (U32)area); p = cat(m, p, 240, " m2 on "); p = dec(m, p, 240, (U32)(cols * cl_g.cell * cl_g.cell)); cat(m, p, 240, " m2) - it stands"); logline(m); continue; }
        cat(m, p, 240, " - IT COMES DOWN AS WELL"); logline(m);
        s->fallen[lab >> 3] |= (U8)(1u << (lab & 7u)); mask[lab >> 3] |= (U8)(1u << (lab & 7u)); nNew++;
    }
    (void)v; (void)nvx;
    if (nNew) {
        fall_together(s, mask, t.model);
        if (kind == 1) {       
            U32 share; U8 keep[256]; memcpy(keep, cl_fall, sizeof(keep)); fall_mask(mask); share = falling_share(); memcpy(cl_fall, keep, sizeof(keep));
            if (share < PART_SHARE) {
                for (lab = 2; lab < 256u; lab++) if (mask[lab >> 3] & (1u << (lab & 7u))) s->fallen[lab >> 3] &= (U8)~(1u << (lab & 7u));
                p = cat(m, 0, 240, "[v4.4]   ... but that is "); p = dec(m, p, 240, share); p = cat(m, p, 240, " % of model "); p = dec(m, p, 240, t.model); cat(m, p, 240, ": the model is mostly ground and no part of a building. It stays."); logline(m);
                g_why = why; return;
            }
        }
        if (g_nJob == MAX_JOBS) logline("[v4.4]   too many collapses waiting: this one is not shown.");
        else { g_job[g_nJob].ent = ent; g_job[g_nJob].model = t.model; g_job[g_nJob].gen = gen; g_job[g_nJob].stoodOn = kind == 2 ? fromModel : 0u; g_job[g_nJob].upon = (U32)(stood && s->onGround * 5u < s->cols); g_job[g_nJob].belowZ = g_strikeFootZ; g_job[g_nJob].S = at; memcpy(g_job[g_nJob].mask, mask, sizeof(mask)); g_nJob++; }
    }
    else if (kind == 3) goto gone;
    g_why = why;
    return;
gone:       
    {    

        Target tg; U8 cmg[0x18];
        if (inspect(ent, &tg) && mem_read(tg.colModel, cmg, sizeof(cmg)) && (f32(cmg + 12) - f32(cmg) > 60.f || f32(cmg + 16) - f32(cmg + 4) > 60.f)) { g_why = why; return; } }
    if (g_nHidden < MAX_HIDDEN) { hide_entity2(ent, 1); p = cat(m, 0, 240, "[v4.4]   model="); p = dec(m, p, 240, peek16(ent + 0x22u)); cat(m, p, 240, " stood on it and is no building: it goes with it"); logline(m); }
    g_why = why;
}

static Target g_stoodT; static int g_stoodOk;
static int entity_of_model(U32 model, Vec3 near, float within, U32* out) {
    U32 pool = peek32(ADDR_BUILDING_POOL), storage, flagsArr, cap, i;
    if (!pool) return 0;
    storage = peek32(pool); flagsArr = peek32(pool + 4u); cap = peek32(pool + 8u);
    for (i = 0; storage && flagsArr && i < cap && i < 100000u; i++) {
        U32 e = storage + i * BUILDING_SIZE; Frame fr; U32 mi = 0, cmp = 0; U8 cm[0x28]; Vec3 cA; float d2, rA;
        if ((peek8(flagsArr + i) & 0x80u) || peek16(e + 0x22u) != model || !peek32(e + 0x18u) || !entity_frame(e, &fr)) continue;
        if (!mem_read(ADDR_MODEL_INFO_PTRS + model * 4u, &mi, 4) || !mi || !mem_read(mi + 0x14u, &cmp, 4) || !cmp || !mem_read(cmp, cm, sizeof(cm))) continue;
        cA.x = f32(cm + 0x18); cA.y = f32(cm + 0x1C); cA.z = f32(cm + 0x20); rA = f32(cm + 0x24); cA = to_world(&fr, cA);
        d2 = (cA.x - near.x) * (cA.x - near.x) + (cA.y - near.y) * (cA.y - near.y);
        if (d2 < (rA + within) * (rA + within)) { *out = e; return 1; }
    }
    return 0;
}
static void stood_columns(const Target* tb, U32 model) {
    U32 ent = 0, t, i, nc = cl_g.nx * cl_g.ny; U8 cmB[0x30]; Vec3 cB; float rB, foot = 1e30f; Target ta; GeoInfo gi; const char* why = g_why;
    g_stoodOk = 0;
    if (!mem_read(tb->colModel, cmB, sizeof(cmB))) return;
    cB.x = f32(cmB + 0x18); cB.y = f32(cmB + 0x1C); cB.z = f32(cmB + 0x20); rB = f32(cmB + 0x24); cB = to_world(&tb->frame, cB);
    for (i = 0; i < nc; i++) if ((cl_cf[i] & 4u) && cl_fall[cl_cs[i]] && cl_gz[i] < foot) foot = cl_gz[i];
    if (foot > 1e29f || !entity_of_model(model, cB, rB, &ent) || !inspect(ent, &ta) || !read_render(ta.geom, &gi)) { g_why = why; return; }
    for (t = 0; t < g_rm.nt; t++) {
        Vec3 a = g_rPos[g_rTri[t * 3]], b = g_rPos[g_rTri[t * 3 + 1]], c = g_rPos[g_rTri[t * 3 + 2]], cen, pl; float fx, fy;
        cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
        pl = to_local(&tb->frame, to_world(&ta.frame, cen));
        if (pl.z < foot + 2.f) continue;
        { float e2 = gm_dist2(a, b), f = gm_dist2(b, c); U32 n2, p2, q2; if (f > e2) e2 = f; f = gm_dist2(c, a); if (f > e2) e2 = f;       
          n2 = (U32)(gm_sqrt(e2) / (0.45f * cl_g.cell)) + 1u; if (n2 > 200u) n2 = 200u;
          for (p2 = 0; p2 <= n2; p2++) for (q2 = 0; p2 + q2 <= n2; q2++) {
              float u = (float)p2 / (float)n2, v = (float)q2 / (float)n2; Vec3 w;
              w.x = a.x + (b.x - a.x) * u + (c.x - a.x) * v; w.y = a.y + (b.y - a.y) * u + (c.y - a.y) * v; w.z = a.z + (b.z - a.z) * u + (c.z - a.z) * v;
              w = to_local(&tb->frame, to_world(&ta.frame, w));
              fx = (w.x - cl_g.lo.x) / cl_g.cell; fy = (w.y - cl_g.lo.y) / cl_g.cell;
              if (!(fx >= 0.f && fy >= 0.f) || (U32)fx >= cl_g.nx || (U32)fy >= cl_g.ny) continue;
              cl_xguess[cl_ci((U32)fx, (U32)fy)] = 1;
          } }
    }
    g_stoodT = ta; g_stoodOk = 1; g_why = why;
}
static int rubble_over1(const Target* tb, const Target* ta, Vec3 p) {
    Vec3 pl = to_local(&tb->frame, to_world(&ta->frame, p)); float fx = (pl.x - cl_g.lo.x) / cl_g.cell, fy = (pl.y - cl_g.lo.y) / cl_g.cell; U32 col;
    if (!(fx >= 0.f && fy >= 0.f) || (U32)fx >= cl_g.nx || (U32)fy >= cl_g.ny) return 0;
    col = cl_ci((U32)fx, (U32)fy);
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern int printf(const char*, ...); extern int sscanf(const char*, const char*, ...); const char* e = getenv("HOST_RUBAT"); float X, Y; if (e && sscanf(e, "%f,%f", &X, &Y) == 2) { Vec3 w = to_world(&ta->frame, p); if (ab(w.x - X) < 1.5f && ab(w.y - Y) < 1.5f) printf("RUBAT w (%.1f %.1f %.1f) local z %.2f cell %u,%u hv %u hb %.2f hh %.2f -> %d\n", w.x, w.y, w.z, pl.z, (U32)fx, (U32)fy, cl_hv[col], cl_hb[col], cl_hh[col], (cl_hv[col] & 4u) && (cl_hv[col] & 2u) && pl.z > cl_hb[col] + cl_hh[col] + 1.f && pl.z > cl_hb[col] + 2.f); } }
#endif
    return (cl_hv[col] & 4u) && (cl_hv[col] & 2u) && pl.z > cl_hb[col] + cl_hh[col] + 1.f && pl.z > cl_hb[col] + 2.f;       
}
 
static int rubble_over(const Target* tb, const Target* ta, Vec3 a, Vec3 b, Vec3 c, int all) {
    Vec3 cen, q; int n;
    cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
    n = rubble_over1(tb, ta, cen);
    if (!all) { float e2 = gm_dist2(a, b), f = gm_dist2(b, c); if (f > e2) e2 = f; f = gm_dist2(c, a); if (f > e2) e2 = f;
        if (e2 > 36.f) return n && rubble_over1(tb, ta, a) && rubble_over1(tb, ta, b) && rubble_over1(tb, ta, c);       
        return n || rubble_over1(tb, ta, a) || rubble_over1(tb, ta, b) || rubble_over1(tb, ta, c); }       
    q.x = 0.5f * (cen.x + a.x); q.y = 0.5f * (cen.y + a.y); q.z = 0.5f * (cen.z + a.z); n += rubble_over1(tb, ta, q);
    q.x = 0.5f * (cen.x + b.x); q.y = 0.5f * (cen.y + b.y); q.z = 0.5f * (cen.z + b.z); n += rubble_over1(tb, ta, q);
    q.x = 0.5f * (cen.x + c.x); q.y = 0.5f * (cen.y + c.y); q.z = 0.5f * (cen.z + c.z); n += rubble_over1(tb, ta, q);
    return n >= 2;
}
static void rubble_above(const Target* tb) {
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern void host_probe_hook(const char*); host_probe_hook("before rubble_above"); if (getenv("HOST_NORUB")) return; }
#endif
    U32 pool = peek32(ADDR_BUILDING_POOL), storage, flagsArr, cap, ui, i; U8 cmB[0x30]; Vec3 cB; float rB; const char* why = g_why;
    if (!pool || !mem_read(tb->colModel, cmB, sizeof(cmB))) return;
    cB.x = f32(cmB + 0x18); cB.y = f32(cmB + 0x1C); cB.z = f32(cmB + 0x20); rB = f32(cmB + 0x24); cB = to_world(&tb->frame, cB);
    storage = peek32(pool); flagsArr = peek32(pool + 4u); cap = peek32(pool + 8u);
    for (ui = 0; ui < g_nUndo; ui++) {
        U32 model = g_undo[ui].model, ent = 0, t, n, gone = 0, goneC = 0; Target ta; GeoInfo gi;
        if (model == tb->model || (!g_undo[ui].curGeom && !g_undo[ui].curCol)) continue;
#ifdef HOST_TEST
        { extern char* getenv(const char*); if (!getenv("HOST_OLDRUBBLE")) {
#endif
        if (!(model < 20000u && g_modelFell[model]) && model != g_anim.stoodOn) continue;       
#ifdef HOST_TEST
        } }
#endif
        for (i = 0; storage && flagsArr && i < cap && i < 100000u && !ent; i++) {       
            U32 e = storage + i * BUILDING_SIZE; Frame fr; U32 mi = 0, cmp = 0; U8 cm[0x28]; Vec3 cA; float d2, rA;
            if ((peek8(flagsArr + i) & 0x80u) || peek16(e + 0x22u) != model || !peek32(e + 0x18u) || !entity_frame(e, &fr)) continue;
            if (!mem_read(ADDR_MODEL_INFO_PTRS + model * 4u, &mi, 4) || !mi || !mem_read(mi + 0x14u, &cmp, 4) || !cmp || !mem_read(cmp, cm, sizeof(cm))) continue;
            cA.x = f32(cm + 0x18); cA.y = f32(cm + 0x1C); cA.z = f32(cm + 0x20); rA = f32(cm + 0x24); cA = to_world(&fr, cA);
            d2 = (cA.x - cB.x) * (cA.x - cB.x) + (cA.y - cB.y) * (cA.y - cB.y);
            if (d2 < (rA + rB) * (rA + rB)) ent = e;
        }
        if (!ent || !inspect(ent, &ta)) continue;
        if (g_undo[ui].curGeom == ta.geom && read_render(ta.geom, &gi)) {
            U32 rockIdx = 0xFFFFu, rock = rock_material(), q;       
            if (rock) for (q = 0; q < gi.nMat; q++) { U32 mat = 0; if (mem_read(gi.pMat + q * 4u, &mat, 4) && mat == rock) rockIdx = q; }
            for (t = 0, n = 0; t < g_rm.nt; t++) {
                { int sel = model == g_anim.stoodOn || (U32)g_rAux[t] == rockIdx || (g_undo[ui].keptOrig && t + 1u >= g_undo[ui].keptOrig), ov = sel ? rubble_over(tb, &ta, g_rPos[g_rTri[t * 3]], g_rPos[g_rTri[t * 3 + 1]], g_rPos[g_rTri[t * 3 + 2]], model == g_anim.stoodOn) : 0;
                  if (sel && ov) { gone++; continue; } }
                if (n != t) { g_rTri[n * 3] = g_rTri[t * 3]; g_rTri[n * 3 + 1] = g_rTri[t * 3 + 1]; g_rTri[n * 3 + 2] = g_rTri[t * 3 + 2]; g_rAux[n] = g_rAux[t]; g_rFlag[n] = g_rFlag[t]; }
                n++;
            }
            if (gone && n >= 1u) { g_rm.nt = n; gm_compact(&g_rm); if (write_geometry(&ta, &gi, gi.nMat, 0u, 0) < 0) gone = 0; } else gone = 0;
        }
        if (inspect(ent, &ta) && g_undo[ui].curCol == ta.colData && read_col(&ta, &g_ci)) {       
            for (t = 0, n = 0; t < g_cm.nt; t++) {
                if (((g_cAux[t] & 0xFFu) == 6u || model == g_anim.stoodOn) && rubble_over(tb, &ta, g_cPos[g_cTri[t * 3]], g_cPos[g_cTri[t * 3 + 1]], g_cPos[g_cTri[t * 3 + 2]], model == g_anim.stoodOn)) { goneC++;
                    continue; }
                if (n != t) { g_cTri[n * 3] = g_cTri[t * 3]; g_cTri[n * 3 + 1] = g_cTri[t * 3 + 1]; g_cTri[n * 3 + 2] = g_cTri[t * 3 + 2]; g_cAux[n] = g_cAux[t]; g_cFlag[n] = g_cFlag[t]; }
                n++;
            }
            if (goneC && n >= 1u) { g_cm.nt = n; if (col_finish() != 1 || commit_col(&ta) < 0) goneC = 0; } else goneC = 0;
        }
        if (gone || goneC) { char m[200]; int p = cat(m, 0, 200, "[v4.4]   rubble of model "); p = dec(m, p, 200, model); p = cat(m, p, 200, " lay on it: it goes down with it ("); p = dec(m, p, 200, gone); p = cat(m, p, 200, " triangles, of the collision "); p = dec(m, p, 200, goneC); cat(m, p, 200, ")"); logline(m); }
    }
    g_why = why;
}
 
static void player_buried_before(void); static void player_buried_after(void);
static int collapse_collision(const Target* t) {
    ClBuild cb; int r; U32 v0, t0; Integ* in = integ_find(t->model);

    if (!in || !clb_load(in->block)) { g_why = "nothing known about its structures any more"; return -1; }
    fall_mask(g_anim.mask);
    if (!read_col(t, &g_ci)) return -1;
    v0 = g_cm.nv; t0 = g_cm.nt;
    memcpy(cl_xfoot, g_animFoot, cl_g.nx * cl_g.ny);       
    memcpy(cl_xguess, g_animExtra, cl_g.nx * cl_g.ny);
    memset(&cb, 0, sizeof(cb)); cb.collision = 1; cb.seed = t->model; cb.P = g_anim.P; cb.limit = g_meshLimit; cb.rockAux = 0xFFFFFFFFu; cb.leanX = g_anim.leanX; cb.leanY = g_anim.leanY;
    cb.heapAux = (U16)(6u | (g_cm.nt ? (g_cAux[0] & 0xFF00u) : 0u));       
    cl_allFall = g_animAll; cl_belowZ = g_animBelowZ; r = cl_build(&g_cm, &cb);
    if (r < 0 && cb.P < CL_WHOLE) { if (!read_col(t, &g_ci)) return -1; cb.P = CL_WHOLE; r = cl_build(&g_cm, &cb); }       
    if (r < 0) { logline("[v4.4]   collapse: the collision heap does not fit (too many triangles) - the collision is made WITHOUT the heap"); if (!read_col(t, &g_ci)) return -1; cb.noHeap = 1; r = cl_build(&g_cm, &cb); }
    cl_allFall = 0;
    cl_belowZ = -1e30f;
    if (r < 0) { g_why = FULL_TEXT; return -1; }
    if (r == 0) return 0;
    carried_hide(t); occluders_off(t); lights_off(t);
    r = col_finish();
    if (r < 0) return -1;
    player_buried_before();
    if (r == 2) {                                  
        U32 f = 0, lf = 0, lod = 0;
        if (g_nHidden < MAX_HIDDEN && mem_read(t->entity + 0x1Cu, &f, 4)) {
            Hidden* h = &g_hidden[g_nHidden++]; h->ent = t->entity; h->model = t->model; h->flags = f & 0x01u; h->gone = 1u;
            h->lodFlags = mem_read(t->entity + 0x30u, &lod, 4) && lod && mem_read(lod + 0x1Cu, &lf, 4) ? lf : 0u;
            f &= ~0x01u; mem_write(t->entity + 0x1Cu, &f, 4);
        }
        return 1;
    }
    if (commit_col(t) < 0) return -1;
    player_buried_after();
    { char m[200]; int p = cat(m, 0, 200, "[v4.4]   collapse: COL v "); p = dec(m, p, 200, v0); p = cat(m, p, 200, "->"); p = dec(m, p, 200, g_cm.nv);
      p = cat(m, p, 200, " t "); p = dec(m, p, 200, t0); p = cat(m, p, 200, "->"); p = dec(m, p, 200, g_cm.nt); logline(m); }
    return 1;
}

static U32 g_buEnt, g_buMtx; static Vec3 g_buPos; static float g_buFeet, g_buH[8]; static U32 g_buN; static int g_buOk;
static U32 surfaces_above(Vec3 p, float feet, float* h) {
    U8 point[0x2c]; U32 obj = 0, n = 0; Vec3 from, to; float top = p.z + 14.f, floorZ = p.z - feet + 0.05f;
    while (n < 8u && top > floorZ) {
        from = p; from.z = top; to = p; to.z = floorZ; memset(point, 0, sizeof(point)); obj = 0;
        if (!game_line_of_sight(&from, &to, point, &obj)) break;
        h[n] = f32(point + 8);
        if (!(h[n] < top - 0.01f)) break;
        top = h[n++] - 0.3f;
    }
    return n;
}
static void player_buried_before(void) {
    Vec3 d;
    g_buOk = 0; g_buEnt = 0; g_buFeet = 0.7f;
    if (!mem_read(ADDR_PLAYER_VEHICLE, &g_buEnt, 4) || !g_buEnt) { g_buFeet = 1.0f; if (!mem_read(ADDR_PLAYER_PED, &g_buEnt, 4) || !g_buEnt) return; }
    if (!mem_read(g_buEnt + 0x14u, &g_buMtx, 4) || !g_buMtx || !mem_read(g_buMtx + 0x30u, &g_buPos, 12) || !position_ok(&g_buPos)) return;
    d.x = g_buPos.x - g_anim.centre.x; d.y = g_buPos.y - g_anim.centre.y; d.z = 0.f;
    if (d.x * d.x + d.y * d.y > (10.f * g_anim.size + 12.f) * (10.f * g_anim.size + 12.f)) return;       
    g_buN = surfaces_above(g_buPos, g_buFeet, g_buH); g_buOk = 1;
}
static void player_buried_after(void) {
    float h[8], best = -1e30f; U32 n, i, k; Vec3 p = g_buPos, v; int found = 0;
    if (!g_buOk) return;
    n = surfaces_above(p, g_buFeet, h);
    for (i = 0; i < n; i++) {
        int was = 0;
        for (k = 0; k < g_buN && !was; k++) if (h[i] > g_buH[k] - 0.1f && h[i] < g_buH[k] + 0.1f) was = 1;
        if (!was && h[i] > best) { best = h[i]; found = 1; }
    }
    if (!found) return;
    p.z = best + g_buFeet + 0.15f;
    if (mem_write(g_buMtx + 0x30u, &p, 12)) {
        if (mem_read(g_buEnt + 0x44u, &v, 12)) { v.z = 0.f; mem_write(g_buEnt + 0x44u, &v, 12); }
        logline("[v4.4]   the player stood where the rubble came down - put on top of the heap.");
    }
}

typedef struct { float x0, x1, y0, y1, z0, z1; } RoadBox;
#define MAX_ROADS_OFF 48u
static RoadBox g_roadsOff[MAX_ROADS_OFF]; static U32 g_nRoadsOff;       
static U32 g_dangerEnt, g_dangerUntil, g_dangerLast; static float g_dangerR;
static void roads_restore(void) { U32 i; for (i = 0; i < g_nRoadsOff; i++) { const RoadBox* rb = &g_roadsOff[i]; game_roads_off(rb->x0, rb->x1, rb->y0, rb->y1, rb->z0, rb->z1, 0, 1, 1); game_roads_off(rb->x0, rb->x1, rb->y0, rb->y1, rb->z0, rb->z1, 0, 0, 1); } g_nRoadsOff = 0; }
static void danger_tick(void) {
    U32 now;
    if (!g_dangerEnt) return;
    now = peek32(ADDR_TIME_MS);
    if (now > g_dangerUntil || now + 60000u < g_dangerUntil) { g_dangerEnt = 0; return; }       
    if (now - g_dangerLast < 400u) return;
    g_dangerLast = now;
    if (!g_dangerEnt || peek8(g_dangerEnt + 0x34u)) { g_dangerEnt = 0; return; }
    game_danger(g_dangerEnt, g_dangerR);
}
static int anim_start(const Job* job) {
    Target t; GeoInfo gi; Integ* s; ClBuild cb; U32 rock = 0, rockIdx = 0xFFFFu, appendRock = 0, i, tries, size = 0, extra, off, nc, step, cols = 0; int r = -1; char m[240]; int p; float top = -1e30f, gzMin = 1e30f;
    g_why = "";
    if (!inspect(job->ent, &t) || t.model != job->model) { g_why = "the object is gone"; return 0; }
    if (ent_gone(job->ent)) { g_why = "it went with what it stood on, in the meantime"; return 0; }
    { U32 mb = game_mem_free_mb();       
      if (mb && mb < 160u) { static char why[120]; int q = cat(why, 0, 120, "the game is short of memory ("); q = dec(why, q, 120, mb); cat(why, q, 120, " MB of address space left) - F8 frees what the mod holds"); g_why = why; return 0; } }       
    s = integ_find(t.model);
    if (!s || !clb_load(s->block)) { g_why = "nothing known about its structures any more"; return 0; }
    fall_mask(job->mask);
    memset(&g_anim, 0, sizeof(g_anim)); g_anim.gen = job->gen; g_anim.stoodOn = job->stoodOn;
    memset(cl_xguess, 0, cl_g.nx * cl_g.ny);
    if (job->stoodOn) stood_columns(&t, job->stoodOn);       
    memcpy(g_animExtra, cl_xguess, cl_g.nx * cl_g.ny);
    lean_choose(&t, job->S, &g_anim.leanX, &g_anim.leanY);
    stands_on(&t);
    parts_touching(&t);
    cl_allFall = job->upon != 0u; g_animAll = cl_allFall;
    cl_belowZ = g_animBelowZ = job->upon ? to_local(&t.frame, cl_v3(0.f, 0.f, job->belowZ)).z : -1e30f;       
#ifdef HOST_TEST
    { extern char* getenv(const char*); if (getenv("HOST_NOBELOW")) cl_belowZ = g_animBelowZ = -1e30f; }
#endif
    for (tries = 0; tries < 6u; tries++) {
        if (!read_render(t.geom, &gi)) { cl_allFall = 0; cl_belowZ = -1e30f; return 0; }
        if (!tries) {       
            Undo* u = undo_find(t.model);
            if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }
            if (u ? (!u->snap || u->curGeom != t.geom) : g_nUndo < MAX_UNDO) snapshot_take(t.geom, &gi);
        }
        rock = gi.nSets >= 1u ? rock_material() : 0u; rockIdx = 0xFFFFu; appendRock = 0;
        if (rock) for (i = 0; i < gi.nMat; i++) { U32 mat = 0; if (mem_read(gi.pMat + i * 4u, &mat, 4) && mat == rock) rockIdx = i; }
        if (rock && rockIdx == 0xFFFFu && gi.nMat < 255u) { rockIdx = gi.nMat; appendRock = 1; }
        memset(&cb, 0, sizeof(cb)); cb.seed = t.model; cb.limit = g_meshLimit; cb.heapAux = (U16)(rockIdx != 0xFFFFu ? rockIdx : g_rAux[0]); cb.leanX = g_anim.leanX; cb.leanY = g_anim.leanY;
        cb.rockAux = (rockIdx != 0xFFFFu && !appendRock) ? rockIdx : 0xFFFFFFFFu;       
         
        cb.P = tries < 3u ? (float)(2u << tries) * cl_g.cell : (tries == 3u ? CL_WHOLE : 0.f); cb.noHeap = tries == 5u;       
        r = cl_build(&g_rm, &cb);
        if (r >= 0 && !(cl_coreCut && tries < 1u)) break;       
    }
    cl_allFall = 0; cl_belowZ = -1e30f;
    if (r < 0) { g_why = FULL_TEXT; return 0; }
    if (r == 0) { g_why = "none of its visible mesh belongs to the structure"; return 0; }
    memcpy(g_animFoot, cl_xfoot, cl_g.nx * cl_g.ny);
    if (g_rm.nt < 1u) {       
        hide_entity(job->ent); logline("[v4.4] COLLAPSE: nothing is left of the object - removed.");
        return 1;
    }
    heap_dress(&t, &gi, t.model);
    lod_capture(&t);
     
    extra = g_rm.nv * 6u + cl_nFrag * (U32)sizeof(ClFrag);
    g_anim.block = snap_write(&gi, gi.nMat + appendRock, extra, &size);
    if (!g_anim.block) { g_why = "game allocator returned no memory"; return 0; }
    off = g_anim.block + size;
    if (!mem_write(off, cl_vfrag, g_rm.nv * 2u) || !mem_write(off + g_rm.nv * 2u, cl_vfin, g_rm.nv * 4u) || (cl_nFrag && !mem_write(off + g_rm.nv * 6u, cl_frag, cl_nFrag * (U32)sizeof(ClFrag)))) { anim_free(); g_why = "block not writable"; return 0; }
    if (write_geometry(&t, &gi, gi.nMat, appendRock ? rock : 0u, 0) < 0) { anim_free(); return 0; }
    g_anim.phase = 1; g_anim.ent = job->ent; g_anim.model = t.model; g_anim.geom = peek32(peek32(t.modelInfo + 0x1Cu) + 0x18u);
    g_anim.t0 = g_anim.lastMs = peek32(ADDR_TIME_MS); g_anim.nFrag = cl_nFrag; g_anim.Dmax = cl_Dmax; g_anim.P = cb.P; g_anim.pieces = cl_nFrag; g_anim.keptOrig = cl_keptOrig;

    g_anim.every = g_rm.nv < 3000u ? 0u : (g_rm.nv < 8000u ? 33u : (g_rm.nv < 16000u ? 50u : 70u)); g_anim.lastWrite = 0; g_anim.rnd = t.model * 2654435761u + g_anim.t0;
    memcpy(g_anim.mask, job->mask, sizeof(g_anim.mask));
     
    nc = cl_g.nx * cl_g.ny;
    for (i = 0; i < nc; i++) if ((cl_cf[i] & 4u) && cl_fall[cl_cs[i]]) cols++;
    step = cols / 48u + 1u; cols = 0;
    for (i = 0; i < nc; i++) {
        U32 k; int any = 0; Vec3 l;
        for (k = 0; k < cl_g.nz; k++) { U32 x = cl_lab[cl_vi(i % cl_g.nx, i / cl_g.nx, k)]; if ((x >= 2u && cl_fall[x]) || (g_animAll && x != 0u)) { any = 1; if (cl_g.lo.z + ((float)k + 1.f) * cl_g.cell > top) top = cl_g.lo.z + ((float)k + 1.f) * cl_g.cell; } }       
        if (any && cl_gz[i] < gzMin) gzMin = cl_gz[i];
        if (!(cl_cf[i] & 4u) || !cl_fall[cl_cs[i]]) continue;
        if ((cols++ % step) || g_anim.nEmit >= 48u) continue;
        l.x = cl_g.lo.x + ((float)(i % cl_g.nx) + 0.5f) * cl_g.cell; l.y = cl_g.lo.y + ((float)(i / cl_g.nx) + 0.5f) * cl_g.cell; l.z = cl_gz[i];
        g_anim.emit[g_anim.nEmit++] = to_world(&t.frame, l);
    }
    { Vec3 c = cl_centre; c.z = gzMin < 1e29f ? gzMin : 0.f; g_anim.centre = to_world(&t.frame, c); }
    g_anim.height = top > gzMin ? top - gzMin : 0.f;
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern int printf(const char*, ...); if (getenv("HOST_HDBG")) printf("HDBG model %u: top %.2f gzMin %.2f Dmax %.2f nFrag %u grid lo.z %.2f nz %u cell %.2f fallTop %.2f\n", t.model, top, gzMin, g_anim.Dmax, cl_nFrag, cl_g.lo.z, cl_g.nz, cl_g.cell, cl_fallTop); }
#endif
    g_anim.size = gm_sqrt(cl_heapArea > 1.f ? cl_heapArea : 1.f) / 12.f + g_anim.height / 60.f;       
    if (g_anim.size < 0.6f) g_anim.size = 0.6f; if (g_anim.size > 3.5f) g_anim.size = 3.5f;

    g_dangerEnt = job->ent; g_dangerR = 40.f + 30.f * g_anim.size; g_dangerUntil = peek32(ADDR_TIME_MS) + 30000u; g_dangerLast = 0u;
    { U32 c, nx = cl_g.nx, ny = cl_g.ny; float lx0 = 1e30f, lx1 = -1e30f, ly0 = 1e30f, ly1 = -1e30f;
      for (c = 0; c < nx * ny; c++) if (cl_hv[c] & 2u) { float x = cl_g.lo.x + (float)(c % nx) * cl_g.cell, y = cl_g.lo.y + (float)(c / nx) * cl_g.cell; if (x < lx0) lx0 = x; if (x + cl_g.cell > lx1) lx1 = x + cl_g.cell; if (y < ly0) ly0 = y; if (y + cl_g.cell > ly1) ly1 = y + cl_g.cell; }
      if (lx1 > lx0 && g_nRoadsOff < MAX_ROADS_OFF) { RoadBox* rb = &g_roadsOff[g_nRoadsOff]; Vec3 w[4]; U32 q; float xs[2], ys[2];
          w[0] = to_world(&t.frame, cl_v3(lx0, ly0, 0.f)); w[1] = to_world(&t.frame, cl_v3(lx1, ly0, 0.f)); w[2] = to_world(&t.frame, cl_v3(lx1, ly1, 0.f)); w[3] = to_world(&t.frame, cl_v3(lx0, ly1, 0.f));
          xs[0] = xs[1] = w[0].x; ys[0] = ys[1] = w[0].y; for (q = 1; q < 4u; q++) { if (w[q].x < xs[0]) xs[0] = w[q].x; if (w[q].x > xs[1]) xs[1] = w[q].x; if (w[q].y < ys[0]) ys[0] = w[q].y; if (w[q].y > ys[1]) ys[1] = w[q].y; }
          rb->x0 = xs[0] - 1.f; rb->x1 = xs[1] + 1.f; rb->y0 = ys[0] - 1.f; rb->y1 = ys[1] + 1.f; rb->z0 = g_anim.centre.z - 6.f; rb->z1 = g_anim.centre.z + 12.f;
          if (rb->x1 - rb->x0 < 400.f && rb->y1 - rb->y0 < 400.f) { g_nRoadsOff++; game_roads_off(rb->x0, rb->x1, rb->y0, rb->y1, rb->z0, rb->z1, 1, 1, 0); game_roads_off(rb->x0, rb->x1, rb->y0, rb->y1, rb->z0, rb->z1, 1, 0, 0); } } }
    if (g_anim.Dmax > 150.f) g_anim.Dmax = 150.f;
    if (!cl_nFrag) { g_anim.Dmax = 0.4f * g_anim.height; if (g_anim.Dmax > 8.f) g_anim.Dmax = 8.f; }       
    p = cat(m, 0, 240, "[v4.4] COLLAPSE model="); p = dec(m, p, 240, t.model); p = cat(m, p, 240, ": "); p = dec(m, p, 240, (U32)r); p = cat(m, p, 240, " triangles come down in ");
    p = dec(m, p, 240, cl_nFrag); p = cat(m, p, 240, " pieces, stumps "); p = dec(m, p, 240, cl_stumpTris); p = cat(m, p, 240, ", height "); p = number_f(m, p, 240, g_anim.height);
    p = cat(m, p, 240, " m, leaning "); p = number_f(m, p, 240, g_anim.height * gm_sqrt(g_anim.leanX * g_anim.leanX + g_anim.leanY * g_anim.leanY));
    p = cat(m, p, 240, " m, heap up to "); p = number_f(m, p, 240, cl_heapTop); p = cat(m, p, 240, " m, in it "); p = dec(m, p, 240, cl_debrisMade); p = cat(m, p, 240, " things, core "); p = dec(m, p, 240, cl_coreTris); p = cat(m, p, 240, cl_coreCut ? " t (CUT OFF: no room)" : " t"); p = cat(m, p, 240, ", mesh v "); p = dec(m, p, 240, g_rm.nv); p = cat(m, p, 240, " t "); p = dec(m, p, 240, g_rm.nt); logline(m);
    if (t.model < 20000u) g_modelFell[t.model] = 1;
    { U32 k; for (k = 0; k < g_anim.nEmit; k += 2u) game_fx_debris(&g_anim.emit[k], 0xFF6E7378u, 0.07f + 0.02f * g_anim.size, 6u + (U32)(3.f * g_anim.size)); }
    collapse_fx_start(&g_anim, peek32(ADDR_TIME_MS));
#ifdef HOST_TEST
    host_hook("collapse", &t);
#endif
    rubble_above(&t);

    { U32 q; for (q = 0; q < g_anim.nStrike; q++) if (g_anim.strikePart[q] == 1u) {
        Target tp; int alone = 0;
        if (inspect(g_anim.strikeEnt[q], &tp)) { cl_lenient = 0; alone = integ_for(&tp) != 0; cl_lenient = 0; }
        if (alone) torn_add(g_anim.strikeEnt[q], t.model); } }
    return 1;
}

#define MAX_PIECE_TRIS 6000u
static Vec3 g_pieceTri[MAX_PIECE_TRIS * 3u]; static U32 g_nPieceTri;
static void pieces_keep(void) {
    U32 t; g_nPieceTri = 0;
    for (t = 0; t < g_rm.nt && g_nPieceTri < MAX_PIECE_TRIS; t++) {
        U32 a = g_rm.tri[t * 3], b = g_rm.tri[t * 3 + 1], c = g_rm.tri[t * 3 + 2], fi = cl_vfrag[a]; Vec3 pa, pb, pc, e1, e2, n; float area2;
        if (fi >= CL_MAX_FRAG || cl_frag[fi].buried) continue;
        pa = g_rm.pos[a]; pb = g_rm.pos[b]; pc = g_rm.pos[c]; e1 = gm_sub(pb, pa); e2 = gm_sub(pc, pa); n = gm_cross(e1, e2); area2 = gm_dot(n, n);
        if (area2 < 0.04f) continue;       
        if (n.z < 0.f) { Vec3 x = pb; pb = pc; pc = x; }       
        g_pieceTri[g_nPieceTri * 3u] = pa; g_pieceTri[g_nPieceTri * 3u + 1u] = pb; g_pieceTri[g_nPieceTri * 3u + 2u] = pc; g_nPieceTri++;
    }
}
static void pieces_collide(const Target* t) {
    U32 i, k, v0, aux; char m[160]; int p;
    if (!g_nPieceTri) return;
    if (!read_col(t, &g_ci)) { g_nPieceTri = 0; return; }
    aux = (U16)(6u | (g_cm.nt ? (g_cAux[0] & 0xFF00u) : 0u)); v0 = g_cm.nv;
    if (g_cm.nv + g_nPieceTri * 3u > g_meshLimit || g_cm.nt + g_nPieceTri > g_meshLimit) { g_nPieceTri = (g_meshLimit - g_cm.nt) / 4u; if (g_cm.nv + g_nPieceTri * 3u > g_meshLimit) g_nPieceTri = (g_meshLimit - g_cm.nv) / 3u; }
    for (i = 0; i < g_nPieceTri; i++) {
        U32 vi[3]; for (k = 0; k < 3u; k++) { Vec3 q = g_pieceTri[i * 3u + k]; if (ab(q.x) > 255.f || ab(q.y) > 255.f || ab(q.z) > 255.f) break; g_cPos[g_cm.nv] = q; vi[k] = g_cm.nv++; }
        if (k < 3u) { g_cm.nv = v0 + i * 3u; continue; }
        if (gm_add_tri(&g_cm, vi[0], vi[1], vi[2], (U16)aux, 0) < 0) break;
    }
    g_nPieceTri = 0;
    if (g_cm.nv == v0) return;
    player_buried_before();
    if (col_finish() != 1 || commit_col(t) < 0) { p = cat(m, 0, 160, "[v4.4]   the pieces on the heap could not be put into the collision: "); cat(m, p, 160, g_why); logline(m); return; }
    player_buried_after();       
    p = cat(m, 0, 160, "[v4.4]   the pieces lying on the heap are in the collision too: "); p = dec(m, p, 160, g_cm.nt); cat(m, p, 160, " faces now"); logline(m);
}
static void anim_tick(void) {
    U32 now; Target t; GeoInfo gi; float ts, d, g, dt; int final; char m[200]; int p;
    danger_tick();
    if (!g_anim.phase) {
        if (g_nJob) {
            Job job = g_job[0]; U32 i;
            for (i = 1; i < g_nJob; i++) g_job[i - 1u] = g_job[i];
            g_nJob--;
            if (!anim_start(&job)) {
                p = cat(m, 0, 200, "[v4.4] collapse of model "); p = dec(m, p, 200, job.model); p = cat(m, p, 200, " not carried out: "); cat(m, p, 200, g_why); logline(m); g_anim.phase = 0;
                 
                if (job.upon && g_nHidden < MAX_HIDDEN && peek16(job.ent + 0x22u) == job.model) { hide_entity2(job.ent, 1); p = cat(m, 0, 200, "[v4.4]   model="); p = dec(m, p, 200, job.model); cat(m, p, 200, " stood on what came down: it goes with it"); logline(m); }
            }
        }
        return;
    }
    now = peek32(ADDR_TIME_MS);
    if (now == g_anim.lastMs) return;              
    if (now < g_anim.t0) { anim_free(); return; }  
    dt = (float)(now - g_anim.lastMs) / 1000.f; if (dt > 0.25f) dt = 0.25f;
    g_anim.lastMs = now; g_anim.frame++;
    ts = (float)(now - g_anim.t0) / 1000.f; d = anim_descent(ts);
    final = d >= g_anim.Dmax + 0.3f || ts > 20.f;
    g_why = "";
    if (!inspect(g_anim.ent, &t) || t.model != g_anim.model || t.geom != g_anim.geom) { anim_free(); logline("[v4.4] collapse broken off: the game has loaded the model afresh."); return; }
    if (!g_anim.colDone && (ts >= COLLAPSE_HOLD || final)) {
        g_anim.colDone = 1;
        if (collapse_collision(&t) < 0) { p = cat(m, 0, 200, "[v4.4]   collapse: COLLISION NOT UPDATED: "); cat(m, p, 200, g_why); logline(m); }
        if (!inspect(g_anim.ent, &t)) { anim_free(); return; }
    }
    if (!final && g_anim.every && g_anim.lastWrite && now - g_anim.lastWrite < g_anim.every) return;       
    g_anim.lastWrite = now;
    if (!read_render(t.geom, &gi) || !anim_load(&gi)) { anim_free(); logline("[v4.4] collapse broken off: its mesh could not be read back."); return; }
    g = (d - COLLAPSE_JOLT) / (0.75f * (g_anim.Dmax > 1.f ? g_anim.Dmax : 1.f)); if (g < 0.f) g = 0.f; if (g > 1.f) g = 1.f;
    g = g * g * (3.f - 2.f * g);
    if (final) { d = 1000.f; g = 1.f; }
    cl_pose(&g_rm, d, g);
#ifdef HOST_TEST
    { extern char* getenv(const char*); extern double atof(const char*); if (final && getenv("HOST_HIGHDBG")) { float zt = (float)atof(getenv("HOST_HIGHDBG")); U32 q, nn = 0; for (q = 0; q < g_rm.nt; q++) { U32 v0 = g_rm.tri[q * 3]; U16 fi = cl_vfrag[v0]; if (g_rm.pos[v0].z < zt) continue; if (fi < CL_MAX_FRAG && cl_frag[fi].buried) continue; if (nn++ < 12) printf("HIGH tri %u v (%.1f %.1f %.1f) frag %u%s\n", q, g_rm.pos[v0].x, g_rm.pos[v0].y, g_rm.pos[v0].z, fi, fi == CL_V_STATIC ? " (static)" : (fi == CL_V_HEAP ? " (heap)" : "")); } printf("HIGH %u triangles above %.1f stay in the end\n", nn, zt); } }
#endif
    if (final) { U32 keep = g_rm.nt; if (cl_finalize(&g_rm) && g_rm.nt < 1u) g_rm.nt = keep; pieces_keep(); gm_compact(&g_rm); }       
    if (write_geometry(&t, &gi, gi.nMat, 0u, 0) < 0) { p = cat(m, 0, 200, "[v4.4] collapse broken off: "); cat(m, p, 200, g_why); logline(m); anim_free(); return; }
    g_anim.geom = peek32(peek32(t.modelInfo + 0x1Cu) + 0x18u);
    if (final) {
        p = cat(m, 0, 200, "[v4.4] collapse of model "); p = dec(m, p, 200, g_anim.model); p = cat(m, p, 200, " over after "); p = number_f(m, p, 200, ts); p = cat(m, p, 200, " s, ");
        p = dec(m, p, 200, g_anim.frame); p = cat(m, p, 200, " frames; mesh now v "); p = dec(m, p, 200, g_rm.nv); p = cat(m, p, 200, " t "); p = dec(m, p, 200, g_rm.nt); logline(m);
        { Undo* u = undo_find(g_anim.model); if (u) u->keptOrig = g_anim.keptOrig + 1u; }       
        g_mark[g_nMark & (MAX_MARKS - 1u)].c = g_anim.centre; g_mark[g_nMark & (MAX_MARKS - 1u)].r = 10.f * g_anim.size + 6.f; g_nMark++;
        pieces_collide(&t);
         
        { U32 lod = 0, lf = 0; U8 kids = 0;
          if (mem_read(t.entity + 0x30u, &lod, 4) && lod && mem_read(lod + 0x34u, &kids, 1) && kids == 1u && lod_heap(lod)) { }       
          else if (g_nHidden < MAX_HIDDEN && lod && kids == 1u && mem_read(lod + 0x1Cu, &lf, 4) && (lf & 0x80u)) {
              Hidden* h = &g_hidden[g_nHidden++]; h->ent = t.entity; h->model = t.model; h->flags = 0u; h->lodFlags = lf; h->gone = 0u;
              lf &= ~0x80u; mem_write(lod + 0x1Cu, &lf, 4);
          } }
         
        { U32 q, nS = g_anim.nStrike, ents[MAX_STRIKES], from = g_anim.model, gen = g_anim.gen, nP = 0, nUpon = 0; Vec3 at[MAX_STRIKES]; float ar[MAX_STRIKES], gp[MAX_STRIKES]; U8 pt[MAX_STRIKES];
          g_strikeFootZ = g_anim.centre.z; g_strikeFallArea = cl_heapArea;
          for (q = 0; q < nS; q++) { ents[q] = g_anim.strikeEnt[q]; at[q] = g_anim.strikeAt[q]; ar[q] = g_anim.strikeArea[q]; pt[q] = g_anim.strikePart[q]; gp[q] = g_anim.strikeGap[q]; nP += pt[q] == 1u; nUpon += pt[q] >= 3u; }
          anim_free();
          if (nS > nP + nUpon) { p = cat(m, 0, 200, "[v4.4]   its rubble has landed on "); p = dec(m, p, 200, nS - nP - nUpon); cat(m, p, 200, nS - nP - nUpon == 1u ? " other object" : " other objects"); logline(m); }
          if (nP) { p = cat(m, 0, 200, "[v4.4]   "); p = dec(m, p, 200, nP); cat(m, p, 200, nP == 1u ? " other object stands against it and is drawn with the same textures" : " other objects stand against it and are drawn with the same textures"); logline(m); }
          if (nS && gen >= MAX_GEN) logline("[v4.4]   (that is enough in a row: what it has set off stays standing)");
          else for (q = 0; q < nS; q++) chain_strike(ents[q], at[q], ar[q], from, pt[q], gen + 1u, gp[q]); }
    }
}
static void crackq_clear(void);
static void collapse_reset(void) {
    anim_free(); g_nJob = 0; haze_reset(); snd_stop_all(); crackq_clear(); roads_restore(); g_dangerEnt = 0;
    while (g_nInteg) integ_free(&g_integ[g_nInteg - 1u]);
    memset(g_plain, 0, sizeof(g_plain));
}

#define CRACK_NEAR 6000u
static U16 g_crTri[CRACK_NEAR]; static U32 g_nCrTri, g_crAdded;
 
static int wall_at(Vec3 p, Vec3 n, float tol, float* w) {
    U32 k; int best = -1; float bd = tol * tol, ww[3];
    for (k = 0; k < g_nCrTri; k++) {
        U32 t = g_crTri[k]; Vec3 a = g_rPos[g_rTri[t * 3]], b = g_rPos[g_rTri[t * 3 + 1]], c = g_rPos[g_rTri[t * 3 + 2]], q; float d;
        if ((a.x > p.x + tol && b.x > p.x + tol && c.x > p.x + tol) || (a.x < p.x - tol && b.x < p.x - tol && c.x < p.x - tol)) continue;
        if ((a.y > p.y + tol && b.y > p.y + tol && c.y > p.y + tol) || (a.y < p.y - tol && b.y < p.y - tol && c.y < p.y - tol)) continue;
        if ((a.z > p.z + tol && b.z > p.z + tol && c.z > p.z + tol) || (a.z < p.z - tol && b.z < p.z - tol && c.z < p.z - tol)) continue;
        q = gm_closest_on_tri(p, a, b, c, ww); d = gm_dist2(p, q);
        if (d < bd) { bd = d; best = (int)t; w[0] = ww[0]; w[1] = ww[1]; w[2] = ww[2]; }
    }
    (void)n;
    return best;
}
 
static int crack_pair(Vec3 p, Vec3 side, Vec3 n, float half, U32* vl, U32* vr, U16* aux) {
    float w[3]; int t = wall_at(p, n, 0.08f, w), k, s; U32 idx[3], d;
    if (t < 0 || g_rm.nv + 2u > g_meshLimit) return -1;
    idx[0] = g_rTri[t * 3]; idx[1] = g_rTri[t * 3 + 1]; idx[2] = g_rTri[t * 3 + 2]; *aux = g_rAux[t];
    for (s = 0; s < 2; s++) {
        Vec3 q; float sg = s ? 1.f : -1.f; int v;
        q.x = p.x + side.x * half * sg + n.x * 0.04f; q.y = p.y + side.y * half * sg + n.y * 0.04f; q.z = p.z + side.z * half * sg + n.z * 0.04f;
        v = gm_add_vertex(&g_rm, q, idx, w, 3);
        if (v < 0) return -1;
        for (k = 0; k < (int)g_rm.nb; k++) { U8* c = g_rm.ba[k] + (U32)v * 4u; for (d = 0; d < 3u; d++) c[d] = (U8)(c[d] / 5u); }       
        if (s) *vr = (U32)v; else *vl = (U32)v;
    }
    return 0;
}
 
static void crack_line(Vec3 p, Vec3 u, Vec3 v, Vec3 n, float phi, float len, float width, U32 seed, int mayBranch) {
    U32 step = 0, vl = 0, vr = 0, pl, pr; float done = 0.f, dev = 0.f; U16 aux = 0, a2; int have = 0;
    while (done < len && step < 40u) {
        U32 h = cl_hash(seed, step, 0xC4ACu); float sn, cs, a, seg = 0.45f + 0.5f * cl_rnd(h), wNow = width * (1.f - 0.85f * done / len); Vec3 dir, side, q;
        dev = ((step & 1u) ? 1.f : -1.f) * (0.25f + 0.45f * cl_rnd(h >> 8)) + 0.3f * (cl_rnd(h >> 16) - 0.5f);       
        a = phi + dev; while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f;
        sincos_f(a, &sn, &cs);
        dir.x = u.x * cs + v.x * sn; dir.y = u.y * cs + v.y * sn; dir.z = u.z * cs + v.z * sn;
        side = gm_cross(n, dir);
        pl = vl; pr = vr;
        if (crack_pair(p, side, n, 0.5f * wNow, &vl, &vr, &a2) < 0) break;
        if (!have) aux = a2;
        if (have) {
            if (g_rm.nt + 2u > g_meshLimit || gm_add_tri(&g_rm, pl, vr, pr, aux, 0) < 0 || gm_add_tri(&g_rm, pl, vl, vr, aux, 0) < 0) break;       
            g_rm.flag[g_rm.nt - 1u] = 0; g_rm.flag[g_rm.nt - 2u] = 0; g_crAdded += 2u;
        }
        have = 1;
        if (mayBranch && step == 2u + (seed & 1u)) crack_line(p, u, v, n, phi + ((seed & 2u) ? 0.9f : -0.9f), 0.45f * (len - done), 0.6f * wNow, seed * 31u + 7u, 0);
        q.x = p.x + dir.x * seg; q.y = p.y + dir.y * seg; q.z = p.z + dir.z * seg; p = q; done += seg; step++;
    }
}
 
static void crack_list(Vec3 at, Vec3 n, float reach) {
    U32 i; float l;
    g_nCrTri = 0;
    for (i = 0; i < g_rm.nt && g_nCrTri < CRACK_NEAR; i++) {
        Vec3 a = g_rPos[g_rTri[i * 3]], b = g_rPos[g_rTri[i * 3 + 1]], c = g_rPos[g_rTri[i * 3 + 2]], nr;
        if (gm_far(&g_rm, i, at, reach)) continue;
        nr = gm_cross(gm_sub(b, a), gm_sub(c, a)); l = gm_sqrt(gm_dot(nr, nr));
        if (l < 1e-6f || gm_dot(nr, n) < 0.8f * l) continue;
        g_crTri[g_nCrTri++] = (U16)i;
    }
}
 
static int crack_axes(Vec3 pn, Vec3* u, Vec3* v) {
    float l;
    u->x = -pn.y; u->y = pn.x; u->z = 0.f; l = gm_sqrt(u->x * u->x + u->y * u->y);
    if (l < 1e-4f) return 0;
    u->x /= l; u->y /= l; *v = gm_cross(pn, *u);
    if (v->z < 0.f) { v->x = -v->x; v->y = -v->y; v->z = -v->z; u->x = -u->x; u->y = -u->y; }
    return 1;
}

#define CRACK_W0 0.06f       
#define CRACK_W1 0.08f
static void cracks_add(U32 ent, Vec3 S, Vec3 nrm, float rim, float q) {
    Target t; GeoInfo gi; Integ* integ; Vec3 Sl, nl, u, v, pn, p0; float w[3], l, total = 0.f, far; U32 i, k, n, nAny = 0, limit, rockIdx; int t0, grid;
    g_why = "";
    if (q <= 0.f || !inspect(ent, &t)) return;
    nl = dir_local(&t.frame, nrm);
    Sl = to_local(&t.frame, S);
    if (!read_render(t.geom, &gi)) return;
    if (q > 1.f) q = 1.f;
    g_crAdded = 0;
    limit = g_meshLimit - g_meshLimit / 4u;       
     
    if (nl.z <= 0.5f && nl.z >= -0.5f) {
        crack_list(Sl, nl, rim + 2.5f + 14.f * q);
        p0.x = Sl.x; p0.y = Sl.y; p0.z = Sl.z + rim * 1.05f;       
        t0 = g_nCrTri ? wall_at(p0, nl, 0.6f, w) : -1;
        if (t0 < 0 && g_nCrTri) { p0.z = Sl.z; t0 = wall_at(p0, nl, rim + 0.6f, w); }
        if (t0 >= 0) {
            Vec3 a = g_rPos[g_rTri[t0 * 3]], b = g_rPos[g_rTri[t0 * 3 + 1]], c = g_rPos[g_rTri[t0 * 3 + 2]], Cp = Sl; float d;
            pn = gm_cross(gm_sub(b, a), gm_sub(c, a)); l = gm_sqrt(gm_dot(pn, pn)); pn.x /= l; pn.y /= l; pn.z /= l;
            d = gm_dot(gm_sub(Cp, a), pn); Cp.x -= pn.x * d; Cp.y -= pn.y * d; Cp.z -= pn.z * d;       
            if (crack_axes(pn, &u, &v)) {
                n = 1u + (U32)(2.5f * q);
                for (k = 0; k < n && g_rm.nv < limit && g_rm.nt < limit; k++) {
                    U32 h = cl_hash(g_craters * 7u + k, t.model, 0x51DEu); float phi = 0.45f + 2.25f * cl_rnd(h), sn, cs, len = (2.8f + 8.f * q) * (0.6f + 0.8f * cl_rnd(h >> 8)); Vec3 st;
                    if ((h >> 20) % 5u == 0u) phi = -phi;                  
                    sincos_f(phi, &sn, &cs);
                    st.x = Cp.x + (u.x * cs + v.x * sn) * rim * 1.04f; st.y = Cp.y + (u.y * cs + v.y * sn) * rim * 1.04f; st.z = Cp.z + (u.z * cs + v.z * sn) * rim * 1.04f;
                    crack_line(st, u, v, pn, phi, len, CRACK_W0 + CRACK_W1 * q, h, q > 0.45f);
                }
            }
        }
    }

    integ = integ_find(t.model); grid = integ && clb_load(integ->block);
    { U32 rock = g_rockTried ? g_rockMat : 0u; rockIdx = 0xFFFFu; if (rock) for (i = 0; i < gi.nMat; i++) { U32 mat = 0; if (mem_read(gi.pMat + i * 4u, &mat, 4) && mat == rock) rockIdx = i; } }
    far = 15.f + 45.f * q;       
    for (i = 0; i < g_rm.nt; i++) {
        Vec3 a = g_rPos[g_rTri[i * 3]], b = g_rPos[g_rTri[i * 3 + 1]], c = g_rPos[g_rTri[i * 3 + 2]], nr, cen; int ci, cj, ck; U32 lab;
        g_rFlag[i] = 0;
        if ((g_rAux[i] & 0xFFFFu) == rockIdx) continue;       
        nr = gm_cross(gm_sub(b, a), gm_sub(c, a)); l = gm_sqrt(gm_dot(nr, nr));
        if (l < 6.f || nr.z > 0.3f * l || nr.z < -0.3f * l) continue;       
        cen.x = (a.x + b.x + c.x) / 3.f; cen.y = (a.y + b.y + c.y) / 3.f; cen.z = (a.z + b.z + c.z) / 3.f;
        if (gm_dist2(cen, Sl) > far * far && gm_dist2(gm_closest_on_tri(Sl, a, b, c, w), Sl) > far * far) continue;
        if (grid) {
            cen.x -= 0.3f * nr.x / l; cen.y -= 0.3f * nr.y / l;
            if (!cl_cell_of(cen, &ci, &cj, &ck)) continue;
            lab = cl_lab[cl_vi((U32)ci, (U32)cj, (U32)ck)];
            if (lab < 2u || (integ->fallen[lab >> 3] & (1u << (lab & 7u))) || (g_dmgModel == t.model && lab != g_dmgLab)) continue;       
        }
        g_rFlag[i] = 1; total += 0.5f * l; nAny++;
    }
    n = nAny ? 1u + (U32)(2.f * q) : 0u;
    for (k = 0; k < n && g_rm.nv < limit && g_rm.nt < limit; k++) {
        U32 h = cl_hash(g_craters * 13u + k, t.model, 0xFACEu), h2 = cl_hash(h, k, 0x0C4Au), pick = 0xFFFFFFFFu; float want = total * cl_rnd(h), run = 0.f, b0, b1, b2, phi, len; Vec3 a, b, c, st;
        for (i = 0; i < g_rm.nt; i++) {
            Vec3 nr;
            if (!g_rFlag[i]) continue;
            a = g_rPos[g_rTri[i * 3]]; b = g_rPos[g_rTri[i * 3 + 1]]; c = g_rPos[g_rTri[i * 3 + 2]]; nr = gm_cross(gm_sub(b, a), gm_sub(c, a));
            run += 0.5f * gm_sqrt(gm_dot(nr, nr)); pick = i;
            if (run >= want) break;
        }
        if (pick == 0xFFFFFFFFu) break;
        a = g_rPos[g_rTri[pick * 3]]; b = g_rPos[g_rTri[pick * 3 + 1]]; c = g_rPos[g_rTri[pick * 3 + 2]];
        pn = gm_cross(gm_sub(b, a), gm_sub(c, a)); l = gm_sqrt(gm_dot(pn, pn)); pn.x /= l; pn.y /= l; pn.z /= l;
        if (!crack_axes(pn, &u, &v)) continue;
        b0 = 0.2f + 0.6f * cl_rnd(h >> 9); b1 = (1.f - b0) * (0.25f + 0.5f * cl_rnd(h >> 17)); b2 = 1.f - b0 - b1;
        st.x = a.x * b0 + b.x * b1 + c.x * b2; st.y = a.y * b0 + b.y * b1 + c.y * b2; st.z = a.z * b0 + b.z * b1 + c.z * b2;
        phi = 0.7f + 1.75f * cl_rnd(h2); if (h2 & 0x100000u) phi = -phi;       
        len = (2.8f + 8.f * q) * (0.6f + 0.8f * cl_rnd(h2 >> 8));
        crack_list(st, pn, len + 1.5f);       
        crack_line(st, u, v, pn, phi, len, CRACK_W0 + CRACK_W1 * q, h2, q > 0.6f);
    }
    for (i = 0; i < g_rm.nt; i++) g_rFlag[i] = 0;
    if (!g_crAdded) return;
    if (write_geometry(&t, &gi, gi.nMat, 0u, 0) > 0) {
        char m[160]; int p = cat(m, 0, 160, "[v4.4]   cracks in the walls: "); p = dec(m, p, 160, g_crAdded / 2u); p = cat(m, p, 160, " pieces, mesh now t "); p = dec(m, p, 160, g_rm.nt); logline(m);
    }
}

#define MAX_CRACKQ 16u
#define CRACK_WAIT 3u
typedef struct { U32 ent, model, lab, due; Vec3 S, nrm; float rim, q; } CrackQ;
static CrackQ g_crackQ[MAX_CRACKQ]; static U32 g_nCrackQ;
static void cracks_later(U32 ent, Vec3 S, Vec3 nrm, float rim, float q) {
    CrackQ* c; U32 i;
    if (q <= 0.f || !ent) return;
    if (g_nCrackQ == MAX_CRACKQ) { for (i = 1; i < g_nCrackQ; i++) g_crackQ[i - 1u] = g_crackQ[i]; g_nCrackQ--; }       
    c = &g_crackQ[g_nCrackQ++]; c->ent = ent; c->model = peek16(ent + 0x22u); c->lab = g_dmgModel == c->model ? g_dmgLab : 0u; c->due = g_tickNo + CRACK_WAIT; c->S = S; c->nrm = nrm; c->rim = rim; c->q = q;
}
static void crackq_clear(void) { g_nCrackQ = 0; }
static void cracks_tick(void) {
    CrackQ c; U32 i, fl = 0;
    if (!g_nCrackQ || g_crackQ[0].due > g_tickNo || g_meshWriteTick + 1u >= g_tickNo) return;       
    c = g_crackQ[0]; for (i = 1; i < g_nCrackQ; i++) g_crackQ[i - 1u] = g_crackQ[i]; g_nCrackQ--;
    if (g_anim.phase && g_anim.model == c.model) return;                                  
    if (!mem_read(c.ent + 0x1Cu, &fl, 4) || ent_gone(c.ent) || peek16(c.ent + 0x22u) != c.model) return;       

    { Undo* u = undo_find(c.model); U32 atomic = peek32(c.ent + 0x18u); if (!u || !atomic || !u->curGeom || peek32(atomic + 0x18u) != u->curGeom) return; }
    if (c.lab) { g_dmgModel = c.model; g_dmgLab = c.lab; }
    cracks_add(c.ent, c.S, c.nrm, c.rim, c.q);
}

#define MAX_SHOTS 32u
typedef struct { Vec3 E; U32 type; Vec3 cam; U32 haveCam; } Shot;
static Shot g_shot[MAX_SHOTS]; static U32 g_nShot, g_dumpEnt;
static void dump_last(void) {
    Target t, to; Undo* u; ColInfo ci; GeoInfo gi; U8 hd[64], buf[2048]; U32 i, n, total = 0, left, at; char m[200]; int p;
    g_why = "";
    if (!g_dumpEnt || !inspect(g_dumpEnt, &t) || !(u = undo_find(t.model)) || !u->snap || !u->origCol) { logline("[v4.4] F9: nothing to write - blast a crater into the object first, then press F9."); return; }
    to = t; to.colData = u->origCol;
    if (!read_col(&to, &ci)) { logline("[v4.4] F9: the original collision could not be read."); return; }
    if (!game_file_open("SADestruction_model", t.model)) { logline("[v4.4] F9: the file could not be created."); return; }
    memset(hd, 0, sizeof(hd));
    hd[0] = 'S'; hd[1] = 'A'; hd[2] = 'D'; hd[3] = 'D'; put32(hd + 4, 1u); put32(hd + 8, t.model); put32(hd + 12, peek16(t.modelInfo + 0x12u));
    putf(hd + 16, t.frame.pos.x); putf(hd + 20, t.frame.pos.y); putf(hd + 24, t.frame.pos.z); putf(hd + 28, t.frame.c); putf(hd + 32, t.frame.s);
    n = g_nShot < MAX_SHOTS ? g_nShot : MAX_SHOTS; put32(hd + 36, n); put32(hd + 40, u->snapBytes); put32(hd + 44, g_cm.nv); put32(hd + 48, g_cm.nt); put32(hd + 52, ci.nSpheres);
    game_file_write(hd, 64u); game_file_write(u->bounds, sizeof(u->bounds)); total = 64u + (U32)sizeof(u->bounds);
    for (i = 0; i < n; i++) { const Shot* sh = &g_shot[(g_nShot - n + i) % MAX_SHOTS]; game_file_write(sh, sizeof(Shot)); total += (U32)sizeof(Shot); }       
    for (left = u->snapBytes, at = u->snap; left; ) { U32 k = left < sizeof(buf) ? left : (U32)sizeof(buf); if (!mem_read(at, buf, k)) memset(buf, 0, k); game_file_write(buf, k); at += k; left -= k; total += k; }
    game_file_write(g_cm.pos, g_cm.nv * 12u); game_file_write(g_cm.tri, g_cm.nt * 6u); game_file_write(g_cm.aux, g_cm.nt * 2u); total += g_cm.nv * 12u + g_cm.nt * 8u;
    for (i = 0; i < ci.nSpheres; i++) { if (!mem_read(ci.pSpheres + i * 0x14u, buf, 0x14u)) memset(buf, 0, 0x14u); game_file_write(buf, 0x14u); total += 0x14u; }
     
    n = 0;
    if (read_render(t.geom, &gi)) n = gi.nMat < 64u ? gi.nMat : 64u;
    put32(hd, n); game_file_write(hd, 4u); total += 4u;
    for (i = 0; i < n; i++) { U32 mat = 0, tex = 0; memset(buf, 0, 32u); if (mem_read(gi.pMat + i * 4u, &mat, 4) && mat && mem_read(mat, &tex, 4) && tex) mem_read(tex + 0x10u, buf, 32u); buf[31] = 0; game_file_write(buf, 32u); total += 32u; }
    game_file_close();
    p = cat(m, 0, 200, "[v4.4] F9: model "); p = dec(m, p, 200, t.model); p = cat(m, p, 200, " written to SADestruction_model"); p = dec(m, p, 200, t.model); p = cat(m, p, 200, ".bin ("); p = dec(m, p, 200, total);
    cat(m, p, 200, " bytes, next to this log): please send it along with the log."); logline(m);
}
static void blast_do(Vec3 E, U32 type) {
    const CraterSpec* sp; U32 ents[MAX_CAND], n, i, done = 0; Target tg[MAX_CAND]; int ok[MAX_CAND]; Kind kind[MAX_CAND];
    Vec3 S = { 0, 0, 0 }, nsum = { 0, 0, 0 }, nrm, C, Q, cam = { 0, 0, 0 }, camL; float best = 1e30f, len, R, h, dist, scale, rim, depth; char m[300]; int p, haveCam = 0; U32 iBest = 0;
    if (type > 12u) return;
    sp = &g_spec[type];
    if (sp->r <= 0.f || !position_ok(&E)) return;
    if (peek32(ADDR_CURR_AREA) != 0u) return;               
    load_sheet_surfaces();
    n = find_candidates(E, sp->r + sp->reach, ents); gm_probe_weight = 0.f;
     
    if (type == 2u || type == 3u || type == 10u) {
        U8 cm[0x48];
        if (mem_read(ADDR_CAMERA_MATRIX, cm, sizeof(cm))) { cam.x = f32(cm + 0x30); cam.y = f32(cm + 0x34); cam.z = f32(cm + 0x38); haveCam = position_ok(&cam) && gm_dist2(cam, E) > 1.f; }
    }
    { Shot* sh = &g_shot[g_nShot++ % MAX_SHOTS]; sh->E = E; sh->type = type; sh->cam = cam; sh->haveCam = (U32)haveCam; }

    { static U32 count; U32 mb;
      if ((count++ % 20u) == 0u && (mb = game_mem_free_mb()) != 0u) { p = cat(m, 0, 300, "[v4.4] memory: "); p = dec(m, p, 300, mb); p = cat(m, p, 300, " MB of address space free; changed objects "); p = dec(m, p, 300, g_nUndo); p = cat(m, p, 300, ", kept for F8 "); p = dec(m, p, 300, g_undoBytes >> 20); cat(m, p, 300, " MB"); logline(m); } }
    p = cat(m, 0, 300, "[v4.4] EXPLOSION type="); p = dec(m, p, 300, type); p = cat(m, p, 300, " pos="); p = vprint(m, p, 300, &E);
    p = cat(m, p, 300, " objects="); p = dec(m, p, 300, n); logline(m);
     
    for (i = 0; i < n; i++) {
        ColInfo ci; Vec3 El, Sl = { 0, 0, 0 }, nl = { 0, 0, 0 }; float b = 1e30f;
        g_why = ""; kind[i].prop = kind[i].shared = 0; g_sphereTris = 0;       
        ok[i] = inspect(ents[i], &tg[i]);
        if (!ok[i]) { log_skip(ents[i], "inspect"); continue; }
        if (g_anim.phase && g_anim.model == tg[i].model) { ok[i] = 0; g_why = "it is coming down right now"; log_skip(ents[i], "collapse"); continue; }
        if (!read_col(&tg[i], &ci)) { ok[i] = 0; log_skip(ents[i], "collision"); continue; }
        classify(&tg[i], &ci, &kind[i]);
        if (kind[i].shared) {
            ok[i] = 0;
            p = cat(m, 0, 300, "[v4.4]   model="); p = dec(m, p, 300, tg[i].model); p = cat(m, p, 300, " not changed: placed ");
            p = dec(m, p, 300, kind[i].instances); p = cat(m, p, 300, " times here, all copies share one mesh (collision ");
            p = number_f(m, p, 300, kind[i].wide); p = cat(m, p, 300, " m wide, "); p = number_f(m, p, 300, kind[i].base); p = cat(m, p, 300, " m at the foot, "); p = number_f(m, p, 300, kind[i].tall);
            p = cat(m, p, 300, " m high, type "); p = dec(m, p, 300, kind[i].special); cat(m, p, 300, ")"); logline(m);
            continue;
        }
        if (!kind[i].prop && kind[i].instances >= 2u) {
            p = cat(m, 0, 300, "[v4.4]   model="); p = dec(m, p, 300, tg[i].model); p = cat(m, p, 300, " stands here "); p = dec(m, p, 300, kind[i].instances); cat(m, p, 300, " times: its copies change with it"); logline(m);
        }
        El = to_local(&tg[i].frame, E);
        if (kind[i].prop) {
            ok[i] = 0;
            { U32 q; float reachP = sp->r * 1.2f;          
              gm_probe(&g_cm, El, reachP, 1, 0, &b, &Sl, &nl);
              for (q = 0; q < ci.nSpheres && q < 64u; q++) {
                  U32 a = ci.pSpheres + q * 0x14u; Vec3 c; float d;
                  c.x = peekf(a); c.y = peekf(a + 4u); c.z = peekf(a + 8u);
                  d = gm_sqrt(gm_dist2(El, c)) - peekf(a + 12u);
                  if (d < reachP && d * d < b) b = d > 0.f ? d * d : 0.f;
              } }
            if (b > 1e20f) continue;                         
            if (!g_propsEnabled) { p = cat(m, 0, 300, "[v4.4]   model="); p = dec(m, p, 300, tg[i].model); cat(m, p, 300, " is a prop; knocking over is switched off (F7)"); logline(m); continue; }
            if (topple(&tg[i], E) < 0) log_skip(ents[i], "prop");
            else done++;
            continue;
        }
        g_sphereTris = 1;
        if (ci.nSpheres && !read_col(&tg[i], &ci)) { ok[i] = 0; log_skip(ents[i], "collision"); continue; }       
        b = best;
        if (haveCam) { camL = to_local(&tg[i].frame, cam); gm_probe(&g_cm, El, sp->reach + 1.0f, 1, &camL, &b, &Sl, &nl); }
        else gm_probe(&g_cm, El, sp->reach + 1.0f, 1, 0, &b, &Sl, &nl);
        if (b < best) { best = b; S = to_world(&tg[i].frame, Sl); iBest = i; }
        nl = dir_world(&tg[i].frame, nl); nsum.x += nl.x; nsum.y += nl.y; nsum.z += nl.z;
    }
    g_sphereTris = 1;       
    len = gm_sqrt(gm_dot(nsum, nsum)); dist = gm_sqrt(best);
    if (best > 1e20f || dist > sp->reach || len < 1e-6f) { logline(done ? "[v4.4]   no surface in reach, no crater." : "[v4.4]   no surface in reach, nothing changed."); return; }
    nrm.x = nsum.x / len; nrm.y = nsum.y / len; nrm.z = nsum.z / len;
    if (haveCam) {

        Vec3 toC = gm_sub(cam, S); float lc = gm_sqrt(gm_dot(toC, toC));
        if (lc > 1e-3f) {
            toC.x /= lc; toC.y /= lc; toC.z /= lc;
            if (gm_dot(nrm, toC) < -0.1f) { nrm.x = -nrm.x; nrm.y = -nrm.y; nrm.z = -nrm.z; logline("[v4.4]   the blast was reported behind the face that was hit: crater opened towards the shooter"); }
            if ((E.x - S.x) * toC.x + (E.y - S.y) * toC.y + (E.z - S.z) * toC.z < 0.f) dist = 0.f;
        }
    } else if (dist > 0.05f) {       
        Vec3 toE; toE.x = (E.x - S.x) / dist; toE.y = (E.y - S.y) / dist; toE.z = (E.z - S.z) / dist;
        if (gm_dot(nrm, toE) < -0.2f) {

            if (nrm.z > 0.5f && toE.z < 0.f) { logline("[v4.4]   the blast was reported under the ground: crater dug from above all the same"); dist = 0.f; }
            else { nrm = toE; logline("[v4.4]   surface normals point away from the blast: using the blast direction"); } }
    }
     
    scale = 1.f - 0.5f * dist / sp->reach; rim = sp->r * scale; depth = sp->d * scale;
    R = (rim * rim + depth * depth) / (2.f * depth);

    if (!haveCam && dist > 0.05f && (peek16(tg[iBest].modelInfo + 0x12u) & 0x40u) && blast_behind(&tg[iBest], S, nrm, E, R, depth)) {
        nrm.x = -nrm.x; nrm.y = -nrm.y; nrm.z = -nrm.z;
        logline("[v4.4]   the blast went off behind the visible surface: crater dug from the side that is seen");
    }

    { U8 cm2[0x48]; Vec3 cam2;
      if (mem_read(ADDR_CAMERA_MATRIX, cm2, sizeof(cm2))) { cam2.x = f32(cm2 + 0x30); cam2.y = f32(cm2 + 0x34); cam2.z = f32(cm2 + 0x38);
          if (position_ok(&cam2) && gm_dist2(cam2, S) > 1.f && gm_dist2(cam2, S) < 120.f * 120.f && nrm.z < 0.5f) {
              Vec3 toC = gm_sub(cam2, S); float lc = gm_sqrt(gm_dot(toC, toC)); toC.x /= lc; toC.y /= lc; toC.z /= lc;
              if (gm_dot(nrm, toC) < -0.1f) { nrm.x = -nrm.x; nrm.y = -nrm.y; nrm.z = -nrm.z; dist = 0.f; scale = 1.f; rim = sp->r; depth = sp->d; R = (rim * rim + depth * depth) / (2.f * depth); logline("[v4.4]   the crater would have opened away from the viewer (a mound): turned round, opened towards him"); } } } }
    C.x = S.x + nrm.x * (R - depth); C.y = S.y + nrm.y * (R - depth); C.z = S.z + nrm.z * (R - depth);
    Q.x = C.x + nrm.x * R; Q.y = C.y + nrm.y * R; Q.z = C.z + nrm.z * R;
    h = 0.6f * rim; if (h < 0.6f) h = 0.6f;          
    g_mark[g_nMark & (MAX_MARKS - 1u)].c = C; g_mark[g_nMark & (MAX_MARKS - 1u)].r = R; g_nMark++;
    g_dumpEnt = ents[iBest];
    g_lastC = C; g_lastQ = Q; g_lastR = R; g_lastDist = dist; g_lastClarity = gm_probe_weight > 0.f ? len / gm_probe_weight : 0.f;
    p = cat(m, 0, 300, "[v4.4]   crater: surface="); p = vprint(m, p, 300, &S); p = cat(m, p, 300, " dist="); p = number_f(m, p, 300, dist);
    p = cat(m, p, 300, " normal="); p = vprint(m, p, 300, &nrm); p = cat(m, p, 300, " rim="); p = number_f(m, p, 300, rim);
    p = cat(m, p, 300, " depth="); p = number_f(m, p, 300, depth); logline(m);
    for (i = 0; i < n; i++) {
        Vec3 Cl, Ql; float uvM[8]; int rc, rr, note; U32 boxes, balls;
        if (!ok[i]) continue;
         
        g_why = "";
        if (!inspect(ents[i], &tg[i])) { log_skip(ents[i], "inspect"); continue; }
        Cl = to_local(&tg[i].frame, C); Ql = to_local(&tg[i].frame, Q);
        g_statHoleC = g_statHoleR = g_statShell = g_statShellC = 0;

#ifdef HOST_TEST
        g_dbgStayN = 0;
#endif
        { Vec3 Bw; Bw.x = S.x - nrm.x * depth; Bw.y = S.y - nrm.y * depth; Bw.z = S.z - nrm.z * depth;
          if (wall_spent(&tg[i], to_local(&tg[i].frame, Bw), dir_local(&tg[i].frame, nrm))) {
              p = cat(m, 0, 300, "[v4.4]   model="); p = dec(m, p, 300, tg[i].model); cat(m, p, 300, ": the wall is dug out as deep as it goes here: no deeper"); logline(m);
              { float q = collapse_damage(ents[i], S, rim); if (q > 0.f) cracks_later(ents[i], S, nrm, rim, q); } continue; } }
        if (prepare_col(&tg[i], Cl, R, Ql, h, depth, 1) < 0) { log_skip(ents[i], "collision"); if (g_why == FULL_TEXT) collapse_damage(ents[i], S, rim); continue; }
        gm_sheet_mode = 0; g_hookDepth = depth; g_skipObj = 0; g_roomWanted = 0; g_roomMade = 0; g_roomDimsOk = 0;
        shell_scan(&tg[i], Cl, R, Ql, h);
        if (g_skipObj) { log_skip(ents[i], "the blast went off inside its material"); continue; }
        note = g_shellNote;
        rc = prepare_col(&tg[i], Cl, R, Ql, h, depth, 0);
        if (rc < 0) { log_skip(ents[i], "collision"); if (g_why == FULL_TEXT) collapse_damage(ents[i], S, rim); continue; }       
        if (rc == 0) continue;                               
        boxes = g_ci.boxesConverted; balls = g_ci.spheresConverted;
         
        rock_mapping(&tg[i].frame, nrm, uvM);
        rr = apply_render(&tg[i], Cl, R, Ql, h, depth, uvM);
        if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }       
        if (rr < 0) { log_skip(ents[i], "render"); if (g_why == FULL_TEXT) collapse_damage(ents[i], S, rim); continue; }
        p = cat(m, 0, 300, "[v4.4]   model="); p = dec(m, p, 300, tg[i].model);
        if (rc == 2 || rr == 2) {                            
            hide_entity(ents[i]); cat(m, p, 300, " destroyed completely (nothing left inside the blast)"); logline(m); done++; continue;
        }
        if (rr == 0) { cat(m, p, 300, ": visible mesh not inside the crater, left unchanged"); logline(m); continue; }
        p = cat(m, p, 300, " RW v "); p = dec(m, p, 300, g_statRv0); p = cat(m, p, 300, "->"); p = dec(m, p, 300, g_statRv1);
        p = cat(m, p, 300, " t "); p = dec(m, p, 300, g_statRt0); p = cat(m, p, 300, "->"); p = dec(m, p, 300, g_statRt1);
        p = cat(m, p, 300, " atomics="); p = dec(m, p, 300, g_statAtomics);
        if (commit_col(&tg[i]) < 0) { p = cat(m, p, 300, " | COLLISION NOT UPDATED: "); cat(m, p, 300, g_why); logline(m); }
        else {
            p = cat(m, p, 300, " | COL v "); p = dec(m, p, 300, g_statCv0); p = cat(m, p, 300, "->"); p = dec(m, p, 300, g_statCv1);
            p = cat(m, p, 300, " t "); p = dec(m, p, 300, g_statCt0); p = cat(m, p, 300, "->"); p = dec(m, p, 300, g_statCt1);
            p = cat(m, p, 300, " groups="); p = dec(m, p, 300, g_statGroups);
            if (boxes) { p = cat(m, p, 300, " boxes->tris="); p = dec(m, p, 300, boxes); }
            if (balls) { p = cat(m, p, 300, " spheres->tris="); p = dec(m, p, 300, balls); }
            if (g_statHoleC || g_statHoleR) { p = cat(m, p, 300, " holes(render/col)="); p = dec(m, p, 300, g_statHoleR); p = cat(m, p, 300, "/"); p = dec(m, p, 300, g_statHoleC); }
            if (g_roomWanted) p = cat(m, p, 300, g_roomMade ? " - through the wall: a room behind it" : " - through the wall (no room for a room behind it)");
            if (g_statShell || g_statShellC) { p = cat(m, p, 300, " broke through(render/col)="); p = dec(m, p, 300, g_statShell); p = cat(m, p, 300, "/"); p = dec(m, p, 300, g_statShellC); }
            if (note == 1) p = cat(m, p, 300, " (hollow inside: stays solid)"); else if (note == 2) p = cat(m, p, 300, " (nothing below: stays solid)");
            else if (note == 3) p = cat(m, p, 300, " (blast behind the surface: stays solid)");
            if (!(peek16(tg[i].modelInfo + 0x12u) & 0x40u)) p = cat(m, p, 300, gm_sheet_mode ? " [double-sided, space behind]" : " [double-sided]");
            logline(m);
            { float q = collapse_damage(ents[i], S, rim); if (q > 0.f) cracks_later(ents[i], S, nrm, rim, q); }
        }
        done++;
    }
    if (done) g_craters++;
    if (!done) logline("[v4.4]   nothing changed.");
}

typedef struct { Vec3 pos; U32 type; } Pending;
static Pending g_queue[32]; static U32 g_qHead, g_qTail;
static U8 g_seenActive[NUM_EXPLOSIONS]; static U32 g_seenStamp[NUM_EXPLOSIONS]; static Vec3 g_seenPos[NUM_EXPLOSIONS];
static void enqueue(Vec3 pos, U32 type) {
    U32 next = (g_qTail + 1u) & 31u;
    if (next == g_qHead) return;                  
    g_queue[g_qTail].pos = pos; g_queue[g_qTail].type = type; g_qTail = next;
}
static int g_destroyOn = 1;       
static void poll_explosions(void) {
    U32 i;
    for (i = 0; i < NUM_EXPLOSIONS; i++) {
        U32 a = ADDR_EXPLOSIONS + i * EXPLOSION_SIZE, active = peek8(a + 0x28u), stamp; Vec3 pos;
        if (!active) { g_seenActive[i] = 0; continue; }
        stamp = peek32(a + 0x20u);                 
        pos.x = peekf(a + 4u); pos.y = peekf(a + 8u); pos.z = peekf(a + 0xCu);
        if (g_seenActive[i] && g_seenStamp[i] == stamp && g_seenPos[i].x == pos.x && g_seenPos[i].y == pos.y && g_seenPos[i].z == pos.z) continue;
        g_seenActive[i] = 1; g_seenStamp[i] = stamp; g_seenPos[i] = pos;
        if (!g_destroyOn) continue;       
        enqueue(pos, peek32(a));
    }
}
static void blast(Vec3 E, U32 type) { blast_do(E, type); g_sphereTris = 0; }
static void process_queue(void) {
    U32 k;
    for (k = 0; k < CRATERS_PER_FRAME && g_qHead != g_qTail; k++) {
        Pending e = g_queue[g_qHead]; g_qHead = (g_qHead + 1u) & 31u;
        blast(e.pos, e.type);
    }
}

static U32 g_plMtx, g_plEnt; static Vec3 g_plPos; static float g_plBelow, g_plFeet; static int g_plNear;
static float ground_below(Vec3 p, float reach) {
    U8 point[0x2c]; U32 obj = 0; Vec3 to = p; to.z -= reach;
    memset(point, 0, sizeof(point));
    return game_line_of_sight(&p, &to, point, &obj) ? p.z - f32(point + 8) : -1.f;
}
static void player_before(void) {
    U32 i, n = g_nMark < MAX_MARKS ? g_nMark : MAX_MARKS;
    g_plNear = 0; g_plEnt = 0; g_plMtx = 0; g_plFeet = 0.7f;
    if (!mem_read(ADDR_PLAYER_VEHICLE, &g_plEnt, 4) || !g_plEnt) { g_plFeet = 1.0f; if (!mem_read(ADDR_PLAYER_PED, &g_plEnt, 4) || !g_plEnt) return; }
    if (!mem_read(g_plEnt + 0x14u, &g_plMtx, 4) || !g_plMtx || !mem_read(g_plMtx + 0x30u, &g_plPos, 12) || !position_ok(&g_plPos)) return;
    for (i = 0; i < n && !g_plNear; i++) { float d = g_mark[i].r + 3.f; if (gm_dist2(g_plPos, g_mark[i].c) < d * d) g_plNear = 1; }
    if (g_plNear) g_plBelow = ground_below(g_plPos, 40.f);
}
static void lift_player(void) {
    U8 point[0x2c]; U32 obj = 0, k, n = 0; Vec3 p = g_plPos, v, from, to; float top, lowest, feet, now, floorZ, h[12]; int standing;
    if (!g_plNear) return;
    now = ground_below(p, 40.f);
    if (now < 0.f ? g_plBelow < 0.f : g_plBelow >= 0.f && now > g_plBelow - 0.05f && now < g_plBelow + 0.05f) return;       
    standing = g_plBelow >= 0.f && g_plBelow < 2.f;
    if (!standing && now >= 0.f && (g_plBelow < 0.f || now < g_plBelow)) return;       
    feet = standing ? g_plBelow : g_plFeet;
    floorZ = p.z - feet + 0.05f;                               
    top = p.z + 150.f;                                         
    for (k = 0; k < 12u && top > floorZ; k++) {                
        from = p; from.z = top; to = p; to.z = floorZ;
        memset(point, 0, sizeof(point)); obj = 0;
        if (!game_line_of_sight(&from, &to, point, &obj)) break;
        h[n] = f32(point + 8);
        if (!(h[n] < top - 0.01f)) break;
        top = h[n++] - 0.3f;
    }
    if (!n) return;                                            
     
    for (k = n - 1u; k > 0u && h[k - 1u] - h[k] < 2.f * feet + 0.2f; k--) { }
    lowest = h[k];
    p.z = lowest + feet + 0.1f;
    if (mem_write(g_plMtx + 0x30u, &p, 12)) {
        if (mem_read(g_plEnt + 0x44u, &v, 12)) { v.z = 0.f; mem_write(g_plEnt + 0x44u, &v, 12); }
        logline("[v4.4] F8: the player stood in a crater - put on top of the ground.");
    }
}
 
static void reset_all(void) {
    U32 i, nRender = 0, nCol = 0, nShown = 0, pool = 0, storage = 0, flagsArr = 0, cap = 0; char m[200]; int p;
    if (mem_read(ADDR_BUILDING_POOL, &pool, 4) && pool) { mem_read(pool, &storage, 4); mem_read(pool + 4u, &flagsArr, 4); mem_read(pool + 8u, &cap, 4); }
    if (cap > 100000u) cap = 100000u;
    grave_tick(1); memset(g_modelFell, 0, sizeof(g_modelFell)); memset(g_rooms, 0, sizeof(g_rooms)); g_nRooms = 0;
    collapse_reset();
    player_before();
    for (i = 0; i < g_nUndo; i++) {
        Undo* u = &g_undo[i]; U32 mi = 0, miAtomic = 0, colModel = 0; U8 cm[0x30], atom[0x20];
        mem_read(ADDR_MODEL_INFO_PTRS + u->model * 4u, &mi, 4);
        if (u->snap) {
            if (mi && mem_read(mi + 0x1Cu, &miAtomic, 4) && miAtomic && mem_read(miAtomic, atom, sizeof(atom)) && atom[0] == 1u && u32(atom + 0x18) == u->curGeom) {
                Target t; GeoInfo gi; U32 nMat;
                memset(&t, 0, sizeof(t)); t.model = u->model; t.modelInfo = mi; t.geom = u->curGeom;
                g_why = "";
                if (read_render(u->curGeom, &gi) && (nMat = snapshot_load(u->snap, &gi)) != 0u && write_geometry(&t, &gi, nMat, 0u, 1) > 0) nRender++;
                else { p = cat(m, 0, 200, "[v4.4] F8: model "); p = dec(m, p, 200, u->model); p = cat(m, p, 200, " could not be restored: "); cat(m, p, 200, g_why); logline(m); }
            }
            game_free(u->snap);
        }
        if (u->origCol) {
            if (mi && mem_read(mi + 0x14u, &colModel, 4) && colModel && mem_read(colModel, cm, sizeof(cm)) && u32(cm + 0x2c) == u->curCol && (cm[0x29] & 2u)) {
                col_planes_off(u->curCol); col_planes_off(u->origCol);
                memcpy(cm, u->bounds, sizeof(u->bounds)); put32(cm + 0x2c, u->origCol);
                if (mem_write(colModel, cm, sizeof(cm))) { col_free(u->curCol); nCol++; }
                else col_free(u->origCol);
            } else col_free(u->origCol);                
        }
    }
    g_nUndo = 0; g_undoBytes = 0; g_undoFull = 0;
    if (g_pendSnap) { game_free(g_pendSnap); g_pendSnap = 0; }
     
    for (i = 0; i < g_nHidden; i++) {
        Hidden* h = &g_hidden[i]; U32 f = 0, lod = 0, idx;
        if (!storage || !flagsArr || h->ent < storage || (h->ent - storage) % BUILDING_SIZE) continue;
        idx = (h->ent - storage) / BUILDING_SIZE;
        if (idx >= cap || (peek8(flagsArr + idx) & 0x80u) || peek16(h->ent + 0x22u) != h->model) continue;
        if (mem_read(h->ent + 0x1Cu, &f, 4)) { f |= h->flags & 0x81u; mem_write(h->ent + 0x1Cu, &f, 4); nShown++; }
        if (mem_read(h->ent + 0x30u, &lod, 4) && lod && mem_read(lod + 0x1Cu, &f, 4)) { f |= h->lodFlags & 0x80u; mem_write(lod + 0x1Cu, &f, 4); }
    }
    g_nHidden = 0;
    for (i = 0; i < g_nFallen; i++) {
        Fallen* fl = &g_fallen[i]; U16 model = 0; U8 type = 0; U32 at = 0, now = 0;
        if (mem_read(fl->obj + 0x22u, &model, 2) && model == fl->model && mem_read(fl->obj + 0x13Cu, &type, 1) && type == 3u &&
            mem_read(fl->obj + 0x150u, &at, 4) && at == fl->removeAt && mem_read(ADDR_TIME_MS, &now, 4)) mem_write(fl->obj + 0x150u, &now, 4);       
    }
    g_nFallen = 0;
    memset(g_slab, 0, sizeof(g_slab));
    g_qHead = g_qTail = 0;
    p = cat(m, 0, 200, "[v4.4] F8 reset: visible mesh restored on "); p = dec(m, p, 200, nRender); p = cat(m, p, 200, " objects, collision on "); p = dec(m, p, 200, nCol);
    p = cat(m, p, 200, ", objects shown again: "); p = dec(m, p, 200, nShown); cat(m, p, 200, "."); logline(m);
    { U32 nl = lights_restore(), no = occluders_restore();
      if (nl || no) { p = cat(m, 0, 200, "[v4.4] F8 reset: lights on again: "); p = dec(m, p, 200, nl); p = cat(m, p, 200, ", view-blocking boxes back: "); p = dec(m, p, 200, no); cat(m, p, 200, "."); logline(m); } }
    lift_player();
    g_nMark = 0;
}

static int g_heapCheck, g_heapBad, g_f11Pressed; static const char* g_heapOkAt = "never yet"; static U32 g_heapOkTick;
#ifdef HOST_TEST
static int host_heap_ok = 1;       
static U32 host_heaps(void** h) { h[0] = h[1] = 0; return 2; }
#define GetProcessHeaps(n, h) host_heaps(h)
#define HeapValidate(h, f, p) host_heap_ok
#else
DLLIMPORT U32 WINAPI GetProcessHeaps(U32, void**);
DLLIMPORT int WINAPI HeapValidate(void*, U32, const void*);
#endif
static void heap_check(const char* when) {
    void* h[64]; U32 n, i; char m[400]; int p; const char* step = g_step;
    if (!g_heapCheck || g_heapBad) return;
    g_step = "checking the heaps (F11)";
    n = GetProcessHeaps(64u, h); if (n > 64u) n = 64u;
    for (i = 0; i < n; i++) if (!HeapValidate(h[i], 0u, 0) && !HeapValidate(h[i], 0u, 0) && !HeapValidate(h[i], 0u, 0)) {       
        g_heapBad = 1;
        p = cat(m, 0, 400, "[v4.4] *** HEAP DAMAGED *** heap "); p = dec(m, p, 400, i + 1u); p = cat(m, p, 400, " of "); p = dec(m, p, 400, n); p = cat(m, p, 400, " is not in order. Found "); p = cat(m, p, 400, when); logline(m);
        p = cat(m, 0, 400, "[v4.4]   the heaps were last found in order "); p = dec(m, p, 400, g_tickNo - g_heapOkTick); p = cat(m, p, 400, " frames ago, "); p = cat(m, p, 400, g_heapOkAt); p = cat(m, p, 400, "; meshes written by the mod so far: "); p = dec(m, p, 400, g_meshWrites); logline(m);
        logline("[v4.4]   (the game will probably crash soon. Please send this log: the two lines above say between which moments the damage was done.)");
        g_step = step; return;
    }
    g_heapOkAt = when; g_heapOkTick = g_tickNo; g_step = step;
}
static int g_f6Pressed, g_f9Pressed, g_f5Pressed, g_f10Pressed;

#define MENU_ITEMS 5u
static int g_menuOpen; static U32 g_menuSel; static U32 g_menuResetAt;
#ifdef SA_ENDUSER
static int g_menuAct = -1;
#endif
static void menu_do(U32 item) {
    if (item == 0u) g_destroyOn = !g_destroyOn;
    else if (item == 1u) g_collapseOn = !g_collapseOn;
    else if (item == 2u) g_propsEnabled = !g_propsEnabled;
    else if (item == 3u) { g_step = "menu: putting everything back"; reset_all(); g_menuResetAt = peek32(ADDR_TIME_MS) | 1u; }
    else g_menuOpen = 0;
}
static void frame_tick2(int f8Pressed, int f7Pressed) {
    U32 w0;
    g_tickNo++;
    if (g_f11Pressed) { g_f11Pressed = 0; g_heapCheck = !g_heapCheck; g_heapBad = 0; g_heapOkAt = "never yet"; g_heapOkTick = g_tickNo;
        logline(g_heapCheck ? "[v4.4] F11: heap check ON (the mod checks the memory of the game before and after everything it does - slower; F11 again switches it off)." : "[v4.4] F11: heap check OFF."); }
    if (g_heapCheck && (g_qHead != g_qTail || g_anim.phase || g_nJob || g_nCrackQ || f8Pressed || (g_tickNo % 60u) == 0u)) heap_check("at the START of the mod's turn - the damage was done while the game itself ran (or a driver, or another mod)");
    if (g_passive) {       
        if (g_heapCheck && (g_tickNo % 60u) == 0u) heap_check("while the mod was PASSIVE (it changed nothing): the game, a driver or another mod did it");
        g_f6Pressed = g_f9Pressed = g_f5Pressed = g_f10Pressed = 0; return;
    }
    w0 = g_meshWrites;
#ifdef SA_ENDUSER
    if (g_f6Pressed) { g_f6Pressed = 0; g_menuOpen = !g_menuOpen; }
    if (g_menuAct >= 0) { menu_do((U32)g_menuAct); g_menuAct = -1; w0 = g_meshWrites; }
    f7Pressed = 0; g_f9Pressed = g_f5Pressed = g_f10Pressed = g_f11Pressed = 0;
#endif
    if (g_f6Pressed) { g_f6Pressed = 0; g_collapseOn = !g_collapseOn; logline(g_collapseOn ? "[v4.4] F6: collapsing buildings ON." : "[v4.4] F6: collapsing buildings OFF."); }
    if (f7Pressed) { g_propsEnabled = !g_propsEnabled; logline(g_propsEnabled ? "[v4.4] F7: knocking over props ON." : "[v4.4] F7: knocking over props OFF."); }
    g_step = "looking for new explosions"; poll_explosions();
    if (f8Pressed) { g_step = "F8: putting everything back"; reset_all(); heap_check("right after F8 (everything put back)"); w0 = g_meshWrites; }
    { U32 q0 = g_qHead; g_step = "craters of an explosion"; process_queue(); if (q0 != g_qHead) { heap_check("right after the mod made the craters of an explosion"); w0 = g_meshWrites; } }
    g_step = "a building coming down (one frame of it)"; anim_tick(); if (g_meshWrites != w0) { heap_check("right after the mod wrote one frame of a collapse (or began or ended one)"); w0 = g_meshWrites; }
    g_step = "cracks in a wall"; cracks_tick(); if (g_meshWrites != w0) { heap_check("right after the mod wrote cracks into a wall"); w0 = g_meshWrites; }
    if (g_nGrave) { g_step = "letting go of replaced meshes"; grave_tick(0); }
    g_step = "dust, shaking, noise"; if (haze_any()) { U32 now = peek32(ADDR_TIME_MS); haze_tick(now); shake_tick(now); } snd_tick();
    if (g_f9Pressed) { g_step = "F9: writing the object to a file"; g_f9Pressed = 0; dump_last(); }
    if (g_f10Pressed) { g_f10Pressed = 0; occlusion_all(!g_occAllOff); }
    if (g_f5Pressed) {       
        g_f5Pressed = 0; g_hitsPercent = g_hitsPercent == CL_HITS_PERCENT ? 1u : CL_HITS_PERCENT;
        logline(g_hitsPercent == 1u ? "[v4.4] F5: test mode ON - a single hit brings a building down." : "[v4.4] F5: test mode OFF - buildings take their full number of hits again.");
    }
    g_step = 0;
}
static void frame_tick(int f8Pressed) { frame_tick2(f8Pressed, 0); }

#ifndef HOST_TEST
static char g_logpath[MAX_PATH];
static U32 g_chain;
static int g_hooked;
typedef U8 (__cdecl *LineOfSightFn)(const Vec3*, const Vec3*, void*, void**, U8, U8, U8, U8, U8, U8, U8, U8);
typedef void (__cdecl *VoidFn)(void);
typedef U32 (__cdecl *Fn1)(U32);
typedef U32 (__cdecl *Fn2)(U32, U32);
typedef U32 (__cdecl *Fn3)(U32, U32, U32);

static int addr_ok(U32 a, U32 n) { return a >= 0x10000u && n && a < 0xFFFF0000u - n; }
static int mem_read(U32 a, void* out, U32 n) {
    U32 got = 0;
    return addr_ok(a, n) && ReadProcessMemory(GetCurrentProcess(), (const void*)a, out, n, &got) && got == n;
}
static int mem_write(U32 a, const void* src, U32 n) {
    U32 put = 0;
    return addr_ok(a, n) && WriteProcessMemory(GetCurrentProcess(), (void*)a, src, n, &put) && put == n;
}
static U32 peek32(U32 a) { return *(const U32*)a; }
static U32 peek16(U32 a) { return *(const U16*)a; }
static U32 peek8(U32 a) { return *(const U8*)a; }
static float peekf(U32 a) { return *(const float*)a; }
static void logline(const char* s) {
    U32 n = 0; void* h;
#ifdef SA_ENDUSER
    (void)s; (void)n; (void)h; return;       
#endif
    h = CreateFileA(g_logpath, 0x40000000u, 1u, 0, 4u, 0x80u, 0);
    if (h == (void*)-1) return;
    SetFilePointer(h, 0, 0, 2u);
    WriteFile(h, s, slen(s), &n, 0); WriteFile(h, "\r\n", 2, &n, 0); CloseHandle(h);
}
static int game_line_of_sight(const Vec3* from, const Vec3* to, U8* colPoint, U32* entity) {
    return ((LineOfSightFn)ADDR_LINE_OF_SIGHT)(from, to, colPoint, (void**)entity, 1, 0, 0, 0, 0, 0, 0, 0) != 0;    
}
static void game_remove_planes(U32 colData) { ((Fn1)ADDR_REMOVE_TRI_PLANES)(colData); }
static U32 game_malloc(U32 size) { return ((Fn1)ADDR_MEM_MALLOC)(size); }
static void game_free(U32 ptr) { ((Fn1)ADDR_MEM_FREE)(ptr); }
static U32 rw_geom_create(U32 nv, U32 nt, U32 format) { return ((Fn3)ADDR_GEOM_CREATE)(nv, nt, format); }
static void rw_geom_destroy(U32 geom) { ((Fn1)ADDR_GEOM_DESTROY)(geom); }
static U32 rw_geom_unlock(U32 geom) { return ((Fn1)ADDR_GEOM_UNLOCK)(geom); }
static int rw_matlist_append(U32 matList, U32 material) { return (int)((Fn2)ADDR_MATLIST_APPEND)(matList, material); }
static void rw_atomic_set_geometry(U32 atomic, U32 geom) { ((Fn3)ADDR_ATOMIC_SET_GEOM)(atomic, geom, 0); }
static U32 rw_raster_create(U32 w, U32 h, U32 depth, U32 flags) { return ((U32 (__cdecl*)(U32, U32, U32, U32))ADDR_RASTER_CREATE)(w, h, depth, flags); }
static U32 rw_raster_lock(U32 raster, U32 level, U32 mode) { return ((Fn3)ADDR_RASTER_LOCK)(raster, level, mode); }
static void rw_raster_unlock(U32 raster) { ((Fn1)ADDR_RASTER_UNLOCK)(raster); }
static void rw_raster_destroy(U32 raster) { ((Fn1)ADDR_RASTER_DESTROY)(raster); }
static U32 rw_raster_num_levels(U32 raster) { return ((Fn1)ADDR_RASTER_NUM_LEVELS)(raster); }
static U32 rw_texture_create(U32 raster) { return ((Fn1)ADDR_TEXTURE_CREATE)(raster); }
static U32 rw_material_create(void) { return ((U32 (__cdecl*)(void))ADDR_MATERIAL_CREATE)(); }
static void rw_material_set_texture(U32 material, U32 texture) { ((Fn2)ADDR_MATERIAL_SET_TEX)(material, texture); }
static U32 game_object_create(U32 model) { return ((Fn2)ADDR_OBJECT_CREATE)(model, 0); }
static void game_world_add(U32 entity) { ((Fn1)ADDR_WORLD_ADD)(entity); }
static U32 rw_d3d9_get_usage(U32 geom) { return ((Fn1)ADDR_D3D9_GET_USAGE)(geom); }
 
typedef void (__fastcall *PrtFn)(U32 self, U32 spare, const Vec3* pos, const Vec3* vel, float timeSince, const float* mult, float rotZ, float lightMult, float lightMultLimit, U32 createLocal);
typedef void (__fastcall *DebrisFn)(U32 self, U32 spare, const Vec3* pos, const U32* rgba, float scale, U32 amount);
typedef void (__fastcall *ShakeFn)(U32 self, U32 spare, float strength, float x, float y, float z);
static void game_fx_smoke(const Vec3* pos, const Vec3* vel, const float* rgba, float size, float life) {
    U32 sys = 0; float mult[7];
    if (!mem_read(ADDR_FX + 0x20u, &sys, 4) || !sys) return;       
    mult[0] = rgba[0]; mult[1] = rgba[1]; mult[2] = rgba[2]; mult[3] = rgba[3]; mult[4] = size; mult[5] = 0.f; mult[6] = life;
    ((PrtFn)ADDR_FX_ADD_PARTICLE)(sys, 0, pos, vel, 0.f, mult, -1.f, 1.2f, 0.6f, 0);
}
typedef U8 (__cdecl *WaterLevelFn)(float x, float y, float z, float* level, float* big, float* small);
static int game_water_level(float x, float y, float* level) { float b = 0.f, sm = 0.f; *level = 0.f; return ((WaterLevelFn)0x6E8580u)(x, y, 0.f, level, &b, &sm) != 0; }       
static void game_fx_debris(const Vec3* pos, U32 rgba, float scale, U32 amount) {
    U32 sys = 0;
    if (!mem_read(ADDR_FX + 0x0Cu, &sys, 4) || !sys) return;       
    ((DebrisFn)ADDR_FX_ADD_DEBRIS)(ADDR_FX, 0, pos, &rgba, scale, amount);
}
static void game_cam_shake_now(float strength) { ((void (__cdecl*)(U32, float))ADDR_CAM_SHAKE_NOPOS)(ADDR_CAMERA, strength); }

typedef void (__fastcall *DangerCtorFn)(U32 self, U32 spare, U32 entity, float radius);
typedef U32 (__cdecl *GlobalGroupFn)(void);
typedef U32 (__fastcall *EventAddFn)(U32 self, U32 spare, U32 event, U32 flag);
typedef void (__fastcall *DeleteDtorFn)(U32 self, U32 spare, U32 flags);
static void game_danger(U32 entity, float radius) {
    U32 ev[12]; U32 grp, vt;
    if (!entity) return;
    ((DangerCtorFn)0x4B2600u)((U32)(void*)ev, 0u, entity, radius);
    grp = ((GlobalGroupFn)0x4ABA50u)();
    if (grp) ((EventAddFn)0x4AB420u)(grp, 0u, (U32)(void*)ev, 0u);
    vt = ev[0]; if (vt) ((DeleteDtorFn)(*(U32*)vt))((U32)(void*)ev, 0u, 0u);
}
typedef void (__fastcall *RoadsFn)(U32 self, U32 spare, float x0, float x1, float y0, float y1, float z0, float z1, U32 off, U32 cars, U32 back);
static void game_roads_off(float x0, float x1, float y0, float y1, float z0, float z1, int off, int cars, int back) {
    ((RoadsFn)0x452C80u)(0x96F050u, 0u, x0, x1, y0, y1, z0, z1, (U32)(off != 0), (U32)(cars != 0), (U32)(back != 0));       
}

typedef struct { char* data; U32 len, rec, user, flags, loops, next, res; } WaveHdr;
DLLIMPORT U32 WINAPI waveOutOpen(void**, U32, const void*, U32, U32, U32);
DLLIMPORT U32 WINAPI waveOutPrepareHeader(void*, WaveHdr*, U32);
DLLIMPORT U32 WINAPI waveOutUnprepareHeader(void*, WaveHdr*, U32);
DLLIMPORT U32 WINAPI waveOutWrite(void*, WaveHdr*, U32);
DLLIMPORT U32 WINAPI waveOutReset(void*);
DLLIMPORT U32 WINAPI waveOutClose(void*);
#define SND_HDRS 8u
static void* g_wo; static WaveHdr g_woHdr[SND_HDRS]; static short g_woBuf[SND_HDRS][2205u * 2u]; static U8 g_woBusy[SND_HDRS];
static void snd_reap(void) { U32 i; for (i = 0; i < SND_HDRS; i++) if (g_woBusy[i] && (g_woHdr[i].flags & 1u)) { waveOutUnprepareHeader(g_wo, &g_woHdr[i], sizeof(WaveHdr)); g_woBusy[i] = 0; } }
static int snd_dev_open(U32 rate) {
    U8 wf[18]; U32 avg = rate * 4u;
    memset(wf, 0, sizeof(wf)); wf[0] = 1; wf[2] = 2; memcpy(wf + 4, &rate, 4); memcpy(wf + 8, &avg, 4); wf[12] = 4; wf[14] = 16;
    if (g_wo) return 1;
    return waveOutOpen(&g_wo, 0xFFFFFFFFu, wf, 0, 0, 0) == 0 && g_wo;
}
static U32 snd_dev_queued(void) { U32 i, n = 0; if (!g_wo) return 0xFFFFu; snd_reap(); for (i = 0; i < SND_HDRS; i++) n += g_woBusy[i]; return n; }
static int snd_dev_write(const short* frames, U32 bytes) {
    U32 i; WaveHdr* h;
    if (!g_wo || bytes > sizeof(g_woBuf[0])) return 0;
    for (i = 0; i < SND_HDRS && g_woBusy[i]; i++) { }
    if (i == SND_HDRS) return 0;
    h = &g_woHdr[i]; memcpy(g_woBuf[i], frames, bytes); memset(h, 0, sizeof(*h)); h->data = (char*)g_woBuf[i]; h->len = bytes;
    if (waveOutPrepareHeader(g_wo, h, sizeof(WaveHdr))) return 0;
    if (waveOutWrite(g_wo, h, sizeof(WaveHdr))) { waveOutUnprepareHeader(g_wo, h, sizeof(WaveHdr)); return 0; }
    g_woBusy[i] = 1; return 1;
}
static void snd_dev_stop(void) { U32 i; if (!g_wo) return; waveOutReset(g_wo); for (i = 0; i < SND_HDRS; i++) if (g_woBusy[i]) { waveOutUnprepareHeader(g_wo, &g_woHdr[i], sizeof(WaveHdr)); g_woBusy[i] = 0; } }
static void snd_dev_close(void) { if (!g_wo) return; snd_dev_stop(); waveOutClose(g_wo); g_wo = 0; }

typedef U32 (__fastcall *FxCreateFn)(U32 self, U32 spare, const char* name, const Vec3* pos, U32 objectMatrix, U32 ignoreBounds);
typedef void (__fastcall *FxVoidFn)(U32 self, U32 spare);
typedef void (__fastcall *FxRateFn)(U32 self, U32 spare, float mult);
static int fx_listed(U32 sys) {
    U32 q = 0, n = 0;
    if (!sys || !mem_read(ADDR_FXMAN + 0x0Cu, &q, 4)) return 0;       
    while (q && n++ < 4096u) { if (q == sys) return 1; if (!mem_read(q + 4u, &q, 4)) return 0; }       
    return 0;
}
static U32 game_fx_cloud(const Vec3* pos, float rate, float speed) {
    static const char* const names[] = { "teargasAD", "teargas", "riot_smoke" }; static int said; U32 sys = 0, i; char m[120]; int p;
    for (i = 0; i < 3u && !sys; i++) sys = ((FxCreateFn)ADDR_FXMAN_CREATE)(ADDR_FXMAN, 0, names[i], pos, 0, 1);
    if (!said) { said = 1; p = cat(m, 0, 120, "[v4.4]   dust clouds: "); p = cat(m, p, 120, sys ? "the game's effect " : "the game has none of the smoke effects asked for"); if (sys) cat(m, p, 120, names[i - 1u]); logline(m); }
    if (!sys) return 0;
    ((FxRateFn)ADDR_FXSYS_RATE)(sys, 0, rate);
    ((FxRateFn)ADDR_FXSYS_TIME)(sys, 0, speed);
    ((FxVoidFn)ADDR_FXSYS_PLAY)(sys, 0);
    return sys;
}
static void game_fx_cloud_rate(U32 cloud, float rate) { if (fx_listed(cloud)) ((FxRateFn)ADDR_FXSYS_RATE)(cloud, 0, rate); }
static void game_fx_cloud_kill(U32 cloud) { if (fx_listed(cloud)) ((FxVoidFn)ADDR_FXSYS_KILL)(cloud, 0); }
static U32 game_mem_free_mb(void) { U32 ms[8]; memset(ms, 0, sizeof(ms)); ms[0] = sizeof(ms); GlobalMemoryStatus(ms); return ms[7] >> 20; }       
static void* g_fileH = (void*)-1;
static int game_file_open(const char* stem, U32 number) {
    char path[MAX_PATH + 48]; U32 i, start = 0, k; char num[12]; int nd = 0;
    for (i = 0; g_logpath[i]; i++) if (g_logpath[i] == '\\' || g_logpath[i] == '/') start = i + 1u;
    for (i = 0; i < start; i++) path[i] = g_logpath[i];
    for (k = 0; stem[k] && i < MAX_PATH + 20u; k++) path[i++] = stem[k];
    do { num[nd++] = (char)('0' + number % 10u); number /= 10u; } while (number && nd < 10);
    while (nd) path[i++] = num[--nd];
    path[i++] = '.'; path[i++] = 'b'; path[i++] = 'i'; path[i++] = 'n'; path[i] = 0;
    g_fileH = CreateFileA(path, 0x40000000u, 1u, 0, 2u, 0x80u, 0);       
    return g_fileH != (void*)-1;
}
static int game_file_write(const void* data, U32 size) { U32 n = 0; return g_fileH != (void*)-1 && size ? WriteFile(g_fileH, data, size, &n, 0) != 0 : 0; }
static void game_file_close(void) { if (g_fileH != (void*)-1) CloseHandle(g_fileH); g_fileH = (void*)-1; }
static void rw_d3d9_set_usage(U32 geom, U32 flags) { ((Fn2)ADDR_D3D9_SET_USAGE)(geom, flags); }

static void tick(void) {
    static int old8, old7, old6, old9, old5, old10, old11;
    int k8 = (GetAsyncKeyState(VK_F8) & (short)0x8000) != 0, k7 = (GetAsyncKeyState(VK_F7) & (short)0x8000) != 0, k6 = (GetAsyncKeyState(VK_F6) & (short)0x8000) != 0, k9 = (GetAsyncKeyState(VK_F9) & (short)0x8000) != 0, k5 = (GetAsyncKeyState(VK_F5) & (short)0x8000) != 0,
        k10 = (GetAsyncKeyState(VK_F10) & (short)0x8000) != 0, k11 = (GetAsyncKeyState(VK_F11) & (short)0x8000) != 0;
    if (k8 | k7 | k6 | k9 | k5 | k10 | k11) {
        U32 pid = 0; void* f = GetForegroundWindow();
        if (f) GetWindowThreadProcessId(f, &pid);
        if (pid != GetCurrentProcessId()) k8 = k7 = k6 = k9 = k5 = k10 = k11 = 0;
    }
    g_f6Pressed = k6 && !old6; g_f9Pressed = k9 && !old9; g_f5Pressed = k5 && !old5; g_f10Pressed = k10 && !old10; g_f11Pressed = k11 && !old11;
#ifdef SA_ENDUSER
    {    
        static U8 was[8]; static const int vk[8] = { 0x26, 0x28, 0x25, 0x27, 0x0D, 0x08, 0, 0 }; U8 now[8]; U32 q; int down; U32 pid = 0; void* f = GetForegroundWindow();
        if (f) GetWindowThreadProcessId(f, &pid);
        for (q = 0; q < 6u; q++) now[q] = (U8)(g_menuOpen && pid == GetCurrentProcessId() && (GetAsyncKeyState(vk[q]) & (short)0x8000) != 0);
        if (now[0] && !was[0]) g_menuSel = (g_menuSel + MENU_ITEMS - 1u) % MENU_ITEMS;
        if (now[1] && !was[1]) g_menuSel = (g_menuSel + 1u) % MENU_ITEMS;
        if ((now[2] && !was[2]) || (now[3] && !was[3]) || (now[4] && !was[4])) g_menuAct = (int)g_menuSel;
        if (now[5] && !was[5]) g_menuAct = (int)MENU_ITEMS - 1;
        for (q = 0; q < MENU_ITEMS; q++) { int dn = g_menuOpen && pid == GetCurrentProcessId() && (GetAsyncKeyState(0x31 + (int)q) & (short)0x8000) != 0; down = dn; if (down && !(was[6] & (1u << q))) { g_menuSel = q; g_menuAct = (int)q; } if (down) was[6] |= (U8)(1u << q); else was[6] &= (U8)~(1u << q); }
        for (q = 0; q < 6u; q++) was[q] = now[q];
    }
#endif
    frame_tick2(k8 && !old8, k7 && !old7);
    old8 = k8; old7 = k7; old6 = k6; old9 = k9; old5 = k5; old10 = k10; old11 = k11;
}

typedef long (WINAPI *FilterFn)(void*);
static void* g_prevFilter; static U32 g_modBase, g_modSize; static int g_crashSaid, g_filterSet;

static U32 g_exeLo[8], g_exeHi[8], g_nExe;
static void exe_sections(void) {
    U32 pe = 0, nsec, opt, i; U8 h[0x18], sh[0x28];
    g_nExe = 0;
    if (!mem_read(0x40003Cu, &pe, 4) || pe > 0x1000u || !mem_read(0x400000u + pe, h, sizeof(h)) || u32(h) != 0x4550u) return;
    nsec = u16(h + 6); opt = u16(h + 0x14);
    for (i = 0; i < nsec && i < 24u && g_nExe < 8u; i++) {
        if (!mem_read(0x400000u + pe + 0x18u + opt + i * 0x28u, sh, sizeof(sh))) break;
        if ((u32(sh + 0x24) & 0x20000000u) && u32(sh + 8) && u32(sh + 0xC) < 0x4000000u) { g_exeLo[g_nExe] = 0x400000u + u32(sh + 0xC); g_exeHi[g_nExe] = g_exeLo[g_nExe] + u32(sh + 8); g_nExe++; }
    }
}
static int in_game_code(U32 a) {
    U32 i;
    if (a >= 0x401000u && a < 0x857000u) return 1;
    for (i = 0; i < g_nExe; i++) if (a >= g_exeLo[i] && a < g_exeHi[i]) return 1;
    return 0;
}
DLLIMPORT int WINAPI TerminateProcess(void*, U32);
DLLIMPORT U32 WINAPI VirtualQuery(const void*, void*, U32);
DLLIMPORT U32 WINAPI GetCurrentThreadId(void);
static U32 g_gameThread;       
static int in_mod_code(U32 a) { return g_modSize && a >= g_modBase && a < g_modBase + g_modSize; }
static long WINAPI crash_filter(void* info) {
    U32 rec = 0, ctx = 0; U8 er[0x1C], cx[0xCC]; char m[400]; int p;
    if (!g_crashSaid && info && mem_read((U32)info, &rec, 4) && mem_read((U32)info + 4u, &ctx, 4) && rec && mem_read(rec, er, sizeof(er))) {
        U32 code = u32(er), at = u32(er + 0xC), npar = u32(er + 0x10), i, sp, n = 0; int closing = 0;
        g_crashSaid = 1; exe_sections();
        p = cat(m, 0, 400, "[v4.4] *** THE GAME HAS CRASHED *** error "); p = hex(m, p, 400, code);
        p = cat(m, p, 400, code == 0xC0000005u ? " (access to memory that is not there)" : (code == 0xC00000FDu ? " (stack overflow)" : (code == 0xC0000094u ? " (division by zero)" : (code == 0xC000001Du ? " (illegal instruction)" : ""))));
        p = cat(m, p, 400, " at address "); p = hex(m, p, 400, at);
        p = cat(m, p, 400, in_mod_code(at) ? " = INSIDE SADestruction.asi, offset " : (in_game_code(at) ? " = inside gta_sa.exe" : " = outside the game's code (a driver, Windows, another mod - or data taken for code)"));
        if (in_mod_code(at)) p = hex(m, p, 400, at - g_modBase);
        logline(m);

        if (!in_mod_code(at) && !in_game_code(at)) {
            U8 mbi[0x1C]; char path[MAX_PATH + 1]; U32 base, len, k, name = 0; int heapLike = 0;
            memset(mbi, 0, sizeof(mbi));
            if (VirtualQuery((const void*)at, mbi, sizeof(mbi)) >= 0x1Cu && (base = u32(mbi + 4)) != 0u && (len = GetModuleFileNameA((void*)base, path, MAX_PATH)) != 0u && len <= MAX_PATH) {
                path[len] = 0; for (k = 0; k < len; k++) if (path[k] == '\\' || path[k] == '/') name = k + 1u;
                { const char* q = path + name; if ((q[0] | 32) == 'n' && (q[1] | 32) == 't' && (q[2] | 32) == 'd' && (q[3] | 32) == 'l' && (q[4] | 32) == 'l') heapLike = 1; }
                p = cat(m, 0, 400, "[v4.4]   that address lies in the module "); p = cat(m, p, 400, path + name); p = cat(m, p, 400, " (loaded at "); p = hex(m, p, 400, base); p = cat(m, p, 400, ", offset "); p = hex(m, p, 400, at - base); p = cat(m, p, 400, ")"); logline(m);
            } else logline("[v4.4]   that address belongs to no loaded module (data taken for code, or code made at run time)");
            if (heapLike) logline(g_heapCheck ? "[v4.4]   (a crash inside ntdll.dll means, nearly always, a DAMAGED HEAP: something wrote over memory that is not its own, some time before.)" : "[v4.4]   (a crash inside ntdll.dll means, nearly always, a DAMAGED HEAP: something wrote over memory that is not its own, some time before. F11 switches on the mod's heap check: with it the log says when the damage is done.)");
        }
        if (g_gameThread && GetCurrentThreadId() != g_gameThread) logline("[v4.4]   it happened on ANOTHER THREAD than the one the game's main loop runs on (a thread of the graphics driver, of the sound system, of loading from disc - or of another mod)");
        if (code == 0xC0000005u && npar >= 2u) {
            U8 pr[8];
            if (mem_read(rec + 0x14u, pr, 8)) { p = cat(m, 0, 400, "[v4.4]   it tried to "); p = cat(m, p, 400, u32(pr) == 1u ? "write to " : (u32(pr) == 8u ? "run code at " : "read from ")); p = hex(m, p, 400, u32(pr + 4)); logline(m); }
        }
        p = cat(m, 0, 400, "[v4.4]   the mod was "); p = cat(m, p, 400, g_step ? "at work: " : "not at work (the game itself was running, or another mod)"); if (g_step) p = cat(m, p, 400, g_step);
        if (g_anim.phase) { p = cat(m, p, 400, "; model "); p = dec(m, p, 400, g_anim.model); p = cat(m, p, 400, " was coming down"); }
        logline(m);
        p = cat(m, 0, 400, "[v4.4]   changed objects: "); p = dec(m, p, 400, g_nUndo); p = cat(m, p, 400, ", kept for F8: "); p = dec(m, p, 400, g_undoBytes >> 10); p = cat(m, p, 400, " KB, hidden: "); p = dec(m, p, 400, g_nHidden); p = cat(m, p, 400, ", dust clouds: "); p = dec(m, p, 400, (U32)haze_any()); p = cat(m, p, 400, "; address space free: "); p = dec(m, p, 400, game_mem_free_mb()); p = cat(m, p, 400, " MB"); logline(m);
        if (ctx && mem_read(ctx, cx, sizeof(cx))) {
            p = cat(m, 0, 400, "[v4.4]   eax "); p = hex(m, p, 400, u32(cx + 0xB0)); p = cat(m, p, 400, " ebx "); p = hex(m, p, 400, u32(cx + 0xA4)); p = cat(m, p, 400, " ecx "); p = hex(m, p, 400, u32(cx + 0xAC));
            p = cat(m, p, 400, " edx "); p = hex(m, p, 400, u32(cx + 0xA8)); p = cat(m, p, 400, " esi "); p = hex(m, p, 400, u32(cx + 0xA0)); p = cat(m, p, 400, " edi "); p = hex(m, p, 400, u32(cx + 0x9C));
            p = cat(m, p, 400, " ebp "); p = hex(m, p, 400, u32(cx + 0xB4)); p = cat(m, p, 400, " esp "); p = hex(m, p, 400, u32(cx + 0xC4)); logline(m);
             
            sp = u32(cx + 0xC4); p = cat(m, 0, 400, "[v4.4]   called from:");
            for (i = 0; i < 1024u && n < 24u; i++) {
                U32 v = 0;
                if (!mem_read(sp + i * 4u, &v, 4)) break;
                if (in_mod_code(v)) { p = cat(m, p, 400, " asi+"); p = hex(m, p, 400, v - g_modBase); n++; }
                else if (in_game_code(v)) { p = cat(m, p, 400, " "); p = hex(m, p, 400, v); n++; if (v >= 0x53C900u && v < 0x53CB00u && n <= 12u) closing = 1; }
            }
            logline(m);
            { U8 code8[16]; if (mem_read(at, code8, 16)) { p = cat(m, 0, 400, "[v4.4]   code there:"); for (i = 0; i < 16u; i++) { static const char dg[] = "0123456789ABCDEF"; char b3[4]; b3[0] = ' '; b3[1] = dg[code8[i] >> 4]; b3[2] = dg[code8[i] & 15]; b3[3] = 0; p = cat(m, p, 400, b3); } logline(m); } }
        }
        logline("[v4.4]   (please send this log: these lines say where to look)");
        if (closing) {

            logline("[v4.4]   the game was being closed when this happened (it was tidying up its models): ended without the error message.");
            TerminateProcess(GetCurrentProcess(), 0);
        }
    }
    return g_prevFilter ? ((FilterFn)g_prevFilter)(info) : 0;       
}
static void __cdecl hook_game_process(void) {
    ((VoidFn)g_chain)();
    if (!g_gameThread) g_gameThread = GetCurrentThreadId();
    if (!g_filterSet) { g_filterSet = 1; g_prevFilter = SetUnhandledExceptionFilter((void*)&crash_filter); if (g_prevFilter == (void*)&crash_filter) g_prevFilter = 0; }       
    tick();
}
static int patch_call(U32 target) {
    U32 rel = target - (ADDR_CALL_GAME_PROCESS + 5u), old = 0, tmp = 0;
    if (!VirtualProtect((void*)(ADDR_CALL_GAME_PROCESS + 1u), 4, 0x40u, &old)) return 0;
    memcpy((void*)(ADDR_CALL_GAME_PROCESS + 1u), &rel, 4);
    VirtualProtect((void*)(ADDR_CALL_GAME_PROCESS + 1u), 4, old, &tmp);
    FlushInstructionCache(GetCurrentProcess(), (const void*)ADDR_CALL_GAME_PROCESS, 5);
    return 1;
}

#define ADDR_IDLE              0x53E920u
#define ADDR_HUD_DRAW_AFTER    0x58D490u
#define ADDR_RSGLOBAL          0xC17040u
static U32 g_drawCall, g_drawChain;
typedef void (__cdecl *FontF2)(float, float);
typedef void (__cdecl *FontU)(U32);
typedef void (__cdecl *FontF)(float);
typedef void (__cdecl *FontUU)(U32, U32);
typedef void (__cdecl *FontPrint)(float, float, const char*);
typedef void (__cdecl *RectFn)(const float*, const U8*);
static float g_sw, g_sh;
static void ui_rect(float x0, float y0, float x1, float y1, U32 rgba) { float r[4]; U8 c[4]; r[0] = x0; r[1] = y0; r[2] = x1; r[3] = y1; c[0] = (U8)rgba; c[1] = (U8)(rgba >> 8); c[2] = (U8)(rgba >> 16); c[3] = (U8)(rgba >> 24); ((RectFn)0x727B60u)(r, c); }
static void ui_text(float x, float y, float size, U32 rgba, const char* t) {
    ((FontF2)0x719380u)(0.42f * size * g_sw / 640.f, 0.95f * size * g_sh / 448.f);       
    ((FontU)0x719430u)(rgba);                      
    ((FontU)0x719490u)(1u);                        
    ((FontU)0x7195B0u)(1u);                        
    ((FontUU)0x7195C0u)(0u, 0u);                   
    ((FontU)0x719610u)(1u);                        
    ((FontU)0x719600u)(0u);                        
    ((FontF)0x7194D0u)(g_sw);                      
    ((FontU)0x719570u)(1u);                        
    ((FontU)0x719510u)(0xFF000000u);               
    ((FontU)0x719590u)(0u);                        
    ((FontPrint)0x71A700u)(x, y, t);
}
static int ui_num(char* m, int p, U32 v) { return dec(m, p, 64, v); }
static void ui_bar(float x, float y, float w, float h, U32 pct, U32 rgba) { if (pct > 100u) pct = 100u; ui_rect(x, y, x + w, y + h, 0xB0202020u); ui_rect(x + 1.f, y + 1.f, x + 1.f + (w - 2.f) * (float)pct / 100.f, y + h - 1.f, rgba); }
static void menu_draw(void) {
    int w = 0, h = 0; float x, y, lh, u; U32 i, fell = 0, mb, pctObj, pctMem; char m[64]; int p;
    static const char* const label[MENU_ITEMS] = { "Destruction (craters, all of it)", "Collapsing buildings", "Knocking over trees and poles", "Put everything back (F8)", "Close (F6)" };
    if (!mem_read(ADDR_RSGLOBAL + 4u, &w, 4) || !mem_read(ADDR_RSGLOBAL + 8u, &h, 4) || w < 320 || h < 200) return;
    g_sw = (float)w; g_sh = (float)h; u = g_sh / 448.f; lh = 15.f * u;
    for (i = 1; i < 20000u; i++) if (g_modelFell[i]) fell++;
    mb = game_mem_free_mb();
    pctObj = g_nUndo * 100u / MAX_UNDO;
    pctMem = mb >= 600u ? 0u : (600u - mb) * 100u / 600u;       
    x = g_sw * 0.06f; y = g_sh * 0.16f;
    ui_rect(x - 10.f * u, y - 10.f * u, x + 250.f * u, y + lh * 14.6f, 0xC8101010u);
    ui_rect(x - 10.f * u, y - 10.f * u, x + 250.f * u, y - 7.f * u, 0xFF2A6AE0u);
    ui_text(x, y, 1.25f, 0xFFFFFFFFu, "SA DESTRUCTION"); y += lh * 1.6f;
    p = cat(m, 0, 64, "Craters made: "); ui_num(m, p, g_craters); ui_text(x, y, 1.f, 0xFFDDDDDDu, m); y += lh;
    p = cat(m, 0, 64, "Buildings come down: "); ui_num(m, p, fell); ui_text(x, y, 1.f, 0xFFDDDDDDu, m); y += lh;
    p = cat(m, 0, 64, "Changed objects: "); p = ui_num(m, p, g_nUndo); p = cat(m, p, 64, " of "); ui_num(m, p, MAX_UNDO); ui_text(x, y, 1.f, 0xFFDDDDDDu, m); y += lh;
    ui_bar(x, y + 2.f * u, 230.f * u, 6.f * u, pctObj, pctObj > 80u ? 0xFF3030E0u : 0xFF40C060u); y += lh * 0.9f;
    p = cat(m, 0, 64, "Memory left: "); if (mb) { p = ui_num(m, p, mb); cat(m, p, 64, " MB"); } else cat(m, p, 64, "?"); ui_text(x, y, 1.f, 0xFFDDDDDDu, m); y += lh;
    ui_bar(x, y + 2.f * u, 230.f * u, 6.f * u, pctMem, mb && mb < 300u ? 0xFF3030E0u : 0xFF40C060u); y += lh * 1.1f;
    if (mb && mb < 160u) { ui_text(x, y, 0.9f, 0xFF4040FFu, "Memory low: no more collapses - put things back"); } y += lh * 1.1f;
    for (i = 0; i < MENU_ITEMS; i++) {
        int sel = i == g_menuSel;
        p = dec(m, 0, 64, i + 1u); p = cat(m, p, 64, "  "); p = cat(m, p, 64, label[i]);
        if (i == 0u) cat(m, p, 64, g_destroyOn ? ": ON" : ": OFF");
        if (i == 1u) cat(m, p, 64, g_collapseOn ? (g_destroyOn ? ": ON" : ": ON (main switch off)") : ": OFF");
        if (i == 2u) cat(m, p, 64, g_propsEnabled ? (g_destroyOn ? ": ON" : ": ON (main switch off)") : ": OFF");
        if (sel) ui_rect(x - 4.f * u, y - 1.f * u, x + 240.f * u, y + lh - 2.f * u, 0x80305080u);
        ui_text(x, y, 1.f, sel ? 0xFFFFFFFFu : 0xFFB0B0B0u, m); y += lh;
    }
    if (g_menuResetAt && peek32(ADDR_TIME_MS) - g_menuResetAt < 2500u) ui_text(x, y + 2.f * u, 0.9f, 0xFF60E060u, "Everything has been put back.");
    y += lh * 1.2f;
    ui_text(x, y, 0.8f, 0xFF909090u, "Up/Down: choose   Left/Right/Enter: change   1-5   Backspace: close");
}
static void __cdecl hook_draw_after_fade(void) {
    ((VoidFn)g_drawChain)();
    if (g_menuOpen && !g_passive) { const char* st = g_step; g_step = "drawing the menu"; menu_draw(); g_step = st; }
}
static void install_draw_hook(void) {
    U8 code[0x400]; U32 i;
    if (!mem_read(ADDR_IDLE, code, sizeof(code))) return;
    for (i = 0; i + 5u <= sizeof(code); i++) {
        U32 at = ADDR_IDLE + i, tgt;
        if (code[i] != 0xE8) continue;
        tgt = at + 5u + u32(code + i + 1u);
        if (tgt == ADDR_HUD_DRAW_AFTER) {
            U32 rel = (U32)&hook_draw_after_fade - (at + 5u), old = 0, tmp = 0;
            if (!VirtualProtect((void*)(at + 1u), 4, 0x40u, &old)) return;
            memcpy((void*)(at + 1u), &rel, 4); VirtualProtect((void*)(at + 1u), 4, old, &tmp);
            FlushInstructionCache(GetCurrentProcess(), (const void*)at, 5);
            g_drawCall = at; g_drawChain = tgt; return;
        }
    }
}
static void remove_draw_hook(void) {
    U8 b[5];
    if (!g_drawCall || !mem_read(g_drawCall, b, 5) || b[0] != 0xE8 || g_drawCall + 5u + u32(b + 1) != (U32)&hook_draw_after_fade) return;
    { U32 rel = g_drawChain - (g_drawCall + 5u), old = 0, tmp = 0; if (VirtualProtect((void*)(g_drawCall + 1u), 4, 0x40u, &old)) { memcpy((void*)(g_drawCall + 1u), &rel, 4); VirtualProtect((void*)(g_drawCall + 1u), 4, old, &tmp); } }
    g_drawCall = 0;
}

#define ADDR_CALL_GAME_SHUTDOWN 0x748E6Bu
#define ADDR_GAME_SHUTDOWN      0x53C900u
static U32 g_chainShut;
static void __cdecl hook_game_shutdown(void) {
    if (g_nUndo || g_nHidden || g_nOccOff || g_nLightOff || g_anim.phase || haze_any()) {
        g_step = "the game is closing: putting everything back"; logline("[v4.4] the game is closing: everything is put back first.");
        reset_all();
        g_step = 0;
    }
    if (g_occAllOff) occlusion_all(0);
    snd_stop_all(); snd_dev_close(); grave_tick(1);
    ((VoidFn)g_chainShut)();
}
static void install_shutdown_hook(void) {
    U8 b[5]; U32 rel, old = 0, tmp = 0;
    if (!mem_read(ADDR_CALL_GAME_SHUTDOWN, b, 5) || b[0] != 0xE8 || ADDR_CALL_GAME_SHUTDOWN + 5u + u32(b + 1) != ADDR_GAME_SHUTDOWN) { logline("[v4.4] (the call that closes the game is not where it is expected: objects are not put back when the game is closed)"); return; }
    g_chainShut = ADDR_GAME_SHUTDOWN; rel = (U32)&hook_game_shutdown - (ADDR_CALL_GAME_SHUTDOWN + 5u);
    if (!VirtualProtect((void*)(ADDR_CALL_GAME_SHUTDOWN + 1u), 4, 0x40u, &old)) return;
    memcpy((void*)(ADDR_CALL_GAME_SHUTDOWN + 1u), &rel, 4);
    VirtualProtect((void*)(ADDR_CALL_GAME_SHUTDOWN + 1u), 4, old, &tmp);
    FlushInstructionCache(GetCurrentProcess(), (const void*)ADDR_CALL_GAME_SHUTDOWN, 5);
}
static void install_hook(void) {
    U8 b[5]; U32 sig = 0; char msg[200]; int p;
    if (!mem_read(ADDR_CALL_GAME_PROCESS, b, 5) || b[0] != 0xE8) {
        logline("[v4.4] HOOK FAILED: no call instruction at 0x53E981. This is not gta_sa.exe 1.0 US. Mod inactive."); return;
    }
    g_chain = ADDR_CALL_GAME_PROCESS + 5u + u32(b + 1);
    mem_read(ADDR_EXE_SIGNATURE, &sig, 4);
    if (g_chain != ADDR_GAME_PROCESS && sig != SIG_10US_COMPACT && sig != SIG_10US_HOODLUM) {
        p = cat(msg, 0, 200, "[v4.4] HOOK FAILED: unknown exe (signature "); p = hex(msg, p, 200, sig);
        p = cat(msg, p, 200, ", call target "); p = hex(msg, p, 200, g_chain);
        cat(msg, p, 200, "). Mod inactive."); logline(msg); return;
    }
    if (!patch_call((U32)&hook_game_process)) { logline("[v4.4] HOOK FAILED: code page could not be made writable. Mod inactive."); return; }
    g_hooked = 1;
    p = cat(msg, 0, 200, "[v4.4] HOOK OK: game-thread hook at 0x53E981, previous target "); p = hex(msg, p, 200, g_chain);
    p = cat(msg, p, 200, g_chain == ADDR_GAME_PROCESS ? " (CGame::Process)" : " (another mod, chained)");
    p = cat(msg, p, 200, ", exe signature "); hex(msg, p, 200, sig); logline(msg);
    install_shutdown_hook();
#ifdef SA_ENDUSER
    install_draw_hook();
#endif
}
static void remove_hook(void) {
    U8 b[5];
#ifdef SA_ENDUSER
    remove_draw_hook();
#endif
    if (!g_hooked || !mem_read(ADDR_CALL_GAME_PROCESS, b, 5) || b[0] != 0xE8) return;
    if (ADDR_CALL_GAME_PROCESS + 5u + u32(b + 1) == (U32)&hook_game_process) patch_call(g_chain);
    if (g_chainShut && mem_read(ADDR_CALL_GAME_SHUTDOWN, b, 5) && b[0] == 0xE8 && ADDR_CALL_GAME_SHUTDOWN + 5u + u32(b + 1) == (U32)&hook_game_shutdown) {
        U32 rel = g_chainShut - (ADDR_CALL_GAME_SHUTDOWN + 5u), old = 0, tmp = 0;
        if (VirtualProtect((void*)(ADDR_CALL_GAME_SHUTDOWN + 1u), 4, 0x40u, &old)) { memcpy((void*)(ADDR_CALL_GAME_SHUTDOWN + 1u), &rel, 4); VirtualProtect((void*)(ADDR_CALL_GAME_SHUTDOWN + 1u), 4, old, &tmp); }
    }
    g_hooked = 0;
}
int WINAPI DllMain(void* mod, U32 reason, void* reserved) {
    if (reason == 1) {
        U32 len, start = 0, dot, i;
        DisableThreadLibraryCalls(mod);
        { U32 pe = 0, size = 0; g_modBase = (U32)mod;       
          if (mem_read(g_modBase + 0x3Cu, &pe, 4) && pe < 0x1000u && mem_read(g_modBase + pe + 0x50u, &size, 4) && size < 0x4000000u) g_modSize = size; }
        len = GetModuleFileNameA(mod, g_logpath, MAX_PATH); dot = len;
        if (!len || len >= MAX_PATH - 5) return 1;
        for (i = 0; i < len; i++) { if (g_logpath[i] == '\\' || g_logpath[i] == '/') start = i + 1; if (g_logpath[i] == '.') dot = i; }
        if (dot < start) dot = len;
        g_logpath[dot++] = '.'; g_logpath[dot++] = 'l'; g_logpath[dot++] = 'o'; g_logpath[dot++] = 'g'; g_logpath[dot] = 0;
        logline("[v4.4] SA Destruction: explosions carve craters, break through roofs, walls and bridge decks, join tunnels and knock over trees; buildings and bridges come down when their walls and pillars have been hit often enough (outside world only). F8 = reset (everything taken back), F7 = props on/off, F6 = collapsing buildings on/off, F9 = write the object hit last to a file (for bug reports), F5 = test mode: one hit brings a building down. F11 = memory check on/off (for finding faults).");
        { char path[MAX_PATH + 40]; static const char name[] = "SADestruction_passive.txt"; U32 k;       
          for (i = 0; i < start; i++) path[i] = g_logpath[i];
          for (k = 0; name[k]; k++) path[i++] = name[k];
          path[i] = 0;
          if (GetFileAttributesA(path) != 0xFFFFFFFFu) {
              g_passive = 1;
              logline("[v4.4] PASSIVE: the file SADestruction_passive.txt lies next to the .asi - this time the mod changes NOTHING in the game (no craters, no collapses, no keys but F11). It only watches: a crash is written to this log as usual, and F11 checks the memory. Delete the file to have the mod back.");
          } }
        install_hook();
    } else if (reason == 0 && !reserved) {
        remove_hook();
    }
    return 1;
}
void* __cdecl memcpy(void* dest, const void* src, unsigned int count) {
    U8* d = (U8*)dest; const U8* s = (const U8*)src; unsigned int i;
    for (i = 0; i < count; i++) d[i] = s[i];
    return dest;
}
void* __cdecl memset(void* dest, int ch, unsigned int count) {
    U8* d = (U8*)dest; unsigned int i;
    for (i = 0; i < count; i++) d[i] = (U8)ch;
    return dest;
}
#endif
