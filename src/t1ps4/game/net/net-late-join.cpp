// t1ps4/src/game/net/net-late-join.cpp (TU 399, 0x38b540..0x38c8da, 18 functions).
// Reconstruction by o55-gnet-1.  Path, g_159a0f0, kLateJoinMax, IsMeLateJoining,
// GetLateJoinSlotIndex, LateJoin_Start_Host and Callback_LateJoin_Host from the assert
// strings; g_matchSession (g_151dc30) from 'g_matchSession.IsHost()'.
//
// Twelve late-join slots: a status per slot (g_159a0f0, kLateJoinMax = 7) and the
// member id of the joiner (g_159a0c0).  On the host, status 1 = connecting, 2 = connected
// (waiting for the game state sync).  On a client, slot 0 is its own late-join state
// (4: waiting for the connection, 5: joining the session, 6: joined).
//
// The paired sub_0c84ff0(0x16, 1) / sub_0c84ff0(0x16, 0) calls are written Unk_NetMsgMark
// as in net-interactable-manager.cpp (a compiled-out message on channel 0x16, INFERRED).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"    // sub_0a750c0, sub_0a75110
#include "unk/msg.h"        // sub_0c84ff0, MsgSetThreadChannel, sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/startup.h"    // g_156a480, g_1524a70
#include "unk/bound-frame.h" // Locator (needed by unk/game-ai.h)
#include "unk/game-ai.h"    // sub_0418770
#include "unk/game-net.h"

#define NET_LATE_JOIN_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-late-join.cpp"

static const I32 kLateJoinMax   = 7;    // [V 0x38b72e] [N assert text]
static const U32 kNumLateJoins  = 12;   // [V] loop bound 0x30 bytes

// g_159a0f0 [N assert text]; placeholder name kept so tools map it to 0x159a0f0.
static I32 g_159a0f0[kNumLateJoins];   // static: direct rip access [V 0x38b542]
static U32 g_159a0c0[kNumLateJoins];          // 0x159a0c0 member id of each slot [V]

static inline void Unk_NetMsgMark()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// Tells a connection that the late join is refused (message 0x103 with the session id).
static inline void Unk_LateJoinSendSessionId(U32 connIndex)
{
    U64 sessionId = g_151dc30.field_18;
    sub_03d8760(connIndex, 0x103, &sessionId, 8);
}

// @func 0x0038b540
// Slot of member id is in use.
bool sub_038b540(U32 memberId)
{
    for (U32 i = 0; i < kNumLateJoins; i++) {
        if (g_159a0c0[i] == memberId)
            return g_159a0f0[i] != 0;
    }
    return false;
}

// @func 0x0038b600
// all: every slot is in use; otherwise: any slot is in use.
bool sub_038b600(bool all)
{
    if (all) {
        I32 n = 0;
        for (U32 i = 0; i < kNumLateJoins; i++)
            n += g_159a0f0[i] != 0;
        return n == (I32)kNumLateJoins;
    }
    I32 any = 0;
    for (U32 i = 0; i < kNumLateJoins; i++)
        any |= g_159a0f0[i];
    return any != 0;
}

// @func 0x0038b710
bool IsMeLateJoining()
{
    if (sub_0418770(g_15dee08))
        return false;
    RECON_ASSERT(g_159a0f0[0] < kLateJoinMax, "g_lateJoinStatus[0] < kLateJoinMax",
                 NET_LATE_JOIN_FILE, "IsMeLateJoining", 0x5c);
    return g_159a0f0[0] > 3;
}

// @func 0x0038b780
// Cancels every late join: connecting / connected joiners get message 0x103; then, when
// sub_0418430, every tracker with +0x510 set and slot 0x20(false) true gets it too.
void sub_038b780()
{
    Unk_NetMsgMark();
    for (U32 i = 0; i < kNumLateJoins; i++) {
        if (g_159a0f0[i] == 1 || g_159a0f0[i] == 2) {
            if (Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, g_159a0c0[i]))
                Unk_LateJoinSendSessionId(t->field_4d0);
        }
        g_159a0f0[i] = 0;
    }
    if (sub_0418430(g_15dee08)) {
        for (U32 i = 0; i < 8; i++) {
            Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
            if (t && t->field_510 && t->vf_20(false)) {
                Unk_NetMsgMark();
                Unk_LateJoinSendSessionId(t->field_4d0);
            }
        }
    }
}

// @func 0x0038b8f0
I32 GetLateJoinSlotIndex()
{
    for (U32 i = 0; i < kNumLateJoins; i++) {
        if (g_159a0f0[i] == 0)
            return (I32)i;
    }
    RECON_ASSERT(false && "Too many people Late Joining at once!", "false && \"Too many people Late Joining at once!\"",
                 NET_LATE_JOIN_FILE, "GetLateJoinSlotIndex", 0x92);
    return -1;
}

// @func 0x0038b9f0
void LateJoin_Start_Host(U32 a)
{
    RECON_ASSERT(sub_09a0b70(&g_151dc30), "g_matchSession.IsHost()", NET_LATE_JOIN_FILE,
                 "LateJoin_Start_Host", 0xa4);
    sub_037c3b0(a, 0x11b, g_151dc30.sub_09a0120(), g_151dc30.field_18, 1);
}

// @func 0x0038ba70
// A member asks to join late: take a free slot and add the player as connecting, or
// refuse with message 0x103 when all slots are in use.
void sub_038ba70(void* pMember)
{
    const I32 slot = GetLateJoinSlotIndex();
    if (slot == -1) {
        Unk_LateJoinSendSessionId(*(U32*)((U8*)pMember + 0xf0));   // member +0xf0 [V 0x38bbf4]
        return;
    }
    Unk_NetPlayerTracker* t = AddOrUpdateNetPlayer(g_15d5d40, &g_151dc30, pMember, 0, false);
    t->field_214 = -1;
    g_159a0c0[slot] = t->vf_00();
    t->field_50e = 0;
    t->field_510 = 1;
    t->field_512 = 1;
    t->field_511 = 0;
    g_159a0f0[slot] = 1;
}

// @func 0x0038bc10
void sub_038bc10()
{
    g_159a0f0[0] = 4;
    Unk_NetMsgMark();
    sub_03afcc0(0x29, "NET_SM_CLIENT_LATE_JOIN");
}

// @func 0x0038bc50
// Host update of the late-join slots.
void Callback_LateJoin_Host()
{
    sub_038d1e0(*(void**)(g_15dee08 + 0x160));
    for (U32 i = 0; i < kNumLateJoins; i++) {
        RECON_ASSERT(g_159a0f0[i] < kLateJoinMax, "g_lateJoinStatus[i] < kLateJoinMax",
                     NET_LATE_JOIN_FILE, "Callback_LateJoin_Host", 0xd2);
        if (g_159a0f0[i] == 2) {
            Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, g_159a0c0[i]);
            if (t == NULL || t->vf_00() == 0 || t->field_504) {
                Unk_NetMsgMark();
                g_159a0f0[i] = 0;
            } else if (t->field_50d && !g_151f734[0xaf] && sub_03fdd90(g_15d5d40)) {
                SyncGameState(g_15d5d40, g_159a0c0[i]);
                sub_03d7b30(g_159a0c0[i]);
                t->field_270 = 0;
                g_159a0f0[i] = 0;
            }
        } else if (g_159a0f0[i] == 1) {
            Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, g_159a0c0[i]);
            if (t == NULL || t->vf_00() == 0 || t->field_504) {
                g_159a0f0[i] = 0;
            } else if (t->field_50e && t->field_239 && sub_03fdea0(g_15d5d40)) {
                sub_0c84610(2);   // MsgSetThreadChannel [curated]
                sub_0c84640("Connections done\n");
                AssignTeamToNewMember(g_15d5d40, g_159a0c0[i]);
                AddPlayer(g_15c3b60 + 0x68, t);
                if (Unk_NpConnIface* pConn = g_1524840->vf_48(t->field_4d0))
                    pConn->vf_60()->sub_09a3b90(false);
                t->field_510 = 1;
                t->field_511 = 0;
                t->field_512 = 1;
                sub_0841af0(g_15ffd10, 0x11e6a59e, sub_03f4080(g_15d5d40, g_159a0c0[i]));
                sub_03d77c0(g_159a0c0[i]);
                sub_03d80b0();
                sub_03d8360();
                sub_03d8690(g_159a0c0[i]);
                sub_03d8760(t->field_4d0, 0x11f, NULL, 0);
                g_159a0f0[i] = 2;
            } else if (sub_03fdf10(g_15d5d40)) {
                Unk_LateJoinSendSessionId(t->field_4d0);
                g_159a0f0[i] = 0;
            }
        }
    }
}

// @func 0x0038bf50
// Pushes value into a 5-entry history; no callers.  Original bug kept: the forward copy
// fills entries 1..4 with the old entry 0 instead of shifting them.
void sub_038bf50(U32 value)
{
    for (U32 i = 1; i < 5; i++)
        g_151dbe0[i] = g_151dbe0[i - 1];
    g_151dbe0[0] = value;
}

// @func 0x0038bf70
// true when g_15dee08+0x30 is set or value occurs fewer than 4 times in the history.
// No callers.
bool sub_038bf70(U32 value)
{
    if (g_15dee08[0x30])
        return true;
    U32 n = 0;
    for (U32 i = 0; i < 5; i++)
        n += g_151dbe0[i] == value;
    return n < 4;
}

static void sub_038c280(const I32* pEvent);

// @func 0x0038bfd0
// Client late-join callback (event 6): state 4 waits for the connection (slot +0x30 of
// g_1524840), state 5 for the session join; failures go back to NET_SM_CHOOSE_HOST_JOIN.
void sub_038bfd0(const I32* pEvent)
{
    if (*pEvent != 6)
        return;
    if (g_159a0f0[0] == 5) {
        const I32 state = g_151dc30.sub_09a0c20();
        if (state == 2) {
            g_159a0f0[0] = 0;
            g_1524840->vf_38(Unk_MatchSession1af0());
            sub_037adf0(&g_151c030);
            Unk_MatchSession1af0() = 0;
            sub_030fcc0(g_158d680, false);
        } else {
            if (state != 3 || g_151dc30.sub_099ff80() == NULL)
                return;
            if (sub_0310600(g_158d680, 0xbdd724))
                sub_030e8b0(g_158d680, 0xe35f0f1a, 0, 0);
            sub_0405460(g_15dd368);
            Unk_NetInfo4cc() = 4;
            sub_0310550(g_158d680);
            sub_03eaf10(g_15d38c0);
            sub_0435960(0);
            sub_0435960(1);
            sub_0a750c0(&g_159a120, 0.3f);
            g_159a124 = 0;
            sub_030f5f0(g_158d680, 0x69deab50, sub_038c280, NULL);
            sub_03d0990(g_15c3b60, 4);
            return;
        }
    } else {
        if (g_159a0f0[0] != 4)
            return;
        typedef I32 (*Fn30)(Unk_1524840*, I32);
        const I32 conn = Unk_NetVSlot<Fn30>(g_1524840, 0x30)(g_1524840, Unk_MatchSession1af0());
        if (conn == -1 || conn == 0) {
            g_1524840->vf_38(Unk_MatchSession1af0());
            Unk_MatchSession1af0() = 0;
            if (!sub_09a0b70(&g_151c030))
                sub_037c880(0);
        } else {
            if (conn != 2)
                return;
            sub_037c880(1);
            typedef I32 (*Fn40)(void*, Unk_NetSession*, U64);
            if (Unk_NetVSlot<Fn40>(g_16f12d8, 0x40)(g_16f12d8, &g_151dc30, Unk_NetInfo160()) >= 0) {
                g_159a0f0[0] = 5;
                return;
            }
            sub_037adf0(&g_151c030);
            g_1524840->vf_38(Unk_MatchSession1af0());
            Unk_MatchSession1af0() = 0;
            Unk_NetMsgMark();
        }
        sub_030fcc0(g_158d680, false);
        g_159a0f0[0] = 0;
    }
    Unk_NetMsgMark();
    sub_03afcc0(0x13, "NET_SM_CHOOSE_HOST_JOIN");
}

// @func 0x0038c280
// Menu callback installed by sub_038bfd0 (event 6): leaves on a kick message, a leaving
// host or g_15c2e40; enters the custom late-join screen when the match session's +0x1af4
// is set; gives up after 31 periods of 0.3 s.
static void sub_038c280(const I32* pEvent)
{
    if (*pEvent != 6)
        return;
    if (sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0()) {
        sub_030e8b0(g_158d680, 0xb808d03c, 0, 0);
        return;
    }
    U32 index;
    if (sub_0996470(0x103, &index, false) == 0) {
        U32 size = 8;
        U64 sessionId;
        int32_t tag;
        if (sub_0996500(index, &tag, &sessionId, &size) == 0 && sessionId == Unk_NetInfo160()) {
            g_151dc30.sub_099f420();
            sub_030fcc0(g_158d680, false);
            sub_030e8b0(g_158d680, 0xb808d03c, 0, 0);
        }
    }
    if (sub_03f4a70(g_15d5d40) && sub_03f4a70(g_15d5d40)->field_504) {
        g_151dc30.sub_099f420();
        if (!sub_0418450(g_15dee08))
            g_151c030.sub_099f420();
        sub_030e8b0(g_158d680, 0xb808d03c, 0, 0);
    }
    if (g_15c2e40) {
        g_15c2e40 = 0;
        g_151dc30.sub_099f420();
        if (!sub_0418450(g_15dee08))
            g_151c030.sub_099f420();
        sub_030e8b0(g_158d680, 0xb808d03c, 0, 0);
    }
    if (Unk_MatchSession1af4()) {
        sub_038c660();
        Unk_MatchSession1af4() = 0;
        Unk_NetInfo4cc() = 4;
        sub_03f1eb0(g_15d5d40, 1, 1, 0, 0, 0);
        I32 stamp = g_156a480->field_130 + 0x2328;
        sub_0418580(g_15dee08, &stamp);
        StringId32 id;
        if (sub_0395590(g_159b218) && sub_0418450(g_15dee08))
            id = 0x69e10dad;
        else
            id = 0x510aaee9;
        sub_030e8b0(g_158d680, id, 0, 0);
        Unk_NetMsgMark();
        sub_03afcc0(0x33, "NET_SM_CLIENT_CUSTOM_LATE_JOIN_SCREEN");
        return;
    }
    U32 n;
    if (sub_0a75110(&g_159a120)) {
        sub_0a750c0(&g_159a120, 0.3f);
        n = ++g_159a124;
    } else {
        n = g_159a124;
    }
    if (n < 0x1f || g_151f734[0xb0])
        return;
    sub_03c17d0(g_151dc30.field_c8 ? g_151dc30.field_18 : 0);
    sub_03ec480(g_15d5d40);
    g_151dc30.sub_099f420();
    const bool b = sub_0418450(g_15dee08);
    Unk_NetMsgMark();
    if (b) {
        sub_03afcc0(0x14, "NET_SM_START_MATCHMAKING");
    } else {
        sub_03afcc0(0x28, "NET_SM_LEAVE_GAME");
        g_151c030.sub_099f420();
    }
    sub_03095f0(g_158d680);
}

// @func 0x0038c5d0
void sub_038c5d0()
{
    if (sub_0310600(g_158d680, 0xbdd724))
        sub_030e8b0(g_158d680, 0xe35f0f1a, 0, 0);
    g_159a0f0[0] = 5;
    sub_0405460(g_15dd368);
    sub_03eaf10(g_15d38c0);
    sub_0435960(0);
    sub_0435960(1);
    sub_0a750c0(&g_159a120, 0.3f);
    g_159a124 = 0;
}

// @func 0x0038c660
// Late join done: in mode 2 copies the local tracker's +0x214 to +0x300 of
// sub_03a6f50(g_15c1f80); status 6.
void sub_038c660()
{
    if (Unk_NetInfo4a8() == 2 && GetMeNetPlayerTracker(g_15d5d40, 0)) {
        void* p = g_15c1f80;
        const I32 v = GetMeNetPlayerTracker(g_15d5d40, 0)->field_214;
        *(I32*)((U8*)sub_03a6f50(p) + 0x300) = v;   // [V 0x38c6b0]
    }
    g_159a0f0[0] = 6;
    Unk_NetMsgMark();
    sub_03d0990(g_15c3b60, 4);
}

// @func 0x0038c6f0
void sub_038c6f0()
{
    if (sub_0a75110(&g_159a120))
        sub_0a750c0(&g_159a120, 0.3f);
}

// @func 0x0038c720
// Custom late-join screens 0x33..0x35 of the net state machine; false in other states.
bool sub_038c720()
{
    switch (sub_03afd20()) {
    case 0x33:
        Unk_NetInfo4cc() = 4;
        Unk_MatchSession1af4() = 0;
        sub_0371600(g_15965c0);
        if (!sub_0794e60(*(void**)((U8*)&g_1524a70 + 0x40), 1) ||   // [V 0x38c77e]
            !sub_0373200(g_15965c0))
            return true;
        sub_0372ff0(g_15965c0, 1);
        sub_03f1eb0(g_15d5d40, 1, 0, 2, 0, 0);
        sub_0370eb0(g_15965c0);
        break;
    case 0x34:
        if (!sub_0794e60(*(void**)((U8*)&g_1524a70 + 0x40), 1))
            return true;
        break;
    case 0x35: {
        if (!sub_0794e60(*(void**)((U8*)&g_1524a70 + 0x40), 1))
            return true;
        sub_03095f0(g_158d680);
        StringId32 id;
        // The id passed is the (second) result of sub_0418450 itself, 0 or 1 [V 0x38c840].
        if (sub_0395590(g_159b218) && sub_0418450(g_15dee08))
            id = sub_0418450(g_15dee08);
        else
            id = 0x510aaee9;
        sub_030e8b0(g_158d680, id, 0, 0);
        void* p = sub_03b59b0();
        Unk_NetInfo4cc() = 3;
        sub_037da00(p, false);
        return true;
    }
    default:
        return false;
    }
    Unk_NetMsgMark();
    sub_03afcc0(0x35, "NET_SM_CLIENT_CUSTOM_LATE_JOIN_SCREEN_3");
    return true;
}

// @func 0x0038c8d0
void sub_038c8d0(const I32* pEvent)
{
    if (*pEvent == 6)
        sub_038c720();
}
