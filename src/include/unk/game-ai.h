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

#endif // UNK_GAME_AI_H
