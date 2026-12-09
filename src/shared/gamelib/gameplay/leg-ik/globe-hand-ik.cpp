// shared/src/gamelib/gameplay/leg-ik/globe-hand-ik.cpp (TU 988, 0x966590..0x9668e5, 7 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// GlobeHandIk: an ILegIk implementation (leg-ik.cpp, TU 984) that keeps two hands outside a
// sphere.  The sphere centre is a fixed world position (9, -12, -132.5) and its radius the
// global g_1520ac0 (2.505).  Every hand closer to the centre than the radius is pushed out to
// the surface by an arm IK solve (armik.cpp).
//
// Names with image evidence: GlobeHandIk, ILegIk, InitLegIk (assert message 'This variant
// of ILegIk::InitLegIk() is not intended to be used on GlobeHandIk', function 'InitLegIk').
// The vtable is vt_14e9208; slots 6..19 are inherited from the leg-ik.cpp base.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // BoundFrame::GetLocatorWs
#include "unk/simd-vec.h"
#include "unk/process.h"       // U8, U32, I32

#define GLOBE_HAND_IK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/globe-hand-ik.cpp"

// Joint chain (joint-chain.cpp, TU 1133).  Byte +0x40 is the end joint index. [V]
struct Unk_JointChain
{
    U8 pad_00[0x40];
    int8_t m_endJoint;          // +0x40
};
const Unk_Vec4* sub_0a17480(Unk_JointChain* pChain, int joint);   // joint position, world space [I]

// Arm IK solve request (armik.cpp, TU 1124), 0x40 bytes.  The constructor 0xa08b80 zeroes
// it and sets +0x08 to -1. [V]
struct Unk_ArmIkRequest
{
    Unk_JointChain* m_pChain;   // +0x00
    I32             m_08;       // +0x08 -1
    U32             pad_0c;
    __m128          m_target;   // +0x10 goal position
    U8              pad_20[0x10];
    float           m_blend;    // +0x30 [I role]
    U8              pad_34[0xc];
};
void sub_0a08b80(Unk_ArmIkRequest* pReq);   // constructor
void sub_0a08ba0(Unk_ArmIkRequest* pReq);   // solve

// Base class (leg-ik.cpp, TU 984): +0x08 / +0x10 are set by sub_095ff60 (second pointer =
// first + 0x48) and relocated by sub_095ff70.
struct Unk_LegIkBase
{
    void* vptr;
    void* m_08;
    void* m_10;
};
void sub_095ff60(Unk_LegIkBase* self, void* a, void* b);
void sub_095ff70(Unk_LegIkBase* self, ptrdiff_t delta, uintptr_t lo, uintptr_t hi);

class GlobeHandIk
{
public:
    virtual ~GlobeHandIk();                                          // 0, 1
    virtual void InitLegIk(void* a, void* b);                        // 2
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi); // 3
    virtual void vf_20();                                            // 4
    virtual void vf_28(U8* pCharacter);                              // 5
    virtual void vf_30(); virtual void vf_38(); virtual void vf_40(); virtual void vf_48();
    virtual void vf_50(); virtual void vf_58(); virtual void vf_60(); virtual void vf_68();
    virtual void vf_70(); virtual void vf_78(); virtual void vf_80(); virtual void vf_88();
    virtual void vf_90(); virtual void vf_98();
    virtual void InitLegIk(void* a, void* b, Unk_JointChain* pChains);   // 20

    void*           m_08;       // +0x08 base fields (sub_095ff60)
    void*           m_10;       // +0x10
    U8              pad_18[8];
    Unk_JointChain* m_pLeft;    // +0x20
    Unk_JointChain* m_pRight;   // +0x28
};

extern float g_1520ac0;          // globe radius (2.505)

// @func 0x009668d0 sym=_ZN11GlobeHandIkD2Ev
GlobeHandIk::~GlobeHandIk()
{
}

// @func 0x009668e0 sym=_ZN11GlobeHandIkD0Ev

// @func 0x00966590 sym=_ZN11GlobeHandIk9InitLegIkEPvS0_
// Name: InitLegIk [string-evidence: assert function name and message].
void GlobeHandIk::InitLegIk(void* a, void* b)
{
    RECON_ASSERTF(false, "false", GLOBE_HAND_IK_FILE, "InitLegIk", 0x13,
                  "This variant of ILegIk::InitLegIk() is not intended to be used on GlobeHandIk");
    InitLegIk(a, b, NULL);
}

// @func 0x00966620 sym=_ZN11GlobeHandIk9InitLegIkEPvS0_P14Unk_JointChain
// The two chains are consecutive 0x50-byte records.
void GlobeHandIk::InitLegIk(void* a, void* b, Unk_JointChain* pChains)
{
    sub_095ff60((Unk_LegIkBase*)this, a, b);
    m_pLeft = pChains;
    m_pRight = (Unk_JointChain*)((U8*)pChains + 0x50);
}

// @func 0x00966650
void GlobeHandIk::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    sub_095ff70((Unk_LegIkBase*)this, delta, lo, hi);
    char* q = (char*)m_pLeft;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pLeft = (Unk_JointChain*)(q + delta);
    q = (char*)m_pRight;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pRight = (Unk_JointChain*)(q + delta);
}

// @func 0x009666b0
void GlobeHandIk::vf_20()
{
}

// Pushes the end joint of a chain out of the globe with an arm IK solve.
#define UNK_PUSH_OUT_OF_GLOBE(member, req)                                                      \
    {                                                                                           \
        __m128 d = _mm_sub_ps(sub_0a17480(member, member->m_endJoint)->m, sphere);              \
        __m128 lenSq = UnkV_Dot3(d, d);                                                         \
        __m128 r = UnkV_RsqrtNR(lenSq);                                                         \
        __m128 len = UnkV_SafeSqrt(lenSq);                                                      \
        if (_mm_cvtss_f32(radius) > _mm_cvtss_f32(len)) {                                       \
            req.m_pChain = member;                                                              \
            req.m_target = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(d, r), radiusSplat), sphere);       \
            req.m_blend = 1.0f;                                                                 \
            sub_0a08ba0(&req);                                                                  \
        }                                                                                       \
    }

// @func 0x009666c0
// INFERRED: per-frame update: pushes both hands out of the globe.  MISMATCH: vmovups vs
// vmovaps and one commuted vaddps (compiler differences).  The character's bound
// frame (+0xd0) locator is fetched but unused.
void GlobeHandIk::vf_28(U8* pCharacter)
{
    __m128 radius = _mm_set_ss(g_1520ac0);
    Locator loc = ((BoundFrame*)(pCharacter + 0xd0))->GetLocatorWs();
    (void)loc;
    Unk_ArmIkRequest right, left;   // declaration order gives the original stack layout
    sub_0a08b80(&left);
    sub_0a08b80(&right);
    __m128 sphere = _mm_insert_ps(_mm_setr_ps(9.0f, -12.0f, -132.5f, 0.0f), radius, 0x30);
    __m128 radiusSplat = _mm_shuffle_ps(radius, radius, 0);
    UNK_PUSH_OUT_OF_GLOBE(m_pLeft, left)
    UNK_PUSH_OUT_OF_GLOBE(m_pRight, right)
}