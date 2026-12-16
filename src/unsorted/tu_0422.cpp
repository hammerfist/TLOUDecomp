// Reconstruction of TU 422 (0x3e7110..0x3e72d6, 2 functions) by opus-night.
// No source-path string; it sits between t1ps4/src/game/net/net-menu-host.cpp (TU 421) and
// custom-player-manager.cpp (TU 423), so it is a game/net TU of unknown name.
//
// sub_03e7110 sends one net message to every member of the match session g_151dc30;
// sub_03e71a0 builds the 0x28-byte packed member data of the local player (rank, progression,
// session id, ...) and sets it on both sessions.  Roles INFERRED.
//
// Original behaviour kept: the member-data block is not cleared, so its padding bytes
// (+0x0e, +0x18, +0x1d..+0x27) are sent uninitialised.
#include <stddef.h>
#include <stdint.h>

#include "unk/level.h"      // Unk_GameIface
#include "unk/startup.h"    // g_156a488
#include "unk/game-ai.h"    // g_15d5d40
#include "unk/game-net.h"   // g_151dc30, g_151c030, sub_03d8760, sub_03a6f50, ...
#include "unk/net-menu.h"   // sub_03bbdf0
#include "unk/sce-net.h"    // Unk_NetSession, Unk_NetSessionMemberList

// Member data of the local player (file-local overlay: only this TU builds it).  Packed: the
// stores at +0x0a and +0x19 are unaligned [V 0x3e72b6, 0x3e7272].
#pragma pack(push, 1)
struct Unk_NetMemberData
{
    uint64_t m_sessionId;   // +0x00 [V] g_151c030 session id when it is joined by two or more
    uint8_t  m_08;          // +0x08 [V] sub_03bbdf0(g_15c3398)
    uint8_t  m_09;          // +0x09 [V] player data +0x300, 0 when the game interface vf_30 says so
    uint32_t m_0a;          // +0x0a [V] g_15d5d40 +0x5742
    uint8_t  pad_0e[2];
    int32_t  m_10;          // +0x10 [V] sub_032c590(average, player data +0x1e44)
    int32_t  m_14;          // +0x14 [V] sub_03e3300(g_15d1a00, 1)
    uint8_t  pad_18;
    uint32_t m_19;          // +0x19 [V] player data +0x654
    uint8_t  pad_1d[0xb];
};
#pragma pack(pop)

static inline uint8_t* Unk_LocalPlayerData()
{
    return (uint8_t*)sub_03a6f50(g_15c1f80);
}

// @func 0x003e7110
void sub_03e7110(U32 msg, const void* pData, U32 size)
{
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    g_151dc30.sub_09a0cf0(&list, false);
    for (uint32_t i = 0; i < list.m_count; i++)
        sub_03d8760(list.m_members[i]->field_f0, msg, pData, size);
}

// @func 0x003e71a0
void sub_03e71a0()
{
    Unk_NetMemberData data;
    data.m_08 = (uint8_t)sub_03bbdf0(g_15c3398);
    int32_t sum = *(int32_t*)(Unk_LocalPlayerData() + 0x1e34);
    sum += *(int32_t*)(Unk_LocalPlayerData() + 0x1e38);
    sum += *(int32_t*)(Unk_LocalPlayerData() + 0x1e5c);
    data.m_10 = sub_032c590(sum / 7, *(uint32_t*)(Unk_LocalPlayerData() + 0x1e44));
    data.m_14 = sub_03e3300(g_15d1a00, 1);
    data.m_09 = reinterpret_cast<Unk_GameIface*>(g_156a488)->vf_30() ? 0 : Unk_LocalPlayerData()[0x300];
    data.m_19 = *(uint32_t*)(Unk_LocalPlayerData() + 0x654);
    int32_t members = g_151c030.sub_09a0c60();
    // Q14: written as a cleared default; the original compares members < 2 (cmovl), not <= 1.
    uint64_t id = g_151c030.field_18;
    if (!g_151c030.field_c8 || members < 2)
        id = 0;
    data.m_sessionId = id;
    data.m_0a = *(uint32_t*)(g_15d5d40 + 0x5742);
    g_151dc30.SetMemberData(&data, sizeof(data));
    g_151c030.SetMemberData(&data, sizeof(data));
}
