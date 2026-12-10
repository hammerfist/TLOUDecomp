// shared/src/ndlib/render/vis-probe.cpp (TU 1271, 0xadc0d0..0xadd2c1, 8 functions; 6
// reconstructed here).  Reconstruction by o55-rnd-1.  Path from the assert strings
// (unique-cpp-path-string).
//
// A visibility probe (Unk_VisProbe, unk/render.h) looks up the visibility bits of a
// background for a point: Probe (0xadcb10) checks the background flags and calls Decode
// (0xadc7b0), which picks a decode mode (overridable through the debug bytes of g_1526120),
// moves the point into the background's local space and lets sub_0adc630 OR the bits of the
// best-priority regions containing it.
//
// Names with image evidence: Probe, Decode (assert function names), pBackground,
// GetVisInfo, m_dictionarySize (assert text).  The class names are placeholders.
// Not reconstructed in this batch (claims released): sub_0adc2b0, CreateVisBits (0xadcce0).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // sub_0c6acc0, sub_0c812c0, Unk_AllocContext
#include "unk/bound-frame.h"   // Locator
#include "unk/render.h"

#define VIS_PROBE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/vis-probe.cpp"

// @func 0x00adc0d0 sym=_ZL11sub_0adc0d0PcmPKcz
// @func 0x00adc190 sym=_ZL11sub_0adc190PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0adc0d0, sub_0adc190)

// ndjob::IsRenderFrameJob(), inlined (same idiom as submit-queue.cpp): the current job's
// info block has the sign bit of byte +0x38 set.
static inline bool Unk_IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

// Point in the space of loc: d = p - pos, then the quaternion sequence of the image
// (d + 2 * (w * c + yzx(yzx(q * c0) - q * yzx(c))), c0 = d * yzx(q) - q * yzx(d), c = yzx(c0)).
static inline __m128 Unk_ToLocatorSpace(const Locator* pLoc, const Unk_Vec4f& p)
{
    __m128 q = pLoc->m_rot.m;
    __m128 d = _mm_sub_ps(UnkR_Load(p), pLoc->m_pos.m);
    __m128 c0 = _mm_sub_ps(_mm_mul_ps(d, _mm_permute_ps(q, 9)), _mm_mul_ps(q, _mm_permute_ps(d, 9)));
    __m128 c = _mm_permute_ps(c0, 9);
    __m128 t = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(q, c0), 9), _mm_mul_ps(q, _mm_permute_ps(c, 9)));
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), c), _mm_permute_ps(t, 9));
    return _mm_add_ps(d, _mm_add_ps(r, r));
}

// @func 0x00adc630
// ORs into m_20 the bits of every region (in order) that contains the point, whose
// priority is not below the best so far and that yields a block; a higher priority (or the
// first hit) clears m_20 first.  m_found records whether any block was found.
void Unk_VisProbe::sub_0adc630(const Unk_VisInfo* pVisInfo, const Unk_Vec4f* pLocalPos)
{
    Unk_VisBlock* pBest = NULL;
    uint32_t bestPriority = 0;
    for (uint32_t i = 0; i < pVisInfo->m_04; ++i) {
        const Unk_VisRegion* pRegion = &pVisInfo->m_08[i];
        if (pRegion->m_04 < bestPriority)
            continue;
        if (!sub_0ae1a50(pRegion, pLocalPos))
            continue;
        if (pRegion->m_10 == NULL)
            continue;
        Unk_VisBlock* pBlock = sub_0ae1c10(pRegion, pLocalPos, this, m_10);
        if (pBlock == NULL)
            continue;
        if (pBest == NULL || pRegion->m_04 > bestPriority) {
            if (m_20 != NULL)
                memset(m_20, 0, (uint64_t)pVisInfo->m_10 * 4);
            pBest = pBlock;
        }
        if (m_20 != NULL)
            sub_0c01d00(m_20, pBlock->m_10, pVisInfo->m_18,
                        (uint32_t*)pVisInfo->m_18 + pVisInfo->m_dictionarySize - 1);
        bestPriority = pRegion->m_04;
    }
    m_found = (pBest != NULL);
}

// @func 0x00adc7b0
void Unk_VisProbe::Decode(int mode, const Unk_VisInfo* pVisInfo, const Locator* pLoc, const Unk_Vec4f* pPos,
                          bool flag)
{
    m_0c_1 = 1;
    if (pVisInfo == NULL || pVisInfo->m_00 != 9 || g_1526120[0x77])
        return;
    m_0c_1 = flag;

    if (mode == 1 || g_1526120[0x9f]) {
        if (!g_1526120[0x79]) {
            m_20 = pVisInfo->m_28->m_08;
            m_numWords = pVisInfo->m_10;
        }
    } else if (mode == 0 || mode == 5 || g_1526120[0xa1] || g_1526120[0xa4]) {
        Unk_Vec4f localPos;
        UnkR_Store(localPos, Unk_ToLocatorSpace(pLoc, pPos[0]));
        sub_0adc630(pVisInfo, &localPos);
        if (!m_found)
            m_0c_1 = 0;
    } else if (mode == 4 || g_1526120[0xa0]) {
        if (!g_1526120[0x7a]) {
            Unk_AllocContext ctx = { 0x34 };
            m_20 = (uint32_t*)sub_0c812c0((uint64_t)pVisInfo->m_10 * 4, &ctx, 0x10);
            m_numWords = pVisInfo->m_10;
            Unk_Vec4f localPos;
            UnkR_Store(localPos, Unk_ToLocatorSpace(pLoc, pPos[0]));
            sub_0adc630(pVisInfo, &localPos);
            if (!m_found) {
                Unk_Vec4f localPos2;
                UnkR_Store(localPos2, Unk_ToLocatorSpace(pLoc, pPos[1]));
                sub_0adc630(pVisInfo, &localPos2);
                if (!m_found)
                    m_0c_1 = 0;
            }
        }
    } else if (mode == 2 || g_1526120[0xa2]) {
    } else if (mode == 6 || mode == 7) {
        m_20 = NULL;
        m_numWords = 0;
    } else if (mode == 3) {
        if (!g_1526120[0x78]) {
            Unk_AllocContext ctx = { 0x34 };
            m_20 = (uint32_t*)sub_0c812c0((uint64_t)pVisInfo->m_10 * 4, &ctx, 0x10);
            m_numWords = pVisInfo->m_10;
            Unk_Vec4f localPos;
            UnkR_Store(localPos, Unk_ToLocatorSpace(pLoc, pPos[0]));
            sub_0adc630(pVisInfo, &localPos);
            if (!m_found)
                m_0c_1 = 0;
        }
    } else {
        RECON_ASSERT_FAIL("0", VIS_PROBE_FILE, "Decode", "", 0xce);
    }

    if (g_1526120[0xad] && !m_0c_1) {
        m_20 = NULL;
        m_numWords = 0;
        m_0c_1 = 1;
    }
}

static inline uint16_t Unk_BackgroundFlags(const Unk_VisBackground* pBackground)
{
    return Unk_IsRenderFrameJob() ? pBackground->m_120 : pBackground->m_11c;
}

// @func 0x00adcb10
void Unk_VisProbe::Probe(const Unk_VisBackground* pBackground, int mode, const Unk_Vec4f* pPos)
{
    RECON_ASSERT(pBackground, "pBackground", VIS_PROBE_FILE, "Probe", 0xdc);
    m_20 = NULL;
    m_found = 0;
    m_0c_1 = 1;
    m_numWords = 0;
    if (!(Unk_BackgroundFlags(pBackground) & 2))
        return;
    if (Unk_BackgroundFlags(pBackground) & 4)
        return;
    RECON_ASSERTF(!pBackground->m_pVisInfo || pBackground->m_pVisInfo->m_dictionarySize,
                  "!pBackground->GetVisInfo() || pBackground->GetVisInfo()->m_dictionarySize",
                  VIS_PROBE_FILE, "Probe", 0xe6, "Error: Bad visibility in level %s\n", pBackground->m_name);
    const Locator* pLoc = (const Locator*)(Unk_IsRenderFrameJob() ? pBackground->m_locB0 : pBackground->m_loc90);
    Decode(mode, pBackground->m_pVisInfo, pLoc, pPos, !(Unk_BackgroundFlags(pBackground) & 0x200));
}

// @func 0x00add2c0
// Empty in the image (a single ret); no callers.
void sub_0add2c0()
{
}
