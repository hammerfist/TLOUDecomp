// t1ps4/src/game/ai/joint-modifiers/stride-modifier.cpp (TU 244, 0x206cd0..0x207fe1, 16 functions).
// Reconstruction by o55-gjm-1 (partial: 13 of 16 functions).  Path from the assert strings in
// 0x206e40; the name CollectRequiredEndEffectors (slot 12) from the same assert.
//
// A joint modifier (0x20 bytes, vtable 0x1495a10, 13 slots) owned by a game object: base class
// Unk_JointModifierBase (unk/joint-modifiers.h) plus a handle to the owner at +0x10.  Init resets
// a 4x4 transform in the owner's joint-modifier data (+0x260) to identity and builds the
// parameter block (id 0x45aa0f46, kind 4); enable/disable toggle bit 5 of the owner data flags.
// The per-frame slot 5 (0x207010) builds a local blend visitor (vtable 0x1495a88, 5 slots: an
// identity transform, a per-node transform and a transform blend) and walks the base state
// layer's nodes with it (0x2074d0) to recompute that transform.
//
// NOT reconstructed (claims released, listed in the report):
//   0x207010  slot 5: quaternion-to-matrix / inverse locator math (1209 bytes) whose exact operation
//             order is not yet decoded.
//   0x2074d0  the layer walk: node structures (+0x4b8/+0x4c0 layer list, node +0x12 count,
//             sub_09b7380 / sub_09b7760 / 0x9b7790 / 0x9b77c0) UNRESOLVED.
//   0x2078c0  visitor slot 3 (1659 bytes): per-node transform from anim node flags (+0xf8).
//
// The class names Unk_StrideModifier / Unk_StrideBlendVisitor are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"       // NdGameObject
#include "unk/gamelib-script.h"    // sub_07dcc00
#include "unk/anim-layer.h"        // Unk_AnimData, joint cache, GetSkeleton
#include "unk/simd-vec.h"          // Unk_Mat44
#include "unk/corelib-memory.h"    // sub_0c81090
#include "unk/joint-modifiers.h"

#define STRIDE_MODIFIER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/joint-modifiers/stride-modifier.cpp"

// End-effector joint ids (rodata 0x10b3560 and the two immediates of 0x206e40).
static const U32 s_strideEndEffectors[10] = {
    0x6051b77f, 0x9ac23022, 0xf273a70c, 0xd4d0e3f2,
    0xce1363b3, 0x0d9c305d, 0xaf33bec5, 0xc00a46f7,
    0xe1216d15, 0xfbe2ed54,
};

class Unk_StrideModifier : public Unk_JointModifierBase
{
public:
    Unk_StrideModifier(Unk_JointModRecord* pRecord) : Unk_JointModifierBase(pRecord) {}
    virtual ~Unk_StrideModifier();
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void Init();
    virtual void vf_28();   // 0x207010, not reconstructed
    virtual void vf_30();
    virtual void vf_40();
    virtual void vf_48();
    virtual U32  CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut);

    Unk_ProcessHandle m_hOwner;   // +0x10 [V]
};

// Blend visitor built on the stack by 0x207010 (vtable 0x1495a88).
class Unk_StrideBlendVisitor
{
public:
    virtual ~Unk_StrideBlendVisitor();
    virtual Unk_Mat44 vf_10();                                       // 0x207880 identity
    virtual bool      vf_18(void* pNode, Unk_Mat44* pOut);           // 0x2078c0, not reconstructed
    virtual Unk_Mat44 vf_20(const Unk_Mat44& a, const Unk_Mat44& b,
                            float f0, float t, float f2);            // 0x207f40 blend
};

static inline Unk_JointModOwnerSub* Unk_StrideOwnerSub(NdGameObject* pObj)
{
    return (Unk_JointModOwnerSub*)pObj->vf_308();
}

// @func 0x00206cd0
// Init: base Init, reset the owner's stride transform to identity, build the parameter block.
void Unk_StrideModifier::Init()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_JointModifierBase::Init();
    Unk_AnimData* pAnimData = ((Unk_JointModAnimControl*)sub_07dcc00(pObj))->m_pAnimData;
    sub_09f6900((Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(pObj)));   // result unused [V 0x206d84]
    GetSkeleton(sub_07dcc00(pObj));                                      // result unused [V 0x206d94]

    Unk_JointModOwnerData* pData = Unk_StrideOwnerSub(pObj)->m_pData;
    pData->m_strideXform.row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    pData->m_strideXform.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    pData->m_strideXform.row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    pData->m_strideXform.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);

    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = (Unk_JointModBlock*)sub_0c81090(sizeof(Unk_JointModBlock), 4);
    pRec->m_id     = 0x45aa0f46;
    pRec->m_pBlock = pBlock;
    pRec->m_size   = sizeof(Unk_JointModBlock);
    pRec->m_flags |= 1;

    pBlock->m_pTarget = Unk_StrideOwnerSub(pObj)->m_pData;
    pBlock->m_pXform  = &pAnimData->m_xform;
    pBlock->m_kind    = 4;
}

// @func 0x00206e40
U32 Unk_StrideModifier::CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut)
{
    RECON_ASSERT(maxJointIdsOut >= 10, "maxJointIdsOut >= 10", STRIDE_MODIFIER_FILE, "CollectRequiredEndEffectors", 0x63);
    for (U32 i = 0; i < 10; i++)
        pJointIds[i] = s_strideEndEffectors[i];
    return 10;
}

// @func 0x00206eb0
// Relocate the two block pointers and the block itself, then the base record pointer.
void Unk_StrideModifier::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = pRec->m_pBlock;
    Unk_JointModRelocate(&pBlock->m_pTarget, delta, lo, hi);
    Unk_JointModRelocate(&pBlock->m_pXform, delta, lo, hi);
    Unk_JointModRelocate(&pRec->m_pBlock, delta, lo, hi);

    Unk_JointModifierBase::vf_10(delta, lo, hi);
}

// @func 0x00206f10
// Enable: base enable, then set bit 5 of the owner's joint-modifier flags.
void Unk_StrideModifier::vf_40()
{
    Unk_JointModifierBase::vf_40();
    NdGameObject* pObj = (NdGameObject*)Unk_JointModLiveOwner(m_hOwner.m_pRec);
    if (Unk_JointModOwnerData* pData = Unk_StrideOwnerSub(pObj)->m_pData)
        pData->m_flags |= 0x20;
}

// @func 0x00206f90
// Disable: base disable, then clear bit 5.
void Unk_StrideModifier::vf_48()
{
    Unk_JointModifierBase::vf_48();
    NdGameObject* pObj = (NdGameObject*)Unk_JointModLiveOwner(m_hOwner.m_pRec);
    if (Unk_JointModOwnerData* pData = Unk_StrideOwnerSub(pObj)->m_pData)
        pData->m_flags &= ~0x20u;
}

// @func 0x002077c0 sym=_ZN22Unk_StrideBlendVisitorD2Ev
Unk_StrideBlendVisitor::~Unk_StrideBlendVisitor()
{
}

// @func 0x002077d0
void Unk_StrideModifier::vf_30()
{
}

// @func 0x002077e0
// Factory: a stride modifier owned by pOwner.
Unk_StrideModifier* sub_02077e0(Process* pOwner, Unk_JointModRecord* pRecord)
{
    Unk_StrideModifier* pMod = new Unk_StrideModifier(pRecord);
    U32 id;
    if (pOwner) {
        pMod->m_hOwner.m_pRec = pOwner->m_pHandle;
        id = pOwner->field_8c;
    } else {
        id = 0;
        pMod->m_hOwner.m_pRec = NULL;
    }
    pMod->m_hOwner.m_id = id;
    return pMod;
}

// @func 0x00207850 sym=_ZN18Unk_StrideModifierD2Ev
Unk_StrideModifier::~Unk_StrideModifier()
{
}

// @func 0x00207860 sym=_ZN18Unk_StrideModifierD0Ev

// @func 0x00207870 sym=_ZN22Unk_StrideBlendVisitorD0Ev

// @func 0x00207880
// Identity transform.
Unk_Mat44 Unk_StrideBlendVisitor::vf_10()
{
    Unk_Mat44 m;
    m.row[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    m.row[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    m.row[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    m.row[3] = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    return m;
}

// Row as a direction (w = 0) / as a point (w = 1). [V 0x207f54 vpblendw 0x3f, 0x207f72 vblendps 7]
static inline __m128 Unk_StrideDir(const Unk_Vec4& v)
{
    return _mm_castsi128_ps(_mm_blend_epi16(_mm_setzero_si128(), _mm_castps_si128(v.m), 0x3f));
}
static inline __m128 Unk_StridePoint(const Unk_Vec4& v)
{
    return _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), v.m, 7);
}

// @func 0x00207f40
// a (1 - t) + b t, rows 0-2 as directions and row 3 as a point (f0 and f2 unused).
Unk_Mat44 Unk_StrideBlendVisitor::vf_20(const Unk_Mat44& a, const Unk_Mat44& b, float f0, float t, float f2)
{
    __m128 s = _mm_set1_ps(1.0f - t);
    __m128 vt = _mm_set1_ps(t);
    __m128 r0 = _mm_add_ps(_mm_mul_ps(s, Unk_StrideDir(a.row[0])), _mm_mul_ps(vt, Unk_StrideDir(b.row[0])));
    __m128 r1 = _mm_add_ps(_mm_mul_ps(s, Unk_StrideDir(a.row[1])), _mm_mul_ps(vt, Unk_StrideDir(b.row[1])));
    __m128 r2 = _mm_add_ps(_mm_mul_ps(s, Unk_StrideDir(a.row[2])), _mm_mul_ps(vt, Unk_StrideDir(b.row[2])));
    __m128 r3 = _mm_add_ps(_mm_mul_ps(s, Unk_StridePoint(a.row[3])), _mm_mul_ps(vt, Unk_StridePoint(b.row[3])));
    Unk_Mat44 m;
    m.row[0] = r0;
    m.row[1] = r1;
    m.row[2] = r2;
    m.row[3] = r3;
    return m;
}
