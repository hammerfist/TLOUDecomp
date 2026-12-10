// t1ps4/src/game/ai/joint-modifiers/arm-modifier.cpp (TU 242, 0x205a30..0x206676, 15 functions).
// Reconstruction by o55-gjm-1.  Path from the assert strings in 0x205c00; the name
// CollectRequiredEndEffectors (slot 12) from the same assert.
//
// A joint modifier (0x30 bytes, vtable 0x1495900, 17 slots) owned by a game object: base class
// Unk_JointModifierBase (TU 1128, unk/joint-modifiers.h) plus a handle to the owner at +0x10/+0x18
// and a critically damped value (+0x20 current, +0x24 target, +0x28 velocity) that is driven
// toward 0 or 1 by the two extra slots 13/14.  Init fills the record with a parameter block
// (id 0xdcb653d1, kind 3) and stores the joint indices of eight end effectors in the owner's
// joint-modifier data.  The update (slot 16) reads two channel locators (0x0f007061, 0x7f9f0b1b)
// of the owner's base state layer, re-expresses them relative to the apReference when channel
// 0xeb87513f and the apReference are available, and writes them to the owner data.
// Created by 0x2065a0 (no direct callers; reached through a table).
//
// The class name Unk_ArmModifier is INFERRED from the file name.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"       // NdGameObject, Character
#include "unk/gamelib-script.h"    // sub_07dea90, sub_07dcc00
#include "unk/anim-layer.h"        // Unk_AnimData, sub_09fad80, sub_09ce820
#include "unk/bound-frame.h"       // BoundFrame, sub_0a7b8e0
#include "unk/corelib-memory.h"    // sub_0c81090
#include "unk/joint-modifiers.h"

#define ARM_MODIFIER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/joint-modifiers/arm-modifier.cpp"

// End-effector joint ids (rodata 0x10b3280, also the immediates of Init).
static const U32 s_armEndEffectors[8] = {
    0x756e4e81, 0x56f87b24, 0x57f325c7, 0xa7479ec2,
    0x43cd3726, 0x64819adf, 0x658ac43c, 0x05fc3888,
};

class Unk_ArmModifier : public Unk_JointModifierBase
{
public:
    Unk_ArmModifier(Unk_JointModRecord* pRecord) : Unk_JointModifierBase(pRecord) {}
    virtual ~Unk_ArmModifier();
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void Init();
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_40();
    virtual void vf_48();
    virtual U32  CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut);
    virtual void vf_68();    // 13 target = 0
    virtual void vf_70();    // 14 target = 1
    virtual float vf_78();   // 15 target
    virtual void vf_80();    // 16 update

    Unk_ProcessHandle m_hOwner;   // +0x10 [V] {record, id}
    float                 m_cur;         // +0x20 [V]
    float                 m_target;      // +0x24 [V]
    float                 m_vel;         // +0x28 [V]
};

static inline Unk_JointModOwnerSub* Unk_ArmOwnerSub(NdGameObject* pObj)
{
    return (Unk_JointModOwnerSub*)pObj->vf_308();
}

// @func 0x00205a30
// Init: base Init, reset the value, look up the end-effector joints, build the parameter block.
void Unk_ArmModifier::Init()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_JointModifierBase::Init();
    m_vel = 0.0f;
    m_cur = 0.0f;
    m_target = 1.0f;

    if (Unk_JointModOwnerData* pData = Unk_ArmOwnerSub(pObj)->m_pData) {
        Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
        for (U32 i = 0; i < 8; i++)
            pData->m_armJoints[i] = pAnim->FindJointIndex(s_armEndEffectors[i]);
    }

    Unk_AnimData* pAnimData = ((Unk_JointModAnimControl*)sub_07dcc00(pObj))->m_pAnimData;
    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = (Unk_JointModBlock*)sub_0c81090(sizeof(Unk_JointModBlock), 4);
    pRec->m_id     = 0xdcb653d1;
    pRec->m_pBlock = pBlock;
    pRec->m_size   = sizeof(Unk_JointModBlock);
    pRec->m_flags |= 1;

    pBlock->m_pTarget = Unk_ArmOwnerSub(pObj)->m_pData;
    pBlock->m_pXform  = &pAnimData->m_xform;
    pBlock->m_kind    = 3;
}

// @func 0x00205c00
U32 Unk_ArmModifier::CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut)
{
    RECON_ASSERT(maxJointIdsOut >= 8, "maxJointIdsOut >= 8", ARM_MODIFIER_FILE, "CollectRequiredEndEffectors", 0x5d);
    for (U32 i = 0; i < 8; i++)
        pJointIds[i] = s_armEndEffectors[i];
    return 8;
}

// @func 0x00205c60
// Relocate the two block pointers and the block itself, then the base record pointer.
void Unk_ArmModifier::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = pRec->m_pBlock;
    Unk_JointModRelocate(&pBlock->m_pTarget, delta, lo, hi);
    Unk_JointModRelocate(&pBlock->m_pXform, delta, lo, hi);
    Unk_JointModRelocate(&pRec->m_pBlock, delta, lo, hi);

    Unk_JointModifierBase::vf_10(delta, lo, hi);
}

// @func 0x00205cc0
// Enable: base enable, then set bit 2 of the owner's joint-modifier flags.
void Unk_ArmModifier::vf_40()
{
    Unk_JointModifierBase::vf_40();
    NdGameObject* pObj = (NdGameObject*)Unk_JointModLiveOwner(m_hOwner.m_pRec);
    Unk_ArmOwnerSub(pObj)->m_pData->m_flags |= 4;
}

// @func 0x00205d40
// Disable: base disable, then clear bit 2.
void Unk_ArmModifier::vf_48()
{
    Unk_JointModifierBase::vf_48();
    NdGameObject* pObj = (NdGameObject*)Unk_JointModLiveOwner(m_hOwner.m_pRec);
    Unk_ArmOwnerSub(pObj)->m_pData->m_flags &= ~4u;
}

// @func 0x00205dc0
// While enabled: run the update and publish the current value to the owner data.
void Unk_ArmModifier::vf_28()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_JointModOwnerData* pData = Unk_ArmOwnerSub(pObj)->m_pData;
    if (vf_50()) {
        vf_80();
        pData->m_armBlend = m_cur;
    }
}

// @func 0x00205e80
// Update: read the two arm channel locators, re-express them through the apReference, store
// them in the owner data, then advance the damped value toward the target (omega 20).
void Unk_ArmModifier::vf_80()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    if (Unk_JmObjVf6c0(pObj))
        vf_68();
    float target = m_target;

    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pObj));
    bool validA = false;
    bool validB = false;
    Locator locA = sub_09ce820(pLayer, 0x0f007061, &validA, NULL, NULL);
    Locator locB = sub_09ce820(pLayer, 0x7f9f0b1b, &validB, NULL, NULL);
    // UNRESOLVED: the frame is built by sub_0a7b8e0 alone (no BoundFrame() call), with
    // rsi = 0 passed as well [V 0x205f87].
    alignas(16) U8 apRefBuf[sizeof(BoundFrame)];
    BoundFrame* pApRef = (BoundFrame*)apRefBuf;
    sub_0a7b8e0(pApRef);
    bool validRef = false;
    Locator locRef = sub_09ce820(pLayer, 0xeb87513f, &validRef, NULL, NULL);
    if (validRef && Unk_JmObjVf2f0(pObj, pApRef)) {
        Locator localA = UnkLoc_Untransform(locRef, locA);
        Locator localB = UnkLoc_Untransform(locRef, locB);
        Locator apRefWs = pApRef->GetLocatorWs();
        Locator objWs = pObj->m_boundFrame.GetLocatorWs();
        locA = UnkLoc_Untransform(objWs, UnkLoc_Transform(apRefWs, localA));
        locB = UnkLoc_Untransform(objWs, UnkLoc_Transform(apRefWs, localB));
    }

    Unk_JointModOwnerData* pData = Unk_ArmOwnerSub(pObj)->m_pData;
    pData->m_armLoc[0] = locA;
    pData->m_armLoc[1] = locB;

    // Critically damped spring (exp(-x) approximated by 1 / (1 + x + 0.48 x^2 + 0.235 x^3)).
    float dt = pObj->field_b0->m_deltaTime;
    float x = dt * 20.0f;
    float k = 1.0f / (x + 1.0f + x * (x * 0.48f) + x * (x * (x * 0.235f)));
    float vel = m_vel;
    float change = m_cur - target;
    float temp = dt * (vel + change * 20.0f);
    m_vel = k * (vel - temp * 20.0f);
    m_cur = target + k * (change + temp);
}

// @func 0x002065a0
// Factory: an arm modifier owned by pOwner.
Unk_ArmModifier* sub_02065a0(Process* pOwner, Unk_JointModRecord* pRecord)
{
    Unk_ArmModifier* pMod = new Unk_ArmModifier(pRecord);
    U32 id;
    if (pOwner) {
        pMod->m_hOwner.m_pRec = pOwner->m_pHandle;
        id = pOwner->field_8c;
    } else {
        id = 0;
        pMod->m_hOwner.m_pRec = NULL;
    }
    pMod->m_hOwner.m_id = id;
    pMod->m_vel = 0.0f;
    return pMod;
}

// @func 0x00206610 sym=_ZN15Unk_ArmModifierD2Ev
Unk_ArmModifier::~Unk_ArmModifier()
{
}

// @func 0x00206620 sym=_ZN15Unk_ArmModifierD0Ev

// @func 0x00206630
void Unk_ArmModifier::vf_30()
{
}

// @func 0x00206640
// Base-class slot 7: an empty inline body emitted once in this object (also referenced by the
// base vtable 0x14eb5c0 and the other joint modifiers' vtables).
void Unk_JointModifierBase::vf_38()
{
}

// @func 0x00206650
void Unk_ArmModifier::vf_68()
{
    m_target = 0.0f;
}

// @func 0x00206660
void Unk_ArmModifier::vf_70()
{
    m_target = 1.0f;
}

// @func 0x00206670
float Unk_ArmModifier::vf_78()
{
    return m_target;
}
