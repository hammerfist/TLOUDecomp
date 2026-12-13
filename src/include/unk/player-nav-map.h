#pragma once
#include "unk/ndlib-util.h"
#include "unk/nav.h"
namespace NavMapDetail {}

#include <math.h>
#include <float.h>
void sub_0bf2e90(const Unk_Bitmap2d*, Unk_Bitmap2dRay*, bool);
void sub_0bf34e0(const Unk_Bitmap2d*, Unk_Bitmap2dRay*, bool);
void sub_0bf47c0(Unk_0bf4700*, const Unk_Vec4&, const Unk_Vec4&);
void MakeQuadLs(Unk_0bf4700*, const Unk_Vec4*);
void sub_0bf5120(Unk_Bitmap2d*, const Unk_0bf4700*, bool);
Unk_Vec4 sub_0bf6f30(const Unk_Bitmap2d*, const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
bool sub_0bf6370(const Unk_Bitmap2d*, bool, const Unk_Vec4&, const Unk_Vec4&, int*);

namespace NavMapDetail {
template<class T> inline T& at(void* p, ptrdiff_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p)+off);
}
template<class T> inline const T& at(const void* p, ptrdiff_t off) {
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(p)+off);
}
inline __m128 mul(__m128 v, float scale) { return _mm_mul_ps(v,_mm_set1_ps(scale)); }
inline __m128 world(const NavMap* map, __m128 p) {
    return _mm_add_ps(map->m_origin.m,mul(p,map->m_cellSize));
}
inline Unk_Bitmap2dRay localRay(const NavMap* map, const Unk_Bitmap2dRay& ray) {
    Unk_Bitmap2dRay local = ray;
    _mm_storeu_ps(local.origin,mul(_mm_sub_ps(_mm_loadu_ps(ray.origin),map->m_origin.m),map->m_invCellSize));
    _mm_storeu_ps(local.dir,mul(_mm_loadu_ps(ray.dir),map->m_invCellSize));
    return local;
}
inline void copyHit(Unk_Bitmap2dRay* ray, const Unk_Bitmap2dRay& local, __m128 hit) {
    _mm_storeu_ps(ray->hitPos,hit);
    _mm_storeu_ps(ray->hitNormal,_mm_loadu_ps(local.hitNormal));
    ray->result = (ray->result&0x80) | (local.result&0x7f);
    ray->hitCell = local.hitCell;
    ray->lastCell = local.lastCell;
}
inline __m128 center(int cell) { return _mm_setr_ps(cell%170+.5f,0,cell/170+.5f,0); }
}

void sub_0bf4ef0(Unk_Bitmap2d*, const Unk_Vec4&, const Unk_Vec4&, bool);
namespace NavMapDetail {
inline __m128 vertex(const Unk_NavMesh* mesh, const Unk_NavPoly* poly, int i) {
    auto* v = poly->m_verts[i];
    __m128 local = _mm_add_ps(mesh->m_50.m,_mm_setr_ps(v[0],v[1],v[2],v[1]));
    return _mm_add_ps(mesh->m_locator.m_pos.m,UnkQ_Rotate(mesh->m_locator.m_rot.m,local));
}
inline __m128 relative(const Locator& loc, __m128 point) {
    return UnkQ_InvRotate(loc.m_rot.m,_mm_sub_ps(point,loc.m_pos.m));
}
inline uint64_t idBits(const Unk_NavId& id) {
    uint64_t value;
    memcpy(&value,&id,8);
    return value;
}
inline bool contains(const Unk_NavMeshHandle* list, unsigned count, Unk_NavId id) {
    for (unsigned i=0; i<count; ++i)
        if (idBits(list[i].m_id)==idBits(id)) return true;
    return false;
}
inline bool testBit(const Unk_Bitmap2d& bits, unsigned cell) {
    return (bits.words[cell/64] >> (cell%64)) & 1;
}
inline Unk_Vec4 xyz(const void* ptr, unsigned offset) {
    const auto* v = &at<float>(ptr,offset);
    return _mm_setr_ps(v[0],v[1],v[2],v[1]);
}
}

#include "unk/player-nav-records.h"
namespace NavMapDetail {
inline float halfValue(uint16_t h) {
    uint32_t v = h&0x7fff;
    uint32_t bits = v ? (v<<13)+0x38000000 : 0;
    if (v>0x7bff) bits |= 0x7f800000;
    bits |= (h&0x8000u)<<16;
    float result;
    memcpy(&result,&bits,4);
    return result;
}
inline __m128 xz(float x, float z) { return _mm_setr_ps(x,0,z,0); }
inline float length(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v))); }
}

void sub_0bf38a0(Unk_Bitmap2d*, const Unk_Bitmap2d*, int);
namespace NavMapDetail {
inline void setBit(Unk_Bitmap2d& bits, unsigned cell) {
    bits.words[cell/64] |= uint64_t(1)<<(cell%64);
}
}

bool sub_0bf3250(const Unk_Bitmap2d*, const float*);
namespace NavMapDetail {
struct Route {
    Unk_Vec4 points[512];
    uint16_t next[512];
};
inline float horizontal(__m128 v) { return length(xz(v[0],v[2])); }
inline bool clearSegment(const Unk_Bitmap2d* grid, __m128 a, __m128 b) {
    Unk_Bitmap2dRay ray{};
    _mm_storeu_ps(ray.origin,a);
    _mm_storeu_ps(ray.dir,_mm_sub_ps(b,a));
    sub_0bf2e90(grid,&ray,false);
    return (ray.result&0x7f)==4;
}
inline float segmentPenalty(const Unk_Bitmap2d* grid, __m128 a, __m128 b) {
    if (!grid) return 0;
    return _mm_cvtss_f32(sub_0bf6f30(grid,a,b,_mm_setzero_ps(),_mm_set1_ps(10)).m);
}
// Try removing the middle vertex. If that cuts across an obstacle,
// bisect the following edge to move the bend as far along as possible.
inline float shortcut(const Unk_Bitmap2d* grid, const Unk_Bitmap2d* costs,
                      __m128 a, __m128 b, __m128 c, float maxFree) {
    __m128 edge = _mm_sub_ps(c,b);
    float tolerance = .125f/length(edge);
    float fixedCost = segmentPenalty(costs,a,b);
    float low = 0, high = 1, t = 1;
    do {
        auto p = _mm_add_ps(b,mul(edge,t));
        auto d = _mm_sub_ps(p,a);
        bool fine = clearSegment(grid,a,p);
        if (fine && (maxFree<=0 || d[0]*d[0]+d[2]*d[2] > maxFree*maxFree))
            fine = !(fixedCost+segmentPenalty(costs,b,p)<segmentPenalty(costs,a,p));
        if (fine) low = t;
        else high = t;
        t = .5f*(low+high);
    } while (high-low>=tolerance);
    return low;
}
inline void append(NavMap* map, __m128 p) {
    if (map->m_numPath<16) map->m_path[map->m_numPath++] = p;
}
}
void Convolve(Unk_Bitmap2d*, const Unk_Bitmap2d*, uint32_t);

namespace NavMapDetail {
inline __m128 flat(__m128 v) { return xz(v[0],v[2]); }
inline __m128 direction(__m128 v) {
    auto h = flat(v);
    return _mm_mul_ps(h,UnkV_RsqrtNR(UnkV_Dot3(h,h)));
}
inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
}
Unk_Vec4 sub_08ab8f0(const NavMap* map, const Unk_Bitmap2d* first, const Unk_Bitmap2d* second, const Unk_Vec4& a, const Unk_Vec4& b);
void sub_08abd20(const NavMap* map, const Unk_Bitmap2d* bits, Unk_Bitmap2dRay* ray, bool flag);
bool sub_08abe00(const NavMap* map, const Unk_Bitmap2d* bits, const Unk_Vec4& pos, int* cell, float radius);
bool sub_08abf70(const NavMap* map, const Unk_Bitmap2d* bits, const Unk_Vec4& pos, int* cell, float radius);
bool sub_08abfd0(const NavMap* map, const Unk_Bitmap2d* bits, const Unk_Vec4& pos, Unk_Vec4* out, float radius);
void sub_08ac3a0(const NavMap* map, Unk_Bitmap2d* bits, const Unk_Vec4& pos, const Unk_Vec4& radius, bool set);
void sub_08ac420(const NavMap* map, Unk_Bitmap2d* bits, const Unk_Vec4* points, int count, bool set);
void sub_08ac4d0(const NavMap* map, Unk_Bitmap2d* bits, const NavPolyHandle* handle, const Locator& frame, bool set);
void sub_08ac710(const NavMap* map, Unk_Bitmap2d* bits, const NavPolyHandle* handle, const Locator& frame, const Unk_NavMeshHandle* reference);
void sub_08acaa0(const NavMap* map, Unk_Bitmap2d* bits, const Unk_NavMapJob* job, const Unk_NavMeshHandle* meshes, unsigned count, Unk_NavId* out, unsigned* size, unsigned capacity, uint64_t skip);
void sub_08acc40(const NavMap* map, Unk_Bitmap2d* fill, Unk_Bitmap2d* edges, const Unk_NavMapJob* job, Unk_NavMeshHandle* meshes, unsigned* count, unsigned capacity);
void sub_08ace10(const NavMap* map, Unk_Bitmap2d* first, Unk_Bitmap2d* second, Unk_Bitmap2d* third, Unk_Bitmap2d* saved, const Unk_NavMeshHandle* meshes, unsigned count, const Unk_NavMapJob* job);
Unk_Vec4 sub_08ada10(const NavMap* map, int x, int z, const Unk_Vec4& pos);
bool sub_08adb90(const NavMap* map, Unk_Vec4* out, const Unk_NavMapJob* job);
bool sub_08ade50(const NavMap* map, Unk_Vec4* out, const Unk_NavMapJob* job);
bool sub_08ae920(const NavMap* map, const Unk_Vec4& pos, const Unk_NavMeshHandle* handle);
void sub_08ae970(NavMap* map, Unk_NavMapJob* job);
void sub_08ae9d0(NavMap* map, const Unk_NavMapJob* job, NavMapDetail::Route* route, uint16_t* cells, const Unk_Vec4& start, const Unk_Vec4& end, unsigned count);
void sub_08b1220(NavMap* map, const Unk_NavMapJob* job);
bool sub_08b2150(NavMap* map, Unk_NavMapJob* job);
