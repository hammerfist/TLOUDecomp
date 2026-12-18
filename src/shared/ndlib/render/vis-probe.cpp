// shared/src/ndlib/render/vis-probe.cpp (TU 1271, 0xadc0d0..0xadd2c1, 8 functions; 8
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
// sub_0adc2b0 (the probe positions) and CreateVisBits (one probe per background, optionally
// frozen, with a debug dump) added by render-30: all 8 functions of the TU are reconstructed.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"       // sub_0c6acc0, sub_0c812c0, Unk_AllocContext, g_1524a70, sub_0c84610
#include "unk/bound-frame.h"   // Locator
#include "unk/simd-vec.h"
#include "unk/corelib-memory.h"   // sub_0c81070
#include "unk/msg.h"           // sub_0c84640
#include "unk/ndlib-fx.h"      // g_179fe00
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
    // Q14: Select the locator in the argument list to match call setup.
    Decode(mode, pBackground->m_pVisInfo,
           (const Locator*)(Unk_IsRenderFrameJob() ? pBackground->m_locB0 : pBackground->m_loc90),
           pPos, !(Unk_BackgroundFlags(pBackground) & 0x200));
}

// File-local view (types INFERRED): the object at g_1524a70 +0x08 (declared as padding in
// unk/startup.h); slot +0x10 returns bool [V 0xadc48f].
class Unk_VisProbeGameMode
{
public:
    virtual bool vf_00();
    virtual void vf_08();
    virtual bool vf_10();
};

// Moves p onto the sphere of radius 1.25 around `center` when it lies farther out
// (|d|^2 > 1.5625) [V 0xadc4a3..0xadc557].
static inline void Unk_ClampToRadius(Unk_Vec4f& p, const Unk_Vec4f& center)
{
    const __m128 c = UnkR_Load(center);
    const __m128 d = _mm_sub_ps(UnkR_Load(p), c);
    const __m128 n = UnkV_Dot3(d, d);
    if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.5625f), n)))
        UnkR_Store(p, _mm_add_ps(c, _mm_mul_ps(_mm_mul_ps(d, UnkV_RecipNR(UnkV_SafeSqrt(n))), _mm_set1_ps(1.25f))));
}

// pos + normalize(dir) * near of a camera (a zero direction contributes nothing).
static inline __m128 Unk_NearPoint(__m128 pos, const Unk_RenderCamera* pCam)
{
    const __m128 dir = UnkR_Load(pCam->m_220);
    const __m128 n = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setzero_ps());
    return _mm_add_ps(pos, _mm_mul_ps(n, _mm_set1_ps(pCam->m_248)));
}

// The two positions of the parameter block (+0x00 camera, +0x10 alternative).
static inline Unk_Vec4f& Vp_Vec(Unk_VisProbeParams* p, int i) { return ((Unk_Vec4f*)p->m_00)[i]; }
static inline const Unk_Vec4f& Vp_Vec(const Unk_VisProbeParams* p, int i) { return ((const Unk_Vec4f*)p->m_00)[i]; }

// @func 0x00adc2b0
// m_00 = position of camera pA, m_10 = position of camera pB.  With pC set and debug byte
// g_1526120[0x72], both come from a local camera built from pC +0x910 (position) / +0x920
// (direction) with pA's near distance (0 without pA).  With neither camera the block is
// cleared.  Unless g_1526120[0x73] is set both points move to the near plane along the view
// direction; when the game-mode object's slot +0x10 says so and pC is set, both are pulled to
// within 1.25 of pC +0x900.  Byte 0x72 and 0x73 are tested through one 16-bit load (> 0xff).
// One of pA / pB NULL (not both) is dereferenced unchecked (original behaviour).
void sub_0adc2b0(Unk_VisProbeParams* pOut, void* pA, void* pB, const void* pC)
{
    const Unk_RenderCamera* pCamA = (const Unk_RenderCamera*)pA;
    const Unk_RenderCamera* pCamB = (const Unk_RenderCamera*)pB;
    const uint8_t* pOverride = (const uint8_t*)pC;
    Unk_RenderCamera cam;
    __m128 posB;
    if (pOverride != NULL && g_1526120[0x72]) {
        posB = UnkR_Load(*(const Unk_Vec4f*)(pOverride + 0x910));
        UnkR_Store(cam.m_230, posB);
        cam.m_220 = *(const Unk_Vec4f*)(pOverride + 0x920);
        cam.m_248 = pCamA != NULL ? pCamA->m_248 : 0.0f;
        pCamA = &cam;
        pCamB = &cam;
    } else {
        if (pCamA == NULL && pCamB == NULL) {
            memset(pOut, 0, sizeof(*pOut));
            return;
        }
        posB = UnkR_Load(pCamB->m_230);
    }
    UnkR_Store(Vp_Vec(pOut, 1), posB);
    const __m128 posA = UnkR_Load(pCamA->m_230);
    UnkR_Store(Vp_Vec(pOut, 0), posA);
    if (!g_1526120[0x73]) {
        UnkR_Store(Vp_Vec(pOut, 1), Unk_NearPoint(posB, pCamB));
        UnkR_Store(Vp_Vec(pOut, 0), Unk_NearPoint(posA, pCamA));
    }

    Unk_VisProbeGameMode* pMode = *(Unk_VisProbeGameMode**)g_1524a70.pad_08;
    const bool clamp = pMode->vf_10();
    if (pOverride != NULL && clamp) {
        Unk_ClampToRadius(Vp_Vec(pOut, 0), *(const Unk_Vec4f*)(pOverride + 0x900));
        Unk_ClampToRadius(Vp_Vec(pOut, 1), *(const Unk_Vec4f*)(pOverride + 0x900));
    }
}

// Reader side of the background manager's reader/writer word (+0x190) [V 0xadcd10..0xadcd4e].
static inline void Unk_VisReadLock(volatile int64_t* p)
{
    for (;;) {
        const int64_t cur = *p & 0x7fffffffffffffffLL;
        if (__sync_bool_compare_and_swap(p, cur, cur + 1))
            break;
    }
    __builtin_ia32_lfence();
}
static inline void Unk_VisReadUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, (int64_t)1);
}

// @func 0x00adcce0
// [N assert function name].  Probes every background (mode 1 forced by g_1526120[0x74]).
// `freeze` keeps a deep copy (m_paFrozenProbe, bits copied) that replaces the live probes on
// later frozen calls; an unfrozen call frees it.  Debug: g_1526120[0x7c] prints the positions,
// g_1526120[0x90] with mode 3 dumps the bits per background (only background
// *(int*)(g_1526120 + 0x20) when g_1526120[0x1b] is set), 20 words per line.
void Unk_VisBitsSet::CreateVisBits(uint32_t mode, const Unk_VisProbeParams* pParams, bool freeze)
{
    Unk_BackgroundMgr* pMgr = (Unk_BackgroundMgr*)g_179fe00;
    Unk_VisReadLock(&pMgr->m_190);
    const uint32_t numBackgrounds = pMgr->m_numBackgrounds;
    Unk_VisReadUnlock(&pMgr->m_190);
    if (g_1526120[0x74])
        mode = 1;

    if (!freeze && m_paFrozenProbe != NULL) {
        for (uint32_t i = 0; i < numBackgrounds; ++i) {
            if (m_paFrozenProbe[i].m_20 != NULL)
                sub_0c81070(m_paFrozenProbe[i].m_20);
        }
        if (m_paFrozenProbe != NULL)
            sub_0c81070(m_paFrozenProbe);
        m_paFrozenProbe = NULL;
    }

    const uint64_t size = (uint64_t)numBackgrounds * sizeof(Unk_VisProbe);
    Unk_AllocContext ctx = { 0x34 };
    m_paVisProbe = (Unk_VisProbe*)sub_0c812c0(size, &ctx, 0x10);
    for (int32_t i = 0; i != (int32_t)numBackgrounds; ++i) {
        Unk_VisReadLock(&pMgr->m_190);
        Unk_Background* pBg = pMgr->m_bgs[i];
        Unk_VisReadUnlock(&pMgr->m_190);
        m_paVisProbe[i].Probe((const Unk_VisBackground*)pBg, mode, (const Unk_Vec4f*)pParams);
    }

    if (freeze) {
        if (m_paFrozenProbe == NULL) {
            Unk_AllocContext ctx2 = { 8 };
            m_paFrozenProbe = (Unk_VisProbe*)sub_0c812c0(size, &ctx2, 0x10);
            RECON_ASSERT(m_paFrozenProbe, "m_paFrozenProbe", VIS_PROBE_FILE, "CreateVisBits", 0x112);
            RECON_ASSERT(m_paVisProbe, "m_paVisProbe", VIS_PROBE_FILE, "CreateVisBits", 0x113);
            memcpy(m_paFrozenProbe, m_paVisProbe, size);
            for (uint32_t i = 0; i < numBackgrounds; ++i) {
                uint32_t* pBits = m_paVisProbe[i].m_20;
                if (pBits != NULL && m_paVisProbe[i].m_numWords != 0) {
                    Unk_AllocContext ctx3 = { 8 };
                    m_paFrozenProbe[i].m_20 =
                        (uint32_t*)sub_0c812c0((uint64_t)m_paVisProbe[i].m_numWords * 4, &ctx3, 0x10);
                    RECON_ASSERT(m_paFrozenProbe[i].m_20, "m_paFrozenProbe[iBackground].m_visBits", VIS_PROBE_FILE,
                                 "CreateVisBits", 0x11c);
                    memcpy(m_paFrozenProbe[i].m_20, m_paVisProbe[i].m_20, m_paVisProbe[i].m_numWords * 4);
                } else {
                    m_paFrozenProbe[i].m_20 = pBits;
                }
            }
            if (m_paFrozenProbe != NULL)
                m_paVisProbe = m_paFrozenProbe;
        } else {
            m_paVisProbe = m_paFrozenProbe;
        }
    }

    if (g_1526120[0x7c]) {
        sub_0c84610(2);
        sub_0c84640("Camera Pos: (%.2f,%.2f,%.2f), Alt: (%.2f,%.2f,%.2f)\n", Vp_Vec(pParams, 0).m[0],
                    Vp_Vec(pParams, 0).m[1], Vp_Vec(pParams, 0).m[2], Vp_Vec(pParams, 1).m[0], Vp_Vec(pParams, 1).m[1],
                    Vp_Vec(pParams, 1).m[2]);
    }

    if (!g_1526120[0x90] || mode != 3)
        return;
    for (int32_t i = 0; i != (int32_t)numBackgrounds; ++i) {
        const Unk_VisProbe* pProbes = m_paVisProbe;
        Unk_VisReadLock(&pMgr->m_190);
        const Unk_Background* pBg = pMgr->m_bgs[i];
        Unk_VisReadUnlock(&pMgr->m_190);
        if (pBg->m_0f8 == NULL)
            continue;
        if (g_1526120[0x1b] && i != *(const int32_t*)(g_1526120 + 0x20))
            continue;
        const Unk_VisProbe* pProbe = &pProbes[i];
        const uint32_t* pBits = pProbe->m_20;
        if (pBits == NULL)
            continue;
        sub_0c84610(2);
        sub_0c84640("Background %2d (%2u W):", i, pProbe->m_numWords);
        const uint32_t numWords = pProbe->m_numWords;
        sub_0c84610(2);
        if (numWords != 0) {
            uint32_t j = 0;
            do {
                const uint32_t k = j;
                sub_0c84640(" %08x", pBits[k]);
                j = k + 1;
                if (j % 20 == 0 || j == pProbe->m_numWords) {
                    const bool last = (j == pProbe->m_numWords);
                    const char* indent = last ? "" : "                     ";
                    const bool oneLine = pProbe->m_numWords < 21;
                    sub_0c84610(2);
                    if (k == 19 || (oneLine && last))
                        sub_0c84640(" (%s)\n%s", pBg->m_108, indent);
                    else
                        sub_0c84640("\n%s", indent);
                }
                sub_0c84610(2);
            } while (j < pProbe->m_numWords);
        }
        sub_0c84640("\n");
    }
}

// @func 0x00add2c0
// Empty in the image (a single ret); no callers.
void sub_0add2c0()
{
}
