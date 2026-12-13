// Navigation helpers (TUs 905, 907, 885, 909). Inferred local types and offsets.
#pragma once
#include "unk/nav.h"
#include "unk/gamelib-script.h"
#include "unk/feature.h"
#include "unk/ndphys.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include <math.h>

namespace NavPackDetail {
template<class T> inline T& at(void* p, ptrdiff_t off)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + off);
}
template<class T> inline const T& at(const void* p, ptrdiff_t off)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(p) + off);
}
inline void* part(void* p, ptrdiff_t off) { return static_cast<U8*>(p) + off; }
inline __m128 mul(__m128 v, float t) { return _mm_mul_ps(v,_mm_set1_ps(t)); }
inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
inline float length(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v))); }
inline __m128 forward(__m128 q) { return UnkQ_Rotate(q,_mm_setr_ps(0,0,1,0)); }
inline __m128 right(__m128 q) { return UnkQ_Rotate(q,_mm_setr_ps(1,0,0,0)); }
inline __m128 up(__m128 q) { return UnkQ_Rotate(q,_mm_setr_ps(0,1,0,0)); }
inline __m128 neg(__m128 v) { return _mm_sub_ps(_mm_setzero_ps(),v); }
inline I32 frame(const Process* p) { return at<I32>(at<void*>(p,0xb0),0x10); }
} // namespace NavPackDetail
void* operator new(size_t, void*);

Unk_Vec4 sub_0898fa0(const Unk_CoverActionPack*);
Unk_Vec4 sub_0898fe0(const Unk_CoverActionPack*);
void sub_08a4560(Unk_CoverActionPack* pack);
void sub_08a68f0(Unk_CoverPlanes* planes, const void* def, U32 kind);

#include "unk/ndlib-util.h"
void sub_0799390(Level*, Unk_FindNavMeshParams*);
bool sub_08a4a10(Unk_CoverActionPack* pack, Level* level);
bool sub_08a5b30(Unk_CoverActionPack* pack, Level* level);

#include <stdio.h>
#include "unk/msg.h"
struct Unk_Corner;
Process* sub_0a76fa0(const Unk_Vec4*, void*, const char*, float);
namespace NavPackDetail {
inline __m128 yawDirection(float radians)
{
    auto q = _mm_setr_ps(0,sinf(radians*0.5f),0,cosf(radians*0.5f));
    return forward(_mm_mul_ps(q,UnkV_RsqrtNR(UnkV_Dot4(q,q))));
}
inline __m128 xyz(const Unk_Vec3& v)
{
    auto* a = reinterpret_cast<const float*>(&v);
    return _mm_setr_ps(a[0],a[1],a[2],a[1]);
}
struct CoverLimits { Unk_Vec4 plane[6]; };
} // namespace NavPackDetail

extern float g_152089c, g_15208a0;
Unk_Vec4 sub_0898c70(const Unk_CoverActionPack*);
Unk_Vec4 sub_00e2590(const Unk_FeatureCoverRef*);
namespace NavPackDetail {
inline __m128 unit(__m128 v, __m128 fallback = _mm_setzero_ps())
{
    auto sq = UnkV_Dot3(v,v);
    return _mm_blendv_ps(fallback,_mm_mul_ps(v,UnkV_RsqrtNR(sq)),_mm_cmplt_ps(_mm_set1_ps(1.e-30f),sq));
}
inline __m128 normal(__m128 a, __m128 b)
{
    return unit(_mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),_mm_mul_ps(b,_mm_permute_ps(a,9))),9));
}
struct CoverHull {
    Unk_Vec4 origin;
    Unk_Vec4 plane[4];

    explicit CoverHull(Unk_CoverActionPack* pack)
    {
        auto q = pack->m_frame.GetLocatorWs().m_rot.m;
        auto y = up(q), z = forward(q);
        origin = sub_0898c70(pack);
        auto height = mul(y,pack->field_c0);
        auto dir = [&](const __m128 v) { return unit(_mm_sub_ps(v,origin.m),z); };
        auto a = dir(pack->field_e0.m), b = dir(pack->field_f0.m);
        auto c = dir(_mm_sub_ps(pack->field_e0.m,height));
        auto d = dir(_mm_sub_ps(pack->field_f0.m,height));
        plane[0].m = normal(a,b);
        plane[1].m = normal(d,c);
        plane[2].m = normal(c,a);
        plane[3].m = normal(b,d);
    }
};
template<class T> inline Unk_FeatureList<T> tempList()
{
    return {0,1024,static_cast<T*>(::operator new[](1024*sizeof(T)))};
}
struct alignas(16) CoverHit : Unk_FeatureCoverRef {};
using Covers = Unk_FeatureList<CoverHit>;
using Edges = Unk_FeatureList<const Unk_FeatureEdge*>;
using Edge = Unk_FeatureEdgeRef;
struct EdgeHit { Edge edge; Unk_Vec4 pos; };
static_assert(sizeof(EdgeHit) == 0x30,"edge hit stride");
static_assert(sizeof(CoverHit) == 0x30,"cover hit stride");
inline U16 coverId(const Unk_FeatureCoverRef& hit) { return at<U16>(hit.m_pCover,0x26); }
inline Unk_Vec4 endpoint(const Unk_FeatureCoverRef& hit, bool last)
{
    auto* body = hit.m_hBody.ToBody();
    auto v = xyz(last ? hit.m_pCover->m_vert1 : hit.m_pCover->m_vert0);
    if (!body) return v;
    auto loc = sub_06e2ec0(hit.m_hBody.ToBody());
    return _mm_add_ps(loc.m_pos.m,UnkQ_Rotate(loc.m_rot.m,v));
}
} // namespace NavPackDetail
void sub_06e3350(const Unk_FeatureList<const Unk_FeatureCover*>*, const RigidBody*,
                 NavPackDetail::Covers*, const Unk_Vec4*, bool*);
void sub_06e3050(const NavPackDetail::Edges*, const RigidBody*, Unk_FeatureList<NavPackDetail::EdgeHit>*,
                 const Unk_Vec4*, bool*);
namespace NavPackDetail {
inline Covers collectCover(Level* level, const Unk_Vec4& pos, float radius, bool reset)
{
    auto list = tempList<const Unk_FeatureCover*>();
    auto hits = tempList<CoverHit>();
    bool flag = false;
    int count = at<int>(level,0x2c8);
    for (int i = 0; i < count; ++i) {
        auto* db = at<Unk_FeatureDb*>(level,0x2d0 + i*8);
        if (!db) continue;
        if (reset) list.m_size = 0;
        Unk_FeatureCapsule query{_mm_blend_ps(pos.m,_mm_set1_ps(radius),8),_mm_setzero_ps()};
        Locator identity(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        sub_06ea0a0(db,&list,&query,&identity);
        Unk_Vec4 origin(_mm_setzero_ps());
        sub_06e3350(&list,nullptr,&hits,&origin,&flag);
    }
    return hits;
}
} // namespace NavPackDetail

#include "unk/memory.h"
#include "unk/game-object.h"
#include <float.h>
#include <string.h>
extern U8 g_167af58[];
extern U8 g_1693b80[];
namespace NavPackDetail {
struct Request {
    Unk_ProcessHandleRec* rec;
    U32 id, extra;
    float priority;
    bool valid() const {
        return rec && id && rec->m_pProcess && rec->m_pProcess->field_8c == id;
    }
    void assign(Process* p, float score) {
        rec = p ? p->m_pHandle : nullptr;
        id = p ? p->field_8c : 0;
        priority = score;
    }
};
static_assert(sizeof(Request) == 24,"queue stride");
struct RequestQueues {
    int64_t lock;
    U64 pad, state, reserved;
    Request normal[16], urgent[16];
    U64 tick;
    Request* selected() {
        return (!(tick & 3) || !urgent->valid()) && normal->valid() ? normal : urgent;
    }
};
struct QueueGuard {
    RequestQueues* q;
    explicit QueueGuard(void* ptr) : q(static_cast<RequestQueues*>(ptr)) { Unk_SpinLockAcquire(&q->lock); }
    ~QueueGuard() { Unk_SpinLockRelease(&q->lock); }
};
// Median-of-three partition. Preserve the observed tie order and the
// insertion pass's lower bound (the beginning of the entire array).
inline void rankRequests(Request* a, int n) {
    ScopedTempAllocator temp("",0,"");
    auto* stack = static_cast<int*>(::operator new[](sizeof(Request)*n));
    int top = 0, lo = 0, hi = n-1;
    auto swap = [](Request& x, Request& y) { Request tmp=x; x=y; y=tmp; };
    for (;;) {
        if (hi-lo < 7) {
            for (int i=lo+1; i<=hi; ++i) {
                Request x = a[i];
                int j = i;
                while (j>0 && x.priority > a[j-1].priority) {
                    a[j] = a[j-1];
                    --j;
                }
                a[j] = x;
            }
            if (!top) break;
            hi = stack[top--];
            lo = stack[top--];
            continue;
        }
        swap(a[(lo+hi)/2],a[lo+1]);
        if (a[hi].priority > a[lo].priority) swap(a[lo],a[hi]);
        if (a[hi].priority > a[lo+1].priority) swap(a[lo+1],a[hi]);
        if (a[lo+1].priority > a[lo].priority) swap(a[lo],a[lo+1]);
        Request pivot = a[lo+1];
        int i=lo+1, j=hi;
        for (;;) {
            do { ++i; } while (i<j && a[i].priority > pivot.priority);
            do { --j; } while (i<=j && pivot.priority > a[j].priority);
            if (i>=j) break;
            swap(a[i],a[j]);
        }
        a[lo+1] = a[j];
        a[j] = pivot;
        if (hi-i+1 >= j-lo) {
            stack[++top]=i;
            stack[++top]=hi;
            hi=j-1;
        } else {
            stack[++top]=lo;
            stack[++top]=j-1;
            lo=i;
        }
    }
}
}

#include "unk/player-nav-records.h"
struct Unk_NavBlocker;
class NavBlockerMgr;
struct Unk_PathNodeOwner;
void sub_0883d70(Unk_PathNodeOwner*, bool);
void sub_0887c50_remove(NavBlockerMgr*, void*, Unk_NavBlocker*)
    __asm__("_ZN13NavBlockerMgr11sub_0887c50EPvP14Unk_NavBlocker");
Unk_NavBlocker* allocateNavBlocker(NavBlockerMgr*, Process*, int, void*)
    __asm__("_ZN13NavBlockerMgr8AllocateEP7ProcessiPv");
extern Unk_TypeRecord g_167b378;
class ProcessNavBlocker : public NdLocatableObject
{
public:
    ProcessNavBlocker();
    ~ProcessNavBlocker() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    U32 vf_80() override;
    void ProcessUpdate() override;
    void vf_1c0(U64,U64,U64) override;
    void refresh();
    U8 mode; // +13c
    Unk_NavMeshHandle mesh;
    Unk_NavId poly;
    float width, depth;
    Unk_NavQuad906* blocker;
};
static_assert(sizeof(ProcessNavBlocker)==0x160,"nav blocker process");
namespace NavPackDetail {
inline NavBlockerMgr* blockers() { return reinterpret_cast<NavBlockerMgr*>(&g_167b450); }
inline U16 packedCoord(float v) {
    U32 bits;
    memcpy(&bits,&v,4);
    U32 exp = (bits>>23)&255;
    U16 magnitude = exp<=112 ? 0 : exp>142 ? 0x7c00 : ((bits>>13)&0x7fff)+0x4000;
    return ((bits>>16)&0x8000) | (magnitude&0x7fff);
}
template<class T> inline T spawnValue(Unk_ProcessSpawnInfo* info,int slot,U32 key,T def) {
    using Fn = T(*)(Unk_ProcessSpawnInfo*,U32,const T*);
    return at<Fn*>(info,0)[slot](info,key,&def);
}
inline Locator relativeLocator(const Locator& parent,const Locator& world) {
    return Locator(UnkQ_InvRotate(parent.m_rot.m,_mm_sub_ps(world.m_pos.m,parent.m_pos.m)),
                   UnkQ_Mul(UnkQ_Conj(parent.m_rot.m),world.m_rot.m));
}
}
void* sub_0884e10(void*, void* buffer);
void sub_0884e80();
void sub_08a2db0(NavPackDetail::CoverLimits* out, const float* angles);
void sub_08a3590(Unk_CoverActionPack* pack);
Unk_Vec4 sub_08a35a0(const Unk_CoverActionPack* pack);
U32 sub_08a35c0(const Unk_CoverActionPack* pack, Unk_Vec4* out, U32 capacity);
Unk_NavPoly* sub_08a3650(const Unk_ActionPack* pack, const Unk_ApRegisterParams& params, Unk_Vec4* pos, Unk_NavMesh** mesh, Unk_NavPoly** poly);
bool sub_08a3940(Unk_CoverActionPack* pack, const Unk_ApRegisterParams& params);
void sub_08a3bb0(Unk_CoverActionPack* pack, Unk_NavPoly* poly);
void sub_08a3fa0(Unk_CoverActionPack* pack, Level* level);
void sub_08a41c0(Unk_CoverActionPack* pack);
bool sub_08a41f0(Unk_Vec4* a, Unk_Vec4* b, const Unk_Vec4* point);
bool sub_08a42a0(Level* level, U32 skipId, const Unk_Vec4* pos, const Unk_Vec4* dir, Unk_FeatureCoverRef* out);
void sub_08a4530(Unk_CoverActionPack* pack, const Unk_Vec4& a, const Unk_Vec4& b);
void* sub_08a68e0(Unk_CoverActionPack* pack, U32 index);
void sub_08a6f10(const Unk_CoverActionPack* pack, Unk_CoverPlanes* planes, const void* def);
Unk_Vec4 sub_08a6f30(const Unk_CoverActionPack* pack);
bool sub_08a6fa0(Unk_CoverActionPack* pack, const NavPackDetail::CoverLimits* limits, const Unk_Vec4* point);
void sub_08a7240(Unk_CoverActionPack* pack, float value);
void sub_08a7270(void*);
void sub_08a7280(void*);
void sub_08a7290(void*);
void sub_08a72a0(void*);
void sub_08a72b0(Unk_CoverActionPack* pack, const U32* delta);
Unk_Vec4 sub_08a72d0(const Unk_CoverActionPack* pack);
Unk_Vec4 sub_08a7490(const Unk_CoverActionPack* pack);
Unk_Vec4 sub_08a7610(const Unk_CoverActionPack* pack);
Unk_Vec4 sub_08a77d0(const Unk_CoverActionPack* pack);
bool sub_08a7890(const Locator* loc, const Unk_FeatureCorner* corner, Unk_CoverApInfo* info, Locator* out);
Unk_ActionPack* sub_08a7b30(Level* level, const Unk_Corner* src, void* memory);
U32 sub_08a8000(Unk_CoverActionPack* pack, Unk_CoverActionPack** out, U32 count, float radius);
Unk_Vec4 sub_08a81b0(Unk_CoverActionPack* pack, const Unk_Vec4* point);
bool sub_08a8740(Unk_CoverActionPack* pack, Unk_Vec4* a, Unk_Vec4* b);
bool sub_08a8880(const Unk_CoverActionPack* pack, Unk_Vec4* a, Unk_Vec4* b);
bool sub_08a88f0(Unk_CoverActionPack* pack, Process* p);
Process* sub_08a8a80(Unk_ActionPack* base);
bool sub_08a8b20(Unk_CoverActionPack* pack, Process* p);
void sub_08a8b70(Unk_CoverActionPack* pack);
void sub_08a8b80(Unk_CoverActionPack* pack);
Unk_Vec4 sub_08a8ba0(const Unk_CoverActionPack* pack);
void sub_08a8e60(void* self);
void sub_08a8e90(void* self);
void sub_08a8ea0(void* self);
void sub_08a9060(void* self, NavPackDetail::Request* list);
bool sub_08a90a0(void* self, const NavPackDetail::Request* list);
void sub_08a90d0(void* self);
void sub_08a9e40(void* self, Character* character);
void sub_08aa210(void* self, NavPackDetail::Request* list, Character* character);
float sub_08aa350(void* self, Character* character);
bool sub_08aa4d0(void* self, Character* character);
void sub_08aa5d0(void* self);
bool sub_08aa5e0(void* self, NavPackDetail::Request* list, Character* character);
int sub_08aa6a0(const NavPackDetail::Request* a, const NavPackDetail::Request* b);
void sub_08aa6d0();
