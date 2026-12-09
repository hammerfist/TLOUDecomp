// shared/src/gamelib/ndphys/ragdoll-mapping.cpp (TU 1001, 0x9777e0..0x9784e1, 6 functions).
// Reconstruction by o55-gphys-2.  Path from the assert file string.
//
// A ragdoll mapping holds the world-space joints of a skeleton used to pose a ragdoll.  It is
// built either from a joint cache (retargeted from the object's skeleton onto its ragdoll
// skeleton when a retarget entry exists, otherwise the cache's own world-space locators are
// referenced) or from a set of local-space joint parameters, then queried joint by joint.
//
// Names with image evidence: CreateFromJointCache, ConvertLsJointsToWs, CreateFromJointParams,
// GetMappedLocWs (assert function names); m_numWsJoints and the parameter names from the assert
// expressions.  The class name is UNRESOLVED (Unk_RagdollMapping).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // Locator, BoundFrame, UnkQ_Rotate, UnkQ_Mul
#include "unk/game-object.h"   // NdGameObject, sub_07dcab0
#include "unk/ndphys.h"

typedef uint32_t U32;
typedef int32_t  I32;
typedef uint64_t U64;

#define RAGDOLL_MAPPING_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/ragdoll-mapping.cpp"

// Bit i of a bit array stored in 128-bit blocks, most significant bit first in each word.
// [V 0x9782bc..0x9782fb]
static inline bool Unk_TestBit(const U64* pBits, U32 i)
{
    return (pBits[(i >> 7) * 2 + ((i & 0x7f) >> 6)] & (0x8000000000000000ull >> (i & 63))) != 0;
}

// @func 0x009777e0
// Constructor: clears the four members (0x1c bytes).
Unk_RagdollMapping::Unk_RagdollMapping()
    : m_pSkel(NULL), m_pJoints(NULL), m_pLocsWs(NULL), m_numWsJoints(0)
{
}

// @func 0x009777f0
// Name: CreateFromJointCache [string-evidence: assert function name].  With a ragdoll skeleton,
// a retarget entry from the object's skeleton to it and at least one ragdoll joint: copies the
// ragdoll's default joints, retargets the cache's local-space joints onto them (root translation
// scaled by the ratio of the two skeletons' root distances), places the root at the object's
// world locator and converts the chain to world space.  Otherwise refers to the cache's
// world-space locators.
void Unk_RagdollMapping::CreateFromJointCache(NdGameObject* pObj, const Unk_JointCacheView* pCache)
{
    Unk_ObjSkelData* pData = (Unk_ObjSkelData*)sub_07dcab0(pObj);
    const Unk_RsxSkel* pRagdollSkel = pData->field_98 ? pData->field_98->m_pRsxSkel : NULL;
    const Unk_RsxSkel* pFinalSkel = pData->field_18->m_pRsxSkel;
    RECON_ASSERT(pFinalSkel, "pFinalSkel", RAGDOLL_MAPPING_FILE, "CreateFromJointCache", 0x33);

    const Unk_RetargetEntry* pEntry;
    if (pRagdollSkel
        && (pEntry = sub_09d4130(pData->field_18->field_50, pData->field_98->field_50)) != NULL
        && pRagdollSkel->m_numJoints != 0) {
        U32 numJoints = pRagdollSkel->m_numJoints;
        m_pJoints = new Unk_JointParams[numJoints];
        m_numWsJoints = numJoints;
        m_pSkel = pRagdollSkel;

        const Unk_JointParams* pRagdollDefault = sub_09bb0b0(pRagdollSkel);
        const Unk_JointParams* pFinalDefault = sub_09bb0b0(pFinalSkel);
        __m128 zero = _mm_setzero_ps();
        __m128 d = _mm_sub_ps(zero, pFinalDefault[0].m_trans);
        float finalLen = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        float scale;
        if (finalLen > 1e-6) {
            __m128 r = _mm_sub_ps(zero, pRagdollDefault[0].m_trans);
            scale = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(r, r))) / finalLen;
        } else {
            scale = 1.0f;
        }

        Unk_RetargetSkelInfo info;
        info.field_0e = 0;
        info.m_scale = scale;
        info.field_04 = pEntry->field_20;
        info.field_06 = pFinalSkel->field_18;
        info.field_0a = pFinalSkel->field_16;
        info.field_08 = pRagdollSkel->field_18;
        info.field_0c = pRagdollSkel->field_16;

        Unk_JointRetargetArgs args = {};
        args.m_numSrcJoints = pFinalSkel->m_numJoints;
        args.field_50 = 0;
        args.m_numDstJoints = pRagdollSkel->m_numJoints;
        args.m_pInfo = &info;
        args.m_pTable = pEntry->m_pTable;
        args.m_pSrcData = sub_09bb100(pFinalSkel);
        args.field_18 = 0;
        args.m_pSrcJoints = pCache->m_pJointsLs;
        args.m_pDstData = sub_09bb100(pRagdollSkel);
        args.m_pDstDefault = pRagdollDefault;
        args.field_38 = 0;
        args.m_pDstJoints = m_pJoints;
        memcpy(m_pJoints, pRagdollDefault, numJoints * sizeof(Unk_JointParams));
        ApplyJointRetargets(&args);

        __m128 rootTrans = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(scale), m_pJoints[0].m_trans), _mm_setzero_ps());
        __m128 rootRot = m_pJoints[0].m_rot;
        Locator loc = pObj->m_boundFrame.GetLocatorWs();
        m_pJoints[0].m_trans = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, rootTrans), loc.m_pos.m);
        m_pJoints[0].m_rot = UnkQ_Mul(loc.m_rot.m, rootRot);
        ConvertLsJointsToWs(pRagdollSkel);
    } else {
        m_pLocsWs = pCache->m_pLocsWs;
        m_pSkel = pCache->m_pSkel;
        m_numWsJoints = m_pSkel->m_numJoints;
    }
}

// @func 0x00977dc0
// Name: ConvertLsJointsToWs [string-evidence: assert function name].  Every non-root joint with a
// parent becomes parent * joint (the parents come first in the hierarchy).  Inlined in
// CreateFromJointCache; this copy has no callers.
void Unk_RagdollMapping::ConvertLsJointsToWs(const Unk_RsxSkel* pSkel)
{
    const Unk_JointHierEntry* pHier = pSkel->GetHierarchy();
    for (U32 i = 1; i < m_numWsJoints; i++) {
        I32 parentIndex = pHier[i].m_parent;
        RECON_ASSERT((U32)parentIndex < m_numWsJoints, "parentIndex < m_numWsJoints", RAGDOLL_MAPPING_FILE,
                     "ConvertLsJointsToWs", 0x109);
        if (parentIndex >= 0) {
            __m128 q = m_pJoints[parentIndex].m_rot;
            __m128 trans = _mm_add_ps(UnkQ_Rotate(q, m_pJoints[i].m_trans), m_pJoints[parentIndex].m_trans);
            m_pJoints[i].m_rot = UnkQ_Mul(q, m_pJoints[i].m_rot);
            m_pJoints[i].m_trans = trans;
        }
    }
}

// @func 0x00977f60
// Name: CreateFromJointParams [string-evidence: assert function name].  Builds world-space joints
// for pSourceSkel (the ragdoll skeleton instead, when the source skeleton retargets to it; that
// case is asserted against).  The root is pJointsLs[0] placed at locWs.  A joint is simulated when
// its parent is or when its bit in pSimulatedBits is set: simulated joints come from pJointsLs
// (or the default pose when the bit in pValidSrcBits is clear), translation scaled, relative to
// the parent; the others copy the object's current world-space joint locators.
void Unk_RagdollMapping::CreateFromJointParams(NdGameObject* pObj, const Unk_JointParams* pJointsLs,
                                               const Unk_RsxSkel* pSourceSkel, const U64* pValidSrcBits,
                                               const U64* pSimulatedBits, float scale, const Locator& locWs)
{
    RECON_ASSERT(pJointsLs, "pJointsLs", RAGDOLL_MAPPING_FILE, "CreateFromJointParams", 0x85);
    RECON_ASSERT(pSourceSkel, "pSourceSkel", RAGDOLL_MAPPING_FILE, "CreateFromJointParams", 0x86);
    RECON_ASSERT(pValidSrcBits, "pValidSrcBits", RAGDOLL_MAPPING_FILE, "CreateFromJointParams", 0x87);
    RECON_ASSERT(pSimulatedBits, "pSimulatedBits", RAGDOLL_MAPPING_FILE, "CreateFromJointParams", 0x88);

    Unk_ObjSkelData* pData = (Unk_ObjSkelData*)sub_07dcab0(pObj);
    const Unk_RsxSkel* pRagdollSkel = pData->field_98 ? pData->field_98->m_pRsxSkel : NULL;
    Unk_ArtSkel* pSourceArt = sub_09d1510(pSourceSkel->m_hierarchyId);
    if (pRagdollSkel && pRagdollSkel != pSourceSkel) {
        const Unk_RetargetEntry* pRetargetEntry = sub_09d4130(pSourceArt->field_50, pData->field_98->field_50);
        if (pRetargetEntry) {
            RECON_ASSERT(!pRetargetEntry, "!pRetargetEntry", RAGDOLL_MAPPING_FILE, "CreateFromJointParams", 0x8f);
            pSourceSkel = pRagdollSkel;
        }
    }

    m_pSkel = pSourceSkel;
    U32 numJoints = pSourceSkel->m_numJoints;
    bool* pSimulated = new bool[numJoints];
    m_pJoints = new Unk_JointParams[numJoints];
    m_numWsJoints = numJoints;
    m_pJoints[0].m_trans = _mm_add_ps(UnkQ_Rotate(locWs.m_rot.m, pJointsLs[0].m_trans), locWs.m_pos.m);
    m_pJoints[0].m_rot = UnkQ_Mul(locWs.m_rot.m, pJointsLs[0].m_rot);
    pSimulated[0] = Unk_TestBit(pSimulatedBits, 0);

    const Unk_JointHierEntry* pHier = sub_09bb090(pSourceSkel);
    const Unk_JointParams* pDefault = sub_09bb0b0(m_pSkel);
    // UNRESOLVED: the result of this lookup is not used.
    if (pRagdollSkel)
        sub_09d4130(pData->field_18->field_50, pData->field_98->field_50);

    for (U32 i = 1; i < numJoints; i++) {
        I32 parent = pHier[i].m_parent;
        bool simulated = pSimulated[parent] || Unk_TestBit(pSimulatedBits, i);
        pSimulated[i] = simulated;
        if (simulated) {
            const Unk_JointParams* pSrc = Unk_TestBit(pValidSrcBits, i) ? pJointsLs : pDefault;
            __m128 trans = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(scale), pSrc[i].m_trans), _mm_setzero_ps());
            __m128 q = m_pJoints[parent].m_rot;
            __m128 transWs = _mm_add_ps(UnkQ_Rotate(q, trans), m_pJoints[parent].m_trans);
            m_pJoints[i].m_rot = UnkQ_Mul(q, pSrc[i].m_rot);
            m_pJoints[i].m_trans = transWs;
        } else {
            m_pJoints[i].m_rot = pData->field_38[i].m_rot.m;
            m_pJoints[i].m_trans = pData->field_38[i].m_pos.m;
        }
    }
}

// @func 0x00978430
// Name: GetMappedLocWs [string-evidence: assert function name].  World-space locator of a joint
// (from the referenced locators when set, else from the joint array); identity at the origin when
// the index is out of range.
Locator Unk_RagdollMapping::GetMappedLocWs(U32 jointIndex) const
{
    RECON_ASSERT(jointIndex < m_numWsJoints, "jointIndex < m_numWsJoints", RAGDOLL_MAPPING_FILE,
                 "GetMappedLocWs", 0xec);
    Locator loc;
    if (jointIndex < m_numWsJoints) {
        if (m_pLocsWs) {
            loc = m_pLocsWs[jointIndex];
        } else {
            loc.m_pos = m_pJoints[jointIndex].m_trans;
            loc.m_rot = m_pJoints[jointIndex].m_rot;
        }
    } else {
        loc.m_pos = _mm_setzero_ps();
        loc.m_rot = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    }
    return loc;
}

// @func 0x009784e0
// Empty function (single ret).  No callers.
void sub_09784e0()
{
}
