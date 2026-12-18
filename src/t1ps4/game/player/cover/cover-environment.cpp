// t1ps4/src/game/player/cover/cover-environment.cpp (TU 600, 0x606aa0..0x608f23, 20 functions).
// Path: assert file string
// 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover/cover-environment.cpp'
// (GatherLinkedCovers, 0x607c60).
// Reconstruction by o55-gply-2 (partial).
//
// What it is (from the reconstructed part): handle checks on a player-snapshot process
// (sub_0608640: snapshot of the player-snapshot type, its flag +0x1ac and id +0x104 against the
// other object's slot 0x270 through t1-player-strafe-state.cpp's sub_04ff5c0), the relocation of
// an owner's three pointers at +0xa28/+0xa38/+0xa48, and a 16-pointer list with inline storage
// ('linkedCovers' [N assert in GatherLinkedCovers]).  Declarations: unk/game-cover.h.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // Process, ProcessSnapshot, Unk_ProcessHandleRec, sub_0a73a90
#include "unk/game-object.h"   // NdGameObject::vf_270
#include "unk/game-net.h"      // sub_04d6c80
#include "unk/game-player.h"   // sub_04ff5c0
#include "unk/game-cover.h"

template <class T>
static inline void Unk_RelocPtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// @func 0x00606d60
// No callers.
void sub_0606d60(Unk_CoverEnvOwner* self, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocPtr(self->field_a28, delta, lo, hi);
    Unk_RelocPtr(self->field_a38, delta, lo, hi);
    Unk_RelocPtr(self->field_a48, delta, lo, hi);
}

// @func 0x006078a0
void sub_06078a0()
{
}

// @func 0x006078b0
// No callers.
void sub_06078b0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* p)
{
    sub_0606ff0(self, h, p);
    sub_0606dd0(self, h, p);
}

// @func 0x006078f0
// The handle and pointer checks of sub_0608640 are repeated (inlined) before the call,
// together with the requirement pC +0xc4 >= 2 (signed).
bool sub_06078f0(Unk_ProcessHandle h, NdGameObject* pObj, const void* pC)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL || pC == NULL || pObj == NULL || p->field_8c != h.m_id)
        return false;
    if (*(const int32_t*)((const uint8_t*)pC + 0xc4) < 2)
        return false;
    return sub_0608640(h, pObj);
}

// @func 0x00608010
// No callers.  The qword store of 0 covering size and capacity precedes the capacity store.
void Unk_CoverPtrList16::sub_0608010()
{
    // Q14: Clear the two list counters together for a single store.
    __builtin_memset(&m_list, 0, sizeof(m_list.m_size) + sizeof(m_list.m_allocSize));
    m_list.m_allocSize = 0x10;
    m_list.m_pData = m_buffer;
}

// @func 0x00608290
// No callers.
void Unk_CoverPtrList16::sub_0608290(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocPtr(m_list.m_pData, delta, lo, hi);
}

// @func 0x00608640
// True when the handle resolves (no access hooks) to a process whose snapshot (+0x80) is valid,
// of the player-snapshot type (bit sub_04d6c80()+0x14 of the type record's mask at +0x20), with
// byte +0x1ac set and a non-zero id at +0x104, pObj->vf_270() is non-zero and
// sub_04ff5c0(id, that value) is non-zero.
bool sub_0608640(Unk_ProcessHandle h, NdGameObject* pObj)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL)
        return false;
    if (p->field_8c != h.m_id)
        return false;
    if (p->field_80 == NULL || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return false;
    const U64 index = *(const U32*)((const U8*)sub_04d6c80() + 0x14);
    const ProcessSnapshot* pSnap = (const ProcessSnapshot*)p->field_80;
    if (pSnap == NULL ||
        !(((const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63))))
        return false;
    if (*((const U8*)pSnap + 0x1ac) == 0)
        return false;
    U32 id = *(const U32*)((const U8*)pSnap + 0x104);
    if (id == 0)
        return false;
    U32 other = pObj->vf_270();
    if (other == 0)
        return false;
    return sub_04ff5c0(id, other) != 0;
}

// Additional reconstruction by player8.
#include "unk/player-tu0600-more.h"
#include "unk/player-nav-packs.h"
#include "unk/player-nav-character.h"
#include "unk/game-ai.h"
#include <float.h>
using namespace CoverEnvDetail;
using namespace NavPackDetail;
Character* GetPlayer(I32 index);
Unk_ProcessHandle sub_00d3210(Unk_NpcManager*, Unk_ProcessHandle, float);
BoundFrame sub_0197870(void* controller);

// Same declaration as cover-ap-tracker.cpp.
class Unk_CoverApNearCollector : public Unk_CoverApCollector
{
public:
    Unk_CoverApNearCollector(Unk_CoverList<Unk_CoverApRef>* pList, const Unk_Vec4& pos)
        : Unk_CoverApCollector(pList), m_pos(pos) {}

    virtual bool  vf_00(const Unk_CoverApProbeHit* pHit);   // 0x43d8f0
    virtual float vf_08();                                  // 0x43d970

    Unk_Vec4 m_pos;   // +0x10 [V]
};

static float wrapDegrees(float a)
{
    a = fmodf(a,360.f);
    return a < -180.f ? a+360.f : a > 180.f ? a-360.f : a;
}

// @func 0x000606aa0
void sub_0606aa0(Unk_CoverEnvOwner* c)
{
    Data& d = data(c);
    for (auto& job : d.jobs) {
        sub_0935bc0(job.get());
        job.active = false;
    }
    for (auto& r : d.main) { r.field_40 = nullptr; r.field_48 = 0; }
    for (auto& r : d.near) { r.field_40 = nullptr; r.field_48 = 0; }
    for (auto& r : d.npc) { r.field_40 = nullptr; r.field_48 = 0; }
    d.covers = {0, 16, d.main};
    d.close = {0, 4, d.near};
    d.actors = {0, 4, d.npc};
    d.valid = false;
}

// @func 0x000606dd0
void sub_0606dd0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* direction)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return;
    Process* p = h.m_pRec->m_pProcess;
    if (p == NULL)
        return;
    if (p->field_8c != h.m_id)
        return;
    if (p->field_80 == NULL || !sub_0a73a90((const ProcessSnapshot*)p->field_80))
        return;
    const U64 index = *(const U32*)((const U8*)sub_04d6c80() + 0x14);
    const ProcessSnapshot* pSnap = (const ProcessSnapshot*)p->field_80;
    if (pSnap == NULL ||
        !(((const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63))))
        return;

    Data& d = data(self);
    auto* snap = (NdGameObjectSnapshot*)pSnap;
    float scale = at<float>(snap,0x1a4);
    snap->m_boundFrame.GetLocatorWs();
    Locator loc(d.pos.m, _mm_setr_ps(0,0,0,1));
    d.pos = snap->m_boundFrame.GetLocatorWs().m_pos;
    sub_043a600(d.jobs[0].get(), &loc, 6.28318548f);
    if (direction && d.valid) {
        for (int i=1; i<=2; ++i) {
            Vec& end = i==1 ? d.left : d.right;
            loc.m_pos.m = _mm_add_ps(d.origin.m, mul(_mm_sub_ps(end.m,d.origin.m),.9f));
            loc.m_pos.m[1] += .9f * scale;
            sub_043a600(d.jobs[i].get(), &loc, 6.28318548f);
        }
    }
}

// @func 0x000606ff0
void sub_0606ff0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* p)
{
    Data& d = data(self);
    sub_0607160(self,d.jobs[0].get(),h.m_id,static_cast<Vec*>(p));
    sub_06072d0(self,d.jobs[1].get());
    sub_06072d0(self,d.jobs[2].get());
    sub_0607370(self,&d.covers);
    sub_0607530(self,h);
}

// @func 0x000607160
void sub_0607160(Unk_CoverEnvOwner* c, Unk_CastJob* job, U32 unused, const Unk_Vec4* dir)
{
    if (!sub_0935fa0(job)) return;
    Data& d = data(c);
    d.close.m_size = 0;
    Collector all(&d.covers,d.pos,dir ? *dir : Vec(_mm_setzero_ps()));
    Unk_CoverApNearCollector near(&d.close,GetPlayer(0)->m_boundFrame.GetLocatorWs().m_pos);
    Unk_CoverApCollector* ptrs[] = {&all,&near};
    Unk_CoverList<Unk_CoverApCollector*> list = {2,2,ptrs};
    // The tracker routine only uses the ray job at its start.
    reinterpret_cast<Unk_CoverApTracker*>(job)->sub_043a8a0(&list,.6f);
    if (dir) {
        d.origin = all.origin;
        d.left = all.left;
        d.right = all.right;
    }
    d.valid = dir != nullptr;
}

// @func 0x0006072d0
void sub_06072d0(Unk_CoverEnvOwner* c, Unk_CastJob* job)
{
    if (!sub_0935fa0(job)) return;
    Data& d = data(c);
    Collector all(&d.covers,d.pos,Vec(_mm_setzero_ps()));
    Unk_CoverApCollector* ptr = &all;
    Unk_CoverList<Unk_CoverApCollector*> list = {1,1,&ptr};
    reinterpret_cast<Unk_CoverApTracker*>(job)->sub_043a8a0(&list,.6f);
}

// @func 0x000607370
void sub_0607370(Unk_CoverEnvOwner* c, CoverEnvDetail::List* list)
{
    for (U32 i=0; i<list->m_size; ++i) {
        Ref& a = list->m_pData[i];
        for (U32 j=i+1; j<list->m_size;) {
            Ref& b = list->m_pData[j];
            if (sub_043bc60(&a,&b,false,.996f,-1.f)) {
                a = sub_043d560(&a,&b,&data(c).pos,false,.996f,-1.f);
                b = list->m_pData[--list->m_size];
            } else ++j;
        }
    }
}

// @func 0x000607530
void sub_0607530(Unk_CoverEnvOwner* c, Unk_ProcessHandle h)
{
    List& actors = data(c).actors;
    actors.m_size = 0;
    Unk_ProcessHandle npc;
    {
        Unk_NpcManagerAccess access;
        npc = sub_00d3210(access.m_pMgr,h,5.f);
    }
    auto* actor = static_cast<Character*>(Unk_ProcessFromHandle(npc.m_pRec,npc.m_id));
    if (!actor) return;
    auto* nav = reinterpret_cast<Unk_NavCharacter*>(actor);
    auto* pack = sub_00c81c0(sub_0868840(nav));
    if (!pack || (pack!=at<const Unk_ActionPack* (*)(Character*)>(at<void*>(actor,0),0x850)(actor) && (!sub_086b7d0(nav) || !(sub_086b870(nav)<2.f)))) return;
    if (!sub_06078f0(h,actor,pack)) return;
    Vec a,b;
    sub_08a8880(pack,&a,&b);
    Locator loc = actor->m_boundFrame.GetLocatorWs();
    a.m[1] = b.m[1] = loc.m_pos.m[1];
    BoundFrame ref = sub_0197870(at<void*>(at<void*>(at<void*>(actor,0x610),8),8));
    Vec normal(neg(sub_0898be0(pack).m));
    actors.PushBack(Ref(a,b,normal,ref.GetLocatorWs().m_pos,actor));
}

// @func 0x000607930
void sub_0607930(const CoverEnvDetail::List* covers, const Unk_Vec4& pos)
{
    ScopedTempAllocator temp("",0,"");
    Pointers out;
    out.Alloc(16);

    float distance = FLT_MAX;
    const Ref* seed = nullptr;
    for (U32 i=0; i<covers->m_size; ++i) {
        const Ref& ref = covers->m_pData[i];
        float d = length(_mm_sub_ps(ref.field_20.m,pos.m));
        if (d < distance) {
            distance = d;
            seed = &ref;
        }
    }
    if (!seed) return;
    Pointers reverse;
    reverse.Alloc(out.m_allocSize/2);
    out.PushBack(seed);
    reverse.PushBack(seed);
    bool loop = GatherLinkedCovers(&reverse,covers,0);
    // Both lists contain the seed in the original.
    for (U32 i=reverse.m_size; i>0; --i) out.PushBack(reverse.m_pData[i-1]);

    if (!loop) GatherLinkedCovers(&out,covers,1);
}

// @func 0x000607c60
bool GatherLinkedCovers(CoverEnvDetail::Pointers* linked, const CoverEnvDetail::List* covers, int direction)
{
    RECON_ASSERT(linked->m_size,"!linkedCovers.IsEmpty()",
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/cover/cover-environment.cpp",
        "GatherLinkedCovers",0x17f);
    while (linked->m_size != linked->m_allocSize) {
        auto* cur = static_cast<const Ref*>(linked->m_pData[linked->m_size-1]);
        const Vec& end = direction ? cur->field_10 : cur->field_00;
        const Ref* best = nullptr;
        float limit = .2f;
        for (U32 i=0; i<covers->m_size; ++i) {
            const Ref& r = covers->m_pData[i];
            if (&r == cur || dot(cur->field_30.m,r.field_30.m)<-.174f) continue;
            const Vec& start = direction ? r.field_00 : r.field_10;
            float diff = length(_mm_sub_ps(end.m,start.m));
            if (diff<limit) {
                best = &r;
                limit = diff;
            }
        }
        if (!best) break;
        for (U32 i=0; i<linked->m_size; ++i)
            if (linked->m_pData[i] == best) return true;
        linked->PushBack(best);
    }
    return false;
}

// @func 0x000608030
Unk_Vec4 sub_0608030(const CoverEnvDetail::Chain* chain, const Unk_Vec4& pos, float distance)
{
    Vec result = pos;
    U32 index = chain->index;
    const Pointers& list = chain->m_list;
    float remaining = fabsf(distance);
    while (index<list.m_size && remaining>.01f) {
        const Ref* r = static_cast<const Ref*>(list.m_pData[index]);
        __m128 segment = _mm_sub_ps(r->field_10.m,r->field_00.m);
        __m128 flat = _mm_blend_ps(segment,_mm_setzero_ps(),10);
        __m128 offset = _mm_blend_ps(_mm_sub_ps(result.m,r->field_00.m),_mm_setzero_ps(),10);
        __m128 d2 = UnkV_Dot3(flat,flat);
        float fraction = d2[0]<1.e-7f ? 1.f : dot(offset,flat)*UnkV_RecipNR(d2)[0];
        result.m = _mm_add_ps(r->field_00.m,mul(segment,fraction<0 ? 0 : fraction>1 ? 1 : fraction));
        const Vec& end = distance>=0 ? r->field_10 : r->field_00;
        __m128 delta = _mm_sub_ps(end.m,result.m);
        float len = length(delta);
        if (remaining<=len) {
            result.m = _mm_add_ps(result.m,mul(unit(delta,_mm_setr_ps(0,0,1,0)),remaining));
            break;
        }
        result = end;
        index += distance>=0 ? 1 : -1;
        if (chain->loop) index %= list.m_size;
        remaining -= len;
    }
    if (index<list.m_size) {
        auto* r = static_cast<const Ref*>(list.m_pData[index]);
        result.m = _mm_add_ps(result.m,mul(r->field_30.m,.45f));
    }
    return result;
}

// @func 0x0006082c0
void sub_06082c0(CoverEnvDetail::Chain* chain, const CoverEnvDetail::List* covers, const Unk_Vec4& pos)
{
    ScopedTempAllocator temp("",0,"");
    Pointers& out = chain->m_list;
    out.m_size = 0;

    float distance = FLT_MAX;
    const Ref* seed = nullptr;
    for (U32 i=0; i<covers->m_size; ++i) {
        const Ref& ref = covers->m_pData[i];
        float d = length(_mm_sub_ps(ref.field_20.m,pos.m));
        if (d < distance) {
            distance = d;
            seed = &ref;
        }
    }
    if (!seed) return;
    Pointers reverse;
    reverse.Alloc(out.m_allocSize/2);
    out.PushBack(seed);
    reverse.PushBack(seed);
    bool loop = GatherLinkedCovers(&reverse,covers,0);
    // Both lists contain the seed in the original.
    for (U32 i=reverse.m_size; i>0; --i) out.PushBack(reverse.m_pData[i-1]);

    chain->index = out.m_size-1;
    chain->loop = loop || GatherLinkedCovers(&out,covers,1);
}

// @func 0x000608720
void CoverEnvDetail::Collector::AddCover(const Unk_CoverApRef& cover)
{
    List& list = *m_coverList;
    for (U32 i=0; i<list.m_size; ++i)
        if (sub_043bc60(&cover,&list.m_pData[i],false,.996f,-1.f)) return;
    if (list.m_size == list.m_allocSize) {
        U32 farthest = 0;
        float distance = 0;
        for (U32 i=0; i<list.m_size; ++i) {
            float d = length(_mm_sub_ps(list.m_pData[i].field_20.m,pos.m));
            if (d>distance) {
                distance = d;
                farthest = i;
            }
        }
        list.m_pData[farthest] = list.m_pData[--list.m_size];
    }
    list.PushBack(cover);
}

// @func 0x0006089e0
void CoverEnvDetail::Collector::vf_18(const Unk_CoverList<Unk_CoverApProbeHit>* hits, const Unk_Vec4* pOrigin)
{
    if (!(dot(dir.m,dir.m)>0.f)) return;
    origin = *pOrigin;
    float yaw = wrapDegrees(atan2f(dir.m[0],dir.m[2])*57.29578f);
    float step = 6.28318548f/hits->m_size;
    auto endpoint = [&](float angle) -> Vec {
        angle = wrapDegrees(angle)*.017453292f;
        while (angle<0) angle += 6.28318548f;
        U32 i = U32(int((angle-step)/step));
        const auto& hit = hits->m_pData[i];
        if (hit.m_valid) return hit.m_point;
        float theta = wrapDegrees((step*i+step)*57.29578f)*.017453292f;
        return Vec(_mm_add_ps(origin.m,mul(_mm_setr_ps(sinf(theta),0,cosf(theta),0),3.f)));
    };
    left = endpoint(yaw+90.f);
    right = endpoint(yaw-90.f);
}
