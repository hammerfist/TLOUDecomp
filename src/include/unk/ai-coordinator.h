// Game AI coordinators (t1ps4/src/game/ai/coordinator/): npc-group.cpp (TU 234),
// coordinator.cpp (TU 237), threat-group.cpp (TU 239).
// NOT an original header.  Owner: o55-gaico-1.  Others may append; do not reorder existing
// declarations.
// Evidence tags: [V] read/written as described (address given), [N] name from image text,
// [I] inferred.
//
// Note: coordinator-manager.cpp (TU 240) predates this header and keeps file-local views of the
// coordinator base class and of the group (`Unk_NpcGroup`, `int sub_01d4ff0(Unk_NpcGroup*)`,
// which is AiNpcGroup::sub_01d4ff0 below).
#ifndef UNK_AI_COORDINATOR_H
#define UNK_AI_COORDINATOR_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"          // Process, Unk_ProcessHandleRec, Unk_ProcessFromHandle
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/simd-vec.h"         // Unk_Vec4
#include "unk/cylinder.h"         // Unk_Cylinder

class Character;                  // unk/game-object.h
class NdGameObject;               // unk/game-object.h
class AiNpcGroup;
struct Unk_AiEntity;              // unk/game-ai.h
struct Unk_AiFrame;               // unk/game-ai.h

// Dereference of a handle record without the validity checks of Unk_ProcessFromHandle
// (record->process only), with the same access hooks and fences.  Inlined after a checked
// resolve of the same handle in TU 234 (0x1d66b0) and TU 239 (0x1ffec3, 0x2000a9). [V]
static inline Process* Unk_ProcessFromHandleNoCheck(Unk_ProcessHandleRec* pRec)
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

// ---------------------------------------------------------------------------
// npc-group.cpp (TU 234)
// ---------------------------------------------------------------------------

// Position in an AiNpcGroup: {group, member index}; 0x10 bytes, returned in rax:edx.  The
// index is -1 (default), 0..7 on a live member, or 8 at the end.  Class name UNRESOLVED.
struct Unk_NpcGroupIterator
{
    AiNpcGroup* m_pGroup;   // +0x00 [V 0x1d6be0]
    I32         m_index;    // +0x08 [V 0x1d6be0]

    Unk_NpcGroupIterator();                                   // 0x1d6bd0 {NULL, -1}
    Unk_NpcGroupIterator(AiNpcGroup* pGroup, I32 index);      // 0x1d6be0 clamp, skip dead members
    void                  sub_01d6c50();                      // 0x1d6c50 skip dead members
    Unk_NpcGroupIterator& operator++();                       // 0x1d5930
    Unk_NpcGroupIterator  operator++(int);                    // 0x1d6ca0

    // Inline in the image (no out-of-line copy found).
    bool operator!=(const Unk_NpcGroupIterator& o) const
    {
        return m_pGroup != o.m_pGroup || m_index != o.m_index;
    }
    Character* operator*() const;   // inline in the image; defined inline in npc-group.cpp
};

// Group of up to kNpcCapacity NPCs held by process handle.  0x88 bytes: vtable, eight handles.
// [N class name and kNpcCapacity from the assert texts 'AiNpcGroup::AddMember(): Too many NPCs
// in group -- increase kNpcCapacity' and 'i < kNpcCapacity'.]  Embedded in Npc at +0xb38
// (Npc::Npc 0x95c81) and in the coordinators at +0x08 (0x1e1cb0).
class AiNpcGroup
{
public:
    static const I32 kNpcCapacity = 8;   // [N] [V] loop bounds

    AiNpcGroup();                                               // 0x1d4f40
    virtual ~AiNpcGroup();                                      // +0x00 0x1d4fd0, D0 +0x08 0x1d4fe0
    virtual void vf_10(I32 iMember);                            // +0x10 0x1d6d70 member added (empty here) [V 0x1d5f06]
    virtual void vf_18(I32 iMember);                            // +0x18 0x1d6d80 member about to be removed (empty here) [V 0x1d5fdc]

    I32                  sub_01d4ff0() const;                   // 0x1d4ff0 number of live members
    Unk_Cylinder         sub_01d5130();                         // 0x1d5130 cylinder around the members
    __attribute__((noinline)) Unk_NpcGroupIterator sub_01d57d0();   // 0x1d57d0 first live member (begin); never inlined in the image
    Unk_NpcGroupIterator sub_01d5920();                         // 0x1d5920 {this, 8} (end)
    Unk_Vec4             sub_01d59a0();                         // 0x1d59a0 mean member position
    I32                  sub_01d5c20(Process* pNpc, I32* pFreeSlot);   // 0x1d5c20 index of pNpc or -1
    I32                  AddMember(Process* pNpc);              // 0x1d5df0 [N]
    void                 RemoveMember(I32 i);                   // 0x1d5f60 [N]
    void                 RemoveMember(Process* pNpc);           // 0x1d6010 [I] (inlines RemoveMember(I32))
    void                 sub_01d6170();                         // 0x1d6170 remove every live member
    Unk_NpcGroupIterator sub_01d6230(Process* pNpc);            // 0x1d6230 position of pNpc, else end
    Character*           sub_01d6370();                         // 0x1d6370 first live member or NULL
    Process*             GetMember(I32 iMember);                // 0x1d6410 [I] (assert text 'AiNpcGroup::GetMember()')
    Unk_ProcessHandle    GetMemberHandle(I32 iMember) const;    // 0x1d6510 [N]
    Process*             GetMember(I32 iMember) const;          // 0x1d65b0 [I] same without the access fences
    bool                 sub_01d66b0();                         // 0x1d66b0 any member's Character::vf_740
    bool                 sub_01d6820();                         // 0x1d6820 every member's sub_00a07a0 == 0x16
    I32                  sub_01d69e0();                         // 0x1d69e0 members whose target passes sub_020d100

    Unk_ProcessHandle m_members[kNpcCapacity];   // +0x08 [V 0x1d4f4e..0x1d4fbf]
};

// ---------------------------------------------------------------------------
// threat-group.cpp (TU 239)
// ---------------------------------------------------------------------------

// Up to kThreatCapacity entities of an NPC's knowledge (Unk_AiEntity, unk/game-ai.h).
// 0x48 bytes by alignment [I], no vtable.  [N class name, kThreatCapacity, m_numThreats from the assert texts
// 'AiThreatGroup::AddThreat(): ...' and 'm_numThreats < kThreatCapacity'.]  Entities of kind
// (+0x48) 7 are skipped by every query.
class AiThreatGroup
{
public:
    static const I32 kThreatCapacity = 8;   // [N] [V 0x1ffa90]

    void          sub_01ffa00();                          // 0x1ffa00 m_numThreats = 0
    void          sub_01ffa10();                          // 0x1ffa10 m_numThreats = 0 (same body)
    void          AddThreat(Unk_AiEntity* pEntity);       // 0x1ffa20 [N]
    Unk_AiEntity* sub_01ffb10() const;                    // 0x1ffb10 threat with the largest +0x24
    void          sub_01ffb60(Unk_AiEntity* pEntity);     // 0x1ffb60 remove (last one moves into the slot)
    void          sub_01ffb90(I64 delta, char* lo, char* hi);   // 0x1ffb90 relocate pointers in [lo, hi)
    I32           sub_01ffbd0() const;                    // 0x1ffbd0 m_numThreats
    Unk_AiEntity* GetThreat(U32 iThreat) const;           // 0x1ffbe0 [N]
    bool          sub_01ffc60() const;                    // 0x1ffc60
    bool          sub_01ffca0() const;                    // 0x1ffca0
    bool          sub_01ffce0() const;                    // 0x1ffce0
    Unk_AiFrame   sub_01ffd40() const;                    // 0x1ffd40 smallest age (0x70000000 if none)
    bool          sub_01ffe00() const;                    // 0x1ffe00
    bool          sub_01fffe0(bool* pOut) const;          // 0x1fffe0
    bool          sub_02001f0() const;                    // 0x2001f0
    bool          sub_0200350() const;                    // 0x200350
    void          sub_0200390();                          // 0x200390 sub_020d050 on every threat
    bool          sub_02003e0(NdGameObject* pObj) const;  // 0x2003e0
    bool          sub_0200510(Process* pTarget) const;    // 0x200510
    bool          sub_02006e0() const;                    // 0x2006e0
    I32           sub_0200760() const;                    // 0x200760 max of sub_020d080 (-1 if empty)
    bool          sub_0200940() const;                    // 0x200940
    bool          sub_0200bc0(Process* pTarget, bool flag) const;   // 0x200bc0
    Unk_Vec4      sub_0201360(const Unk_Vec4& pos, Unk_AiEntity** ppNearest) const;   // 0x201360 nearest distance

    Unk_AiEntity* m_threats[kThreatCapacity];   // +0x00 [V]
    I32           m_numThreats;                 // +0x40 [N]
};

// ---------------------------------------------------------------------------
// coordinator.cpp (TU 237)
// ---------------------------------------------------------------------------

// Rating of one group member for a role ([N] 'pRoleRatingInfo' in the assert text; the record
// type name is UNRESOLVED).  A role's rating info is an array of 8, best first: entry 0 is the
// ideal member (IsIdealMemberForRole).  A rating of FLT_MAX ends the list; -FLT_MAX marks the
// best (printed '(BEST)').  [V 0x1e2cc0, 0x1e2000]
struct Unk_RoleRating
{
    I32   m_member;    // +0x00 [V] member index in the group
    float m_rating;    // +0x04 [V]
};

// One role of a coordinator (0x28 bytes; array at Coordinator +0xa0). [V]
struct Unk_CoordinatorRole
{
    I32             m_stamp;          // +0x00 [V] frame (Process clock) the role was first wanted; 0xc0000000 unset
    I32             field_04;         // +0x04 [V] default minimum age before a non-ideal member is accepted (0x1e2dc3)
    Unk_RoleRating* m_pRatingInfo;    // +0x08 [V] 8 entries or NULL
    I32             m_numMembers;     // +0x10 [V]
    I32             m_members[5];     // +0x14 [V] member indices (the record ends at +0x28)
};

// Debug text printer used by the role dump (0x1e2580, emitted in this TU; 8 callers in other
// TUs, so an inline function of some shared header).  It formats into a stack buffer and only
// advances the line position (the text is not drawn in this build).  Names UNRESOLVED. [V]
struct Unk_TextLinePrinter
{
    U8    m_enabled;   // +0x00 [V] nothing happens when 0
    U8    pad_01[3];
    I32   field_04;    // +0x04 [V] non-zero: lines go upwards
    U8    pad_08[8];
    float field_10;    // +0x10 [V] current y
    I32   field_14;    // +0x14 [V] set to 0 by every print
    float field_18;    // +0x18 [V] line height scale
};
struct Unk_DebugColor { float r, g, b, a; };   // 16 bytes, passed by address [I]
// Not reconstructed (see coordinator.cpp).  The colour argument is not read.
void sub_01e2580(Unk_TextLinePrinter* pPrinter, const Unk_DebugColor& color, const char* fmt, ...);

// Base class of the search and combat coordinators (search-coordinator.cpp TU 235,
// combat-coordinator.cpp TU 236; coordinator-manager.cpp TU 240 has its own older view).
// vtable 0x14954e8, 23 slots; +0x30 and +0xa8 are pure (__cxa_pure_virtual).  Name from the
// file name and the manager's usage [I].  Slots whose bodies are emitted in TU 235 / 236
// (inline virtuals) are declared only; their parameters are UNRESOLVED unless noted.
class Coordinator
{
public:
    Coordinator(I32 numRoles, Unk_CoordinatorRole* pRoles, const char* const* pRoleNames);   // 0x1e1cb0
    virtual ~Coordinator();                                          // +0x00 0x1e1d20, D0 +0x08 0x1e1d40
    virtual void vf_10();                                            // +0x10 0x1e1d70 (manager: start)
    virtual void vf_18();                                            // +0x18 0x1e1da0 same body
    virtual void vf_20();                                            // +0x20 0x1e1dd0 empty (manager: stop)
    virtual void vf_28();                                            // +0x28 0x1e1f70 (manager: update) one role per frame
    virtual void vf_30() = 0;                                        // +0x30 pure
    virtual bool CanBeMember(Character* pNpc);                       // +0x38 0x1e1e20 [N manager assert]
    virtual I32  vf_40();                                            // +0x40 0x1e1c50 (TU 236) returns 0
    virtual void vf_48(Character* pNpc);                             // +0x48 0x1e1f30 remove a member
    virtual void vf_50(Character* pNpc);                             // +0x50 0x1e1ea0 add a member
    virtual I32  vf_58(Character* pNpc, I32 role);                   // +0x58 0x1e2cb0 capacity of a role (1)
    virtual void vf_60();                                            // +0x60 0x1e1c60 (TU 236) empty
    virtual void vf_68(I32 role);                                    // +0x68 0x1e2700 refresh a role (not reconstructed)
    virtual bool vf_70(Character* pNpc, I32 role, I32* pMinAge);     // +0x70 0x1e2cc0 may pNpc take the role
    virtual void vf_78();                                            // +0x78 0x1e1c70 (TU 236) empty
    virtual I32  vf_80(void* a1, I32 a2);                            // +0x80 0x1e1c80 (TU 236) returns a2
    virtual void vf_88();                                            // +0x88 0x1e1c90 (TU 236) empty
    virtual I32  vf_90();                                            // +0x90 0x1e1ca0 (TU 236) returns 0
    virtual void vf_98(void* a1, I32 a2, void* a3, void* a4);        // +0x98 0x1dda00 (TU 235) empty; args from TU 240
    virtual void vf_a0();                                            // +0xa0 0x1e26f0 empty
    virtual void vf_a8() = 0;                                        // +0xa8 pure
    virtual void vf_b0();                                            // +0xb0 0x1e1fd0 empty

    void        sub_01e1fa0();                                       // 0x1e1fa0 same body as vf_28
    const char* sub_01e1fe0(I32 role) const;                         // 0x1e1fe0 role name or "UNKNOWN"
    void        sub_01e2000(Character* pNpc, Unk_TextLinePrinter* pPrinter);   // 0x1e2000 role dump
    bool        sub_01e2480(Character* pNpc, I32 role);              // 0x1e2480 pNpc holds the role
    bool        IsIdealMemberForRole(I32 iMember, I32 role);         // 0x1e24e0 [N]
    Unk_AiFrame sub_01e2f90(I32 role) const;                         // 0x1e2f90 age of the role stamp
    bool        sub_01e2fc0(Character* pNpc, I32 role);              // 0x1e2fc0 pNpc is ideal for the role
    void        sub_01e3080(Character* pNpc, I32 role);              // 0x1e3080 assign
    void        sub_01e3100(Character* pNpc, I32 role);              // 0x1e3100 unassign
    void        sub_01e3170(Character* pNpc, I32 role);              // 0x1e3170 unassign and reset the role
    bool        sub_01e31f0(I32 role) const;                         // 0x1e31f0 role has members

    AiNpcGroup           m_group;        // +0x08 [V 0x1e1cce]
    U8                   m_faction;      // +0x90 [V] faction index (g_1645f10), 0xff none [I]
    U8                   pad_91[3];
    I32                  field_94;       // +0x94 [V] frame the group became empty; 0xc0000000 while it has members
    I32                  m_numRoles;     // +0x98 [V]
    U32                  pad_9c;
    Unk_CoordinatorRole* m_pRoles;       // +0xa0 [V]
    const char* const*   m_pRoleNames;   // +0xa8 [V] may be NULL
};

U8    sub_01e1de0(U8 faction);   // 0x1e1de0 faction 2's view: 2 when friendly with it, else unchanged [I]
void* sub_01e3210();             // 0x1e3210 &g_156a480->+0x48

// ---------------------------------------------------------------------------
// search-coordinator-group-util.cpp (TU 238), not reconstructed.  Appended by o55-gbeh-3 for
// behavior-search-clear-graph.cpp (TU 158).  [V 0x1f5320, 0x12b73f..0x12b76d]
// The object at npc +0xeb8 (search coordinator group [I]): search graph id at +0x51e8, region
// records (0x120 bytes) at +0x5240, their count at +0x68c0.  A region: name id +0x110, a count
// at +0x74 (role UNRESOLVED), graph id +0x78.
struct Unk_SearchCoordGroup;
struct Unk_SearchRegion;
Unk_SearchRegion* sub_01f5320(Unk_SearchCoordGroup* pGroup, StringId32 regionNameId);   // NULL when absent
static inline Unk_SearchCoordGroup* Unk_NpcSearchCoordGroup(const void* pNpc)
{
    return *(Unk_SearchCoordGroup* const*)((const U8*)pNpc + 0xeb8);
}

// Appended by o55-gbeh-6 for behavior-search.cpp (TU 144).  [V abi]; roles [I].  The frame is
// passed by value (hidden reference).
struct Unk_NavPoly;              // unk/nav.h
struct Unk_SearchSubGraphKey;    // unk/game-ai.h
// search-coordinator-group-util.cpp (TU 238): pKey's region on the group's graph ('regionNameId !=
// INVALID_STRING_ID' in the inlined GetSearchSubGraph [N]).
void sub_01f5110(Unk_SearchCoordGroup* pGroup, const Unk_SearchSubGraphKey* pKey, Unk_AiFrame frame);   // 0x1f5110
void sub_01f5050(Unk_SearchCoordGroup* pGroup, const Unk_NavPoly* pPoly, Unk_AiFrame frame);            // 0x1f5050
// search-coordinator.cpp (TU 235): another member of the group blocking pNpc, or NULL (traffic
// jam) [I].
Process* sub_01db9a0(Unk_SearchCoordGroup* pGroup, Character* pNpc);   // 0x1db9a0

// Appended by o55-gbeh-7 (behavior-interact-env-move.cpp, TU 154).  search-coordinator.cpp (TU 235),
// not reconstructed.  [V abi]; roles [I].  Frames are passed by value (hidden reference).
struct Unk_AiFrame;   // unk/game-ai.h
// pPosDir = {position, facing} of an action pack (sub_011f3c0); true: the NPC may not go there [I].
bool sub_01dcf80(Unk_SearchCoordGroup* pGroup, Character* pNpc, const Unk_Vec4* pPosDir);   // 0x1dcf80
void sub_01d8270(Unk_SearchCoordGroup* pGroup, Character* pNpc);   // 0x1d8270 empty
void sub_01d8280(Unk_SearchCoordGroup* pGroup, Character* pNpc);   // 0x1d8280 sub_01e75b0 when sub_00a4b70(pNpc)
bool sub_01dd360(Unk_SearchCoordGroup* pGroup, Character* pNpc, Unk_AiFrame frame, float f);   // 0x1dd360
// +0x100 = pNpc's handle, +0x110 = frame (0x1dd320); frame > +0x110 (0x1dd350, pNpc unused).
void sub_01dd320(Unk_SearchCoordGroup* pGroup, Character* pNpc, Unk_AiFrame frame);   // 0x1dd320
bool sub_01dd350(Unk_SearchCoordGroup* pGroup, Character* pNpc, Unk_AiFrame frame);   // 0x1dd350

#endif // UNK_AI_COORDINATOR_H
