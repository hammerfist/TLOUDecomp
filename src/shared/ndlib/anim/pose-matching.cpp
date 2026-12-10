// shared/src/ndlib/anim/pose-matching.cpp (TU 1103, 0x9e7540..0x9edb28, 17 functions; 10 here).
// Reconstruction by o55-ndanim-9.  Path from the assert strings (ComputeJointDifference,
// ConvertJointWeights, ComputeJointDiffFrameInternal pass this file name).
//
// Pose matching: joint differences between frames of two anims, used to find the best
// transition frame.  Reconstructed here: the small helpers, a smoothing filter used by game code
// (sub_09e7760), the default initialisers of two parameter records, the joint sampler
// sub_09e78c0 and ConvertJointWeights.  Types in unk/anim-layer.h.
//
// Not reconstructed (left out, claims released): sub_09e7a00 (1212 bytes, three inlined copies
// of sub_09e78c0 plus a velocity estimate), sub_09e7ec0 (9332 bytes), sub_09ea370 (6091 bytes),
// ComputeJointDifference 0x9ebb40 (4203 bytes), sub_09ecbb0 (1849 bytes), sub_09ed4b0 (1636 bytes,
// ComputeJointDiffFrameInternal with an inlined QuickSort from corelib/util/bigsort.h), and
// sub_09edb20, an 8-byte thunk into sub_09ed4b0 (`mov r9, rsi; jmp`: the callee ignores its
// arguments 2-5, which looks like dead-argument elimination of an internal function; its
// signature is UNRESOLVED until sub_09ed4b0 is done).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator
#include "unk/startup.h"       // g_1524d10
#include "unk/script.h"        // sub_0bc4d50
#include "unk/anim-layer.h"

#define POSE_MATCHING_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/pose-matching.cpp"

static_assert(sizeof(Unk_9e7760_State) == 0x60, "layout");
static_assert(offsetof(Unk_9ed470_Params, m_38) == 0x38, "layout");
static_assert(sizeof(Unk_JointWeight) == 0x10, "layout");
static_assert(sizeof(Unk_DcJointWeight) == 0xc, "layout");

// File-local overlay (only this TU touches it): the pose-matching input read by sub_09e78c0
// and sub_09e7a00.  [V 0x9e7958..0x9e7988]
struct Unk_PoseMatchInput
{
    uint8_t pad_00[0xd];
    uint8_t m_mirror;     // +0x0d [V] mirror the sampled joint in X [I role]
    uint8_t pad_0e[0x42];
    __m128  m_rows[3];    // +0x50 [V] 3x3 rotation applied to the joint translation
};

// @func 0x009e7540 sym=_ZL11sub_09e7540PcmPKcz
// @func 0x009e7600 sym=_ZL11sub_09e7600PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e7540, sub_09e7600)

// @func 0x009e7720
void sub_09e7720(Unk_9e7760_State* pState)
{
    memset(pState, 0, sizeof(*pState));
}

// @func 0x009e7740
void sub_09e7740(Unk_9e7760_State* pState)
{
    memset(pState, 0, sizeof(*pState));
}

// Rates of the two inputs ((new - last) / dt) smoothed by a critically damped spring with the
// stiffness at g_1524d10 +0xc4; exp(-x) approximated by 1 / (1 + x + 0.48x^2 + 0.235x^3).
// @func 0x009e7760
void sub_09e7760(Unk_9e7760_State* pState, const Unk_Vec4* pA, const Unk_Vec4* pB,
                 const Unk_Vec4* pC, Unk_9e7760_Out* pOut, float dt)
{
    __m128 lastA = pState->m_00.m;
    __m128 lastB = pState->m_10.m;
    float invDt = 0.0f;
    if (dt > 0.0f)
        invDt = 1.0f / dt;
    __m128 a = pA->m;
    __m128 vInv = _mm_set1_ps(invDt);
    __m128 rateA = _mm_mul_ps(_mm_sub_ps(a, lastA), vInv);
    __m128 rateB = _mm_mul_ps(_mm_sub_ps(pB->m, lastB), vInv);
    pState->m_00 = a;
    pState->m_10 = *pB;

    float omega = *(const float*)(g_1524d10 + 0xc4);
    float x = omega * dt;
    float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
    __m128 vOmega = _mm_set1_ps(omega);
    __m128 vDt = _mm_set1_ps(dt);
    __m128 vE = _mm_set1_ps(e);

    __m128 change = _mm_sub_ps(pState->m_20.m, rateA);
    __m128 temp = _mm_mul_ps(vDt, _mm_add_ps(pState->m_40.m, _mm_mul_ps(change, vOmega)));
    pState->m_40 = _mm_mul_ps(_mm_sub_ps(pState->m_40.m, _mm_mul_ps(vOmega, temp)), vE);
    __m128 resA = _mm_add_ps(rateA, _mm_mul_ps(_mm_add_ps(change, temp), vE));
    pState->m_20 = resA;

    change = _mm_sub_ps(pState->m_30.m, rateB);
    temp = _mm_mul_ps(vDt, _mm_add_ps(pState->m_50.m, _mm_mul_ps(vOmega, change)));
    pState->m_50 = _mm_mul_ps(vE, _mm_sub_ps(pState->m_50.m, _mm_mul_ps(vOmega, temp)));
    pState->m_30 = _mm_add_ps(rateB, _mm_mul_ps(vE, _mm_add_ps(change, temp)));

    if (pOut) {
        pOut->m_00 = a;
        pOut->m_10 = pState->m_10;
        pOut->m_20 = resA;
        pOut->m_30 = pState->m_30;
        pOut->m_40 = *pC;
    }
}

// @func 0x009e78b0
void sub_09e78b0()
{
}

// Joint transform of `frame`: from the align cache when the channel is cached (scale 1),
// else sampled from pSource; the translation is rotated by the input's 3x3 rows and, when
// m_mirror is set, mirrored in X (translation x negated, rotation (-x, y, z, -w)).
// No callers or references in the image.
// @func 0x009e78c0
void sub_09e78c0(const Unk_PoseMatchInput* pIn, const Unk_9f99e0_Entry* pAnim, uint32_t channelId,
                 void* pSource, int32_t frame, Unk_AnimJointXform* pOut)
{
    Locator loc;
    Unk_AnimJointXform xf;
    if (ReadCachedChannel(&g_1721c50, pAnim->m_skelId, pAnim, channelId, &loc,
                          (float)frame * pAnim->field_28->field_24)) {
        xf.m_rot = loc.m_rot;
        xf.m_trans = loc.m_pos;
        xf.m_scale = _mm_set1_ps(1.0f);
    } else {
        sub_09f27d0(pSource, (uint16_t)frame, &xf);
    }

    const __m128 zero = _mm_setzero_ps();
    __m128 t = _mm_blend_ps(xf.m_trans.m, zero, 8);
    t = _mm_add_ps(_mm_add_ps(_mm_mul_ps(UnkV_Splat2(t), pIn->m_rows[2]),
                              _mm_add_ps(_mm_mul_ps(UnkV_Splat0(t), pIn->m_rows[0]),
                                         _mm_mul_ps(UnkV_Splat1(t), pIn->m_rows[1]))),
                   zero);
    xf.m_trans = t;
    if (pIn->m_mirror) {
        __m128 r = xf.m_rot.m;
        __m128 negX = _mm_xor_ps(UnkV_Splat0(t), _mm_set1_ps(-0.0f));
        t = _mm_blend_ps(t, negX, 1);
        // (0 - x, y, z, 0 - w)
        xf.m_rot = _mm_blend_ps(r, _mm_sub_ps(zero, r), 9);
        xf.m_trans = t;
    }
    *pOut = xf;
}

// @func 0x009ea340
void sub_09ea340(Unk_9ea340_Params* p)
{
    p->m_00 = 0;
    p->m_08 = 0;
    p->m_14 = 0;
    p->m_channel = 0xeb87513f;
    p->m_18[0] = 0.15f;
    p->m_18[1] = 0.16f;
    p->m_18[2] = 0.09f;
    p->m_18[3] = 0.1f;
    p->m_18[4] = 0.4f;
    p->m_18[5] = 1.0f;
    p->m_18[6] = 0.4f;
    p->m_18[7] = 0.8f;
}

// Joint weights of the DC settings `settingsId` (module 0x3be1d0f0) resolved against the
// skeleton `skelId`; nothing is written when the settings do not exist.
// @func 0x009ed2f0
void ConvertJointWeights(uint32_t settingsId, uint32_t skelId, uint32_t* pOut00,
                         Unk_JointWeight* pWeights, uint32_t* pCount, int32_t maxNumWeights)
{
    const Unk_DcJointWeightSettings* settings =
        (const Unk_DcJointWeightSettings*)sub_0bc4d50(settingsId, 0x3be1d0f0, NULL);
    if (!settings)
        return;
    RECON_ASSERT((int32_t)settings->m_count <= maxNumWeights, "settings->m_count <= maxNumWeights",
                 POSE_MATCHING_FILE, "ConvertJointWeights", 0x689);

    Unk_AnimSkelInfo* pSkel = sub_09d13b0(skelId);
    for (uint32_t i = 0; i < settings->m_count; i++) {
        Unk_JointWeight& newWeight = pWeights[i];
        newWeight.m_jointName = settings->m_pWeights[i].m_jointName;
        newWeight.m_jointIndex = sub_09de540(pSkel->m_38, pSkel->m_numJoints, newWeight.m_jointName);
        // UNRESOLVED: both %s arguments are "" in this build (names compiled out).
        RECON_ASSERTF(newWeight.m_jointIndex != -1, "newWeight.m_jointIndex != -1",
                      POSE_MATCHING_FILE, "ConvertJointWeights", 0x691,
                      "Can't find joint:%s on character, check %s\n", "", "");
        newWeight.m_08 = settings->m_pWeights[i].m_04;
        newWeight.m_0c = settings->m_pWeights[i].m_08;
    }
    *pOut00 = settings->m_00;
    *pCount = settings->m_count;
}

// @func 0x009ed470
void sub_09ed470(Unk_9ed470_Params* p)
{
    p->m_08 = 0;
    p->m_00 = 0;
    p->m_10[0] = p->m_10[1] = p->m_10[2] = p->m_10[3] = 0.0f;
    p->m_20 = 0;
    p->m_28 = 1.0f;
    p->m_30 = 0;
    p->m_38[0] = p->m_38[1] = p->m_38[2] = p->m_38[3] = 0.0f;
    p->m_channel = 0xeb87513f;
}
