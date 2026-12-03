 
#include "sad_android_geometry.h"
#include "sad_core_api.h"
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {
using CreateFn = void* (*)(int, int, uint32_t);
using UnlockFn = void* (*)(void*);
using DestroyFn = void (*)(void*);
using SetGeometryFn = void* (*)(void*, void*, uint32_t);
using AppendMaterialFn = int (*)(void*, void*);
struct Frame { float x,y,z,c,s; };
struct Grave { void* geometry; uint32_t tick; };
static SADAndroidApi g_api{};
static Grave g_graves[64]{};
static uint32_t g_graveCount=0, g_tick=0;

static constexpr uint32_t kBuildingStride=0x3C;

static constexpr uint32_t kGeometryMorphTargetOffset=0x60;
static constexpr uint32_t kGeometryHeaderSize=0x64;
static constexpr uint32_t kMaxVertices=12000, kMaxTriangles=12000;
static constexpr float kProbeRadius=3.25f;

static uint32_t rd32(const void* p) { uint32_t v; std::memcpy(&v,p,4); return v; }
static uint16_t rd16(const void* p) { uint16_t v; std::memcpy(&v,p,2); return v; }
static float rdf(const void* p) { float v; std::memcpy(&v,p,4); return v; }
static void wr16(void* p,uint16_t v) { std::memcpy(p,&v,2); }
static void wr32(void* p,uint32_t v) { std::memcpy(p,&v,4); }
static void wrf(void* p,float v) { std::memcpy(p,&v,4); }
static bool sane(float x) { return std::isfinite(x) && std::fabs(x)<12000.0f; }
static bool entityFrame(uintptr_t e, Frame* f) {
    uint8_t eb[0x18]; std::memcpy(eb,(void*)e,sizeof(eb));
    uintptr_t m=rd32(eb+0x14);
    if (m) {
        uint8_t mb[0x40]; std::memcpy(mb,(void*)m,sizeof(mb));
        float rx=rdf(mb), ry=rdf(mb+4), rz=rdf(mb+8);
        float fx=rdf(mb+0x10), fy=rdf(mb+0x14), fz=rdf(mb+0x18);
        float ux=rdf(mb+0x20), uy=rdf(mb+0x24), uz=rdf(mb+0x28);
        if (std::fabs(uz-1.f)>.03f || std::fabs(ux)>.03f || std::fabs(uy)>.03f ||
            std::fabs(rz)>.03f || std::fabs(fz)>.03f || std::fabs(rx-fy)>.04f ||
            std::fabs(ry+fx)>.04f || std::fabs(rx*rx+ry*ry-1.f)>.06f) return false;
        f->c=rx; f->s=ry; f->x=rdf(mb+0x30); f->y=rdf(mb+0x34); f->z=rdf(mb+0x38);
    } else {
        float h=rdf(eb+0x10); if (!std::isfinite(h)||std::fabs(h)>100.f) return false;
        f->s=std::sin(h); f->c=std::cos(h); f->x=rdf(eb+4); f->y=rdf(eb+8); f->z=rdf(eb+0xC);
    }
    return sane(f->x)&&sane(f->y)&&sane(f->z);
}
static SADVec3 toLocal(const Frame& f, float x,float y,float z) {
    float dx=x-f.x,dy=y-f.y; return {dx*f.c+dy*f.s,-dx*f.s+dy*f.c,z-f.z};
}
static void holdOldGeometry(void* geom) {
    if (!geom) return;
    uint16_t rc=rd16((uint8_t*)geom+0x0E);
    if (!rc || rc==0xFFFF) return;
    wr16((uint8_t*)geom+0x0E,(uint16_t)(rc+1));
    if (g_graveCount==64) {
        auto destroy=(DestroyFn)g_api.geometryDestroy;
        if (destroy) destroy(g_graves[0].geometry);
        g_graves[0]=g_graves[--g_graveCount];
    }
    g_graves[g_graveCount++]={geom,g_tick};
}
struct MeshBuffers {
    SADGmMesh m{};
    SADVec3* pos=nullptr; uint16_t* tri=nullptr; uint16_t* aux=nullptr; uint8_t* flag=nullptr;
    float* uv0=nullptr; float* uv1=nullptr; float* normals=nullptr; uint8_t* pre=nullptr;
    void release() { std::free(pos);std::free(tri);std::free(aux);std::free(flag);std::free(uv0);std::free(uv1);std::free(normals);std::free(pre); }
};

static int inspectMesh(uintptr_t geom) {
    uint8_t head[kGeometryHeaderSize];
    std::memcpy(head, (void*)geom, sizeof(head));
    uint32_t flags=rd32(head+8), nt=rd32(head+0x10), nv=rd32(head+0x14);
    uint32_t nMorph=rd32(head+0x18), nSets=rd32(head+0x1C);
    uint32_t nMat=rd32(head+0x24);
    uintptr_t tris=rd32(head+0x2C), pre=rd32(head+0x30);
    uintptr_t uv0=rd32(head+0x34), uv1=rd32(head+0x38);
    uintptr_t mt=rd32(head+kGeometryMorphTargetOffset);
    uintptr_t mats=rd32(head+0x20);

    if (flags & 0x0F000000u) return 1;
    if (nMorph!=1 || nv<3 || nt<1 || nv>kMaxVertices || nt>kMaxTriangles || nSets>2)
        return 2;
    if (!tris || !mt) return 3;
    if (!nMat || nMat>512 || !mats) return 7;

    uint8_t morph[0x1C];
    std::memcpy(morph, (void*)mt, sizeof(morph));
    if (rd32(morph)!=(uint32_t)geom || !rd32(morph+0x14)) return 4;
    if ((nSets && !uv0) || (nSets>1 && !uv1)) return 5;
    if (((flags&0x08u) && !pre) || ((flags&0x10u) && !rd32(morph+0x18))) return 6;
    return 0;
}

static int loadMesh(uintptr_t geom, MeshBuffers* b,
                    uint8_t oldHead[kGeometryHeaderSize], uint8_t morph[0x1C]) {
    const int check=inspectMesh(geom);
    if (check) return check;
    std::memcpy(oldHead,(void*)geom,kGeometryHeaderSize);
    uint32_t nt=rd32(oldHead+0x10), nv=rd32(oldHead+0x14), nSets=rd32(oldHead+0x1C), flags=rd32(oldHead+8);
    uintptr_t tris=rd32(oldHead+0x2C), pre=rd32(oldHead+0x30), uv0=rd32(oldHead+0x34), uv1=rd32(oldHead+0x38), mt=rd32(oldHead+kGeometryMorphTargetOffset);
    std::memcpy(morph,(void*)mt,0x1C);
    uintptr_t verts=rd32(morph+0x14), normals=rd32(morph+0x18);

    b->pos=(SADVec3*)std::malloc(sizeof(SADVec3)*65535);
    b->tri=(uint16_t*)std::malloc(sizeof(uint16_t)*65535*3);
    b->aux=(uint16_t*)std::malloc(sizeof(uint16_t)*65535);
    b->flag=(uint8_t*)std::calloc(65535,1);
    if (!b->pos||!b->tri||!b->aux||!b->flag) return 13;
    std::memcpy(b->pos,(void*)verts,nv*sizeof(SADVec3));
    const uint8_t* tr=(const uint8_t*)tris;
    const uint32_t nMat=rd32(oldHead+0x24);
    for(uint32_t i=0;i<nt;i++) {
        for(int k=0;k<3;k++) {
            uint16_t v=rd16(tr+i*8+k*2);
            if(v>=nv) return 14;
            b->tri[i*3+k]=v;
        }
        b->aux[i]=rd16(tr+i*8+6);
        if(b->aux[i]>=nMat) return 15;
    }
    b->m.nv=nv; b->m.nt=nt; b->m.pos=b->pos; b->m.tri=b->tri;
    b->m.aux=b->aux; b->m.flag=b->flag; b->m.normalAttr=-1;
    if(nSets) {
        b->uv0=(float*)std::malloc(sizeof(float)*65535*2);
        if(!b->uv0) return 13;
        std::memcpy(b->uv0,(void*)uv0,nv*8);
        b->m.fa[b->m.nf]=b->uv0; b->m.fdim[b->m.nf++]=2;
    }
    if(nSets>1) {
        b->uv1=(float*)std::malloc(sizeof(float)*65535*2);
        if(!b->uv1) return 13;
        std::memcpy(b->uv1,(void*)uv1,nv*8);
        b->m.fa[b->m.nf]=b->uv1; b->m.fdim[b->m.nf++]=2;
    }
    if((flags&0x10u)&&normals) {
        b->normals=(float*)std::malloc(sizeof(float)*65535*3);
        if(!b->normals) return 13;
        std::memcpy(b->normals,(void*)normals,nv*12);
        b->m.normalAttr=(int)b->m.nf; b->m.fa[b->m.nf]=b->normals; b->m.fdim[b->m.nf++]=3;
    }
    if((flags&0x08u)&&pre) {
        b->pre=(uint8_t*)std::malloc(65535*4);
        if(!b->pre) return 13;
        std::memcpy(b->pre,(void*)pre,nv*4); b->m.ba[b->m.nb++]=b->pre;
    }
    return 0;
}

struct Candidate { uintptr_t atomic; uintptr_t geom; Frame frame; float d2; uint32_t model; };
static constexpr uint32_t kMaxCandidates=32;
static void keepNearest(Candidate list[kMaxCandidates], uint32_t* count, const Candidate& c) {
    uint32_t pos=0;
    while(pos<*count && list[pos].d2<=c.d2) ++pos;
    if(pos>=kMaxCandidates) return;
    uint32_t end=*count<kMaxCandidates?*count:kMaxCandidates-1;
    while(end>pos) { list[end]=list[end-1]; --end; }
    list[pos]=c;
    if(*count<kMaxCandidates) ++*count;
}
static bool writeMesh(uintptr_t atomic, uintptr_t oldGeom, const uint8_t oldHead[kGeometryHeaderSize], const uint8_t oldMorph[0x1C], MeshBuffers* b) {
    auto create=(CreateFn)g_api.geometryCreate;
    auto lock=(void* (*)(void*, int))g_api.geometryLock;
    auto unlock=(UnlockFn)g_api.geometryUnlock;
    auto destroy=(DestroyFn)g_api.geometryDestroy;
    auto set=(SetGeometryFn)g_api.atomicSetGeometry;
    auto append=(AppendMaterialFn)g_api.appendMaterial;
    if(!create||!lock||!unlock||!destroy||!set||!append||!b->m.nv||!b->m.nt) return false;

    uint32_t flags=rd32(oldHead+8), nSets=rd32(oldHead+0x1C), nMat=rd32(oldHead+0x24), oldMats=rd32(oldHead+0x20);
    if (!nMat || nMat>512 || !oldMats || nSets>2) return false;
    uint32_t fmt=(flags&0xFEu)|(nSets<<16);  
    void* ng=create((int)b->m.nv,(int)b->m.nt,fmt);
    if(!ng) return false;

    if(lock(ng,0xFFF)!=ng) { destroy(ng); return false; }

    uint8_t* g=(uint8_t*)ng;
    uint32_t triPtr=rd32(g+0x2C), prePtr=rd32(g+0x30), uv0Ptr=rd32(g+0x34), uv1Ptr=rd32(g+0x38);
    uint32_t mt=rd32(g+kGeometryMorphTargetOffset);
    if(rd32(g+0x14)!=b->m.nv || rd32(g+0x10)!=b->m.nt || rd32(g+0x18)!=1 ||
       !triPtr || !mt || rd32((void*)mt)!=(uint32_t)(uintptr_t)ng || !rd32((uint8_t*)mt+0x14) ||
       (b->pre && !prePtr) || (b->uv0 && !uv0Ptr) || (b->uv1 && !uv1Ptr) ||
       (b->normals && !rd32((uint8_t*)mt+0x18))) {
        unlock(ng); destroy(ng); return false;
    }

    for(uint32_t i=0;i<nMat;i++) {
        uintptr_t mat=rd32((void*)(oldMats+i*4));
        if(!mat || append(g+0x20,(void*)mat)!=(int)i) {
            unlock(ng); destroy(ng); return false;
        }
    }

    uint8_t* outTri=(uint8_t*)triPtr;
    for(uint32_t i=0;i<b->m.nt;i++) {
        wr16(outTri+i*8,b->m.tri[i*3]);
        wr16(outTri+i*8+2,b->m.tri[i*3+1]);
        wr16(outTri+i*8+4,b->m.tri[i*3+2]);
        wr16(outTri+i*8+6,b->m.aux[i]);
    }
    std::memcpy((void*)rd32((uint8_t*)mt+0x14),b->pos,b->m.nv*12);
    if(b->pre && prePtr) std::memcpy((void*)prePtr,b->pre,b->m.nv*4);
    if(b->uv0 && uv0Ptr) std::memcpy((void*)uv0Ptr,b->uv0,b->m.nv*8);
    if(b->uv1 && uv1Ptr) std::memcpy((void*)uv1Ptr,b->uv1,b->m.nv*8);
    if(b->normals && rd32((uint8_t*)mt+0x18)) std::memcpy((void*)rd32((uint8_t*)mt+0x18),b->normals,b->m.nv*12);

    float cx=rdf(oldMorph+4),cy=rdf(oldMorph+8),cz=rdf(oldMorph+0xC),r2=rdf(oldMorph+0x10);
    r2*=r2;
    for(uint32_t i=0;i<b->m.nv;i++) {
        float x=b->pos[i].x-cx,y=b->pos[i].y-cy,z=b->pos[i].z-cz,d=x*x+y*y+z*z;
        if(d>r2) r2=d;
    }
    uint8_t* nmt=(uint8_t*)mt;
    wrf(nmt+4,cx); wrf(nmt+8,cy); wrf(nmt+0xC,cz); wrf(nmt+0x10,std::sqrt(r2)+0.05f);

    if(g_api.memMalloc && g_api.extraVcVar && oldGeom) {
        const uint32_t vcOff=rd32((void*)g_api.extraVcVar);
        if(vcOff>=0x60u && vcOff<0x400u && (vcOff&3u)==0) {
            const uint32_t dnBalance=rd32((void*)(oldGeom+vcOff+8));
            const size_t bytes=(size_t)b->m.nv*4u;
            uint32_t* night=(uint32_t*)((void*(*)(uint32_t))g_api.memMalloc)((uint32_t)bytes);
            uint32_t* day=night ? (uint32_t*)((void*(*)(uint32_t))g_api.memMalloc)((uint32_t)bytes) : nullptr;
            if(night && day) {
                for(uint32_t i=0;i<b->m.nv;i++) { night[i]=0xFFFFFFFFu; day[i]=0xFFFFFFFFu; }
                wr32(g+vcOff,(uint32_t)(uintptr_t)night);
                wr32(g+vcOff+4,(uint32_t)(uintptr_t)day);
                wr32(g+vcOff+8,dnBalance);
            } else {
                if(night && g_api.memFree) ((void(*)(void*))g_api.memFree)(night);
                if(day && g_api.memFree) ((void(*)(void*))g_api.memFree)(day);
            }
        }
    }

    if(unlock(ng)!=ng) { destroy(ng); return false; }
    holdOldGeometry((void*)oldGeom);
    set((void*)atomic,ng,0);
    destroy(ng);  
    return true;
}
}

extern "C" void SAD_AndroidGeometryInit(const SADAndroidApi* api) { if(api)g_api=*api; }

static constexpr uint32_t kEntityModelIndexOffset=0x26;
static constexpr uint32_t kBaseInfoColModelOffset=0x2C;
static constexpr uint32_t kColModelDataOffset=0x2C;
static constexpr uint32_t kColDataVerticesOffset=0x14;
static constexpr uint32_t kColDataTrianglesOffset=0x18;
static constexpr uint32_t kColDataPlanesOffset=0x1C;
static constexpr uint32_t kColDataShadowTrisOffset=0x20;
static constexpr uint32_t kMaxModelIndex=30000;

static void probeCollision(uintptr_t ent, SADAndroidGeomDiag* d) {
    if (!g_api.modelInfoPtrs) return;
    uint16_t modelIndex=rd16((void*)(ent+kEntityModelIndexOffset));
    if (modelIndex>=kMaxModelIndex) return;
    uintptr_t info=rd32((void*)(g_api.modelInfoPtrs+(uintptr_t)modelIndex*4u));
    if (!info) return;
    uintptr_t colModel=rd32((void*)(info+kBaseInfoColModelOffset));
    if (!colModel) return;
    uintptr_t colData=rd32((void*)(colModel+kColModelDataOffset));

    d->colSamples=1;
    d->colModelIndex=modelIndex; d->colInfo=(uint32_t)info;
    d->colModel=(uint32_t)colModel; d->colData=(uint32_t)colData;
    if (!colData) return;

    d->colNumSpheres=rd16((void*)colData);
    d->colNumBoxes=rd16((void*)(colData+2));
    d->colNumTriangles=rd16((void*)(colData+4));
    d->colFlags=*(const uint8_t*)(colData+7);
    uintptr_t verts=rd32((void*)(colData+kColDataVerticesOffset));
    uintptr_t tris=rd32((void*)(colData+kColDataTrianglesOffset));
    d->colVertices=(uint32_t)verts;
    d->colTriangles=(uint32_t)tris;
    d->colTrianglePlanes=rd32((void*)(colData+kColDataPlanesOffset));
    d->colShadowTriangles=rd32((void*)(colData+kColDataShadowTrisOffset));

    if (verts) for (int k=0;k<3;++k) d->colVtx0[k]=rd32((void*)(verts+k*4u));
    if (tris && d->colNumTriangles) for (int k=0;k<4;++k) d->colTri0[k]=rd32((void*)(tris+k*4u));
}

static constexpr uint32_t kProxyMaxIndex=60000;  
static uint32_t modelIndexOf(uintptr_t ent) { return rd16((void*)(ent+kEntityModelIndexOffset)); }
static uintptr_t colModelOf(uintptr_t ent) {
    if (!g_api.modelInfoPtrs) return 0;
    uint32_t modelIndex=modelIndexOf(ent);
    if (modelIndex>=kMaxModelIndex) return 0;
    uintptr_t info=rd32((void*)(g_api.modelInfoPtrs+(uintptr_t)modelIndex*4u));
    if (!info) return 0;
    return rd32((void*)(info+kBaseInfoColModelOffset));
}
static uintptr_t collisionDataOf(uintptr_t ent) {
    uintptr_t colModel=colModelOf(ent); if (!colModel) return 0;
    uintptr_t colData=rd32((void*)(colModel+kColModelDataOffset));
    if (!colData || rd16((void*)(colData+4))==0) return 0;
    return colData;
}

static bool inColBounds(uintptr_t colModel, const SADVec3& p, float margin, float* centreDist) {
    const float mn[3]={rdf((void*)(colModel)),rdf((void*)(colModel+4)),rdf((void*)(colModel+8))};
    const float mx[3]={rdf((void*)(colModel+0xC)),rdf((void*)(colModel+0x10)),rdf((void*)(colModel+0x14))};
    const float pc[3]={p.x,p.y,p.z};
    float d2=0.0f;
    for (int i=0;i<3;i++) {
        if (!std::isfinite(mn[i])||!std::isfinite(mx[i])||std::fabs(mn[i])>12000.0f||std::fabs(mx[i])>12000.0f) return false;
        if (pc[i]<mn[i]-margin || pc[i]>mx[i]+margin) return false;
        const float c=0.5f*(mn[i]+mx[i]);
        d2+=(pc[i]-c)*(pc[i]-c);
    }
     
    float boxD2=0.0f;
    for (int i=0;i<3;i++) {
        const float lo=mn[i]-margin, hi=mx[i]+margin;
        const float over=pc[i]<lo ? lo-pc[i] : (pc[i]>hi ? pc[i]-hi : 0.0f);
        boxD2+=over*over;
    }
    *centreDist=std::sqrt(boxD2)*1000.0f+std::sqrt(d2)*0.001f;
    return true;
}
static int loadCollisionMesh(uintptr_t colData, MeshBuffers* b) {
    uint16_t nt=rd16((void*)(colData+4));
    uintptr_t verts=rd32((void*)(colData+kColDataVerticesOffset));
    uintptr_t tris=rd32((void*)(colData+kColDataTrianglesOffset));
    if (!nt || nt>kMaxTriangles || !verts || !tris) return 3;
    uint32_t maxIdx=0;
    for (uint32_t i=0;i<nt;i++) {
        for (int k=0;k<3;k++) {
            uint32_t v=rd32((void*)(tris+i*16u+k*4u));
            if (v>=kProxyMaxIndex) return 14;
            if (v>maxIdx) maxIdx=v;
        }
    }
    const uint32_t nv=maxIdx+1;
    b->pos=(SADVec3*)std::malloc(sizeof(SADVec3)*65535);
    b->tri=(uint16_t*)std::malloc(sizeof(uint16_t)*65535*3);
    b->aux=(uint16_t*)std::calloc(65535,sizeof(uint16_t));
    b->flag=(uint8_t*)std::calloc(65535,1);
    if (!b->pos||!b->tri||!b->aux||!b->flag) return 13;
    std::memcpy(b->pos,(void*)verts,nv*sizeof(SADVec3));
    for (uint32_t i=0;i<nt;i++) {
        for (int k=0;k<3;k++) b->tri[i*3+k]=(uint16_t)rd32((void*)(tris+i*16u+k*4u));
        b->aux[i]=0;  
    }
    b->m.nv=(int)nv; b->m.nt=(int)nt; b->m.pos=b->pos; b->m.tri=b->tri;
    b->m.aux=b->aux; b->m.flag=b->flag; b->m.normalAttr=-1;

    double centreX=0, centreY=0, centreZ=0;
    for (uint32_t v=0;v<nv;v++) { centreX+=b->pos[v].x; centreY+=b->pos[v].y; centreZ+=b->pos[v].z; }
    if (nv) { centreX/=nv; centreY/=nv; centreZ/=nv; }
    std::vector<float> acc(nv*3,0.0f);
    for (uint32_t i=0;i<nt;i++) {
        const SADVec3 a=b->pos[b->tri[i*3]], bb=b->pos[b->tri[i*3+1]], c=b->pos[b->tri[i*3+2]];
        float ux=bb.x-a.x, uy=bb.y-a.y, uz=bb.z-a.z, vx=c.x-a.x, vy=c.y-a.y, vz=c.z-a.z;
        float nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
        float cenX=(a.x+bb.x+c.x)/3.0f-(float)centreX, cenY=(a.y+bb.y+c.y)/3.0f-(float)centreY, cenZ=(a.z+bb.z+c.z)/3.0f-(float)centreZ;
        if (nx*cenX+ny*cenY+nz*cenZ < 0.0f) {           
            uint16_t t=b->tri[i*3+1]; b->tri[i*3+1]=b->tri[i*3+2]; b->tri[i*3+2]=t;
            nx=-nx; ny=-ny; nz=-nz;
        }
        for (int k=0;k<3;k++) {
            uint32_t vi=b->tri[i*3+k];
            acc[vi*3]+=nx; acc[vi*3+1]+=ny; acc[vi*3+2]+=nz;
        }
    }
    b->uv0=(float*)std::calloc(65535*2,sizeof(float));
    b->normals=(float*)std::calloc(65535*3,sizeof(float));
    if (!b->uv0 || !b->normals) return 13;
    for (uint32_t v=0;v<nv;v++) {
        float x=acc[v*3], y=acc[v*3+1], z=acc[v*3+2];
        float len=std::sqrt(x*x+y*y+z*z);
        if (len>1e-12f) { x/=len; y/=len; z/=len; } else { x=0; y=0; z=1; }
        b->normals[v*3]=x; b->normals[v*3+1]=y; b->normals[v*3+2]=z;
    }
    const float kTexelsPerUnit=1.0f/3.0f;  
    for (uint32_t v=0;v<nv;v++) {
        float nx=std::fabs(acc[v*3]), ny=std::fabs(acc[v*3+1]), nz=std::fabs(acc[v*3+2]);
        const SADVec3 &p=b->pos[v];
        float u, w;
        if (nz>=nx && nz>=ny)      { u=p.x; w=p.y; }    
        else if (nx>=ny)           { u=p.y; w=p.z; }    
        else                       { u=p.x; w=p.z; }    
        b->uv0[v*2]=u*kTexelsPerUnit; b->uv0[v*2+1]=w*kTexelsPerUnit;
    }
    b->m.fa[b->m.nf]=b->uv0; b->m.fdim[b->m.nf++]=2;

    b->m.normalAttr=(int)b->m.nf; b->m.fa[b->m.nf]=b->normals; b->m.fdim[b->m.nf++]=3;

    b->pre=(uint8_t*)std::malloc(65535*4);
    if (!b->pre) return 13;
    std::memset(b->pre,0xFF,65535*4);
    b->m.ba[b->m.nb++]=b->pre;
    return 0;
}
struct ProxyCandidate { bool valid; uintptr_t atomic, geom, colData; Frame f; float dist; uint32_t model; uintptr_t ent; };
static constexpr float kProxyCraterScale=2.0f;
 
static SADVec3 closestPointOnTriangle(SADVec3 p, SADVec3 a, SADVec3 b, SADVec3 c) {
    auto sub=[](SADVec3 x,SADVec3 y){return SADVec3{x.x-y.x,x.y-y.y,x.z-y.z};};
    auto dot=[](SADVec3 x,SADVec3 y){return x.x*y.x+x.y*y.y+x.z*y.z;};
    auto add=[](SADVec3 x,SADVec3 y){return SADVec3{x.x+y.x,x.y+y.y,x.z+y.z};};
    auto mul=[](SADVec3 x,float s){return SADVec3{x.x*s,x.y*s,x.z*s};};
    SADVec3 ab=sub(b,a), ac=sub(c,a), ap=sub(p,a);
    float d1=dot(ab,ap), d2=dot(ac,ap); if (d1<=0 && d2<=0) return a;
    SADVec3 bp=sub(p,b); float d3=dot(ab,bp), d4=dot(ac,bp); if (d3>=0 && d4<=d3) return b;
    float vc=d1*d4-d3*d2; if (vc<=0 && d1>=0 && d3<=0) return add(a,mul(ab,d1/(d1-d3)));
    SADVec3 cp=sub(p,c); float d5=dot(ab,cp), d6=dot(ac,cp); if (d6>=0 && d5<=d6) return c;
    float vb=d5*d2-d1*d6; if (vb<=0 && d2>=0 && d6<=0) return add(a,mul(ac,d2/(d2-d6)));
    float va=d3*d6-d5*d4; if (va<=0 && (d4-d3)>=0 && (d5-d6)>=0) { float w=(d4-d3)/((d4-d3)+(d5-d6)); return add(b,mul(sub(c,b),w)); }
    float denom=1.0f/(va+vb+vc); float v=vb*denom, w=vc*denom;
    return add(a,add(mul(ab,v),mul(ac,w)));
}
 
static bool nearestSurface(const MeshBuffers& b, SADVec3 p, float maxDist, SADVec3* surface, SADVec3* normal) {
    float best=maxDist*maxDist; bool found=false;
    for (int t=0;t<b.m.nt;t++) {
        const SADVec3 a=b.pos[b.tri[t*3]], bb=b.pos[b.tri[t*3+1]], c=b.pos[b.tri[t*3+2]];
        const SADVec3 q=closestPointOnTriangle(p,a,bb,c);
        const float dx=q.x-p.x, dy=q.y-p.y, dz=q.z-p.z, d2=dx*dx+dy*dy+dz*dz;
        if (d2<best) {
            const float ux=bb.x-a.x, uy=bb.y-a.y, uz=bb.z-a.z, vx=c.x-a.x, vy=c.y-a.y, vz=c.z-a.z;
            float n[3]={uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx};
            const float nl=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
            if (!(nl>1e-9f)) continue;
            best=d2; found=true; *surface=q; *normal=SADVec3{n[0]/nl,n[1]/nl,n[2]/nl};
        }
    }
    return found;
}
static int carveProxy(const ProxyCandidate& p, float wx,float wy,float wz,float radius,float depth,
                      SADAndroidGeomDiag* diag) {
    float extent=0.0f;
    if (const uintptr_t colModel=colModelOf(p.ent)) {
        for (int k=0;k<3;k++) {
            const float span=rdf((void*)(colModel+0xCu+4u*k))-rdf((void*)(colModel+4u*k));
            if (std::isfinite(span) && span>extent) extent=span;
        }
    }
     
    float sizeScale=extent/12.0f; if (!(sizeScale>1.0f)) sizeScale=1.0f; if (sizeScale>4.0f) sizeScale=4.0f;
    radius*=kProxyCraterScale*sizeScale; depth*=kProxyCraterScale*sizeScale;
    probeCollision(p.ent,diag);
    diag->carveRadius=radius;
    if (const uintptr_t colModel=colModelOf(p.ent)) {
        for (int k=0;k<3;k++) {
            diag->carveBoundsMin[k]=rdf((void*)(colModel+4u*k));
            diag->carveBoundsMax[k]=rdf((void*)(colModel+0xCu+4u*k));
        }
    }
    MeshBuffers b;
    const int load=loadCollisionMesh(p.colData,&b);
    if (load) { b.release(); diag->proxyResult=load; return 0; }
    SADVec3 blast=toLocal(p.f,wx,wy,wz), surface{}, normal{};
    diag->carveLocal[0]=blast.x; diag->carveLocal[1]=blast.y; diag->carveLocal[2]=blast.z;
    if (!SAD_FindSurface(&b.m,&blast,kProbeRadius,&surface,&normal)) {
         
        if (!nearestSurface(b,blast,std::fmax(3.0f*kProbeRadius,2.0f*radius),&surface,&normal)) {
            b.release(); diag->proxyResult=-3; return 0;
        }
    }
    diag->carveSurface[0]=surface.x; diag->carveSurface[1]=surface.y; diag->carveSurface[2]=surface.z;
    const float nlen=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
    if (nlen<0.5f || !std::isfinite(nlen)) { b.release(); diag->proxyResult=-4; return 0; }
    if (!(radius>0.05f) || !(depth>0.05f) || !std::isfinite(radius) || !std::isfinite(depth)) {
        b.release(); diag->proxyResult=-4; return 0;
    }
    const float sphereRadius=(radius*radius+depth*depth)/(2.0f*depth);
    const float centerOffset=sphereRadius-depth;
    float edgeLength=0.6f*radius; if (edgeLength<0.6f) edgeLength=0.6f;
    SADVec3 center{surface.x+normal.x*centerOffset,surface.y+normal.y*centerOffset,surface.z+normal.z*centerOffset};
    SADVec3 pole{center.x+normal.x*sphereRadius,center.y+normal.y*sphereRadius,center.z+normal.z*sphereRadius};
    SADGmStats stats{};
    const int changed=SAD_CarveMesh(&b.m,&center,sphereRadius,&pole,edgeLength,1.0f,0,b.flag,&stats);
    if (changed<=0) { b.release(); diag->proxyResult=-5; return 0; }

    uint8_t head[kGeometryHeaderSize], morph[0x1C];
    std::memcpy(head,(void*)p.geom,kGeometryHeaderSize);
    std::memcpy(morph,(void*)rd32(head+kGeometryMorphTargetOffset),sizeof(morph));
    wr32(head+8, (rd32(head+8) & ~(0x80u|0x0F000000u)) | 0x04u | 0x08u | 0x10u);
    wr32(head+0x1C, 1);
    const bool ok=writeMesh(p.atomic,p.geom,head,morph,&b);
    b.release();
    if (!ok) { diag->proxyResult=-6; return 0; }
    diag->proxyResult=1;
    diag->carveSource=2; diag->carveModel=p.model; diag->carveAtomic=(uint32_t)p.atomic;
    return 1;
}

extern "C" int SAD_AndroidCarveOneBuilding(float wx,float wy,float wz,float radius,float depth,
                                                   SADAndroidGeomDiag* diag) {
    SADAndroidGeomDiag local{};
    if (!diag) diag=&local;
    std::memset(diag,0,sizeof(*diag));
    if(!g_api.buildingPoolGlobal||!g_api.geometryCreate) return -1;
    uintptr_t pool=rd32((void*)g_api.buildingPoolGlobal); if(!pool)return -1;
    uintptr_t storage=rd32((void*)pool), map=rd32((void*)(pool+4));
    uint32_t cap=rd32((void*)(pool+8));
    if(!storage||!map||cap==0||cap>100000)return -1;

    Candidate candidates[kMaxCandidates]{};
    uint32_t candidateCount=0;
    ProxyCandidate proxy{};
    for(uint32_t i=0;i<cap;i++) {
        if((*((uint8_t*)map+i))&0x80u) continue;
        uintptr_t ent=storage+i*kBuildingStride;
        uintptr_t atomic=rd32((void*)(ent+0x18));
        if(!atomic||*(uint8_t*)atomic!=1) continue;
        uintptr_t geom=rd32((void*)(atomic+0x18)); if(!geom)continue;
        Frame f{}; if(!entityFrame(ent,&f))continue;

        SADVec3 localBlast=toLocal(f,wx,wy,wz);
        uint32_t flags=rd32((void*)(geom+8));
        if(flags & 0x0F000000u) {

            const uintptr_t colModel=colModelOf(ent);
            if(!colModel) { ++diag->noCollisionSkipped; continue; }
            float cdist=0.0f;
            if(!inColBounds(colModel,localBlast,std::fmax(kProbeRadius,1.5f*radius),&cdist)) continue;
            ++diag->nearbyMeshes;
            ++diag->nativeRejected;
            ++diag->nativeSamples;
            if(diag->nativeSamples==1) {

                uint8_t nh[kGeometryHeaderSize];
                std::memcpy(nh,(void*)geom,sizeof(nh));
                diag->nativeFirstFlags=rd32(nh+8);
                diag->nativeFirstNumTriangles=rd32(nh+0x10);
                diag->nativeFirstNumVertices=rd32(nh+0x14);
                diag->nativeFirstNumMorphTargets=rd32(nh+0x18);
                diag->nativeFirstNumTexCoordSets=rd32(nh+0x1C);
                diag->nativeFirstTriangles=rd32(nh+0x2C);
                diag->nativeFirstPrelit=rd32(nh+0x30);
                diag->nativeFirstUv0=rd32(nh+0x34);
                diag->nativeFirstUv1=rd32(nh+0x38);
                diag->nativeFirstVertexBuffer=rd32(nh+0x54);
                diag->nativeFirstMesh=rd32(nh+0x58);
                diag->nativeFirstRepEntry=rd32(nh+0x5C);
                diag->nativeFirstMorphTarget=rd32(nh+0x60);
            }
            const uintptr_t cd=collisionDataOf(ent);
            if(cd && (!proxy.valid || cdist<proxy.dist))
                proxy=ProxyCandidate{true,atomic,geom,cd,f,cdist,modelIndexOf(ent),ent};
            continue;
        }

        uint32_t nv=rd32((void*)(geom+0x14)), nt=rd32((void*)(geom+0x10));
        uint32_t nMorph=rd32((void*)(geom+0x18));
        uintptr_t mt=rd32((void*)(geom+kGeometryMorphTargetOffset));
        if(nMorph!=1 || !mt || nv<3 || nt<1 || nv>kMaxVertices || nt>kMaxTriangles) continue;
        uint8_t mb[0x1C]; std::memcpy(mb,(void*)mt,sizeof(mb));
        if(rd32(mb)!=(uint32_t)geom) continue;
        float rr=rdf(mb+0x10)+kProbeRadius;
        float cx=rdf(mb+4), cy=rdf(mb+8), cz=rdf(mb+0xC);
        if(!std::isfinite(rr)||rr<=0.0f||!sane(cx)||!sane(cy)||!sane(cz)) continue;
        float dx=localBlast.x-cx, dy=localBlast.y-cy, dz=localBlast.z-cz;
        float d2=dx*dx+dy*dy+dz*dz;
        if(!std::isfinite(d2)||d2>rr*rr) continue;
        if(uintptr_t colModel=colModelOf(ent)) {
            float cdist=0.0f;
            if(!inColBounds(colModel,localBlast,std::fmax(kProbeRadius,1.5f*radius),&cdist)) continue;
        }
        ++diag->nearbyMeshes;

        const int check=inspectMesh(geom);
        if(check) {
            if(check==1) ++diag->nativeRejected;
            else ++diag->headerRejected;
            diag->lastRejectReason=check;
            continue;
        }
        Candidate c{atomic,geom,f,d2,modelIndexOf(ent)};
        keepNearest(candidates,&candidateCount,c);
    }
    diag->candidateCount=(int)candidateCount;

    int lastLoadError=0;
    for(uint32_t i=0;i<candidateCount;i++) {
        Candidate& c=candidates[i];
        MeshBuffers b; uint8_t head[kGeometryHeaderSize], morph[0x1C];
        int load=loadMesh(c.geom,&b,head,morph);
        if(load) {
            b.release(); ++diag->meshLoadFailures; lastLoadError=load; diag->lastLoadError=load;
            continue;  
        }

        SADVec3 blast=toLocal(c.frame,wx,wy,wz), surface{}, normal{};
        if(!SAD_FindSurface(&b.m,&blast,kProbeRadius,&surface,&normal)) {
            b.release(); ++diag->surfaceFailures; continue;
        }
        float nlen=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
        if(nlen<0.5f || !std::isfinite(nlen)) { b.release(); ++diag->normalFailures; continue; }
        if (!(radius>0.05f) || !(depth>0.05f) || !std::isfinite(radius) || !std::isfinite(depth)) {
            b.release(); ++diag->normalFailures; continue;
        }

        const float sphereRadius=(radius*radius+depth*depth)/(2.0f*depth);
        const float centerOffset=sphereRadius-depth;
        float edgeLength=0.6f*radius; if(edgeLength<0.6f)edgeLength=0.6f;
        SADVec3 center{surface.x+normal.x*centerOffset,surface.y+normal.y*centerOffset,surface.z+normal.z*centerOffset};
        SADVec3 pole{center.x+normal.x*sphereRadius,center.y+normal.y*sphereRadius,center.z+normal.z*sphereRadius};
        SADGmStats stats{};
        int changed=SAD_CarveMesh(&b.m,&center,sphereRadius,&pole,edgeLength,1.0f,0,b.flag,&stats);
        if(changed<=0) { b.release(); ++diag->carveFailures; continue; }
        const bool ok=(b.m.nv<=65535&&b.m.nt<=65535&&writeMesh(c.atomic,c.geom,head,morph,&b));
        b.release();
        if(ok) { diag->carveSource=1; diag->carveModel=c.model; diag->carveAtomic=(uint32_t)c.atomic; return 1; }
        ++diag->writeFailures;
    }

    if(proxy.valid) {
        diag->proxyAttempts=1;
        if(carveProxy(proxy,wx,wy,wz,radius,depth,diag)>0) return 1;
    }

    if(diag->writeFailures) return -6;
    if(diag->carveFailures) return -5;
    if(diag->normalFailures) return -4;
    if(diag->surfaceFailures) return -3;
    if(diag->meshLoadFailures) return -2;
    if(diag->nearbyMeshes && !candidateCount) return 0;
    (void)lastLoadError;
    return 0;
}
extern "C" void SAD_AndroidGeometryTick(void) {
    ++g_tick;auto destroy=(DestroyFn)g_api.geometryDestroy;uint32_t i=0;
    while(i<g_graveCount){if(g_tick-g_graves[i].tick>=6){if(destroy)destroy(g_graves[i].geometry);g_graves[i]=g_graves[--g_graveCount];}else ++i;}
}
