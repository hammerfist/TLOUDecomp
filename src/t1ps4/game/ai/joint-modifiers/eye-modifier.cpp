// t1ps4/src/game/ai/joint-modifiers/eye-modifier.cpp (TU 245, 0x207ff0..0x209095, 16 functions).
// Reconstruction by o55-gjm-1.  Path from the assert strings in 0x208460; the name
// CollectRequiredEndEffectors (slot 12) from the same assert.
//
// A joint modifier (0x90 bytes, vtable 0x1495ac0, 13 slots) owned by a game object: base class
// Unk_JointModifierBase (unk/joint-modifiers.h), a handle to the owner at +0x10, two groups of
// four joint indices (+0x20, +0x30), the id of its settings in the DC map 0x56803635 (+0x40,
// 0xf19e22dc), a look point (+0x50) with the frame it last moved (+0x60), a saccade delay (+0x64),
// a blink start frame (+0x68) and blink countdown (+0x80) in 1/300 s ticks, and a saccade
// rotation (+0x70).
//
// Init stores the joint indices, the eye look point (the owner's vf_768 locator in its parent
// space, or the camera position when the debug byte g_15761d0[0xc4] is set) and the settings'
// two eye joints into the owner's joint-modifier data, and builds the parameter block
// (id 0x09fb50dd, kind 0).  Slot 5 refreshes the look point; slot 6 runs the blink, which
// interpolates the translations of the second joint of each group toward the fourth.
// 0x208a60 (saccade) and 0x208d30 / 0x208d80 have no callers in the image.
//
// The class name Unk_EyeModifier and the roles (look point, saccade, blink) are INFERRED.
#include <stddef.h>
#include <stdint.h>

#include <math.h>                  // _FSin

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"       // NdGameObject, sub_0870fc0, sub_086ae70
#include "unk/gamelib-script.h"    // sub_07dcc00
#include "unk/anim-layer.h"        // Unk_AnimData, joint cache, GetSkeleton
#include "unk/bound-frame.h"
#include "unk/camera.h"            // g_172db10
#include "unk/nav.h"               // g_15207a0
#include "unk/script.h"            // LookupPointerOrDefault, sub_0bc4820
#include "unk/memory.h"            // sub_0c6f700
#include "unk/simd-vec.h"          // sub_0c6e230
#include "unk/corelib-memory.h"    // sub_0c81090
#include "unk/joint-modifiers.h"

#define EYE_MODIFIER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/joint-modifiers/eye-modifier.cpp"

// Joint ids (rodata 0x10b3640, also the immediates of Init).
static const U32 s_eyeJointIds[8] = {
    0x694edc0b, 0x640dfad2, 0x80f44251, 0x8db76488,
    0xfebb330c, 0xf3f815d5, 0x1701ad56, 0x1a428b8f,
};

// Eye settings (value of the DC map 0x56803635).  Only the members read here. [V]
struct Unk_EyeSettings
{
    U32      m_joint0;          // +0x00 [V] joint id
    U32      m_joint1;          // +0x04 [V] joint id
    float    m_08[4];           // +0x08 [V] copied to the owner data +0x90 (unaligned)
    float    m_maxAngleDeg;     // +0x18 [V] saccade angle, degrees [I role]
    float    m_holdTime;        // +0x1c [V] seconds before a saccade [I role]
    float    m_blendTime;       // +0x20 [V] seconds [I role]
    float    m_delayMin;        // +0x24 [V] seconds [I role]
    float    m_delayMax;        // +0x28 [V] seconds [I role]
};

// Skeleton header returned by GetSkeleton. [V 0x208030]
struct Unk_EyeSkeleton
{
    U8  pad_00[0x0e];
    U16 m_jointCount;    // +0x0e [V]
    U8  pad_10[0x3c];
    U32 m_4c;            // +0x4c [V] offset of a sub-table header (its +0x14: offset of 16-byte entries)
};

class Unk_EyeModifier : public Unk_JointModifierBase
{
public:
    Unk_EyeModifier(Unk_JointModRecord* pRecord) : Unk_JointModifierBase(pRecord) {}
    virtual ~Unk_EyeModifier();
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void Init();
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_40();
    virtual void vf_48();
    virtual U32  CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut);

    const Unk_EyeSettings* sub_0207ff0() const;
    void     sub_0208940();
    void     sub_0208a60(const Unk_Vec4* pTarget);
    void     sub_0208d30();
    Unk_Vec4 sub_0208d80(const Unk_Vec4& q) const;
    void     sub_0208df0(const I32* pJoints, float t);

    Unk_ProcessHandle m_hOwner;        // +0x10 [V]
    I32               m_joints[8];     // +0x20 [V] two groups of four (-1 when missing)
    U32               m_settingsId;    // +0x40 [V] 0xf19e22dc
    U32               pad_44[3];
    Unk_Vec4          m_lookPos;       // +0x50 [V]
    I32               m_lookFrame;     // +0x60 [V]
    I32               m_saccadeDelay;  // +0x64 [V] ticks
    I32               m_blinkFrame;    // +0x68 [V]
    U32               pad_6c;
    Unk_Vec4          m_saccadeRot;    // +0x70 [V] quaternion
    I32               m_blinkTimer;    // +0x80 [V] ticks
};

static inline Unk_JointModOwnerSub* Unk_EyeOwnerSub(NdGameObject* pObj)
{
    return (Unk_JointModOwnerSub*)pObj->vf_308();
}

// @func 0x00207ff0
// The settings record of this modifier (DC map 0x56803635, key m_settingsId), or NULL.
const Unk_EyeSettings* Unk_EyeModifier::sub_0207ff0() const
{
    const Unk_EyeSettings* pSettings = NULL;
    if (const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0x56803635, NULL))
        pSettings = (const Unk_EyeSettings*)sub_0bc4820(pMap, m_settingsId);
    return pSettings;
}

// @func 0x00208030
// Init: base Init, joint indices, look point, settings joints, parameter block.
void Unk_EyeModifier::Init()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_JointModifierBase::Init();
    m_settingsId = 0xf19e22dc;
    Unk_AnimData* pAnim = ((Unk_JointModAnimControl*)sub_07dcc00(pObj))->m_pAnimData;
    for (U32 i = 0; i < 8; i++)
        m_joints[i] = pAnim->FindJointIndex(s_eyeJointIds[i]);
    m_saccadeRot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_lookFrame = sub_0a74fc0()->m_frame;
    m_saccadeDelay = 0;

    Locator eyeLoc = Unk_JmObjVf768(pObj);
    const Locator* pParent = pObj->m_boundFrame.GetParentSpace();
    __m128 lookWs;
    if (g_15761d0[0xc4])
        lookWs = g_172db10[0].m_loc.m_pos.m;
    else
        lookWs = _mm_add_ps(UnkQ_Rotate(pParent->m_rot.m, eyeLoc.m_pos.m), pParent->m_pos.m);
    m_lookPos = lookWs;

    Unk_AnimJointXform* pXforms =
        sub_09f6900((Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(pObj)));
    const Unk_EyeSkeleton* pSkel = (const Unk_EyeSkeleton*)GetSkeleton(sub_07dcc00(pObj));
    U32 off = pSkel->m_4c;
    U32 off2 = *(const U32*)((const U8*)pSkel + off + 0x14);
    const Unk_EyeSettings* pSettings = sub_0207ff0();
    if (pSettings == NULL)
        return;
    const U8* pTable = (const U8*)pSkel + off + off2;

    Unk_JointModOwnerData* pData = Unk_EyeOwnerSub(pObj)->m_pData;
    pData->m_flags |= 1;
    pData->m_jointCount = pSkel->m_jointCount;
    pData->m_eyeLookWs = lookWs;
    Locator objWs = pObj->m_boundFrame.GetLocatorWs();
    pData->m_eyeLookOs = UnkQ_InvRotate(objWs.m_rot.m, _mm_sub_ps(lookWs, objWs.m_pos.m));
    pData->m_eyeJoints[0] = pAnim->FindJointIndex(pSettings->m_joint0);
    pData->m_eyeJoints[1] = pAnim->FindJointIndex(pSettings->m_joint1);
    U32 j0 = pData->m_eyeJoints[0];
    U32 j1 = pData->m_eyeJoints[1];
    pData->m_eyeJoints[2] = *(const U16*)(pTable + j0 * 16 + 4);
    pData->m_eyeJoints[3] = *(const U16*)(pTable + j1 * 16 + 4);
    pData->m_eyeLoc[0] = Locator(pXforms[j0].m_trans.m, pXforms[j0].m_rot.m);
    pData->m_eyeLoc[1] = Locator(pXforms[j1].m_trans.m, pXforms[j1].m_rot.m);
    pData->m_eyeParams = _mm_loadu_ps(pSettings->m_08);
    m_blinkTimer = 0;

    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = (Unk_JointModBlock*)sub_0c81090(sizeof(Unk_JointModBlock), 4);
    pRec->m_id     = 0x09fb50dd;
    pRec->m_pBlock = pBlock;
    pRec->m_size   = sizeof(Unk_JointModBlock);
    pRec->m_flags |= 1;

    pBlock->m_pTarget = Unk_EyeOwnerSub(pObj)->m_pData;
    pBlock->m_pXform  = &pAnim->m_xform;
    pBlock->m_kind    = 0;
}

// @func 0x00208460
// The eight joint ids, plus the settings' two eye joints when the settings exist.
U32 Unk_EyeModifier::CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut)
{
    RECON_ASSERT(maxJointIdsOut >= 10, "maxJointIdsOut >= 10", EYE_MODIFIER_FILE, "CollectRequiredEndEffectors", 0xab);
    for (U32 i = 0; i < 8; i++)
        pJointIds[i] = s_eyeJointIds[i];
    U32 count = 8;
    if (const Unk_EyeSettings* pSettings = sub_0207ff0()) {
        pJointIds[8] = pSettings->m_joint0;
        count = 10;
        pJointIds[9] = pSettings->m_joint1;
    }
    return count;
}

// @func 0x00208500
// Relocate the two block pointers and the block itself, then the base record pointer.
void Unk_EyeModifier::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointModRecord* pRec = m_pRecord;
    Unk_JointModBlock* pBlock = pRec->m_pBlock;
    Unk_JointModRelocate(&pBlock->m_pTarget, delta, lo, hi);
    Unk_JointModRelocate(&pBlock->m_pXform, delta, lo, hi);
    Unk_JointModRelocate(&pRec->m_pBlock, delta, lo, hi);

    Unk_JointModifierBase::vf_10(delta, lo, hi);
}

// @func 0x00208560
void Unk_EyeModifier::vf_40()
{
    Unk_JointModifierBase::vf_40();
}

// @func 0x00208570
// Disable: base disable, then clear bit 0 of the owner's joint-modifier flags.
void Unk_EyeModifier::vf_48()
{
    Unk_JointModifierBase::vf_48();
    NdGameObject* pObj = (NdGameObject*)Unk_JointModLiveOwner(m_hOwner.m_pRec);
    if (Unk_JointModOwnerData* pData = Unk_EyeOwnerSub(pObj)->m_pData)
        pData->m_flags &= ~1u;
}

// @func 0x002085f0
// Per frame: clear the owner's active bit and the record's enable bit; unless skipped (debug
// bytes, nav-character flag 2, disabled, vf_6c0) refresh the look point (world and owner space)
// and set the active bit unless the debug byte g_15761d0[0xc1] is set.
void Unk_EyeModifier::vf_28()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    sub_07dcc00(pObj);   // result unused [V 0x208680]
    Unk_JointModRecord* pRec = m_pRecord;
    if (Unk_JointModOwnerData* pData = Unk_EyeOwnerSub(pObj)->m_pData) {
        pData->m_flags &= ~1u;
        pRec->m_flags &= ~1;   // inlined base vf_48
    }
    bool nav = sub_086ae70(pObj, 2);
    bool skip = !g_15207a0[0x60] && !nav && !g_15761d0[0xc4];
    bool enabled = vf_50();
    if (skip || !enabled)
        return;
    if (Unk_JmObjVf6c0(pObj))
        return;

    Locator eyeLoc = Unk_JmObjVf768(pObj);
    BoundFrame* pFrame = &pObj->m_boundFrame;
    const Locator* pParent = pFrame->GetParentSpace();
    __m128 lookWs;
    if (g_15761d0[0xc4] | g_15207a0[0x60])   // operand order reproduces the original load order
        lookWs = g_172db10[0].m_loc.m_pos.m;
    else
        lookWs = _mm_add_ps(UnkQ_Rotate(pParent->m_rot.m, eyeLoc.m_pos.m), pParent->m_pos.m);

    Unk_JointModOwnerData* pData = Unk_EyeOwnerSub(pObj)->m_pData;
    if (pData == NULL)
        return;
    pData->m_eyeLookWs = lookWs;
    Locator objWs = pFrame->GetLocatorWs();
    pData->m_eyeLookOs = UnkQ_InvRotate(objWs.m_rot.m, _mm_sub_ps(lookWs, objWs.m_pos.m));
    if (g_15761d0[0xc1])
        pData->m_flags &= ~1u;
    else
        pData->m_flags |= 1;
}

// @func 0x00208870
// While enabled and the owner is neither in the nav-character state 0x870fc0 nor vf_6c0: blink.
void Unk_EyeModifier::vf_30()
{
    if (!vf_50())
        return;
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    if (sub_0870fc0(pObj) || Unk_JmObjVf6c0(pObj))
        return;
    sub_0208940();
}

// a (1 - t) + b t, as inlined in 0x208940 (the constant factors fold differently per call).
static inline float Unk_EyeLerp(float a, float b, float t)
{
    return a * (1.0f - t) + b * t;
}

// @func 0x00208940
// Blink: count the countdown down by this frame's ticks; when it reaches 0 restart the blink
// (and schedule the next in 0.75..3 s); the blink closes over 0.2 s and opens over 0.2 s.
void Unk_EyeModifier::sub_0208940()
{
    I32 ticks = (I32)(GetProcessDeltaTime() * 300.0f);
    I32 timer = m_blinkTimer;
    if (ticks > timer)
        ticks = timer;
    timer -= ticks;
    m_blinkTimer = timer;
    if (timer == 0) {
        m_blinkFrame = sub_0a74fc0()->m_frame;
        m_blinkTimer = (I32)((sub_0c6f700() * 2.25f + 0.75f) * 300.0f);
    }

    float elapsed = (float)(sub_0a74fc0()->m_frame - m_blinkFrame) / 300.0f;
    float t;
    if (0.2f > elapsed) {
        t = elapsed / 0.2f;
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        t = Unk_EyeLerp(0.0f, 1.0f, t);
    } else {
        t = (elapsed + -0.2f) / 0.2f;
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        t = Unk_EyeLerp(1.0f, 0.0f, t);
    }
    sub_0208df0(&m_joints[0], t);
    sub_0208df0(&m_joints[4], t);
}

// @func 0x00208a60
// Saccade (no callers in the image): after the look point has been still for the settings'
// hold time, pick a random rotation within an angle that grows over the blend time; then wait
// a random delay and restart the blink.
void Unk_EyeModifier::sub_0208a60(const Unk_Vec4* pTarget)
{
    const Unk_EyeSettings* pSettings = sub_0207ff0();
    if (pSettings == NULL)
        return;
    I32 delay = m_saccadeDelay;
    if (delay > 0) {
        I32 ticks = (I32)(GetProcessDeltaTime() * 300.0f);
        m_saccadeDelay -= delay <= ticks ? delay : ticks;
        return;
    }

    __m128 d = _mm_sub_ps(m_lookPos.m, pTarget->m);
    if (_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d))) > 0.0625f)
        m_lookFrame = sub_0a74fc0()->m_frame;
    m_lookPos = *pTarget;

    if (sub_0a74fc0()->m_frame - m_lookFrame < (I32)(pSettings->m_holdTime * 300.0f)) {
        m_saccadeRot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        return;
    }
    float s = 0.0f;
    if (pSettings->m_blendTime > 0.0f) {
        float t = ((float)(sub_0a74fc0()->m_frame - m_lookFrame) / 300.0f - pSettings->m_holdTime)
                  / pSettings->m_blendTime;
        s = (t <= 1.0f) ? ((0.0f <= t) ? t : 0.0f) : 1.0f;
    }
    float angle = s * pSettings->m_maxAngleDeg * 0.017453292f;
    angle = sub_0c6f700() * angle;
    float heading = sub_0c6f700() * 2.0f * 3.14159265f;
    // UNRESOLVED: every _FSin call in the image also passes esi = 0 (compat/math.h declares two
    // parameters).
    float cosHeading = cosf(heading);
    float x = sinf(angle) * cosHeading;
    float sinHeading = sinf(heading);
    float y = sinf(angle) * sinHeading;
    float z = cosf(angle);
    // INFERRED: a three-component vector; w is not set (the image copies y into it).
    __m128 dir = _mm_undefined_ps();
    dir[0] = x;
    dir[1] = y;
    dir[2] = z;
    Unk_Vec4 up(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    m_saccadeRot = sub_0c6e230(Unk_Vec4(dir), up, true);

    float lo = pSettings->m_delayMin;
    float range = pSettings->m_delayMax - lo;
    m_saccadeDelay = (I32)((sub_0c6f700() * range + lo) * 300.0f);
    m_blinkFrame = sub_0a74fc0()->m_frame;
    m_blinkTimer = (I32)((sub_0c6f700() * 2.25f + 0.75f) * 300.0f);
}

// @func 0x00208d30
// Restart the blink now and schedule the next in 0.75..3 s (no callers in the image).
void Unk_EyeModifier::sub_0208d30()
{
    m_blinkFrame = sub_0a74fc0()->m_frame;
    m_blinkTimer = (I32)((sub_0c6f700() * 2.25f + 0.75f) * 300.0f);
}

// @func 0x00208d80
// q rotated by the saccade rotation (m_saccadeRot * q; no callers in the image).
Unk_Vec4 Unk_EyeModifier::sub_0208d80(const Unk_Vec4& q) const
{
    return UnkQ_Mul(m_saccadeRot.m, q.m);
}

// @func 0x00208df0
// Move the translations of joints [0] and [1] toward those of [2] and [3] by t (joint cache).
void Unk_EyeModifier::sub_0208df0(const I32* pJoints, float t)
{
    if (pJoints[0] == -1 || pJoints[1] == -1 || pJoints[2] == -1 || pJoints[3] == -1)
        return;
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    Unk_AnimDataSub28* pCache = (Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00(pObj));
    Unk_AnimJointXform a = *sub_09f6c50(pCache, pJoints[0]);
    Unk_AnimJointXform b = *sub_09f6c50(pCache, pJoints[1]);
    __m128 ta = sub_09f6c50(pCache, pJoints[2])->m_trans.m;
    __m128 tb = sub_09f6c50(pCache, pJoints[3])->m_trans.m;
    __m128 vt = _mm_set1_ps(t);
    a.m_trans = _mm_add_ps(a.m_trans.m, _mm_mul_ps(vt, _mm_sub_ps(ta, a.m_trans.m)));
    b.m_trans = _mm_add_ps(b.m_trans.m, _mm_mul_ps(vt, _mm_sub_ps(tb, b.m_trans.m)));
    sub_09f7160(pCache, pJoints[0], &a);
    sub_09f7160(pCache, pJoints[1], &b);
}

// @func 0x00208ff0
// Factory: an eye modifier owned by pOwner.
Unk_EyeModifier* sub_0208ff0(Process* pOwner, Unk_JointModRecord* pRecord)
{
    Unk_EyeModifier* pMod = new Unk_EyeModifier(pRecord);
    U32 id;
    if (pOwner) {
        pMod->m_hOwner.m_pRec = pOwner->m_pHandle;
        id = pOwner->field_8c;
    } else {
        id = 0;
        pMod->m_hOwner.m_pRec = NULL;
    }
    pMod->m_hOwner.m_id = id;
    pMod->m_lookFrame = 0;
    pMod->m_saccadeDelay = 0;
    pMod->m_blinkFrame = 0;
    pMod->m_blinkTimer = 0;
    return pMod;
}

// @func 0x00209080 sym=_ZN15Unk_EyeModifierD2Ev
Unk_EyeModifier::~Unk_EyeModifier()
{
}

// @func 0x00209090 sym=_ZN15Unk_EyeModifierD0Ev
