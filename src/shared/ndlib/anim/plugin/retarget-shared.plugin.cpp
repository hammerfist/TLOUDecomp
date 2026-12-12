// shared/src/ndlib/anim/plugin/retarget-shared.plugin.cpp (TU 1146, 0xa208f0..0xa21c2c, 4 functions).
// Reconstruction by o55-ndanim-22.  Path from the assert file string of both functions; the
// function names DoJointRetarget and ApplyJointRetargets come from the same asserts
// [string-evidence], as do the local names quoted in the asserts (srcJointLs, retargetScale,
// retargetedRot, retargetedPos, foundSrc, foundTgt, kSrcTrans, rootScale, pTgtJointsLs).
//
// ApplyJointRetargets walks the joint retarget records (unk/ndphys.h Unk_RetargetJointRec) of a
// retarget table and, for each record whose source and destination joints fall in the joint
// windows of the argument block, maps both joints to their channel group / bit, skips joints
// whose source valid bit is clear, sets the destination valid bit and runs DoJointRetarget.
// When both windows start at 0 it first fills the destination joints with 0xff bytes and
// clears the destination valid bits, and afterwards scales the root translation by the
// skeleton ratio.  DoJointRetarget decodes the record's half floats and builds one destination
// joint (scale, rotation, translation) according to the record mode 0..3.
//
// Roles of the record halves and of the mode / flag values are UNRESOLVED beyond the
// arithmetic written here.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/simd-vec.h"      // UnkV_* helpers
#include "unk/bound-frame.h"   // UnkQ_* helpers
#include "unk/ndphys.h"        // Unk_JointParams, Unk_JointRetargetArgs, Unk_RetargetJointRec
#include "unk/anim-layer.h"    // Unk_JointValidBits

typedef uint32_t U32;
typedef int16_t  I16;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/plugin/retarget-shared.plugin.cpp";

// IsFinite of a point / vector: lanes x, y, z (shuffle 0xa4 repeats z into w).
static inline bool IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(_mm_permute_ps(v, 0xa4), inf), inf)) == 0;
}

// IsFinite of a quaternion: all four lanes.
static inline bool IsFinite4(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, inf), inf)) == 0;
}

static inline bool IsFinite(float f)
{
    U32 bits;
    memcpy(&bits, &f, 4);
    return (bits & 0x7f800000) != 0x7f800000;
}

// Half to float as the code does it: no denormals, exponent 31 forced to infinity.
static inline float HalfToFloat(I16 h16)
{
    const U32 h = (U32)(int32_t)h16;
    const U32 em = h & 0x7fff;
    const U32 mag = em ? (em << 13) + 0x38000000u : 0;
    const U32 inf = em > 0x7bff ? 0x7f800000u : 0;
    const U32 u = ((h << 16) & 0x80000000u) | inf | mag;
    float f;
    memcpy(&f, &u, 4);
    return f;
}

static inline __m128 HalfQuat(const I16* p)
{
    return _mm_setr_ps(HalfToFloat(p[0]), HalfToFloat(p[1]), HalfToFloat(p[2]), HalfToFloat(p[3]));
}

// Point from three splatted coordinates; the w lane comes out as y, as in the image
// (0xa21428..0xa2142e, 0xa21b15..0xa21b19).  INFERRED form of the original constructor.
static inline __m128 MakePoint(__m128 x, __m128 y, __m128 z)
{
    return _mm_unpacklo_ps(_mm_unpacklo_ps(x, z), y);
}

static inline __m128 Normalize4(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

// @func 0x00a208f0 sym=_ZL11sub_0a208f0PcmPKcz
// @func 0x00a209b0 sym=_ZL11sub_0a209b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a208f0, sub_0a209b0)

// @func 0x00a20ad0
bool DoJointRetarget(const Unk_RetargetJointRec* pRec, const Unk_JointParams* pSrcJointLs,
                     const Unk_JointParams* pTgtDefaultLs, bool flag, Unk_JointParams* pRetargetJointOut)
{
    const Unk_JointParams& srcJointLs = *pSrcJointLs;
    RECON_ASSERT(IsFinite3(srcJointLs.m_trans), "IsFinite(srcJointLs.m_trans)", s_file, "DoJointRetarget", 0x2f);
    RECON_ASSERT(IsFinite4(srcJointLs.m_rot), "IsFinite(srcJointLs.m_quat)", s_file, "DoJointRetarget", 0x30);
    RECON_ASSERT(IsFinite3(srcJointLs.m_scale), "IsFinite(srcJointLs.m_scale)", s_file, "DoJointRetarget", 0x31);

    RECON_ASSERT(pRetargetJointOut, "pRetargetJointOut", s_file, "DoJointRetarget", 0x35);
    if (!pRetargetJointOut)
        return false;

    const float posScale = HalfToFloat(pRec->m_scale);
    const __m128 quatB = Normalize4(HalfQuat(pRec->m_quatB));
    const __m128 quatA = Normalize4(HalfQuat(pRec->m_quatA));

    __m128 retargetScale;
    __m128 retargetedRot;
    __m128 retargetedPos;
    switch (pRec->m_mode) {
    case 0: {
        retargetScale = srcJointLs.m_scale;
        const __m128 pos = UnkQ_InvRotate(quatA, srcJointLs.m_trans);
        if (flag)
            retargetedRot = UnkQ_Mul(UnkQ_Conj(quatB), UnkQ_Mul(srcJointLs.m_rot, quatB));
        else
            retargetedRot = UnkQ_Mul(UnkQ_Mul(UnkQ_Conj(quatA), srcJointLs.m_rot), quatB);
        retargetedPos = _mm_mul_ps(_mm_set1_ps(posScale), pos);
        break;
    }
    case 1:
        if (flag) {
            retargetedRot = UnkQ_Mul(UnkQ_Conj(quatB), UnkQ_Mul(srcJointLs.m_rot, quatB));
            retargetScale = _mm_set1_ps(1.0f);
            retargetedPos = srcJointLs.m_trans;
        } else {
            retargetScale = pTgtDefaultLs->m_scale;
            retargetedPos = pTgtDefaultLs->m_trans;
            retargetedRot = UnkQ_Mul(UnkQ_Mul(UnkQ_Conj(quatA), srcJointLs.m_rot), quatB);
        }
        break;
    case 2:
        if (flag) {
            retargetedRot = UnkQ_Mul(UnkQ_Conj(quatB), UnkQ_Mul(srcJointLs.m_rot, quatB));
            retargetScale = _mm_set1_ps(1.0f);
            retargetedPos = srcJointLs.m_trans;
        } else {
            const __m128 offset = MakePoint(_mm_set1_ps(HalfToFloat(pRec->m_offset[0])),
                                            _mm_set1_ps(HalfToFloat(pRec->m_offset[1])),
                                            _mm_set1_ps(HalfToFloat(pRec->m_offset[2])));
            retargetScale = pTgtDefaultLs->m_scale;
            retargetedPos = _mm_add_ps(_mm_sub_ps(srcJointLs.m_trans, offset), pTgtDefaultLs->m_trans);
            retargetedRot = UnkQ_Mul(UnkQ_Mul(UnkQ_Conj(quatA), srcJointLs.m_rot), quatB);
        }
        break;
    case 3:
        retargetScale = srcJointLs.m_scale;
        retargetedRot = srcJointLs.m_rot;
        retargetedPos = srcJointLs.m_trans;
        break;
    default:
        return false;
    }

    RECON_ASSERT(IsFinite3(retargetScale), "IsFinite(retargetScale)", s_file, "DoJointRetarget", 0x98);
    RECON_ASSERT(IsFinite4(retargetedRot), "IsFinite(retargetedRot)", s_file, "DoJointRetarget", 0x99);
    RECON_ASSERT(IsFinite3(retargetedPos), "IsFinite(retargetedPos)", s_file, "DoJointRetarget", 0x9a);
    pRetargetJointOut->m_scale = retargetScale;
    pRetargetJointOut->m_rot = retargetedRot;
    pRetargetJointOut->m_trans = retargetedPos;
    return true;
}

// Channel group and bit of `joint`: the 8-byte group records hold the joint count at byte +0
// and the number of valid-bit words of the group at byte +2.  Outputs untouched when the
// joint is past the last group.  [V 0xa21880..0xa2189d, 0xa21940..0xa2195b]
static inline bool FindJointGroup(const uint8_t* pGroups, U32 numGroups, U32 joint, U32* pGroup, U32* pBit)
{
    U32 first = 0;
    U32 group = 0;
    for (U32 i = 0; i < numGroups; ++i) {
        U32 end = first + pGroups[i * 8];
        if (end > joint) {
            *pGroup = group;
            *pBit = joint - first;
            return true;
        }
        group += pGroups[i * 8 + 2];
        first = end;
    }
    return false;
}

static inline uint64_t ValidBitMask(U32 bit)
{
    return 0x8000000000000000ull >> (bit & 63);
}

// @func 0x00a21660
void ApplyJointRetargets(const Unk_JointRetargetArgs* pArgs)
{
    const Unk_RetargetSkelInfo* pInfo = pArgs->m_pInfo;
    const Unk_RetargetJointRec* pRetargetTable = (const Unk_RetargetJointRec*)pArgs->m_pTable;
    const uint8_t* pSrcGroups = (const uint8_t*)pArgs->m_pSrcData;
    const Unk_JointValidBits* pSrcValidBits = (const Unk_JointValidBits*)pArgs->field_18;
    const Unk_JointParams* pSrcJointsLs = pArgs->m_pSrcJoints;
    const uint8_t* pTgtGroups = (const uint8_t*)pArgs->m_pDstData;
    const Unk_JointParams* pTgtDefaultLs = pArgs->m_pDstDefault;
    Unk_JointValidBits* pTgtValidBits = (Unk_JointValidBits*)pArgs->field_38;
    Unk_JointParams* pTgtJointsLs = pArgs->m_pDstJoints;

    const float rootScale = pInfo->m_scale;
    const U32 numRecords = pInfo->field_04;
    const U32 numTgtValidBits = pInfo->field_08;
    const U32 numSrcGroups = pInfo->field_0a;
    const U32 numTgtGroups = pInfo->field_0c;
    const bool flag = pInfo->field_0e != 0;

    RECON_ASSERT(pRetargetTable, "pRetargetTable", s_file, "ApplyJointRetargets", 0xb8);

    const U32 srcFirst = pArgs->field_48;
    const U32 srcCount = pArgs->m_numSrcJoints;
    const U32 tgtFirst = pArgs->field_50;
    const U32 tgtCount = pArgs->m_numDstJoints;
    const bool partial = (srcFirst | tgtFirst) != 0;

    if (pTgtValidBits && !partial) {
        // Size (count - first) as in the image [V 0xa21788].
        memset(pTgtJointsLs, 0xff, (size_t)(tgtCount - tgtFirst) * sizeof(Unk_JointParams));
        for (U32 i = 0; i < numTgtValidBits; ++i) {
            pTgtValidBits[i].m_w[0] = 0;
            pTgtValidBits[i].m_w[1] = 0;
        }
    }

    for (U32 i = 0; i < numRecords; ++i) {
        const Unk_RetargetJointRec* pRec = &pRetargetTable[i];
        const U32 srcJoint = pRec->m_srcJoint;
        if (srcJoint < srcFirst || srcJoint >= srcFirst + srcCount)
            continue;
        const U32 tgtJoint = pRec->m_dstJoint;
        if (tgtJoint < tgtFirst || tgtJoint >= tgtFirst + tgtCount)
            continue;

        U32 srcGroup = 0;
        U32 srcBit = 0;
        const bool foundSrc = FindJointGroup(pSrcGroups, numSrcGroups, srcJoint, &srcGroup, &srcBit);
        RECON_ASSERT(foundSrc, "foundSrc", s_file, "ApplyJointRetargets", 0xde);
        if (pSrcValidBits && !(pSrcValidBits[srcGroup].m_w[srcBit >> 6] & ValidBitMask(srcBit)))
            continue;

        U32 tgtGroup = 0;
        U32 tgtBit = 0;
        const bool foundTgt = FindJointGroup(pTgtGroups, numTgtGroups, tgtJoint, &tgtGroup, &tgtBit);
        RECON_ASSERT(foundTgt, "foundTgt", s_file, "ApplyJointRetargets", 0xe5);
        if (pTgtValidBits)
            pTgtValidBits[tgtGroup].m_w[tgtBit >> 6] |= ValidBitMask(tgtBit);

        const U32 srcIndex = srcJoint - srcFirst;
        const U32 tgtIndex = tgtJoint - tgtFirst;
        if (!DoJointRetarget(pRec, &pSrcJointsLs[srcIndex], &pTgtDefaultLs[tgtIndex], flag,
                             &pTgtJointsLs[tgtIndex]))
            RECON_ASSERT_FAIL("false", s_file, "ApplyJointRetargets", "", 0xf2);
    }

    // Root joint: translation scaled by the skeleton ratio when its source bit is set.
    if (!partial) {
        U32 rootGroup = 0;
        U32 rootBit = 0;
        if (FindJointGroup(pSrcGroups, numSrcGroups, 0, &rootGroup, &rootBit)) {
            if (pSrcValidBits && !(pSrcValidBits[rootGroup].m_w[rootBit >> 6] & ValidBitMask(rootBit)))
                return;
            const __m128& kSrcTrans = pSrcJointsLs[0].m_trans;
            const __m128 s = _mm_set1_ps(rootScale);
            pTgtJointsLs[0].m_trans = MakePoint(_mm_mul_ps(s, UnkV_Splat0(kSrcTrans)),
                                                _mm_mul_ps(s, UnkV_Splat1(kSrcTrans)),
                                                _mm_mul_ps(s, UnkV_Splat2(kSrcTrans)));
            RECON_ASSERT(IsFinite3(kSrcTrans), "IsFinite(kSrcTrans)", s_file, "ApplyJointRetargets", 0x103);
            RECON_ASSERT(IsFinite(rootScale), "IsFinite(rootScale)", s_file, "ApplyJointRetargets", 0x104);
            RECON_ASSERT(IsFinite3(pTgtJointsLs[0].m_trans), "IsFinite(pTgtJointsLs[0].m_trans)", s_file,
                         "ApplyJointRetargets", 0x105);
        }
    }
}
