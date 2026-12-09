// t1ps4/src/game/ai/reaction/death-hint-mgr.cpp (TU 262, 0x2356b0..0x235f3e, 12 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// A registry of up to kMaxPtrs (0x80) game objects kept as process handles {record, id},
// with a global instance g_1586be8.  Queries resolve each handle and use the object's
// world locator (BoundFrame at +0xd0) and a radius (float at +0x140):
//   sub_0235960  the object whose segment (centre +- radius along its local X axis) passes
//                closest to a point (within 1e9 squared);
//   sub_0235bb0  the handles of objects within a radius of a point.
//
// Names with image evidence: InternalUnregister, kMaxPtrs, the expressions 'ptr',
// 'foundAtIndex < kMaxPtrs', 'foundAtIndex >= 0' (assert text).  The class keeps a
// placeholder tag.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/process-handle.h"
#include "unk/game-object.h"
#include "unk/simd-vec.h"

#define DEATH_HINT_MGR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/reaction/death-hint-mgr.cpp"

// Default-constructed handle: {NULL, 0}.
struct Unk_DeathHintPtr
{
    Unk_DeathHintPtr() : m_pRec(NULL), m_id(0) {}

    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32                   m_id;     // +0x08
    U32                   pad_0c;
};

struct Unk_DeathHintMgr
{
    enum { kMaxPtrs = 0x80 };

    Unk_DeathHintMgr();
    void InternalRegister(NdLocatableObject* ptr);
    void InternalUnregister(NdLocatableObject* ptr);
    NdLocatableObject* FindClosest(const Unk_Vec4& pos);
    I32  IndexOf(NdLocatableObject* ptr);
    void DebugDraw();

    U32              m_numPtrs;           // +0x000
    U32              pad_004;
    Unk_DeathHintPtr m_ptrs[kMaxPtrs];    // +0x008
};

Unk_DeathHintMgr g_1586be8;

static inline NdLocatableObject* Unk_Resolve(const Unk_DeathHintPtr& h)
{
    return (NdLocatableObject*)Unk_ProcessFromHandle(h.m_pRec, h.m_id);
}

// Radius of a registered object (+0x140) [V].
static inline float Unk_HintRadius(const NdLocatableObject* p)
{
    return *(const float*)((const U8*)p + 0x140);
}

// @func 0x002356b0
Unk_DeathHintMgr::Unk_DeathHintMgr()
{
    m_numPtrs = 0;
}

// @func 0x002356e0
// INFERRED: register with the global manager.
void sub_02356e0(NdLocatableObject* ptr)
{
    g_1586be8.InternalRegister(ptr);
}

// @func 0x00235720
// UNRESOLVED: no capacity check in the image.
void Unk_DeathHintMgr::InternalRegister(NdLocatableObject* ptr)
{
    Unk_DeathHintPtr& h = m_ptrs[m_numPtrs++];
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (ptr) {
        pRec = ptr->m_pHandle;
        id = ptr->field_8c;
    }
    h.m_pRec = pRec;
    h.m_id = id;
}

// @func 0x00235750
void sub_0235750(NdLocatableObject* ptr)
{
    g_1586be8.InternalUnregister(ptr);
}

// @func 0x00235770
// Name: InternalUnregister [string-evidence: assert function name].  Swap-remove.
void Unk_DeathHintMgr::InternalUnregister(NdLocatableObject* ptr)
{
    RECON_ASSERT(ptr, "ptr", DEATH_HINT_MGR_FILE, "InternalUnregister", 0x52);
    I32 foundAtIndex = -1;
    for (U32 i = 0; i < m_numPtrs; i++) {
        if (Unk_Resolve(m_ptrs[i]) == ptr) {
            foundAtIndex = (I32)i;
            break;
        }
    }
    if (foundAtIndex >= 0 && foundAtIndex < kMaxPtrs) {
        m_ptrs[foundAtIndex] = m_ptrs[m_numPtrs - 1];
        m_numPtrs--;
        return;
    }
    RECON_ASSERT(foundAtIndex < kMaxPtrs, "foundAtIndex < kMaxPtrs", DEATH_HINT_MGR_FILE, "InternalUnregister", 0x54);
    RECON_ASSERT(foundAtIndex >= 0, "foundAtIndex >= 0", DEATH_HINT_MGR_FILE, "InternalUnregister", 0x55);
}

// @func 0x00235940
// INFERRED: closest registered object to a point (global manager).
NdLocatableObject* sub_0235940(const Unk_Vec4& pos)
{
    return g_1586be8.FindClosest(pos);
}

// @func 0x00235960
// INFERRED: the object whose segment (world position +- radius * local X axis) passes
// closest to `pos`.
NdLocatableObject* Unk_DeathHintMgr::FindClosest(const Unk_Vec4& pos)
{
    NdLocatableObject* pBest = NULL;
    __m128 bestDistSq = _mm_set1_ps(1.0e9f);
    for (U32 i = 0; i < m_numPtrs; i++) {
        NdLocatableObject* p = Unk_Resolve(m_ptrs[i]);
        if (!p)
            continue;
        const __m128 radius = _mm_set1_ps(Unk_HintRadius(p));
        const Locator loc = p->m_boundFrame.GetLocatorWs();
        const __m128 q = loc.m_rot.m;
        const __m128 qx = UnkV_Splat0(q), qy = UnkV_Splat1(q), qz = UnkV_Splat2(q), qw = UnkV_Splat3(q);
        const __m128 qq = _mm_mul_ps(q, q);
        // Local X axis: (1 - 2(y^2 + z^2), 2(xy + wz), 2(xz - wy)).
        const __m128 a0 = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(qq), UnkV_Splat2(qq)));
        const __m128 a1 = _mm_add_ps(_mm_mul_ps(qx, qy), _mm_mul_ps(qw, qz));
        const __m128 a2 = _mm_sub_ps(_mm_mul_ps(qx, qz), _mm_mul_ps(qw, qy));
        __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a0, a2), a1);
        axis = _mm_add_ps(_mm_add_ps(axis, axis), _mm_set_ss(1.0f));
        const __m128 ext = _mm_mul_ps(axis, radius);
        const __m128 a = _mm_add_ps(loc.m_pos.m, ext);
        const __m128 d = _mm_sub_ps(_mm_sub_ps(loc.m_pos.m, ext), a);
        const __m128 t = _mm_max_ps(_mm_min_ps(_mm_mul_ps(UnkV_RecipNR(_mm_max_ps(UnkV_Dot4(d, d), _mm_set1_ps(1.17549435e-38f))),
                                                          UnkV_Dot4(d, _mm_sub_ps(pos.m, a))),
                                               _mm_set1_ps(1.0f)),
                                    _mm_setzero_ps());
        const __m128 v = _mm_sub_ps(_mm_add_ps(a, _mm_mul_ps(t, d)), pos.m);
        const __m128 distSq = UnkV_Dot4(v, v);
        if (UnkV_AllTrue(_mm_cmplt_ps(distSq, bestDistSq))) {
            bestDistSq = distSq;
            pBest = p;
        }
    }
    return pBest;
}

// @func 0x00235bb0
// INFERRED: collect the handles of registered objects within `radius` (splatted) of `pos`;
// returns the count (at most maxOut).
U32 sub_0235bb0(const Unk_Vec4& pos, const Unk_Vec4& radius, Unk_DeathHintPtr* pOut, U32 maxOut)
{
    U32 count = 0;
    if (!pOut)
        return 0;
    const __m128 radiusSq = _mm_mul_ps(radius.m, radius.m);
    for (U32 i = 0; i < g_1586be8.m_numPtrs; i++) {
        NdLocatableObject* p = Unk_Resolve(g_1586be8.m_ptrs[i]);
        if (!p)
            continue;
        const Locator loc = p->m_boundFrame.GetLocatorWs();
        const __m128 v = _mm_sub_ps(pos.m, loc.m_pos.m);
        if (UnkV_AllTrue(_mm_cmplt_ps(radiusSq, UnkV_Dot4(v, v))))
            continue;
        if (count >= maxOut)
            break;
        Unk_DeathHintPtr& h = pOut[count++];
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    return count;
}

// @func 0x00235d20
// INFERRED: empty (compiled-out) entry point.
void sub_0235d20()
{
}

// @func 0x00235d30
// INFERRED: index of `ptr`, -1 when not registered.
I32 Unk_DeathHintMgr::IndexOf(NdLocatableObject* ptr)
{
    for (U32 i = 0; i < m_numPtrs; i++) {
        if (Unk_Resolve(m_ptrs[i]) == ptr)
            return (I32)i;
    }
    return -1;
}

// @func 0x00235e20
// INFERRED: debug draw with the drawing compiled out (only the locator queries remain).
void Unk_DeathHintMgr::DebugDraw()
{
    for (U32 i = 0; i < m_numPtrs; i++) {
        NdLocatableObject* p = Unk_Resolve(m_ptrs[i]);
        if (p)
            (void)p->m_boundFrame.GetLocatorWs();
    }
}

// @func 0x00235f00 sym=_GLOBAL__sub_I_death_hint_mgr.cpp
// (static initialiser: constructs g_1586be8)
