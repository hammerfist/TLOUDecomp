// shared/src/ndlib/render/lighting/lightenv-mgr.cpp (TU 1309, 0xb22cd0..0xb2578a,
// 20 functions; 14 reconstructed here).  Reconstruction by o55-rnd-2.  Path from the assert
// strings (unique-cpp-path-string).
//
// Light environment manager: head-direction list (AddHeadInfoToList), per-list record
// counters, two debug printers that format a record's flag bytes into a stack buffer (the
// text is never used), and the light probe query queue (AddProbeQuery /
// GetProbeQueryResult, 4 slots, counters s_numLightProbeQueries / s_numLightProbeResults).
//
// Not reconstructed in this batch (claims released): CreateLightListBasingOnLightTable
// (0xb22f20), sub_0b23530 (1560 bytes), sub_0b23b50 (4406), sub_0b24d30 (537, job set-up),
// BatchLightProbeQueries (0xb24f50), CollectLightTreeNodeInfoStructure (0xb251f0).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/render.h"

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/lightenv-mgr.cpp";

// .bss of this TU [V 0xb25743, 0xb256b5, 0xb25620, 0xb25780].
Unk_LightProbeQuery  g_1961b90[4];
Unk_LightProbeResult g_1961bf0[4];
uint32_t             g_1961cb0;
uint32_t             g_1961cb4;

// @func 0x00b22cd0 sym=_ZL11sub_0b22cd0PcmPKcz
// @func 0x00b22d90 sym=_ZL11sub_0b22d90PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b22cd0, sub_0b22d90)

// @func 0x00b22eb0
void sub_0b22eb0(Unk_LightEnvMgr* pMgr)
{
    pMgr->m_00   = 0;
    pMgr->m_4c40 = -1.0f;
    pMgr->m_4c44 = 0;
}

// @func 0x00b22ed0
void sub_0b22ed0(Unk_LightEnvMgr* pMgr)
{
    pMgr->m_401c[0] = 0;
    pMgr->m_401c[1] = 0;
    pMgr->m_4028[0] = NULL;
    pMgr->m_4028[1] = NULL;
}

// @func 0x00b22f00
void sub_0b22f00(Unk_LightEnvMgr* pMgr, uint32_t index)
{
    pMgr->m_401c[index] = 0;
    pMgr->m_4028[index] = NULL;
}

// @func 0x00b24c90
void sub_0b24c90(Unk_LightEnvMgr* pMgr)
{
    pMgr->m_numHeadDirectionInfo = 0;
}

// @func 0x00b24ca0
uint32_t sub_0b24ca0(const Unk_LightEnvMgr* pMgr)
{
    return pMgr->m_numHeadDirectionInfo;
}

// @func 0x00b24cb0
void Unk_LightEnvMgr::AddHeadInfoToList(const Unk_HeadDirectionInfo* pInfo)
{
    RECON_ASSERT(m_numHeadDirectionInfo < 0x200, "m_numHeadDirectionInfo < kNumHeadDirectionInfo", kFile,
                 "AddHeadInfoToList", 0x3bb);
    m_headInfo[m_numHeadDirectionInfo] = *pInfo;
    m_numHeadDirectionInfo++;
}

// @func 0x00b25490
// Collects the light tree node info, then (debug flag g_1694450) formats the two flag bytes
// of every selected record of list 0; the formatted text is discarded (as in the image).
void sub_0b25490(Unk_LightEnvMgr* pMgr, void* a, uint32_t b)
{
    CollectLightTreeNodeInfoStructure(pMgr, a, b);
    if (!g_1694450)
        return;
    for (uint32_t i = 0; i < pMgr->m_401c[0]; ++i) {
        const Unk_LightEnvRec& rec = pMgr->m_4028[0][i];
        if (rec.m_38 >= 0x30000000) {
            const uint32_t flags = rec.m_18->m_30;
            char buf[0x28];
            sprintf(buf, "%.3f [%.3f]", (double)((float)(flags & 0xff) * 0.015625f),
                    (double)((float)((flags >> 8) & 0xff) / 255.0f));
        }
    }
}

// @func 0x00b25560
// Same formatting loop as sub_0b25490 without the collection step or the debug flag.
void sub_0b25560(Unk_LightEnvMgr* pMgr)
{
    for (uint32_t i = 0; i < pMgr->m_401c[0]; ++i) {
        const Unk_LightEnvRec& rec = pMgr->m_4028[0][i];
        if (rec.m_38 >= 0x30000000) {
            const uint32_t flags = rec.m_18->m_30;
            char buf[0x28];
            sprintf(buf, "%.3f [%.3f]", (double)((float)(flags & 0xff) * 0.015625f),
                    (double)((float)((flags >> 8) & 0xff) / 255.0f));
        }
    }
}

// @func 0x00b25620
void sub_0b25620()
{
    g_1961cb0 = 0;
}

// @func 0x00b25630
Unk_LightProbeResult GetProbeQueryResult(int32_t index)
{
    RECON_ASSERT(index < 4, "index < kMaxLightProbeQueries", kFile, "GetProbeQueryResult", 0x3ee);
    RECON_ASSERT((uint32_t)index < g_1961cb4, "index < s_numLightProbeResults", kFile,
                 "GetProbeQueryResult", 0x3ef);
    return g_1961bf0[index];
}

// @func 0x00b256f0
void AddProbeQuery(const Unk_Vec4f* pPos)
{
    RECON_ASSERT(g_1961cb0 < 3, "s_numLightProbeQueries < kMaxLightProbeQueries-1", kFile, "AddProbeQuery",
                 0x3f6);
    const __m128 pos = UnkR_Load(*pPos);
    Unk_LightProbeQuery& query = g_1961b90[g_1961cb0];
    query.m_pos[0] = _mm_cvtss_f32(pos);
    query.m_pos[1] = _mm_cvtss_f32(_mm_permute_ps(pos, 0x55));
    query.m_pos[2] = _mm_cvtss_f32(_mm_permute_ps(pos, 0xaa));
    query.m_10 = 0;
    g_1961cb0++;
}

// @func 0x00b25780
uint32_t sub_0b25780()
{
    return g_1961cb4;
}
