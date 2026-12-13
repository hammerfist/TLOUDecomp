#pragma once
#include "unk/search-map.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"

// Inferred from StartNextObserver, KickOldJobs and ExposureMapJob.
// The existing manager declaration only describes fields through 0x2084.
namespace ExposureDetail {
struct Metadata {
    int width[8], depth[8], height[8];
    int offsetX[8], offsetZ[8], offsetY[8], lift[8];
    int x,z,y;
    int16_t count,baseCount;
};
static_assert(sizeof(Metadata)==0xf0,"metadata");
struct Work {
    int begin,end,row,pad;
    void* outputRow;
    uint64_t unused;
    Unk_Vec4 origin;
    float cellSize, heightScale;
    bool debug;
};
struct Argument {
    struct Buffer { void* data; size_t size; } buffers[16];
    uint32_t mask;
    void set(unsigned i, void* data, size_t size) {
        buffers[i].data = data;
        buffers[i].size = size;
        mask |= 1u<<i;
    }
};
static_assert(sizeof(Work)==0x40 && sizeof(Argument)==0x108,"job layout");

template<class T> inline T& at(void* p, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p)+offset);
}
inline Unk_ExposureMapRequest& request(Unk_ExposureMapMgr* m) { return at<Unk_ExposureMapRequest>(m,0x1e60); }
inline Metadata& metadata(Unk_ExposureMapMgr* m) { return at<Metadata>(m,0x2090); }
inline Unk_Vec4& origin(Unk_ExposureMapMgr* m) { return at<Unk_Vec4>(m,0x2060); }
inline unsigned& meshCount(Unk_ExposureMapMgr* m) { return at<unsigned>(m,0x2070); }
inline unsigned& observer(Unk_ExposureMapMgr* m) { return at<unsigned>(m,0x2044); }
inline Unk_NavMeshHandle& handle(Unk_ExposureMapMgr* m, unsigned i) { return at<Unk_NavMeshHandle>(m,0x1e20+8*i); }
inline int& minX(Unk_ExposureMapMgr* m) { return at<int>(m,0x2074); }
inline int& maxX(Unk_ExposureMapMgr* m) { return at<int>(m,0x2078); }
inline int& minZ(Unk_ExposureMapMgr* m) { return at<int>(m,0x207c); }
inline int& maxZ(Unk_ExposureMapMgr* m) { return at<int>(m,0x2080); }
inline int imin(int a,int b) { return a<b ? a:b; }
inline int imax(int a,int b) { return a>b ? a:b; }
}
void sub_096ef90(Unk_ExposureMapMgr*,void**,uint32_t*);
bool sub_084ff80(Unk_ExposureMapMgr*);
void KickOldJobs(Unk_ExposureMapMgr*,void**,uint32_t*,int);
void ExposureMapJob(uint64_t arg);
void sub_084f2d0(Unk_ExposureMapMgr* m);
bool sub_084f810(Unk_ExposureMapMgr* m);
bool sub_084ff80(Unk_ExposureMapMgr* m);
void KickOldJobs(Unk_ExposureMapMgr* m, void** maps, uint32_t* sizes, int limit);
void sub_0851810(Unk_ExposureMapMgr* m);
void sub_0851b70(Unk_ExposureMapMgr* m, Unk_NavMesh* mesh);
bool sub_0852190(Unk_ExposureMapMgr* m, uint32_t id, const Unk_ExposureMapRequest* req);
