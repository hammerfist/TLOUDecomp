// TU 49, 0x42de0..0x43480, five functions. No source path string.
// Game script argument readers. The original passes an empty string at
// 0x108ea12 for id names in diagnostics.
#include "unk/script-character-args.h"

// @func 0x00042de0
Character* sub_0042de0(ScriptArgIterator* it, int required, int advance)
{
    if (it->m_index >= it->m_argc) return nullptr;
    int report = it->sub_0811940(required);
    U32 id = it->m_argv[it->m_index].m_u32;
    U32 arg = it->m_index + 1;
    if (advance) it->m_index = arg;
    if (!id) {
        if (report)
            it->sub_08118f0("%s: Arg %u: Player name is null\n", it->sub_0811900(), arg);
        return nullptr;
    }
    Process* object = sub_07eaa10(id);
    if (!object) {
        if (report)
            it->sub_08118f0("%s: Arg %u: Player '%s' not found\n", it->sub_0811900(), arg, "");
        return nullptr;
    }
    Process* player = sub_049c950(object);
    if (!player && report)
        it->sub_08118f0("%s: Arg %u: '%s' is not a Player\n", it->sub_0811900(), arg, "");
    return (Character*)player;
}

// @func 0x00042ee0
Character* sub_0042ee0(ScriptArgIterator* it, I32 def, int advance)
{
    U32 arg = it->m_index + 1;
    I32 index = it->sub_08119f0(def, advance);
    if ((U32)index <= 1) return GetPlayer(index);
    it->sub_08118f0("%s: Arg %u: Invalid player screen index (%d)\n", it->sub_0811900(), arg, index);
    return nullptr;
}

// @func 0x00042f50
Unk_ProcessHandle sub_0042f50(ScriptArgIterator* it, int required, int advance, bool checkLimbo)
{
    if (it->m_index >= it->m_argc) return {};
    int report = it->sub_0811940(required);
    U32 id = it->m_argv[it->m_index].m_u32;
    U32 arg = it->m_index + 1;
    if (advance) it->m_index = arg;
    if (!id) {
        if (report)
            it->sub_08118f0("%s: Arg %u: NPC name is null\n", it->sub_0811900(), arg);
        return {};
    }
    Unk_ProcessHandle handle;
    {
        Unk_NpcManagerAccess2 access;
        handle = sub_00d2090(access.m_pMgr, id);
    }
    if (Unk_CharacterArgs::resolve(handle)) return handle;
    handle = sub_0a7a540(&g_1769bb0, id);
    Process* p = Unk_CharacterArgs::resolve(handle);
    if (p && sub_0bebb00(p->field_38, 0xac6f8fdd) && Unk_CharacterArgs::resolve(handle))
        return handle;
    Unk_CharacterArgs::missingNpc(it, id, arg, report, checkLimbo);
    return {};
}

// @func 0x000431f0
Character* sub_00431f0(ScriptArgIterator* it, int required, int advance, bool checkLimbo)
{
    if (it->m_index >= it->m_argc) return nullptr;
    int report = it->sub_0811940(required);
    U32 id = it->m_argv[it->m_index].m_u32;
    U32 arg = it->m_index + 1;
    if (advance) it->m_index = arg;
    if (!id) {
        if (report)
            it->sub_08118f0("%s: Arg %u: NPC name is null\n", it->sub_0811900(), arg);
        return nullptr;
    }
    Process* npc;
    {
        Unk_NpcManagerAccess access;
        npc = sub_00d24c0(access.m_pMgr, id);
    }
    if (npc) return (Character*)npc;
    Process* p = sub_0a7a3d0(&g_1769bb0, id);
    if (p) {
        U32 bit = *(U32*)(g_156feb0 + 0x14);
        auto* flags = (U64*)((U8*)p->field_38 + 0x20);
        if (flags[bit >> 6] & (1ull << (bit & 63))) return (Character*)p;
    }
    Unk_CharacterArgs::missingNpc(it, id, arg, report, checkLimbo);
    return nullptr;
}

// @func 0x00043430
void* sub_0043430(ScriptArgIterator* it, Unk_Event* event, int required)
{
    void* info = sub_003dd70(event);
    if (required && !info)
        it->sub_08118f0("%s: Not an Attack event -- ignored\n", it->sub_0811900());
    return info;
}
