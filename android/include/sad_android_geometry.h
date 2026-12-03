#ifndef SAD_ANDROID_GEOMETRY_H
#define SAD_ANDROID_GEOMETRY_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
struct SADAndroidApi {
    uintptr_t buildingPoolGlobal;
    uintptr_t geometryCreate;
    uintptr_t geometryLock;
    uintptr_t geometryUnlock;
    uintptr_t geometryDestroy;
    uintptr_t atomicSetGeometry;
    uintptr_t appendMaterial;
    uintptr_t memMalloc;    
    uintptr_t memFree;      
    uintptr_t extraVcVar;   
    uintptr_t modelInfoPtrs;  
};
void SAD_AndroidGeometryInit(const struct SADAndroidApi* api);
typedef struct SADAndroidGeomDiag {
    int nearbyMeshes;
    int candidateCount;
    int nativeRejected;
    int headerRejected;
    int meshLoadFailures;
    int surfaceFailures;
    int normalFailures;
    int carveFailures;
    int writeFailures;
    int lastRejectReason;
    int lastLoadError;

    int nativeSamples;
    uint32_t nativeFirstFlags;
    uint32_t nativeFirstNumVertices;
    uint32_t nativeFirstNumTriangles;
    uint32_t nativeFirstNumMorphTargets;
    uint32_t nativeFirstNumTexCoordSets;
    uint32_t nativeFirstTriangles;
    uint32_t nativeFirstPrelit;
    uint32_t nativeFirstUv0;
    uint32_t nativeFirstUv1;
    uint32_t nativeFirstVertexBuffer;
    uint32_t nativeFirstMesh;
    uint32_t nativeFirstRepEntry;
    uint32_t nativeFirstMorphTarget;

    int colSamples;
    uint32_t colModelIndex, colInfo, colModel, colData;
    uint32_t colNumSpheres, colNumBoxes, colNumTriangles, colFlags;
    uint32_t colVertices, colTriangles, colTrianglePlanes, colShadowTriangles;
    uint32_t colVtx0[3];
    uint32_t colTri0[4];

    int proxyAttempts;
    int proxyResult;
     
    int noCollisionSkipped;
    int carveSource;       
    uint32_t carveModel;   
    uint32_t carveAtomic;  
     
    float carveLocal[3];       
    float carveSurface[3];     
    float carveBoundsMin[3];   
    float carveBoundsMax[3];
    float carveRadius;         
} SADAndroidGeomDiag;

int SAD_AndroidCarveOneBuilding(float worldX, float worldY, float worldZ,
                                float radius, float depth, SADAndroidGeomDiag* diag);
void SAD_AndroidGeometryTick(void);
#ifdef __cplusplus
}
#endif
#endif
