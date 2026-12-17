// TU 1070 (0x9b7090..0x9b7a24, 28 functions).  Reconstruction by o55-ndanim-17.
//
// Path unknown: no source-path or assert string in the TU.  It sits between the path-less
// TU 1069 and shared/src/ndlib/anim/anim-streaming.cpp (TU 1071); tu_modules.csv labels it
// ndlib/anim (neighbour interpolation, low).  It starts with the per-TU ndlib helper pair.
//
// Content: the out-of-line members of Unk_AnimStateInstanceTrack (unk/anim-layer.h) that the
// track's own TU (anim-state-instance-track.cpp, TU 1106) does not define: constructor,
// overlay copy, list access, push-front/pop-back, the instance walks and the trimming of
// fully blended instances.  Callers are the state layer (TUs 1083, 1115) and anim-util.
//
// "Blend" below is min(m_154, m_148) of an instance, the value DebugPrint (0x9f0f40)
// compares with 1.0.  Bit 35 of the snapshot flags (instance +0xf8) gates two loops;
// its meaning is UNRESOLVED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/anim-layer.h"

static_assert(sizeof(Unk_AnimStateInstanceTrack) == 0x18, "size (array stride in 0x9cc200)");
static_assert(offsetof(Unk_AnimStateInstance, m_148) == 0x148, "layout");
static_assert(offsetof(Unk_AnimStateInstance, m_154) == 0x154, "layout");

// Bit 35 of Unk_AnimStateSnapshot::m_flags (instance +0xf8 / byte +0xfc bit 3).  [V 0x9b7616, 0x9b7707]
static const uint64_t kTrackSnapshotFlag35 = 1ull << 35;

static inline float TrackInstanceBlend(const Unk_AnimStateInstance* pInst)
{
    return pInst->m_154 < pInst->m_148 ? pInst->m_154 : pInst->m_148;
}

// @func 0x009b7090 sym=_ZL11sub_09b7090PcmPKcz
// @func 0x009b7150 sym=_ZL11sub_09b7150PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b7090, sub_09b7150)

// @func 0x009b7270
Unk_AnimStateInstanceTrack::Unk_AnimStateInstanceTrack()
{
    m_ppInstanceList = NULL;
    m_pOverlay = NULL;
    m_capacity = 0;
    m_numInstances = 0;
    m_14 = 'C';
    m_15 = 'W';
    m_16 = 'B';
    m_17 = 'Y';
}

// @func 0x009b7290
void Unk_AnimStateInstanceTrack::sub_09b7290(const Unk_AnimOverlay* pOverlay)
{
    if (pOverlay && m_pOverlay)
        m_pOverlay->sub_09eedc0(pOverlay);
}

// @func 0x009b72b0
// Same body as sub_09b7290.
void Unk_AnimStateInstanceTrack::sub_09b72b0(void* p)
{
    if (p && m_pOverlay)
        m_pOverlay->sub_09eedc0((const Unk_AnimOverlay*)p);
}

// @func 0x009b72d0
void Unk_AnimStateInstanceTrack::sub_09b72d0()
{
    m_numInstances = 0;
    if (m_ppInstanceList)
        memset(m_ppInstanceList, 0, ((m_capacity + 3) & ~3) * sizeof(Unk_AnimStateInstance*));
}

// @func 0x009b7300
bool Unk_AnimStateInstanceTrack::sub_09b7300() const
{
    return m_numInstances < m_capacity;
}

// @func 0x009b7310
// Shifts the list up by one and stores pInst at index 0.
bool Unk_AnimStateInstanceTrack::sub_09b7310(Unk_AnimStateInstance* pInst)
{
    if (m_numInstances >= m_capacity)
        return false;
    Unk_AnimStateInstance** ppList = m_ppInstanceList;
    for (uint32_t i = m_numInstances; i != 0; i--)
        ppList[i] = ppList[i - 1];
    ppList[0] = pInst;
    m_numInstances++;
    return true;
}

// @func 0x009b7370
const Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b7370() const
{
    return m_ppInstanceList[0];
}

// @func 0x009b7380
Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b7380(uint32_t index) const
{
    // Q14: pointer arithmetic, so the list is loaded before the index is widened.
    return *(m_ppInstanceList + index);
}

// @func 0x009b7390
Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b7390()
{
    return m_ppInstanceList[0];
}

// @func 0x009b73a0
Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b73a0(uint32_t index)
{
    return *(m_ppInstanceList + index);   // Q14: as sub_09b7380
}

// @func 0x009b73b0
const Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b73b0() const
{
    if (m_numInstances == 0)
        return NULL;
    uint32_t last = m_numInstances - 1;
    return m_ppInstanceList[last];
}

// @func 0x009b73d0
Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b73d0()
{
    if (m_numInstances == 0)
        return NULL;
    uint32_t last = m_numInstances - 1;
    return m_ppInstanceList[last];
}

// @func 0x009b73f0
// Removes the last instance (its slot is not cleared) and calls sub_09e2d70 on it.
Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b73f0()
{
    if (m_numInstances == 0)
        return NULL;
    Unk_AnimStateInstance** ppList = m_ppInstanceList;
    m_numInstances--;
    Unk_AnimStateInstance* pInst = ppList[m_numInstances];
    if (!pInst)
        return NULL;
    pInst->sub_09e2d70();
    return pInst;
}

// @func 0x009b7430
Unk_AnimStateInstance* Unk_AnimStateInstanceTrack::sub_09b7430(uint32_t id) const
{
    Unk_AnimStateInstance** ppList = m_ppInstanceList;
    for (uint32_t i = 0; m_numInstances > i; i++) {
        Unk_AnimStateInstance* pInst = ppList[m_numInstances - 1 - i];
        if (pInst && pInst->sub_09e2b40() == id)
            return pInst;
    }
    return NULL;
}

// @func 0x009b74c0
// With two or more instances: finds the oldest fully blended instance (blend == 1.0) and
// releases every instance after it except the newest; the newest is kept right after it
// when its blend is below 1.0, otherwise released too.  Nothing changes when no instance
// is fully blended.
void Unk_AnimStateInstanceTrack::sub_09b74c0(Unk_AnimStateLayer* pLayer)
{
    if (m_numInstances < 2)
        return;
    Unk_AnimStateInstance** ppList = m_ppInstanceList;
    uint64_t i = 0;
    uint64_t count = m_numInstances;
    while (true) {
        if (i >= count)
            return;
        float blend = TrackInstanceBlend(ppList[i++]);
        if (blend == 1.0f)
            break;
    }
    uint32_t last = i - 1;
    for (uint32_t k = i; k < m_numInstances - 1u; k++) {
        sub_09fc150(pLayer, ppList[k]);
        ppList[k] = NULL;
    }
    if (last < m_numInstances - 1u) {
        Unk_AnimStateInstance* pNewest = sub_09b73d0();
        ppList[m_numInstances - 1] = NULL;
        if (TrackInstanceBlend(pNewest) < 1.0f) {
            last = i;
            ppList[last] = pNewest;
        } else {
            sub_09fc150(pLayer, pNewest);
        }
    }
    m_numInstances = last + 1;
}

// @func 0x009b75f0
// Calls sub_09e2b50 on every instance, except one with snapshot flag bit 35 whose phase
// has reached 1.0.
void Unk_AnimStateInstanceTrack::sub_09b75f0()
{
    Unk_AnimStateInstance** ppList = m_ppInstanceList;
    for (uint32_t i = 0; i < m_numInstances; i++) {
        Unk_AnimStateInstance* pInst = ppList[i];
        if (!(pInst->GetSnapshot()->m_flags & kTrackSnapshotFlag35) || pInst->sub_09e2e50() < 1.0f)
            pInst->sub_09e2b50();
    }
}

// @func 0x009b7660
uint8_t Unk_AnimStateInstanceTrack::sub_09b7660(bool b, float f)
{
    uint8_t r = b;
    Unk_AnimStateInstance** ppList = m_ppInstanceList;
    for (uint32_t i = 0; i < m_numInstances; i++)
        r = ppList[i]->sub_09e3d60(r != 0, f);
    return r;
}

// @func 0x009b76c0
// Updates every instance (same exclusion as sub_09b75f0); only the first updated instance
// receives first == true.
void Unk_AnimStateInstanceTrack::sub_09b76c0(bool first, void* p, float f)
{
    Unk_AnimStateInstance** ppList = m_ppInstanceList;
    for (uint32_t i = 0; i < m_numInstances; i++) {
        Unk_AnimStateInstance* pInst = ppList[i];
        uint64_t flags = pInst->GetSnapshot()->m_flags;
        float phase = pInst->sub_09e2e50();
        if (!(flags & kTrackSnapshotFlag35) || phase < 1.0f) {
            bool b = first;
            if (first)
                first = false;
            pInst->sub_09e30a0(b, (Unk_AnimStateUpdateArg*)p, f);
        }
    }
}

// @func 0x009b7760
float Unk_AnimStateInstanceTrack::sub_09b7760() const
{
    const Unk_AnimStateInstance* pInst = sub_09b73b0();
    if (!pInst)
        return 0.0f;
    return TrackInstanceBlend(pInst);
}

// @func 0x009b7790
float Unk_AnimStateInstanceTrack::sub_09b7790() const
{
    const Unk_AnimStateInstance* pInst = sub_09b73b0();
    if (!pInst)
        return 0.0f;
    return pInst->m_148;
}

// @func 0x009b77c0
float Unk_AnimStateInstanceTrack::sub_09b77c0() const
{
    const Unk_AnimStateInstance* pInst = sub_09b73b0();
    if (!pInst)
        return 0.0f;
    return pInst->m_154;
}

// @func 0x009b77f0
// Newest first; NULL slots are skipped.  False without a visitor or when it returns false.
bool Unk_AnimStateInstanceTrack::sub_09b77f0(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx)
{
    if (!pFn)
        return false;
    uint64_t count = m_numInstances;
    for (uint64_t i = 0; count > i; i++) {
        Unk_AnimStateInstance* pInst = *(m_ppInstanceList + (uint32_t)(count - 1 - i));   // Q14: as sub_09b7380
        if (pInst && !pFn(pInst, pLayer, pCtx))
            return false;
    }
    return true;
}

// @func 0x009b7880
// Same body as sub_09b77f0.
bool Unk_AnimStateInstanceTrack::sub_09b7880(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx)
{
    if (!pFn)
        return false;
    uint64_t count = m_numInstances;
    for (uint64_t i = 0; count > i; i++) {
        Unk_AnimStateInstance* pInst = *(m_ppInstanceList + (uint32_t)(count - 1 - i));   // Q14: as sub_09b7380
        if (pInst && !pFn(pInst, pLayer, pCtx))
            return false;
    }
    return true;
}

// @func 0x009b7910
// Oldest first; otherwise as sub_09b77f0.
bool Unk_AnimStateInstanceTrack::sub_09b7910(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx)
{
    if (!pFn)
        return false;
    uint64_t count = m_numInstances;
    for (uint64_t i = 0; i < count; i++) {
        Unk_AnimStateInstance* pInst = m_ppInstanceList[i];
        if (pInst && !pFn(pInst, pLayer, pCtx))
            return false;
    }
    return true;
}

// @func 0x009b7980
// Same body as sub_09b7910.
bool Unk_AnimStateInstanceTrack::sub_09b7980(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx)
{
    if (!pFn)
        return false;
    uint64_t count = m_numInstances;
    for (uint64_t i = 0; i < count; i++) {
        Unk_AnimStateInstance* pInst = m_ppInstanceList[i];
        if (pInst && !pFn(pInst, pLayer, pCtx))
            return false;
    }
    return true;
}

// @func 0x009b79f0
bool Unk_AnimStateInstanceTrack::sub_09b79f0(const Unk_AnimStateInstance* pInst) const
{
    for (uint32_t i = 0; i < m_numInstances; i++) {
        if (sub_09b7380(i) == pInst)   // the indexed accessor, inlined [V 0x9b7a14]
            return true;
    }
    return false;
}
