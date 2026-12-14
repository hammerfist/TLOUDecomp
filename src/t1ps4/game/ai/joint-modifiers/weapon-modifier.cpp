// t1ps4/src/game/ai/joint-modifiers/weapon-modifier.cpp (TU 243, 0x206680..0x206cc0, 10 functions).
// Reconstruction by opus55-speech-1.  Path and the name Init from the assert strings in 0x206680.
//
// A joint modifier (0x20 bytes, vtable 0x1495998) owned by a game object: the base class
// (TU 1128, vtable 0x14eb5c0) keeps a pointer to a modifier record at +8; this class adds
// a handle to the owning object at +0x10/+0x18.  Init fills the record with a 0x20-byte
// parameter block (id 0xb42bb580 [V]) that points at the owner's slot-0x308 object's +0x40
// data and at the anim data +0xb0.  Created by 0x206c40 (one caller, sub_06bf510).
//
// The class names are INFERRED from the file name; the record and block layouts are [V]
// only for the fields touched here.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-object.h"   // NdGameObject, sub_07dcab0
#include "unk/gamelib-script.h"   // sub_07dea90

#define WEAPON_MODIFIER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/joint-modifiers/weapon-modifier.cpp"

void* sub_0c81090(size_t size, U32 align);   // corelib: aligned operator new [I]

// Parameter block allocated by Init (0x20 bytes, filled with 0xef first).
struct Unk_WeaponModBlock
{
    U64   field_00;     // +0x00 left at the fill pattern
    void* m_pTarget;    // +0x08 [V] owner->vf_308()->+0x40
    void* m_pAnimRef;   // +0x10 [V] anim data + 0xb0
    U32   m_kind;       // +0x18 [V] 5
    U32   pad_1c;
};

// Modifier record pointed at by the base class.
struct Unk_JointModRecord
{
    U32                 m_id;      // +0x00 [V]
    U32                 pad_04;
    Unk_WeaponModBlock* m_pBlock;  // +0x08 [V]
    U32                 m_size;    // +0x10 [V]
    U8                  m_flags;   // +0x14 [V] bit 0 = enabled (TU 1128)
};

// Owner's slot-0x308 object: its +0x40 data carries the flag bytes changed here.
struct Unk_WeaponModOwnerData
{
    U8 m_flags;   // +0x00 [V] bit 6 set while the modifier is enabled
};
struct Unk_WeaponModOwnerSub
{
    U8   pad_00[0x40];
    U8*  m_pData;   // +0x40 [V]
};

// Skeleton description reached through sub_07dcab0 (anim data +0x18).
struct Unk_SkelHeader
{
    U8  pad_00[0x0e];
    U16 m_jointCount;   // +0x0e [V]
};
struct Unk_SkelJointEntry
{
    U32 m_jointId;      // +0x00 [V]
    U32 pad_04[3];
};
struct Unk_SkelInfo
{
    U8                  pad_00[0x28];
    Unk_SkelHeader*     m_pHeader;   // +0x28 [V]
    U8                  pad_30[8];
    Unk_SkelJointEntry* m_pJoints;   // +0x38 [V]
};
struct Unk_AnimDataView
{
    U8            pad_00[0x18];
    Unk_SkelInfo* m_pSkel;   // +0x18 [V]
};

// Base class: gamelib joint modifier (TU 1128, not reconstructed here).
class Unk_JointModifierBase
{
public:
    Unk_JointModifierBase(Unk_JointModRecord* pRecord);   // 0xa0d660
    virtual ~Unk_JointModifierBase() {}
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0xa0d690 relocate
    virtual void vf_18();
    virtual void vf_20();   // 0xa0d6b0
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_38();
    virtual void vf_40();   // 0xa0d6d0 enable (record flags |= 1)
    virtual void vf_48();   // 0xa0d6e0 disable
    virtual void vf_50();   // 0xa0d6f0
    virtual void vf_58();
    virtual U32  vf_60(U32* pOut, U32 maxCount);

    void sub_0a0d680() asm("_ZN21Unk_JointModifierBase4InitEv");     // calls vf_40

    Unk_JointModRecord* m_pRecord;   // +0x08 [V]
};

class Unk_WeaponModifier : public Unk_JointModifierBase
{
public:
    Unk_WeaponModifier(Unk_JointModRecord* pRecord) : Unk_JointModifierBase(pRecord) {}
    virtual ~Unk_WeaponModifier();
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_18();   // Init
    virtual void vf_28();
    virtual void vf_30();
    virtual void vf_40();
    virtual void vf_48();
    virtual U32  vf_60(U32* pOut, U32 maxCount);

    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x10 [V]
    U32                   m_ownerId;     // +0x18 [V]
};

static inline Unk_WeaponModOwnerSub* Unk_OwnerSub(NdGameObject* pObj)
{
    return (Unk_WeaponModOwnerSub*)pObj->vf_308();
}

// Owner lookup without the NULL checks (the handle is assumed live), as inlined in
// 0x206b20/0x206ba0.
static inline NdGameObject* Unk_LiveOwner(Unk_ProcessHandleRec* pRec)
{
    Process* p = pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return (NdGameObject*)p;
}

// In-range pointer fix-up through an untyped slot (the original reloads every pointer).
static inline void Unk_RelocatePtr(void* pSlot, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = *(char**)pSlot;
    if (p < (char*)hi && p >= (char*)lo && p)
        *(char**)pSlot = p + delta;
}

// @func 0x00206c40
// Factory: a weapon modifier owned by pOwner.
Unk_WeaponModifier* sub_0206c40(Process* pOwner, Unk_JointModRecord* pRecord)
{
    Unk_WeaponModifier* pMod = new Unk_WeaponModifier(pRecord);
    U32 id;
    if (pOwner) {
        pMod->m_pOwnerRec = pOwner->m_pHandle;
        id = pOwner->field_8c;
    } else {
        id = 0;
        pMod->m_pOwnerRec = NULL;
    }
    pMod->m_ownerId = id;
    return pMod;
}

// @func 0x00206cb0 sym=_ZN18Unk_WeaponModifierD2Ev
Unk_WeaponModifier::~Unk_WeaponModifier()
{
}

// @func 0x00206cc0 sym=_ZN18Unk_WeaponModifierD0Ev

// @func 0x00206ac0
// Relocate the two block pointers and the block itself, then the base record pointer.
void Unk_WeaponModifier::vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_JointModRecord* pRec = m_pRecord;
    Unk_WeaponModBlock* pBlock = pRec->m_pBlock;
    char* p = (char*)pBlock->m_pTarget;
    if (p < (char*)hi && p >= (char*)lo && p)
        pBlock->m_pTarget = p + delta;
    p = (char*)pBlock->m_pAnimRef;
    if (p < (char*)hi && p >= (char*)lo && p)
        pBlock->m_pAnimRef = p + delta;
    Unk_RelocatePtr(&pRec->m_pBlock, delta, lo, hi);

    Unk_JointModifierBase::vf_10(delta, lo, hi);
}

// @func 0x00206680
// Init (string-evidence): enable through the base, clear three owner flag bytes and
// build the parameter block.
void Unk_WeaponModifier::vf_18()
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_pOwnerRec, m_ownerId);
    RECON_ASSERT(pObj, "pObj", WEAPON_MODIFIER_FILE, "Init", 0x36);
    RECON_ASSERT(sub_07dea90(pObj), "pObj->GetAnimData()", WEAPON_MODIFIER_FILE, "Init", 0x37);

    sub_0a0d680();

    U8* pAnimData = (U8*)sub_07dea90(pObj);
    U8* pData = Unk_OwnerSub(pObj)->m_pData;
    pData[0x2bf] = 0;
    pData[0x2c0] = 0;
    pData[0x2f1] = 0;

    Unk_JointModRecord* pRec = m_pRecord;
    Unk_WeaponModBlock* pBlock = (Unk_WeaponModBlock*)sub_0c81090(sizeof(Unk_WeaponModBlock), 4);
    __builtin_memset(pBlock, 0xef, sizeof(Unk_WeaponModBlock));   // debug fill
    pRec->m_id     = 0xb42bb580;
    pRec->m_pBlock = pBlock;
    pRec->m_size   = sizeof(Unk_WeaponModBlock);
    pRec->m_flags |= 1;

    pBlock->m_pTarget  = Unk_OwnerSub(pObj)->m_pData;
    pBlock->m_pAnimRef = pAnimData + 0xb0;
    pBlock->m_kind     = 5;
}

// @func 0x00206c20
void Unk_WeaponModifier::vf_28()
{
}

// @func 0x00206c30
void Unk_WeaponModifier::vf_30()
{
}

// @func 0x00206b20
// Enable: base enable, then set bit 6 of the owner's flag byte.
void Unk_WeaponModifier::vf_40()
{
    Unk_JointModifierBase::vf_40();
    NdGameObject* pObj = Unk_LiveOwner(m_pOwnerRec);
    if (U8* pData = Unk_OwnerSub(pObj)->m_pData)
        *pData |= 0x40;
}

// @func 0x00206ba0
// Disable: base disable, then clear bit 6 of the owner's flag byte.
void Unk_WeaponModifier::vf_48()
{
    Unk_JointModifierBase::vf_48();
    NdGameObject* pObj = Unk_LiveOwner(m_pOwnerRec);
    if (U8* pData = Unk_OwnerSub(pObj)->m_pData)
        *pData &= 0xbf;
}

// @func 0x00206820
// Copy up to maxCount joint ids of the owner's skeleton into pOut; returns the count.
U32 Unk_WeaponModifier::vf_60(U32* pOut, U32 maxCount)
{
    NdGameObject* pObj = (NdGameObject*)Unk_ProcessFromHandle(m_pOwnerRec, m_ownerId);
    Unk_AnimDataView* pAnim = (Unk_AnimDataView*)sub_07dcab0(pObj);
    if (pAnim == NULL || pAnim->m_pSkel == NULL)
        return 0;
    U32 jointCount = pAnim->m_pSkel->m_pHeader->m_jointCount;
    U32 count = jointCount < maxCount ? jointCount : maxCount;
    if (count == 0)
        return 0;
    for (U32 i = 0; i < count; i++)
        pOut[i] = pAnim->m_pSkel->m_pJoints[i].m_jointId;
    return count;
}
