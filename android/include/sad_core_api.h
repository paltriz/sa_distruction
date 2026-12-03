#ifndef SAD_ANDROID_CORE_API_H
#define SAD_ANDROID_CORE_API_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int SAD_u32;
typedef unsigned short SAD_u16;
typedef unsigned char SAD_u8;
typedef int SAD_i32;

typedef struct SADVec3 {
    float x, y, z;
} SADVec3;

typedef struct SADGmMesh {
    SAD_u32 nv, nt;
    SADVec3* pos;
    SAD_u16* tri;
    SAD_u16* aux;
    SAD_u8* flag;
    SAD_u32 nf;
    float* fa[3];
    SAD_u32 fdim[3];
    SAD_u32 nb;
    SAD_u8* ba[3];
    int normalAttr;
} SADGmMesh;

typedef struct SADGmStats {
    SAD_u32 splits, feet, cuts, moved, bowlTris, holeTris, kept, shell, debris;
} SADGmStats;

int SAD_CarveMesh(SADGmMesh* mesh,
                  const SADVec3* center, float radius,
                  const SADVec3* pole, float edge_length,
                  float shade, int break_through,
                  SAD_u8* moved, SADGmStats* stats);

int SAD_FindSurface(SADGmMesh* mesh, const SADVec3* blast, float probe_radius,
                    SADVec3* surface, SADVec3* normal);

SAD_u32 SAD_CoreApiVersion(void);

#ifdef __cplusplus
}
#endif
#endif
