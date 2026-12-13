// Reconstruction of TU 414 (0x3c8da0..0x3c8f4b, 1 function) by opus-night.
// No source-path string; it sits between t1ps4/src/game/net/net-tus-variable.cpp (TU 413) and
// net-email.cpp (TU 415), so it is a game/net TU of unknown name.
//
// One function (callers 0x376900, 0x3b8b30): fills a Unk_1a92210Status block (unk/sce-net.h) from
// the net state (version, session, player trackers, progression, Facebook id) and hands it to the
// presence cache g_1a92210, which posts it when it changed.  Role INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-ai.h"    // g_15dee08, g_15d5d40
#include "unk/game-net.h"   // GetVersion, g_151c030, g_15c1f80, sub_03a6f50, g_15c3b60, ...
#include "unk/sce-net.h"    // Unk_1a92210Status, g_1a92210, g_16e45e0

// @func 0x003c8da0
void sub_03c8da0()
{
    Unk_1a92210Status status = {};
    status.m_version = GetVersion(g_15dee08, 0, 0);
    status.m_07 = *((uint8_t*)&g_151c030 + 0x1a9c);
    status.m_sessionId = g_151c030.field_18;
    status.m_members = (uint8_t)g_151c030.sub_09a0910();
    status.m_08 = g_15dee08[0x4a8];
    status.m_trackers = 0;
    status.m_0c = 0;
    status.m_10 = 0;
    status.m_14 = -1;
    status.m_18 = -1;
    status.m_20 = 0;
    status.m_30 = sub_03e3430(g_15d1a00, 0);
    status.m_34 = 0;
    status.m_38[0] = *(uint32_t*)((uint8_t*)sub_03a6f50(g_15c1f80) + 0x314);
    status.m_38[1] = *(uint32_t*)((uint8_t*)sub_03a6f50(g_15c1f80) + 0x318);
    status.m_38[2] = *(uint32_t*)((uint8_t*)sub_03a6f50(g_15c1f80) + 0x31c);
    status.m_38[3] = *(uint32_t*)((uint8_t*)sub_03a6f50(g_15c1f80) + 0x320);
    status.m_38[4] = *(uint32_t*)((uint8_t*)sub_03a6f50(g_15c1f80) + 0x324);
    status.m_54 = *(uint32_t*)((uint8_t*)sub_03a6f50(g_15c1f80) + 0x32c);
    status.m_58 = g_16e45e0.m_myId;
    if (*(int32_t*)(g_15d5d40 + 0x57a8) != 0)
    {
        status.m_mode = 2;
        status.m_trackers = (uint8_t)sub_03ee2b0(g_15d5d40);
        status.m_0c = *(int32_t*)(g_15c3b60 + 0x23fc);
        status.m_10 = *(int32_t*)(g_15c3b60 + 0x2648);
        status.m_14 = *(int16_t*)(g_15d5d40 + 0x5740);
        status.m_18 = sub_03f8dc0(g_15d5d40);
    }
    else if (sub_0418450(g_15dee08))
        status.m_mode = 1;
    else
        status.m_mode = 0;
    g_1a92210.sub_0c0d650(&status);
}
