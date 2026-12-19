// grenade-hint-mgr.cpp
//
// TU 463 (0x459740..0x45994a, 5 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/grenade-hint-mgr.cpp
//
// A fixed table of up to 256 grenade hint points (0x808 bytes: the pointers, then the
// count).  Each hint keeps its slot index at +0; removal moves the last hint into the
// freed slot.  FindGrenadeHintsInRadius [N] collects the world positions of the hints
// inside a sphere (centre xyz, radius w).  Class names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"        // RECON_ASSERT
#include "unk/simd-vec.h"      // Unk_Vec4, UnkV_HSum3
#include "unk/bound-frame.h"   // BoundFrame, Locator

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/grenade-hint-mgr.cpp";

struct Unk_GrenadeHint
{
    uint32_t   m_index;    // +0x00 [V] slot in the manager, -1 when not registered
    uint8_t    pad_04[0xc];
    BoundFrame m_frame;    // +0x10 [V]
    void*      m_pOwner;   // +0x70 [V]
};

class Unk_GrenadeHintMgr
{
public:
    enum { kMaxHints = 256 };

    void Init();
    bool Register(Unk_GrenadeHint* pHint);
    bool Unregister(Unk_GrenadeHint* pHint);
    void UnregisterOwner(const void* pOwner);
    uint32_t FindGrenadeHintsInRadius(Unk_Vec4* pOutHintPoints, uint32_t maxPoints,
                                      const Unk_Vec4& sphere);

    Unk_GrenadeHint* m_hints[kMaxHints];   // +0x000 [V]
    int32_t          m_count;              // +0x800 [V]
    uint32_t         pad_804;
};

// @func 0x00459740
void Unk_GrenadeHintMgr::Init()
{
    memset(this, 0, sizeof(*this));
}

// @func 0x00459750
bool Unk_GrenadeHintMgr::Register(Unk_GrenadeHint* pHint)
{
    if (!pHint)
        return false;
    const int64_t index = m_count;
    if (index >= 0 && index < kMaxHints) {
        m_count = (int32_t)index + 1;
        pHint->m_index = (uint32_t)index;
        m_hints[index] = pHint;
        return true;
    }
    return false;
}

// @func 0x00459780
bool Unk_GrenadeHintMgr::Unregister(Unk_GrenadeHint* pHint)
{
    if (!pHint)
        return false;
    const uint32_t index = pHint->m_index;
    if (index == 0xffffffffu || index >= (uint32_t)m_count)
        return false;
    m_count--;
    if (index < (uint32_t)m_count) {
        Unk_GrenadeHint* pLast = m_hints[(uint32_t)m_count];
        pLast->m_index = index;
        m_hints[(int32_t)pHint->m_index] = pLast;
    }
    pHint->m_index = 0xffffffffu;
    return true;
}

// @func 0x004597d0
// INFERRED: remove every hint of one owner (+0x70).
void Unk_GrenadeHintMgr::UnregisterOwner(const void* pOwner)
{
    for (int32_t i = 0; (uint32_t)i < (uint32_t)m_count; i++) {
        Unk_GrenadeHint* pHint = m_hints[i];
        if (pHint && pHint->m_pOwner == pOwner && Unregister(pHint))
            i--;
    }
}

// @func 0x00459840
uint32_t Unk_GrenadeHintMgr::FindGrenadeHintsInRadius(Unk_Vec4* pOutHintPoints,
                                                      uint32_t maxPoints,
                                                      const Unk_Vec4& sphere)
{
    RECON_ASSERT(pOutHintPoints, "pOutHintPoints", s_file, "FindGrenadeHintsInRadius", 0x5a);
    uint32_t i = 0;
    uint32_t numFound = 0;
    if (m_count == 0)
        return 0;
    const __m128 radiusSq = _mm_permute_ps(_mm_mul_ps(sphere.m, sphere.m), 0xe7);
    for (; i < (uint32_t)m_count; i++) {
        const Locator loc = m_hints[i]->m_frame.GetLocatorWs();
        const __m128 d = _mm_sub_ps(loc.m_pos.m, sphere.m);
        // Q14: swapped-pair add order of the dot product.
        const __m128 distSq = UnkV_HSum3P(_mm_mul_ps(d, d));
        if (_mm_cvtss_f32(radiusSq) >= _mm_cvtss_f32(distSq)) {
            pOutHintPoints[numFound++] = loc.m_pos;
            if (numFound == maxPoints)
                return maxPoints;
        }
    }
    return numFound;
}
