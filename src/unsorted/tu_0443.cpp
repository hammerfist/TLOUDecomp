// Reconstruction of TU 443 (0x416140..0x416386, 8 functions) by opus-night.
// No source-path string (TUs 442 and 444 have none either); module game/net by neighbour
// interpolation.  Its callers are all in t1ps4/src/game/net/lobby-flow.cpp.
//
// Two groups:
//  * dialog result handlers stored as function pointers by lobby-flow.cpp: the first int of
//    the result is the button / state, 6 forwarding to a lobby-flow step;
//  * a set of up to 16 member ids with a count (cleared, add/remove, contains, and a test that
//    every member of a network session is in the set).
#include <stddef.h>
#include <stdint.h>

#include "unk/game-net.h"   // lobby-flow / custom-player-manager callees, g_15dee08, g_158d680, ...
#include "unk/sce-net.h"    // Unk_NetSession, Unk_NetSessionMemberList

// Dialog result (only +0x00 and +0x11 are touched [V 0x416140..0x4161aa]).  File-local overlay.
struct Unk_LobbyDialogResult
{
    int32_t m_button;   // +0x00 [V] 0, 3, 5, 6 handled  [I role]
    uint8_t pad_04[0xd];
    uint8_t m_11;       // +0x11 [V] cleared on 5
};

// Member-id set (0x45 bytes cleared [V 0x416230]).  File-local overlay: the callers in
// lobby-flow.cpp and net-menu.cpp pass it as an untyped pointer.
struct Unk_NetIdSet
{
    uint32_t m_ids[16];   // +0x00 [V]
    int32_t  m_count;     // +0x40 [V] at most 16 (adds stop when > 15)
    uint8_t  m_44;        // +0x44 [V] cleared only
};

// @func 0x00416140
void sub_0416140(const Unk_LobbyDialogResult* pResult)
{
    if (pResult->m_button == 6)
        sub_03bf460();
}

// @func 0x00416150
void sub_0416150(const Unk_LobbyDialogResult* pResult)
{
    if (pResult->m_button == 6)
        sub_03c02b0();
}

// @func 0x00416160
void sub_0416160(const Unk_LobbyDialogResult* pResult)
{
    if (pResult->m_button == 6)
        sub_03c0c40();
}

// @func 0x00416170
void sub_0416170(Unk_LobbyDialogResult* pResult)
{
    if (pResult->m_button == 0)
    {
        sub_03eab30(g_15d38c0, 0);
        sub_03eace0(g_15d38c0, 0);
        sub_03eac00(g_15d38c0);
    }
    if (pResult->m_button == 5)
    {
        pResult->m_11 = 0;
        return;
    }
    if (*(int32_t*)(g_15dee08 + 0x4a8) == 1)
    {
        if (pResult->m_button == 6 && sub_03afd20() != 0x1a && sub_03afd20() != 0x18 &&
            sub_03afd20() != 0x19 && sub_03afd20() != 0x2c && sub_03afd20() != 0x2d)
            sub_030fcc0(g_158d680, false);
    }
    else if (pResult->m_button == 6)
        sub_03bc2a0();
    else if (pResult->m_button == 3)
        sub_03c1340();
}

// @func 0x00416230
void sub_0416230(void* pSetArg)
{
    Unk_NetIdSet* pSet = (Unk_NetIdSet*)pSetArg;
    __builtin_memset(pSet, 0, 0x45);   // ids, count and +0x44 (not the tail padding)
}

// @func 0x00416250
void sub_0416250(void* state, uint32_t id, int value)
{
    Unk_NetIdSet* pSet = (Unk_NetIdSet*)state;
    int32_t count = pSet->m_count;
    if (value)
    {
        if (count > 0)
        {
            for (int64_t i = 0; i < count; i++)
                if (pSet->m_ids[i] == id)
                    return;
            if (count > 15)
                return;
        }
        pSet->m_count = count + 1;
        pSet->m_ids[count] = id;
        return;
    }
    int64_t i;
    for (i = 0; i < count; i++)
        if (pSet->m_ids[i] == id)
            break;
    if (i >= count)
        return;
    for (int32_t j = (int32_t)i + 1; j < pSet->m_count; j++)
        pSet->m_ids[j - 1] = pSet->m_ids[j];
    pSet->m_count--;
}

// @func 0x004162d0
bool sub_04162d0(const void* pSetArg, uint32_t id)
{
    const Unk_NetIdSet* pSet = (const Unk_NetIdSet*)pSetArg;
    for (int64_t i = 0; i < pSet->m_count; i++)
        if (pSet->m_ids[i] == id)
            return true;
    return false;
}

// @func 0x00416300
bool sub_0416300(const void* pSetArg, Unk_NetSession* pSession)
{
    const Unk_NetIdSet* pSet = (const Unk_NetIdSet*)pSetArg;
    if (g_151f734[0xd8])
        return true;
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    pSession->sub_09a0cf0(&list, false);
    for (uint64_t m = 0; m < list.m_count; m++)
    {
        if (!sub_04162d0(pSet, list.m_members[m]->field_e8))
            return false;
    }
    return true;
}
