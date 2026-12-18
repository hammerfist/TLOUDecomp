// shared/src/ailib/util/potential-targets.cpp (TU 707, 0x6e09b0..0x6e2115, 19 functions).
// Reconstruction by o55-ailib-2.  Path from the assert strings.
//
// The list of potential AI targets: a character-manager listener that keeps one process handle
// per registered character (up to m_maxTargets) and a cached record per handle (bounding sphere,
// world locator, faction, flags; nav characters also their target and a nav position).  Queries
// collect the records inside a sphere or a capsule whose flags match, then keep the friendly or
// enemy ones (faction table g_1645f10) as process handles.
//
// Names with image evidence: Init and s_pAiPotentialTargets (assert text).  Every other name is
// a placeholder; roles are INFERRED from the code.
#include <stddef.h>
#include <stdint.h>

#include "unk/ailib.h"
#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/msg.h"          // ScopedTempAllocator
#include "unk/ndlib-util.h"   // sub_0bedc00
#include "unk/startup.h"      // PushAllocator, PopAllocator

void* operator new(size_t size);
void* operator new[](size_t size);

#define POTENTIAL_TARGETS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/util/potential-targets.cpp"

// Virtual call through a slot whose frozen header signature has another type. [I]
#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))

// Records a query wants: valid nav characters whose flag 0x02 is clear.  [V] (inlined constants
// 0x13 / 0x11 in sub_06e15f0, sub_06e1810, sub_06e1a30)
enum
{
    kQueryMask = Unk_PotentialTarget::kNavCharacter | Unk_PotentialTarget::kFlag02,
    kQueryWant = Unk_PotentialTarget::kNavCharacter,
};

// The original reads the project's aligned vector types with unaligned loads. [V]
static inline __m128 LoadU(const Unk_Vec4& v)
{
    return _mm_loadu_ps((const float*)&v);
}

// @func 0x006e09b0
Unk_PotentialTargets::Unk_PotentialTargets(U32 maxTargets)
{
    m_pNext = NULL;
    m_pPrev = NULL;
    m_numTargets = 0;
    m_maxTargets = maxTargets;
    sub_07ca030((Unk_CharacterManager*)g_1645d10, this);
    const U32 maxNum = m_maxTargets;
    m_pHandles = new Unk_AiProcessHandle[maxNum];
    m_pTargets = new Unk_PotentialTarget[maxNum];
}

// @func 0x006e0a90
// INFERRED: add a character (OnRegister).  Characters whose slot +0x6c0 answers true are
// skipped; a full list prints an error; a process already in the list is not added twice.
void Unk_PotentialTargets::sub_06e0a90(Process* p)
{
    if (Unk_TypeRecordIsA(p->field_38, &g_1645530) && UNK_VCALL(bool, p, 0x6c0)(p))
        return;
    if (m_numTargets >= m_maxTargets) {
        sub_0bedc00("AI ERROR: max potential targets exceeded! (max is %d) (%s will be ignored)",
                    m_maxTargets, p->vf_30());
        return;
    }
    U32 i;
    for (i = 0; i < m_numTargets; i++) {
        // Q14: an empty slot skips the id lookup during the duplicate check.
        const auto& handle = m_pHandles[i];
        if ((handle.m_pRec ? handle.ToProcess() : nullptr) == p)
            return;
    }
    m_pHandles[m_numTargets] = Unk_AiProcessHandle(p->m_pHandle, p->field_8c);
    m_numTargets++;
}

// @func 0x006e0c20
// INFERRED: remove a character (OnUnRegister): the last record moves into its slot.
void Unk_PotentialTargets::sub_06e0c20(Process* p)
{
    if (m_numTargets == 0)
        return;
    for (I32 i = m_numTargets - 1; i >= 0; i--) {
        if (m_pHandles[i].ToProcess() == p) {
            RemoveAt(i);
            return;
        }
    }
}

// @func 0x006e0de0
// INFERRED: refresh record `index` from its process.
void Unk_PotentialTargets::sub_06e0de0(U32 index)
{
    Unk_PotentialTarget& t = m_pTargets[index];
    t.m_flags = 0;
    Process* p = m_pHandles[index].ToProcess();
    if (p == NULL)
        return;
    NdGameObject* pObj = (NdGameObject*)p;

    Locator locWs = pObj->m_boundFrame.GetLocatorWs();
    __m128 centre = LoadU(locWs.m_pos);
    __m128 radius;
    if (sub_07dcc00(pObj) != NULL) {
        radius = UnkV_Splat3(LoadU(sub_07dcbe0(pObj)));
        centre = LoadU(sub_07dcbe0(pObj));
    } else {
        radius = _mm_set1_ps(0.5f);
    }
    t.m_bits.m_valid = 1;

    Process* pTarget = NULL;
    Character* pChar = (Character*)sub_07be6b0(p);
    if (pChar != NULL) {
        bool b = UNK_VCALL(bool, pChar, 0x6c0)(pChar);
        t.m_bits.m_flag02 = b;
        t.m_bits.m_character = 1;
        Process* pNav = sub_06d1ed0(pChar);
        if (pNav != NULL) {
            radius = _mm_set1_ps(sub_0870f40(pNav, false));
            pTarget = UNK_VCALL(Process*, pNav, 0xb90)(pNav);
            const Locator* pSpace = ((NdGameObject*)pNav)->m_boundFrame.GetParentSpace();
            Unk_Vec4 local = sub_08695f0(pNav);
            t.m_navPos = _mm_add_ps(UnkQ_Rotate(LoadU(pSpace->m_rot), LoadU(local)), LoadU(pSpace->m_pos));
            t.m_bits.m_navCharacter = 1;
            t.m_bits.m_flag20 = pChar->field_494 >> 1;
        } else if (p->field_30 == 0xa5a63e9b) {
            t.m_bits.m_flag08 = 1;
        }
    }
    t.m_hTarget = Unk_AiProcessHandle(pTarget);
    t.m_locPosWs = LoadU(locWs.m_pos);
    t.m_locRotWs = LoadU(locWs.m_rot);
    t.m_targetPos = pTarget ? LoadU(((NdGameObject*)pTarget)->m_boundFrame.GetLocatorWs().m_pos) : _mm_setzero_ps();
    t.m_processId = p->field_8c;
    t.m_faction = pObj->field_178;
    t.m_sphere = _mm_blend_ps(radius, centre, 7);
}

// @func 0x006e1110
// INFERRED: refresh every record (called from UpdateProcesses).
void Unk_PotentialTargets::sub_06e1110()
{
    for (U32 i = 0; i < m_numTargets; i++)
        sub_06e0de0(i);
}

// @func 0x006e1150
U32 Unk_PotentialTargets::sub_06e1150(Process* p) const
{
    U32 index = m_maxTargets;
    Unk_AiProcessHandle h(p);
    for (U32 i = 0; i < m_numTargets; i++) {
        if (h == m_pHandles[i]) {
            index = i;
            break;
        }
    }
    return index;
}

// @func 0x006e11a0
// INFERRED: indices of the records whose flags match ((flags & mask) == (want & mask), both
// with kValid added) and whose sphere overlaps `sphere` (centre xyz, radius w).
U32 Unk_PotentialTargets::sub_06e11a0(const Unk_AiVec4& sphere, U8* pOut, U32 maxOut, U8 mask, U8 want) const
{
    const U32 count = m_numTargets;
    U32 numOut = 0;
    if (maxOut != 0) {
        mask |= Unk_PotentialTarget::kValid;
        want |= Unk_PotentialTarget::kValid;
        for (U32 i = 0; i < count; i++) {
            const Unk_PotentialTarget& t = m_pTargets[i];
            if ((t.m_flags & mask) != (want & mask))
                continue;
            __m128 centre = sphere.Get();
            __m128 pos = t.m_sphere.Get();
            __m128 d = _mm_sub_ps(pos, centre);
            __m128 r = _mm_add_ps(centre, pos);
            if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), UnkV_Splat3(_mm_mul_ps(r, r))))) {
                pOut[numOut++] = (U8)i;
                if (numOut == maxOut)
                    return maxOut;
            }
        }
    }
    return numOut;
}

// @func 0x006e1260
// INFERRED: as sub_06e11a0 for the capsule a..b of the given radius: the record's centre must
// project onto the segment, and its sphere must overlap the capsule there.
U32 Unk_PotentialTargets::sub_06e1260(const Unk_AiVec4& a, const Unk_AiVec4& b, U8* pOut, U32 maxOut, U8 mask,
                                      U8 want, float radius) const
{
    const U32 count = m_numTargets;
    U32 numOut = 0;
    if (maxOut != 0 && count != 0) {
        mask |= Unk_PotentialTarget::kValid;
        __m128 rad = _mm_set1_ps(radius);
        want |= Unk_PotentialTarget::kValid;
        __m128 d = _mm_sub_ps(b.Get(), a.Get());
        // Q14: the three sums below use the original's swapped-pair add order.
        __m128 len = UnkV_SafeSqrt(UnkV_Dot3P(d, d));
        __m128 dir = _mm_mul_ps(d, UnkV_RecipNR(UnkV_Splat0(len)));
        const float segLen = _mm_cvtss_f32(len);
        for (U32 i = 0; i < count; i++) {
            const Unk_PotentialTarget& t = m_pTargets[i];
            if ((t.m_flags & mask) != (want & mask))
                continue;
            __m128 pos = t.m_sphere.Get();
            __m128 proj = UnkV_HSum3P(_mm_mul_ps(dir, _mm_sub_ps(pos, a.Get())));
            const float s = _mm_cvtss_f32(proj);
            if (!(s >= 0.0f && segLen >= s))
                continue;
            __m128 diff = _mm_sub_ps(pos, _mm_add_ps(a.Get(), _mm_mul_ps(dir, UnkV_Splat0(proj))));
            __m128 r = _mm_add_ps(rad, UnkV_Splat3(pos));
            if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3P(diff, diff), _mm_mul_ps(r, r)))) {
                pOut[numOut++] = (U8)i;
                if (numOut == maxOut)
                    return maxOut;
            }
        }
    }
    return numOut;
}

// @func 0x006e13f0
// INFERRED: handles of the listed nav-character records friendly to `faction` (0xff: any).
U32 Unk_PotentialTargets::sub_06e13f0(const U8* pIndices, U32 numIndices, Unk_AiProcessHandle* pOut, U32 maxOut,
                                      U8 faction) const
{
    U32 numOut = 0;
    for (U32 i = 0; i < numIndices; i++) {
        const U8 index = pIndices[i];
        const Unk_PotentialTarget& t = m_pTargets[index];
        if (t.m_flags & Unk_PotentialTarget::kNavCharacter) {
            const bool related = faction == 0xff || g_1645f10.sub_07ce520(faction, t.m_faction);
            if (numOut < maxOut && related)
                pOut[numOut++] = m_pHandles[index];
        }
    }
    return numOut;
}

// @func 0x006e14f0
// INFERRED: as sub_06e13f0 for enemies of `faction`.
U32 Unk_PotentialTargets::sub_06e14f0(const U8* pIndices, U32 numIndices, Unk_AiProcessHandle* pOut, U32 maxOut,
                                      U8 faction) const
{
    U32 numOut = 0;
    for (U32 i = 0; i < numIndices; i++) {
        const U8 index = pIndices[i];
        const Unk_PotentialTarget& t = m_pTargets[index];
        if (t.m_flags & Unk_PotentialTarget::kNavCharacter) {
            const bool related = faction == 0xff || g_1645f10.sub_07ce550(faction, t.m_faction);
            if (numOut < maxOut && related)
                pOut[numOut++] = m_pHandles[index];
        }
    }
    return numOut;
}

// @func 0x006e15f0
// INFERRED: enemies of `faction` inside `sphere`.
U32 Unk_PotentialTargets::sub_06e15f0(const Unk_AiVec4& sphere, Unk_AiProcessHandle* pOut, U32 maxOut, U8 faction) const
{
    ScopedTempAllocator alloc("", 0, "");
    U8* pIndices = new U8[m_maxTargets];
    U32 numIndices = sub_06e11a0(sphere, pIndices, m_maxTargets, kQueryMask, kQueryWant);
    return sub_06e14f0(pIndices, numIndices, pOut, maxOut, faction);
}

// @func 0x006e1800
U32 Unk_PotentialTargets::sub_06e1800(const Unk_AiVec4& sphere, Unk_AiProcessHandle* pOut, U32 maxOut) const
{
    return sub_06e1810(sphere, pOut, maxOut, 0xff);
}

// @func 0x006e1810
// INFERRED: friends of `faction` (0xff: any nav character) inside `sphere`.
U32 Unk_PotentialTargets::sub_06e1810(const Unk_AiVec4& sphere, Unk_AiProcessHandle* pOut, U32 maxOut, U8 faction) const
{
    ScopedTempAllocator alloc("", 0, "");
    U8* pIndices = new U8[m_maxTargets];
    U32 numIndices = sub_06e11a0(sphere, pIndices, m_maxTargets, kQueryMask, kQueryWant);
    return sub_06e13f0(pIndices, numIndices, pOut, maxOut, faction);
}

// @func 0x006e1a20
U32 Unk_PotentialTargets::sub_06e1a20(const Unk_AiVec4& a, const Unk_AiVec4& b, Unk_AiProcessHandle* pOut, U32 maxOut,
                                      float radius) const
{
    return sub_06e1a30(a, b, pOut, maxOut, 0xff, radius);
}

// @func 0x006e1a30
// INFERRED: friends of `faction` inside the capsule a..b.
U32 Unk_PotentialTargets::sub_06e1a30(const Unk_AiVec4& a, const Unk_AiVec4& b, Unk_AiProcessHandle* pOut, U32 maxOut,
                                      U8 faction, float radius) const
{
    ScopedTempAllocator alloc("", 0, "");
    U8* pIndices = new U8[m_maxTargets];
    U32 numIndices = sub_06e1260(a, b, pIndices, m_maxTargets, kQueryMask, kQueryWant, radius);
    return sub_06e13f0(pIndices, numIndices, pOut, maxOut, faction);
}

// @func 0x006e1d10
// INFERRED: drop the records whose process is gone; then, with the debug switch
// g_1520460[0xb], a pass over the live targets whose drawing is compiled out (only the calls
// that fetch the position remain).
void Unk_PotentialTargets::sub_06e1d10()
{
    // Q14: skip empty handles before resolving the process in both the cleanup and debug passes.
    if (m_numTargets != 0) {
        for (I32 i = m_numTargets - 1; i >= 0; i--) {
            const auto& handle = m_pHandles[i];
            if ((handle.m_pRec && handle.m_id ? handle.ToProcess() : nullptr) == NULL)
                RemoveAt(i);
        }
    }
    if (g_1520460[0xb]) {
        for (U32 i = 0; i < m_numTargets; i++) {
            const auto& handle = m_pHandles[i];
            Process* p = handle.m_pRec && handle.m_id ? handle.ToProcess() : nullptr;
            if (p == NULL)
                continue;
            if (sub_07e0050(p) != NULL)
                sub_0acf4e0(sub_07e0050(p));
            else
                ((NdGameObject*)p)->m_boundFrame.GetLocatorWs();
        }
    }
}

// @func 0x006e1fa0
// Name: 'Init' [string-evidence: assert function name, expression 's_pAiPotentialTargets == NULL'].
void Unk_PotentialTargets::Init(U32 maxTargets)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x39;
    PushAllocator(&ctx, "", 0, "");
    RECON_ASSERT(g_161f5c0 == NULL, "s_pAiPotentialTargets == NULL", POTENTIAL_TARGETS_FILE, "Init", 0x1a5);
    g_161f5c0 = new Unk_PotentialTargets(maxTargets);
    PopAllocator();
}

// @func 0x006e2100
// INFERRED: inline in the original (emitted after Init, at the end of the TU).
void Unk_PotentialTargets::OnRegister(Process* pChar)
{
    sub_06e0a90(pChar);
}

// @func 0x006e2110
void Unk_PotentialTargets::OnUnRegister(Process* pChar)
{
    sub_06e0c20(pChar);
}
