// shared/src/ndlib/anim/footik.cpp (TU 1105, 0x9ef800..0x9f0bdb, 12 functions).
// Reconstruction by o55-ndanim-8.  Path from the assert strings; the inline Init overrides carry
// the header path '.\ndlib/anim/footik.h'.
//
// Leg IK chain: Unk_LegIkChain (LegIkChain [N]) is a joint chain (joint-chain.cpp, type 4) from
// a leg's root (or the shared root joint) to its end joint, with the chain indices of the six
// leg joint names cached (table g_1524e90).  The solve itself, SolveLegIk [N] (0x9efc80, 3607
// bytes), is not reconstructed; the request it takes is constructed by sub_09efc60.
//
// Names with image evidence: LegIkChain and Init (assert message and function), SolveLegIk
// (curated).  Everything else is a placeholder; roles are INFERRED.
//
// Header note: unk/leg-ik.h declares Unk_LegIkRequest over its own POD view of Unk_JointChain,
// which cannot be included together with unk/anim-layer.h (the class hierarchy used here).  The
// request constructor below therefore writes the request through byte offsets (0x60 bytes;
// +0x50 the four-float vector of leg-ik.h's Unk_LegIkRequest::m_50).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/anim-layer.h"       // Unk_JointChain, Unk_LegIkChain
#include "unk/gamelib-script.h"   // sub_07dea90

// @func 0x009ef800 sym=_ZL11sub_09ef800PcmPKcz
// @func 0x009ef8c0 sym=_ZL11sub_09ef8c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09ef800, sub_09ef8c0)

// Joint name ids of each leg (.data 0x1524e90, read by Init and SolveLegIk): [0] shared by both
// legs (chain root side), [1] leg root, [2]..[5] further leg joints, [5] the end joint [I roles].
// Writable data in the image, hence not `static const`.
uint32_t g_1524e90[2][6] = {
    { 0x19d64d2a, 0x6051b77f, 0x9ac23022, 0xf273a70c, 0xd4d0e3f2, 0xce1363b3 },
    { 0x19d64d2a, 0x0d9c305d, 0xaf33bec5, 0xc00a46f7, 0xe1216d15, 0xfbe2ed54 },
};

struct Unk_LegIkRequest;
void sub_09efbd0(const void* pJoints, int joint, Unk_Vec4* pDir, Unk_Vec4* pDir2);   // below

// @func 0x009ef9e0
Unk_LegIkChain::Unk_LegIkChain()
{
    m_type = 4;
}

// @func 0x009efa10
// Builds the chain from the leg root (or the shared root joint) to the end joint, then caches
// the chain index of each of the six leg joints.
bool Unk_LegIkChain::Init(Process* pObj, int8_t legIndex, bool fromRoot)
{
    m_legIndex = legIndex;
    const uint32_t* pNames = g_1524e90[legIndex];
    if (!Unk_JointChain::Init(pObj, fromRoot ? pNames[0] : pNames[1], pNames[5]))
        return false;
    m_joints[0] = sub_0a17200(this, g_1524e90[m_legIndex][0]);
    m_joints[1] = sub_0a17200(this, g_1524e90[m_legIndex][1]);
    m_joints[2] = sub_0a17200(this, g_1524e90[m_legIndex][2]);
    m_joints[3] = sub_0a17200(this, g_1524e90[m_legIndex][3]);
    m_joints[4] = sub_0a17200(this, g_1524e90[m_legIndex][4]);
    m_joints[5] = sub_0a17200(this, g_1524e90[m_legIndex][5]);
    return true;
}

// @func 0x009efb00
// Slot 14: refreshes the chain, then stores the two directions of the skeleton joint of chain
// joint m_joints[1] into the chain's joint data block (+0x30, +0x40).
void Unk_LegIkChain::vf_70()
{
    sub_0a17d80(this);
    void* pAnim = sub_07dea90(sub_0a17130(this));
    const void* pJoints = *(void* const*)((uint8_t*)pAnim + 0x18);
    int joint = sub_0a171b0(this, m_joints[1]);
    sub_09efbd0(pJoints, joint, (Unk_Vec4*)((uint8_t*)m_28 + 0x30), (Unk_Vec4*)((uint8_t*)m_28 + 0x40));
}

// @func 0x009efbd0
// From the 3x4 transform `joint` of the array at pJoints +0x28 (base + the u32 offset at +0x30,
// 0x30 bytes per joint, three rows): *pDir = M (0, 0, -1) and *pDir2 = M *pDir, with M the
// upper 3x3 taken column by column.  No caller in the image; inlined in sub_09efb00.
void sub_09efbd0(const void* pJoints, int joint, Unk_Vec4* pDir, Unk_Vec4* pDir2)
{
    const uint8_t* pBlock = *(const uint8_t* const*)((const uint8_t*)pJoints + 0x28);
    const float* m = (const float*)(pBlock + *(const uint32_t*)(pBlock + 0x30) + joint * 0x30);
    __m128 r0 = _mm_loadu_ps(m);
    __m128 r1 = _mm_loadu_ps(m + 4);
    __m128 r2 = _mm_loadu_ps(m + 8);
    __m128 t0 = _mm_unpacklo_ps(r0, r1);
    __m128 t1 = _mm_unpackhi_ps(r0, r1);
    __m128 a = _mm_insert_ps(r2, r2, 0x6a);
    __m128 b = _mm_insert_ps(t1, r2, 0x8e);
    __m128 c0 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(t0), _mm_castps_pd(a)));
    __m128 c1 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(t0), _mm_castps_pd(a)));
    __m128 c2 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(t1), _mm_castps_pd(b)));
    __m128 zero = _mm_setzero_ps();
    __m128 v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(c0, zero), _mm_mul_ps(c1, zero)), c2);
    _mm_storeu_ps((float*)pDir, v);
    __m128 w = _mm_add_ps(_mm_mul_ps(c2, UnkV_Splat2(v)),
                          _mm_add_ps(_mm_mul_ps(c0, UnkV_Splat0(v)), _mm_mul_ps(c1, UnkV_Splat1(v))));
    _mm_storeu_ps((float*)pDir2, w);
}

// @func 0x009efc60
// Unk_LegIkRequest constructor (unk/leg-ik.h): zero 0x60 bytes, +0x50 = (0, pi, -pi, pi).
void sub_09efc60(Unk_LegIkRequest* pReq)
{
    memset(pReq, 0, 0x60);
    _mm_storeu_ps((float*)((uint8_t*)pReq + 0x50),
                  _mm_setr_ps(0.0f, 3.14159274f, -3.14159274f, 3.14159274f));
}

// The functions below are emitted here from the inline definitions in unk/anim-layer.h
// (original footik.h): destructors and the two asserting Init overrides of LegIkChain.
// @func 0x009f0aa0 sym=_ZN14Unk_LegIkChain4InitEP7Process
// @func 0x009f0b20 sym=_ZN14Unk_LegIkChainD2Ev
// @func 0x009f0b30 sym=_ZN14Unk_LegIkChainD0Ev
// @func 0x009f0b50 sym=_ZN14Unk_LegIkChain4InitEP7Processjj
