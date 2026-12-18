// net-session-manager-nd.cpp
//
// TU 1033 (0x99c3a0..0x99ed9d, 31 functions).  Reconstruction by o55-ndnet-6.
// Original path (assert file string of GetSessionForSessionId / SetMemberData):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-session-manager-nd.cpp
//
// Session manager talking to a matchmaking server (Unk_NdSessionManager, vt_14ea220;
// layout in unk/sce-net.h), created by threadNetInit.  One TCP connection (field_24840) to
// the host / port read from a script symbol (g_15247e8); after a hello exchange keyed by
// TU 1048 / 1049 every room operation is one big-endian message.  The message type ids
// (0x12d..0x146) follow the order of the 'NetMatchmaking<Name> %i' size printout in vf_10,
// so the names in the comments are [I]; every size used here equals the printed one.
// Sessions are numbered 0x7d0..0x7d3 through g_16f12b0 ('kMaxSessions' [N]).
//
// Not reconstructed: the update slot 0x99cd00 (3834 bytes; the receive side of the
// protocol), see the report.  Message buffers are file-local overlays (no other TU uses
// them).  Fields that the original sends without setting are left unset here as well.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT
#include "unk/msg.h"             // sub_0c84ff0
#include "unk/startup.h"         // g_1b76778, g_153d958
#include "unk/ndlib-io.h"        // sub_00fad40
#include "unk/text.h"            // g_1a89630
#include "unk/sce-net.h"         // Unk_NdSessionManager, Unk_NetSession, Unk_NdNetInfo, Unk_9a7fb0

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-session-manager-nd.cpp";

// ---------------------------------------------------------------------------
// File-local message layouts (sent big-endian; sizes [V] from the sends and the size list)
// ---------------------------------------------------------------------------

struct Unk_MmClientHello {          // 0x30 'NetMatchmakingClientHello', type 0x12d
    uint32_t m_type;
    uint32_t field_04;
    uint8_t  field_08[0x24];        // copy of manager field_08
    uint8_t  pad_2c[4];
};
struct Unk_MmServerHello {          // 0x10 'NetMatchmakingServerHello', type 0x12e
    uint32_t m_type;
    uint32_t field_04;
    uint32_t field_08;              // stored in field_2483c, keys the reply
    uint32_t field_0c;
};
struct Unk_MmClientHello2 {         // 0x08 'NetMatchmakingClientHello2', type 0x146
    uint32_t m_type;
    uint32_t field_04;              // sum of the four key words
};
struct Unk_MmRoomCreate {           // 0xe8 'NetMatchmakingRoomCreate', type 0x12f
    uint32_t m_type;                // +0x00
    uint32_t field_04;              // +0x04 not set
    uint32_t field_08;              // +0x08 session id
    uint32_t field_0c;              // +0x0c session +0x14
    uint32_t field_10;              // +0x10 language id | net info flags
    uint32_t field_14;              // +0x14 attribute bits
    uint16_t field_18;              // +0x18 0
    uint16_t field_1a;              // +0x1a 0
    uint16_t field_1c;              // +0x1c
    uint8_t  field_1e;              // +0x1e (0xff when not positive)
    uint8_t  field_1f;              // +0x1f not set
    uint16_t field_20;              // +0x20 net info +0x100 (truncated)
    uint16_t field_22;              // +0x22 net info +0xfc (truncated)
    uint16_t field_24;              // +0x24
    uint8_t  field_26;              // +0x26 member data size
    uint8_t  field_27;              // +0x27 flags 8 | 4
    char     field_28[0x80];        // +0x28 room name
    uint8_t  field_a8[0x40];        // +0xa8 member data
};
struct Unk_MmRoomJoin {             // 0x58 'NetMatchmakingRoomJoin', type 0x130
    uint32_t m_type;
    uint32_t field_04;              // swapped without being set
    uint32_t field_08;              // session id
    uint8_t  field_0c;              // member data size
    uint8_t  pad_0d[3];
    uint64_t field_10;              // room id
    uint8_t  field_18[0x40];        // member data
};
struct Unk_MmRoomLeave {            // 0x10 'NetMatchmakingRoomLeave', type 0x133
    uint32_t m_type;
    uint32_t field_04;              // swapped without being set
    uint64_t field_08;              // room id
};
struct Unk_MmRoomSearch {           // 0x24 'NetMatchmakingRoomSearch', type 0x135
    uint32_t m_type;                // +0x00
    uint32_t field_04;              // +0x04 not set
    uint32_t field_08;              // +0x08 session id
    uint32_t field_0c;              // +0x0c session +0x14
    uint32_t field_10;              // +0x10 attribute bits
    uint16_t field_14;              // +0x14 net info +0x100 (truncated)
    uint16_t field_16;              // +0x16 net info +0xfc (truncated)
    uint16_t field_18;              // +0x18
    uint8_t  field_1a;              // +0x1a
    uint8_t  field_1b;              // +0x1b net info +0x104, at most 1
    uint16_t field_1c;              // +0x1c lower bound
    uint16_t field_1e;              // +0x1e upper bound
    uint32_t field_20;              // +0x20 language id | net info flags, or 0
};
struct Unk_MmRoomArg {              // 0x10: kick out 0x137, promote 0x13c, room flags 0x140
    uint32_t m_type;
    uint16_t field_04;              // swapped
    uint16_t field_06;              // kick out only, not swapped
    uint64_t field_08;              // room id
};
struct Unk_MmSetAttrFlags {         // 0x10 'NetMatchmakingSetAttrFlags', type 0x13e
    uint32_t m_type;
    uint8_t  field_04;              // value
    uint8_t  field_05;              // mask
    uint8_t  pad_06[2];
    uint64_t field_08;              // room id
};
struct Unk_MmMemberSetData {        // 0x50 'NetMatchmakingMemberSetData', type 0x13a
    uint32_t m_type;
    uint8_t  field_04;              // size
    uint8_t  pad_05[3];
    uint64_t field_08;              // room id
    uint8_t  field_10[0x40];
};
struct Unk_MmHostRank {             // 0x10 + 2 * count 'NetMatchmakingHostRank', type 0x142
    uint32_t m_type;
    uint16_t field_04;              // count
    uint8_t  pad_06[2];
    uint64_t field_08;              // room id
    uint16_t field_10[1];           // count entries
};
struct Unk_MmSetRoomName {          // 0x90 'NetMatchmakingSetRoomName', type 0x143
    uint32_t m_type;
    uint8_t  pad_04[4];
    uint64_t field_08;              // room id
    char     field_10[0x80];
};

// Key of the hello exchange (rodata 0x11506d0).
static const uint32_t s_helloKey[4] = { 0x12345678, 0x98765432, 0xabcdef88, 0x89abcdef };

// Inline slot test (out-of-line copy: sub_099c770).
static inline bool Unk_HasSlot(Unk_NdSessionManager* pMgr, Unk_NetSession* pSession)
{
    for (int32_t i = 0; i < 4; ++i) {
        if (pMgr->field_50[i].m_pSession == pSession)
            return true;
    }
    return false;
}

// The two calls left by a compiled-out message on channel 0x16 (INFERRED, as in web-api.cpp).
static inline void Unk_Channel16Msg()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// Language id of category 1 combined with the flag bits of the net info.
static inline uint32_t Unk_LanguageFlags()
{
    const uint32_t* pFlags = Unk_GetNdNetInfo()->vf_90();
    return g_1a89630.m_languages[g_1a89630.m_current[1]].m_id | *pFlags;
}

// @func 0x0099c3a0 sym=_ZL11sub_099c3a0PcmPKcz
// @func 0x0099c460 sym=_ZL11sub_099c460PKcibS0_z
ND_TU_STATIC_HELPERS(sub_099c3a0, sub_099c460)

Unk_NetSession* g_16f12b0[4];

// @func 0x0099c580
// Returns 0x7d0 + the table index of pSession, entering it in the first free entry (the
// last entry when none is free) when it is not there yet.
int32_t sub_099c580(Unk_NetSession* pSession)
{
    for (int32_t i = 3; i >= 0; --i) {
        if (g_16f12b0[i] == pSession)
            return 0x7d0 + i;
    }
    int32_t i = 0;
    while (i < 3 && g_16f12b0[i])
        ++i;
    g_16f12b0[i] = pSession;
    return 0x7d0 + i;
}

// @func 0x0099c5f0
Unk_NetSession* GetSessionForSessionId(int32_t sessionId)
{
    sessionId -= 0x7d0;
    RECON_ASSERT((uint32_t)sessionId < 4, "sessionId >= 0 && sessionId < kMaxSessions", s_file,
                 "GetSessionForSessionId", 0x27b);
    return g_16f12b0[sessionId];
}

// @func 0x0099c650 sym=_ZN20Unk_NdSessionManagerC2Ev
Unk_NdSessionManager::Unk_NdSessionManager()
{
}

// Closes the server connection.  Deleting destructor: 0x99c730.
// @func 0x0099c710 sym=_ZN20Unk_NdSessionManagerD2Ev
// @func 0x0099c730 sym=_ZN20Unk_NdSessionManagerD0Ev
Unk_NdSessionManager::~Unk_NdSessionManager()
{
    field_24840.sub_09a82f0();
}

// @func 0x0099c770
Unk_NdSessionSlot* Unk_NdSessionManager::sub_099c770(Unk_NetSession* pSession)
{
    for (int32_t i = 0; i < 4; ++i) {
        if (field_50[i].m_pSession == pSession)
            return &field_50[i];
    }
    return NULL;
}

// @func 0x0099c7c0
// As the LAN manager: slot index of pSession, added to the first free slot; -1 when full.
int32_t Unk_NdSessionManager::vf_28(Unk_NetSession* pSession)
{
    for (int32_t i = 0; i < 4; ++i) {
        if (field_50[i].m_pSession == pSession)
            return i;
    }
    for (int32_t i = 0; i < 4; ++i) {
        if (!field_50[i].m_pSession) {
            field_50[i].m_pSession = pSession;
            sub_099f460(pSession, this);
            return i;
        }
    }
    return -1;
}

// @func 0x0099c870
Unk_NetSession* Unk_NdSessionManager::sub_099c870(uint64_t id)
{
    for (int32_t i = 0; i < 4; ++i) {
        Unk_NetSession* pSession = field_50[i].m_pSession;
        if (pSession && pSession->field_18 == id)
            return pSession;
    }
    return NULL;
}

// @func 0x0099c8c0
// Connects to the matchmaking server named by the script symbol g_15247e8, prints the
// message sizes, sends the hello and answers the server hello with the keyed sum of
// field_08.  Returns the connect result, -1 when the server did not answer 0x12e.
int32_t Unk_NdSessionManager::vf_10()
{
    field_23830 = 0x232a;
    uint64_t start = g_1b76778;
    uint64_t ticks = __builtin_ia32_rdtsc() - start;
    uint64_t freq = g_153d958;
    uint64_t secs = ticks / freq;
    field_24838 = (float)secs + (float)(ticks - secs * freq) / (float)freq + 30.0f;

    const uint8_t* pData = (const uint8_t*)sub_00fad40(&g_15247e8);
    const uint8_t* pServer = *(const uint8_t* const*)(*(const uint8_t* const*)(pData + 0xb0) + 8);
    int32_t result = field_24840.sub_09a8460(*(const char* const*)pServer,
                                             *(const uint32_t*)(pServer + 8), false, false);

    // Sizes of the protocol records (sizeof values in the original).
    printf("NetMatchmakingClientHello %i\n", 0x30);
    printf("NetMatchmakingServerHello %i\n", 0x10);
    printf("NetMatchmakingRoomCreate %i\n", 0xe8);
    printf("NetMatchmakingRoomJoin %i\n", 0x58);
    printf("NetMatchmakingMember %i\n", 0x68);
    printf("NetMatchmakingRoomJoined %i\n", 0xa0);
    printf("NetMatchmakingMemberJoined %i\n", 0x78);
    printf("NetMatchmakingRoomLeave %i\n", 0x10);
    printf("NetMatchmakingRoomLeft %i\n", 0x18);
    printf("NetMatchmakingRoomSearch %i\n", 0x24);
    printf("NetMatchmakingRoomSearchInfo %i\n", 0x38);
    printf("NetMatchmakingRoomSearchResult %i\n", 0x10);
    printf("NetMatchmakingKickout %i\n", 0x10);
    printf("NetMatchmakingKickedout %i\n", 0x10);
    printf("NetMatchmakingRoomDestroyed %i\n", 0x10);
    printf("NetMatchmakingMemberSetData %i\n", 0x50);
    printf("NetMatchmakingMemberUpdatedData %i\n", 0x50);
    printf("NetMatchmakingPromote %i\n", 0x10);
    printf("NetMatchmakingOwnerChanged %i\n", 0x10);
    printf("NetMatchmakingSetAttrFlags %i\n", 0x10);
    printf("NetMatchmakingUpdatedAttrFlags %i\n", 0x10);
    printf("NetMatchmakingSetRoomFlags %i\n", 0x10);
    printf("NetMatchmakingUpdatedRoomFlags %i\n", 0x10);
    printf("NetMatchmakingHostRank %i\n", 0x10);
    printf("NetMatchmakingSetRoomName %i\n", 0x90);
    printf("NetMatchmakingUpdatedRoomName %i\n", 0x90);
    printf("NetMatchmakingPing %i\n", 4);
    printf("NetMatchmakingClientHello2 %i\n", 8);

    Unk_MmClientHello hello;
    memcpy(hello.field_08, field_08, sizeof(hello.field_08));
    hello.m_type = sub_0c84060(0x12d);
    hello.field_04 = sub_0c84060(0);
    field_24840.sub_09a8640(&hello, sizeof(hello), true);

    Unk_MmServerHello reply;
    field_24840.sub_09a8680(&reply, sizeof(reply), true);
    reply.m_type = sub_0c84060(reply.m_type);
    reply.field_04 = sub_0c84060(reply.field_04);
    reply.field_08 = sub_0c84060(reply.field_08);
    reply.field_0c = sub_0c84060(reply.field_0c);
    if (reply.m_type == 0x12e) {
        field_2483c = reply.field_08;
        uint32_t state[4];
        sub_09ac940(s_helloKey, reply.field_08, state);
        sub_09ace20(state, hello.field_08, 0x24);
        uint32_t sum = state[0] + state[1] + state[2] + state[3];
        Unk_MmClientHello2 hello2;
        hello2.m_type = sub_0c84060(0x146);
        hello2.field_04 = sub_0c84060(sum);
        field_24840.sub_09a8640(&hello2, sizeof(hello2), true);
        field_23834 = 0;
    } else {
        field_24840.sub_09a82f0();
        result = -1;
    }
    return result;
}

// @func 0x0099dc00
// Byte-swaps a received record in place: three words, the shorts at +0x0c / +0x0e /
// +0x18 / +0x1a / +0x1c, then one short every 0x68 bytes from +0xc4, count at +0x1a.
// Used by the update slot (not reconstructed).  UNRESOLVED: record type (0x68 is the
// printed size of 'NetMatchmakingMember').
void sub_099dc00(uint8_t* pMsg)
{
    *(uint32_t*)(pMsg + 0x00) = sub_0c84060(*(uint32_t*)(pMsg + 0x00));
    *(uint32_t*)(pMsg + 0x04) = sub_0c84060(*(uint32_t*)(pMsg + 0x04));
    *(uint32_t*)(pMsg + 0x08) = sub_0c84060(*(uint32_t*)(pMsg + 0x08));
    *(uint16_t*)(pMsg + 0x0c) = sub_0c84050(*(uint16_t*)(pMsg + 0x0c));
    *(uint16_t*)(pMsg + 0x0e) = sub_0c84050(*(uint16_t*)(pMsg + 0x0e));
    *(uint16_t*)(pMsg + 0x18) = sub_0c84050(*(uint16_t*)(pMsg + 0x18));
    *(uint16_t*)(pMsg + 0x1a) = sub_0c84050(*(uint16_t*)(pMsg + 0x1a));
    *(uint16_t*)(pMsg + 0x1c) = sub_0c84050(*(uint16_t*)(pMsg + 0x1c));
    for (int64_t i = 0; i < *(uint16_t*)(pMsg + 0x1a); ++i) {
        uint16_t* p = (uint16_t*)(pMsg + 0xc4 + i * 0x68);
        *p = sub_0c84050(*p);
    }
}

// @func 0x0099dcc0
// Byte-swaps a room search result: four words (count at +0x0c), then per 0x38-byte entry
// from +0x10 one word and three shorts.  Used by the update slot.
void sub_099dcc0(uint8_t* pMsg)
{
    *(uint32_t*)(pMsg + 0x00) = sub_0c84060(*(uint32_t*)(pMsg + 0x00));
    *(uint32_t*)(pMsg + 0x04) = sub_0c84060(*(uint32_t*)(pMsg + 0x04));
    *(uint32_t*)(pMsg + 0x08) = sub_0c84060(*(uint32_t*)(pMsg + 0x08));
    *(uint32_t*)(pMsg + 0x0c) = sub_0c84060(*(uint32_t*)(pMsg + 0x0c));
    for (uint64_t i = 0; i < *(uint32_t*)(pMsg + 0x0c); ++i) {
        uint8_t* pEntry = pMsg + 0x10 + i * 0x38;
        *(uint32_t*)(pEntry + 0x08) = sub_0c84060(*(uint32_t*)(pEntry + 0x08));
        *(uint16_t*)(pEntry + 0x0c) = sub_0c84050(*(uint16_t*)(pEntry + 0x0c));
        *(uint16_t*)(pEntry + 0x0e) = sub_0c84050(*(uint16_t*)(pEntry + 0x0e));
        *(uint16_t*)(pEntry + 0x10) = sub_0c84050(*(uint16_t*)(pEntry + 0x10));
    }
}

// @func 0x0099dd60
int32_t Unk_NdSessionManager::vf_20()
{
    field_24840.sub_09a82f0();
    return 0;
}

// @func 0x0099dd80
uint32_t Unk_NdSessionManager::sub_099dd80(Unk_NetSession* pSession)
{
    return pSession->vf_20() | 0x2328;
}

// @func 0x0099e040
// Byte-swaps a room create record.  The byte at +0x1f goes through the 16-bit swap, which
// leaves 0 (original behaviour, kept).
void sub_099e040(Unk_MmRoomCreate* pMsg)
{
    pMsg->m_type = sub_0c84060(pMsg->m_type);
    pMsg->field_04 = sub_0c84060(pMsg->field_04);
    pMsg->field_08 = sub_0c84060(pMsg->field_08);
    pMsg->field_0c = sub_0c84060(pMsg->field_0c);
    pMsg->field_10 = sub_0c84060(pMsg->field_10);
    pMsg->field_14 = sub_0c84060(pMsg->field_14);
    pMsg->field_18 = sub_0c84050(pMsg->field_18);
    pMsg->field_1a = sub_0c84050(pMsg->field_1a);
    pMsg->field_1c = sub_0c84050(pMsg->field_1c);
    pMsg->field_1f = sub_0c84050(pMsg->field_1f);
    pMsg->field_20 = sub_0c84050(pMsg->field_20);
    pMsg->field_22 = sub_0c84050(pMsg->field_22);
    pMsg->field_24 = sub_0c84050(pMsg->field_24);
}

// @func 0x0099dda0
// Room create for pSession (must be in a slot): names the room '<online id>.<time>' and
// sends the record.  e is not read.
int32_t Unk_NdSessionManager::vf_30(Unk_NetSession* pSession, uint32_t a, bool b, uint16_t c,
                                    bool d, int32_t e, int32_t f)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    Unk_Channel16Msg();
    sub_099f380(pSession);
    Unk_MmRoomCreate msg;
    msg.m_type = 0x12f;
    msg.field_10 = 0;
    msg.field_14 = d ? (pSession->field_f8 | 0x40000000) : pSession->field_f8;
    msg.field_1a = 0;
    msg.field_1c = c;
    float x, y;
    sub_0997050(Unk_GetNdNetInfo(), &y, &x);
    msg.field_20 = (int32_t)x;
    msg.field_22 = (int32_t)y;
    msg.field_27 = 0;
    pSession->field_1a9c = false;
    pSession->field_1a9d = true;
    msg.field_18 = 0;
    if (b)
        msg.field_27 = 4;
    msg.field_27 |= 8;
    msg.field_10 = Unk_LanguageFlags();
    msg.field_1e = f > 0 ? (uint8_t)f : 0xff;
    msg.field_24 = a;
    msg.field_26 = pSession->field_1aa0;
    memcpy(msg.field_a8, pSession->m_meBinData, sizeof(msg.field_a8));
    msg.field_08 = sub_099c580(pSession);
    msg.field_0c = pSession->field_14;
    sprintf(pSession->field_20, "%s.%lld", Unk_GetNdNetInfo()->field_38.data, sub_09a27e0(0));
    strcpy(msg.field_28, pSession->field_20);
    pSession->field_a1 = false;
    pSession->field_a4 = 0;
    pSession->field_208 = a;
    sub_099e040(&msg);
    field_24840.sub_09a8640(&msg, sizeof(msg), true);
    return 0;
}

// @func 0x0099e0f0
// Room search: lower bound max(c - d, 0) and upper bound c + e when c is not negative;
// language flags only when b is set.  g is not read; pSession need not be in a slot.
int32_t Unk_NdSessionManager::vf_38(Unk_NetSession* pSession, uint16_t a, bool b, int32_t c,
                                    int32_t d, int32_t e, bool f, int32_t g, uint8_t h)
{
    pSession->field_210 = 0;
    Unk_MmRoomSearch msg;
    msg.m_type = 0x135;
    msg.field_08 = sub_099c580(pSession);
    msg.field_0c = pSession->field_14;
    msg.field_10 = f ? (pSession->field_f8 | 0x40000000) : pSession->field_f8;
    float x, y;
    sub_0997050(Unk_GetNdNetInfo(), &y, &x);
    msg.field_14 = (int32_t)x;
    msg.field_16 = (int32_t)y;
    msg.field_18 = a;
    msg.field_20 = 0;
    uint32_t language = 0;
    if (b) {
        language = Unk_LanguageFlags();
        msg.field_20 = language;
    }
    msg.field_1c = 0;
    uint16_t lower, upper;
    if (c >= 0) {
        upper = e + c;
        lower = (c - d) >= 0 ? (uint16_t)(c - d) : 0;
        msg.field_1c = lower;
        msg.field_1e = upper;
    } else {
        upper = 0;
        lower = 0;
    }
    msg.field_1a = h;
    int32_t count = Unk_GetNdNetInfo()->field_104;
    msg.field_1b = count > 1 ? 1 : (uint8_t)count;
    msg.m_type = sub_0c84060(msg.m_type);
    msg.field_04 = sub_0c84060(msg.field_04);
    msg.field_08 = sub_0c84060(msg.field_08);
    msg.field_0c = sub_0c84060(msg.field_0c);
    msg.field_10 = sub_0c84060(msg.field_10);
    msg.field_14 = sub_0c84050(msg.field_14);
    msg.field_16 = sub_0c84050(msg.field_16);
    msg.field_18 = sub_0c84050(msg.field_18);
    msg.field_1c = sub_0c84050(lower);
    msg.field_1e = sub_0c84050(upper);
    msg.field_20 = sub_0c84060(language);
    field_24840.sub_09a8640(&msg, sizeof(msg), true);
    pSession->field_b4 = 0;
    pSession->field_b0 = false;
    return 0;
}

// @func 0x0099e340
// Room join `id` with pSession's member data.
int32_t Unk_NdSessionManager::vf_40(Unk_NetSession* pSession, uint64_t id)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    Unk_Channel16Msg();
    sub_099f380(pSession);
    Unk_MmRoomJoin msg;
    msg.m_type = 0x130;
    msg.field_10 = id;
    msg.field_0c = pSession->field_1aa0;
    memcpy(msg.field_18, pSession->m_meBinData, sizeof(msg.field_18));
    int32_t sessionId = sub_099c580(pSession);
    pSession->field_b8 = false;
    pSession->field_bc = 0;
    msg.m_type = sub_0c84060(msg.m_type);
    msg.field_04 = sub_0c84060(msg.field_04);   // not set (original behaviour)
    msg.field_08 = sub_0c84060(sessionId);
    field_24840.sub_09a8640(&msg, sizeof(msg), true);
    return 0;
}

// @func 0x0099e4b0
// Room leave; without a room only field_c8 is set.
int32_t Unk_NdSessionManager::vf_48(Unk_NetSession* pSession)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (!pSession->field_18) {
        pSession->field_c8 = true;
        return 0;
    }
    Unk_Channel16Msg();
    Unk_MmRoomLeave msg;
    msg.field_08 = pSession->field_18;
    pSession->field_c8 = true;
    pSession->field_cc = 0;
    msg.m_type = sub_0c84060(0x133);
    msg.field_04 = sub_0c84060(msg.field_04);   // not set (original behaviour)
    field_24840.sub_09a8640(&msg, sizeof(msg), true);
    pSession->field_18 = 0;
    sub_099f380(pSession);
    return 0;
}

// @func 0x0099e590
// Attribute flags, mask 3: value 3 / 0, or the flag itself when net info slot +0x38 is set.
// -1 when the flag (field_1a9c) does not change.
int32_t Unk_NdSessionManager::vf_50(Unk_NetSession* pSession, bool flag)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (flag ? pSession->field_1a9c : !pSession->field_1a9c)
        return -1;
    pSession->field_1a9c = flag;
    Unk_Channel16Msg();
    if (pSession->field_18) {
        Unk_MmSetAttrFlags msg;
        msg.m_type = 0x13e;
        msg.field_08 = pSession->field_18;
        msg.field_05 = 3;
        uint8_t value = flag;
        if (!Unk_GetNdNetInfo()->vf_38())
            value = flag ? 3 : 0;
        msg.field_04 = value;
        msg.m_type = sub_0c84060(msg.m_type);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}

// @func 0x0099e6a0
// Attribute flag 8 (field_1a9d); -1 when it does not change.
int32_t Unk_NdSessionManager::vf_58(Unk_NetSession* pSession, bool flag)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (flag ? pSession->field_1a9d : !pSession->field_1a9d)
        return -1;
    pSession->field_1a9d = flag;
    Unk_Channel16Msg();
    if (pSession->field_18) {
        Unk_MmSetAttrFlags msg;
        msg.m_type = 0x13e;
        msg.field_08 = pSession->field_18;
        msg.field_05 = 8;
        msg.field_04 = flag << 3;
        msg.m_type = sub_0c84060(msg.m_type);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}

// @func 0x0099e780
// Kick out `member` (0x137).
int32_t Unk_NdSessionManager::vf_60(Unk_NetSession* pSession, uint16_t member, uint8_t a)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (pSession->field_18) {
        Unk_MmRoomArg msg;
        msg.field_08 = pSession->field_18;
        msg.field_06 = a;
        msg.m_type = sub_0c84060(0x137);
        msg.field_04 = sub_0c84050(member);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
        Unk_Channel16Msg();
    }
    return 0;
}

// @func 0x0099e830
// Promote `member` (0x13c).
int32_t Unk_NdSessionManager::vf_68(Unk_NetSession* pSession, uint16_t member)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (pSession->field_18) {
        Unk_MmRoomArg msg;
        msg.field_08 = pSession->field_18;
        msg.m_type = sub_0c84060(0x13c);
        msg.field_04 = sub_0c84050(member);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}

// @func 0x0099e8c0
// Room flags (0x140); without a room they are kept in field_200 unless sub_09a0b70 holds.
int32_t Unk_NdSessionManager::vf_70(Unk_NetSession* pSession, uint32_t flags)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (pSession->field_18) {
        Unk_MmRoomArg msg;
        msg.field_08 = pSession->field_18;
        msg.m_type = sub_0c84060(0x140);
        msg.field_04 = sub_0c84050(flags);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
        return 0;
    }
    if (!sub_09a0b70(pSession)) {
        pSession->field_200 = flags;
        pSession->field_f0 = true;
    }
    return 0;
}

// @func 0x0099e970
int32_t Unk_NdSessionManager::SetMemberData(Unk_NetSession* pSession, const void* pData, uint32_t size)
{
    RECON_ASSERT(size <= sizeof(pSession->m_meBinData), "size <= sizeof(pSession->m_meBinData)", s_file,
                 "SetMemberData", 0x5ac);
    pSession->field_1aa0 = size;
    memcpy(pSession->m_meBinData, pData, size);
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (pSession->field_18) {
        Unk_MmMemberSetData msg;
        msg.field_08 = pSession->field_18;
        msg.field_04 = size;
        memcpy(msg.field_10, pData, size);
        msg.m_type = sub_0c84060(0x13a);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}

// @func 0x0099ea80
// Attribute flag 4, sent whenever the session has a room.
int32_t Unk_NdSessionManager::vf_80(Unk_NetSession* pSession, bool flag)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    Unk_Channel16Msg();
    if (pSession->field_18) {
        Unk_MmSetAttrFlags msg;
        msg.m_type = 0x13e;
        msg.field_08 = pSession->field_18;
        msg.field_05 = 4;
        msg.field_04 = flag << 2;
        msg.m_type = sub_0c84060(msg.m_type);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}

// @func 0x0099eb40
// Host rank list (0x142, 0x10 + 2 * count bytes, on the stack); without a room only
// field_e0 is set.
int32_t Unk_NdSessionManager::vf_88(Unk_NetSession* pSession, const uint16_t* pRanks, int32_t count)
{
    if (!Unk_HasSlot(this, pSession))
        return -1;
    if (!pSession->field_18) {
        pSession->field_e0 = true;
        return 0;
    }
    int64_t n = count;
    // INFERRED: 16-byte aligned stack buffer (alloca of size + 0x10, rounded up).
    Unk_MmHostRank* pMsg =
        (Unk_MmHostRank*)(((uintptr_t)__builtin_alloca(n * 2 + 0x20) + 0xf) & ~(uintptr_t)0xf);
    pMsg->m_type = 0x142;
    pMsg->field_08 = pSession->field_18;
    pMsg->field_04 = (uint16_t)n;
    memcpy(pMsg->field_10, pRanks, n * 2);
    if ((uint16_t)n != 0) {
        for (int64_t i = 0; i < pMsg->field_04; ++i)
            pMsg->field_10[i] = sub_0c84050(pMsg->field_10[i]);
    }
    pMsg->m_type = sub_0c84060(pMsg->m_type);
    pMsg->field_04 = sub_0c84050(pMsg->field_04);
    field_24840.sub_09a8640(pMsg, n * 2 + 0x10, true);
    return 0;
}

// @func 0x0099ec60
// New room name '<online id>.<time>', sent when the session has a room.
int32_t Unk_NdSessionManager::vf_90(Unk_NetSession* pSession)
{
    pSession->field_e8 = true;
    if (pSession->field_18) {
        sprintf(pSession->field_20, "%s.%lld", Unk_GetNdNetInfo()->field_38.data, sub_09a27e0(0));
        if (pSession->field_18) {
            Unk_MmSetRoomName msg;
            msg.m_type = 0x143;
            msg.field_08 = pSession->field_18;
            strcpy(msg.field_10, pSession->field_20);
            msg.m_type = sub_0c84060(msg.m_type);
            field_24840.sub_09a8640(&msg, sizeof(msg), true);
        }
    }
    return 0;
}

// @func 0x0099ed20
// Sends the current room name.
int32_t Unk_NdSessionManager::vf_98(Unk_NetSession* pSession)
{
    // The session id is read before the flag is stored (0x99ed2c).
    const uint64_t id = pSession->field_18;
    pSession->field_e8 = true;
    if (id) {
        Unk_MmSetRoomName msg;
        msg.m_type = 0x143;
        msg.field_08 = id;
        strcpy(msg.field_10, pSession->field_20);
        msg.m_type = sub_0c84060(msg.m_type);
        field_24840.sub_09a8640(&msg, sizeof(msg), true);
    }
    return 0;
}
