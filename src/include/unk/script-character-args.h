// TU 49 script argument lookups. Reconstructed declarations, owner p9.
#pragma once
#include "unk/gamelib-script.h"
#include "unk/game-ai.h"

Unk_ProcessHandle sub_0a7a540(Unk_ProcessMgr*, StringId32);
Process* sub_00d24c0(Unk_NpcManager*, U32);
const U8* sub_00cfee0(Unk_NpcManager*, U32);
struct Unk_NetAttack;   // unk/game-net.h
Unk_NetAttack* sub_003dd70(Unk_Event*);   // 0x3dd70 same code as sub_003dd90 (attack record of an attack event)

namespace Unk_CharacterArgs {
inline Process* resolve(Unk_ProcessHandle handle)
{
    if (!handle.m_pRec || !handle.m_id) return nullptr;
    auto* p = handle.m_pRec->m_pProcess;
    return p && p->field_8c == handle.m_id ? p : nullptr;
}

inline void missingNpc(ScriptArgIterator* it, U32 id, U32 arg, int required, bool checkLimbo)
{
    if (checkLimbo) {
        Unk_NpcManagerAccessB access;
        const U8* npc = sub_00cfee0(access.m_pMgr, id);
        if (npc && !(npc[0x44] & 1)) {
            it->sub_08118f0("%s: NPC '%s' found in limbo.\n -> This function does not support limbo NPCs, please see an AI engineer if you need it to.\n",
                            it->sub_0811900(), "");
            return;
        }
    }
    if (required)
        it->sub_08118f0("%s: Arg %u: NPC '%s' not found\n", it->sub_0811900(), arg, "");
}
}
