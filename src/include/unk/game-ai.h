// Game AI declarations (t1ps4/src/game/ai): the NPC agent (ai/agent/npc.cpp TU 105,
// ai/agent/npc-manager.cpp TU 109) and its knowledge (ai/knowledge/entity.cpp TU 248,
// ai/knowledge/knowledge.cpp TU 252), as seen from callers outside those TUs.
// NOT an original header.  None of these TUs is reconstructed; every declaration here is
// the interface their callers prove.
//
// Owner: o55-caudio-1 (first author, for common/audio/speaker-selectors.cpp).  Others may
// append; do not reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
//
// Note: close-in-skill.cpp (TU ?) and melee-interactable.cpp keep private declarations of
// some of these functions with other parameter types (Unk_Npc, Unk_TargetEntity, void*);
// they should move here (proposal, not done: not this author's files).
#ifndef UNK_GAME_AI_H
#define UNK_GAME_AI_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // Process, Unk_ProcessHandle, Unk_TypeRecordIsA
#include "unk/simd-vec.h"      // Unk_Vec4
#include "../../shared/corelib/job/job-system.h"   // GetActiveJobId, GetCurrent, sub_0c823a0

class Character;               // unk/game-object.h

// ---------------------------------------------------------------------------
// npc.cpp (TU 105).  An NPC is a Character; NPC-only members are reached through the
// functions below (the Npc class layout is not declared here).
// ---------------------------------------------------------------------------

// Type record tested (inline is-a, unk/process.h Unk_TypeRecordIsA) before a Process is
// used as an NPC: sub_0095ba0/0x95be0 return the process exactly when this test passes. [V]
extern U8 g_156feb0[];

// Type record of another class (owner TU UNRESOLVED) tested by speaker-selectors.cpp
// 0x1e390 on a non-NPC candidate before an NPC's knowledge is asked about it. [V]
extern U8 g_15dfea8[];

Character* sub_0095ba0(Process* p);          // 0x95ba0 checked downcast (NULL-safe) to the NPC [V]
void sub_009c830(Character* p);              // 0x9c830 clears bit 1 of byte +0xcd9 [V]
Character* sub_0095be0(Process* p);          // 0x95be0 same body as 0x95ba0 [V]

struct Unk_AiEntity;
Unk_AiEntity* sub_009c740(Character* pNpc);  // 0x9c740 (+0xf40 ? sub_021ce40(+0xf40) : NULL); current target entity [I]
bool          sub_009cde0(Character* pNpc);  // 0x9cde0 flag bit 53 of +0xcd0, or a snapshot flag via vf_800 [V]; role UNRESOLVED
I32           sub_00a07a0(Character* pNpc);  // 0xa07a0 returns +0x1014 (a state/mode enum [I])
bool          sub_00c0c80(Character* pNpc);  // 0xc0c80 role UNRESOLVED

// The NPC's knowledge object (+0xf40), first argument of GetEntityAssociatedWithGameObject.
// Read inline by speaker-selectors.cpp (0x1d8a9). [V offset]
static inline void* Unk_NpcKnowledge(const Character* pNpc)
{
    return *(void* const*)((const U8*)pNpc + 0xf40);
}

// ---------------------------------------------------------------------------
// npc-manager.cpp (TU 109)
// ---------------------------------------------------------------------------

struct Unk_NpcManager            // g_15700c0
{
    U32 m_numNpc;                // +0x00 [V] loop bound of every NPC walk; [N 'index < GetNumNpc()']
    // UNRESOLVED: rest; NPC handles {rec, id} are 0x10-byte entries at +0xc8 [V 0xc92df]
};
extern Unk_NpcManager g_15700c0;

// [N function name 'GetNpcHandle' in its asserts 'index < kMaxNpcCount' (8) and
// 'index < GetNumNpc()'].  Returns the NPC's process resolved from the handle (with the
// access hooks), NULL when the handle is stale. [V]
Process* sub_00c9250(Unk_NpcManager* pMgr, U32 index);   // 0xc9250

// Recursive job lock of the NPC manager (g_1575510).  The owner id is the active job id,
// or outside jobs the native thread handle with bit 62 set (same scheme as the process
// manager lock in process-tree.cpp). [V 0xd5af0]
struct Unk_NpcMgrLock
{
    volatile I64 m_owner;        // +0x00 [V] cmpxchg / xchg
    U64          field_08;
    U32          m_count;        // +0x10 [V] recursion count
};
extern Unk_NpcMgrLock g_1575510;

static inline I64 Unk_NpcMgrLockOwnerId()
{
    I64 id = GetActiveJobId();
    if (id < 0) {
        Unk_Thread t = GetCurrent();
        id = (I64)(uintptr_t)sub_0c823a0(&t) | 0x4000000000000000LL;
    }
    return id;
}

// Scoped access to the NPC manager: the constructor (0xd5af0, out of line) takes the lock
// and stores the manager; the destructor is inlined at every use (speaker-selectors.cpp
// 0x1de22).  0x28 bytes. [V]  Name INFERRED.
struct Unk_NpcManagerAccess
{
    Unk_NpcMgrLock* m_pLock;     // +0x00 [V] &g_1575510
    const char*     field_08;    // +0x08 [V] "" (file/function strings [I])
    const char*     field_10;    // +0x10 [V] ""
    U32             field_18;    // +0x18 [V] 0
    U32             pad_1c;
    Unk_NpcManager* m_pMgr;      // +0x20 [V] &g_15700c0

    Unk_NpcManagerAccess();      // 0xd5af0
    ~Unk_NpcManagerAccess()
    {
        Unk_NpcMgrLock* pLock = m_pLock;
        __builtin_ia32_sfence();
        I64 id = Unk_NpcMgrLockOwnerId();
        if (pLock->m_owner == id && --pLock->m_count == 0)
            __sync_lock_test_and_set(&pLock->m_owner, (I64)0);
    }
};

// ---------------------------------------------------------------------------
// knowledge/entity.cpp (TU 248): an entity known to an NPC.
// ---------------------------------------------------------------------------

// Frame-count value type: passed by value through a hidden pointer and returned through
// sret (sub_020c9f0 ends with `mov rax, rdi`), so it is not trivially copyable. [V]
struct Unk_AiFrame
{
    I32 m_value;
    Unk_AiFrame() {}
    Unk_AiFrame(const Unk_AiFrame& o) : m_value(o.m_value) {}
};

struct Unk_AiEntity
{
    U8                pad_00[0x10];
    Unk_ProcessHandle field_10;   // +0x10 [V] {rec, id} of the entity's process (resolved at 0x1dcad)
    U8                pad_20[0x18];
    Unk_ProcessHandle field_38;   // +0x38 [V] {rec, id} (resolved at 0x1d622)
    I32               field_48;   // +0x48 [V] compared with 3 (kind [I])
    U8                pad_4c[0x2c];
    Unk_AiFrame       field_78;   // +0x78 [V] frame stamp passed to sub_020c9f0
};

bool        sub_020d100(const Unk_AiEntity* pEntity);   // 0x20d100 (g_156a480->+0x58 - max(+0x60, +0x64, 0xc0000000)) < 0x4c [V]
Unk_Vec4    sub_020cc60(const Unk_AiEntity* pEntity);   // 0x20cc60 position (used directly as one at 0x1dd3e) [V sret]
Unk_Vec4    sub_020b6c0(const Unk_AiEntity* pEntity, const Unk_Vec4& pos);   // 0x20b6c0 [V sret]; role UNRESOLVED
Unk_AiFrame sub_020c9f0(const Unk_AiEntity* pEntity, Unk_AiFrame stamp);    // 0x20c9f0 g_156a480->+0x58 - stamp [V]

// ---------------------------------------------------------------------------
// knowledge/knowledge.cpp (TU 252)
// ---------------------------------------------------------------------------

// [N string-evidence, database name]  The handle is passed by value in (rsi, edx). [V]
Unk_AiEntity* GetEntityAssociatedWithGameObject(void* pKnowledge, Unk_ProcessHandle hObject);   // 0x21cab0

// ---------------------------------------------------------------------------
// player (TU of 0x49c630)
// ---------------------------------------------------------------------------

// [DB name]  Takes a player index in edi (0 at every call seen here). [V abi]
// player-face.cpp declares it privately without the argument.
Character* GetPlayer(I32 index);   // 0x49c630

// ---------------------------------------------------------------------------
// Appended by o55-gaic-1 for ai/component/noise.cpp (TU 227).
// ---------------------------------------------------------------------------

// npc.cpp (TU 105): combat parameters of an NPC (DC record). [DB name GetCombatParams]
struct Unk_NpcCombatParams
{
    U8   pad_00[0x17];
    bool field_17;               // +0x17 [V 0x1d067d] selects 10 (set) or 5 as the noise range [I]
    bool field_18;               // +0x18 [V 0x263627] (o55-gai-4, charge-skill.cpp)
};
const Unk_NpcCombatParams* GetCombatParams(Character* pNpc);   // 0x9e150

// npc-manager.cpp (TU 109): &g_15700c0, and its queue of noises (+0x510 lock, +0x534/+0x538
// counters, +0x540 array of 0x60-byte records, at most 0x80). [V 0xd5780]
Unk_NpcManager* sub_00d5900();                                      // 0xd5900
void sub_00d5780(Unk_NpcManager* pMgr, U32 noiseId, const Unk_Vec4* pPos, Process* pSource,
                 Process* pOwner, bool flag, float scale);          // 0xd5780 queue a noise [I]

// knowledge.cpp (TU 252): list ends of the knowledge's entity list (+0xc0 first node,
// +0xb8 sentinel).  Two pairs with identical bodies. [V]
struct Unk_AiEntityNode;
Unk_AiEntityNode* sub_021db50(void* pKnowledge);   // 0x21db50 *(+0xc0)
Unk_AiEntityNode* sub_021db60(void* pKnowledge);   // 0x21db60 +0xb8
Unk_AiEntityNode* sub_021b810(void* pKnowledge);   // 0x21b810 *(+0xc0)
Unk_AiEntityNode* sub_021b820(void* pKnowledge);   // 0x21b820 +0xb8

// Stimulus record handed to the knowledge (TU 255, no path; constructor 0x228b30, vtable
// 0x14964a8 derived from 0x14963a0).  0x70 bytes. [V 0x228b30, 0x1d0851..0x1d0b79]
struct Unk_AiNoiseEvent
{
    void*             m_vtbl;       // +0x00 [V]
    U32               field_08;     // +0x08 [V] serial (g_1586aa0, never 0)
    U32               field_0c;     // +0x0c [V] from GetContextProcess()->+0xb0->+0x10
    Unk_Vec4          field_10;     // +0x10 [V] position in the NPC's parent space
    Unk_Vec4          field_20;     // +0x20 [V] direction in the NPC's parent space
    Unk_ProcessHandle field_30;     // +0x30 [V] (12 bytes copied)
    Unk_ProcessHandle field_40;     // +0x40 [V]
    float             field_50;     // +0x50 [V] 1.0 by default; intensity
    float             field_54;     // +0x54 [V] 1.0 by default
    U32               field_58;     // +0x58 [V] 0; noise settings id
    U32               field_5c[4];  // +0x5c [V] first word -1 by default; copied from settings +0x10
    U8                field_6c;     // +0x6c [V] 0
    U8                field_6d;     // +0x6d [V] 0
    U8                pad_6e[2];

    Unk_AiNoiseEvent();             // 0x228b30
};
void sub_021d810(void* pKnowledge, const Unk_AiNoiseEvent* pEvent);   // 0x21d810 (knowledge.cpp)

// tension.cpp (TU 628).  Compared with 3. [V]
I32  sub_0649970();                                                     // 0x649970
// net-event-npc.cpp (TU 452). [V abi at 0x1d04e7]
void sub_0428eb0(U32 noiseId, const Unk_Vec4* pPos, Process* p1, Process* p2, float f);   // 0x428eb0
// net-info.cpp (TU 445): called on g_15dee08 (rdi set, then replaced by the callee). [V]
bool sub_0418770(void* p);                                              // 0x418770
extern U8 g_15dee08[];        // net game state; byte +0x32 set in network games (same as tu_0395.cpp)
// projectile-process.cpp (TU 661): the process a projectile reports as its source [I].
Process* sub_06778e0(Process* pProjectile);                             // 0x6778e0
extern U8 g_160e510[];        // type record tested before sub_06778e0 (owner TU UNRESOLVED) [V]
extern U8 g_158b818[];        // type record whose +0x610 {rec, id} names an owner (owner TU UNRESOLVED) [V]
extern const char* g_1519620[0x49];   // names of the noise types 0..0x48 ('invalid-data' above) [V]
extern U8 g_15761d0[];        // byte +2: AI noise processing disabled [I] (owner TU UNRESOLVED)

// ---------------------------------------------------------------------------
// Appended by o55-gaic-1 for ai/component/npc-spawn-info.cpp (TU 207).
// ---------------------------------------------------------------------------

// TU 216 (no path): the DC module of the AI archetypes and weapon skills (g_151a138, .data).
// sub_01b0e70 refreshes the module when its generation changed and returns its data;
// sub_01b0e10 returns the archetype record of an id (DC lookup in that module). [V]
struct Unk_AiDcData
{
    U32              field_00;
    StringId32       m_skillModule;   // +0x04 [V] module id of weapon-skill lookups (sub_0bc4d50)
    U8               pad_08[0x20];
    const struct Unk_DcMap* m_sniperMap;   // +0x28 [V] map read by npc-spawn-info.cpp 0x1a8fa0
};
struct Unk_AiDcModuleRef;
extern Unk_AiDcModuleRef g_151a138;
const Unk_AiDcData* sub_01b0e70(Unk_AiDcModuleRef* pRef);                    // 0x1b0e70
const void*         sub_01b0e10(Unk_AiDcModuleRef* pRef, StringId32 id);    // 0x1b0e10 archetype record [I]

// TU 875 (no path): AI debug message (printf-style, prefix 'AI: '). [V]
void sub_08737d0(const char* fmt, ...);                                     // 0x8737d0

// ---------------------------------------------------------------------------
// Appended by o55-gaico-1 for ai/coordinator/threat-group.cpp (TU 239).
// ---------------------------------------------------------------------------

// More Unk_AiEntity members, as accessors so that the struct above stays as it is. [V TU 239]
static inline I32 Unk_AiEntityField24(const Unk_AiEntity* e)          // +0x24 compared signed (max kept by 0x1ffb10)
{
    return *(const I32*)((const U8*)e + 0x24);
}
static inline const Unk_AiFrame& Unk_AiEntityField28(const Unk_AiEntity* e)   // +0x28 frame stamp (0x2006e0, 0x200510)
{
    return *(const Unk_AiFrame*)((const U8*)e + 0x28);
}
static inline I32 Unk_AiEntityField50(const Unk_AiEntity* e)          // +0x50 compared with 3 (0x1ffc60)
{
    return *(const I32*)((const U8*)e + 0x50);
}
static inline const Unk_AiFrame& Unk_AiEntityField80(const Unk_AiEntity* e)   // +0x80 frame stamp (0x200940)
{
    return *(const Unk_AiFrame*)((const U8*)e + 0x80);
}
static inline I32 Unk_AiEntityField84(const Unk_AiEntity* e)          // +0x84 0xc0000000 = unset (0x1ffb10)
{
    return *(const I32*)((const U8*)e + 0x84);
}
static inline U32 Unk_AiEntityFlags(const Unk_AiEntity* e)            // +0x1fc flag word; bits 0x100, 0x4000,
{                                                                     // 0x10000, 0x200000 tested in TU 239
    return *(const U32*)((const U8*)e + 0x1fc);
}

// entity.cpp (TU 248).  Roles UNRESOLVED unless noted.  [V abi]
Unk_AiFrame sub_020b3c0(const Unk_AiEntity* pEntity, I32 index);   // 0x20b3c0 stamp +0x5c[index], or max(+0x60, +0x64, 0xc0000000) for -1
bool        sub_020c110(const Unk_AiEntity* pEntity);              // 0x20c110
void        sub_020d050(Unk_AiEntity* pEntity);                    // 0x20d050
I32         sub_020d080(const Unk_AiEntity* pEntity, Unk_AiFrame limit);   // 0x20d080 -1 / 0 / 1 from the ages of +0x160 and +0x15c
bool        sub_020d0c0(const Unk_AiEntity* pEntity, I32 index, Unk_AiFrame limit);   // 0x20d0c0 age of sub_020b3c0's stamp <= limit
bool        sub_020d150(const Unk_AiEntity* pEntity);              // 0x20d150
bool        sub_020d550(const Unk_AiEntity* pEntity);              // 0x20d550
bool        sub_020ec50(Unk_AiEntity* pEntity);                    // 0x20ec50

// knowledge.cpp (TU 252).  The NPC's knowledge is Character +0xf40 (Unk_NpcKnowledge). [V]
Unk_AiEntity* sub_021ce40(void* pKnowledge);   // 0x21ce40 entity of the guid at +0xd4, or NULL (tail-calls GetEntityByGuid)
bool          sub_021efd0(void* pKnowledge);   // 0x21efd0

// ---------------------------------------------------------------------------
// Appended by o55-gaic-1 for ai/component/patrol.cpp (TU 225).
// ---------------------------------------------------------------------------
void sub_00aca60(Character* pNpc, bool b);   // 0xaca60 npc.cpp: bit 27 of the flags +0xcd0 [V]
void sub_00c0bf0(Character* pNpc, U32 mode); // 0xc0bf0 npc.cpp: mode asserted < 3 [V]
extern const char* const g_1495180[5];       // patrol state names (relro) [V 0x1c9709]

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-1 for ai/behavior/behavior-throw.cpp (TU 141) and neighbours.
// Roles [I] from the call sites; argument registers [V abi].
// ---------------------------------------------------------------------------
class BoundFrame;
// npc.cpp (TU 105).  0xac0f0 / 0xc0d00 assert 'priority >= 0 && priority < kLookAimPriorityCount'
// with the message "Npc::SetLookAimMode(): Invalid priority %d" [N]; callers pass ("", 0, "")
// for (file, line, function).
// look-aim.cpp (TU 209): look/aim modes.  Base vt_1494c28 (constructor 0x1a9090 stores the
// vptr, destructor 0x1a90a0 is empty).  Every mode vtable has 7 slots (night-a, from the 14
// vtables 0x1494c28..0x1495018): D1, D0, +0x10 Update (base 0x1ab730 empty), +0x18 Evaluate,
// +0x20 clone into caller storage, +0x28 type id, +0x30 (base 0x1ab760 empty).  The base's
// +0x18/+0x20/+0x28 are __cxa_pure_virtual (import zr094EQ39Ww at 0x1494c50..0x1494c60).
// Slot names Update / Evaluate: assert function names of the buddy override (buddy-look-aim.cpp)
// [N]; vf_20 / vf_28 / vf_30 placeholders.  Evaluate returns the answer through sret
// (rdi = result, rsi = this, rdx = process).  Definitions: t1ps4/game/ai/component/look-aim.cpp.
struct Unk_BuddyLookAimResult;   // the look/aim answer (0x40 bytes), declared below
class Unk_LookAimMode
{
public:
    Unk_LookAimMode();             // 0x1a9090
    virtual ~Unk_LookAimMode();    // 0x1a90a0 (called directly on stack objects); D0 0x1a90b0
    virtual void Update(Process* p);                                 // slot 2 0x1ab730 empty
    virtual Unk_BuddyLookAimResult Evaluate(Process* p) = 0;         // slot 3
    virtual Unk_LookAimMode* vf_20(void* pMem) const = 0;            // slot 4 copy into pMem (0x40 bytes)
    virtual StringId32 vf_28() const = 0;                            // slot 5 type id
    virtual void vf_30();                                            // slot 6 0x1ab760 empty
};
// vt_1494c70, 0x30 bytes: aim at a point (+0x10); +0x20 a float used as the answer's +0x34 when
// +0x24 is set; +0x25 copied to the answer's +0x30.  [V 0x1aa290, 0x1aa2c0, 0x1aa2f0]
class Unk_LookAimAtPoint : public Unk_LookAimMode
{
public:
    Unk_LookAimAtPoint(const Unk_Vec4& pos, bool flag);               // 0x1aa290
    Unk_LookAimAtPoint(const Unk_Vec4& pos, float f, bool flag);      // 0x1aa2c0
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);             // 0x1aa2f0
    virtual Unk_LookAimMode* vf_20(void* pMem) const;                // 0x1aa3a0
    virtual StringId32 vf_28() const;                                // 0x1ab6c0 0x81e8ecb9
    Unk_Vec4 m_pos;    // +0x10 [V]
    float    m_20;     // +0x20 [V] 0 or the float argument
    bool     m_24;     // +0x24 [V] m_20 given
    bool     m_25;     // +0x25 [V] flag
};
// vt_1494eb0, 8 bytes: no data, implicit (inline) constructor [V behavior-throw-grenade.cpp].
// Evaluate: the NPC's current target entity (two points). [V 0x1a94e0]
class Unk_LookAimMode_1494eb0 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);             // 0x1a94e0
    virtual Unk_LookAimMode* vf_20(void* pMem) const;                // 0x1ab7f0
    virtual StringId32 vf_28() const;                                // 0x1ab660 0xea85140b
};
void sub_00ac0f0(Character* pNpc, const char* file, U32 line, const char* func, Unk_LookAimMode* pMode,
                 U32 priority, float f);                                   // 0xac0f0 set look/aim mode
void sub_00c0d00(Character* pNpc, const char* file, U32 line, const char* func, U32 priority);   // 0xc0d00 reset to the default mode
bool sub_00b7a30(Character* pNpc, Unk_AiEntity* pEntity, BoundFrame* pOut);   // 0xb7a30 throw target frame of an entity [I]
// throw-probe.cpp (TU 260): probe a throw at pEntity; fills pOut (+0x10 target position) and the
// pick-up/throw controller parameters pCtrlParams.
bool sub_0230d70(Character* pNpc, Unk_AiEntity* pEntity, const void* pTarget, void* pOut, void* pCtrlParams);   // 0x230d70
// pick-up-controller.cpp (TU 188): constructor of a 0xe0-byte controller parameter block
// (+0 = 0, +0x10 and +0x70 BoundFrames, +0xd0 = 1.0f).
void sub_016c170(void* pParams);   // 0x16c170
// ai-game-util.cpp (TU 119).
bool sub_01067c0(Unk_AiEntity* pEntity);   // 0x1067c0
// nav-character.cpp (gamelib TU 874).
void sub_086a6b0(Character* pNpc, const Unk_Vec4* pPos);   // 0x86a6b0
void sub_08691d0(Character* pNpc, const char* file, U32 line, const char* func);   // 0x8691d0 (callers pass "", 0, "")
void sub_0869210(Character* pNpc, const char* file, U32 line, const char* func);   // 0x869210 counterpart of 0x8691d0
// npc.cpp (TU 105).
bool sub_00a3fb0(Character* pNpc, const Unk_Vec4* pPos, bool b);   // 0xa3fb0
bool sub_00a4510(Character* pNpc);                                 // 0xa4510
// cover-controller.cpp (TU 202): the controller at npc +0x610 -> +8 -> +8.
void sub_01978b0(void* pCoverCtrl);                                // 0x1978b0
void sub_01979d0(void* pCoverCtrl, const BoundFrame* pFrame);      // 0x1979d0
void sub_0197b60(void* pCoverCtrl);                                // 0x197b60
// pick-up-controller.cpp (TU 188): float threshold looked up for an anim state (0xa24498ec table) [I].
const float* sub_016c130(const void* p);                           // 0x16c130
// dialog-manager.cpp (common/audio, TU 10; belongs with the dialog manager declarations in
// unk/common-audio.h, which needs UNK_HASHTABLE_H_FILE: kept here).  Callers pass g_1565d90
// and g_16207d0 (empty ConversationHandle, unk/sfx-process.h).
class ConversationHandle;
void sub_0017270(void* pMgr, StringId32 id, Character* pNpc, const void* a, const ConversationHandle* pHandle,
                 const void* b);   // 0x17270 (reads pNpc +0xa8)

// ---------------------------------------------------------------------------
// Appended by o55-gkn-1 for ai/knowledge/target-appraiser.cpp (TU 250).  [V abi]
// ---------------------------------------------------------------------------
// knowledge.cpp (TU 252).  The entity list at +0xb0 is intrusive: an entity's first qword is
// the next entity, +0xb0 itself is the sentinel. [V 0x214fa0]
Unk_AiEntity* GetEntityByGuid(void* pKnowledge, U32 guid);   // 0x21ce60 [DB name] NULL when absent
Unk_AiEntity* sub_021ac60(void* pKnowledge);                 // 0x21ac60 *(+0xb0): first entity
Unk_AiEntity* sub_021ac70(void* pKnowledge);                 // 0x21ac70 +0xb0: end sentinel
// entity.cpp (TU 248): 3 when +0x48 == 5, else from the entity's process; compared with 3. [V]
I32 sub_020c870(const Unk_AiEntity* pEntity);                // 0x20c870 role UNRESOLVED
// npc-manager.cpp (TU 109): when (I32)+0x04 <= 0, increment it and return true. [V]
bool sub_00c9f30(Unk_NpcManager* pMgr);                      // 0xc9f30 role UNRESOLVED
// npc-manager.cpp (TU 109): a second out-of-line constructor with the same body as 0xd5af0
// (same lock, same "" strings).  Separate type because both constructors take no
// arguments; destructor inlined as in Unk_NpcManagerAccess. [V 0x214da0]
struct Unk_NpcManagerAccessB
{
    Unk_NpcMgrLock* m_pLock;     // +0x00 [V] &g_1575510
    const char*     field_08;    // +0x08 [V] ""
    const char*     field_10;    // +0x10 [V] ""
    U32             field_18;    // +0x18 [V] 0
    U32             pad_1c;
    Unk_NpcManager* m_pMgr;      // +0x20 [V] &g_15700c0

    Unk_NpcManagerAccessB();     // 0xd59b0
    ~Unk_NpcManagerAccessB()
    {
        Unk_NpcMgrLock* pLock = m_pLock;
        __builtin_ia32_sfence();
        I64 id = Unk_NpcMgrLockOwnerId();
        if (pLock->m_owner == id && --pLock->m_count == 0)
            __sync_lock_test_and_set(&pLock->m_owner, (I64)0);
    }
};
extern U8 g_1586a80;   // .bss debug switch: target-appraiser.cpp re-counts with the NPC manager (owner UNRESOLVED) [V 0x2157e4]

// Appended by o55-caudio-5 for the music manager of TU 12 (src/unsorted/tu_0012.cpp).
// faction.cpp (TU 68): faction index (+0x100 of sub_04aac60(index)), 2 without one. [V 0x62b50]
U8   sub_0062b50(I32 index);                                            // 0x62b50
// npc-manager.cpp (TU 109): copy the manager's NPC handles (count +0x40, array +0x48) to
// pOut and return the count. [V 0xd2060]  The caller in TU 12 passes 8 handles.
U32  sub_00d2060(Unk_NpcManager* pMgr, Unk_ProcessHandle* pOut);       // 0xd2060
// npc-snapshot.cpp: NpcSnapshot type record (same declaration as demeanor-helper.cpp's).
const void* sub_00c6a30();                                              // 0xc6a30
// t1ps4 tasks/task.cpp (TU 626): id of kind `kind` for a task node (same prototype as the definition).
struct Unk_TaskNode;
StringId32 sub_0648fa0(int kind, Unk_TaskNode* pNode);                  // 0x648fa0

// Appended by o55-gctl-1 for ai/controller/traversal-controller-jump-vault.cpp (TU 194).
// ai/base/ai-game-util.cpp (TU 119): stores (a1, a2, a3, b) at +0x80..+0x8c of the object's
// sub_09f9630(anim control) block when both exist. [V 0x107320]
void sub_0107320(Process* pObj, U32 a1, U32 a2, U32 a3, bool b);


// ---------------------------------------------------------------------------
// Appended by o55-gagt-1 for ai/agent/npc-snapshot.cpp (TU 107).  Argument registers [V abi];
// roles [I] from the call sites in Npc::RefreshSnapshot (0xc5e20) unless noted.
// ---------------------------------------------------------------------------
class ProcessSnapshot;
// game-character.cpp (TU 104): GameCharacter's RefreshSnapshot (slot +0x178 of vtable 0x147eac0),
// called non-virtually first by Npc::RefreshSnapshot. [V 0xc5e43]
void sub_0093180(Character* pChar, ProcessSnapshot* pSnapshot);
// common/ai/npc-snapshot-common.cpp (TU 7, one function): the NPC snapshot fill shared with
// another build [I]; called second by Npc::RefreshSnapshot. [V 0xc5e4e]
void sub_0011170(Character* pNpc, ProcessSnapshot* pSnapshot);
// npc.cpp (TU 105): current weapon id (same prototype as demeanor-helper.cpp's local one).
U32  sub_00bf460(Process* pNpc);
// ai/base/ai-game-util.cpp (TU 119): 0, 2 or 3 from the weapon (NULL: 0). [V 0x106270]
U32  sub_0106270(void* pWeapon);
// weapon/process-weapon-base.cpp (TU 684).  The weapon is npc slot +0x718's result.
U32  sub_06c0f30(const void* pWeapon);   // 0x6c0f30 returns +0x6e4 [V]
U32  sub_06c11b0(void* pWeapon);         // 0x6c11b0
// player/player.cpp (TU 482): handle in slot `index` (0 or 1) of g_15e19a0, else {NULL, 0}. [V]
Unk_ProcessHandle sub_04aac00(I32 index);
// combat-coordinator.cpp (TU 236).  The object is the one at npc +0xec0 (type UNRESOLVED).
Unk_AiFrame sub_01dec30(void* pObj);                              // 0x1dec30 sret [V]
Unk_AiFrame sub_01ded80(void* pObj, Unk_ProcessHandle hTarget);   // 0x1ded80 sret, handle in (rdx, ecx) [V]
// TU 206 (no path): a vector of the NPC (sret), second argument a bool (dl). [V abi]
Unk_Vec4 sub_01a5a10(Character* pNpc, bool b);
// TU 586 (no path): out-of-line constructor of an 8-byte value that stores 0 (also called by
// Npc::Npc 0x95c20).  Type name UNRESOLVED. [V 0x5d2090]
struct Unk_05d2090
{
    U64 m_value;
    Unk_05d2090();   // 0x5d2090
};
// Type record tested on an NPC's own record (Process +0x38) at 0xc6328; owner UNRESOLVED
// (also read by TUs 16, 53, 105, 109, 119, 165, 176, 183). [V]
extern Unk_TypeRecord g_15790d0;

// ---------------------------------------------------------------------------
// Appended by o55-gaip-1 for ai/ai-process.cpp (TU 93).  Argument registers [V abi]; roles
// UNRESOLVED unless noted (all are called once per frame or per DC (re)load by ai-process.cpp).
// ---------------------------------------------------------------------------
// npc-manager.cpp (TU 109): a third out-of-line constructor with the body of 0xd5af0 (same lock,
// same "" strings); destructor inlined. [V 0x8ab69]
struct Unk_NpcManagerAccessC
{
    Unk_NpcMgrLock* m_pLock;     // +0x00 [V] &g_1575510
    const char*     field_08;    // +0x08 [V] ""
    const char*     field_10;    // +0x10 [V] ""
    U32             field_18;    // +0x18 [V] 0
    U32             pad_1c;
    Unk_NpcManager* m_pMgr;      // +0x20 [V] &g_15700c0

    Unk_NpcManagerAccessC();     // 0xd5b90
    ~Unk_NpcManagerAccessC()
    {
        Unk_NpcMgrLock* pLock = m_pLock;
        __builtin_ia32_sfence();
        I64 id = Unk_NpcMgrLockOwnerId();
        if (pLock->m_owner == id && --pLock->m_count == 0)
            __sync_lock_test_and_set(&pLock->m_owner, (I64)0);
    }
};
void sub_00c8c70(Unk_NpcManager* pMgr);   // 0xc8c70 (npc-manager.cpp)
void sub_00cd310(Unk_NpcManager* pMgr);   // 0xcd310 (npc-manager.cpp)
void sub_00d15f0(Unk_NpcManager* pMgr);   // 0xd15f0 (npc-manager.cpp)
void sub_009a1d0(Process* pNpc);          // 0x9a1d0 (npc.cpp)
void sub_00b8ad0(Process* pNpc);          // 0xb8ad0 (npc.cpp)
// TU 216 (no path): called with &g_151a138 (the AI DC module ref).
void sub_01b0db0(Unk_AiDcModuleRef* pRef);   // 0x1b0db0
// simple/simple-npc-manager.cpp (TU 117): called on g_1575e50 (layout UNRESOLVED).
void sub_00fd100(void* pMgr);             // 0xfd100
extern U8 g_1575e50[];
// TU 907 (no path): empty function, called on g_1693b80 (layout UNRESOLVED).
void sub_08a8e90(void* p);                // 0x8a8e90
extern U8 g_1693b80[];
// net/net-game-manager.cpp (TU 424): called on g_15d5d40 in network games (same U8[] view as
// tu_0395.cpp's).
void sub_03fce40(void* pMgr);             // 0x3fce40
extern U8 g_15d5d40[];
// action-pack-mgr (unk/nav.h sub_0896670 on g_167b580) is also called by sub_008ab50.
// ai-process.cpp (TU 93) functions called from other TUs.
void sub_008aa50();   // 0x8aa50 register the AI script observer (GameInitInternal)
void sub_008aaa0();   // 0x8aaa0 spawn the AiProcess if it is not alive (GameLoopUpdate)
void sub_008ab50();   // 0x8ab50 per-frame AI manager updates (called by 0x6490e0)


// Appended by o55-gagt-1 for ai/agent/body-manager.cpp (TU 110).
// faction.cpp (TU 68): returns 0 (`xor eax, eax`); stored as a byte flag.  Same prototype as
// process-platform.cpp's local one.  Role UNRESOLVED. [V 0x62a30]
bool sub_0062a30();

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-2 for ai/behavior/behavior-interact-env-utils.cpp (TU 151).
// ---------------------------------------------------------------------------
// The NPC's search knowledge: knowledge (+0xf40) -> +0x118 [V 0x11f37b] (search-knowledge.cpp, TU 256).
struct Unk_SearchKnowledge;
static inline Unk_SearchKnowledge* Unk_NpcSearchKnowledge(const Character* pNpc)
{
    return *(Unk_SearchKnowledge* const*)((const U8*)Unk_NpcKnowledge(pNpc) + 0x118);
}
// search-knowledge.cpp (TU 256): pPosDir = {position, direction} [V 0x11f3ad]; roles UNRESOLVED.
void sub_0229a60(Unk_SearchKnowledge* pSk, const Unk_Vec4* pPosDir, const Unk_Vec4* pPos);
// nav-character.cpp (gamelib TU 874).  Identical to the declaration in unk/ai-controller.h
// (work in progress by another agent; that header currently clashes with this one on
// sub_016c130), repeated here so TU 151 need not include it.  Drop when the clash is fixed.
struct Unk_NavCharacter;
bool sub_0869260(const Unk_NavCharacter* pChar);
// player.cpp (TU 482): checked downcast (type bit g_15e19e0+0x14), NULL-safe [V]; the player [I].
Process* sub_049c950(Process* p);

// ai-game-util.cpp (TU 119), declared by o55-gctl-1 for pick-up-controller.cpp (TU 188).
// PickupItemImmediate [string-evidence: DB name]; result unused by the caller [I: pointer]. [V abi]
void* PickupItemImmediate(Character* pNpc, Process* pItem);   // 0x1059c0
U32   sub_0105710(Process* pItem);                            // 0x105710 key of the item's overlay set [I]

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-2 for ai/behavior/behavior-check-dead.cpp (TU 156) and
// behavior-give.cpp (TU 145).  [V abi] unless noted; roles [I].
// ---------------------------------------------------------------------------
// look-aim.cpp (TU 209): in-place storage for one look/aim mode (0x40 bytes).  The constructor
// installs a default mode (vt 0x1494dd8); assignment destroys the held mode (slot 0) and has the
// source clone itself into the storage (slot +0x20).
class Unk_LookAimStorage
{
public:
    Unk_LookAimStorage();                                            // 0x1ab570
    ~Unk_LookAimStorage();                                           // 0x1ab580
    Unk_LookAimStorage& operator=(const Unk_LookAimMode& mode);      // 0x1ab5d0
    Unk_LookAimStorage& operator=(const Unk_LookAimStorage& other);  // 0x1ab600
    Unk_LookAimMode* Get();                                          // 0x1ab5b0 returns this
    const Unk_LookAimMode* Get() const;                              // 0x1ab5c0 returns this (night-a)
    void* m_data[8];
};
// search-look-aim.cpp (TU 222): a look/aim mode with no data (vt 0x14950c0); destroyed through
// the base destructor 0x1a90a0 [V 0x129606].
class Unk_SearchLookAimMode : public Unk_LookAimMode
{
public:
    Unk_SearchLookAimMode();   // 0x1bf200
    ~Unk_SearchLookAimMode() override {}
    // Slots of vt_14950c0 (night-a, from the vtable).
    virtual void Update(Process* p);                         // 0x1bf240
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);     // 0x1bfa50
    virtual Unk_LookAimMode* vf_20(void* pMem) const;        // 0x1c7b00
    virtual StringId32 vf_28() const;                        // 0x1bf230
    virtual void vf_30();                                    // 0x1bfc70
};

// npc.cpp (TU 105): find a point near pPos (out *pOut); radius 2.0 and 0 passed by
// behavior-check-dead.cpp.  Roles of a3..a5 UNRESOLVED.
bool sub_00c1a40(Character* pNpc, Unk_Vec4* pOut, const Unk_Vec4* pPos, U32 a3, float a4, float a5);

// nav-character.cpp (gamelib TU 874).
struct Unk_NavControl;   // unk/nav.h
struct Unk_NavMoveParams   // 0x20 bytes on the stack [V 0x129cdb]
{
    float m_00;            // +0x00 0.1
    U32   m_04;            // +0x04
    U32   m_08;            // +0x08 0
    U32   m_0c;            // +0x0c 1
    U64   m_10;            // +0x10 0
    U8    m_18[5];         // +0x18 0 (one store with +0x10..)
    U8    pad_1d[3];
};
void            sub_0869710(Character* pNpc, const Unk_Vec4* pPosPs, const Unk_NavMoveParams* pParams);   // move to (parent space)
void            sub_08721b0(Character* pNpc, U32 a1, U32 a2);
U32             sub_086b7c0(const Character* pNpc);            // (+0x600)->+0x208 move state
Unk_ProcessFrames sub_086b8b0(const Character* pNpc);         // frames of the current move (sret)
Unk_NavControl* sub_08681a0(const Character* pNpc);            // +0x5f8
void            sub_08693d0(Character* pNpc, const Unk_Vec4* pPosPs);   // return value UNRESOLVED (unused)
void            sub_0869fc0(Character* pNpc, float f);
bool            sub_0869230(const Character* pNpc);            // (+0x600)->+0x10->+0x10 == g_1512f70

// npc-follow.cpp (TU 112): follow settings filled by a behaviour's vf_38 and evaluated by
// EvaluateFollowPosition [N] (result 6 = keep following [I]).  Members from BehaviorGive's
// stack copy (0x117332); names m_pDcSettings / m_hLeader from asserts [N].
struct Unk_FollowSettings
{
    U32               field_00;       // +0x00 0
    U32               pad_04;
    const void*       m_pDcSettings;  // +0x08 [N]
    Unk_ProcessHandle m_hLeader;      // +0x10 [N]
    U8                field_20;       // +0x20 false
    U8                pad_21[3];
    float             field_24;       // +0x24 3.0
    U8                field_28;       // +0x28 false; bit 0: near threats found (CalculateThreats) [V 0xdc279]
    U8                pad_29[7];
    // o55-gagt-3 (npc-follow.cpp): +0x30..+0x5f from GetDirectionWs 0xdb950, 0xdbbe0, 0xdc2c0 and
    // CalculateThreats 0xdbd80.  field_20 bit 2: m_dir is valid [V 0xdba4f, 0xdc4e5].  The former
    // field_50 (one 16-byte zero store) is the two bit arrays below (the stores merge). [V]
    Unk_Vec4          m_leaderPos;    // +0x30 [V] leader position (0xdbbe0) [I role]
    Unk_Vec4          m_dir;          // +0x40 [V] direction used when field_20 bit 2 is set [I role]
    U64               m_threats[1];   // +0x50 [V] one bit per threat index (AiThreatGroup) [I role]
    U64               m_nearThreats[1]; // +0x58 [N 'm_nearThreats.CountSetBits()>0']

    Unk_FollowSettings() : field_00(0), m_pDcSettings(NULL), field_20(0), field_24(3.0f), field_28(0)
    {
        m_hLeader.m_pRec = NULL;
        m_hLeader.m_id = 0;
        m_threats[0] = 0;
        m_nearThreats[0] = 0;
    }

    // npc-follow.cpp (TU 112), o55-gagt-3.
    Unk_Vec4 GetDirectionWs(Character* pNpc, bool bFromLeader) const;   // 0xdb950 [N]
    void     sub_00dbbe0(Character* pNpc);                              // 0xdbbe0 refresh m_leaderPos
    void     CalculateThreats(Character* pNpc);                         // 0xdbd80 [N]
    void     sub_00dc2c0(Character* pNpc);                              // 0xdc2c0 m_dir away from the near threats
};
struct Unk_FollowEval { I32 m_result; U32 pad_04[3]; };
void EvaluateFollowPosition(Character* pNpc, const Unk_FollowSettings* pSettings, void* pNpc2bb0,
                            Unk_FollowEval* pOut);   // 0xdc500 [N]; return value UNRESOLVED (unused)

// item-pickup.cpp (TU 355): the DC list of item pickups (LookupPointer of 0x95dc9038 or
// 0x8700224c by a g_15dee08 flag).  Entries 0x2c bytes, keyed by +0x00. [V 0x117a40]
struct Unk_ItemPickupEntry
{
    U32 m_id;          // +0x00 [V]
    U32 field_04;      // +0x04 [V] -> ItemPickup +0x420 (o55-gint-1, 0x2c0b7a)
    U32 field_08;      // +0x08 [V] matched against the spawn-info name id when m_id is not found (0x2c0b00)
    U32 field_0c;      // +0x0c [V] kind: 1 sets interact definition 0x506a841a; <= 1 scaled amounts (0x2c0b63)
    U32 field_10;      // +0x10 [V]
    I32 field_14;      // +0x14 [V] minimum amount (signed compare 0x2c0b96)
    I32 field_18;      // +0x18 [V] maximum amount
    U32 field_1c;
    U32 field_20;
    U32 field_24;      // +0x24 [V] (0x2c107d)
    U32 field_28;      // +0x28 [V] shimmer setting id (0x2c0c23)
};
struct Unk_ItemPickupList
{
    U32                  m_count;     // +0x00 [V]
    U32                  pad_04;
    Unk_ItemPickupEntry* m_entries;   // +0x08 [V]
};
const Unk_ItemPickupList* sub_02c07f0();

// ---------------------------------------------------------------------------
// Appended by o55-gagt-2 for ai/agent/npc-action-pack-util.cpp (TU 108).  Argument registers
// [V abi]; roles [I] unless noted.  Action packs: unk/nav.h.
// ---------------------------------------------------------------------------
class Unk_ActionPack;   // unk/nav.h
// TU 102 (no path): DC records looked up by string id in the AI DC module (sub_01b0e70(&g_151a138)
// then sub_0bc4d50(id, module +0x00, 0)).  [V 0x90c20, 0x90c50]
struct Unk_TapAnimName
{
    const char* m_name;   // +0x00 [V 0xc6f3f] returned as the name of a traversal pack
};
const Unk_TapAnimName* sub_0090c20(StringId32 id);   // 0x90c20
// Table of 0x38-byte entries searched by 0xc6f50. [V]
struct Unk_TapAnimSetEntry
{
    U32        m_id;        // +0x00 [V] compared with the character's +0xa78 record +0x2c
    U32        pad_04;
    const U32* m_pIdsA;     // +0x08 [V] compared with sub_08682a0 of the character
    U32        m_numIdsA;   // +0x10 [V]
    U32        pad_14;
    const U32* m_pIdsB;     // +0x18 [V] compared with the movement mode
    U32        m_numIdsB;   // +0x20 [V]
    U8         pad_24[0xc];
    I32        field_30;    // +0x30 [V] summed over the matching entries by 0x162240 (o55-gctl-5)
    U32        pad_34;
};
struct Unk_TapAnimSet
{
    const Unk_TapAnimSetEntry* m_pEntries;   // +0x00 [V]
    I32                        m_count;      // +0x08 [V] compared signed
};
const Unk_TapAnimSet* sub_0090c50(StringId32 id);   // 0x90c50
// npc-action-pack-util.cpp (TU 108) 0xc6f50: next matching entry from *pIndex on (declaration added by
// o55-gctl-5 for traversal-controller.cpp TU 182; definition in TU 108).
class TraversalActionPack;   // unk/nav.h
const Unk_TapAnimSetEntry* sub_00c6f50(const TraversalActionPack* pTap, Unk_NavCharacter* pChar, I32* pIndex);
// TU 103 (no path): a score of a perch-type pack for a world position (0xc7910 accepts <= 0.3).
float sub_0092b00(const Unk_ActionPack* pAp, const Unk_Vec4& posWs);   // 0x92b00 [V xmm0 return]
// TU 99 (no path): the process of the pack's handle (+0xb8 record, +0xc0 id), NULL when stale.
Process* sub_008f480(const Unk_ActionPack* pAp);   // 0x8f480
// cinematic-action-pack.cpp (TU 101): DC records of a cinematic pack for a character; both are
// typed DC pointers (type word at -4: 0x4d16731a / 0x3288e05f, resp. 0x3abf9607). [V]
struct Unk_CapAnimDef
{
    U8  pad_00[8];
    U32 field_08;   // +0x08 [V] 0: the animations need an apReference channel (0xc71f2, message text)
};
struct Unk_CapAnimSimple
{
    U8  pad_00[8];
    U32 m_animId;   // +0x08 [V] looked up with sub_09f99e0
};
const Unk_CapAnimDef*    sub_008fec0(const Unk_ActionPack* pAp, Character* pNpc);   // 0x8fec0
const Unk_CapAnimSimple* sub_008ff90(const Unk_ActionPack* pAp, Character* pNpc);   // 0x8ff90
// cinematic-controller.cpp (TU 192): list of 0x48-byte animation entries. [V 0xc71a1]
struct Unk_CapAnimEntry
{
    U32 m_animId;   // +0x00 [V]
    U8  pad_04[0x44];
};
struct Unk_CapAnimList
{
    const Unk_CapAnimEntry* m_pEntries;   // +0x00 [V]
    U32                     m_count;      // +0x08 [V] compared unsigned
};
const Unk_CapAnimList* sub_018b6d0(const Unk_ActionPack* pAp, Character* pNpc);   // 0x18b6d0
// npc.cpp (TU 105): world position of the current target entity (zero without one) [V sret]; and
// the same entity's sub_02118a0 vector in the NPC's parent space (zero without one).
Unk_Vec4 sub_00bad00(Character* pNpc);   // 0xbad00
Unk_Vec4 sub_00baca0(Character* pNpc);   // 0xbaca0
// weapon/turret.cpp (TU 679): bool test of a turret process against a world position.
bool sub_06b1a00(Process* pTurret, const Unk_Vec4& posWs);   // 0x6b1a00

// ---------------------------------------------------------------------------
// Appended by o55-gagt-3 for ai/agent/npc-follow.cpp (TU 112).  Argument registers [V abi];
// roles [I] unless noted.  The follow settings are Unk_FollowSettings above.
// ---------------------------------------------------------------------------
class Unk_CoverActionPack;      // unk/nav.h
struct Locator;                 // unk/bound-frame.h
struct Unk_FeatureCoverRef;     // unk/feature.h
struct Unk_CoverApRef;          // unk/game-player.h
struct Unk_Zone;                // unk/region.h
class AiThreatGroup;            // unk/ai-coordinator.h
class NpcSnapshot;              // npc-snapshot.cpp (TU 107; layout file-local there)
// The NPC's follow evaluation, 0xa0 bytes, twice in the Npc: the current one at +0x2c50
// ('m_bHasFollowEval', Npc +0xcd8 bit 6) and the next one at +0x2bb0 ('m_bHasNextFollowEval',
// bit 7) [N asserts in UpdateCurrentFollowEval / UseNextFollowEval].  The next one is the third
// argument of EvaluateFollowPosition.  UseNextFollowEval copies it member by member: byte +0,
// seven vectors, 12 bytes at +0x80, 8 bytes at +0x90 [V 0xe3caf..0xe3d4c].
struct Unk_NpcFollowEval
{
    U8       m_flags;     // +0x00 [V] bit 1 tested by 0x12c7ce (create a cover pack), bit 3 [V 0xe3c1c]
    Unk_Vec4 field_10;    // +0x10
    Unk_Vec4 m_pos;       // +0x20 [V] with m_rot: world locator of the follow position (CreateFollowCoverAp)
    Unk_Vec4 m_rot;       // +0x30 [V]
    Unk_Vec4 field_40;    // +0x40
    Unk_Vec4 field_50;    // +0x50
    Unk_Vec4 field_60;    // +0x60
    Unk_Vec4 field_70;    // +0x70
    struct { U64 m_lo; U32 m_hi; } field_80;   // +0x80 [V] (copied as 8 + 4 bytes)
    struct { U32 m_a; U32 m_b; } field_90;     // +0x90 [V]
};
// Request record returned by sub_02387d0 (requests.cpp TU 265): the slot's request when its
// type word is 0x32b6f90c, else NULL. [V 0x2387d0]
struct Unk_02387d0
{
    U8                    pad_00[8];
    StringId32            field_08;   // +0x08 [V] DC settings id (LookupPointer)
    U8                    pad_0c[0x34];
    Unk_ProcessHandleRec* field_40;   // +0x40 [V] leader handle record
    U32                   field_48;   // +0x48 [V] leader process id
    U32                   pad_4c;
    U8                    field_50;   // +0x50 [V 0x265e85] bit 0: leader valid [I] (appended by o55-gskill-1)
};
const Unk_02387d0* sub_02387d0(const void* pSlot);   // 0x2387d0 (requests.cpp); slot = Npc +0xf88
// knowledge.cpp (TU 252): the threat group of an NPC's knowledge (+0x130). [V 0x21de90]
AiThreatGroup* sub_021de90(void* pKnowledge);
// npc.cpp (TU 105).
void*     sub_00a07b0(Character* pNpc);   // 0xa07b0 returns +0xf58 (object with a vf_68(npc, settings*) slot)
Unk_Zone* sub_00b8630(Character* pNpc);   // 0xb8630 returns +0x42d0 (the NPC's AI zone [I])
// npc-snapshot.cpp (TU 107): checked downcast to NpcSnapshot (same prototype as the definition).
const NpcSnapshot* sub_00c6a40(const ProcessSnapshot* p);
// npc-action-pack-util.cpp (TU 108, o55-gagt-2): same prototypes as the definitions.
struct Locator;   // unk/bound-frame.h (forward declaration added by o55-gagt-2: sub_00c8470 needs it)
Unk_CoverActionPack*       sub_00c81a0(Unk_ActionPack* pAp);
const Unk_CoverActionPack* sub_00c81c0(const Unk_ActionPack* pAp);
Unk_CoverActionPack*       sub_00c8470(Unk_CoverActionPack* pAp, U32 kind, const BoundFrame& frame, const Locator& locWs,
                                       const Unk_Vec4& a, const Unk_Vec4& b, float f);
// npc-follow.cpp (TU 112) functions.
bool     sub_00de9f0(Character* pNpc, Unk_FollowSettings* pOut);   // follow settings: behaviour, +0xf58, request
void     ProcessCoverTracker(Character* pNpc);                     // 0xde800 [N]
Unk_Vec4 sub_00e2590(const Unk_FeatureCoverRef* pRef);              // world normal of a cover record (13 callers)
bool     sub_00e38c0(Character* pNpc, Unk_FollowSettings* pOut);   // follow settings from the request slot
Unk_CoverActionPack* CreateFollowCoverAp(Character* pNpc, const Unk_FollowSettings* pSettings);   // 0xe3950 [N]
void     UpdateCurrentFollowEval(Character* pNpc);                 // 0xe3b80 [N]
void     UseNextFollowEval(Character* pNpc);                       // 0xe3c40 [N]

// ---------------------------------------------------------------------------
// Appended by o55-gagt-2 for ai/agent/npc-script-commands.cpp (TU 111).
// ---------------------------------------------------------------------------
#include "unk/bound-frame.h"   // BoundFrame (member of the script command block)
#include "unk/process-handle.h"   // Unk_ProcessHandle
struct Unk_SsGroupInstance;    // unk/state-script.h

// The NPC's current script command (npc.h 'Npc::ScriptCommand', assert text
// 'cmd.m_command.m_type != Npc::ScriptCommand::kCommandNone' [N]): the block at Npc +0x1120..+0x12c0
// written by the command setters of TU 111.  Offsets below are Npc offsets [V TU 111]; roles [I]
// unless noted; how the block splits into ScriptCommand / m_command is UNRESOLVED.
struct Unk_NpcScriptCommand
{
    BoundFrame        m_frame;          // +0x1120 [V] target frame of move / face commands
    Unk_ProcessHandle m_hTarget;        // +0x1180 [V] target process {rec, id}
    U32               m_type;           // +0x1190 [N m_command.m_type] command kind; 0 = kCommandNone
    U32               m_startTick;      // +0x1194 [V] clock (Process +0xb0) +0x10 at BeginScriptCommand
    U32               field_1198;       // +0x1198 [V] 0 at begin; end tick (wait) or a copied value
    U32               field_119c;       // +0x119c [V]
    U32               pad_11a0;
    float             field_11a4;       // +0x11a4 [V]
    float             field_11a8;       // +0x11a8 [V]
    U32               field_11ac;       // +0x11ac [V]
    U32               field_11b0;       // +0x11b0 [V]
    U32               field_11b4;       // +0x11b4 [V]
    U32               field_11b8;       // +0x11b8 [V]
    U32               field_11bc;       // +0x11bc [V] cleared together with +0x11c0 (one qword store)
    float             field_11c0;       // +0x11c0 [V]
    U32               field_11c4;       // +0x11c4 [V]
    U8                pad_11c8[0x28];
    U32               field_11f0;       // +0x11f0 [V]
    U32               field_11f4;       // +0x11f4 [V]
    U32               field_11f8;       // +0x11f8 [V]
    U8                m_flag0 : 1;      // +0x11fc bit 0 [V]
    U8                m_flag1 : 1;      //         bit 1 [V]
    U8                m_flag2 : 1;      //         bit 2 [V]
    U8                m_flag3 : 1;      //         bit 3 (never written in TU 111)
    U8                m_hasFrame2 : 1;  //         bit 4 [V] set when field_1220 was given (0xdb090)
    U8                m_flag5 : 1;      //         bit 5 [V]
    U8                m_flag6 : 1;      //         bit 6 [V]
    U8                pad_11fc_7 : 1;
    U8                pad_11fd[3];
    U32               field_1200;       // +0x1200 [V]
    U32               pad_1204;
    U64               field_1208;       // +0x1208 [V]
    U32               field_1210;       // +0x1210 [V]
    U8                pad_1214[0xc];
    BoundFrame        field_1220;       // +0x1220 [V] second frame (0xdb090)
    float             field_1280;       // +0x1280 [V]
    I32               field_1284;       // +0x1284 [V] ticks (seconds * 300), 0xc0000000 when negative
    U8                pad_1288[8];
    U8                m_active : 1;     // +0x1290 bit 0 [V] set by BeginScriptCommand
    U8                m_actionStarted : 1;  // bit 1 [V] m_action is cancelled at the next begin; set by the aim commands
    U8                m_bit2 : 1;       //         bit 2 [V]
    U8                m_bit3 : 1;       //         bit 3 [V]
    U8                m_bit4 : 1;       //         bit 4 [V] cleared with bit 1
    U8                pad_1290_5 : 3;
    U8                pad_1291[7];
    U64               m_action[5];      // +0x1298 [V] Unk_SsAction (unk/state-script.h; sub_076ea40 / sub_076ec60)
};
static inline Unk_NpcScriptCommand* Unk_NpcScriptCmd(Character* pNpc)
{
    return (Unk_NpcScriptCommand*)((U8*)pNpc + 0x1120);
}

// npc.cpp (TU 105).  [V abi]
bool sub_00a0ca0(Character* pNpc);   // 0xa0ca0 +0xf58 record's +0x78 == 0xde65c4dd
void sub_00bf0c0(Character* pNpc);   // 0xbf0c0 sets byte +0xce0
// 0xa1b10: bool argument, then the ("", 0, "") file/line/function triple. [V]
void sub_00a1b10(Character* pNpc, bool b, const char* file, U32 line, const char* func);
// TU 306 (no path): entry `index` (<= 0x28, else NULL) of the table at +8 of the NPC's +0xf10
// object (the NPC's skills [I]). [V 0x276670]
class Unk_Skill;
Unk_Skill* sub_0276670(const void* pSkills, U32 index);
// skill/skill.cpp (TU 282): the skill base class is declared once in unk/game-skill.h
// (SetHighPriority 0x2538f0 [string-evidence] among its members; o55-gskill-1).
#include "unk/game-skill.h"
// cover-controller.cpp (TU 202): the controller at npc +0x610 -> +8 -> +8. [V abi]
void sub_019f9a0(void* pCoverCtrl, U32 value);   // 0x19f9a0
// nav-character.cpp (gamelib TU 874): (file, line, function) triple ("", 0, ""), a position and an
// int (2 at 0xdb8a5). [V abi]
void sub_086b4c0(Character* pNpc, const char* file, U32 line, const char* func, const Unk_Vec4* pPos, I32 mode);

// Appended by o55-gagt-3 for faction.cpp (TU 68).
class NdGameObjectSnapshot;     // unk/game-object.h
// player.cpp (TU 482): snapshot of player `index` (0 or 1; slot handle in g_15e19a0) when it is a
// valid NdGameObjectSnapshot, else NULL. [V 0x4aac60]
const NdGameObjectSnapshot* sub_04aac60(I32 index);
// npc-manager.cpp (TU 109): record `index` of the limbo state (0x270 bytes each at +0x550; count
// +0x5350 'm_limboState.m_numRecords' [N assert]).  Faction byte +0x0c, flag byte +0x44 bit 0
// (read by UpdateFactionFacts). [V 0xd3d00]
struct Unk_NpcLimboRecord
{
    U8 pad_00[0xc];
    U8 m_faction;      // +0x0c [V]
    U8 pad_0d[0x37];
    U8 field_44;       // +0x44 [V] bit 0: not counted as alive [I]
};
Unk_NpcLimboRecord* GetLimboRecord(Unk_NpcManager* pMgr, I32 index);   // 0xd3d00 [N]
static inline U32 Unk_NpcLimboCount(const Unk_NpcManager* pMgr)          // +0x5350 [V]
{
    return *(const U32*)((const U8*)pMgr + 0x5350);
}

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-3 for ai/behavior/behavior-search-clear-graph.cpp (TU 158).  [V]
// ---------------------------------------------------------------------------
// 0xffffffff in .data (read, never written by the code seen): the invalid search-graph id [I];
// about 75 readers.  Owner TU UNRESOLVED.
extern U32 g_151a1c8;
// search-knowledge.cpp (TU 256): +0xa30 = a1 and +0xa70 = frame after shifting a 16-entry history
// (count +0xab0) [V 0x229e70]; roles [I].  The frame is passed by value (hidden reference).
void sub_0229e70(Unk_SearchKnowledge* pSk, I32 a1, Unk_AiFrame frame);
bool sub_022adc0(const Unk_SearchKnowledge* pSk, float f);   // 0x22adc0 +0xd00 > f
static inline U16 Unk_SearchKnowledgeFlags(const Unk_SearchKnowledge* pSk)   // +0x04 [V 0x12bcb0]
{
    return *(const U16*)((const U8*)pSk + 4);
}

// ---------------------------------------------------------------------------
// Appended by o55-gphy-1 for item-drop.cpp (TU 57).  Argument registers [V abi]; roles [I].
// ---------------------------------------------------------------------------
// weapon/process-weapon-base.cpp (TU 684): calls fn(id, entry, pCtx) for every non-empty entry of
// the weapon-definition list (0x6bee50: {I32 count; U32* ids; void** entries}) until fn returns
// false [V 0x6bf030].
typedef bool (*Unk_WeaponDefVisitFn)(U32 id, void* pEntry, void* pCtx);
void sub_06bf030(Unk_WeaponDefVisitFn fn, void* pCtx);
// weapon/processweapon.cpp (TU 662) [N string-evidence]: rolled amount from an ammo drop table
// (weapon definition +0x80) for an item id.
I32  RollAmmoDropTable(const void* pTable, StringId32 itemId);   // 0x685170
// game-inventory.cpp (TU 92): amount of itemId held (0x14 entries at +0x14 / U16 counts at +0xf4 of
// pInv; also visits the weapon list with pOwnerInv) [V 0x89f40].
U32  sub_0089f40(const void* pInv, StringId32 itemId, const void* pOwnerInv);
// ai/base/ai-game-util.cpp (TU 119): index in [lo, hi] whose running sum of weights[i] / total
// first exceeds r (a random number is drawn when r < 0); hi when none [V 0x104b50].
I32  sub_0104b50(I32 lo, I32 hi, const float* weights, float r);
// player/player.cpp (TU 482): same prototype as the local copy in melee-interactable.cpp.
bool sub_049e590(Process* pPlayer);

// Appended by o55-gbeh-4 for ai/behavior/behavior-move-to.cpp (TU 128).  [V abi]; roles [I].
// npc.cpp (TU 105): paired with sub_00c0bf0(npc, 1) when the behaviour stops.
void sub_00c0b60(Character* pNpc, U32 id, U32 mode);
// nav-character.cpp (gamelib TU 874).  MoveToActionPack [string-evidence: DB name].
void MoveToActionPack(Character* pNpc, const Unk_ActionPack* pAp, const Unk_NavMoveParams* pParams);   // 0x869a60
void sub_0872260(Character* pNpc, U32 mode);   // 0x872260 counterpart of sub_08721b0 (no id)

// ai/base/ai-game-util.cpp (TU 119).  Appended by o55-gply-5 for grenade-magnet.cpp.  [V abi]
// 0x104c60 is RandomRange (assert function name, expression 'pRange'; name not recorded in the
// DB yet): min + rand * (max - min) of a {min, max} pair; 0 (after the assert) for NULL.
float sub_0104c60(const float* pRange);   // 0x104c60
float sub_0104b10();                      // 0x104b10 thunk to sub_0c6f700 (random float [I])

// ai/base/ai-game-util.cpp (TU 119).  Appended by o55-gmisc-1.  [V 0x104ae0, 0x104b10]
float sub_0104ae0(float lo, float hi);   // lo + sub_0c6f700() * (hi - lo)
float sub_0104b10();                     // thunk: jmp sub_0c6f700 (random [0, 1))

// ---------------------------------------------------------------------------
// Appended by o55-gaic-2 for ai/component/buddy-look-aim.cpp (TU 231).  [V abi]; roles [I].
// ---------------------------------------------------------------------------
// Look/aim answer of the buddy look-aim component (0x40 bytes).  [V 0x1d2f30, 0x1d3550]
struct Unk_BuddyLookAimResult
{
    bool     m_valid;     // +0x00 [V] tested by every caller
    Unk_Vec4 field_10;    // +0x10 [V] first point (look [I])
    Unk_Vec4 field_20;    // +0x20 [V] second point (aim [I])
    bool     field_30;    // +0x30 [V] true in both constructors
    float    field_34;    // +0x34 [V] 1.0; 1.5 in the stored answer (0x1d31b5)

    Unk_BuddyLookAimResult()
        : m_valid(false), field_10(_mm_setzero_ps()), field_20(_mm_setzero_ps()), field_30(true), field_34(1.0f) {}
    Unk_BuddyLookAimResult(const Unk_Vec4& a, const Unk_Vec4& b)
        : m_valid(true), field_10(a), field_20(b), field_30(true), field_34(1.0f) {}
};

// The buddy look-aim component (0xa0 bytes: operator new(0xa0) at 0x1ac187).  A request
// (mode, priority, expiry time in clock ticks) is set by the four sub_01d34xx/sub_01d3510
// functions; Update answers it or falls back to automatic looks.  Times are Clock::m_frame
// values (1/300 s); 0xc0000000 means "never".
struct Unk_BuddyLookAim
{
    I32                    field_00;   // +0x00 [V] request mode: 0 none, 1 player, 2 position, 3 process
    I32                    field_04;   // +0x04 [V] request priority
    I32                    field_08;   // +0x08 [V] request expiry time
    I32                    field_0c;   // +0x0c [V] time of the last player look
    I32                    field_10;   // +0x10 [V] time of the last look at a nearby character
    I32                    field_14;   // +0x14 [V] time field_20 was last chosen
    I32                    field_18;   // +0x18 [V] time of the last look along the movement
    U32                    pad_1c;
    Unk_Vec4               field_20;   // +0x20 [V] direction (random idle direction / last look direction)
    Unk_Vec4               field_30;   // +0x30 [V] field_20 rotated by a slow oscillation (0x1d4710)
    Unk_BuddyLookAimResult field_40;   // +0x40 [V] last answer
    Unk_Vec4               field_80;   // +0x80 [V] requested position (mode 2)
    Unk_ProcessHandle      field_90;   // +0x90 [V] requested process (mode 3)

    Unk_BuddyLookAim();                                                       // 0x1d3240
    Unk_BuddyLookAimResult sub_01d2f30() const;                               // 0x1d2f30 returns field_40
    void sub_01d2fe0(Character* pNpc);                                        // 0x1d2fe0 update
    void sub_01d3450(Character* pNpc, const Unk_Vec4& pos, Unk_AiFrame duration, I32 priority);            // 0x1d3450 mode 2
    void sub_01d3480(Character* pNpc, const Unk_AiEntity* pEntity, Unk_AiFrame duration, I32 priority);    // 0x1d3480 mode 3, entity +0x38
    void sub_01d34e0(Character* pNpc, Unk_ProcessHandle hProcess, Unk_AiFrame duration, I32 priority);     // 0x1d34e0 mode 3
    void sub_01d3510(Character* pNpc, Unk_AiFrame duration, I32 priority);                                 // 0x1d3510 mode 1 (at most every 10 s)
    Unk_BuddyLookAimResult sub_01d3550();                                     // 0x1d3550 answer of the request
    Unk_BuddyLookAimResult sub_01d3720(Character* pNpc);                      // 0x1d3720
    Unk_BuddyLookAimResult sub_01d3ad0(Character* pNpc);                      // 0x1d3ad0
    Unk_BuddyLookAimResult sub_01d3da0(Character* pNpc);                      // 0x1d3da0
    Unk_BuddyLookAimResult sub_01d40a0(Character* pNpc);                      // 0x1d40a0
    void sub_01d4390(Character* pNpc);                                        // 0x1d4390 new random field_20
    void sub_01d4710(Character* pNpc);                                        // 0x1d4710 field_30 from field_20
};

// The NPC's look/aim holder (+0xf78; allocated by 0x1ac160) keeps the buddy component at +0x08.
// [V 0x1d2e21, 0x1b95ba]
static inline Unk_BuddyLookAim* Unk_NpcBuddyLookAim(const Character* pNpc)
{
    void* pHolder = *(void* const*)((const U8*)pNpc + 0xf78);
    return pHolder ? *(Unk_BuddyLookAim**)((U8*)pHolder + 8) : NULL;
}

// buddy-look-aim.cpp: look/aim mode vt_1495298 (8 bytes, 7 slots).  The slots after the
// destructor are declared here as new virtuals; in the original they override slots of
// Unk_LookAimMode (vt_1494c28) [I].
class Unk_BuddyLookAimMode : public Unk_LookAimMode
{
public:
    Unk_BuddyLookAimMode();                                          // 0x1d2d90
    virtual ~Unk_BuddyLookAimMode() {}                              // slot 0 0x1d4a00, slot 1 0x1d4a10
    virtual void Update(Process* p);                                 // slot 2 0x1d2f60 [N assert function]
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);             // slot 3 0x1d2dd0 [N assert function]
    virtual Unk_LookAimMode* vf_20(void* pMem) const;                // slot 4 0x1d4a30 copy into pMem
    virtual StringId32 vf_28() const;                                // slot 5 0x1d2dc0 type id 0x7de3791b
    virtual void vf_30();                                            // slot 6 0x1d3230 empty
};
bool sub_01d3290(Character* pNpc, const Unk_Vec4& target, float maxDist, float minAngle, float maxAngle);   // 0x1d3290

// ---------------------------------------------------------------------------
// Appended by o55-gaic-2 for ai/component/shooter.cpp (TU 217).  [V abi]; roles [I].
// ---------------------------------------------------------------------------
// A shooter is either an NPC or a phantom shooter (ProcessPhantomShooter, TU 96 [N: type
// factory name]): two process handles, of which one is set.  Every query resolves the NPC
// handle first and falls back to the phantom shooter.  0x20 bytes. [V 0x1b0f10, 0x1b15a0]
class ProcessPhantomShooter;   // TU 96 (no path), not reconstructed
struct Unk_AiWeaponSkill;      // DC weapon skill record (file-local in npc-spawn-info.cpp)
struct Unk_Ray;                // ray of a ray caster (file-local in ray-caster.cpp)
struct Unk_PointCurve;         // unk/game-object.h

// Firing pattern record of a weapon skill (weapon skill +0x30). [V 0x1b11af, 0x1b147d]
struct Unk_AiFiringPattern
{
    U8                    pad_00[0x38];
    const Unk_PointCurve* field_38;   // +0x38 [V] curve evaluated at the XZ distance to the target
    float                 field_40;   // +0x40 [V]
};
static inline const Unk_AiFiringPattern* Unk_WeaponSkillFiringPattern(const Unk_AiWeaponSkill* pSkill)
{
    return *(const Unk_AiFiringPattern* const*)((const U8*)pSkill + 0x30);
}

struct Unk_Shooter
{
    Unk_ProcessHandle m_hNpc;              // +0x00 [V] (name [I])
    Unk_ProcessHandle m_hPhantomShooter;   // +0x10 [V][N assert 'm_hPhantomShooter.HandleValid()']

    Unk_Shooter(Character* pNpc);                                        // 0x1b0f10
    Unk_Shooter(ProcessPhantomShooter* pPhantom);                        // 0x1b0f40
    bool                       sub_01b0f70() const;                      // 0x1b0f70 either handle valid
    const Unk_NpcCombatParams* sub_01b0fc0() const;                      // 0x1b0fc0
    float                      sub_01b10a0() const;                      // 0x1b10a0
    Unk_AiEntity*              sub_01b11e0() const;                      // 0x1b11e0 target entity (NPC only)
    const Unk_AiWeaponSkill*   sub_01b12e0() const;                      // 0x1b12e0 weapon skill
    float                      sub_01b13e0() const;                      // 0x1b13e0
    void                       sub_01b15a0();                            // 0x1b15a0 clear
    Process*                   sub_01b15c0() const;                      // 0x1b15c0 the shooter's process
    Unk_AiFrame                sub_01b16b0() const;                      // 0x1b16b0
    bool                       sub_01b17b0() const;                      // 0x1b17b0
    void*                      GetVoxController() const;                 // 0x1b1840 [N]
    void*                      sub_01b19a0() const;                      // 0x1b19a0
    Unk_Vec4                   sub_01b1a30() const;                      // 0x1b1a30
    Unk_Vec4                   sub_01b1b50() const;                      // 0x1b1b50
    void                       sub_01b1c70(const Unk_Vec4* pPos) const;  // 0x1b1c70
    bool                       sub_01b1d80() const;                      // 0x1b1d80
    Unk_Vec4                   GetDefaultLookAtPosWs() const;            // 0x1b1e10 [N]
    Process*                   sub_01b1f80() const;                      // 0x1b1f80 target process [I]
    Unk_Vec4                   sub_01b2080() const;                      // 0x1b2080
    void                       sub_01b21a0(void* p) const;               // 0x1b21a0
    float                      sub_01b22b0(Process* pTarget, const void* a2, void* a3) const;   // 0x1b22b0
    U32                        sub_01b2400(Process* pTarget, bool b, float f) const;          // 0x1b2400
    bool                       sub_01b2550() const;                      // 0x1b2550
    void                       sub_01b25d0(U32 a1, bool a2) const;       // 0x1b25d0
    Unk_Vec4                   sub_01b2700() const;                      // 0x1b2700
    bool                       sub_01b2820(bool a1, bool a2) const;      // 0x1b2820
    const void*                GetConfiguration() const;                 // 0x1b28c0 [N]
    void*                      sub_01b2a60() const;                      // 0x1b2a60
    Unk_Ray&                   GetRay(U32 index) const;                  // 0x1b2af0 [N]
    bool                       sub_01b2cb0() const;                      // 0x1b2cb0
    bool                       sub_01b2d60() const;                      // 0x1b2d60
};

// phantom-shooter TU 96 (no path), as called by shooter.cpp.  [V abi of the callees]
void*                    sub_008d8f0(ProcessPhantomShooter* p);   // 0x8d8f0 returns p + 0x510
const Unk_AiWeaponSkill* sub_008d8e0(ProcessPhantomShooter* p);   // 0x8d8e0 sub_01a8ea0(p +0x3b8)
void                     sub_008d360(ProcessPhantomShooter* p, const Unk_Vec4* pPos);   // 0x8d360
Unk_Vec4                 sub_008d3f0(ProcessPhantomShooter* p);   // 0x8d3f0
Process*                 sub_008d670(ProcessPhantomShooter* p);   // 0x8d670 process of the +0x3c0 handle
Unk_Vec4                 sub_008d710(ProcessPhantomShooter* p);   // 0x8d710
Unk_Vec4                 sub_008d850(ProcessPhantomShooter* p);   // 0x8d850
Unk_Vec4                 sub_008d900(ProcessPhantomShooter* p);   // 0x8d900
void                     sub_008d9c0(ProcessPhantomShooter* p, void* a1);   // 0x8d9c0
void                     sub_008dcc0(ProcessPhantomShooter* p, U32 a1, bool a2);   // 0x8dcc0
U32                      sub_008dfb0(ProcessPhantomShooter* p, Process* pTarget, bool b, float f);   // 0x8dfb0 (b, f unused)
const void*              sub_008e010(ProcessPhantomShooter* p);   // 0x8e010 returns p + 0x400 (configuration)
Unk_Vec4                 sub_008e020(ProcessPhantomShooter* p);   // 0x8e020
Unk_Ray*                 sub_008e0b0(ProcessPhantomShooter* p, U32 index);   // 0x8e0b0

// npc.cpp (TU 105) and nav-character.cpp (gamelib TU 874), as called by shooter.cpp.  [V abi]
Unk_Vec4 sub_00adf60(Character* pNpc);                                   // 0xadf60
bool     sub_00ada10(Character* pNpc, bool a1, bool a2);                 // 0xada10
Unk_Vec4 sub_00ae460(Character* pNpc, Process* pTarget, I32 a2, bool a3);   // 0xae460
float    sub_00ba300(Character* pNpc, Process* pTarget, const Unk_Vec4* pPos, const void* a3, void* a4);   // 0xba300 tail-calls slot +0xc78
bool     sub_00ba380(Character* pNpc);                                   // 0xba380
Unk_Vec4 sub_086afb0(Character* pNpc);                                   // 0x86afb0
Unk_Vec4 sub_086b5d0(Character* pNpc);                                   // 0x86b5d0

// ray-caster.cpp (TU 247) keeps its class file-local; only the member called from other TUs is
// declared here (same mangled name).  Proposal: move the class into this header.
class Unk_RayCaster
{
public:
    Unk_Ray* GetRay(U32 index);   // 0x20a010 [string-evidence]
};

// Appended by o55-gply-7 for player/cover-ap-tracker.cpp (TU 457).  Not reconstructed.
// cover-controller.cpp (TU 202): reference frame of a cover pack for a kind (sret BoundFrame).
// [V abi 0x197230]  Name [curated, string-evidence].
BoundFrame GetApReferenceForCover(const Unk_CoverActionPack* pAp, U32 kind, float f);
// npc.cpp (TU 105): predicate on the NPC (bool in al) [V 0xc42f0].  Role UNRESOLVED.
bool       sub_00c42f0(Character* pNpc);

// Appended by o55-gctl-2 (evade-controller.cpp): buddy-combat-logic.cpp (TU 218, not
// reconstructed): `mov al, 1; ret`, called with the object at (Npc +0xf78)->+0x00 and the NPC
// [V 0x15a7b4].  Role UNRESOLVED.
bool       sub_01b6660(void* pObj, Character* pNpc);
// buddy-combat-logic.cpp (TU 218, not reconstructed), as used by tu_0211.cpp (o55-weap-1):
// 0x120-byte object (operator new size [V 0x1ac16a]), constructor 0x1b3180; 0x1b3cb0 runs three
// steps with the NPC (role UNRESOLVED).
class Unk_BuddyCombatLogic
{
public:
    Unk_BuddyCombatLogic();   // 0x1b3180
    U8 m_data[0x120];
};
void       sub_01b3cb0(Unk_BuddyCombatLogic* pLogic, Character* pNpc);   // 0x1b3cb0
// death-hint-mgr.cpp (TU 262): register / unregister a death hint with the manager g_1586be8
// (used by tu_0264.cpp, o55-weap-1).
class NdLocatableObject;
void       sub_02356e0(NdLocatableObject* ptr);   // 0x2356e0
void       sub_0235750(NdLocatableObject* ptr);   // 0x235750
// TU 216 (tu_0216.cpp): look an id up in the module named by g_151a138's record; the first
// argument is not read (callers pass &g_151a138).  Used by tu_0224.cpp (o55-weap-1).
const void* sub_01b0eb0(void* a0, uint32_t id);   // 0x1b0eb0
// cover-controller.cpp (TU 202): a test on the cover controller (npc +0x610 -> +8 -> +8); while it
// holds, BehaviorCoverReload's start does not complete (tu_0134.cpp, o55-weap-1).  Role UNRESOLVED.
bool        sub_019dbc0(void* pCoverCtrl);   // 0x19dbc0

// Appended by o55-gctl-2 (cinematic-controller.cpp): cinematic-action-pack.cpp (TU 101), not
// reconstructed.  [V abi]
// Record returned by 0x900f0 (DC data of a cinematic pack for a character): +0x08 the animation
// list (read by 0x18b6d0), +0x10 / +0x18 the weighted entries picked by 0x901d0. [V]
struct Unk_CapWeightedAnim   // 0x14 bytes [V 0x901fa stride]
{
    U32   m_animId;   // +0x00 [V] passed to sub_0107320 (0x18d33f)
    float m_weight;   // +0x04 [V] summed by 0x901d0
    U8    pad_08[0xc];
};
struct Unk_CapAnimRecord
{
    U64                        pad_00;
    const Unk_CapAnimList*     m_pList;      // +0x08 [V 0x18b6e3]
    I32                        m_numAnims;   // +0x10 [V 0x901e5] signed
    U32                        pad_14;
    const Unk_CapWeightedAnim* m_pAnims;     // +0x18 [V 0x901f2]
};
const Unk_CapAnimRecord*   sub_00900f0(const Unk_ActionPack* pAp, Character* pNpc);   // 0x900f0
// 0x901d0: a weighted random entry of sub_00900f0's record (sub_0c6f700 random) [I], or NULL.
const Unk_CapWeightedAnim* sub_00901d0(const Unk_ActionPack* pAp, Character* pNpc);
// 0x90330: sets pack +0x178 to a frame deadline from pack +0xc0 (or -300 when bit 1 of +0xc8). [V]
void                       sub_0090330(Unk_ActionPack* pAp);

// Appended by o55-gctl-3 (script-controller.cpp).  npc.cpp (TU 105): slot +0xa0 of the npc's
// +0xad0 object with a pointer to the 64-bit id 0x759ba391b6b9ee80. [V 0xac290]
void sub_00ac290(Character* pNpc);

// Appended by o55-gskill-1 (ai/skill/lead-skill.cpp).  look-aim.cpp (TU 209): two more look/aim
// modes with no data and an implicit (inline) constructor: value-initialised temporaries zero the
// vptr, call 0x1a9090, then store the vtable; destroyed with 0x1a90a0. [V 0x266206, 0x266530]
// (night-a) f88: the target entity (eb0) when there is one, else ef8, then f40, then e20.
// ef8: a point 12 m along the NPC's path when it is longer than the +0x54 float of the NPC's
// +0x770 block, else e20's point (answer +0x30 cleared).  [V 0x1a9cc0, 0x1a9740]
class Unk_LookAimMode_1494f88 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);             // 0x1a9cc0
    virtual Unk_LookAimMode* vf_20(void* pMem) const;                // 0x1ab890
    virtual StringId32 vf_28() const;                                // 0x1ab690 0x999a317e
};
class Unk_LookAimMode_1494ef8 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);             // 0x1a9740
    virtual Unk_LookAimMode* vf_20(void* pMem) const;                // 0x1ab820
    virtual StringId32 vf_28() const;                                // 0x1ab670 0xd4dc6bae
};

// Appended by o55-gctl-4 (src/unsorted/tu_0177.cpp, the turret controller).  [V abi]
// TU 99 (no path): non-const variant of sub_008f480 (the process of the pack's +0xb8 handle,
// NULL when stale; marks the access, +0x46 = 1).
Process* sub_008f3f0(Unk_ActionPack* pAp);   // 0x8f3f0
// weapon/turret.cpp (TU 679): the turret takes pUser as its operator (NULL: released) [I role];
// 0x6b2c90 copies its +0xaa8 qword to +0xa40 / +0xa44.
void sub_06b0740(Process* pTurret, Process* pUser);   // 0x6b0740
void sub_06b2c90(Process* pTurret);                   // 0x6b2c90
// TU 85 (no path, one function, 1058 bytes): updates the float state *pState of a character on
// a turret from the turret's forward direction [I]; return value unused by TU 177.
// o55-gunk-2: returns float (xmm0 loaded from the result at 0x75d88), was void.
float sub_0075980(float* pState, Process* pChar, const Unk_Vec4& dir, bool b);   // 0x75980

// Appended by o55-gai-4 (ai/skill/charge-skill.cpp, TU 291).  [V abi and bodies]
// npc.cpp (TU 105).
void sub_00c0e20(Character* pNpc);   // 0xc0e20 sets bit 2 of byte +0xcd5
void sub_00c0e30(Character* pNpc);   // 0xc0e30 clears bit 2 of byte +0xcd5
bool sub_00b74e0(Character* pNpc);   // 0xb74e0 (+0x610)->+8->+0xb0 slot +0xb8(0xb2a7bceb) > 0; false without the object
// nav-character.cpp (gamelib TU 874): false when index >= +0x990 (unsigned) or slot +0x998[index] is
// NULL; else the controllers' (+0x610 slot +0x30) object switches to index (slot +0x118 with a2)
// unless slot +0x120 already returns it.  close-in-skill.cpp declares it privately as void.
bool sub_086a1d0(Character* pNpc, I32 index, I32 a2);   // 0x86a1d0
// entity.cpp (TU 248): 0xc0000000 unless byte +0x1e4 is negative; then stamp +0x1b0[index], or
// max(+0x1b8, +0x1b4, 0xc0000000) for -1 (the same shape as sub_020b3c0).
Unk_AiFrame sub_020ca10(const Unk_AiEntity* pEntity, I32 index);   // 0x20ca10
// entity.cpp (TU 248): bit 3 of byte +0x1fd.  Called in the assert 'pEntity->IsValid()'
// (avoid-skill.cpp 0x270e20), so it is the entity's IsValid [I: the callee is not curated].
bool sub_020aed0(const Unk_AiEntity* pEntity);   // 0x20aed0

// Appended by o55-gply-12 (player/player-move-mode.cpp, TU 468).  tasks/tension.cpp (TU 628, not
// reconstructed): no arguments, 8-bit results [V abi 0x64c120, 0x64c1b0, 0x64c2b0].  Roles UNRESOLVED.
bool sub_064c120();   // 0x64c120
bool sub_064c1b0();   // 0x64c1b0
bool sub_064c2b0();   // 0x64c2b0

// Appended by o55-gai-6 (ai/skill/infected-follow-skill.cpp, TU 287).  ai/characters/infected.cpp
// (TU 165, not reconstructed); prototypes from the callers and [V abi].
struct Unk_InfectedParams                     // the NPC's infected params (LookupPointerOrDefault(+0x1060)) [V 0x133650]
{
    U8    pad_00[0xac];
    float field_ac;                           // +0xac [V 0x2578a1] squared distance limit for a leader [I]
};
// Asserts 'NPC %s has no infected params!' (the 'GetParams' assert of infected.cpp) [V].
const Unk_InfectedParams* sub_0133640(Character* pNpc);   // 0x133640
float sub_0135d10(Character* pNpc, U32 a1);               // 0x135d10 role UNRESOLVED (xmm0 result)
// Moves *pPosWs (world) to a point found through the NPC's +0x44b8 object; false when none [I].
bool  sub_0137bf0(Character* pNpc, const Unk_Vec4* pPosWs, Unk_Vec4* pOut, float a, float b);   // 0x137bf0
// Builds a fact dictionary (0xb01c028e = the NPC's +0xa8, 0xf70f8f06 = a2) and requests id a1
// through sub_0016fc0 (g_1565d90) [V]; a dialogue request [I].
void  sub_0132e00(StringId32 a1, Character* pNpc, StringId32 a2);   // 0x132e00

// Appended by o55-gbeh-5 for ai/behavior/behavior-use-cap.cpp (TU 155).  [V abi]; roles [I].
// TU 102 (no path): a cinematic pack (type 0xac710202 is passed on, 0x90a51) for the NPC near *pPos
// within radius, or NULL (radius < 0: NULL).
Unk_ActionPack* sub_00909e0(Character* pNpc, const Unk_Vec4* pPos, float radius);   // 0x909e0
// cinematic-action-pack.cpp (TU 101): sub_00900f0's record +0x30. [V 0x90319]
U32             sub_0090310(const Unk_ActionPack* pAp, Character* pNpc);           // 0x90310

// ---------------------------------------------------------------------------
// Appended by o55-gbeh-6 for ai/behavior/behavior-search.cpp (TU 144).  [V abi]; roles [I].
// ---------------------------------------------------------------------------
// Search knowledge (search-knowledge.cpp TU 256, forward-declared above): the members written by
// BehaviorSearch start/stop.  The flags are a 24-bit run (read and written as word + byte at +4,
// so +7 belongs to another member) [V 0x1158cb].  Size UNRESOLVED.
struct Unk_SearchKnowledge
{
    U32      pad_00;
    U32      field_04_0 : 1;
    U32      field_04_1 : 1;    // +0x04 bit 1 [V] set while a BehaviorSearch runs
    U32      field_04_2 : 9;
    U32      field_04_11 : 1;   //       bit 11 [V] sub_0869260 of the last update (0x800, Unk_SearchKnowledgeFlags)
    U32      field_04_12 : 12;
    U8       field_07;          // +0x07 UNRESOLVED
    U8       pad_08[8];
    Unk_Vec4 field_10;          // +0x10 [V] position restored on BehaviorSearch stop
    I32      field_20;          // +0x20 [V] its frame
    U8       pad_24[0xc];
    Unk_Vec4 field_30;          // +0x30 [V] NPC position on BehaviorSearch stop
    I32      field_40;          // +0x40 [V] its frame
};
// search-knowledge.cpp (TU 256): pAp from the NPC's nav handle (+0x600)+0x2dc.
void sub_022a6a0(Unk_SearchKnowledge* pSk, Character* pNpc, Unk_ActionPack* pAp);   // 0x22a6a0

// search-path-planner.cpp (TU 254, not reconstructed).  The planner is knowledge (+0xf40) +0x120
// [V 0x115a5f].  Offsets used by behavior-search.cpp: +0x1324 a state (2 tested), +0x1740 a byte
// cleared on PathPlanning exit, +0x17b0 a NavPolyHandle.  Type name placeholder.
struct Unk_NavPoly;         // unk/nav.h
struct Unk_PathWaypoints;   // unk/nav.h
struct Unk_SearchPathPlanner;
static inline Unk_SearchPathPlanner* Unk_NpcSearchPathPlanner(const Character* pNpc)
{
    return *(Unk_SearchPathPlanner* const*)((const U8*)Unk_NpcKnowledge(pNpc) + 0x120);
}
// Region key at search post +0x44 (sub_01f5110 reads +0 as 'regionNameId' [N assert] and +8 as
// the graph id). [V 0x1f5151]
struct Unk_SearchSubGraphKey
{
    StringId32 m_regionNameId;  // +0x00 [V][N]
    U32        field_04;
    U32        m_graphId;       // +0x08 [V] compared with g_151a1c8
};
// The best search post (GetBestSearchPost returns planner +0x8f0).  Only touched offsets.
struct Unk_SearchPost
{
    U8                    pad_00[0x10];
    Unk_Vec4              m_pos;      // +0x10 [V] world position
    U8                    pad_20[8];
    U64                   m_hPoly;    // +0x28 [V] NavPolyHandle (unk/nav.h)
    U8                    pad_30[0xc];
    bool                  field_3c;   // +0x3c [V] radius test enabled
    U8                    pad_3d[3];
    float                 field_40;   // +0x40 [V] radius: the search completes inside it
    Unk_SearchSubGraphKey field_44;   // +0x44 [V]
};
// Constructed by 0x220480 (bit 0 of +0 cleared, +4 = 0, +0x30 = 0) inside BehaviorSearch params;
// copied field by field (qword +0, vectors +0x10 / +0x20, dword +0x30) [V 0x1157b5].
struct Unk_SearchPointsRequest
{
    U8       field_00_0 : 1;    // +0x00 bit 0 [V]
    U8       pad_00 : 7;
    U32      field_04;          // +0x04 [V]
    Unk_Vec4 field_10;          // +0x10 [V]
    Unk_Vec4 field_20;          // +0x20 [V]
    I32      field_30;          // +0x30 [V] tested > 0 / == 0 by BehaviorSearch (a count [I])
    Unk_SearchPointsRequest();  // 0x220480
};
// Target parameters filled by BehaviorSearch's GenerateTargetParams (assert text names
// 'params.m_regroupCenter', 'params.m_regroupRadius' [N]); 0x50 bytes on the stack [V 0x116110].
// Inline constructor: the default values are written by the caller [V 0x11614c].
struct Unk_SearchTargetParams
{
    U8       m_b0 : 1;          // +0x00 bit 0 [V] the graph was generated
    U8       m_b1 : 1;          //       bit 1 [V] BehaviorSearch params bit 2
    U8       m_mode : 2;        //       bits 2-3 [V] 1: radius, 2: regroup, 0 otherwise [I]
    U8       pad_00 : 4;
    StringId32 field_04;        // +0x04 [V] region name id (0 by default)
    U32      field_08;          // +0x08 [V] graph id (0xffffffff by default)
    StringId32 field_0c;        // +0x0c [V] BehaviorSearch params field_50 (integer word; role unknown)
    Unk_Vec4 field_10;          // +0x10 [V] NPC locator: position
    Unk_Vec4 field_20;          // +0x20 [V] NPC locator: rotation ((0,0,0,1) by default)
    Unk_Vec4 m_regroupCenter;   // +0x30 [V][N]
    float    m_regroupRadius;   // +0x40 [V][N] -1 by default

    Unk_SearchTargetParams()
        : m_b0(0), m_b1(0), m_mode(0), pad_00(0), field_04(0), field_08(0xffffffff), field_0c(0),
          field_10(_mm_setzero_ps()), field_20(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)),
          m_regroupCenter(_mm_setzero_ps()), m_regroupRadius(-1.0f)
    {
    }
};
bool  sub_0220ad0(const Unk_SearchPathPlanner* p);   // 0x220ad0 +0x8e0 > 0 && +0x1741 (the
                                                     // 'HasBestSearchPost()' test of GetBestSearchPost [N])
Unk_SearchPost*    GetBestSearchPost(Unk_SearchPathPlanner* p);               // 0x220af0 [N]
Unk_PathWaypoints* GetBestSearchPostWaypointPath(Unk_SearchPathPlanner* p);   // 0x220b50 [N]
void  sub_0223970(Unk_SearchPathPlanner* p);                                  // 0x223970
void  RequestLockedSearchPoints(Unk_SearchPathPlanner* p, const Unk_SearchPointsRequest* pReq,
                                const Unk_SearchTargetParams* pTarget);       // 0x223bb0 [N]; result unused
bool  ProcessPossibleSpots(Unk_SearchPathPlanner* p, Unk_Npc* npc);                         // 0x224660 [N]
bool  sub_0225bb0();                                                          // 0x225bb0 a planner token is free
void  RegisterSearchPathPlannerToken(Unk_ProcessHandle hNpc);                 // 0x225c30 [N]; result unused
void  sub_0225d10(Unk_ProcessHandle hNpc);   // 0x225d10 clears the token g_1586a90 when it is hNpc
bool  sub_0225d30(Unk_SearchPathPlanner* p, StringId32 regionNameId, const U32* pGraphId);   // 0x225d30
bool  sub_0226070(Unk_SearchPathPlanner* p, bool b);                          // 0x226070 generate the graph
void  sub_0226ab0(Unk_SearchPathPlanner* p, const Unk_NavPoly* pPoly, Unk_AiFrame frame);   // 0x226ab0
// npc.cpp (TU 105): bit 63 of +0xcd0. [V 0x9f880]
bool  sub_009f880(const Character* pNpc);    // 0x9f880

// Appended by o55-gbeh-7 (behavior-interact-env-move.cpp, TU 154).  [V abi]; roles [I].
// search-knowledge.cpp (TU 256): +0xd00 = 0 and +0xd10 = 0 (0x22ada0); +0xd00 += f and
// +0xd10 = *pDir (0x22add0).
void  sub_022ada0(Unk_SearchKnowledge* pSk);                                // 0x22ada0
void  sub_022add0(Unk_SearchKnowledge* pSk, const Unk_Vec4* pDir, float f);   // 0x22add0
// nav-character.cpp (TU 874): sub_087f420 on +0x600 (return value unused by TU 154).
void  sub_0872af0(Character* pNpc);                                         // 0x872af0
// npc.cpp (TU 105): knowledge (+0xf40) -> search knowledge (+0x118) -> +0xd28, NULL along the way.
// The object is the one search-look-aim.cpp (TU 222) 0x1c19f0 / 0x1c1a00 work on [V].
void* sub_00c2b20(Character* pNpc);                                         // 0xc2b20
void  sub_01c19f0(void* p, Character* pNpc);   // 0x1c19f0 +0x345 = 1 (pNpc unused)
void  sub_01c1a00(void* p, Character* pNpc);   // 0x1c1a00 +0x345 = 0, then pNpc's slot +0x7f0

// Appended by o55-gbeh-8 (behavior-melee-approach.cpp, TU 148).  [V abi]; roles [I].
// npc.cpp (TU 105): the NPC's melee magnet (tail call sub_05b1b60, NULL without one), and two
// wrappers that call melee-magnet.cpp 0x5b2bb0 / 0x5b2c00 on it with (id, pNpc); false without it.
void* sub_00a0930(Character* pNpc);           // 0xa0930
bool  sub_00a0900(Character* pNpc, U32 id);   // 0xa0900
bool  sub_00a0a00(Character* pNpc, U32 id);   // 0xa0a00
// nav-character.cpp (TU 874).
void* sub_0869610(Character* pNpc);                        // 0x869610 returns pNpc + 0x770 (float +0xac read/written)
void  sub_0869620(Character* pNpc, const Unk_Vec4* pPos);   // 0x869620
void  sub_08699c0(Character* pNpc, const Unk_Vec4* pPos, const Unk_NavMoveParams* pParams);   // 0x8699c0 (cf. sub_0869710)
// look-aim.cpp (TU 209): look at a process (vt_1494d00, 0x20 bytes; the constructor 0x1aa500 stores
// the process's handle {+0x78, +0x8c} at +0x08/+0x10 and 0 at +0x18, without a NULL test). [V]
class Unk_LookAimMode_1494d00 : public Unk_LookAimMode
{
public:
    Unk_LookAimMode_1494d00(Process* pProcess);              // 0x1aa500
    Unk_LookAimMode_1494d00(Process* pProcess, StringId32 id);   // 0x1aa530 (night-a)
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);     // 0x1aa560
    virtual Unk_LookAimMode* vf_20(void* pMem) const;        // 0x1aa770
    virtual StringId32 vf_28() const;                        // 0x1ab6e0 0xad6d5954
    Unk_ProcessHandle m_hObj;      // +0x08 [V]
    U32               field_18;    // +0x18 [V] 0, or an attach point / joint id (0x1aa560)
};

// ---------------------------------------------------------------------------
// Appended by o55-gai-7 for ai/simple/simple-nav-probe.cpp (TU 116).  Simple NPCs (SNPC,
// 'Too many SNPC nav group splines!' in simple-npc-manager.cpp) probe the nav mesh and a global
// list of blocking XZ segments ("nav group splines"), each tagged with a nav group mask.
// Type names are placeholders; offsets [V], roles [I].
// ---------------------------------------------------------------------------
struct Unk_NavMesh;
struct Unk_NavMeshMoveEx;      // unk/nav.h

// One blocking segment.  0x30 bytes. [V 0xfbbb0]
struct Unk_SnpcNavSegment
{
    Unk_Vec4 m_p0;       // +0x00 [V]
    Unk_Vec4 m_p1;       // +0x10 [V]
    Unk_Vec4 m_normal;   // +0x20 [V] normalize(cross((p1 - p0).xz, (0,1,0))), 0 if degenerate
};

// The global segment list g_1575a50 (defined in simple-nav-probe.cpp; filled by
// simple-npc-manager.cpp 0xfcea0 'OnAddSpline', emptied by 0xfd000).  0x3f0 bytes. [V 0xfcc80]
struct Unk_SnpcNavSegments
{
    static const U32 kMaxSegments = 20;           // [V] 'cmp r8, 0x13; ja' in 0xfbbb0

    U32                m_count;                   // +0x000 [V]
    U8                 pad_004[0xc];
    Unk_SnpcNavSegment m_segs[kMaxSegments];      // +0x010 [V]
    U8                 m_masks[kMaxSegments];     // +0x3d0 [V] nav group mask of each segment

    Unk_SnpcNavSegments();                                                          // inlined in 0xfcc80
    bool sub_00fbbb0(const Unk_Vec4& p0, const Unk_Vec4& p1, U8 mask);             // 0xfbbb0 add; false when full
    bool sub_00fbc90(const Unk_Vec4& p0, const Unk_Vec4& p1, U8 mask);             // 0xfbc90 remove (ends within 0.1)
    void sub_00fbf30(Unk_NavMeshMoveEx* pMove, U32 mask) const;                    // 0xfbf30 XZ move against the segments
    void sub_00fc1a0() const;                                                       // 0xfc1a0 empty (debug draw [I])
};
extern Unk_SnpcNavSegments g_1575a50;

// Result of one probe ray of sub_00fc5b0 (seven per call).  0x70 bytes, world space. [V 0xfc5b0]
struct Unk_SnpcProbeResult
{
    Unk_Vec4           m_start;    // +0x00 [V]
    Unk_Vec4           m_move;     // +0x10 [V]
    Unk_Vec4           m_end;      // +0x20 [V] valid when m_hit
    Unk_Vec4           m_normal;   // +0x30 [V]
    Unk_Vec4           m_edge0;    // +0x40 [V]
    Unk_Vec4           m_edge1;    // +0x50 [V]
    const Unk_NavPoly* m_pPoly;    // +0x60 [V]
    I32                m_iEdge;    // +0x68 [V]
    bool               m_hit;      // +0x6c [V]
    U8                 pad_6d[3];
};

U32  GetNavGroupMaskFromSid(StringId32 sid);                                         // 0xfba90 [N assert function name]
U32  sub_00fbb50(U8 factionId);                                                      // 0xfbb50 nav group mask of a faction [I]
bool sub_00fbd80(const Unk_SnpcNavSegment* pSeg, const Unk_Vec4& pos, const Unk_Vec4& move,
                 Unk_Vec4* pOutMove);                                                // 0xfbd80 XZ move crosses the segment
void sub_00fc1b0(Unk_NavMeshMoveEx* pMove, const Unk_NavMesh* pMesh);                // 0xfc1b0 tail call of sub_00fc1c0
void sub_00fc1c0(Unk_NavMeshMoveEx* pMove, const Unk_NavMesh* pMesh);                // 0xfc1c0 nav move, through link polys
void sub_00fc2f0(Unk_NavMeshMoveEx* pMove, const Unk_NavMesh* pMesh, U32 mask);      // 0xfc2f0 nav move, then the segments
bool sub_00fc5b0(Process* pSnpc, Unk_SnpcProbeResult* pOut, bool debugDraw);         // 0xfc5b0 seven probe rays
// simple-npc.cpp (TU 115) / simple-locomotion.cpp (TU 114), not reconstructed. [V abi]
void*    sub_00eda50(Process* pSnpc);                 // 0xeda50 returns +0x6f0 (locomotion object [I])
Unk_Vec4 sub_00e5180(const float* pAngle);            // 0xe5180 rotation from an angle (_FSin sin/cos) [I]

// ---------------------------------------------------------------------------
// Appended by o55-gai-7 for ai/knowledge/influence.cpp (TU 253).
// ---------------------------------------------------------------------------

// Stimuli (TU 255, no path, not reconstructed).  Base vtable 0x14963a0 (constructor 0x228300:
// +0x0c = GetContextProcess()->+0xb0->+0x10); slot +0x00 returns the type id tested by the
// downcasts below, slot +0x08 the source process [V 0x21f50f].  Viewed as plain structs like
// Unk_AiNoiseEvent above (the vtable is a member).
struct Unk_AiStimulus;          // any stimulus (only passed through)

// Vision stimulus: type 0xdf63802c, vtable 0x14963f8, constructor 0x2283c0.  0x60 bytes. [V]
struct Unk_AiVisionStimulus
{
    void*             m_vtbl;      // +0x00
    U32               field_08;    // +0x08 [V] serial (g_1586aa0, never 0)
    U32               field_0c;    // +0x0c [V]
    Unk_Vec4          field_10;    // +0x10 [V] position seen (parent space of the NPC [I])
    Unk_Vec4          field_20;    // +0x20 [V] copied only
    Unk_ProcessHandle field_30;    // +0x30 [V] {rec, id} of the seen object
    U32               field_40;    // +0x40 [V] 0
    U32               pad_44;
    U32               field_48;    // +0x48 [V] 0
    U8                field_4c;    // +0x4c [V] 0
    U8                field_4d;    // +0x4d [V] 0; enables the player test of 0x21f150
    U8                field_4e;    // +0x4e [V] 0; enables the age reset of 0x21f980
    U8                pad_4f;
    float             field_50;    // +0x50 [V] -FLT_MAX; compared with 1.0 and 0.0 (0x21f18b)
    I32               field_54;    // +0x54 [V] -1; 0, 1 or 2 select the vision tests (0x21f0c0)
    U32               field_58;    // +0x58 [V] -1; influence state 0..2 (AiInfluenceVision)
    U32               pad_5c;

    Unk_AiVisionStimulus();        // 0x2283c0
};
// Inferred stimulus: type 0xba58764, vtable 0x1496450, constructor 0x228890.  0x90 bytes. [V]
struct Unk_AiInferredStimulus
{
    void*             m_vtbl;      // +0x00
    U32               field_08;    // +0x08 [V] serial
    U32               field_0c;    // +0x0c [V]
    Unk_ProcessHandle field_10;    // +0x10 [V] seen object (printed as 'SeenObj' by 0x21fd90)
    I32               field_20;    // +0x20 [V] kind 0..9 (sub_01062e0); 7 tested by 0x21fc20
    U32               field_24;    // +0x24 [V]
    U32               field_28;    // +0x28 [V]
    U32               field_2c;    // +0x2c [V] 0xc0000000
    Unk_Vec4          field_30;    // +0x30 [V]
    Unk_Vec4          field_40;    // +0x40 [V]
    U32               field_50;    // +0x50 [V] 0xc0000000
    U32               field_54;    // +0x54 [V] 0xc0000000
    U32               field_58;    // +0x58 [V] 0xc0000000
    U32               field_5c;    // +0x5c [V]
    U32               field_60;    // +0x60 [V] 0 (low byte cleared again)
    U8                pad_64[0xc];
    Unk_ProcessHandle field_70;    // +0x70 [V]
    U32               field_80;    // +0x80 [V]
    U8                pad_84[0xc];

    Unk_AiInferredStimulus();      // 0x228890
};
Unk_AiVisionStimulus*   sub_0228390(const Unk_AiStimulus* p);   // 0x228390 downcast (type 0xdf63802c) or NULL
Unk_AiInferredStimulus* sub_0228860(const Unk_AiStimulus* p);   // 0x228860 downcast (type 0xba58764) or NULL
Unk_AiNoiseEvent*       sub_0228b00(const Unk_AiStimulus* p);   // 0x228b00 downcast (type 0x438e9ef3) or NULL
void                    sub_0228800(Unk_AiVisionStimulus* p);   // 0x228800 empty

// Influences (influence.cpp, TU 253): one per stimulus kind, embedded in the NPC knowledge and
// constructed there (knowledge.cpp 0x219f20 stores the vtables).  The stimulus copy is at +0x20.
// Base vtable 0x14961d0 (13 slots; +0x18, +0x20, +0x38, +0x48 are __cxa_pure_virtual).  Class
// name AiInfluenceVision from the assert text 'AiInfluenceVision::Update(): ...' [string-evidence];
// the others keep placeholders.  Slot roles [I].
class Unk_AiInfluence
{
public:
    virtual void vf_00();                                         // +0x00 0x21f000 reset
    virtual void vf_08();                                         // +0x08 0x21f010 (no override)
    virtual void Update(Character* pNpc);                         // +0x10 0x21f020 [string-evidence: the override 0x21f610]
    virtual void* vf_18() = 0;                                    // +0x18 the stimulus copy (+0x20)
    virtual const void* vf_20() const = 0;                        // +0x20 same, const
    virtual bool vf_28(const Unk_AiStimulus* pStim) const;        // +0x28 0x220290 same source as pStim
    virtual void vf_30(const Unk_AiStimulus* pStim);              // +0x30 0x2202a0 copy pStim
    virtual void vf_38(void* pKnowledge) = 0;                     // +0x38 hand this to knowledge.cpp
    virtual bool vf_40(Unk_ProcessHandle hObj, bool flag);        // +0x40 0x21f970 true
    virtual bool vf_48() const = 0;                               // +0x48 expired [I]
    virtual void vf_50(const Unk_AiEntity* pEntity);              // +0x50 0x2202b0
    virtual void vf_58();                                         // +0x58 0x2202c0
    virtual void vf_60(void* p, U32 channel, I32 index);          // +0x60 0x2202d0 debug print

    U8 pad_08[0x18];
};

// Vtable 0x1496248.  0x90 bytes. [V]
class AiInfluenceVision : public Unk_AiInfluence
{
public:
    virtual void vf_00();                                         // 0x21f030
    virtual void Update(Character* pNpc);                          // 0x21f610 [string-evidence]
    virtual void* vf_18();                                        // 0x2202e0
    virtual const void* vf_20() const;                            // 0x2202f0
    virtual bool vf_28(const Unk_AiStimulus* pStim) const;        // 0x21fa60
    virtual void vf_30(const Unk_AiStimulus* pStim);              // 0x21fab0
    virtual void vf_38(void* pKnowledge);                         // 0x21faa0
    virtual bool vf_40(Unk_ProcessHandle hObj, bool flag);        // 0x21f8e0
    virtual bool vf_48() const;                                   // 0x21f9f0
    virtual void vf_50(const Unk_AiEntity* pEntity);              // 0x21f980
    virtual void vf_58();                                         // 0x21fb10
    virtual void vf_60(void* p, U32 channel, I32 index);          // 0x21fb20

    Unk_AiVisionStimulus m_stim;   // +0x20 [V]
    float                field_80; // +0x80 [V]
    float                field_84; // +0x84 [V] acquisition of the first vision test, 0..1
    float                field_88; // +0x88 [V] acquisition of the second vision test, 0..1
    U32                  pad_8c;
};

// Vtable 0x14962c0.  0xc0 bytes. [V]  Prints 'Inferred' (0x21fd90).
class Unk_AiInfluenceInferred : public Unk_AiInfluence
{
public:
    virtual void vf_00();                                         // 0x21fb30
    virtual void Update(Character* pNpc);                          // 0x21fbf0
    virtual void* vf_18();                                        // 0x220300
    virtual const void* vf_20() const;                            // 0x220310
    virtual bool vf_28(const Unk_AiStimulus* pStim) const;        // 0x21fc60
    virtual void vf_30(const Unk_AiStimulus* pStim);              // 0x21fcd0
    virtual void vf_38(void* pKnowledge);                         // 0x21fcc0
    virtual bool vf_48() const;                                   // 0x21fc20
    virtual void vf_58();                                         // 0x21fd80
    virtual void vf_60(void* p, U32 channel, I32 index);          // 0x21fd90

    Unk_AiInferredStimulus m_stim;   // +0x20 [V]
    float                  field_b0; // +0xb0 [V] 'Acq' (printed)
    U8                     pad_b4[0xc];
};

// Vtable 0x1496338.  0xb0 bytes. [V]
class Unk_AiInfluenceNoise : public Unk_AiInfluence
{
public:
    virtual void vf_00();                                         // 0x21fe70
    virtual void Update(Character* pNpc);                          // 0x220040
    virtual void* vf_18();                                        // 0x220320
    virtual const void* vf_20() const;                            // 0x220330
    virtual bool vf_28(const Unk_AiStimulus* pStim) const;        // 0x21feb0
    virtual void vf_30(const Unk_AiStimulus* pStim);              // 0x21ff70
    virtual void vf_38(void* pKnowledge);                         // 0x21ff60
    virtual bool vf_40(Unk_ProcessHandle hObj, bool flag);        // 0x21ff00
    virtual bool vf_48() const;                                   // 0x21ff20
    virtual void vf_58();                                         // 0x220270
    virtual void vf_60(void* p, U32 channel, I32 index);          // 0x220280

    Unk_AiNoiseEvent m_stim;       // +0x20 [V]
    U32              pad_90;
    Unk_AiFrame      field_94;     // +0x94 [V] frame of the last copy (sub_020ae90)
    I32              field_98;     // +0x98 [V] frame of the last acquisition step
    I32              field_9c;     // +0x9c [V]
    float            field_a0;     // +0xa0 [V] acquisition 0..1
    I32              field_a4;     // +0xa4 [V] -1
    I32              field_a8;     // +0xa8 [V] -1
    U32              field_ac;     // +0xac [V]
};

// Results of the two vision tests of 0x21f0a0: {kind (1 / -1), value}. [V]
struct Unk_AiVisionTest
{
    I32   m_kind;
    float m_value;
};
struct Unk_AiVisionTests
{
    U8               pad_00[8];
    Unk_AiVisionTest m_tests[2];   // +0x08 [V]
};
void sub_021f0a0(Character* pNpc, const Unk_AiVisionStimulus* pStim, Unk_AiVisionTests* pOut);   // 0x21f0a0

// Vision settings returned by sub_01a43a0 (TU 206) for the object at NPC +0xf18. [V 0x21f150]
struct Unk_PointCurve;
struct Unk_AiVisionCurve
{
    const Unk_PointCurve* m_pCurve;    // +0x00 [V] NULL: m_value
    float                 m_value;     // +0x08 [V]
    U32                   pad_0c;
};
struct Unk_AiVisionSettings
{
    U8                pad_00[0x38];
    Unk_AiVisionCurve field_38;   // +0x38 [V] used when the stimulus +0x50 is 1.0
    Unk_AiVisionCurve field_48;   // +0x48 [V] otherwise
    U8                pad_58[8];
    float             field_60;   // +0x60 [V] floor for a player source [I]
    float             field_64;   // +0x64 [V] factor when source +0x494 bit 1 is set
};
const Unk_AiVisionSettings* sub_01a43a0(void* p);       // 0x1a43a0 (TU 206)
// ai-game-util.cpp (TU 119): string id of a kind 0..9 (table 0x109e470), 0 above. [V]
StringId32  sub_01062e0(I32 kind);                      // 0x1062e0
// entity.cpp (TU 248): the current AI frame (g_156a480->+0x58). [V]
Unk_AiFrame sub_020ae90();                              // 0x20ae90
// knowledge.cpp (TU 252): an influence handed to the knowledge (tail calls with the arguments
// swapped). [V abi]  Roles UNRESOLVED.
void sub_021db70(void* pKnowledge, AiInfluenceVision* pInfluence);         // 0x21db70
void sub_021dca0(void* pKnowledge, Unk_AiInfluenceInferred* pInfluence);   // 0x21dca0
void sub_021dc00(void* pKnowledge, Unk_AiInfluenceNoise* pInfluence);      // 0x21dc00

// ---------------------------------------------------------------------------
// Appended by o55-gai-8 for the stimuli (TU 255, src/unsorted/tu_0255.cpp).
// ---------------------------------------------------------------------------

// The part every stimulus constructor writes first (out-of-line base constructor 0x228300,
// inlined into the three others): vtable 0x14963a0, +0x0c = clock frame of the context process.
// 9 slots [V vtables]: +0x00 type id (pure), +0x08 source process (NULL), +0x10 slot +0x08,
// +0x18 source gone (pure), +0x20 matches an entity (pure), +0x28 true, +0x30 false,
// +0x38 hand to an entity (pure), +0x40 frame (sret).  The noise vtable has a 10th slot.
struct Unk_AiStimulusHead
{
    void* m_vtbl;     // +0x00
    U32   field_08;   // +0x08 serial, written by the derived constructors
    U32   field_0c;   // +0x0c [V] GetContextProcess()->field_b0->m_frame
    Unk_AiStimulusHead();   // 0x228300
};
extern void* vt_014963a0[];   // base stimulus (9 slots)
extern void* vt_014963f8[];   // Unk_AiVisionStimulus (9 slots)
extern void* vt_01496450[];   // Unk_AiInferredStimulus (9 slots)
extern void* vt_014964a8[];   // Unk_AiNoiseEvent (10 slots)

// Float in .data (0.9 at load), read by 0x2284c0 and entity.cpp 0x20cd15. [V]  Role UNRESOLVED.
extern float g_151a1c4;

// entity.cpp (TU 248, not reconstructed): a stimulus handed to an entity (slot +0x38 of each
// stimulus tail-calls these with the arguments swapped). [V abi]  Return values unused.
void ApplyStimulus(Unk_AiEntity* pEntity, const Unk_AiVisionStimulus* pStim);   // 0x20fd10 [DB name]
void sub_0210450(Unk_AiEntity* pEntity, const Unk_AiInferredStimulus* pStim);   // 0x210450
void sub_0210e30(Unk_AiEntity* pEntity, const Unk_AiNoiseEvent* pStim);         // 0x210e30

// TU 255, called from knowledge.cpp. [V abi]
void sub_02284c0(Unk_AiVisionStimulus* pStim, Character* pNpc);    // 0x2284c0 (0x21d527)
void sub_0228960(Unk_AiInferredStimulus* pStim, Character* pNpc);  // 0x228960 empty (0x21af54)
void sub_0228be0(Unk_AiNoiseEvent* pStim);                         // 0x228be0 +0x6d = source alive (0x21d810)

// ---------------------------------------------------------------------------
// Appended by o55-gai-8 for ai/knowledge/knowledge.cpp (TU 252).
// ---------------------------------------------------------------------------

// Fixed pool of influences: a bit per used element, the first free one is found in the first
// word only (0x21d670). [V 0x21d670, 0x21db70]  Element size 0x90 / 0xc0 / 0xb0.
template <class T>
struct Unk_AiInfluencePool
{
    U32 m_count;     // +0x00 [V] number of elements
    U32 pad_04;
    T*  m_pBase;     // +0x08 [V]
    U64 m_bits[1];   // +0x10 [V] (indexed by i >> 6)
};

// Links of an influence in the knowledge's influence list (Unk_AiInfluence +0x08 / +0x10).
// The list sentinel is the knowledge +0xb8 seen as an influence. [V 0x21d6fe, 0x21db81]
struct Unk_AiInfluenceLinks
{
    Unk_AiInfluence* m_08;   // +0x08 (inserted before m_10; iteration starts at sentinel m_08)
    Unk_AiInfluence* m_10;   // +0x10
};
static inline Unk_AiInfluenceLinks* Unk_InfluenceLinks(Unk_AiInfluence* p)
{
    return (Unk_AiInfluenceLinks*)((U8*)p + 8);
}

// An NPC's knowledge (Npc +0xf40, 0x180 bytes from operator new at 0x970b0; constructor
// 0x219e30, initialisation 0x219f20).  Class name UNRESOLVED (the knowledge.cpp assert texts give
// only method names).  Fields at offsets the reconstructed functions touch. [V]
struct Unk_AiKnowledge
{
    volatile I64   m_lock;          // +0x000 [V] spin lock: 0 -> 1 << 63 (pools)
    U64            pad_008;
    Unk_NpcMgrLock m_jobLock;       // +0x010 [V] recursive job lock (owner, count at +0x20): entity list
    U64            pad_028;
    volatile I64   field_030;       // +0x030 [V] cleared with xchg by the constructor
    U64            pad_038;
    Unk_ProcessHandle m_hOwner;     // +0x040 [V] the NPC
    U64            pad_050[2];
    U64            field_060;       // +0x060 [V] 0
    Unk_AiInfluencePool<AiInfluenceVision>       m_visionPool;     // +0x068 [V]
    Unk_AiInfluencePool<Unk_AiInfluenceInferred> m_inferredPool;   // +0x080 [V]
    Unk_AiInfluencePool<Unk_AiInfluenceNoise>    m_noisePool;      // +0x098 [V]
    Unk_AiEntity*  m_pEntityFirst;  // +0x0b0 [V] entity list (next at entity +0); sentinel = &this
    Unk_AiEntity*  m_pEntityLast;   // +0x0b8 [V] [I] (set to the sentinel by the constructor)
    Unk_AiInfluenceLinks m_influences;   // +0x0c0 [V] links of the sentinel influence at +0xb8
    U32            field_0d0;       // +0x0d0 [V] counter (0x21d200)
    U32            field_0d4;       // +0x0d4 [V] guid of the current target entity (0x21ce40)
    bool           field_0d8;       // +0x0d8 [V] request flag set by 0x21ef50, cleared by 0x21efe0 / 0x21c1d0
    U8             pad_0d9[3];
    I32            field_0dc;       // +0x0dc [V] owner clock frame of the request
    U8             field_0e0;       // +0x0e0 [V] 0xff
    U8             pad_0e1[3];
    U32            field_0e4;       // +0x0e4 [V] 0
    U32            field_0e8;       // +0x0e8 [V] 0
    U32            field_0ec;       // +0x0ec [V] 0
    U64            pad_0f0[2];
    Unk_ProcessHandle field_100;    // +0x100 [V] {0, 0}
    U64            field_110;       // +0x110 [V] 0
    void*          field_118;       // +0x118 [V] search knowledge (Unk_SearchKnowledge)
    Unk_SearchPathPlanner* field_120;   // +0x120 [V] released by 0x21a4c0
    U64            pad_128;
    U8             m_threatGroup[0x48];   // +0x130 [V] AiThreatGroup (unk/ai-coordinator.h), sub_021de90
    U8             field_178;       // +0x178 [V] 0
    U8             field_179;       // +0x179 [V] 0; tested at 0x21af3c / 0x21d50f
    U8             pad_17a[6];

    Unk_AiKnowledge();              // 0x219e30
};

// Pool sizes handed to the knowledge initialisation (0x219f20): four words, all 16 by default
// (0x219e20, one vector store).  Roles of the words [I]. [V]
struct Unk_AiKnowledgeParams
{
    U32 m_counts[4];
    Unk_AiKnowledgeParams();        // 0x219e20
};

// search-path-planner.cpp (TU 254, not reconstructed): frees +0x1748 / +0x1750 and tail-calls
// sub_023e780(+0x1268); called before the knowledge drops the planner. [V]
void sub_02209e0(Unk_SearchPathPlanner* p);   // 0x2209e0
// entity.cpp (TU 248, not reconstructed): fills the stimulus body from +0x10 (0x21ac80). [V abi]
void sub_020b400(const Unk_AiEntity* pEntity, void* pOut);   // 0x20b400; pOut layout UNRESOLVED

// knowledge.cpp (TU 252).  Functions reconstructed in src/t1ps4/game/ai/knowledge/knowledge.cpp
// keep the void* knowledge argument of the declarations above.
void sub_021b5b0(void* pKnowledge, Unk_AiEntity* pEntity);   // 0x21b5b0 not reconstructed; removes the entity [I]
void sub_021aeb0(void* pKnowledge, Unk_AiInferredStimulus* pStim);   // 0x21aeb0 not reconstructed
class AiThreatGroup;
void GetCurrentEntityGroup(void* pKnowledge, AiThreatGroup* pGroup, I32 kind);   // 0x21e370 [DB name]

// ---------------------------------------------------------------------------
// Appended by o55-gai-9 for ai/knowledge/search-path-criterion.cpp (TU 249).  [V]; roles [I].
// ---------------------------------------------------------------------------
struct Unk_PathWaypoints;   // unk/nav.h
struct Unk_SearchGraph;     // unk/search-graph.h
struct Unk_PointCurve;      // unk/game-object.h

// Search post members beyond the declared Unk_SearchPost (accessors so that the struct stays as
// it is): +0x50 graph node index (byte) [V 0x212cbe], +0x6c bit 0 (the 'los' criterion) [V 0x2133c5].
static inline U8 Unk_SearchPostNodeIndex(const Unk_SearchPost* p)
{
    return *((const U8*)p + 0x50);
}
static inline bool Unk_SearchPostField6c(const Unk_SearchPost* p)
{
    return (*((const U8*)p + 0x6c) & 1) != 0;
}
// The +0x48 byte of the post: its sub-graph node index (the key's second word, read as a signed
// byte) [V 0x213517]; 'lastSearchPost.m_searchSubGraphIndex.m_searchRegionNameId' [N] names the
// key m_searchSubGraphIndex.
static inline I32 Unk_SearchPostSubGraphNode(const Unk_SearchPost* p)
{
    return *((const int8_t*)p + 0x48);
}

// Search path planner members (search-path-planner.cpp, TU 254) read by the criteria:
// +0x11c0 frame of the last search post (<= 0: none), the last search post at +0x11d0
// ('lastSearchPost' [N], 0x213740), the planner's own graph at +0x1240. [V 0x212dec, 0x213919]
static inline I32 Unk_PlannerLastPostFrame(const Unk_SearchPathPlanner* p)
{
    return *(const I32*)((const U8*)p + 0x11c0);
}
static inline const Unk_SearchPost* Unk_PlannerLastPost(const Unk_SearchPathPlanner* p)
{
    return (const Unk_SearchPost*)((const U8*)p + 0x11d0);
}
static inline const Unk_SearchGraph* Unk_PlannerSearchGraph(const Unk_SearchPathPlanner* p)
{
    return (const Unk_SearchGraph*)((const U8*)p + 0x1240);
}

// Search path criteria (search-path-criterion.cpp, TU 249): two families of small classes with a
// six-slot vtable [V vtables 0x1495cd8..0x14960d8]: +0x00 copy the parameters, +0x08 CalcCost
// [N: the assert function name of 0x213460], +0x10 empty, +0x18 weight (+0x10), +0x20 name
// string, +0x28 index in the family.  Each object stores -1 at +0x08 when constructed. [V 0x2145bf]
// Node criteria (two classes; built by sub_02145a0) are evaluated on a post with a graph:
struct Unk_SpNodeCtx
{
    Character*             m_pNpc;     // +0x00 [V 0x212bde]
    const Unk_SearchGraph* m_pGraph;   // +0x08 [V 0x212cba]
};
// Path criteria (14 classes; built by sub_0214600) are evaluated on a post with a path:
struct Unk_SpPathCtx
{
    Character*               m_pNpc;     // +0x00 [V]
    const Unk_PathWaypoints* m_pPath;    // +0x08 [V 0x212db3, 0x214316] path to the post [I]
    const void*              field_10;   // +0x10 [V] object with a Unk_PathWaypoints at +0x20 (0x212f75); type UNRESOLVED
    const void*              field_18;   // +0x18 [V] passed to sub_02253c0 only
    const void*              field_20;   // +0x20 [V] byte +0 flags (bits 0, 1), rotation quaternion at +0x20 (0x212f66)
    U32                      field_28;   // +0x28 [V] action pack handle (sub_0898540, 0x214429)
    bool                     field_2c;   // +0x2c [V] selects the second 'in-zone' value
    bool                     field_2d;   // +0x2d [V] passed to sub_02253c0
};
class Unk_SpCriterion
{
public:
    virtual void        vf_00(const void* pParams) = 0;                       // copy the parameters
    virtual float       CalcCost(const Unk_SearchPost* pPost, void* pCtx) = 0;   // [N]
    virtual void        vf_10() = 0;                                          // empty in both families
    virtual float       vf_18() const = 0;                                    // weight
    virtual const char* vf_20() const = 0;                                    // name ('dist-to-npc', ...)
    virtual I32         vf_28() const = 0;                                    // index in the family

    I32 field_08;   // +0x08 [V] -1 at construction, then the parameters' first word
    Unk_SpCriterion() : field_08(-1) {}
};
// The two families have their own empty slot +0x10 (0x214800 / 0x214870), so each has its own
// base class. [V vtables]
class Unk_SpNodeCriterion : public Unk_SpCriterion
{
public:
    virtual void vf_10();   // 0x214800
};
class Unk_SpPathCriterion : public Unk_SpCriterion
{
public:
    virtual void vf_10();   // 0x214870
};
// The two criterion sets (owned by the planner [I]): an array of pointers and a count. [V]
struct Unk_SpNodeCriteria
{
    Unk_SpNodeCriterion* m_criteria[2];    // +0x00
    I32              m_count;          // +0x10 [V] 2
};
struct Unk_SpPathCriteria
{
    Unk_SpPathCriterion* m_criteria[14];   // +0x00
    I32              m_count;          // +0x70 [V] 14
};
void sub_02145a0(Unk_SpNodeCriteria* p);   // 0x2145a0 (caller 0x221910)
void sub_0214600(Unk_SpPathCriteria* p);   // 0x214600 (caller 0x22f350)
// search-path-planner.cpp (TU 254), not reconstructed: the 'path-x' cost.  The fifth argument is
// passed by its only caller (0x212ecb) but never read. [V abi]
float sub_02253c0(Character* pNpc, const void* p10, const void* p18, const Unk_PointCurve* pCurve, bool b);   // 0x2253c0

// ---------------------------------------------------------------------------
// Appended by o55-gai-9 for ai/knowledge/search-knowledge.cpp (TU 256).  Unk_SearchKnowledge above
// declares only up to +0x40; the members below are reached through accessors by offset. [V]
// ---------------------------------------------------------------------------

// A search command (0x70 bytes; copied member by member [V 0x229fc5]).  Roles UNRESOLVED except
// +0x04 (non-zero: present) and +0x00 (a flag byte cleared on copy).
struct Unk_SkCommand
{
    U8          field_00;   // +0x00 [V] set by sub_022a640, cleared by the copies
    U8          pad_01[3];
    I32         field_04;   // +0x04 [V] 0: no command
    Unk_AiFrame field_08;   // +0x08 [V] clock frame of the request
    I32         field_0c;   // +0x0c [V] clock frame (sub_022a640)
    I32         field_10;   // +0x10
    U32         pad_14;
    U64         field_18;   // +0x18
    U64         field_20;   // +0x20
    I32         field_28;   // +0x28
    U32         pad_2c;
    I32         field_30;   // +0x30
    I32         field_34;   // +0x34
    U64         pad_38;
    Unk_Vec4    field_40;   // +0x40
    I32         field_50;   // +0x50
    U32         pad_54[3];
    Unk_Vec4    field_60;   // +0x60
};
// Recent {position, direction} pairs with a second position and a frame (24 entries, newest first)
// at search knowledge +0x540. [V 0x229ba0, 0x229d90]
struct Unk_SkPosHistory
{
    enum { kMaxCount = 24 };
    Unk_Vec4    m_posDir[kMaxCount][2];   // +0x000
    Unk_Vec4    m_pos[kMaxCount];         // +0x300
    Unk_AiFrame m_frames[kMaxCount];      // +0x480
    I32         m_count;                  // +0x4e0

    void Push(Unk_AiFrame frame, const Unk_Vec4* pPosDir, const Unk_Vec4* pPos);         // 0x229ba0
    bool Find(const Unk_Vec4* pPos, float seconds, float radius, float height) const;   // 0x229d90
};
// Recent values with a frame (16 entries, newest first) at search knowledge +0xa30. [V 0x229f10]
struct Unk_SkValueHistory
{
    enum { kMaxCount = 16 };
    I32         m_values[kMaxCount];      // +0x00
    Unk_AiFrame m_frames[kMaxCount];      // +0x40
    I32         m_count;                  // +0x80

    void Push(Unk_AiFrame frame, I32 value);   // 0x229f10
};
// Target visibility record at search knowledge +0x1a0 (search-knowledge.h: GetNumTargets asserts
// 'm_iNumTargets >= 0 && m_iNumTargets <= kMaxNumVisibility' [N]). [V 0x22ac70]
struct Unk_SkVisibility
{
    enum { kMaxNumVisibility = 8 };
    I32 m_iNumTargets;                    // +0x00 [V][N]
    U8  field_04[kMaxNumVisibility];      // +0x04 [V]
    U8  field_0c[kMaxNumVisibility];      // +0x0c [V]
    U8  pad_14[0xbc];
    I32 field_d0[kMaxNumVisibility];      // +0xd0 [V] target ids
};
bool sub_022ac70(const Unk_SkVisibility* p, I32 id);   // 0x22ac70 field_04 of id, true when absent
bool sub_022ad00(const Unk_SkVisibility* p, I32 id);   // 0x22ad00 field_0c of id, false when absent
// An entry of the individual used taps (search knowledge +0xb00, 8 x 0x40; 'kMaxNumIndividualUsedTap'
// [N]). [V 0x22a960]
struct Unk_SkUsedTap
{
    Unk_AiFrame m_frame;                  // +0x00 [V]
    U8          pad_04[0x3c];
};

// search-knowledge.cpp functions on the search knowledge (prototypes [V abi]; roles [I]).
void                 sub_0229a10(Unk_SearchKnowledge* pSk, I64 delta, uintptr_t lo, uintptr_t hi);   // relocate +0xd28
void                 sub_0229a40(Unk_SearchKnowledge* pSk, Character* pNpc);   // +0xd28: sub_01c1b00
bool                 sub_0229cb0(Unk_SearchKnowledge* pSk, const Unk_Vec4* pPos, float seconds, float radius, float height);
void                 sub_0229fa0(Unk_SearchKnowledge* pSk, const Unk_SkCommand* pCmd);
void                 sub_022a120(Unk_SearchKnowledge* pSk, const Unk_SkCommand* pCmd);
void                 sub_022a2d0(Unk_SearchKnowledge* pSk, const Unk_SkCommand* pCmd);
const Unk_SkCommand* GetPendingCommandHistory(const Unk_SearchKnowledge* pSk, I32 index);   // 0x22a360 [N]
void                 sub_022a3c0(Unk_SearchKnowledge* pSk);
const char*          sub_022a400(I32 kind);   // name of 0..5 (table g_1496510), '???' above
const char*          sub_022a620(I32 kind);   // name of 0..6 (table g_1496540), '???' above
void                 sub_022a640(Unk_SearchKnowledge* pSk);
void                 sub_022a680(Unk_SearchKnowledge* pSk);
I32                  sub_022a960(const Unk_SearchKnowledge* pSk, Unk_AiFrame now, Unk_AiFrame window);
Unk_SkUsedTap*       GetIndividualUsedTap(Unk_SearchKnowledge* pSk, I32 iIndex);   // 0x22a9e0 [N]
void                 sub_022adf0(Unk_SearchKnowledge* pSk, Unk_AiFrame frame);   // +0xd20
Unk_AiFrame          sub_022ae00(const Unk_SearchKnowledge* pSk);                // +0xd20 (sret)
void                 sub_022ae10(Unk_SearchKnowledge* pSk, U32 id, const Unk_Vec4* pPos);
void                 sub_022ae30(Unk_SearchKnowledge* pSk);
bool                 sub_022ae50(const Unk_SearchKnowledge* pSk, U32* pId, Unk_Vec4* pPos);
void                 UpdateSearchWalkSpeedScale(Unk_SearchKnowledge* pSk, float desiredSpeedScale);   // 0x22ae70 [N]
void                 sub_022afb0(Unk_SearchKnowledge* pSk, Character* pNpc);   // debug text (unused)
extern const char* const g_1496510[6];   // relro string table of sub_022a400
extern const char* const g_1496540[7];   // relro string table of sub_022a620
// search-look-aim.cpp (TU 222), not reconstructed: called on the search knowledge's +0xd28 object
// with the argument of sub_0229a40. [V abi: rdi, rsi]
void sub_01c1b00(void* pLookAim, Character* pNpc);   // 0x1c1b00

// Appended by o55-gply-19 for player/player-throw-object.cpp (TU 487).
// weapon/process-weapon-base.cpp (TU 684), not reconstructed: a lookup keyed by the weapon's +0x6e4
// id; field +8 of the found record, -1 when not found [V 0x6c1220].  Compared with 3 and 6 by the
// callers [V 0x4ba9dd, 0x4bc193].  Role UNRESOLVED.
I32  sub_06c1220(const void* pWeapon);   // 0x6c1220

// ---------------------------------------------------------------------------
// Appended by o55-gai-10 for ai/knowledge/entity.cpp (TU 248).  More entity functions (roles in
// the source comments) and what they use.  [V abi]
// ---------------------------------------------------------------------------
struct Unk_Event;
void          sub_020aeb0(Unk_AiEntity* pEntity, ptrdiff_t delta, const void* lo, const void* hi);   // 0x20aeb0 empty relocate [I]
const char*   sub_020aec0();                                                    // 0x20aec0 ""
Unk_AiEntity* sub_020b8f0(Character* pNpc, const Unk_Event* pEvent);          // 0x20b8f0 entity of the event's first parameter
Unk_Vec4      sub_020b7e0(const Unk_AiEntity* pEntity, const Unk_Vec4& dir);  // 0x20b7e0 direction to world space
void          sub_020bc60(Unk_AiEntity* pEntity, U32 mask);                   // 0x20bc60 +0x1f8 |= mask
bool          sub_020beb0(const Unk_AiEntity* pEntity, U32 mask);             // 0x20beb0
bool          sub_020bec0(const Unk_AiEntity* pEntity);                       // 0x20bec0
bool          sub_020bed0(const Unk_AiEntity* pEntity);                       // 0x20bed0
bool          sub_020c010(const Unk_AiEntity* pEntity, Process* pObj);        // 0x20c010
void          sub_020c1b0(Unk_AiEntity* pEntity, bool b);                     // 0x20c1b0
void          sub_020c310(Unk_AiEntity* pEntity);                             // 0x20c310
void          sub_020c350(Unk_AiEntity* pEntity);                             // 0x20c350
Unk_AiFrame   sub_020d070(const Unk_AiEntity* pEntity, I32 index);            // 0x20d070 stamp +0x15c[index]
float         sub_020d130(const Unk_AiEntity* pEntity);                       // 0x20d130
void          sub_020d5d0(Unk_AiEntity* pEntity, Process* p);                 // 0x20d5d0
void          sub_020dbc0(Unk_AiEntity* pEntity);                             // 0x20dbc0
void          sub_020a960(Unk_AiEntity* pEntity);                             // 0x20a960 initialise [I]
void          sub_020ba50(Unk_AiEntity* pEntity, U32 used, I32 id, Unk_AiFrame now, float value);   // 0x20ba50 noise slot
bool          sub_020bc70(const Unk_AiEntity* pEntity, Unk_AiFrame window, I32 id, float minValue);  // 0x20bc70
void          sub_020ccd0(Unk_AiEntity* pEntity, Unk_AiFrame limit);          // 0x20ccd0
void          sub_020f270(Unk_AiEntity* pEntity);                             // 0x20f270 empty
void          sub_020f280(Unk_AiEntity* pEntity);                             // 0x20f280 stamp +0x1f0
Unk_AiFrame   sub_020f2a0(const Unk_AiEntity* pEntity);                       // 0x20f2a0
void          sub_020fce0(Unk_AiEntity* pEntity);                             // 0x20fce0 stamp +0x170
void          sub_0211760(Unk_AiEntity* pEntity, Process* pGoOld, Process* pGoNew);   // 0x211760 InformOfProcessChange [N]
bool          sub_020ec20(const Unk_AiEntity* pEntity);                       // 0x20ec20
// npc.cpp (TU 105), not reconstructed: (npc, frame limit by hidden pointer) -> bool. [V abi 0x20c18b]
bool sub_00bae10(Character* pNpc, Unk_AiFrame limit);   // 0xbae10
// Type record tested before sub_08725d0 (nav-character.cpp) is called [V 0x20d63c]; unk/nav.h
// calls it NavCharacter's, ss-menu.cpp (private extern) SsProcess's [I].
extern U8 g_167af58[];

// search-path-planner.cpp (TU 254), appended by o55-gai-10.  [V abi]
void  sub_0220a20(Unk_SearchPathPlanner* p, ptrdiff_t delta, const void* lo, const void* hi);   // 0x220a20 relocate
void  sub_0220a30(Unk_SearchPathPlanner* p);    // 0x220a30 Validate (inlined) + time accumulation
void* GetBestTranslatedSearchGraphPath(Unk_SearchPathPlanner* p);   // 0x220bb0 [N] planner +0xd70; type UNRESOLVED
void  sub_0226a90(Unk_SearchPathPlanner* p);    // 0x226a90
extern Unk_ProcessHandle g_1586a90;             // planner token (this TU's .bss; reached through lea)

// ===========================================================================
// requests.cpp (TU 265), appended by o55-gai-11.  NPC requests: small records whose first word is
// a type id, built by the npc-request-* script natives and stored by value in one of two request
// slots of the NPC (movement slot Npc +0xf88, attack slot Npc +0xf90; both built inline by
// npc.cpp 0x969d0).  Class names AiRequest / AiExploreRequest [N __FUNCTION__ strings]; the
// others are placeholders named after their constructor.  Offsets [V] at the addresses given.
// ===========================================================================
#include "unk/region.h"   // Unk_RegionHandle (follow request)

class AiRequest
{
public:
    StringId32 m_type;     // +0x00 [V] request type id ('id != INVALID_STRING_ID' [N])
    bool       m_flag04;   // +0x04 [V] 0 constructed; a slot's bool +0x94/+0x30 is set when it is 0
    AiRequest(StringId32 id);            // 0x237fb0 [N]
    StringId32 sub_0238000() const;      // 0x238000 m_type
    bool       sub_0238010() const;      // 0x238010 m_flag04
    void       sub_0238020(bool b);      // 0x238020 m_flag04 = b
};
// Type 0x84511448 (movement slot).  0xc bytes.  npc-request-hold builds it.
class Unk_0238030 : public AiRequest
{
public:
    float m_08;                          // +0x08 [V] argument when > 0, else 10.0
    explicit Unk_0238030(float f);       // 0x238030
};
// Type 0x8d3e4821 (movement slot).  0x18 bytes.
class AiExploreRequest : public AiRequest
{
public:
    U32        m_08;                     // +0x08 [V]
    U32        m_0c;                     // +0x0c [V]
    StringId32 m_settingsId;             // +0x10 [N assert 'm_settingsId != INVALID_STRING_ID']
    U8         m_flag14 : 1;             // +0x14 bit 0 [V]; sets m_flag04 when set
    AiExploreRequest(U32 a, U32 b, StringId32 settingsId, bool flag);   // 0x238060 [N]
};
// Type 0x32b6f90c (movement slot): follow a leader.  0x60 bytes (the slot copies 0x60).  Same
// record as Unk_02387d0 above (the view of its readers; sub_02387d0 returns it).
class Character;
class Unk_02380e0 : public AiRequest
{
public:
    StringId32            m_settingsId;  // +0x08 [V] DC settings id; 0 -> 0x25a16fb3 (0xd43bade6 in 0x238270)
    U32                   m_0c;          // +0x0c [V] 0
    Unk_RegionHandle      m_region;      // +0x10 [V] region found by name id (level manager 0x7a0120)
    Unk_Vec4              m_pos;         // +0x30 [V] set by 0x238270 only
    Unk_ProcessHandleRec* m_pLeaderRec;  // +0x40 [V] leader handle
    U32                   m_leaderId;    // +0x48 [V]
    U32                   pad_4c;
    U8                    m_hasPos : 1;  // +0x50 bit 0 [V] m_pos valid [I role]
    U8                    m_bit1   : 1;  //       bit 1 [V] cleared by Init
    U8                    m_bit2   : 1;  //       bit 2 not touched here
    U8                    m_bit3   : 1;  //       bit 3 [V] bool argument; returned by 0x238370
    Unk_02380e0(Unk_ProcessHandle hLeader, bool b, StringId32 settingsId, StringId32 regionId);   // 0x2380e0
    Unk_02380e0(Unk_ProcessHandle hLeader, const Unk_Vec4& pos, bool b, StringId32 settingsId,
                StringId32 regionId);                                                            // 0x238270
    void sub_02381d0(Unk_ProcessHandle hLeader, bool b, StringId32 settingsId, StringId32 regionId);
    bool sub_0238370(Character* pNpc) const;
};
struct Unk_AiPostRef;   // unk/ailib.h
// Type 0x2d1b9df6 (movement slot).  0x30 bytes.  m_flag04 = 1.
class Unk_02383e0 : public AiRequest
{
public:
    Unk_Vec4 m_10;                       // +0x10 [V] position (post built from it by 0x238440)
    Unk_Vec4 m_20;                       // +0x20 [V] vector tested against FLT_EPSILON by 0x238400
    Unk_02383e0(const Unk_Vec4& a, const Unk_Vec4& b);   // 0x2383e0
    bool          sub_0238400() const;
    Unk_AiPostRef sub_0238440() const;
};
// Type 0xeaa3cd15 (movement slot): an action pack.  0xc bytes.  m_flag04 = 1.
class Unk_02384b0 : public AiRequest
{
public:
    U32 m_hAp;                           // +0x08 [V] action pack handle (sub_0898520 / sub_0898540)
    explicit Unk_02384b0(const void* pAp);   // 0x2384b0
    Unk_AiPostRef sub_02384e0() const;
};
// Attack slot requests (8 bytes, no members): types 0xe402cdad, 0x2b19eb7f, 0x10bfa774.
class Unk_0238850 : public AiRequest { public: Unk_0238850(); };   // 0x238850 (npc-request-dont-attack)
class Unk_0238860 : public AiRequest { public: Unk_0238860(); };   // 0x238860 (npc-request-always-attack)
class Unk_0238870 : public AiRequest { public: Unk_0238870(); };   // 0x238870 (npc-request-tommy-attack)

// Request slots: one virtual SetRequest each [N assert function name]; the bases' vtables
// (0x14804c0, 0x14804d8) hold __cxa_pure_virtual in that slot.  The request is stored in place in
// raw storage aligned by hand (16 / 4).  Built inline by npc.cpp 0x969d0.
class Unk_1496990   // movement slot, vtable 0x1496990, 0xc0 bytes (operator new(0xc0))
{
public:
    virtual void SetRequest(const AiRequest& req);   // 0x238560
    U32                   m_08;           // +0x08 [V] 0 constructed; cleared on replacement
    U32                   m_0c;           // +0x0c [V]
    Unk_ProcessHandleRec* m_pOwnerRec;    // +0x10 [V] the NPC's handle (Npc +0x78)
    U32                   m_ownerId;      // +0x18 [V] Npc +0x8c
    U32                   pad_1c;
    U8                    m_storage[0x6f];   // +0x20 [V] request at (+0x2f) & ~0xf; zeroed constructed
    I32                   m_time;         // +0x90 [V] g_156a480->+0xa0 when set; 0xc0000000 constructed
    bool                  m_94;           // +0x94 [V] set when the request's m_flag04 is 0
    U64                   m_action[5];    // +0x98 [V] Unk_SsAction (unk/state-script.h)
};
class Unk_14969a8   // attack slot, vtable 0x14969a8, 0x60 bytes (operator new(0x60))
{
public:
    virtual void SetRequest(const AiRequest& req);   // 0x238880
    U32                   m_08;           // +0x08 [V]
    U32                   m_0c;           // +0x0c [V]
    Unk_ProcessHandleRec* m_pOwnerRec;    // +0x10 [V]
    U32                   m_ownerId;      // +0x18 [V]
    U32                   pad_1c;
    U8                    m_storage[0xb];    // +0x20 [V] request at (+0x23) & ~3
    I32                   m_time;         // +0x2c [V]
    bool                  m_30;           // +0x30 [V]
    U64                   m_action[5];    // +0x38 [V] Unk_SsAction
};
// Slot getters: the stored request when its type matches, else NULL.  [V]
const Unk_0238030*      sub_02387b0(const void* pSlot);   // 0x84511448
const AiExploreRequest* sub_02387f0(const void* pSlot);   // 0x8d3e4821
const Unk_02383e0*      sub_0238810(const void* pSlot);   // 0x2d1b9df6
const Unk_02384b0*      sub_0238830(const void* pSlot);   // 0xeaa3cd15
const Unk_0238850*      sub_0238970(const void* pSlot);   // 0xe402cdad (attack slot)
const Unk_0238860*      sub_0238990(const void* pSlot);   // 0x2b19eb7f (attack slot)
const Unk_0238870*      sub_02389b0(const void* pSlot);   // 0x10bfa774 (attack slot)

// ---------------------------------------------------------------------------
// Appended by o55-gai-12 for ai/action-pack/cinematic-action-pack.cpp (TU 101).  [V abi]; roles [I].
// The pack class (CinematicActionPack) is in unk/nav.h; the functions below take the base.
// ---------------------------------------------------------------------------
// Def of a cinematic pack: a list of typed DC entries (type word at -4), one per user role.
struct Unk_CapRoleList
{
    U32        m_count;     // +0x00 [V 0x8fe37]
    U32        pad_04;
    const U32* m_pRoles;    // +0x08 [V] role ids; 0x80e056d1 matches any role
};
struct Unk_CapEntry         // common head of the entries (0x4d16731a, 0x3288e05f, 0x3abf9607)
{
    const Unk_CapRoleList* m_pRoleList;   // +0x00 [V 0x8fe34]
    U64                    field_08;
    const struct Unk_DcMap* m_pAnimMap;   // +0x10 [V 0x9019b] types 0x4d16731a / 0x3288e05f only
};
struct Unk_CapDef
{
    const char*                m_name;       // +0x00 [V 0x9007f] returned by the pack's vf_30
    const Unk_CapEntry* const* m_pEntries;   // +0x08 [V] NULL slots allowed
    U32                        m_count;      // +0x10 [V]
};
// TU 102 (no path): def lookup by id in the AI DC module (sub_01b0e70(&g_151a138) module +0x00,
// then sub_0bc4d50(id, module, 0)). [V 0x90bf0]
const Unk_CapDef* sub_0090bf0(StringId32 id);
// Def entry index usable by pProcess (its current entry, else a free entry for its role), or -1.
I32                 sub_008fc90(const Unk_ActionPack* pAp, Process* pProcess);   // 0x8fc90
const Unk_CapEntry* sub_008fc40(const Unk_ActionPack* pAp, Process* pProcess);   // 0x8fc40 untyped entry
const Unk_CapAnimDef* sub_008ff30(const Unk_ActionPack* pAp, Character* pNpc);   // 0x8ff30 type 0x4d16731a only
const Unk_CapWeightedAnim* sub_0090270(const Unk_CapAnimRecord* pRec);           // 0x90270 weighted random pick
U32                 sub_0090320(const Unk_CapAnimRecord* pRec);                  // 0x90320 record +0x30
void                sub_0090380(Unk_ActionPack* pAp, Process* pProcess);         // 0x90380 sub_08957c0 on the mutex
void                sub_00903a0(Unk_ActionPack* pAp, Process* pProcess);         // 0x903a0 sub_08958a0 on the mutex

// Search path planner members (TU 254) read by search-post-generator.cpp (TU 259).  Appended by
// o55-gai-14.  +0x8e0 the number of search posts, signed ('index >= 0 && index < m_numSearchPosts'
// [N], search-path-planner.h GetSearchPost; movsxd 0x22f2d3); +0x1740 a byte tested before the
// step [V 0x22f8ac]; +0x1744 the process step ('pathPlanner->GetProcessStep() ==
// SearchPathPlanner::eProcessStepRequestPathfind' [N]: 2; set to 3 by 0x22f8f4).
static inline I32 Unk_PlannerNumSearchPosts(const Unk_SearchPathPlanner* p)
{
    return *(const I32*)((const U8*)p + 0x8e0);
}
static inline U8 Unk_PlannerFlag1740(const Unk_SearchPathPlanner* p)
{
    return *((const U8*)p + 0x1740);
}
static inline I32& Unk_PlannerProcessStep(Unk_SearchPathPlanner* p)
{
    return *(I32*)((U8*)p + 0x1744);
}

// Appended by o55-gai-15 (ai/skill/flank-skill.cpp, TU 276).  npc.cpp (TU 105), not
// reconstructed; prototypes [V abi] and the TU 276 call sites, roles [I].
// The combat vector of a target (0x20 bytes, copied by combat-coordinator.cpp 0x1e0f00 from the
// coordinator's records: a 16-byte block, then the 16-byte result of sub_0c6e0b0).  FlankSkill
// keeps one ('m_bCombatVectorValid' [N] in KickNavigationAnalysis's assert).  Members UNRESOLVED.
struct Unk_CombatVector
{
    Unk_Vec4 field_00;   // +0x00 [V 0x1e0f9b]
    Unk_Vec4 field_10;   // +0x10 [V]
};
// The NPC's coordinator (+0xec0) gives the combat vector of the target handle h; false without a
// coordinator or record (tail of 0x1e0f00).  The handle is passed by value in (rsi, edx). [V]
bool sub_00b6af0(Character* pNpc, Unk_ProcessHandle h, Unk_CombatVector* pOut);    // 0xb6af0
bool sub_00ba700(Character* pNpc, const Unk_Vec4& pos);   // 0xba700 position in the NPC's parent space, tested [I]
bool sub_00ba7e0(Character* pNpc, const Unk_Vec4& pos);   // 0xba7e0 same shape as 0xba700
bool sub_00c2390(Character* pNpc, I32 selector);          // 0xc2390 bit `selector` of the qwords at +0x29c0
bool sub_00c2730(Character* pNpc);                        // 0xc2730
// [DB name, string-evidence] post selectors: clears bit `selector` of +0x29c0, stamp +0x29c8[selector]
// = 0xc0000000, asserts 'selector != DC::kNdPostSelectorPanic' (1); with `b` restarts the selector's
// object (+0xc30[def +0x10]).
void ResetSelector(Character* pNpc, I32 selector, bool b);   // 0xc24e0
Unk_AiPostRef GetAssignedPost(Character* pNpc, I32 selector);   // 0xc1830 [DB name] (sret)
// Assign a post (the caller passes a copy made by sub_06da320, i.e. the post by value [I]).
void sub_00c2630(Character* pNpc, const Unk_AiPostRef* pPost);   // 0xc2630
// knowledge.cpp (TU 252), same prototype as its definition: a smoke cloud touches the segment
// from *pPos to the owner's position.
bool sub_021c6b0(void* pKnowledge, const Unk_Vec4* pPos);   // 0x21c6b0

// ---- play-9 (player-fire.cpp, player-targeting.cpp, grenade-magnet.cpp, tu_0497/0498.cpp) ----
// npc-manager.cpp (TU 109), not reconstructed.
bool sub_00d26e0(Unk_NpcManager* pMgr, Character* pPlayer);      // 0xd26e0 [V abi]
void sub_00d2960(Unk_NpcManager* pMgr, I32 a, const void* p);    // 0xd2960 [V 3 args]; caller ignores rax
// TU 92: item count of an inventory, 20 for item 0x5db3ac42, 0 when absent.  [V 0x89540]
I32  sub_0089540(const void* pInventory, StringId32 itemId);     // 0x89540
// npc.cpp (TU 105), not reconstructed.
Unk_Vec4      sub_009f600(Character* pNpc);                          // 0x9f600 [V] sub_01a5a10(npc, 0) + (0, 1.5, 0)
bool          sub_00a3d10(Character* pNpc);                          // 0xa3d10 [V] may throw a grenade [I]
Unk_AiEntity* sub_00bab90(Character* pNpc, Unk_ProcessHandle hObject);   // 0xbab90 [V] entity of the object in the npc's knowledge (+0xf40), or NULL
// ray-caster.cpp (TU 247) 0x20a070: the const overload of Unk_RayCaster::GetRay (defined there
// on its own class).  Declared through its symbol because the class above has only 0x20a010.
const Unk_Ray* Unk_RayCasterGetRayConst(const Unk_RayCaster* pRayCaster, U32 index)
    __asm__("_ZNK13Unk_RayCaster6GetRayEj");
// ---- end play-9 ----

// ---- play-1: callees of weapon/process-weapon-base.cpp (TU 684), not reconstructed ----
// npc-manager.cpp (TU 109) 0xd3680: index of the process with unique id `pid` in the manager's handle
// list (+0xc8, 0x10 each), -1 without [V].
I32 sub_00d3680(Unk_NpcManager* pMgr, U32 pid);
// npc.cpp (TU 105) [N string-evidence]: gives the weapon `weaponId` with `count` rounds to the NPC;
// *pOut a byte read by the caller [V 0x6c7564 abi]: rax tested against NULL.
void* GiveWeapon(Character* pNpc, U32 weaponId, I32 count, bool* pOut);   // 0xbfa40
// TU 92 0x8aa00: the dword p +0x08, or def when it is 0 [V].
U32 sub_008aa00(const void* p, U32 def);
// type record tested by 0x6bfcd0 (class UNRESOLVED) [V 0x6bfec3].
extern U8 g_15c2338[];
// ---- end play-1 ----

// ---- play-7: callees of player-base.cpp (TU 465) in the AI directory [V abi], roles [I] ----
// dismemberment.cpp (TU 150): the class is private there (Dismemberment, 0x640 bytes); the members
// player-base.cpp calls, as the original calls them.  Proposal: move the class into this header.
struct Unk_DismembermentHit   // 0x28 bytes, built on the stack [V 0x46ea03, 0x46e550]
{
    StringId32       m_limbId;    // +0x00 [V]
    StringId32       m_kind;      // +0x04 [V] g_10ac890 (0xd1061f2d) or 0
    U32              pad_08[2];
    Unk_Vec4         m_impulse;   // +0x10 [V]
    U8               field_20;    // +0x20 [V] 1
    U8               field_21;    // +0x21 [V] 1
    U8               field_22;    // +0x22 [V] 0
};
extern const StringId32 g_10ac890;                                        // .rodata 0xd1061f2d [V]
class Process;
#include "unk/dismemberment.h"

// Unk_PlayerDismemberment: the same object seen from player-base.cpp.
class Unk_PlayerDismemberment
{
public:
    Unk_PlayerDismemberment(Process* pChar, const void* pSrc);            // 0x1ac420
    ~Unk_PlayerDismemberment();                                          // 0x1acf40
    void sub_01ac580(const void* pResolvedLook, bool force);              // 0x1ac580
    void sub_01ac840();                                                   // 0x1ac840 per-frame update
    bool sub_01ad0f0(U32 meshIndex);                                      // 0x1ad0f0
    bool sub_01ad100(const Unk_DismembermentHit* pHit);                   // 0x1ad100
    bool sub_01adc90(const Unk_DismembermentHit* pHit);                   // 0x1adc90
    U8 m_data[0x640];
};
// noise.cpp (TU 185): queue a noise (same prototype as the definition).
void sub_01d0bb0(StringId32 noiseId, const Unk_Vec4* pPos, Process* pSource, I32 type, float scale);   // 0x1d0bb0
// npc-manager.cpp (TU 109): true when one of the NPCs passes the callee's tests (faction).
bool sub_00c9da0(Unk_NpcManager* pMgr);                                   // 0xc9da0
// TU 105: process the NPC follows through its knowledge (+0xf40) [I]; NULL when none.
Process* sub_00ba600(Process* pNpc);                                      // 0xba600
// TU 105: skill lookup (module 0x3167409d, 0x4121f9e2) applied to the object by sub_07ea5e0 [I].
void sub_00a75b0(Process* pObj);                                          // 0xa75b0
// TU 105: attack record +0xa4 is 5, or 2 with byte +0x18 of its DC record (+0x87c) set.
bool sub_00a2a40(const void* pAttack);                                    // 0xa2a40
// ai/base/ai-game-util.cpp (TU 119): weapon kind (sub_0106270) to a string id [I].
U32  sub_0106300(U32 kind);                                               // 0x106300
// TU 94 (no path): ring of 16 positions (x, z) of a character, 0x84 bytes.
struct Unk_PositionHistory
{
    Unk_PositionHistory();                                                // 0x8baf0 count / index = 0, changed = true
    void sub_008bb20(const Unk_Vec4* pPos);                               // 0x8bb20 append when moved far enough
    void sub_008bc20(const Unk_Vec4* pPositions, U32 count);              // 0x8bc20 drop old points [I]
    void sub_008bde0(void* pBitmap, const Locator* pGrid, const Unk_Vec4* pRadius);   // 0x8bde0 rasterise (Unk_Bitmap2d128)
    void sub_008c110();                                                   // 0x8c110 clear
    float m_points[16][2];   // +0x00 [V]
    U8    m_first;           // +0x80 [V]
    U8    m_count;           // +0x81 [V]
    U8    m_changed;         // +0x82 [V]
    U8    pad_83;
};
// dialog-manager.cpp (common/audio, TU 10): fills two facts (0xcc2cd4bc, 0xb03dbac2) for a character.
struct FactDictionary;
bool sub_00177f0(void* pMgr, Process* p, FactDictionary* pDict);          // 0x177f0 [V abi]
// ---- end play-7 ----

// ---- play-5 (carry-object.cpp): callees of TU 356 [V abi; roles I] ----
// noise.cpp (TU 227): report a noise of the given type at a position.  material 0: none.
void sub_01d0bb0(StringId32 type, const Unk_Vec4* pPos, Process* pSource, U32 material, float scale);   // 0x1d0bb0
// npc-manager.cpp (TU 109): second copy of Unk_NpcManagerAccess's constructor (0xd5a50, same
// body as 0xd5af0), and the lookup of an NPC handle by its user id.
struct Unk_NpcManagerAccess2
{
    Unk_NpcMgrLock* m_pLock;
    const char*     field_08;
    const char*     field_10;
    U32             field_18;
    U32             pad_1c;
    Unk_NpcManager* m_pMgr;      // +0x20 [V]

    Unk_NpcManagerAccess2();     // 0xd5a50
    ~Unk_NpcManagerAccess2()
    {
        Unk_NpcMgrLock* pLock = m_pLock;
        __builtin_ia32_sfence();
        I64 id = Unk_NpcMgrLockOwnerId();
        if (pLock->m_owner == id && --pLock->m_count == 0)
            __sync_lock_test_and_set(&pLock->m_owner, (I64)0);
    }
};
struct Unk_ProcessHandle;
Unk_ProcessHandle sub_00d2090(Unk_NpcManager* pMgr, StringId32 id);   // 0xd2090
// ---- end play-5 ----

// ---- play-3: callees of the bullet projectiles (weapon/projectile-base.cpp, projectile-bullet-instant.cpp) ----
void       sub_00d5b90(Unk_NpcManagerAccess* pSelf);   // 0xd5b90 npc-manager.cpp: second constructor, same body as 0xd5af0 [V]
bool       sub_00c4370(Process* pNpc, const void* p);  // 0xc4370 npc.cpp: [V abi] role UNRESOLVED
Character* sub_00ed3e0(Process* p);                    // 0xed3e0 simple-npc.cpp: checked downcast (type record g_1575760 "SimpleNpc"), NULL-safe [V]
extern U8  g_1575760[];                                // type record "SimpleNpc" [N]
extern U8  g_15e19c4;                                  // [V 0x6ba289] when set, attack damage is 10000
// ---- end play-3 ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callee of player-inventory.cpp.  Prototype from abi [V].
bool sub_00c9e40(Unk_NpcManager* self);   // 0xc9e40
// ---- end play-8 ----

// ---------------------------------------------------------------------------
// Appended by night-a for ai/component/look-aim.cpp (TU 209): the remaining look/aim modes and
// their callees.  Layouts [V] at the addresses given; roles [I].  Every mode below has an
// implicit (inline) destructor and the 7-slot vtable described at Unk_LookAimMode.
// ---------------------------------------------------------------------------
// The "no answer" mode installed by Unk_LookAimStorage (vt_1494dd8, 8 bytes): Evaluate returns
// g_157dea0.  Its type id 0x1bfdf56c is tested by behavior-move-to.cpp (0x10c520).
class Unk_LookAimMode_1494dd8 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1a9240
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab740
    virtual StringId32 vf_28() const;                      // 0x1ab630 0x1bfdf56c
};
// vt_1494e20: 5 m along the process's forward axis, at its height + 1.4 (g_157de90). [V 0x1a9270]
class Unk_LookAimMode_1494e20 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1a9270
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab780
    virtual StringId32 vf_28() const;                      // 0x1ab640 0xadea8c80
};
// vt_1494e68: the nav character's move target (sub_086a810). [V 0x1a9410]
class Unk_LookAimMode_1494e68 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1a9410
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab7c0
    virtual StringId32 vf_28() const;                      // 0x1ab650 0xbea238d6
};
// vt_1494f40: sub_08695f0 of the NPC raised by 1.4 (answer +0x30 cleared). [V 0x1a9b50]
class Unk_LookAimMode_1494f40 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1a9b50
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab850
    virtual StringId32 vf_28() const;                      // 0x1ab680 0xd5419ed3
};
// vt_1494fd0: player 0's locator (slot +0x7f0) position. [V 0x1aa090]
class Unk_LookAimMode_1494fd0 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1aa090
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab8c0
    virtual StringId32 vf_28() const;                      // 0x1ab6a0 0x0e463389
};
// vt_1495018: the process's slot +0x768 point (parent space) in world space. [V 0x1aa170]
class Unk_LookAimMode_1495018 : public Unk_LookAimMode
{
public:
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1aa170
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab900
    virtual StringId32 vf_28() const;                      // 0x1ab6b0 0xdef1ee42
};
// vt_1494cb8, 0x20 bytes: the process position + (0, 1.5, 0) + 10 * m_10 (a direction [I]).
class Unk_LookAimMode_1494cb8 : public Unk_LookAimMode
{
public:
    Unk_LookAimMode_1494cb8(const Unk_Vec4& dir);          // 0x1aa400
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1aa420
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1aa4e0
    virtual StringId32 vf_28() const;                      // 0x1ab6d0 0xd1d42abb
    Unk_Vec4 m_10;   // +0x10 [V]
};
// vt_1494d48, 0x18 bytes: looks at one of the closest threats (player first), re-chosen at random
// (weights sub_0104b50) every m_0c ticks.  [V 0x1aa840, 0x1aa860, 0x1aab70]
class Unk_LookAimMode_1494d48 : public Unk_LookAimMode
{
public:
    Unk_LookAimMode_1494d48(Unk_AiFrame interval);         // 0x1aa840
    virtual void Update(Process* p);                       // 0x1aa860
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1aab70
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab040
    virtual StringId32 vf_28() const;                      // 0x1ab6f0 0xcdbc1cf1
    U8  m_08;    // +0x08 [V] index of the chosen threat
    I32 m_0c;    // +0x0c [V] interval (ticks)
    I32 m_10;    // +0x10 [V] time of the last choice (0xc0000000 never)
};
// vt_1494d90, 0x40 bytes: an idle look point re-chosen every m_20 ticks (in front of the camera when
// m_2c is set, else in front of the process), valid for m_20 * m_30 ticks.  [V 0x1ab070..0x1ab560]
class Unk_LookAimMode_1494d90 : public Unk_LookAimMode
{
public:
    Unk_LookAimMode_1494d90(Unk_AiFrame interval);         // 0x1ab070
    virtual void Update(Process* p);                       // 0x1ab380
    virtual Unk_BuddyLookAimResult Evaluate(Process* p);   // 0x1ab3e0
    virtual Unk_LookAimMode* vf_20(void* pMem) const;      // 0x1ab4e0
    virtual StringId32 vf_28() const;                      // 0x1ab700 0x9376583e
    Unk_Vec4 sub_01ab0b0(Process* p);                      // 0x1ab0b0 new look point
    void sub_01ab540(float f);                             // 0x1ab540 m_28 = f
    void sub_01ab550();                                    // 0x1ab550 m_2c = true
    void sub_01ab560(float f);                             // 0x1ab560 m_30 = f
    Unk_Vec4 m_10;   // +0x10 [V] current look point
    I32      m_20;   // +0x20 [V] interval (ticks)
    I32      m_24;   // +0x24 [V] time of the last choice (0xc0000000 never)
    float    m_28;   // +0x28 [V] 0; height offset of the random range
    bool     m_2c;   // +0x2c [V] false; use the camera
    float    m_30;   // +0x30 [V] 1.05; validity factor
};
// The "no answer" result (bss, built by the static initialiser 0x1ab9c0). [V]
extern Unk_BuddyLookAimResult g_157dea0;
// The look/aim answer for one point (both points p), or two points; asserts 'IsFinite(p)' /
// 'IsFinite(p2)' in function "success" [N assert text]. No callers: inlined everywhere. [V]
Unk_BuddyLookAimResult sub_01a90c0(const Unk_Vec4& p);                         // 0x1a90c0
Unk_BuddyLookAimResult sub_01a9150(const Unk_Vec4& p, const Unk_Vec4& p2);     // 0x1a9150
// Up to maxCount closest threats into ppEnts with weights: the player's entity first (weight 1)
// when the NPC's +0x494 bit 1 is set, then CollectClosestThreats with equal weights summing to 1.
// Returns the count.  No callers (inlined in 0x1aa860 and 0x1aab70). [V 0x1aaa50]
U32 sub_01aaa50(Character* pNpc, Unk_AiEntity** ppEnts, float* pWeights, U32 maxCount);
// ai-game-util.cpp (TU 119) [DB name, string-evidence]: closest threats of pNpc, at most maxCount,
// into ppOut / pDistOut, count through pCount. Return value not used here. [V abi]
void CollectClosestThreats(Character* pNpc, Unk_AiEntity** ppOut, float* pDistOut, U32 maxCount, U32* pCount);   // 0x107080
// ai-game-util.cpp (TU 119): walker over a Unk_PathWaypoints (0x78 bytes, sub_0108080 constructs;
// +0x10 direction of the current leg [I], +0x74 at the end [I]). [V 0x108080, 0x108240, 0x108250]
struct Unk_PathWalker
{
    void*    m_pPath;     // +0x00 [V]
    U8       pad_08[8];
    Unk_Vec4 m_10;        // +0x10 [V] multiplied by the step at 0x1a9807
    U8       pad_20[0x58];
};
struct Unk_PathWaypoints;   // unk/nav.h
void     sub_0108080(Unk_PathWalker* pWalker, const Unk_PathWaypoints* pPath);   // 0x108080 constructor
void     sub_0107d40(Unk_PathWalker* pWalker, const Unk_Vec4* pStep);          // 0x107d40 advance [I]
Unk_Vec4 sub_0108250(const Unk_PathWalker* pWalker);                           // 0x108250 +0x20 + +0x10 * +0x50
bool     sub_0108240(const Unk_PathWalker* pWalker);                           // 0x108240 returns +0x74
// knowledge/entity.cpp (TU 248): two points of an entity (sret) [V abi]; roles [I].
Unk_Vec4 sub_02121c0(const Unk_AiEntity* pEntity);   // 0x2121c0
Unk_Vec4 sub_0212520(const Unk_AiEntity* pEntity);   // 0x212520
// nav-character.cpp (TU 874): same prototypes as unk/player-nav-character.h.
void*    sub_086a4d0(Character* p);                  // 0x86a4d0 returns p + 0x770
Unk_Vec4 sub_086a810(Unk_NavCharacter* p);           // 0x86a810 move target in world space [I]
// sync-action-controller.cpp (TU 197), night-a: ai-game-util.cpp (TU 119) RequestVox
// [N string-evidence: assert function name 'RequestVox', 'pNpc' at 0x1050f2].  rdi / esi / rdx
// read [V abi]; the third argument is passed as NULL by TU 197 (0x191f52), type UNRESOLVED.
// Return type UNRESOLVED (ends in a tail call; TU 197 ignores it).
void RequestVox(Character* pNpc, StringId32 vox, const void* pParams);   // 0x1050d0
// ---- end night-a look-aim.cpp ----

// Appended by night-b for tasks/tension.cpp (TU 628): npc-manager.cpp handle of NPC index i
// (rax:rdx), same prototype as unk/melee-magnet.h's [V 0x649fc6].
Unk_ProcessHandle sub_00d1380(Unk_NpcManager* pMgr, U32 index);   // 0xd1380
#endif // UNK_GAME_AI_H

// ---------------------------------------------------------------------------
// Appended by ov-ai-1 for ai/characters/infected.cpp (TU 165).  Separate guard: appended after
// the main #endif.  Argument registers [V abi]; roles [I] unless noted.
// ---------------------------------------------------------------------------
#ifndef UNK_GAME_AI_H_INFECTED
#define UNK_GAME_AI_H_INFECTED
// npc.cpp (TU 105): Npc's slot overrides called directly by Infected.
I32  sub_00969d0(Character* pNpc, Unk_ProcessSpawnInfo* pInfo);           // 0x969d0 Npc Init (slot +0x60)
void sub_00bb520(Character* pNpc, I64 delta, uintptr_t lo, uintptr_t hi); // 0xbb520 Npc relocate (slot +0x10)
void sub_00a12e0(Character* pNpc, U32 id, I32 a2);                        // 0xa12e0 (Init passes spawn id 0x5cd3eb87, -1)
// Constructors of three Npc-owned objects built by Infected's Init (TUs 258, 259, 261; sizes
// 0x2870, 0x25c0, 0x1a20; stored at Npc +0xc30, +0xc38, +0xc48).  Classes UNRESOLVED.
void sub_022b540(void* pThis, Character* pNpc);   // 0x22b540
void sub_0232530(void* pThis, Character* pNpc);   // 0x232530
void sub_022e610(void* pThis, Character* pNpc);   // 0x22e610
// ai-game-util.cpp (TU 119): overlay-set id of "<prefix>-<a>-<b>" [I] (same prototype as
// unk/player-grapple-npc.h).  human.cpp (TU 162): sprintf-like formatter (unk/render.h).
StringId32 sub_0108c90(const char* prefix, const char* a, const char* b);   // 0x108c90
int        sub_01316e0(char* buf, const char* fmt, ...);                     // 0x1316e0
// npc.cpp (TU 105) / nav-character.cpp (TU 874): base implementations of the Npc slots that
// Infected overrides and calls first.  Second arguments [V abi]; types [I].
void sub_009e4d0(Character* pNpc, void* pAnimControl);     // 0x9e4d0 Npc slot +0x930
void sub_0093d00(Character* pNpc, void* pAnimControl);     // 0x93d00 Npc slot +0x938
U32  sub_08681d0(Character* pNpc, bool b);                 // 0x8681d0 slot +0x950 (Infected forwards a bool in sil; abi reads rdi only)
U32  sub_08682e0(Character* pNpc);                         // 0x8682e0 slot +0x958
I32  sub_008e9d0(Character* pNpc, U32 a1);                 // 0x8e9d0 demeanor setup; > 0 is an error code
const void* sub_008ec20(Character* pNpc, U32 a1, U32 a2);  // 0x8ec20 demeanor record [I]
U32  sub_0094720(Character* pNpc);                         // 0x94720 Npc slot +0xad0 (returns a constant mask)
// Animation-action controller factories (TUs 178..203, no arguments, pointer result [V abi]);
// installed by Infected's slot +0x940 in nav-action slots 0..0x14.  Classes UNRESOLVED.
class Unk_AnimActionController* sub_0171070();   // 0x171070
class Unk_AnimActionController* sub_01a0860();   // 0x1a0860
class Unk_AnimActionController* sub_0169ea0();   // 0x169ea0
class Unk_AnimActionController* sub_01955f0();   // 0x1955f0
class Unk_AnimActionController* sub_0192a40();   // 0x192a40
class Unk_AnimActionController* sub_0159860();   // 0x159860
class Unk_AnimActionController* sub_0162a40();   // 0x162a40
class Unk_AnimActionController* sub_01593b0();   // 0x1593b0
class Unk_AnimActionController* sub_0159800();   // 0x159800
class Unk_AnimActionController* sub_01a0bc0();   // 0x1a0bc0
class Unk_AnimActionController* sub_016f450();   // 0x16f450
// 0x190-byte object (TU 199) whose member at +0x168 is installed as nav action 0x18.
void sub_0194ad0(void* pThis, Character* pNpc);  // 0x194ad0 constructor [I]
// npc.cpp (TU 105): Npc's constructor / destructor (DB names Npc::Npc, Npc::~Npc) and the
// slot +0x430 body Infected calls (8-bit return [V abi]).
void sub_0095c20(Character* pNpc);   // 0x95c20 Npc::Npc
void sub_00964c0(Character* pNpc);   // 0x964c0 Npc::~Npc
bool sub_00c3c00(Character* pNpc);   // 0xc3c00
// Infected's vtable in the image (0x1487fc0, owned by TU 165; the factory stores &vt[2]).
extern void* vt_1487fc0[];
// Checked downcasts to Infected (TU 165), typed as Character like unk/player-tu0584.h's
// declaration of 0x139a00 [I: const overload].
Character*       sub_0139a00(Process* pProcess);         // 0x139a00
const Character* sub_0139a40(const Process* pProcess);   // 0x139a40
// knowledge.cpp (TU 249): entity list of the knowledge object (Npc +0xf40) [V: knowledge.cpp].
Unk_AiEntity* sub_021a990(void* pKnowledge);   // 0x21a990 first entity
Unk_AiEntity* sub_021a9a0(void* pKnowledge);   // 0x21a9a0 end (the list sentinel)
// Npc's slot +0xaa8 body (TU 105) and a TU 210 call with the NPC's nav poly [V abi: 2 args, void].
void sub_00b3000(Character* pNpc);                      // 0xb3000
void sub_01aba50(void* pObj, Unk_NavPoly* pPoly);       // 0x1aba50 (pObj = Infected +0x44b8)
#endif // UNK_GAME_AI_H_INFECTED

// ---------------------------------------------------------------------------
// Appended by opus-night for ai/skill/follow-skill.cpp (TU 277).  Argument registers [V abi];
// roles [I] unless noted.
// ---------------------------------------------------------------------------
#ifndef UNK_GAME_AI_H_FOLLOW_SKILL
#define UNK_GAME_AI_H_FOLLOW_SKILL
// buddy-combat-logic.cpp (TU 218, not reconstructed): the NPC's buddy combat logic, the first
// pointer of the look/aim holder (+0xf78; Unk_NpcBuddyLookAim reads +0x08).  Byte +0x00 bit 6 is
// tested before sub_01bd520 [V 0x24d712].
static inline void* Unk_NpcBuddyCombatLogic(const Character* pNpc)
{
    void* const* pHolder = *(void* const* const*)((const U8*)pNpc + 0xf78);
    return pHolder ? *pHolder : NULL;
}
void sub_01b7180(void* pLogic, Character* pNpc);                          // 0x1b7180 update [I]
bool sub_01bd9e0(void* pLogic, Character* pNpc, Unk_Vec4* pOut);          // 0x1bd9e0 a body position to move to [I]
bool sub_01bd520(void* pLogic, Character* pNpc, const ProcessSnapshot* pLeader,
                 const void* pGiveParams);                                // 0x1bd520 fills a BehaviorGive parameter block [I]
// ai-game-util.cpp (TU 119): called from FollowSkill::OnExit [V abi 1 argument].
void sub_0108a70(Character* pNpc);                                        // 0x108a70
#endif // UNK_GAME_AI_H_FOLLOW_SKILL
// ---- opus-night: TU 113 (tu_0113.cpp, game/ai/simple, no path string) ----
// Target of a SimpleNpc (cleared by SimpleNpc::SimpleNpc 0xed460): a process handle with a joint
// index, or a fixed point.  Only these offsets are touched [V 0xe4f30..0xe5178].
#ifndef UNK_GAME_AI_H_SIMPLE_TARGET
#define UNK_GAME_AI_H_SIMPLE_TARGET
#include "unk/bound-frame.h"   // Locator
struct Unk_SimpleTarget
{
    Unk_ProcessHandleRec* m_pRec;    // +0x00 [V] handle record of the target object
    U32                   m_id;      // +0x08 [V] its process id (Process +0x8c)
    U32                   pad_0c;
    I32                   m_joint;   // +0x10 [V] joint index; -1 = m_point, -2 = none
    U32                   pad_14[3];
    Unk_Vec4              m_point;   // +0x20 [V]
};
class NdGameObject;
void      sub_00e4f30(Unk_SimpleTarget* pTarget);                                         // clear
bool      sub_00e4f50(Unk_SimpleTarget* pTarget, NdGameObject* pObj, StringId32 jointId);  // joint by name
bool      sub_00e4f90(Unk_SimpleTarget* pTarget, NdGameObject* pObj, I32 joint);           // joint by index
bool      sub_00e4fb0(Unk_SimpleTarget* pTarget, const Unk_Vec4* pPoint);                  // fixed point
bool      sub_00e4fd0(Unk_SimpleTarget* pTarget);                                         // none
Unk_Vec4* sub_00e4fe0(Unk_Vec4* pOut, const Unk_SimpleTarget* pTarget, const Locator* pSpace,
                      const Locator* pDefault);                                           // target position
#endif // UNK_GAME_AI_H_SIMPLE_TARGET
