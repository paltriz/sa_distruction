 

typedef unsigned int   U32;
typedef unsigned short U16;
typedef unsigned char  U8;
typedef short          S16;
typedef struct { float x, y, z; } Vec3;
#include "../include/sad_core_api.h"

extern void *memset(void *dest, int value, __SIZE_TYPE__ count);

#include "../../source/src/crater_core.c"

_Static_assert(sizeof(SADGmMesh) == sizeof(GmMesh), "SADGmMesh ABI mismatch");
_Static_assert(sizeof(SADGmStats) == sizeof(GmStats), "SADGmStats ABI mismatch");

int SAD_CarveMesh(SADGmMesh *mesh,
                  const SADVec3 *center_input, float radius,
                  const SADVec3 *pole_input, float edge_length,
                  float shade, int break_through,
                  SAD_u8 *moved, SADGmStats *stats)
{
    Vec3 center, pole;
    if (!mesh || !center_input || !pole_input || !stats || !(radius > 0.0f))
        return 0;

    center.x = center_input->x;
    center.y = center_input->y;
    center.z = center_input->z;
    pole.x = pole_input->x;
    pole.y = pole_input->y;
    pole.z = pole_input->z;

    return gm_crater((GmMesh*)mesh, center, radius, pole,
                     edge_length, shade, break_through, moved,
                     (GmStats*)stats);
}

int SAD_FindSurface(SADGmMesh *mesh, const SADVec3 *blast_input, float probe_radius,
                    SADVec3 *surface_output, SADVec3 *normal_output)
{
    Vec3 blast, surface = {0.f, 0.f, 0.f}, normal = {0.f, 0.f, 0.f};
    float best_d2;
    float len;
    if (!mesh || !blast_input || !surface_output || !normal_output ||
        !mesh->pos || !mesh->tri || !mesh->aux || mesh->nv < 3 || mesh->nt < 1 ||
        !(probe_radius > 0.f)) return 0;
    blast.x = blast_input->x; blast.y = blast_input->y; blast.z = blast_input->z;
    best_d2 = probe_radius * probe_radius;
    gm_probe((GmMesh*)mesh, blast, probe_radius, 0, &blast, &best_d2, &surface, &normal);
    if (best_d2 >= probe_radius * probe_radius || best_d2 != best_d2) return 0;
    len = gm_sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (!(len > 1e-6f)) {
        normal.x = blast.x - surface.x; normal.y = blast.y - surface.y; normal.z = blast.z - surface.z;
        len = gm_sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    }
    if (!(len > 1e-6f)) return 0;
    normal_output->x = normal.x / len; normal_output->y = normal.y / len; normal_output->z = normal.z / len;
    surface_output->x = surface.x; surface_output->y = surface.y; surface_output->z = surface.z;
    return 1;
}

SAD_u32 SAD_CoreApiVersion(void)
{
    return 0x00010000u;  
}
