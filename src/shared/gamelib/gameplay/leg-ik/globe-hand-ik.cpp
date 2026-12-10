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
#include "unk/leg-ik.h"        // ILegIk
#include "unk/anim-layer.h"    // Unk_ArmIkChain, Unk_ArmIkRequest, SolveArmIk

#define GLOBE_HAND_IK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/leg-ik/globe-hand-ik.cpp"

// Derived from ILegIk (unk/leg-ik.h).  The base init / relocate (0x95ff60 / 0x95ff70) take the
// two leg chains; this class adds two arm IK chains (consecutive Unk_ArmIkChain records,
// 0x50 bytes each, unk/anim-layer.h) at +0x20 / +0x28 and a second InitLegIk (slot 20).
class GlobeHandIk : public ILegIk
{
public:
    virtual ~GlobeHandIk();                                                    // 0, 1
    virtual void InitLegIk(void* a, Unk_LegIkChain* pLegs);                    // 2
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);        // 3
    virtual void vf_20();                                                      // 4
    virtual void vf_28(U8* pCharacter, void* pArg, bool flag);                 // 5
    virtual void InitLegIk(void* a, Unk_LegIkChain* pLegs, Unk_ArmIkChain* pArms);   // 20

    Unk_ArmIkChain* m_20;       // +0x20 [V 0x966632] first arm chain
    Unk_ArmIkChain* m_28;       // +0x28 [V 0x96663a] second arm chain (= m_20 + 1)
};

extern float g_1520ac0;          // globe radius (2.505)

// @func 0x009668d0 sym=_ZN11GlobeHandIkD2Ev
GlobeHandIk::~GlobeHandIk()
{
}

// @func 0x009668e0 sym=_ZN11GlobeHandIkD0Ev

// @func 0x00966590 sym=_ZN11GlobeHandIk9InitLegIkEPvP14Unk_LegIkChain
// Name: InitLegIk [string-evidence: assert function name and message].
void GlobeHandIk::InitLegIk(void* a, Unk_LegIkChain* b)
{
    RECON_ASSERTF(false, "false", GLOBE_HAND_IK_FILE, "InitLegIk", 0x13,
                  "This variant of ILegIk::InitLegIk() is not intended to be used on GlobeHandIk");
    InitLegIk(a, b, NULL);
}

// @func 0x00966620 sym=_ZN11GlobeHandIk9InitLegIkEPvP14Unk_LegIkChainP14Unk_ArmIkChain
// The two arm chains are consecutive 0x50-byte records.
void GlobeHandIk::InitLegIk(void* a, Unk_LegIkChain* pLegs, Unk_ArmIkChain* pArms)
{
    ILegIk::InitLegIk(a, pLegs);
    m_20 = pArms;
    m_28 = pArms + 1;
}

// @func 0x00966650
void GlobeHandIk::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    ILegIk::Relocate(delta, lo, hi);
    char* q = (char*)m_20;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_20 = (Unk_ArmIkChain*)(q + delta);
    q = (char*)m_28;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_28 = (Unk_ArmIkChain*)(q + delta);
}

// @func 0x009666b0
void GlobeHandIk::vf_20()
{
}

// Pushes the end joint of a chain out of the globe with an arm IK solve.
#define UNK_PUSH_OUT_OF_GLOBE(member, req)                                                      \
    {                                                                                           \
        __m128 d = _mm_sub_ps(sub_0a17480(member, member->m_joints[3])->m, sphere);              \
        __m128 lenSq = UnkV_Dot3(d, d);                                                         \
        __m128 r = UnkV_RsqrtNR(lenSq);                                                         \
        __m128 len = UnkV_SafeSqrt(lenSq);                                                      \
        if (_mm_cvtss_f32(radius) > _mm_cvtss_f32(len)) {                                       \
            req.m_pChain = member;                                                              \
            req.m_target.m = _mm_add_ps(_mm_mul_ps(_mm_mul_ps(d, r), radiusSplat), sphere);       \
            req.m_blend = 1.0f;                                                                 \
            SolveArmIk(&req);                                                                   \
        }                                                                                       \
    }

// @func 0x009666c0
// INFERRED: per-frame update: pushes both hands out of the globe.  MISMATCH: vmovups vs
// vmovaps and one commuted vaddps (compiler differences).  The character's bound
// frame (+0xd0) locator is fetched but unused.
void GlobeHandIk::vf_28(U8* pCharacter, void* pArg, bool flag)
{
    __m128 radius = _mm_set_ss(g_1520ac0);
    Locator loc = ((BoundFrame*)(pCharacter + 0xd0))->GetLocatorWs();
    (void)loc;
    Unk_ArmIkRequest req[2];        // constructor 0xa08b80; [0] (lower address) built first
    __m128 sphere = _mm_insert_ps(_mm_setr_ps(9.0f, -12.0f, -132.5f, 0.0f), radius, 0x30);
    __m128 radiusSplat = _mm_shuffle_ps(radius, radius, 0);
    UNK_PUSH_OUT_OF_GLOBE(m_20, req[0])
    UNK_PUSH_OUT_OF_GLOBE(m_28, req[1])
}