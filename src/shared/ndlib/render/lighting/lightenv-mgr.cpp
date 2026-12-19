// shared/src/ndlib/render/lighting/lightenv-mgr.cpp (TU 1309, 0xb22cd0..0xb2578a,
// 20 functions; all reconstructed here).  Reconstruction by o55-rnd-2.  Path from the assert
// strings (unique-cpp-path-string).
//
// Light environment manager: head-direction list (AddHeadInfoToList), per-list record
// counters, two debug printers that format a record's flag bytes into a stack buffer (the
// text is never used), and the light probe query queue (AddProbeQuery /
// GetProbeQueryResult, 4 slots, counters s_numLightProbeQueries / s_numLightProbeResults).
//
// Added by render-30: sub_0b24d30 (foreground light-env parameter block and pending probe
// queries), BatchLightProbeQueries (0xb24f50) and CollectLightTreeNodeInfoStructure (0xb251f0).
// Added by render-48: CreateLightListBasingOnLightTable (0xb22f20, the 0x70-byte light lists
// header and one block of point / spot / dir records for the 64 light-table slots) and
// sub_0b23530 (per-table conversion of the enabled lights).
//
// Added by render-44: sub_0b23b50 (4406 bytes; released by render-48, whose findings it
// completes).  It is the only caller of CreateLightListBasingOnLightTable and sub_0b24d30 and
// uses the assert function name 'CreateForegroundLightEnv' (lines 0x269, 0x2f9; the DB name stays
// a placeholder because the string may belong to an inlined callee).  The blockers render-48
// listed were cleared as follows: ProfileNugget / Unk_ProfileMarker / sub_0a86590 / sub_0a86600
// are declared in the new area header unk/profiling.h (copies of profile-cpu.cpp's local
// declarations); TU 1437's sub_0c22db0 / sub_0c22e70 / sub_0c22e80 and g_1aa0110 (a counter:
// reset / increment / read [V]) and mesh.cpp's sub_0b78db0 / sub_0b78e00 are declared in a
// render-44 section of unk/render.h; Unk_FgInstance stays opaque and the nine offsets used are
// read through file-local accessors (listed above the function).  Per instance [V]: bounding
// sphere from the box (+0x230 / +0x240) through the instance rows (+0x1b0..+0x1e0), or the joint
// entry m_54 of the object at +0x288 through its 4x4 matrix (w 0.25); light-env type (5 =
// cutscene when mode 3 and +0x2e8 has 0x20000100, else 4 / 3 from bits 0x80 / 0x20) in a zeroed
// 0x710-byte block; record flag bits from the env type, +0x2e8, the mesh pass flags, the TU 1437
// counter and the head-direction index (AddHeadInfoToList inlined, joint entry m_58); the
// ambient probe (sub_0b1f3f0 on g_1959d90) unless g_181a770[0x3f3] or the record projects small.
// File total: 20 functions, all reconstructed.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"          // Unk_JobHandle, sub_0c6acc0, Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/level.h"            // g_181a770
#include "unk/msg.h"              // sub_0c84640
#include "unk/render.h"
#include "unk/profiling.h"      // ProfileNugget, sub_0a86590 / sub_0a86600 (render-44)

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

// Game-interface byte +0x2e7d (g_1524a70.field_00), read by the light counting loops.
static inline bool Unk_LightEnvIface2e7d()
{
    return ((const uint8_t*)g_1524a70.field_00)[0x2e7d] != 0;
}

// Falloff radius of a light from its flags (bits 0-2) and m_38 (render-48) [V 0xb235f9..0xb236b6].
// Mode 1 multiplies by the Newton-refined reciprocal of 0.175 (hoisted out of the loop).
static inline float Unk_LightFalloffRadius(uint32_t flags, float v)
{
    switch (flags & 7) {
    case 1:
        return v * _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(0.175f)));
    case 2:
        return sqrtf(v) / 0.41833001375198364f;
    case 3:
        return powf(v, 0.3333333432674408f) / 0.559344470500946f;
    default:
        return 0.0f;
    }
}

// 1 / (r * r) with one Newton step, 0 for a zero radius [V 0xb23683..0xb236a9].
static inline float Unk_LightInvRadiusSq(float r)
{
    if (r == 0.0f)
        return 0.0f;
    return _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(r * r)));
}

// Lights of one background light table counted by CreateLightListBasingOnLightTable.
static inline uint32_t Unk_CountPointLights(const Unk_LightTreeData* pTable)
{
    uint32_t n = 0;
    const uint32_t count = pTable->m_10 & 0xffffff;
    for (uint32_t i = 0; i < count; ++i) {
        if (pTable->m_30[i].m_30 & 0x200)
            n += Unk_LightEnvIface2e7d() ? 0 : 1;
    }
    return n;
}
static inline uint32_t Unk_CountSpotLights(const Unk_LightTreeData* pTable)
{
    uint32_t n = 0;
    const uint32_t count = pTable->m_18 & 0xffffff;
    for (uint32_t i = 0; i < count; ++i)
        n += (pTable->m_40[i].m_30 >> 9) & 1;
    return n;
}

// @func 0x00b22f20
// 'CreateLightListBasingOnLightTable' [N].  Allocates the 0x70-byte light lists header of the
// manager, stores the record array of list `index`, counts the enabled lights of every light
// table of the 64 slots (a slot with a background counts only when sub_0a9b870(bg, mode) is
// true; only slots 0..31 add to header +0x24 / +0x28), allocates one block for all point,
// spot and dir records, fills the header's sun term from pEnv, converts every table with
// sub_0b23530 and asserts that the counts match.  Prints the counts with g_181a770[0x6dd].
void CreateLightListBasingOnLightTable(Unk_LightEnvMgr* pMgr, uint32_t count, Unk_LightEnvRec* pRecs,
                                       uint32_t index, const Unk_LightTreeSlot* pSlots,
                                       const Unk_LightEnv* pEnv, int32_t mode)
{
    Unk_AllocContext ctx = { 0x34 };
    pMgr->m_00 = (Unk_LightLists*)sub_0c81270(0x70, &ctx, 0x80);
    pMgr->m_401c[index] = count;
    pMgr->m_4028[index] = pRecs;
    pMgr->m_00->m_24 = 0;
    pMgr->m_00->m_28 = 0;

    uint32_t totalPointLights = 0;
    uint32_t totalSpotLights = 0;
    uint32_t totalDirLights = 0;
    for (uint32_t i = 0; i < 32; ++i) {
        const Unk_LightTreeData* pTable = pSlots[i].m_tree;
        if (pTable == NULL)
            continue;
        if (pSlots[i].m_bg != NULL && !sub_0a9b870(pSlots[i].m_bg, mode))
            continue;
        const uint32_t numPoint = Unk_CountPointLights(pTable);
        const uint32_t numSpot = Unk_CountSpotLights(pTable);
        const uint32_t numDir = pTable->m_1c & 0xffffff;
        totalSpotLights += numSpot;
        totalDirLights += numDir;
        totalPointLights += numPoint;
        pMgr->m_00->m_24 += numDir;
        pMgr->m_00->m_28 = 1;
    }
    for (uint32_t i = 32; i < 64; ++i) {
        const Unk_LightTreeData* pTable = pSlots[i].m_tree;
        if (pTable == NULL)
            continue;
        if (pSlots[i].m_bg != NULL && !sub_0a9b870(pSlots[i].m_bg, mode))
            continue;
        const uint32_t numPoint = Unk_CountPointLights(pTable);
        const uint32_t numSpot = Unk_CountSpotLights(pTable);
        totalDirLights += pTable->m_1c & 0xffffff;
        totalSpotLights += numSpot;
        totalPointLights += numPoint;
    }

    const uint32_t size = totalSpotLights * 0x40 + totalDirLights * 0x20 + totalPointLights * 0x30;
    pMgr->m_00->m_20 = size;
    uint8_t* pBlock = NULL;
    if (size != 0) {
        Unk_AllocContext ctx2 = { 0x34 };
        pBlock = (uint8_t*)sub_0c812c0(size, &ctx2, 0x80);
    }
    Unk_LightLists* pLists = pMgr->m_00;
    pLists->m_numPoint = totalPointLights;
    pLists->m_point = (Unk_PointLightRec*)pBlock;
    pLists->m_numSpot = totalSpotLights;
    pLists->m_spot = (Unk_SpotLightRec*)(pBlock + (uint64_t)totalPointLights * 0x30);
    pLists->m_numDir = totalDirLights;
    pLists->m_dir = (Unk_DirLightRec*)(pBlock + (uint64_t)totalPointLights * 0x30 + (uint64_t)totalSpotLights * 0x40);
    pLists->m_2c = (pLists->m_2c & ~1u) | (uint32_t)(g_181a770[0x3ee] ^ 1);
    pMgr->m_00->m_2c = (pMgr->m_00->m_2c & ~2u) | ((uint32_t)g_181a770[0x6d5] << 1);

    Unk_LightLists* pHdr = pMgr->m_00;
    __m128 sun;
    if (!(pHdr->m_2c & 1)) {
        UnkR_Store(pHdr->m_00, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sun = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    } else {
        const float scale = pEnv->m_000[3];
        UnkR_Store(pHdr->m_00, _mm_setr_ps(scale * pEnv->m_000[0], scale * pEnv->m_000[1],
                                           scale * pEnv->m_000[2], pEnv->m_040));
        const __m128 dir = _mm_setr_ps(pEnv->m_020[0], pEnv->m_020[1], pEnv->m_020[2], 0.0f);
        const __m128 n = _mm_mul_ps(dir, UnkV_RsqrtNR(UnkV_Dot3(dir, dir)));
        const float w = pEnv->m_044 > 1.0f ? pEnv->m_044 : 1.0f;
        sun = _mm_blend_ps(n, _mm_set1_ps(w), 8);
    }
    UnkR_Store(pHdr->m_10, sun);

    uint32_t iPointLight = 0;
    uint32_t iSpotLight = 0;
    uint32_t iDirLight = 0;
    pMgr->m_4c44 = 0;
    // The four bytes of +0x4c44 are the flag array of sub_0b23530 [V 0xb23323].
    uint8_t* pFlags = (uint8_t*)&pMgr->m_4c44;
    for (uint32_t i = 0; i < 32; ++i) {
        const Unk_LightTreeData* pTable = pSlots[i].m_tree;
        if (pTable == NULL)
            continue;
        if (pSlots[i].m_bg != NULL && !sub_0a9b870(pSlots[i].m_bg, mode))
            continue;
        sub_0b23530(pMgr->m_00, &iPointLight, &iSpotLight, &iDirLight, pTable, pFlags, pEnv);
    }
    for (uint32_t i = 32; i < 64; ++i) {
        const Unk_LightTreeData* pTable = pSlots[i].m_tree;
        if (pTable == NULL)
            continue;
        if (pSlots[i].m_bg != NULL && !sub_0a9b870(pSlots[i].m_bg, mode))
            continue;
        sub_0b23530(pMgr->m_00, &iPointLight, &iSpotLight, &iDirLight, pTable, pFlags, pEnv);
    }
    RECON_ASSERT(iPointLight == totalPointLights, "iPointLight == totalPointLights", kFile,
                 "CreateLightListBasingOnLightTable", 0x175);
    RECON_ASSERT(iSpotLight == totalSpotLights, "iSpotLight == totalSpotLights", kFile,
                 "CreateLightListBasingOnLightTable", 0x176);
    RECON_ASSERT(iDirLight == totalDirLights, "iDirLight == totalDirLights", kFile,
                 "CreateLightListBasingOnLightTable", 0x177);
    if (g_181a770[0x6dd]) {
        sub_0c84610(2);
        sub_0c84640("Point Lights: %3d\nSpot Lights:  %3d\nDir Lights:   %3d\n", totalPointLights,
                    totalSpotLights, totalDirLights);
    }
}

// @func 0x00b23530
// Appends the lights of one light table to the light lists at *pPoint / *pSpot / *pDir and
// advances the three indices.  Point lights need flag 0x200 and game-interface byte +0x2e7d
// clear; spot lights need flag 0x200; dir lights are all copied.  A spot light with flag
// 0x400 sets pFlags[bits 19-20 of its output flags].  The cosine of 0.5 * m_3c + m is
// evaluated twice when flag 0x100 is clear (as in the image).
void sub_0b23530(Unk_LightLists* pLists, uint32_t* pPoint, uint32_t* pSpot, uint32_t* pDir,
                 const Unk_LightTreeData* pTable, uint8_t* pFlags, const Unk_LightEnv* pEnv)
{
    uint32_t iPoint = *pPoint;
    for (uint32_t i = 0; i < (pTable->m_10 & 0xffffff); ++i) {
        const Unk_LightSrc& src = pTable->m_30[i];
        const uint32_t flags = src.m_30;
        if (!(flags & 0x200) || Unk_LightEnvIface2e7d())
            continue;
        Unk_PointLightRec& dst = pLists->m_point[iPoint];
        const float invRadiusSq = Unk_LightInvRadiusSq(Unk_LightFalloffRadius(flags, src.m_38));
        iPoint++;
        UnkR_Store(dst.m_color, _mm_setr_ps(src.m_00[0], src.m_00[1], src.m_00[2], src.m_38));
        UnkR_Store(dst.m_pos, _mm_setr_ps(src.m_0c[0], src.m_0c[1], src.m_0c[2], invRadiusSq));
        dst.m_flags = (dst.m_flags & 0xffe3fffc) | (flags & 3);
    }
    *pPoint = iPoint;

    uint32_t iSpot = *pSpot;
    for (uint32_t i = 0; i < (pTable->m_18 & 0xffffff); ++i) {
        const Unk_SpotLightSrc& src = pTable->m_40[i];
        const uint32_t flags = src.m_30;
        if (!(flags & 0x200))
            continue;
        Unk_SpotLightRec& dst = pLists->m_spot[iSpot];
        const float invRadiusSq = Unk_LightInvRadiusSq(Unk_LightFalloffRadius(flags, src.m_38));
        UnkR_Store(dst.m_color, _mm_setr_ps(src.m_00[0], src.m_00[1], src.m_00[2], src.m_38 * pEnv->m_10ac));
        UnkR_Store(dst.m_pos, _mm_setr_ps(src.m_0c[0], src.m_0c[1], src.m_0c[2], invRadiusSq));
        UnkR_Store(dst.m_30, _mm_setr_ps(src.m_18[0], src.m_18[1], src.m_18[2], src.m_44));
        dst.m_flags = (dst.m_flags & ~3u) | (flags & 3);
        dst.m_flags = (dst.m_flags & ~0x40000u) | ((uint32_t)((src.m_30 & 0x600) == 0x600) << 18);
        dst.m_flags = (dst.m_flags & ~0x180000u) | ((src.m_30 << 8) & 0x180000);
        const float halfAngle = 0.5f * src.m_3c;
        const float a = halfAngle < -src.m_40 ? -halfAngle : src.m_40;
        const float m = a > 0.0f ? a : 0.0f;
        const float c0 = cosf(halfAngle + (a - m));
        const float c1 = cosf(0.5f * src.m_3c + m);
        dst.m_28 = (src.m_30 & 0x100) ? 0.0f : 1.0f / (1.0f - cosf(0.5f * src.m_3c + m));
        iSpot++;
        dst.m_20 = 1.0f / (c0 - c1);
        dst.m_24 = -(c1 * dst.m_20);
        if (src.m_30 & 0x400)
            pFlags[(dst.m_flags >> 19) & 3] = 1;
    }
    *pSpot = iSpot;

    uint32_t iDir = *pDir;
    const uint32_t numDir = pTable->m_1c & 0xffffff;
    if (numDir != 0) {
        const Unk_LightSrc* pSrc = pTable->m_48;
        Unk_DirLightRec* pOut = pLists->m_dir;
        for (uint32_t i = 0; i < numDir; ++i) {
            UnkR_Store(pOut[iDir + i].m_00, _mm_setr_ps(pSrc[i].m_00[0], pSrc[i].m_00[1], pSrc[i].m_00[2], pSrc[i].m_38));
            UnkR_Store(pOut[iDir + i].m_10, _mm_setr_ps(pSrc[i].m_18[0], pSrc[i].m_18[1], pSrc[i].m_18[2], 0.0f));
        }
        iDir += numDir;
    }
    *pDir = iDir;
}

// ---- sub_0b23b50 (render-44) ----

// File-local overlays (only this TU touches them).
// 0x70-byte block built by sub_0b23b50 and passed to sub_0b24d30 as its (unused) fourth and its
// p08 argument [V alloc 0xb23ba6, stores 0xb23bc7..0xb23f55].  Field roles INFERRED.
struct Unk_FgLightEnvBlock
{
    Unk_Vec4f m_00;             // +0x00 camera +0x230 (position) [V 0xb23c0a]
    Unk_Vec4f m_10[2];          // +0x10 two light directions [V 0xb23ed3]
    Unk_Vec4f m_30;             // +0x30 (env +0x50, +0x54, +0x58, 0) [V 0xb23f27]
    Unk_Vec4f m_40;             // +0x40 (env +0xa0, +0xa4, +0xa8, 0) [V 0xb23f55]
    uint32_t  m_50;             // +0x50 env +0x5c [V 0xb23f02]
    uint32_t  m_54;             // +0x54 env +0xac [V 0xb23f0b]
    uint32_t  m_58;             // +0x58 env +0x100 [V 0xb23bd0]
    uint32_t  m_5c;             // +0x5c argument 8 [V 0xb23bdf]
    uint8_t   m_60;             // +0x60 g_181a770[0x6d4] [V 0xb23bc7]
    uint8_t   m_61;             // +0x61 g_181a770[0x6d8] [V 0xb23bd9]
    uint8_t   m_62;             // +0x62 g_181a770[0x6d5] [V 0xb23bdc]
    uint8_t   pad_63[0xd];
};

// Per-instance light env: 0x710 bytes [V imul 0x710 at 0xb240a7], zeroed at allocation; its
// first 0x6c0 bytes are the shared Unk_LightEnvState (flags +0x30).  The tail is not touched here.
struct Unk_FgLightEnvSlot
{
    Unk_LightEnvState m_state;
    uint8_t           pad_6c0[0x710 - sizeof(Unk_LightEnvState)];
};
static_assert(sizeof(Unk_FgLightEnvSlot) == 0x710, "stride 0x710");
static_assert(sizeof(Unk_FgLightEnvBlock) == 0x70, "allocated 0x70");

// Node of the list returned by sub_0afbfe0 [V 0xb23fa0, 0xb24b50..0xb24b68].
struct Unk_FgLightNode
{
    uint32_t         m_00;
    uint32_t         pad_04;
    uint32_t         m_08;
    uint32_t         pad_0c;
    Unk_FgLightNode* m_10;      // next
};

// Object at Unk_FgInstance +0x288 [V 0xb2426f..0xb243a4]: an array of 0x30-byte 3x4 matrices
// (+0x30, count +0x50), two indices into it (+0x54, +0x58) and a 4x4 matrix (+0x38).
// INFERRED: skeleton joint transforms; entry +0x54 positions the instance, entry +0x58 gives the
// head directions.
struct Unk_FgJointRef
{
    uint8_t          pad_00[0x30];
    float          (*m_30)[12];
    const Unk_Mat44* m_38;
    uint8_t          pad_40[0x10];
    int32_t          m_50;
    int32_t          m_54;
    int32_t          m_58;
};

// Unk_FgInstance is opaque (unk/foreground.h); the offsets this function touches [V]:
//   +0x1a0 Unk_NgenMesh (embedded; rows +0x1b0..+0x1e0 = its +0x10..+0x40, used as the instance
//          matrix), +0x230 / +0x240 bounding box corners, +0x254 light-env type (u32),
//   +0x288 Unk_FgJointRef*, +0x2a0 light env pointer, +0x2e8 u64 flags.
static inline uint8_t* Unk_FgBytes(Unk_FgInstance* p) { return reinterpret_cast<uint8_t*>(p); }
static inline __m128 Unk_FgLoad(Unk_FgInstance* p, uint32_t off)
{
    return _mm_loadu_ps(reinterpret_cast<const float*>(Unk_FgBytes(p) + off));
}
static inline uint32_t Unk_FgFlags2e8(Unk_FgInstance* p)
{
    const uint64_t f = *reinterpret_cast<const uint64_t*>(Unk_FgBytes(p) + 0x2e8);
    return (uint32_t)((f >> 32) | f);
}

// Rotation quaternion about `axis` (w = 0) by twice `half`, normalised with Dot4 / RsqrtNR.
static inline __m128 Unk_QuatAxisHalfAngle(__m128 axis, float half)
{
    __m128 q = _mm_mul_ps(UnkV_Splat0(_mm_set_ss(sinf(half))), axis);
    q = _mm_blend_ps(_mm_permute_ps(_mm_set_ss(cosf(half)), 0x24), q, 7);
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}
// v rotated by the unit quaternion q (cross products through permute 9).
static inline __m128 Unk_QuatRotate(__m128 q, __m128 v)
{
    const __m128 t  = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 9), q), _mm_mul_ps(v, _mm_permute_ps(q, 9)));
    const __m128 pt = _mm_permute_ps(t, 9);
    const __m128 a  = _mm_mul_ps(UnkV_Splat3(q), pt);
    const __m128 c  = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(pt, 9)),
                                                _mm_permute_ps(_mm_mul_ps(q, t), 9)), 9);
    const __m128 s  = _mm_add_ps(a, c);
    return _mm_add_ps(v, _mm_add_ps(s, s));
}
// rows[0] * p.x + rows[1] * p.y + rows[2] * p.z + rows[3] * p.w.
static inline __m128 Unk_RowsTimes(__m128 p, __m128 r0, __m128 r1, __m128 r2, __m128 r3)
{
    __m128 t = _mm_add_ps(_mm_mul_ps(r0, UnkV_Splat0(p)), _mm_mul_ps(r1, UnkV_Splat1(p)));
    t = _mm_add_ps(_mm_mul_ps(r2, UnkV_Splat2(p)), t);
    return _mm_add_ps(_mm_mul_ps(r3, UnkV_Splat3(p)), t);
}
// Origin of a 4x4 row matrix: 0 * r0 + 0 * r1 + 0 * r2 + r3 (the zero products are kept).
static inline __m128 Unk_RowsOrigin(const __m128 r[4])
{
    const __m128 z = _mm_setzero_ps();
    __m128 t = _mm_add_ps(_mm_mul_ps(r[0], z), _mm_mul_ps(r[1], z));
    t = _mm_add_ps(_mm_mul_ps(r[2], z), t);
    return _mm_add_ps(t, r[3]);
}
// Lane 0 = Newton-Raphson refined reciprocal of x lane 0; lanes 1..3 = rcpps(x).
static inline __m128 Unk_RecipNRss(__m128 x)
{
    const __m128 r = _mm_rcp_ps(x);
    __m128 t = _mm_add_ss(_mm_mul_ps(r, x), _mm_set_ss(-1.0f));
    t = _mm_sub_ss(_mm_setzero_ps(), t);
    return _mm_add_ss(r, _mm_mul_ss(r, t));
}

// @func 0x00b23b50
// Assert function name 'CreateForegroundLightEnv' [N 0xb2477f, 0xb24be1] (the DB name is kept a
// placeholder: the string may come from an inlined callee).  Only caller sub_0a8ecb0.
// Builds the light env of every foreground instance of pList: the 0x70-byte parameter block
// (camera position, two light directions from the camera direction rotated by env angles in
// degrees), one 0x40-byte record per instance, one 0x710-byte zeroed light env per instance
// (type in bits 22-25 of +0x30), the node pairs of sub_0afbfe0's lists; then the light lists
// (CreateLightListBasingOnLightTable, mode 0) and sub_0b24d30.
void sub_0b23b50(Unk_LightEnvMgr* pMgr, const Unk_FgInstanceList* pList, const Unk_LightTreeSlot* pSlots,
                 const Unk_LightEnv* pEnv, const Unk_RenderCamera* pCam, uint32_t index, int32_t mode,
                 uint32_t arg7, bool flag)
{
    const uint8_t* env = reinterpret_cast<const uint8_t*>(pEnv);

    Unk_AllocContext ctxBlock = { 0x34 };
    Unk_FgLightEnvBlock* pBlock = static_cast<Unk_FgLightEnvBlock*>(sub_0c81270(0x70, &ctxBlock, 0x80));
    pBlock->m_60 = g_181a770[0x6d4];
    pBlock->m_58 = pEnv->m_100;
    pBlock->m_61 = g_181a770[0x6d8];
    pBlock->m_62 = g_181a770[0x6d5];
    pBlock->m_5c = arg7;
    pBlock->m_00 = pCam->m_230;

    // Light directions: the camera direction turned about the camera up by the yaw (env +0x88 /
    // +0xd8, degrees), then about (up x result) by the pitch (env +0x84 / +0xd4), negated.
    for (int i = 0; i < 2; ++i) {
        const float* pPitch = reinterpret_cast<const float*>(i ? env + 0xd4 : env + 0x84);
        const float* pYaw   = reinterpret_cast<const float*>(i ? env + 0xd8 : env + 0x88);
        const __m128 up0   = _mm_blend_ps(_mm_setzero_ps(), UnkR_Load(pCam->m_210), 7);
        const float  pitch = *pPitch;
        const __m128 dir   = UnkR_Load(pCam->m_220);

        const __m128 q1 = Unk_QuatAxisHalfAngle(up0, 0.0174532924f * *pYaw * 0.5f);
        const __m128 d1 = Unk_QuatRotate(q1, dir);

        const __m128 up = UnkR_Load(pCam->m_210);
        __m128 axis = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(up, 9), d1), _mm_mul_ps(up, _mm_permute_ps(d1, 9)));
        axis = _mm_permute_ps(_mm_blend_ps(axis, _mm_setzero_ps(), 8), 0xc9);

        const __m128 q2 = Unk_QuatAxisHalfAngle(axis, pitch * -0.0174532924f * 0.5f);
        UnkR_Store(pBlock->m_10[i], _mm_sub_ps(_mm_setzero_ps(), Unk_QuatRotate(q2, d1)));
    }

    pBlock->m_50 = *reinterpret_cast<const uint32_t*>(env + 0x5c);
    pBlock->m_54 = *reinterpret_cast<const uint32_t*>(env + 0xac);
    {
        const float* f = reinterpret_cast<const float*>(env);
        UnkR_Store(pBlock->m_30, _mm_setr_ps(f[0x50 / 4], f[0x54 / 4], f[0x58 / 4], 0.0f));
        UnkR_Store(pBlock->m_40, _mm_setr_ps(f[0xa0 / 4], f[0xa4 / 4], f[0xa8 / 4], 0.0f));
    }

    pMgr->m_numHeadDirectionInfo = 0;
    if (!pList)
        return;

    const uint32_t numItems = pList->m_count;
    uint32_t numNodes = 0;
    for (uint32_t i = 0; i < pList->m_count; ++i)
        for (Unk_FgLightNode* n = static_cast<Unk_FgLightNode*>(sub_0afbfe0(pList->m_items[i])); n; n = n->m_10)
            numNodes++;

    Unk_AllocContext ctxRecs = { 0x34 };
    Unk_LightEnvRec* pRecs = static_cast<Unk_LightEnvRec*>(sub_0c812c0((uint64_t)numItems << 6, &ctxRecs, 0x80));
    Unk_Vec4f* pPairs = NULL;
    if (numNodes) {
        Unk_AllocContext ctxPairs = { 0x34 };
        pPairs = static_cast<Unk_Vec4f*>(sub_0c812c0((uint64_t)numNodes << 4, &ctxPairs, 0x80));
    }
    if (mode == 3 && flag)
        sub_0c22db0(&g_1aa0110);

    Unk_AllocContext ctxEnvs = { 0x34 };
    Unk_FgLightEnvSlot* pEnvs = new (&ctxEnvs, 0x80) Unk_FgLightEnvSlot[(int32_t)pList->m_count]();

    for (uint32_t i = 0; i < pList->m_count; ++i) {
        Unk_FgInstance* pInst = pList->m_items[i];
        const uint32_t f = Unk_FgFlags2e8(pInst);
        uint32_t type;
        if (mode == 3 && (f & 0x20000100))
            type = 0x1400000;                                   // 5: cutscene [N assert below]
        else if ((int8_t)f < 0)
            type = 0x1000000;                                   // 4
        else
            type = (f & 0x20) ? 0x1000000 : 0xc00000;           // 4 / 3
        Unk_LightEnvState* pState = &pEnvs[i].m_state;
        pState->m_30 = (pState->m_30 & 0xfc3fffff) | type;
        *reinterpret_cast<Unk_LightEnvState**>(Unk_FgBytes(pInst) + 0x2a0) = pState;
        *reinterpret_cast<uint32_t*>(Unk_FgBytes(pInst) + 0x254) = (pState->m_30 >> 22) & 0xf;
    }

    // INFERRED: a scoped CPU profile marker in the source (closed after the count assert).
    static ProfileNugget s_lightEnvCalcNugget(0x16, (void*)"LightEnvCalc");
    Unk_ProfileMarker* pMarker = sub_0a86590(&s_lightEnvCalcNugget);

    uint32_t validNumItem = 0;
    uint32_t pairIndex = 0;
    if (pList->m_count != 0) {
        const __m128 recip20 = Unk_RecipNRss(_mm_set1_ps(20.0f));
        do {
            Unk_FgInstance* pInst = pList->m_items[validNumItem];
            const __m128 w1   = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            const __m128 bmin = _mm_blend_ps(w1, Unk_FgLoad(pInst, 0x230), 7);
            const __m128 bmax = _mm_blend_ps(w1, Unk_FgLoad(pInst, 0x240), 7);
            const __m128 i0 = Unk_FgLoad(pInst, 0x1b0);
            const __m128 i1 = Unk_FgLoad(pInst, 0x1c0);
            const __m128 i2 = Unk_FgLoad(pInst, 0x1d0);
            const __m128 i3 = Unk_FgLoad(pInst, 0x1e0);
            const Unk_FgJointRef* pJoints = *reinterpret_cast<Unk_FgJointRef* const*>(Unk_FgBytes(pInst) + 0x288);
            Unk_LightEnvState* pState = *reinterpret_cast<Unk_LightEnvState* const*>(Unk_FgBytes(pInst) + 0x2a0);
            const Unk_NgenMesh* pMesh = reinterpret_cast<const Unk_NgenMesh*>(Unk_FgBytes(pInst) + 0x1a0);

            // Bounding sphere: box centre through the instance rows, w = half the diagonal.
            const __m128 c = _mm_mul_ps(_mm_add_ps(bmin, bmax), _mm_set1_ps(0.5f));
            const __m128 d = _mm_sub_ps(bmax, bmin);
            const __m128 wc = _mm_blend_ps(Unk_RowsTimes(c, i0, i1, i2, i3), c, 8);
            const __m128 r = _mm_mul_ps(UnkV_SafeSqrt(UnkV_Dot3(d, d)), _mm_set1_ps(0.5f));
            __m128 pos = _mm_shuffle_ps(wc, _mm_shuffle_ps(r, wc, 0xe7), 0x24);

            const float* pHeadJoint = NULL;     // entry m_58
            __m128 jointRows[4];
            const __m128* pJointRows = NULL;
            if (pJoints) {
                const int32_t i54 = pJoints->m_54;
                const int32_t i58 = pJoints->m_58;
                const float* pEntry = NULL;
                if (i54 >= 0 && i54 < pJoints->m_50)
                    pEntry = pJoints->m_30[i54];
                pHeadJoint = NULL;
                if (i58 >= 0 && i58 < pJoints->m_50)
                    pHeadJoint = pJoints->m_30[i58];
                if (i54 >= 0 && pEntry && pJoints->m_38) {
                    // Entry (3x4, rows at +0 / +0x10 / +0x20) transposed to 4x4 with (0,0,0,1)
                    // completed, times the 4x4 matrix m_38, times the instance rows.
                    const __m128 t0 = _mm_setr_ps(pEntry[0], pEntry[4], pEntry[8], 0.0f);
                    const __m128 t1 = _mm_setr_ps(pEntry[1], pEntry[5], pEntry[9], 0.0f);
                    const __m128 t2 = _mm_setr_ps(pEntry[2], pEntry[6], pEntry[10], 0.0f);
                    const __m128 t3 = _mm_setr_ps(pEntry[3], pEntry[7], pEntry[11], 1.0f);
                    const Unk_Mat44& m = *pJoints->m_38;
                    for (int k = 0; k < 4; ++k)
                        jointRows[k] = Unk_RowsTimes(Unk_RowsTimes(m.row[k].m, t0, t1, t2, t3), i0, i1, i2, i3);
                    pJointRows = jointRows;
                    pos = _mm_blend_ps(Unk_RowsOrigin(jointRows), _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.25f), 8);
                }
            }

            Unk_LightEnvRec* pRec = &pRecs[(int32_t)validNumItem];
            pRec->m_18 = pState;
            pRec->m_38 = (pRec->m_38 & 0xfffffff) | ((pState->m_30 << 6) & 0xf0000000);
            UnkR_Store(pRec->m_00, pos);
            *reinterpret_cast<float*>(pRec->pad_10) = sub_0afc110(pInst);       // +0x10
            pRec->m_38 = (pRec->m_38 & 0xfeffffff) | ((Unk_FgFlags2e8(pInst) << 17) & 0x1000000);
            const uint32_t meshFlags = sub_0b78db0(pMesh, 0) | sub_0b78e00(pMesh, 0);
            pRec->m_38 = (pRec->m_38 & 0xfdfe01ff) | ((uint32_t)((meshFlags & 0x20000100) != 0) << 25);

            if (mode == 3 && (meshFlags & 0x20000100) && flag) {
                RECON_ASSERT((pState->m_30 & 0x3c00000) == 0x1400000,
                             "pLightEnv->m_lightEnvType == kCutsceneLightEnv", kFile,
                             "CreateForegroundLightEnv", 0x269);
                pRec->m_38 = (pRec->m_38 & 0xfffe01ff) | ((sub_0c22e80(&g_1aa0110) << 9) & 0x1fe00);
                sub_0c22e70(&g_1aa0110);
            }

            if (meshFlags & 0x200) {
                pRec->m_38 |= 0x800000;
                pRec->m_38 = (pRec->m_38 & 0xfffffe00) | (pMgr->m_numHeadDirectionInfo & 0x1ff);
                // Head directions: columns 2 and 1 of the joint entry through the instance rows
                // (w ignored); default (0, -1, 0, 0) for both.
                __m128 h0 = _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f);
                __m128 h1 = h0;
                if (pHeadJoint) {
                    const __m128 z = _mm_mul_ps(_mm_setzero_ps(), i3);
                    __m128 a = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(pHeadJoint[1]), i0),
                                          _mm_mul_ps(_mm_set1_ps(pHeadJoint[5]), i1));
                    a = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(pHeadJoint[9]), i2), a);
                    __m128 b = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(pHeadJoint[2]), i0),
                                          _mm_mul_ps(_mm_set1_ps(pHeadJoint[6]), i1));
                    b = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(pHeadJoint[10]), i2), b);
                    h1 = _mm_add_ps(z, a);
                    h0 = _mm_add_ps(z, b);
                }
                Unk_HeadDirectionInfo info;
                UnkR_Store(info.m_00, h0);
                UnkR_Store(info.m_10, h1);
                pMgr->AddHeadInfoToList(&info);     // inlined in the image (assert line 0x3bb)
            } else {
                pRec->m_38 &= 0xff7ffe00;
            }

            // Ambient probe lookup unless disabled by g_181a770[0x3f3] or the record projects
            // smaller than w / 100 (record w = radius, scaled by 1280 * m_244 / clip w).
            bool skipProbe = false;
            if (!g_181a770[0x3f3]) {
                const __m128 v = UnkR_Load(pRec->m_00);
                __m128 clip = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(v), pCam->m_0c0.row[0].m),
                                         _mm_mul_ps(UnkV_Splat1(v), pCam->m_0c0.row[1].m));
                clip = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), pCam->m_0c0.row[2].m), clip);
                clip = _mm_add_ps(clip, pCam->m_0c0.row[3].m);
                if (_mm_cvtss_f32(_mm_permute_ps(clip, 0xe7)) > 0.0f) {
                    const __m128 s = _mm_shuffle_ps(_mm_shuffle_ps(clip, v, 0x33), v, 0xe2);   // (v.w, w, v.z, v.w)
                    const __m128 x = _mm_mul_ps(UnkV_Splat3(clip), UnkV_Splat0(_mm_set_ss(1.0f / pCam->m_244)));
                    const __m128 k = _mm_insert_ps(Unk_RecipNRss(x), recip20, 0x10);
                    const __m128 e = _mm_mul_ps(_mm_mul_ps(s, k), _mm_setr_ps(1280.0f, 0.2f, 0.0f, 0.0f));
                    if (_mm_cvtss_f32(_mm_movehdup_ps(e)) > _mm_cvtss_f32(e))
                        skipProbe = true;
                }
            }
            Unk_AmbientCube* pCube;
            uint32_t found;
            if (skipProbe) {
                pCube = NULL;
                found = 1;
            } else {
                Unk_Vec4f probePos = pRec->m_00;
                if (pJointRows)
                    UnkR_Store(probePos, Unk_RowsOrigin(pJointRows));
                found = sub_0b1f3f0(&g_1959d90, const_cast<Unk_LightTreeSlot*>(pSlots), &probePos, &pCube,
                                    (pRec->m_38 & 0x1000000) >> 24);
            }
            *reinterpret_cast<Unk_AmbientCube**>(pRec->pad_20) = pCube;        // +0x20
            pRec->m_38 = (found << 27) + (pRec->m_38 & 0xf3ffffff) + 0x4000000;
            *reinterpret_cast<uint64_t*>(&pRec->m_28) = 0;

            if (sub_0afbfe0(pInst)) {
                uint32_t k = 0;
                for (Unk_FgLightNode* n = static_cast<Unk_FgLightNode*>(sub_0afbfe0(pInst)); n; n = n->m_10) {
                    uint32_t* pPair = reinterpret_cast<uint32_t*>(&pPairs[pairIndex + k]);
                    k++;
                    pPair[0] = n->m_00;
                    pPair[1] = n->m_08;
                }
                pRec->m_28 = pairIndex;
                pRec->m_2c = k;
                pairIndex = k + pairIndex;
            }
            validNumItem++;
        } while (validNumItem < pList->m_count);
    }

    RECON_ASSERT(validNumItem == numItems, "validNumItem == numItems", kFile, "CreateForegroundLightEnv", 0x2f9);
    sub_0a86600(pMarker);

    CreateLightListBasingOnLightTable(pMgr, numItems, pRecs, index, pSlots, pEnv, 0);
    sub_0b24d30(pMgr, numItems, sub_0c22e80(&g_1aa0110), pBlock, pPairs, pRecs,
                reinterpret_cast<const uint8_t*>(pBlock), pEnv);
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
    Unk_HeadDirectionInfo& info = m_headInfo[m_numHeadDirectionInfo];
    info.m_00 = pInfo->m_00;
    info.m_10 = pInfo->m_10;
    m_numHeadDirectionInfo++;
}

// @func 0x00b24d30
// Builds the 0xc0-byte foreground light-env parameter block from the manager, the light env
// and the render options, starts CreateForegroundLightEnvsList, then evaluates the pending
// light probe queries (g_1961b90, results into g_1961bf0) and clears their count.
void sub_0b24d30(Unk_LightEnvMgr* pMgr, uint32_t count, uint32_t c, void* unused, Unk_Vec4f* p28,
                 Unk_LightEnvRec* pRecs, const uint8_t* p08, const Unk_LightEnv* pEnv)
{
    (void)unused;
    Unk_AllocContext ctx = { 0x34 };
    Unk_ForegroundLightEnvParams* p = (Unk_ForegroundLightEnvParams*)sub_0c81190(0xc0, &ctx);
    p->m_00 = (const uint8_t*)pMgr->m_00;
    p->m_08 = p08;
    p->m_10 = pRecs;
    p->m_18 = pMgr->m_numProbeTree;
    p->m_20 = pMgr->m_probeTrees;
    p->m_28 = p28;
    const float a = pEnv->m_104;
    p->m_30 = a + a;
    const float ta = (1.0f - a) + (1.0f - a);
    p->m_34 = 1.0f < ta ? 1.0f : ta;
    const float b = pEnv->m_110;
    p->m_38 = b + b;
    const float tb = (1.0f - b) + (1.0f - b);
    p->m_3c = 1.0f < tb ? 1.0f : tb;
    p->m_40 = pEnv->m_108;
    p->m_44 = pEnv->m_114;
    p->m_48[0] = pEnv->m_118[0];
    p->m_48[1] = pEnv->m_118[1];
    p->m_50[0] = pEnv->m_120[0];
    p->m_50[1] = pEnv->m_120[1];
    p->m_58 = pEnv->m_100;
    p->m_5c = pEnv->m_10a8;
    p->m_60 = g_181a770[0x3f0];
    p->m_64 = c;
    p->m_68 = pMgr->m_headInfo;
    p->m_70 = pEnv->m_10d4;
    p->m_74 = g_181a770[0x6e7];
    p->m_78 = *(const uint32_t*)(g_181a770 + 0x740);
    p->m_90 = pEnv->m_128;
    UnkR_Store(p->m_a0, _mm_setr_ps(pEnv->m_13c, pEnv->m_138, pEnv->m_140, 1.0f));
    UnkR_Store(p->m_b0, _mm_setr_ps(pEnv->m_144, pEnv->m_148, 0.0f, 0.0f));
    CreateForegroundLightEnvsList(count, p);

    if (g_1961cb0 != 0) {
        Unk_Vec4f row2;
        Unk_Vec4f row1;
        Unk_Vec4f row0;
        UnkR_Store(row0, _mm_setzero_ps());
        UnkR_Store(row1, _mm_setzero_ps());
        UnkR_Store(row2, _mm_setr_ps(0.0f, 0.7f, 0.7f, 0.0f));
        sub_0c23080(g_1961cb0, g_1961b90, g_1961bf0, pMgr->m_numProbeTree, pMgr->m_probeTrees, &row0, &row1,
                    &row2, pEnv->m_10d4);
        g_1961cb0 = 0;
    }
}

// @func 0x00b24f50
// 'BatchLightProbeQueries' [N].  Evaluates numQueries queries into a stack array (rows from the
// light env's 3x3 at +0x8c4, -1 in the first row's w) and copies each result to the query's
// output pointer (+0x10).  With a counter: set to numQueries first, decremented per result.
void BatchLightProbeQueries(void* pArg0, Unk_LightProbeQuery* pQueries, uint64_t numQueries, void* pLightEnv,
                            Unk_JobHandle* pCounter, float f)
{
    Unk_LightEnvMgr* pMgr = (Unk_LightEnvMgr*)pArg0;
    const Unk_LightEnv* pEnv = (const Unk_LightEnv*)pLightEnv;
    const float* m = pEnv->m_8c4;
    const __m128 r0 = _mm_setr_ps(m[0], m[1], m[2], -1.0f);
    const __m128 r1 = _mm_setr_ps(m[3], m[4], m[5], 0.0f);
    const __m128 r2 = _mm_setr_ps(m[6], m[7], m[8], 0.0f);
    RECON_ASSERT(numQueries, "numQueries", kFile, "BatchLightProbeQueries", 0x354);
    Unk_LightProbeResult results[numQueries] __attribute__((aligned(16)));
    if (pCounter != NULL) {
        __atomic_store_n(&pCounter->field_20, numQueries, __ATOMIC_SEQ_CST);
        sub_0c6a820(pCounter, (int64_t)numQueries);
    }
    Unk_Vec4f row0;
    Unk_Vec4f row1;
    Unk_Vec4f row2;
    UnkR_Store(row0, r0);
    UnkR_Store(row1, r1);
    UnkR_Store(row2, r2);
    sub_0c23080(numQueries, pQueries, results, pMgr->m_numProbeTree, pMgr->m_probeTrees, &row0, &row1, &row2,
                f * pEnv->m_10d4);
    for (uint64_t i = 0; i < numQueries; ++i) {
        *(Unk_LightProbeResult*)pQueries[i].m_10 = results[i];
        if (pCounter != NULL) {
            const int64_t left = (int64_t)__sync_fetch_and_add(&pCounter->field_20, (uint64_t)-1) - 1;
            sub_0c6a820(pCounter, left);
        }
    }
}

// Flags of a background for the current frame (render-frame copy inside a render job).
static inline uint16_t Unk_LightEnvBgFlags(const Unk_Background* pBg)
{
    Unk_c6acc0_out info;
    const bool render = sub_0c6acc0(&info) && info.field_38 < 0;
    return *(const uint16_t*)(render ? &pBg->m_120 : &pBg->m_11c);
}

// @func 0x00b251f0
// 'CollectLightTreeNodeInfoStructure' [N].  Rebuilds the probe-tree table from the 32 slots
// of `a`: a slot counts when its background is visible (flag 2), not hidden (flag 4), not
// excluded (flag 0x400 when b != 0, else 0x200) and its light tree has nodes and its three
// pointers.  The three flag reads happen before any test (as in the image).
void CollectLightTreeNodeInfoStructure(Unk_LightEnvMgr* pMgr, void* a, uint32_t b)
{
    const Unk_LightTreeSlot* pSlots = (const Unk_LightTreeSlot*)a;
    const uint16_t mask = b != 0 ? 0x400 : 0x200;
    pMgr->m_numProbeTree = 0;
    pMgr->m_4018 = 0;
    for (uint32_t i = 0; i < 32; ++i) {
        const Unk_LightTreeData* pTree = pSlots[i].m_tree;
        if (pTree == NULL)
            continue;
        const Unk_Background* pBg = pSlots[i].m_bg;
        if (pBg == NULL)
            continue;
        const uint16_t f1 = Unk_LightEnvBgFlags(pBg);
        const uint16_t f2 = Unk_LightEnvBgFlags(pBg);
        const uint16_t f3 = Unk_LightEnvBgFlags(pBg);
        if ((f1 & mask) || (f2 & 4) || !(f3 & 2))
            continue;
        if ((pTree->m_24 & 0xffffff) == 0 || pTree->m_78 == NULL || pTree->m_80 == NULL || pTree->m_70 == NULL)
            continue;
        RECON_ASSERT(pMgr->m_numProbeTree < 0x20, "m_numProbeTree < kNumProbeTrees", kFile,
                     "CollectLightTreeNodeInfoStructure", 0x395);
        const uint32_t index = pMgr->m_numProbeTree;
        Unk_c6acc0_out info;
        const bool render = sub_0c6acc0(&info) && info.field_38 < 0;
        const Unk_Vec4f* pLoc = render ? &pBg->m_0b0 : &pBg->m_090;
        pMgr->m_probeTrees[index].m_loc[0] = pLoc[0];
        pMgr->m_probeTrees[index].m_loc[1] = pLoc[1];
        Unk_ProbeTree& tree = pMgr->m_probeTrees[pMgr->m_numProbeTree];
        tree.m_4c = pBg->m_100;
        tree.m_38 = pTree->m_80;
        tree.m_28 = pTree->m_70;
        tree.m_30 = pTree->m_78;
        const uint32_t numNodes = pTree->m_24 & 0xffffff;
        tree.m_44 = numNodes;
        tree.m_48 = pTree->m_28;
        const uint32_t size = ((pTree->m_28 + numNodes - 1) / pTree->m_28) << 4;
        tree.m_20 = size;
        const uint32_t offset = pMgr->m_4018;
        tree.m_40 = offset;
        pMgr->m_4018 = size + offset;
        pMgr->m_numProbeTree = pMgr->m_numProbeTree + 1;
    }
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
            const float scale = (float)(flags & 0xff) * 0.015625f;
            const float fraction = (float)((flags >> 8) & 0xff) / 255.0f;
            char buf[0x28];
            sprintf(buf, "%.3f [%.3f]", (double)scale, (double)fraction);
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
            const float scale = (float)(flags & 0xff) * 0.015625f;
            const float fraction = (float)((flags >> 8) & 0xff) / 255.0f;
            char buf[0x28];
            sprintf(buf, "%.3f [%.3f]", (double)scale, (double)fraction);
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
