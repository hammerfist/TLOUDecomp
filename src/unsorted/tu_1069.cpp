// TU 1069 (0x9b63d0..0x9b708c, 19 functions; 18 reconstructed).  Reconstruction by o55-ndanim-18.
//
// Path unknown: no source-path or assert string in the TU.  It sits between the path-less
// TU 1068 and the path-less TU 1070 (tu_1070.cpp, members of Unk_AnimStateInstanceTrack), before
// shared/src/ndlib/anim/anim-streaming.cpp (TU 1071); tu_modules.csv labels it ndlib/anim
// (neighbour interpolation, low).  It starts with the per-TU ndlib helper pair.
//
// Content: out-of-line members of Unk_AnimStateInstance (unk/anim-layer.h) that TU 1099 does
// not define: constructor (0x9b65b0) and init (0x9b6620, both called only by 0x9cc200),
// relocation, evaluation through the embedded snapshot (+0x90), lookups of the anim entry named
// by the snapshot's anim key (sub_09d7100, anim-table.cpp), a transition query and the per-id
// locators kept in m_68 / m_70 / m_78 / m_80.
//
// Left out: 0x9b6e50 (559 bytes, no callers): finds the two ids a and b in m_68, and from the
// m_78 / m_80 locators of a and the m_78 locator of b computes a locator with quaternion
// conjugate / rotate arithmetic (identity (0,0,0,1) when either id is missing).  The vector
// algebra was not reconstructed faithfully: UNRESOLVED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/anim-layer.h"
#include "unk/corelib-memory.h"   // operator new[](size_t, uint32_t align) = 0xc810b0

static_assert(sizeof(Unk_AnimStateInstance) == 0x190, "size (array stride in 0x9cdf30)");
static_assert(offsetof(Unk_AnimStateInstance, m_88) == 0x88, "layout");
static_assert(offsetof(Unk_AnimStateInstance, m_snapshot) == 0x90, "layout");
static_assert(offsetof(Unk_AnimStateInstance, m_138) == 0x138, "layout");
static_assert(offsetof(Unk_AnimStateInstance, m_178) == 0x178, "layout");
static_assert(offsetof(Unk_AnimStateInstance, m_184) == 0x184, "layout");
static_assert(sizeof(Unk_AnimStateDesc) == 0x30, "size (operator new(0x30))");
static_assert(offsetof(Unk_AnimStateDesc, m_1c) == 0x1c, "layout");
static_assert(offsetof(Unk_AnimStateSnapshot, m_flags) == 0x68, "layout");
static_assert(offsetof(Unk_AnimStateSnapshot, m_animKey) == 0x78, "layout");
static_assert(offsetof(Unk_AnimStateSnapshot, m_pHeap) == 0x90, "layout");
static_assert(sizeof(Unk_AnimInstanceTransitionContext) == 0x30, "size (stack slot in 0x9b6cd0)");

// Bit 33 of Unk_AnimStateSnapshot::m_flags (instance byte +0xfc bit 1): the snapshot's matrix
// (sub_09d00e0) applies to the id locators.  Meaning otherwise UNRESOLVED.  [V 0x9b6da2]
static const uint64_t kSnapshotFlag33 = 1ull << 33;

// In-range pointer relocation (char* compares, see src/AGENTS.md).  [V 0x9b68a0]
template <typename T>
static inline void RelocatePtr(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// @func 0x009b63d0 sym=_ZL11sub_09b63d0PcmPKcz
// @func 0x009b6490 sym=_ZL11sub_09b6490PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b63d0, sub_09b6490)

// @func 0x009b65b0 sym=_ZN21Unk_AnimStateInstanceC2Ev
Unk_AnimStateInstance::Unk_AnimStateInstance()
{
    Unk_AnimStateSnapshot* pSnap = GetSnapshot();
    m_60 = NULL;
    pSnap->m_70 = NULL;
    m_12c = 0;
    pSnap->m_pHeap = NULL;
    m_168 = NULL;
    m_130 = NULL;
    m_138 = NULL;
    m_174 = 0;
    m_178 = NULL;
    m_180 = 0;
    m_184 = 0;
}

// @func 0x009b6620
void Unk_AnimStateInstance::sub_09b6620(void* p60, void* pTable, Unk_AnimOverlay* pOverlay, void* p138,
                                        Unk_SnapshotNodeHeap* pHeap, const uint32_t* pIds, uint32_t numIds,
                                        const Unk_AnimStateDesc* pDesc, bool b)
{
    m_60 = p60;
    m_130 = pTable;
    m_138 = p138;
    m_178 = pOverlay;
    if (numIds) {
        m_68 = new (16u) uint32_t[numIds];
        m_70 = new (16u) Locator[numIds];
        m_78 = new (16u) Locator[numIds];
        m_80 = new (16u) Locator[numIds];
    } else {
        m_68 = NULL;
        m_70 = NULL;
        m_78 = NULL;
        m_80 = NULL;
    }
    m_88 = numIds;
    for (uint32_t i = 0; i < numIds; i++)
        m_68[i] = pIds[i];

    // The snapshot's 0x70-byte state record is cleared before its heap is set.  [V 0x9b67ad]
    Unk_AnimStateSnapshot* pSnap = GetSnapshot();
    memset(pSnap, 0, 0x70);
    pSnap->m_pHeap = pHeap;
    pSnap->sub_0a06020();

    m_168 = new Unk_AnimStateDesc(*pDesc);
    m_168->m_08 = new (16u) uint8_t[pDesc->m_1c];
    m_174_5 = b;
    if (b)
        m_168->m_10 = (const Unk_AnimStateDescSub*)new (16u) uint8_t[pDesc->m_20];
    sub_09e2b50();
}

// @func 0x009b6880
Unk_AnimValidBits Unk_AnimStateInstance::sub_09b6880(uint32_t arg)
{
    return GetSnapshot()->GetValidBitsFromAnimNodeTree(arg);
}

// @func 0x009b68a0
void Unk_AnimStateInstance::sub_09b68a0(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    RelocatePtr(m_60, delta, lo, hi);
    RelocatePtr(m_68, delta, lo, hi);
    RelocatePtr(m_70, delta, lo, hi);
    RelocatePtr(m_78, delta, lo, hi);
    RelocatePtr(m_80, delta, lo, hi);
    RelocatePtr(m_130, delta, lo, hi);
    RelocatePtr(m_138, delta, lo, hi);
    RelocatePtr(m_178, delta, lo, hi);
    RelocatePtr(m_168->m_00, delta, lo, hi);
    RelocatePtr(m_168->m_08, delta, lo, hi);
    RelocatePtr(m_168->m_10, delta, lo, hi);
    RelocatePtr(m_168, delta, lo, hi);
    GetSnapshot()->Relocate(delta, lo, hi);
}

// @func 0x009b6a20
uint32_t Unk_AnimStateInstance::sub_09b6a20() const
{
    return GetSnapshot()->m_animKey.m_name;
}

// @func 0x009b6a30
Unk_9f99e0_Entry* Unk_AnimStateInstance::sub_09b6a30() const
{
    const Unk_AnimStateSnapshot* pSnap = GetSnapshot();
    return sub_09d7100(pSnap->m_animKey.m_a, pSnap->m_animKey.m_b, pSnap->m_animKey.m_name, true);
}

// @func 0x009b6a50
// The description m_168 (sub_09e2ce0) is passed where Evaluate's header declares an
// Unk_AnimEvalKey (16 bytes read there [V 0x9cfe31]).
uint32_t Unk_AnimStateInstance::sub_09b6a50(const uint32_t* pIds, uint32_t count, Unk_AnimEvalResult* pResults,
                                            bool b, void* pArg, bool b1d)
{
    bool flip = m_12c & 1;
    return GetSnapshot()->Evaluate((const Unk_AnimEvalKey*)sub_09e2ce0(), pIds, count, pResults, flip, b,
                                   pArg, b1d, m_158);
}

// @func 0x009b6ad0
// flipMode 2: the instance's flip bit; otherwise flip when flipMode is 1.
uint32_t Unk_AnimStateInstance::sub_09b6ad0(const uint32_t* pIds, uint32_t count, Unk_AnimEvalResult* pResults,
                                            int32_t flipMode, bool b, void* pArg, bool b1d)
{
    bool flip;
    if (flipMode == 2)
        flip = m_12c & 1;
    else
        flip = flipMode == 1;
    const Unk_AnimEvalKey* pKey = (const Unk_AnimEvalKey*)sub_09e2ce0();
    return GetSnapshot()->Evaluate(pKey, pIds, count, pResults, flip, b, pArg, b1d, m_158);
}

// @func 0x009b6b70
uint32_t Unk_AnimStateInstance::sub_09b6b70() const
{
    const Unk_9f99e0_Entry* pEntry = sub_09b6a30();
    uint32_t n = 0;
    if (pEntry && pEntry->field_28)
        n = pEntry->field_28->field_22;
    return n;
}

// @func 0x009b6bb0
float Unk_AnimStateInstance::sub_09b6bb0() const
{
    const Unk_9f99e0_Entry* pEntry = sub_09b6a30();
    if (!pEntry)
        return 0.0f;
    const Unk_9f99e0_Clip* pClip = pEntry->field_28;
    return sub_09dc0a0(pClip, sub_09e2e50());
}

// @func 0x009b6c00
float Unk_AnimStateInstance::sub_09b6c00() const
{
    const Unk_9f99e0_Entry* pEntry = sub_09b6a30();
    if (!pEntry)
        return 0.0f;
    const Unk_9f99e0_Clip* pClip = pEntry->field_28;
    return sub_09dc0a0(pClip, sub_09e2e70(this));
}

// @func 0x009b6c50
float Unk_AnimStateInstance::sub_09b6c50() const
{
    const Unk_9f99e0_Entry* pEntry = sub_09b6a30();
    if (!pEntry)
        return 0.0f;
    return sub_09dc0a0(pEntry->field_28, 1.0f);
}

// @func 0x009b6c90
// The clip is not NULL-checked here (unlike sub_09b6b70).
float Unk_AnimStateInstance::sub_09b6c90() const
{
    const Unk_9f99e0_Entry* pEntry = sub_09b6a30();
    float r = 0.0f;
    if (pEntry)
        r = pEntry->field_28->field_28 * pEntry->field_28->field_2c;
    return r;
}

// @func 0x009b6cd0
// The snapshot starts with the copy of the DC state record (Unk_AnimStateSnapshot comment), and
// is passed as the state.  The context is built even when no transition is found.
// sub_09e39c0's result is returned as a transition [I].
const Unk_DcAnimTransition* Unk_AnimStateInstance::sub_09b6cd0(uint32_t id, void* pArg,
                                                               Unk_AnimStateResolver* pResolver)
{
    const Unk_DcAnimTransition* pTransition =
        sub_09f5f40((const Unk_DcAnimState*)GetSnapshot(), id, pArg, pResolver);
    Unk_AnimInstanceTransitionContext ctx = sub_09e3b00(this, pArg);
    if (!pTransition)
        return NULL;
    if (AnimTransitionActive(pTransition, &ctx.m_base))
        return pTransition;
    return (const Unk_DcAnimTransition*)sub_09e39c0(this, pTransition->m_name, pArg);
}

// @func 0x009b6d40
// Locator kept for id (m_70), its position taken through the upper rows of the snapshot matrix
// (identity unless flag 33 is set) with w = 0; the original adds a zero vector at the end
// [V 0x9b6e3a].  Missing id: position 0, identity rotation.
Locator Unk_AnimStateInstance::sub_09b6d40(uint32_t id) const
{
    for (uint32_t i = 0; i < m_88; i++) {
        if (m_68[i] == id) {
            Locator loc = m_70[i];
            Unk_Mat44 m;
            if (GetSnapshot()->m_flags & kSnapshotFlag33) {
                m = GetSnapshot()->sub_09d00e0();
            } else {
                m.row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
                m.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
                m.row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
                m.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            }
            __m128 zero = _mm_setzero_ps();
            __m128 v = _mm_blend_ps(loc.m_pos.m, zero, 8);
            __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), m.row[0].m), _mm_mul_ps(UnkV_Splat1(v), m.row[1].m));
            r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), m.row[2].m), r);
            loc.m_pos = _mm_add_ps(r, zero);
            return loc;
        }
    }
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x009b7080
bool Unk_AnimStateInstance::sub_09b7080() const
{
    return (GetSnapshot()->m_flags >> 3) & 1;
}
// The previously unresolved two-id operation transforms the delta in a's
// original frame into the original frame of b. Last matching indices win.

// @func 0x009b6e50
Locator sub_09b6e50(const Unk_AnimStateInstance* p,uint32_t a,uint32_t b)
{
    const Locator *first=nullptr,*last=nullptr,*ref=nullptr;
    for (uint32_t i=0;i<p->m_88;++i) {
        if (p->m_68[i]==a) {first=p->m_78+i; last=p->m_80+i;}
        if (p->m_68[i]==b) ref=p->m_78+i;
    }
    Locator out;
    if (first && ref) {
        auto pos=UnkQ_InvRotate(first->m_rot.m,last->m_pos.m-first->m_pos.m);
        auto rot=UnkQ_Mul(UnkQ_Conj(first->m_rot.m),last->m_rot.m);
        out.m_pos=UnkQ_InvRotate(ref->m_rot.m,pos-ref->m_pos.m);
        out.m_rot=UnkQ_Mul(UnkQ_Conj(ref->m_rot.m),rot);
    } else {
        out.m_pos=_mm_setzero_ps();
        out.m_rot=_mm_set_ps(1,0,0,0);
    }
    return out;
}
