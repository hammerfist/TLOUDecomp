// Provisional declarations for the game's joint modifiers (t1ps4/src/game/ai/joint-modifiers/,
// TUs 241-246) and the gamelib joint-modifier base class they derive from (TU 1128, 0xa0d480..,
// not reconstructed).
// NOT an original header.  Owner: o55-gjm-1.  Other agents may append; keep edits small.
// Evidence tags: [V] offset/role read from the machine code (address given), [N] name from image
// text, [I] inferred.
//
// Note: weapon-modifier.cpp (TU 243, opus55-speech-1) predates this header and still carries a
// file-local view of the same base class and record (Unk_JointModifierBase, Unk_JointModRecord).
#ifndef UNK_JOINT_MODIFIERS_H
#define UNK_JOINT_MODIFIERS_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // U8.., Process, Unk_ProcessHandleRec, access hooks
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/bound-frame.h"   // Locator, UnkQ_*

struct Unk_AnimData;   // unk/anim-layer.h

// Parameter block allocated by the modifiers' Init (0x20 bytes, sub_0c81090(0x20, 4)).
// [V 0x205a30, 0x206680]
struct Unk_JointModBlock
{
    U64   field_00;     // +0x00 not written by Init
    void* m_pTarget;    // +0x08 [V] owner->vf_308()->+0x40 (Unk_JointModOwnerData)
    void* m_pXform;     // +0x10 [V] &anim data->m_xform (+0xb0)
    U32   m_kind;       // +0x18 [V] 3 arm, 5 weapon
    U32   pad_1c;
};

// Modifier record pointed at by the base class (+0x08). [V 0xa0d6d0, 0x205a30]
struct Unk_JointModRecord
{
    U32                m_id;      // +0x00 [V] per-kind hash (0xdcb653d1 arm, 0xb42bb580 weapon)
    U32                pad_04;
    Unk_JointModBlock* m_pBlock;  // +0x08 [V] relocated by the subclasses
    U32                m_size;    // +0x10 [V] 0x20
    U8                 m_flags;   // +0x14 [V] bit 0 = enabled (0xa0d6d0 / 0xa0d6e0 / 0xa0d6f0)
};

// Base class (TU 1128, vtable 0x14eb5c0, 13 slots).  Slot 6 and 12 are pure
// (__cxa_pure_virtual).  Slot 7 (0x206640) is an inline empty body emitted in arm-modifier.cpp,
// slot 11 (0x205020) one emitted in leg-modifier.cpp (TU 241).  The destructor is inline: the
// derived D2 destructors are a bare `ret`.
class Unk_JointModifierBase
{
public:
    Unk_JointModifierBase(Unk_JointModRecord* pRecord);                 // 0xa0d660
    virtual ~Unk_JointModifierBase() {}                                 // slots 0/1 (0xa0d700 / 0xa0d710)
    virtual void vf_10(intptr_t delta, uintptr_t lo, uintptr_t hi);     // 2  0xa0d690 relocate m_pRecord
    virtual void Init();                                                // 3  0xa0d680 calls vf_40 [N 'Init' assert, 0x206680]
    virtual void vf_20();                                               // 4  0xa0d6b0 empty
    virtual void vf_28();                                               // 5  0xa0d6c0 empty
    virtual void vf_30() = 0;                                           // 6  pure
    virtual void vf_38();                                               // 7  0x206640 empty
    virtual void vf_40();                                               // 8  0xa0d6d0 record flags |= 1
    virtual void vf_48();                                               // 9  0xa0d6e0 record flags &= ~1
    virtual bool vf_50();                                               // 10 0xa0d6f0 record flags & 1
    virtual void vf_58();                                               // 11 0x205020 empty
    virtual U32  CollectRequiredEndEffectors(U32* pJointIds, U32 maxJointIdsOut) = 0;   // 12 [N assert 0x205c00]

    Unk_JointModRecord* m_pRecord;   // +0x08 [V]
};

// Owner's joint-modifier data: owner->vf_308() returns an object whose +0x40 points at it.
// Only the offsets the joint modifiers touch.  [V addresses given]
struct Unk_JointModOwnerData
{
    U32      m_flags;           // +0x000 [V 0x205cc0, 0x208030] bit 0 eye modifier active, bit 2 arm modifier enabled,
                                //        bit 1 weapon-grip active [V 0x2093a0], bit 5 stride modifier enabled [V 0x206f10]
    U32      pad_004[3];
    U32      m_jointCount;      // +0x010 [V 0x208030] skeleton +0x0e
    U32      pad_014[3];
    Unk_Vec4 m_eyeLookWs;       // +0x020 [V 0x208030, 0x2085f0] eye look point, world space
    Unk_Vec4 m_eyeLookOs;       // +0x030 [V] same, owner space
    U16      m_eyeJoints[4];    // +0x040 [V 0x208030] two joint indices and the skeleton table +4 of each
    U8       pad_048[8];
    Locator  m_eyeLoc[2];       // +0x050 [V 0x208030] joint cache locators of the two eye joints
    Unk_Vec4 m_eyeParams;       // +0x090 [V 0x208030] eye settings +0x08
    float    m_gripBlend;       // +0x0a0 [V 0x209440] weapon-grip modifier current value [I role]
    U8       m_gripMode;        // +0x0a4 [V 0x2090a0, 0x209440] low byte of the modifier's +0xd8
    U8       pad_0a5;
    U16      m_gripJoints[8];   // +0x0a6 [V 0x2090a0] joint indices (same eight ids as the arm modifier)
    U8       pad_0b6[0xc0 - 0xb6];
    float    m_armBlend;        // +0x0c0 [V 0x205dc0] arm modifier current value [I role]
    U8       pad_0c4[0x0c];
    Locator  m_armLoc[2];       // +0x0d0 [V 0x205e80] two arm locators in owner space
    U16      m_armJoints[8];    // +0x110 [V 0x205a30] joint indices of the arm end effectors
    U8       pad_120[0x260 - 0x120];
    Unk_Mat44 m_strideXform;    // +0x260 [V 0x206cd0 identity on Init; written by 0x207010]
};
struct Unk_JointModOwnerSub
{
    U8                     pad_00[0x40];
    Unk_JointModOwnerData* m_pData;   // +0x40 [V]
};

// View of the anim control returned by sub_07dcc00: +0x18 holds the anim data [V 0x205b9a].
struct Unk_JointModAnimControl
{
    U8            pad_00[0x18];
    Unk_AnimData* m_pAnimData;   // +0x18 [V]
};

// Object slots that unk/game-object.h declares with other return types (NdGameObject::vf_2f0,
// Character::vf_6c0 and vf_768 are declared void / U64).  The joint modifiers use their results,
// so they call through the vtable.  UNRESOLVED: fix the shared declarations (proposal).
static inline bool Unk_JmObjVf6c0(void* pObj)                      // bool (al tested) [V 0x205f15]
{
    typedef bool (*Fn)(void*);
    return (*(Fn**)pObj)[0x6c0 / 8](pObj);
}
static inline bool Unk_JmObjVf2f0(void* pObj, BoundFrame* pOut)   // bool [V 0x205fd8]; apReference
{
    typedef bool (*Fn)(void*, BoundFrame*);
    return (*(Fn**)pObj)[0x2f0 / 8](pObj, pOut);
}
static inline Locator Unk_JmObjVf768(void* pObj)                   // Locator through sret [V 0x208188]
{
    typedef Locator (*Fn)(void*);
    return (*(Fn**)pObj)[0x768 / 8](pObj);
}

// clock.cpp (TU 1211): clock of the context process (defined `Clock* sub_0a74fc0()`).  Kept here
// because several reconstructed files still declare it locally with another return type.
Clock* sub_0a74fc0();
// Anim debug switches (also declared locally in gesture-menu.cpp). [V bytes +0xc1, +0xc4]
extern U8 g_15761d0[];

// Owner lookup without the NULL checks (the handle is assumed live), as inlined in
// 0x205cc0 / 0x205d40.  [I helper]
static inline Process* Unk_JointModLiveOwner(Unk_ProcessHandleRec* pRec)
{
    Process* p = pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    __builtin_ia32_lfence();
    p->field_46 = 1;
    __builtin_ia32_sfence();
    return p;
}

// In-range pointer fix-up through an untyped slot (the original reloads every pointer). [I helper]
static inline void Unk_JointModRelocate(void* pSlot, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = *(char**)pSlot;
    if (p < (char*)hi && p >= (char*)lo && p)
        *(char**)pSlot = p + delta;
}

// Locator algebra as inlined in 0x205e80 (operation for operation). [I names]
// l expressed in the space of parent.
static inline Locator UnkLoc_Untransform(const Locator& parent, const Locator& l)
{
    __m128 q = parent.m_rot.m;
    __m128 pos = UnkQ_InvRotate(q, _mm_sub_ps(l.m_pos.m, parent.m_pos.m));
    __m128 rot = UnkQ_Mul(UnkQ_Conj(q), l.m_rot.m);
    return Locator(pos, rot);
}
// l (in the space of parent) expressed in world space.
static inline Locator UnkLoc_Transform(const Locator& parent, const Locator& l)
{
    __m128 q = parent.m_rot.m;
    __m128 pos = _mm_add_ps(parent.m_pos.m, UnkQ_Rotate(q, l.m_pos.m));
    __m128 rot = UnkQ_Mul(q, l.m_rot.m);
    return Locator(pos, rot);
}


// Appended by o55-gagt-1 for t1ps4 ai/agent/npc-snapshot.cpp (TU 107).  The modifier set class is
// defined file-locally in src/shared/ndlib/anim/joint-modifiers/joint-modifiers.cpp (full layout
// there; that file does not include this header).  Only the member npc-snapshot.cpp calls is
// declared here.  Proposal: move that class here and include this header there.
class Unk_JointModifier;
class Unk_JointModifiers
{
public:
    const Unk_JointModifier* GetModifier(int type) const;   // 0xa0d1b0 [N assert function name]
};

// ---- play-1: joint-modifiers.cpp (TU 1127) members of Unk_JointModifiers used by process-weapon-base.cpp ----
// The class above declares one member only, so the others are reached by the symbols of the definitions.
void sub_0a0cec0(Unk_JointModifiers* p) __asm__("_ZN18Unk_JointModifiers4InitEv");
void sub_0a0cf20(Unk_JointModifiers* p, Process* pOwner) __asm__("_ZN18Unk_JointModifiers5SetupEP7Process");
void sub_0a0d040(Unk_JointModifiers* p) __asm__("_ZN18Unk_JointModifiers7DestroyEv");
void sub_0a0d150(Unk_JointModifiers* p, int type, void* pModifier) __asm__("_ZN18Unk_JointModifiers11SetModifierEiP17Unk_JointModifier");
Unk_JointModifierBase* sub_0a0d160(Unk_JointModifiers* p, int type) __asm__("_ZN18Unk_JointModifiers11GetModifierEi");
void sub_0a0d200(Unk_JointModifiers* p, ptrdiff_t delta, uintptr_t lo, uintptr_t hi) __asm__("_ZN18Unk_JointModifiers8RelocateElmm");
void sub_0a0d2c0(Unk_JointModifiers* p) __asm__("_ZN18Unk_JointModifiers8Update28Ev");
void sub_0a0d350(Unk_JointModifiers* p) __asm__("_ZN18Unk_JointModifiers8Update30Ev");
void sub_0a0d3e0(Unk_JointModifiers* p) __asm__("_ZN18Unk_JointModifiers8Update38Ev");
// t1ps4 ai/joint-modifiers/weapon-modifier.cpp (TU 243): new weapon modifier (type 5), same prototype as the definition.
class Unk_WeaponModifier;
Unk_WeaponModifier* sub_0206c40(Process* pOwner, Unk_JointModRecord* pRecord);   // 0x206c40
// ---- end play-1 ----

#endif // UNK_JOINT_MODIFIERS_H
