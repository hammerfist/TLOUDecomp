// t1ps4/src/game/ai/joint-modifiers/weapon-grip-modifier.cpp (TU 246, 0x2090a0..0x209c58, 20 functions).
// Reconstruction by o55-gjm-1 (partial: 19 of 20 functions).  Path from the assert strings in
// 0x209290; the name CollectRequiredEndEffectors (slot 12) from the same assert.
//
// Two joint-modifier classes (0xe0 bytes each):
//   Unk_WeaponGripModifier    vtable 0x1495b38, 18 slots: base Unk_JointModifierBase plus a handle
//                             to the owner (+0x10), a current/target value (+0x20 / +0x24), an arm
//                             IK object (+0x28, armik.cpp) and a mode (+0xd8); extra slots 13-17
//                             set/get the target, set mode and value, and an empty update (slot 17).
//   Unk_WeaponGripModifierEx  vtable 0x1495bd8: same slots, with its own update (slot 17,
//                             0x2096f0) and a velocity (+0xdc) for a critically damped value.
// Init sets up the arm IK for the owner, resets the value and mode, stores the joint indices of the
// same eight end effectors as the arm modifier in the owner's joint-modifier data and builds the
// parameter block (id 0x947666e4, kind 2).  Slot 5 runs the update unless the debug byte
// g_15761d0[0xc2] is set and publishes value and mode; 0x209570 measures the distance between two
// joints (0x05fc3888, 0xa7479ec2) of the joint cache and maps 0.2..0.35 to 1..0.
//
// The class names are INFERRED from the file name.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"       // NdGameObject
#include "unk/gamelib-script.h"    // sub_07dea90, sub_07dcc00
#include "unk/anim-layer.h"        // Unk_AnimData, Unk_ArmIk, joint cache
#include "unk/simd-vec.h"
#include "unk/corelib-memory.h"    // sub_0c81090
#include "unk/joint-modifiers.h"

#define WEAPON_GRIP_MODIFIER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/joint-modifiers/weapon-grip-modifier.cpp"

// End-effector joint ids (rodata 0x10b3740, also the immediates of Init).
static const U32 s_gripEndEffectors[8] = {
    0x756e4e81, 0x56f87b24, 0x57f325c7, 0xa7479ec2,
    0x43cd3726, 0x64819adf, 0x658ac43c, 0x05fc3888,
};

// {record, id} of pOwner, {NULL, 0} without one, initialised before the arm IK member (the
// constructors store it before calling 0xa09890). [V 0x209a9d..0x209ad9]
struct Unk_GripOwnerHandle : public Unk_ProcessHandle
{
    Unk_GripOwnerHandle(Process* pOwner)
    {
        U32 id;
        if (pOwner) {
            m_pRec = pOwner->m_pHandle;
            id = pOwner->field_8c;
        } else {
            id = 0;
            m_pRec = NULL;
        }
        m_id = id;
    }
};

class Unk_WeaponGripModifier : public Unk_JointModifierBase
{
public:
    Unk_WeaponGripModifier(Process* pOwner, Unk_JointModRecord* pRecord)
        : Unk_JointModifierBase(pRecord), m_hOwner(pOwner) {}
    virtual ~Unk_WeaponGripModifier();
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void Init();
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_40();
    virtual void vf_48();
    virtual U32  CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut);
    virtual void  vf_68();                     // 13 target = 0
    virtual void  vf_70();                     // 14 target = 1
    virtual float vf_78();                     // 15 target
    virtual void  vf_80(I32 mode, float value);// 16
    virtual void  vf_88();                     // 17 update

    float sub_0209570();

    Unk_GripOwnerHandle m_hOwner; // +0x10 [V]
    float             m_cur;      // +0x20 [V]
    float             m_target;   // +0x24 [V]
    Unk_ArmIk         m_armIk;    // +0x28 [V] (0xa8 bytes)
    I32               m_mode;     // +0xd8 [V]
};

class Unk_WeaponGripModifierEx : public Unk_WeaponGripModifier
{
public:
    Unk_WeaponGripModifierEx(Process* pOwner, Unk_JointModRecord* pRecord)
        : Unk_WeaponGripModifier(pOwner, pRecord), m_vel(0.0f) {}
    virtual ~Unk_WeaponGripModifierEx();
    virtual void vf_88();   // 0x2096f0

    float m_vel;   // +0xdc [V]
};

static inline Unk_JointModOwnerSub* Unk_GripOwnerSub(NdGameObject* pObj)
{
    return (Unk_JointModOwnerSub*)pObj->vf_308();
}

// @func 0x002090a0
// Init: base Init, arm IK setup, reset value and mode, joint indices, parameter block.
void Unk_WeaponGripModifier::Init()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_JointModifierBase::Init();
    m_armIk.sub_0a098f0(pObj);
    m_cur = 0.0f;
    m_target = 1.0f;
    m_mode = 1;

    if (Unk_JointModOwnerData* pData = Unk_GripOwnerSub(pObj)->m_pData) {
        Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pObj);
        pData->m_gripMode = (U8)m_mode;
        for (U32 i = 0; i < 8; i++)
            pData->m_gripJoints[i] = pAnim->FindJointIndex(s_gripEndEffectors[i]);
    }

    Unk_AnimData* pAnimData = ((Unk_JointModAnimControl*)sub_07dcc00(pObj))->m_pAnimData;
    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = (Unk_JointModBlock*)sub_0c81090(sizeof(Unk_JointModBlock), 4);
    pRec->m_id     = 0x947666e4;
    pRec->m_pBlock = pBlock;
    pRec->m_size   = sizeof(Unk_JointModBlock);
    pRec->m_flags |= 1;

    pBlock->m_pTarget = Unk_GripOwnerSub(pObj)->m_pData;
    pBlock->m_pXform  = &pAnimData->m_xform;
    pBlock->m_kind    = 2;
}

// @func 0x00209290
U32 Unk_WeaponGripModifier::CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut)
{
    RECON_ASSERT(maxJointIdsOut >= 8, "maxJointIdsOut >= 8", WEAPON_GRIP_MODIFIER_FILE, "CollectRequiredEndEffectors", 0x7c);
    for (U32 i = 0; i < 8; i++)
        pJointIds[i] = s_gripEndEffectors[i];
    return 8;
}

// @func 0x002092f0
// Relocate the block pointers, the block, the arm IK, then the base record pointer.
void Unk_WeaponGripModifier::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = pRec->m_pBlock;
    Unk_JointModRelocate(&pBlock->m_pTarget, delta, lo, hi);
    Unk_JointModRelocate(&pBlock->m_pXform, delta, lo, hi);
    Unk_JointModRelocate(&pRec->m_pBlock, delta, lo, hi);
    m_armIk.sub_0a09930(delta, lo, hi);

    Unk_JointModifierBase::vf_10(delta, lo, hi);
}

// @func 0x00209390
void Unk_WeaponGripModifier::vf_40()
{
    Unk_JointModifierBase::vf_40();
}

// @func 0x002093a0
// Disable: base disable, then clear bit 1 of the owner's joint-modifier flags.
void Unk_WeaponGripModifier::vf_48()
{
    Unk_JointModifierBase::vf_48();
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_GripOwnerSub(pObj)->m_pData->m_flags &= ~2u;
}

// @func 0x00209440
// While enabled: update unless g_15761d0[0xc2], publish value and mode, set bit 1 unless the
// debug byte is set.
void Unk_WeaponGripModifier::vf_28()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_JointModOwnerData* pData = Unk_GripOwnerSub(pObj)->m_pData;
    if (!vf_50())
        return;
    if (!g_15761d0[0xc2])
        vf_88();
    bool noGrip = g_15761d0[0xc2] != 0;
    pData->m_gripBlend = m_cur;
    pData->m_gripMode = (U8)m_mode;
    if (noGrip)
        pData->m_flags &= ~2u;
    else
        pData->m_flags |= 2;
}

// @func 0x00209540
void Unk_WeaponGripModifier::vf_30()
{
}

// @func 0x00209550
void Unk_WeaponGripModifier::vf_80(I32 mode, float value)
{
    m_mode = mode;
    m_cur = value;
    m_target = value;
}

// @func 0x00209570
// 1 when the joints 0x05fc3888 and 0xa7479ec2 are within 0.2 of each other, falling to 0 at 0.35.
float Unk_WeaponGripModifier::sub_0209570()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_JointModAnimControl* pAc = (Unk_JointModAnimControl*)sub_07dcc00(pObj);
    const Unk_AnimDataSub28* pCache = (const Unk_AnimDataSub28*)sub_09f8930(pAc);
    Unk_AnimData* pAnim = pAc->m_pAnimData;
    I32 i0 = pAnim->FindJointIndex(0x05fc3888);
    I32 i1 = pAnim->FindJointIndex(0xa7479ec2);
    const Unk_Vec4* p0 = sub_09f6a80(pCache, i0);
    const Unk_Vec4* p1 = sub_09f6a80(pCache, i1);
    __m128 d = _mm_sub_ps(p0->m, p1->m);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    float t = (dist + -0.2f) / 0.15f;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    return 1.0f * (1.0f - t) + 0.0f * t;
}

// @func 0x002099f0
// Factory: an Unk_WeaponGripModifierEx owned by pOwner.
Unk_WeaponGripModifierEx* sub_02099f0(Process* pOwner, Unk_JointModRecord* pRecord)
{
    return new Unk_WeaponGripModifierEx(pOwner, pRecord);
}

// @func 0x00209a80
// Factory: an Unk_WeaponGripModifier owned by pOwner.
Unk_WeaponGripModifier* sub_0209a80(Process* pOwner, Unk_JointModRecord* pRecord)
{
    return new Unk_WeaponGripModifier(pOwner, pRecord);
}

// @func 0x00209b00 sym=_ZN22Unk_WeaponGripModifierD2Ev
Unk_WeaponGripModifier::~Unk_WeaponGripModifier()
{
}

// @func 0x00209b40 sym=_ZN22Unk_WeaponGripModifierD0Ev

// @func 0x00209b90
void Unk_WeaponGripModifier::vf_68()
{
    m_target = 0.0f;
}

// @func 0x00209ba0
void Unk_WeaponGripModifier::vf_70()
{
    m_target = 1.0f;
}

// @func 0x00209bb0
float Unk_WeaponGripModifier::vf_78()
{
    return m_target;
}

// @func 0x00209bc0
void Unk_WeaponGripModifier::vf_88()
{
}

// @func 0x00209bd0 sym=_ZN24Unk_WeaponGripModifierExD2Ev
Unk_WeaponGripModifierEx::~Unk_WeaponGripModifierEx()
{
}

// @func 0x00209c10 sym=_ZN24Unk_WeaponGripModifierExD0Ev

struct Unk_NavCharacter;
bool sub_0869230(const Character*);
bool sub_0869260(const Unk_NavCharacter*);
bool sub_0870fc0(Process*);
const AnimLayer* sub_09fab70(const void*,U32);
void* sub_09fade0(void*);

template<class T> static T GripQuery(void* p,I32 offset){
    return ((T(*)(void*))(*(void***)p)[offset/8])(p);
}


// @func 0x002096f0
void Unk_WeaponGripModifierEx::vf_88()
{
    auto owner=(Character*)Unk_ProcessFromHandle(m_hOwner.m_pRec,m_hOwner.m_id);
    auto control=*(U8**)((U8*)owner+0x610);
    auto state=GripQuery<void*>(control,0x40);
    auto constraint=*(void**)(*(U8**)(control+8)+0xb8);
    float limit=sub_0209570();
    if(limit<.5f&&GripQuery<bool>(owner,0x6c0))vf_68();
    auto anim=sub_07dcc00(owner);
    auto layer=sub_09fab70(anim,0x1c72996e);
    sub_09fade0(anim);
    auto other=GripQuery<void*>(owner,0x2d0);
    float desired=0;
    if(!sub_0869230(owner)&&!GripQuery<bool>(state,0xb8)&&!GripQuery<bool>(owner,0x9c0)
       &&!sub_0870fc0(owner)&&!sub_0869260((Unk_NavCharacter*)owner)
       &&(!layer||!(GripQuery<float>((void*)layer,8)>0))
       &&(!constraint||!GripQuery<bool>(constraint,0xa0)))
        desired=m_target<limit?m_target:limit;
    if(other){
        float cap=GripQuery<float>(other,0xe0);
        if(cap<desired)desired=cap;
    }
    float blend=sub_09df4d0(sub_09fad80(sub_07dcc00(owner)),0x10000000,0);
    if(!GripQuery<I32>(state,0xa0))desired=0;
    else if(1-blend<desired)desired=1-blend;
    float dt=*(float*)((U8*)owner->field_b0+0x18);
    float x=dt*20;
    float decay=1/(1+x+.48f*x*x+.235f*x*x*x);
    float diff=m_cur-desired;
    float step=(20*diff+m_vel)*dt;
    m_vel=(m_vel-20*step)*decay;
    m_cur=desired+(diff+step)*decay;
}
