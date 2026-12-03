 

#include <cstdint>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <mod/amlmod.h>
#include <mod/logger.h>
#include "sad_core_api.h"
#include "sad_android_geometry.h"

MYMOD(net.paltriz.sadestruction, SA Destruction Android, 0.3.8, Paltriz)
NEEDGAME(com.rockstargames.gtasa)

namespace {
struct ExplosionEvent {
    SADVec3 position;
    int32_t type;
    uint32_t id;
};

constexpr uint32_t kQueueSize = 128;
constexpr uint32_t kQueueMask = kQueueSize - 1;
static_assert((kQueueSize & kQueueMask) == 0, "queue size must be a power of two");
ExplosionEvent g_events[kQueueSize]{};
std::atomic<uint32_t> g_write{0};
std::atomic<uint32_t> g_read{0};
std::atomic<uint32_t> g_frameCount{0};
std::atomic<uint32_t> g_capturedCount{0};
std::atomic<uint32_t> g_loggedEvents{0};
std::atomic<uint32_t> g_hookCalls{0};
std::atomic<uint32_t> g_droppedCount{0};
uintptr_t g_gameBase = 0;
std::mutex g_logMutex;
constexpr const char* kLogPath = "/sdcard/distraction log.txt";
constexpr const char* kFallbackLogPath = "/sdcard/Android/data/com.rockstargames.gtasa/files/distraction log.txt";

void writeDiagnosticFile(const char* level, const char* message)
{
    std::lock_guard<std::mutex> guard(g_logMutex);
    FILE* f = std::fopen(kLogPath, "ab");
    if (!f) f = std::fopen(kFallbackLogPath, "ab");
    if (!f) {
        static bool warned = false;
        if (!warned) {
            warned = true;
            logger->Error("Cannot write diagnostic file at %s or fallback %s; check Android storage access", kLogPath, kFallbackLogPath);
        }
        return;
    }
    std::fprintf(f, "[%s] %s\n", level, message);
    std::fflush(f);
    std::fclose(f);
}

void diagInfo(const char* fmt, ...)
{
    char message[1024];
    va_list args; va_start(args, fmt);
    std::vsnprintf(message, sizeof(message), fmt, args);
    va_end(args);
    logger->Info("%s", message);
    writeDiagnosticFile("INFO", message);
}

void diagError(const char* fmt, ...)
{
    char message[1024];
    va_list args; va_start(args, fmt);
    std::vsnprintf(message, sizeof(message), fmt, args);
    va_end(args);
    logger->Error("%s", message);
    writeDiagnosticFile("ERROR", message);
}

const char* meshReason(int code)
{
    switch (code) {
        case 1: return "native geometry";
        case 2: return "unsupported counts/flags";
        case 3: return "missing triangles/morph target";
        case 4: return "invalid morph target owner/vertices";
        case 5: return "missing UV buffer";
        case 6: return "missing normal/prelight buffer";
        case 7: return "invalid material table";
        case 13: return "allocation failure";
        case 14: return "triangle vertex index out of range";
        case 15: return "triangle material index out of range";
        default: return "none/unknown";
    }
}

static constexpr bool kEnableExperimentalLiveGeometryReplacement = true;
uintptr_t g_gameProcessSym = 0;
uintptr_t g_addExplosionSym = 0;
bool g_processHooked = false;
bool g_explosionHooked = false;

bool enqueue(const ExplosionEvent& event)
{
    const uint32_t w = g_write.load(std::memory_order_relaxed);
    const uint32_t next = (w + 1u) & kQueueMask;
    if (next == g_read.load(std::memory_order_acquire)) {
        g_droppedCount.fetch_add(1u, std::memory_order_relaxed);
        return false;
    }
    g_events[w] = event;
    g_write.store(next, std::memory_order_release);
    g_capturedCount.fetch_add(1u, std::memory_order_relaxed);
    return true;
}

bool dequeue(ExplosionEvent* out)
{
    const uint32_t r = g_read.load(std::memory_order_relaxed);
    if (r == g_write.load(std::memory_order_acquire)) return false;
    *out = g_events[r];
    g_read.store((r + 1u) & kQueueMask, std::memory_order_release);
    return true;
}

void logSymbol(const char* label, const char* mangledName)
{
    const uintptr_t address = aml->GetSym(g_gameBase, mangledName);
    if (address) diagInfo("symbol OK: %s = %p", label, reinterpret_cast<void*>(address));
    else diagError("symbol missing: %s (%s)", label, mangledName);
}

void drainEventsOnGameThread()
{
    ExplosionEvent event{};
    uint32_t drained = 0;
    while (drained < kQueueSize && dequeue(&event)) {
        ++drained;
        const uint32_t logged = g_loggedEvents.fetch_add(1u, std::memory_order_relaxed) + 1u;
        float radius = 0.0f, depth = 0.0f;
         
        if (event.type == 0) { radius = 2.2f; depth = 0.9f; }
        else if (event.type == 2) { radius = 2.8f; depth = 1.2f; }
        if (radius > 0.0f && kEnableExperimentalLiveGeometryReplacement) {
            SADAndroidGeomDiag meshDiag{};
            const int changed = SAD_AndroidCarveOneBuilding(event.position.x,
                event.position.y, event.position.z, radius, depth, &meshDiag);
            if (changed > 0) diagInfo("visible crater applied: type=%d pos=(%.2f, %.2f, %.2f) checked=%d source=%d model=%u atomic=%08x noCollisionSkipped=%d",
                event.type, event.position.x, event.position.y, event.position.z, meshDiag.candidateCount,
                meshDiag.carveSource, meshDiag.carveModel, meshDiag.carveAtomic, meshDiag.noCollisionSkipped);
            else if (logged <= 64u) diagInfo("SAD_DIAG result #%u type=%d code=%d pos=(%.2f, %.2f, %.2f) near=%d candidates=%d nativeSkipped=%d headerRejected=%d meshFail=%d surfaceFail=%d normalFail=%d carveFail=%d writeFail=%d lastReject=%d(%s) lastLoad=%d(%s); codes: 0=no supported nearby candidate, -1=API/pool, -2=mesh load, -3=surface probe, -4=normal/params, -5=carve, -6=geometry write",
                logged, event.type, changed, event.position.x, event.position.y, event.position.z,
                meshDiag.nearbyMeshes, meshDiag.candidateCount, meshDiag.nativeRejected, meshDiag.headerRejected,
                meshDiag.meshLoadFailures, meshDiag.surfaceFailures, meshDiag.normalFailures, meshDiag.carveFailures,
                meshDiag.writeFailures, meshDiag.lastRejectReason, meshReason(meshDiag.lastRejectReason),
                meshDiag.lastLoadError, meshReason(meshDiag.lastLoadError));
            if (meshDiag.nativeSamples > 0 && logged <= 64u) diagInfo(
                "SAD_NATIVE_PROBE samples=%d flags=0x%08x nv=%u nt=%u morphs=%u uvSets=%u tri=%08x prelit=%08x uv0=%08x uv1=%08x vertexBuffer=%08x mesh=%08x repEntry=%08x morphTarget=%08x",
                meshDiag.nativeSamples, meshDiag.nativeFirstFlags,
                meshDiag.nativeFirstNumVertices, meshDiag.nativeFirstNumTriangles,
                meshDiag.nativeFirstNumMorphTargets, meshDiag.nativeFirstNumTexCoordSets,
                meshDiag.nativeFirstTriangles, meshDiag.nativeFirstPrelit,
                meshDiag.nativeFirstUv0, meshDiag.nativeFirstUv1,
                meshDiag.nativeFirstVertexBuffer, meshDiag.nativeFirstMesh,
                meshDiag.nativeFirstRepEntry, meshDiag.nativeFirstMorphTarget);
            if (meshDiag.proxyAttempts > 0 && logged <= 64u) diagInfo(
                "SAD_PROXY attempted=%d result=%d (1=written; -3 surface; -4 normal/params; -5 carve; -6 write; 3/13/14 collision load)",
                meshDiag.proxyAttempts, meshDiag.proxyResult);
            if (meshDiag.carveSource == 2 && logged <= 64u) diagInfo(
                "SAD_CARVE_GEOM local=(%.2f,%.2f,%.2f) surface=(%.2f,%.2f,%.2f) radius=%.2f bounds=(%.2f,%.2f,%.2f)-(%.2f,%.2f,%.2f)",
                meshDiag.carveLocal[0], meshDiag.carveLocal[1], meshDiag.carveLocal[2],
                meshDiag.carveSurface[0], meshDiag.carveSurface[1], meshDiag.carveSurface[2], meshDiag.carveRadius,
                meshDiag.carveBoundsMin[0], meshDiag.carveBoundsMin[1], meshDiag.carveBoundsMin[2],
                meshDiag.carveBoundsMax[0], meshDiag.carveBoundsMax[1], meshDiag.carveBoundsMax[2]);
            if (meshDiag.colSamples > 0 && logged <= 64u) diagInfo(
                "SAD_COL_PROBE model=%u info=%08x colModel=%08x colData=%08x spheres=%u boxes=%u tris=%u flags=%02x verts=%08x triangles=%08x planes=%08x shadowTris=%u vtx0=%08x,%08x,%08x tri0=%08x,%08x,%08x,%08x",
                meshDiag.colModelIndex, meshDiag.colInfo, meshDiag.colModel, meshDiag.colData,
                meshDiag.colNumSpheres, meshDiag.colNumBoxes, meshDiag.colNumTriangles, meshDiag.colFlags,
                meshDiag.colVertices, meshDiag.colTriangles, meshDiag.colTrianglePlanes, meshDiag.colShadowTriangles,
                meshDiag.colVtx0[0], meshDiag.colVtx0[1], meshDiag.colVtx0[2],
                meshDiag.colTri0[0], meshDiag.colTri0[1], meshDiag.colTri0[2], meshDiag.colTri0[3]);
        } else if (radius > 0.0f && logged <= 64u) {
            diagInfo("SAD_DIAG event #%u type=%d has supported type but geometry replacement is disabled",
                logged, event.type);
        } else if (logged <= 64u) {
            diagInfo("SAD_DIAG event #%u ignored: unsupported explosion type=%d (expected 0 grenade or 2 rocket)",
                logged, event.type);
        }
    }
}
} 

DECL_HOOKv(SAD_GameProcess, void* self)
{
    SAD_GameProcess(self);
    g_frameCount.fetch_add(1u, std::memory_order_relaxed);
    drainEventsOnGameThread();
    SAD_AndroidGeometryTick();
}

DECL_HOOKv(SAD_AddExplosion,
           void* source, void* creator, int32_t type, SADVec3 position,
           uint32_t id, uint8_t makeSound, float cameraShake, uint8_t visible)
{
    SAD_AddExplosion(source, creator, type, position, id, makeSound,
                     cameraShake, visible);
    ExplosionEvent event{};
    event.position = position;
    event.type = type;
    event.id = id;
    const uint32_t call = g_hookCalls.fetch_add(1u, std::memory_order_relaxed) + 1u;
    const bool queued = enqueue(event);
    if (call <= 64u) diagInfo("SAD_DIAG AddExplosion hook #%u type=%d pos=(%.2f, %.2f, %.2f) queued=%d",
        call, event.type, event.position.x, event.position.y, event.position.z, queued ? 1 : 0);
}

ON_MOD_LOAD()
{
    logger->SetTag("SA Destruction Android");
    diagInfo("Android port 0.3.8 (0.3.4 + hit targeting): requested log path=%s; fallback=%s", kLogPath, kFallbackLogPath);
    diagInfo("Startup reached ON_MOD_LOAD; attempting persistent diagnostic logging.");
    g_gameBase = aml->GetLib("libGTASA.so");
    if (!g_gameBase) {
        diagError("libGTASA.so was not found; no hooks installed");
        return;
    }

    g_gameProcessSym = aml->GetSym(g_gameBase, "_ZN5CGame7ProcessEv");
    g_addExplosionSym = aml->GetSym(g_gameBase,
        "_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");

    logSymbol("CGame::Process", "_ZN5CGame7ProcessEv");
    logSymbol("CExplosion::AddExplosion",
        "_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
    logSymbol("RpGeometryCreate", "_Z16RpGeometryCreateiij");
    logSymbol("RpGeometryLock", "_Z14RpGeometryLockP10RpGeometryi");
    logSymbol("RpGeometryUnlock", "_Z16RpGeometryUnlockP10RpGeometry");
    logSymbol("RpGeometryDestroy", "_Z17RpGeometryDestroyP10RpGeometry");
    logSymbol("RpAtomicSetGeometry", "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj");
    logSymbol("CCollision::RemoveTrianglePlanes(CColModel*)",
        "_ZN10CCollision20RemoveTrianglePlanesEP9CColModel");
    logSymbol("CPools::ms_pBuildingPool", "_ZN6CPools16ms_pBuildingPoolE");
    logSymbol("CModelInfo::ms_modelInfoPtrs", "_ZN10CModelInfo16ms_modelInfoPtrsE");
    logSymbol("CTimer::m_snTimeInMilliseconds", "_ZN6CTimer22m_snTimeInMillisecondsE");

    SADAndroidApi geometryApi{};
    geometryApi.buildingPoolGlobal = aml->GetSym(g_gameBase, "_ZN6CPools16ms_pBuildingPoolE");
    geometryApi.geometryCreate = aml->GetSym(g_gameBase, "_Z16RpGeometryCreateiij");
    geometryApi.geometryLock = aml->GetSym(g_gameBase, "_Z14RpGeometryLockP10RpGeometryi");
    geometryApi.geometryUnlock = aml->GetSym(g_gameBase, "_Z16RpGeometryUnlockP10RpGeometry");
    geometryApi.geometryDestroy = aml->GetSym(g_gameBase, "_Z17RpGeometryDestroyP10RpGeometry");
    geometryApi.atomicSetGeometry = aml->GetSym(g_gameBase, "_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj");
    geometryApi.appendMaterial = aml->GetSym(g_gameBase, "_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial");
    geometryApi.memMalloc = aml->GetSym(g_gameBase, "_ZN10CMemoryMgr6MallocEj");
    geometryApi.memFree = aml->GetSym(g_gameBase, "_ZN10CMemoryMgr4FreeEPv");
    geometryApi.extraVcVar = aml->GetSym(g_gameBase, "_ZN25CCustomBuildingDNPipeline30ms_extraVertColourPluginOffsetE");
    geometryApi.modelInfoPtrs = aml->GetSym(g_gameBase, "_ZN10CModelInfo16ms_modelInfoPtrsE");
    SAD_AndroidGeometryInit(&geometryApi);
    diagInfo("geometry APIs: pool=%d create=%d lock=%d unlock=%d destroy=%d atomic=%d material=%d",
        geometryApi.buildingPoolGlobal != 0, geometryApi.geometryCreate != 0,
        geometryApi.geometryLock != 0, geometryApi.geometryUnlock != 0, geometryApi.geometryDestroy != 0,
        geometryApi.atomicSetGeometry != 0, geometryApi.appendMaterial != 0);

    if (!g_gameProcessSym || !g_addExplosionSym) {
        diagError("Required game symbols are missing; refusing to install hooks");
        return;
    }

    g_processHooked = aml->Hook(reinterpret_cast<void*>(g_gameProcessSym),
        reinterpret_cast<void*>(&HookOf_SAD_GameProcess),
        reinterpret_cast<void**>(&SAD_GameProcess));
    g_explosionHooked = aml->Hook(reinterpret_cast<void*>(g_addExplosionSym),
        reinterpret_cast<void*>(&HookOf_SAD_AddExplosion),
        reinterpret_cast<void**>(&SAD_AddExplosion));

    diagInfo("hook result: CGame::Process=%d, AddExplosion=%d",
                 g_processHooked ? 1 : 0, g_explosionHooked ? 1 : 0);
    diagInfo("portable crater API version=0x%08X", SAD_CoreApiVersion());
    if (!g_processHooked || !g_explosionHooked) {
        diagError("Instrumentation hooks incomplete. No world geometry is modified.");
        return;
    }
    diagInfo("SAD_DIAG ready: explosionHook=%d processHook=%d pool=%d create=%d lock=%d unlock=%d destroy=%d atomic=%d material=%d",
        g_explosionHooked ? 1 : 0, g_processHooked ? 1 : 0,
        geometryApi.buildingPoolGlobal ? 1 : 0, geometryApi.geometryCreate ? 1 : 0,
        geometryApi.geometryLock ? 1 : 0, geometryApi.geometryUnlock ? 1 : 0,
        geometryApi.geometryDestroy ? 1 : 0, geometryApi.atomicSetGeometry ? 1 : 0,
        geometryApi.appendMaterial ? 1 : 0);
    diagInfo("ARMv7 geometry path active: multi-candidate visual mesh selection enabled; collision/collapse/restoration not implemented.");
}
