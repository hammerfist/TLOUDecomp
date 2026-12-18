// t1ps4/src/game/net/net-event/net-event-player.cpp (TU 455, 0x433a30..0x439995, 150 functions).
// Reconstruction by ov-net-1.  Path from the assert strings ('pTracker->IsMe()',
// 'm_spawnerId != INVALID_STRING_ID', 'm_roomId == g_matchSession.GetRoomId()', ...).
//
// Player net events: 18 event classes (vtables 0x14b43b0 .. 0x14b4988, declared in
// unk/net-event.h), each with a constructor called by CreateNetEventByType (TU 418), read
// (+0x10), write (+0x18) and execute (+0x20) slots, empty destructors at the end of the TU, and
// one or more senders.  Senders allocate the event in allocator context 0x14 (as
// net-event-connection.cpp), run it locally on the host (sub_03f3780) or send it to the host
// / a member, and drop their reference.  Class and most function names are UNRESOLVED; the
// assert function names 'Fill', 'HostFill' and 'Execute' are recorded as member names.
//
// The paired sub_0c84ff0(0x16, k) / sub_0c84ff0(0x16, 0) calls are written Unk_NetMsgMark as in
// net-late-join.cpp (a compiled-out message on channel 0x16, INFERRED); most are guarded by the
// option byte g_151f734 +0x1d.
//
// Senders named by their assert function strings: SendNetEventIncrementScore (two overloads,
// 0x4383d0 player / 0x438520 team, kept as sub_ names to avoid a duplicate short name) and
// SendNetEventSetPlayerExposed (0x438780).  Several setters (0x438020, 0x438110, 0x438390,
// 0x4383c0, 0x438770, 0x438a20, 0x4393d0, 0x439640) have no callers in the image: their
// callers inline them; they are written as members and called from the senders.
// Original bugs kept: 0x4373d0 reads +0xd0 of a possibly NULL process; 0x438a20 / 0x438ab0
// do not NULL-check the snapshot after the type-bit test.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/msg.h"             // sub_0c84ff0
#include "unk/startup.h"         // g_156a480, PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/corelib-memory.h"  // sub_0c7cfe0, sub_0c7e290, operator new (size, context, align)
#include "unk/bound-frame.h"
#include "unk/game-ai.h"         // sub_0418770
#include "unk/game-object.h"     // Character
#include "unk/state-script.h"    // g_1642b90, sub_0777390
#include "unk/game-trophy.h"     // g_15686f0
#include "unk/game-player.h"     // PlayerBase, sub_046ef40
#include "unk/script.h"          // LookupPointerOrDefault, sub_0bc4820
#include "unk/level.h"           // sub_07a05b0, g_1524a70
#include "unk/game-net.h"
#include "unk/net-event.h"

#define NET_EVENT_PLAYER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event/net-event-player.cpp"

inline void* operator new(size_t, void* p) { return p; }   // placement new (no <new> here)

enum { kAllocNet = 0x14 };   // allocator context of every event [V]

static inline void Unk_NetMsgMark(I32 kind)
{
    sub_0c84ff0(0x16, kind);
    sub_0c84ff0(0x16, 0);
}

// Option byte +0x1d of g_151f734 enables the channel-0x16 marks [V].
static inline bool Unk_NetMsgOn() { return g_151f734[0x1d] != 0; }

// Drop one reference of an event; the last one frees it (same sequence as
// net-event-connection.cpp: sub_0c7cfe0("", 0, ""), context 0x14, deleting destructor).
static inline void Unk_NetEventRelease(Unk_NetEventPlBase* ev)
{
    if (--ev->m_refCount == 0) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext ctx = { kAllocNet };
        sub_0c7e290(&ctx);
        delete ev;
    }
}

// Push the net allocator context, as an inlined helper (0x436630, 0x436e50).
static inline void Unk_NetEventPush()
{
    Unk_AllocContext ctx = { kAllocNet };
    PushAllocator(&ctx, "", 0, "");
}

// Tracker members not declared in Unk_NetPlayerTracker (unk/game-net.h); offsets [V] at the
// use sites, roles UNRESOLVED.
template <class T> static inline T& Unk_TrkF(Unk_NetPlayerTracker* t, U32 off)
{
    return *(T*)((U8*)t + off);
}

// Room id of a session: field_18 while field_c8 is set [V 0x434fbc] ('g_matchSession.GetRoomId()').
static inline U64 Unk_SessionRoomId(const Unk_NetSession& s) { return s.field_c8 ? s.field_18 : 0; }

// ===========================================================================
// Type 0x1d
// ===========================================================================

// @func 0x00433a30
Unk_NetEventPl1d::Unk_NetEventPl1d()
    : Unk_NetEventPlBase(0x1d, 0, true, false)
{
    field_14 = 0;
    field_18 = false;
    sub_0a7b8e0((BoundFrame*)m_frame);
    field_98 = 0;
    field_9c = 0;
    m_spawnerId = 0;
    field_a8 = -1;
    for (I32 i = 0; i < 11; i++)
        field_80[i] = -1;
    for (I32 i = 0; i < 11; i++)
        field_8b[i] = 0;
}

// @func 0x00433ae0
void Unk_NetEventPl1d::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0bff920(&field_18);
    if (field_18)
        sub_037cf60(bs, (BoundFrame*)m_frame);
    for (I32 i = 0; i < 11; i++) {
        bs->sub_0bff960(&field_80[i]);
        bs->sub_0bff940(&field_8b[i]);
    }
    bs->sub_0bffb70((uint32_t*)&field_98);
    bs->sub_0bff940(&field_9c);
    bs->sub_0c00d50(&m_spawnerId);
    bs->sub_0bff9e0(&field_a4);
    bs->sub_0bff9e0(&field_a8);
}

// @func 0x00433cc0
void Unk_NetEventPl1d::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfe6b0(field_18);
    if (field_18)
        sub_037cdc0(bs, (BoundFrame*)m_frame);
    for (I32 i = 0; i < 11; i++) {
        bs->sub_0bfe810(field_80[i]);
        bs->sub_0bfe770(field_8b[i]);
    }
    bs->sub_0bff910(&field_98);
    bs->sub_0bfe770(field_9c);
    bs->sub_0c00d40(m_spawnerId);
    bs->sub_0bfedb0(field_a4);
    bs->sub_0bfedb0(field_a8);
}

// @func 0x00433ea0
// Execute: on the host (sub_0418770) HostFill first and forward to the others; then apply the
// 11 slots, the buffs and respawn the player at m_spawnerId.
void Unk_NetEventPl1d::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (Unk_NetMsgOn())
        Unk_NetMsgMark(1);
    if (!t)
        return;
    if (sub_0418770(g_15dee08)) {
        if (!HostFill(t))
            return;
        sub_03f6e70(g_15d5d40, this);
    }
    for (I32 i = 0; i < 11; i++)
        sub_0382380(t, i, field_80[i], field_8b[i]);
    UpdateAppliedBuffs(t);
    if (!t->field_510 && t->vf_18())
        IsMeLateJoining();
    Unk_TrkF<U8>(t, 0x61) = 0;
    NetRespawn(t, m_spawnerId, field_18, (BoundFrame*)m_frame);
    Unk_TrkF<I32>(t, 0x274) = field_98;
    if (t->field_270 > field_98)
        t->field_270 = field_98 - 300;
    Unk_TrkF<U8>(t, 0x2fc) = field_9c;
    Unk_TrkF<U8>(t, 0x60) = 0;
    Unk_TrkF<U8>(t, 0x648) = 1;
    Unk_TrkF<U32>(t, 0x64c) = m_spawnerId;
    SetRespawnPool(g_15d5d40, t->field_214, field_a4);
}

// @func 0x00434100
// Host side: pick the spawner and the respawn pool; with an empty pool, a respawn time from
// the manager's timer (frames / 300 seconds).
bool Unk_NetEventPl1d::HostFill(Unk_NetPlayerTracker* t)
{
    U32 pool = GetRespawnPool(g_15d5d40, Unk_NetVSlot<U32 (*)(Unk_NetPlayerTracker*)>(t, 0x30)(t));
    bool ok = false;
    if (pool != 0) {
        field_98 = g_156a480->field_250;
        field_9c = Unk_TrkF<U8>(t, 0x2fc);
        sub_03fec50(&field_9c);
        m_spawnerId = GetRespawnPointId(g_15d5d40, t, *(I32*)(g_15d5d40 + 0x578c) % 2 == 1);
        I32 n = (I32)pool - 1;
        if (n < 0)
            n = 0;
        field_a4 = n;
        RECON_ASSERT(m_spawnerId != 0, "m_spawnerId != INVALID_STRING_ID", NET_EVENT_PLAYER_FILE,
                     "HostFill", 0xcf);
        ok = true;
        if (field_a4 == 0) {
            U8* p = (U8*)sub_03ee260(g_15d5d40);
            I32 elapsed;
            sub_03edb40(&elapsed, g_15d5d40);
            I32 limit = sub_03eddd0(g_15d5d40);
            if (p) {
                I32 delay = *(I32*)(p + 0x18);
                if (delay > 0) {
                    I32 secs = (I32)((float)elapsed / 300.0f);
                    if (limit - secs > delay)
                        field_a8 = delay + secs;
                }
            }
        }
    }
    return ok;
}

// @func 0x00434260
// Local player: member id, optional frame, and the 11 slots from the booster manager.
void Unk_NetEventPl1d::Fill(Unk_NetPlayerTracker* t, const BoundFrame* pFrame)
{
    RECON_ASSERT(t->vf_18(), "pTracker->IsMe()", NET_EVENT_PLAYER_FILE, "Fill", 0xa3);
    field_14 = t->vf_00();
    field_18 = pFrame != NULL;
    alignas(16) U8 tmp[0x60];
    if (pFrame)
        new (tmp) BoundFrame(*pFrame);
    else
        sub_0a7b8e0((BoundFrame*)tmp);
    *(BoundFrame*)m_frame = *(BoundFrame*)tmp;
    for (I32 i = 0; i < 11; i++) {
        I32 id = sub_04037d0(g_15dd368, Unk_TrkF<U32>(t, 0x1e4), i, -1);
        I32 level;
        if (sub_04037a0(g_15dd368, id) &&
            (level = sub_0403180(g_15dd368, Unk_TrkF<U32>(t, 0x1e4), i, -1)) >= 0) {
            field_80[i] = (int8_t)id;
            field_8b[i] = (U8)level;
        } else {
            field_80[i] = -1;
            field_8b[i] = 0;
        }
    }
}

// @func 0x004343a0
// Send type 0x1d for the local player t (no-op with option byte +0xd5).
void sub_04343a0(Unk_NetPlayerTracker* t, const BoundFrame* pFrame)
{
    if (!t || g_151f734[0xd5])
        return;
    if (Unk_NetMsgOn())
        Unk_NetMsgMark(1);
    Unk_AllocContext ctxPush = { kAllocNet };
    PushAllocator(&ctxPush, "", 0, "");
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl1d* ev = new (&ctxNew, 16) Unk_NetEventPl1d;
    ev->Fill(t, pFrame);
    if (sub_03f3780(g_15d5d40))
        ev->vf_20(NULL);
    else
        sub_03f7660(g_15d5d40, ev);
    Unk_NetEventRelease(ev);
    if (Unk_NetMsgOn())
        Unk_NetMsgMark(1);
    PopAllocator();
}

// ===========================================================================
// Type 0x1e
// ===========================================================================

// @func 0x00434570 sym=_ZN16Unk_NetEventPl1eC2Ev
Unk_NetEventPl1e::Unk_NetEventPl1e()
    : Unk_NetEventPlBase(0x1e, 0, true, true)
{
    field_1c = 0;
}

// @func 0x004345a0 sym=_ZN16Unk_NetEventPl1eC2EjbPKi
Unk_NetEventPl1e::Unk_NetEventPl1e(U32 memberId, bool b, const I32* p)
    : Unk_NetEventPlBase(0x1e, 0, true, true)
{
    field_14 = memberId;
    field_18 = b;
    field_1c = *p;
}

// @func 0x004345e0
void Unk_NetEventPl1e::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0bff920(&field_18);
    bs->sub_0bffb70((uint32_t*)&field_1c);
}

// @func 0x00434620
void Unk_NetEventPl1e::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfe6b0(field_18);
    bs->sub_0bff910(&field_1c);
}

// @func 0x00434660
// Execute on the local player: kill the player process; with field_18 respawn through type
// 0x1d, otherwise spawn process 0x3c2dae8f with the delay and keep its handle (+0x50).
void Unk_NetEventPl1e::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (Unk_NetMsgOn())
        Unk_NetMsgMark(6);
    if (!t || !t->vf_18())
        return;
    Unk_TrkF<I32>(t, 0x280) = g_156a480->field_250;
    Unk_NetMsgMark(6);
    sub_0a7f5c0(t->field_08, t->field_10);
    if (sub_03fc910(g_15d5d40, t->field_214)) {
        Unk_NetMsgMark(6);
        if (field_18) {
            sub_04343a0(t, NULL);
            return;
        }
        if (!sub_03851d0(t, 1))
            sub_0384f00(t, sub_03f97d0(g_15d5d40, (U8*)t + 0x20));
        Unk_SpawnInfo_14ed1f0 info(0x3c2dae8f);
        *(float*)&info.field_38 = (float)field_1c / 300.0f;
        info.field_3c = t->vf_00();
        Process* p = sub_0a80bb0(&info, NULL);
        Unk_TrkF<Unk_ProcessHandle>(t, 0x50) = Unk_NetHandleOf(p);
        return;
    }
    if (sub_03851d0(t, 1))
        return;
    sub_0384f00(t, sub_03f97d0(g_15d5d40, (U8*)t + 0x20));
}

// @func 0x00434850
// Send type 0x1e about t: run locally for the local player, else send to its member.
void sub_0434850(Unk_NetPlayerTracker* t, bool b, const I32* p)
{
    if (!t)
        return;
    if (Unk_NetMsgOn())
        Unk_NetMsgMark(2);
    Unk_AllocContext ctxPush = { kAllocNet };
    PushAllocator(&ctxPush, "", 0, "");
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl1e* ev = new (&ctxNew, 8) Unk_NetEventPl1e(t->vf_00(), b, p);
    if (t->vf_18())
        ev->vf_20(NULL);
    else
        sub_03f72e0(g_15d5d40, ev, t->vf_00());
    Unk_NetEventRelease(ev);
    PopAllocator();
}

// ===========================================================================
// Type 0x2c
// ===========================================================================

// @func 0x00434990
Unk_NetEventPl2c::Unk_NetEventPl2c()
    : Unk_NetEventPlBase(0x2c, 0, false, false)
{
}

// @func 0x004349c0
void Unk_NetEventPl2c::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    for (I32 i = 0; i < 11; i++) {
        bs->sub_0bff960(&field_18[i]);
        bs->sub_0bff960(&field_23[i]);
    }
    bs->sub_0bff9c0(&field_30);
    bs->sub_0bff9c0(&field_34);
    bs->sub_0bff9c0(&field_38);
    bs->sub_0bff9c0(&field_3c);
    bs->sub_0bff940(&field_40);
    bs->sub_0bffad0(field_44, 0x100);
    bs->sub_0bffa00(&field_64);
    bs->sub_0bffad0((U8*)&m_roomId, 0x40);
    bs->sub_0bffad0((U8*)&field_70, 0x40);
    bs->sub_0bff940(&field_78);
    bs->sub_0bff940(&field_79);
    for (I32 i = 0; i < 10; i++)
        bs->sub_0bff9c0(&field_80.m[i]);
    for (I32 i = 0; i < 10; i++)
        bs->sub_0bff9c0(&field_a8.m[i]);
}

// @func 0x00434cb0
void Unk_NetEventPl2c::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    for (I32 i = 0; i < 11; i++) {
        bs->sub_0bfe810(field_18[i]);
        bs->sub_0bfe810(field_23[i]);
    }
    bs->sub_0bfeb40(field_30);
    bs->sub_0bfeb40(field_34);
    bs->sub_0bfeb40(field_38);
    bs->sub_0bfeb40(field_3c);
    bs->sub_0bfe770(field_40);
    bs->sub_0bff2f0(field_44, 0x100);
    bs->sub_0bff020(field_64);
    bs->sub_0bff2f0((const U8*)&m_roomId, 0x40);
    bs->sub_0bff2f0((const U8*)&field_70, 0x40);
    bs->sub_0bfe770(field_78);
    bs->sub_0bfe770(field_79);
    for (I32 i = 0; i < 10; i++)
        bs->sub_0bfeb40(field_80.m[i]);
    for (I32 i = 0; i < 10; i++)
        bs->sub_0bfeb40(field_a8.m[i]);
}

// @func 0x00434f90
// Execute: copy the sender's player data into its tracker (skipped once tracker +0x23a is set).
void Unk_NetEventPl2c::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (t) {
        RECON_ASSERT(m_roomId == Unk_SessionRoomId(g_151dc30), "m_roomId == g_matchSession.GetRoomId()",
                     NET_EVENT_PLAYER_FILE, "Execute", 0x1ac);
        if (Unk_TrkF<U8>(t, 0x23a)) {
            Unk_NetMsgMark(1);
            return;
        }
        for (I32 i = 0; i < 11; i++)
            sub_0382380(t, i, field_18[i], field_23[i]);
        UpdateAppliedBuffs(t);
        sub_0388330(t, field_30);
        Unk_TrkF<U32>(t, 0x1fc) = field_34;
        Unk_TrkF<U32>(t, 0x200) = field_38;
        Unk_TrkF<U8>(t, 0x239) = 1;
        Unk_TrkF<U32>(t, 0x300) = field_3c;
        Unk_TrkF<U8>(t, 0x238) = field_40;
        Unk_TrkF<float>(t, 0x234) = field_64;
        Unk_TrkF<U64>(t, 0x1f0) = field_70;
        Unk_TrkF<U32>(t, 0x1f8) = field_78;
        sub_03882b0(t, field_44);
        Unk_TrkF<Unk_NetPlRecord28>(t, 0x520) = field_80;
        Unk_TrkF<Unk_NetPlRecord28>(t, 0x548) = field_a8;
        Unk_TrkF<U8>(t, 0x658) = field_79;
    }
    if (Unk_NetMsgOn())
        Unk_NetMsgMark(1);
}

// @func 0x004351f0
// Reset each of the 7 weapon pairs (k, k + 7) of loadout L that g_15dd3b0 rejects; pairs 0 and 1
// get the defaults 0x12550857 / 0xd78936b6, the others 0.
void sub_04351f0(I32 loadout)
{
    static const U32 kDefaults[7] = { 0x12550857, 0xd78936b6, 0, 0, 0, 0, 0 };
    for (I32 k = 0; k < 7; k++) {
        U32 a = GetLoadoutData(g_15c1f80, k, loadout);
        U32 b = GetLoadoutData(g_15c1f80, k + 7, loadout);
        if (!sub_0406250(g_15dd3b0, 0, a, b)) {
            SetLoadoutData(g_15c1f80, k, kDefaults[k], loadout);
            SetLoadoutData(g_15c1f80, k + 7, 0, loadout);
        }
    }
}

// @func 0x00435490
// Validate the loadouts of player data record `index` (0xf170 bytes each at *g_15c1f80) and pick
// its current entry into g_15c1f8c / g_15c1f88, copied to g_15c1f98 / g_15c1f94.
void sub_0435490(I32 index)
{
    I32 v = *(I32*)((U8*)sub_03a6f50((U8*)g_15c1f80 + (I64)index*0xf170) + 0x2d0);
    I32 list[6];
    I32 n = sub_03e5bf0(list);
    for (I32 i = 0; i < 6; i++)
        sub_04351f0(i);
    if (sub_038ac80(v)) {
        g_15c1f8c[index] = v;
        g_15c1f88[index] = 0;
    } else {
        I32 slot = v < 0 ? 0 : v;
        if (slot >= 6)
            slot = 5;
        g_15c1f8c[index] = 0;
        bool found = false;
        for (I32 i = 0; i < n; i++) {
            if (list[i] == slot) {
                found = true;
                g_15c1f88[index] = (U8)slot;
            }
        }
        if (!found) {
            Unk_NetPlIdList* p = sub_038ae00();
            if (p && p->m_count > 0)
                g_15c1f8c[index] = p->m_pData[0];
            g_15c1f88[index] = 0;
        }
    }
    g_15c1f98[index] = g_15c1f8c[index];
    g_15c1f94[index] = g_15c1f88[index];
}

// @func 0x004355f0
// Fill with the local player data of slot `index` for session member pMember.
void Unk_NetEventPl2c::Fill(I32 index, const Unk_NetSessionMember* pMember)
{
    field_14 = (index << 12) + pMember->field_e8;
    m_roomId = Unk_SessionRoomId(g_151dc30);
    RECON_ASSERT(m_roomId != 0, "m_roomId != 0", NET_EVENT_PLAYER_FILE, "Fill", 0x23d);
    sub_0435490(index);
    for (I32 i = 0; i < 11; i++) {
        I32 id = sub_04037d0(g_15dd368, index, i, -1);
        I32 level;
        if (sub_04037a0(g_15dd368, id) && (level = sub_0403180(g_15dd368, index, i, -1)) >= 0) {
            field_18[i] = (int8_t)id;
            field_23[i] = (int8_t)level;
        } else {
            field_18[i] = -1;
            field_23[i] = 0;
        }
    }
    field_30 = *(U32*)(g_15dee08 + 0x13c);
    I32 sum = *(I32*)((U8*)sub_03a6f50(g_15c1f80) + 0x1e34);
    sum += *(I32*)((U8*)sub_03a6f50(g_15c1f80) + 0x1e38);
    sum += *(I32*)((U8*)sub_03a6f50(g_15c1f80) + 0x1e5c);
    field_34 = sub_032c590(sum / 7, *(U32*)((U8*)sub_03a6f50(g_15c1f80) + 0x1e44));
    I32 a = *(I32*)((U8*)sub_03a6f50(g_15c1f80) + 0x354);
    a += *(I32*)((U8*)sub_03a6f50(g_15c1f80) + 0x340);
    float f = (float)a * 100.0f;
    I32 b = *(I32*)((U8*)sub_03a6f50(g_15c1f80) + 0x358);
    b += *(I32*)((U8*)sub_03a6f50(g_15c1f80) + 0x344);
    field_38 = (I32)(f / (float)(b + 1));
    field_3c = sub_037d0e0();
    field_40 = Unk_NetVSlot<bool (*)(void*)>(g_156a488, 0x30)(g_156a488)
                   ? 0 : *((U8*)sub_03a6f50(g_15c1f80) + 0x300);
    field_80 = *(Unk_NetPlRecord28*)(g_15d38c0 + 0x23c0);
    field_a8 = *(Unk_NetPlRecord28*)(g_15d38c0 + 0x23e8);
    I32 i0 = *(I32*)(g_151f734 + 0xec);
    if (i0 >= 0)
        field_80 = sub_03ea450(g_15d38c0, i0, 0);
    I32 i1 = *(I32*)(g_151f734 + 0xf0);
    if (i1 >= 0)
        field_a8 = sub_03ea450(g_15d38c0, i1, 1);
    field_70 = Unk_SessionRoomId(g_151c030);
    field_78 = sub_09a0b70(&g_151c030) ? (U8)g_151c030.sub_09a0910() : 0;
    field_79 = *((U8*)sub_03a6f50(g_15c1f80) + 0x1e40);
    memcpy(field_44, sub_03a6fe0((U8*)g_15c1f80 + (I64)index*0xf170), sizeof(field_44));
    if (g_15dee08[0x4ad])
        memset(field_44, 0, sizeof(field_44));
}

// @func 0x00435960
// Send type 0x2c (player data of slot `index`) to every member and run it locally.
void sub_0435960(U32 index)
{
    Unk_NetSessionMember* m = g_151dc30.sub_09a02c0();
    if (!m)
        return;
    // 0x9a0ce0 is a shared 'return 0' body, called here on the member (identical code folding
    // [I]); declared on Unk_NetSession.
    if ((I32)index > 0 && !(U8)((Unk_NetSession*)m)->sub_09a0ce0())
        return;
    Unk_AllocContext ctxPush = { kAllocNet };
    PushAllocator(&ctxPush, "", 0, "");
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl2c* ev = new (&ctxNew, 8) Unk_NetEventPl2c;
    ev->Fill(index, m);
    g_151dc30.vf_10((Unk_NetEvent*)ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
    PopAllocator();
}

// ===========================================================================
// Type 0x36
// ===========================================================================

// @func 0x00435a70
Unk_NetEventPl36::Unk_NetEventPl36()
    : Unk_NetEventPlBase(0x36, 0, true, true)
{
    field_14 = 0;
    field_18 = 0;
    field_1c = 0;
    field_20 = 0;
    field_24 = 0;
    field_30.m = _mm_setzero_ps();
    field_40.m_value = 0;
    field_44 = false;
}

// @func 0x00435ac0
void Unk_NetEventPl36::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    field_18 = bs->sub_0bfe560(13);
    field_1c = bs->sub_0bfe560(13);
    bs->sub_0c00d50(&field_20);
    bs->sub_0c00d50(&field_24);
    bs->sub_0c00b40(&field_30);
    bs->sub_0bffb70((uint32_t*)&field_40.m_value);
    bs->sub_0bff920(&field_44);
}

// @func 0x00435b40
void Unk_NetEventPl36::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfe4b0(field_18, 13, true);
    bs->sub_0bfe4b0(field_1c, 13, true);
    bs->sub_0c00d40(field_20);
    bs->sub_0c00d40(field_24);
    bs->sub_0c00250(field_30);
    bs->sub_0bff910(&field_40.m_value);
    bs->sub_0bfe6b0(field_44);
}

// @func 0x00435bd0
// Execute (host forwards it first): report the kill to tracker field_14, broadcast state-script
// event 0xe9a801de {14, 18, 1c, position}, and in game mode 3 update the DC net stats of the two
// players (field_1c the other) unless they are on the same team.
void Unk_NetEventPl36::vf_20(Unk_NetEventConnection*)
{
    if (sub_03f3780(g_15d5d40))
        sub_03f6e70(g_15d5d40, this);
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (!t)
        return;
    sub_0384770(t, field_18, field_20, field_1c, field_24, field_40);
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 2;
    p1.m_type = 2;
    p2.m_type = 2;
    p3.m_type = 10;
    *(U32*)&p0.m_value = field_14;
    *(U32*)&p1.m_value = field_18;
    *(U32*)&p2.m_value = field_1c;
    sub_0becb40((void**)&p3.m_value, &field_30);
    sub_0777390(&g_1642b90, 0xe9a801de, &p0, &p1, &p2, &p3);
    if (*(I32*)(g_15d5d40 + 0x57a8) != 3)
        return;
    void* pStats = g_15c3b60 + 0x68;
    Unk_ProcessFrames time = field_40;
    IncrementDcNetStat(pStats, t, NULL, 0x230015b3, 1, &time, 1);
    Unk_NetPlayerTracker* o = sub_03f1850(g_15d5d40, field_1c);
    if (!o || o->field_214 == t->field_214)
        return;
    if (field_44) {
        Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
        I64 team = me ? me->field_214 : 0;
        I32 lim = *(I32*)(g_15ff120 + team * 4 + 0x5e4);
        if (lim <= 0 || *(I32*)(g_15ff120 + team * 4 + 0x5d4) >= lim) {
            Unk_ProcessFrames t1 = field_40;
            IncrementDcNetStat(pStats, o, t, 0x3d7a912a, 1, &t1, 1);
        }
        Unk_ProcessFrames t2 = field_40;
        IncrementDcNetStat(pStats, o, t, 0xacd2d064, 1, &t2, 1);
        if (o->vf_18())
            g_15686f0.sub_0030ea0(0xdaa04b4, 1);
    }
    Unk_ProcessFrames t3 = field_40;
    IncrementDcNetStat(pStats, o, t, 0xc1e560e1, 1, &t3, 1);
    Unk_ProcessFrames t4 = field_40;
    IncrementDcNetStat(pStats, o, NULL, 0x5c494554, 1, &t4, 1);
}

// Record of the object returned by vf_120 of Character +0x10e8 (fields [V 0x435e7f..0x435ee8];
// roles UNRESOLVED).  File-local view.
struct Unk_NetPlDeathInfo
{
    U8  pad_00[0x10];
    U32 field_10;   // +0x10
    U8  pad_14[4];
    U32 field_18;   // +0x18
    U8  pad_1c[4];
    U32 field_20;   // +0x20
    U32 field_24;   // +0x24
    U8  field_28;   // +0x28 bit 5 tested
};

// @func 0x00435e50
// Fill from character c (member id `id`) and its +0x10e8 record; also sets g_15df2f8.
void Unk_NetEventPl36::Fill(Character* c, U32 id)
{
    void* pObj = *(void**)((U8*)c + 0x10e8);
    const Unk_NetPlDeathInfo* o = Unk_NetVSlot<const Unk_NetPlDeathInfo* (*)(void*)>(pObj, 0x120)(pObj);
    field_14 = id;
    field_18 = o->field_20;
    if (!field_18)
        field_18 = field_1c;
    field_1c = o->field_24;
    field_20 = o->field_10;
    field_24 = o->field_18;
    field_30 = c->m_boundFrame.GetLocatorWs().m_pos;
    field_40.m_value = g_156a480->field_250;
    field_44 = (o->field_28 >> 5) & 1;
    g_15df2f8 = 0;
    I64 team = 0;
    Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (me)
        team = 1 - (I64)me->field_214;
    I32 lim = *(I32*)(g_15ff120 + team * 4 + 0x5e4);
    if (lim > 0 && *(I32*)(g_15ff120 + team * 4 + 0x5d4) < lim && (o->field_28 & 0x20))
        g_15df2f8 = 1;
}

// @func 0x00435f50
// Send type 0x36 for character c (no allocator push here, unlike the other senders).
void sub_0435f50(Character* c)
{
    if (!c)
        return;
    Unk_NetPlayerTracker* t = sub_03f42e0(g_15d5d40, c);
    if (!t)
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl36* ev = new (&ctxNew, 16) Unk_NetEventPl36;
    ev->Fill(c, t->vf_00());
    if (sub_03f3780(g_15d5d40))
        ev->vf_20(NULL);
    else
        sub_03f7660(g_15d5d40, ev);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x39
// ===========================================================================

// Armor record returned by PlayerBase vf_8f0 (fields +0x08 / +0x20 [V 0x436133, 0x4365e1]).
static inline I32& Unk_ArmorField(PlayerBase* pl, U32 off)
{
    return *(I32*)(pl->vf_8f0() + off);
}

// @func 0x00436060 sym=_ZN16Unk_NetEventPl39C2Ev
Unk_NetEventPl39::Unk_NetEventPl39()
    : Unk_NetEventPlBase(0x39, 0, true, true)
{
}

// @func 0x00436090 sym=_ZN16Unk_NetEventPl39C2EP10PlayerBaseP20Unk_NetPlayerTrackerjS3_
Unk_NetEventPl39::Unk_NetEventPl39(PlayerBase* pPlayer, Unk_NetPlayerTracker* t, U32 b,
                                   Unk_NetPlayerTracker* pOther)
    : Unk_NetEventPlBase(0x39, 0, true, true)
{
    field_14 = t->vf_00();
    field_1c = (float)g_156a480->field_250 / 300.0f;
    field_18 = (int16_t)((Unk_HealthIface*)pPlayer->field_3e8)->vf_b0();
    field_1a = (int16_t)pPlayer->vf_9e0()->vf_b0();
    field_28 = (int16_t)Unk_ArmorField(pPlayer, 0x08);
    field_2a = (int16_t)Unk_ArmorField(pPlayer, 0x20);
    field_20 = b;
    field_24 = pOther ? pOther->vf_00() : 0;
    for (U32 i = 0; i < 8; i++)
        field_2c[i] = *((U8*)sub_03ec900(g_15d5d40, i) + 0x638 + *(U32*)((U8*)pPlayer + 0x27d4));
    if (g_151f734[0x20])
        Unk_NetMsgMark(1);
}

// @func 0x004362a0
void Unk_NetEventPl39::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0bff9a0(&field_18);
    bs->sub_0bff9a0(&field_1a);
    bs->sub_0bffa00(&field_1c);
    bs->sub_0c00d50(&field_20);
    bs->sub_0bff9c0(&field_24);
    bs->sub_0bff9a0(&field_28);
    bs->sub_0bff9a0(&field_2a);
    for (I32 i = 0; i < 8; i++)
        bs->sub_0bff940(&field_2c[i]);
}

// @func 0x00436380
void Unk_NetEventPl39::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfe9f0(field_18);
    bs->sub_0bfe9f0(field_1a);
    bs->sub_0bff020(field_1c);
    bs->sub_0c00d40(field_20);
    bs->sub_0bfeb40(field_24);
    bs->sub_0bfe9f0(field_28);
    bs->sub_0bfe9f0(field_2a);
    for (I32 i = 0; i < 8; i++)
        bs->sub_0bfe770(field_2c[i]);
}

// @func 0x00436460
// Execute: apply health, down health and armor to the player of tracker field_14.
void Unk_NetEventPl39::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (t) {
        if (GetMeNetPlayerTracker(g_15d5d40, 0)) {
            I32 me = *(I32*)((U8*)GetMeNetPlayerTracker(g_15d5d40, 0) + 0x500);
            Unk_TrkF<U8>(t, 0x63a) = field_2c[me];
        }
        Unk_TrkF<I32>(t, 0x240) = (I32)(field_1c * 300.0f);
        PlayerBase* pl = (PlayerBase*)sub_046ef40(Unk_ProcessFromHandle(t->field_08, t->field_10));
        if (pl) {
            I32 time = (I32)(300.0f * field_1c);
            ((Unk_HealthIface*)pl->field_3e8)->vf_78(field_18, &time);
            Unk_HealthIface* pDown = pl->vf_9d8();
            I32 time2 = (I32)(300.0f * field_1c);
            pDown->vf_78(field_1a, &time2);
            PlayerBase* pa = (PlayerBase*)sub_03aded0(pl);
            if (pa) {
                Unk_ArmorField(pa, 0x08) = field_28;
                Unk_ArmorField(pa, 0x20) = field_2a;
            }
        }
    }
    if (g_151f734[0x20])
        Unk_NetMsgMark(1);
}

// @func 0x00436630
// Send type 0x39 for player pPlayer to the other members; p (optional) holds a process handle
// at +0x08 and a value at +0xa0.  Without a local run.
void sub_0436630(Process* pPlayer, void* p)
{
    // The push context shares its slot with the inlined release context [V 0x43664e, 0x4367cc
    // rbp-0x30]: the push is an inlined helper.  Q14: the two allocation contexts are declared at
    // function scope, as each has its own slot [V 0x436728 rbp-0x38, 0x43675b rbp-0x40].
    Unk_NetEventPush();
    Unk_AllocContext ctxNew;
    Unk_AllocContext ctxNewNone;
    Unk_NetPlayerTracker* t = sub_03f42e0(g_15d5d40, pPlayer);
    Unk_NetEventPl39* ev;
    if (p) {
        Unk_NetPlayerTracker* pOther = NULL;
        const Unk_ProcessHandle* h = (const Unk_ProcessHandle*)((U8*)p + 8);
        Process* q = Unk_ProcessFromHandle(*h);
        if (q) {
            pOther = t;
            U32 type = *(U32*)((U8*)q + 0x30);
            if (type != 0xa5a63e9b) {
                pOther = NULL;
                if (type == 0xf2c86c22)
                    pOther = sub_03f1850(g_15d5d40, *(U32*)((U8*)q + 0x1024));
            }
        }
        ctxNew = Unk_AllocContext{ kAllocNet };
        ev = new (&ctxNew, 8) Unk_NetEventPl39((PlayerBase*)pPlayer, t, *(U32*)((U8*)p + 0xa0), pOther);
    } else {
        ctxNewNone = Unk_AllocContext{ kAllocNet };
        ev = new (&ctxNewNone, 8) Unk_NetEventPl39((PlayerBase*)pPlayer, t, 0, NULL);
    }
    sub_03f6e70(g_15d5d40, ev);
    if (t)
        Unk_TrkF<I32>(t, 0x240) = g_156a480->field_250;
    Unk_NetEventRelease(ev);
    PopAllocator();
}

// ===========================================================================
// Type 0x3a
// ===========================================================================

// @func 0x00436800 sym=_ZN16Unk_NetEventPl3aC2Ev
Unk_NetEventPl3a::Unk_NetEventPl3a()
    : Unk_NetEventPlBase(0x3a, 0, true, true)
{
    field_20.m_value = 0;
}

// @func 0x00436830 sym=_ZN16Unk_NetEventPl3aC2EP20Unk_NetPlayerTrackerS1_iPK17Unk_ProcessFrames
Unk_NetEventPl3a::Unk_NetEventPl3a(Unk_NetPlayerTracker* a, Unk_NetPlayerTracker* b, I32 amount,
                                   const Unk_ProcessFrames* pTime)
    : Unk_NetEventPlBase(0x3a, 0, true, true)
{
    field_20.m_value = 0;
    field_14 = a->vf_00();
    field_18 = b->vf_00();
    field_1c = amount;
    field_20.m_value = pTime->m_value;
}

// @func 0x004368a0
void Unk_NetEventPl3a::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    field_18 = bs->sub_0bfe560(13);
    bs->sub_0bff9e0(&field_1c);
    bs->sub_0bffb70((uint32_t*)&field_20.m_value);
}

// @func 0x004368f0
void Unk_NetEventPl3a::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfe4b0(field_18, 13, true);
    bs->sub_0bfedb0(field_1c);
    bs->sub_0bff910(&field_20.m_value);
}

// @func 0x00436950
// Execute: object +0x1198 of the second player: vf_b0(first player, amount, time) for
// amount >= 0, else vf_c8 when its vf_e8 is the first player.
void Unk_NetEventPl3a::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* a = sub_03f1850(g_15d5d40, field_14);
    Unk_NetPlayerTracker* b = sub_03f1850(g_15d5d40, field_18);
    if (!a || !b)
        return;
    Process* pa = Unk_ProcessFromHandle(a->field_08, a->field_10);
    Process* pb = sub_049c950(Unk_ProcessFromHandle(b->field_08, b->field_10));
    if (!pa || !pb)
        return;
    void* x = *(void**)((U8*)pb + 0x1198);
    if (!x)
        return;
    if (field_1c >= 0) {
        Unk_ProcessFrames time = field_20;
        Unk_NetVSlot<void (*)(void*, Process*, I32, Unk_ProcessFrames)>(x, 0xb0)(x, pa, field_1c, time);
        return;
    }
    if (Unk_NetVSlot<Process* (*)(void*)>(x, 0xe8)(x) == pa) {
        x = *(void**)((U8*)pb + 0x1198);
        Unk_NetVSlot<void (*)(void*)>(x, 0xc8)(x);
    }
}

// @func 0x00436b10
// Send type 0x3a (pPlayer, pOther, amount, time) to the member of pOther.
void sub_0436b10(Process* pPlayer, Process* pOther, I32 amount, const Unk_ProcessFrames* pTime)
{
    Unk_NetPlayerTracker* a = sub_03f4800(g_15d5d40, pPlayer);
    Unk_NetPlayerTracker* b = sub_03f4800(g_15d5d40, pOther);
    if (!a || !b)
        return;
    Unk_AllocContext ctxPush = { kAllocNet };
    PushAllocator(&ctxPush, "", 0, "");
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl3a* ev = new (&ctxNew, 8) Unk_NetEventPl3a(a, b, amount, pTime);
    sub_03f72e0(g_15d5d40, ev, b->vf_00());
    Unk_NetEventRelease(ev);
    PopAllocator();
}

// ===========================================================================
// Types 0x41 and 0x42
// ===========================================================================

// @func 0x00436c50 sym=_ZN16Unk_NetEventPl41C2Ev
Unk_NetEventPl41::Unk_NetEventPl41()
    : Unk_NetEventPlBase(0x41, 0, true, false)
{
}

// @func 0x00436c80 sym=_ZN16Unk_NetEventPl41C2Eii
Unk_NetEventPl41::Unk_NetEventPl41(I32 a, I32 b)
    : Unk_NetEventPlBase(0x41, 0, true, false)
{
    field_14 = a;
    field_18 = b;
}

// @func 0x00436cb0
void Unk_NetEventPl41::vf_10(Unk_BitStream* bs)
{
    sub_03cbb90(g_15c3b60 + 0x68, bs);
    bs->sub_0bff9e0(&field_14);
    bs->sub_0bff9e0(&field_18);
}

// @func 0x00436cf0
void Unk_NetEventPl41::vf_18(Unk_BitStream* bs)
{
    sub_03cbad0(g_15c3b60 + 0x68, bs);
    bs->sub_0bfedb0(field_14);
    bs->sub_0bfedb0(field_18);
}

// @func 0x00436d30
void Unk_NetEventPl41::vf_20(Unk_NetEventConnection*)
{
    Unk_NetMsgMark(1);
    sub_03f8cd0(g_15d5d40, field_14, field_18);
}

// @func 0x00436d70 sym=_ZN16Unk_NetEventPl42C2Ev
Unk_NetEventPl42::Unk_NetEventPl42()
    : Unk_NetEventPlBase(0x42, 0, true, false)
{
}

// @func 0x00436da0 sym=_ZN16Unk_NetEventPl42C2Ei
Unk_NetEventPl42::Unk_NetEventPl42(I32 index)
    : Unk_NetEventPlBase(0x42, 0, true, false)
{
    field_14 = index;
}

// @func 0x00436dd0
void Unk_NetEventPl42::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&field_14);
    sub_03cbcd0(g_15c3b60 + 0x68, field_14, bs);
}

// @func 0x00436e10
void Unk_NetEventPl42::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfedb0(field_14);
    sub_03cbc50(g_15c3b60 + 0x68, field_14, bs);
}

// @func 0x00436e50
// Send the game-manager pair (type 0x41) and one type 0x42 per net stats entry to a member.
void sub_0436e50(U32 memberId)
{
    I32 a, b;
    sub_03f8bd0(g_15d5d40, &a, &b);
    Unk_NetMsgMark(1);
    // The push context shares its slot with the inlined release contexts [V 0x436ea1 rbp-0x30].
    Unk_NetEventPush();
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl41* ev = new (&ctxNew, 8) Unk_NetEventPl41(a, b);
    sub_03f72e0(g_15d5d40, ev, memberId);
    Unk_NetEventRelease(ev);
    for (U32 i = 0; i < *(U32*)(g_15c3b60 + 0x68); i++) {
        Unk_AllocContext ctxNew2 = { kAllocNet };
        Unk_NetEventPl42* ev2 = new (&ctxNew2, 8) Unk_NetEventPl42(i);
        sub_03f72e0(g_15d5d40, ev2, memberId);
        Unk_NetEventRelease(ev2);
    }
    PopAllocator();
}

// ===========================================================================
// Type 0x47
// ===========================================================================

// @func 0x00437020
Unk_NetEventPl47::Unk_NetEventPl47()
    : Unk_NetEventPlBase(0x47, 0, true, false)
{
    field_14 = 0;
}

// @func 0x004370c0
void Unk_NetEventPl47::vf_10(Unk_BitStream* bs)
{
    Unk_NetMsgMark(1);
    bs->sub_0bff9e0(&field_3a0);
    bs->sub_0bff9e0(&field_3a4);
    field_14 = bs->sub_0bfe560(5);
    for (U64 i = 0; i < field_14; i++) {
        Unk_NetPl47Entry& e = field_20[i];
        bs->sub_0bff9e0(&e.field_60);
        bs->sub_0bff920(&e.field_64);
        bs->sub_0bff940(&e.field_65);
        if (e.field_64)
            sub_037cf60(bs, &e.m_frame);
    }
}

// @func 0x00437180
void Unk_NetEventPl47::vf_18(Unk_BitStream* bs)
{
    Unk_NetMsgMark(1);
    bs->sub_0bfedb0(field_3a0);
    bs->sub_0bfedb0(field_3a4);
    bs->sub_0bfe4b0(field_14, 5, true);
    for (U64 i = 0; i < field_14; i++) {
        Unk_NetPl47Entry& e = field_20[i];
        bs->sub_0bfedb0(e.field_60);
        bs->sub_0bfe6b0(e.field_64);
        bs->sub_0bfe770(e.field_65);
        if (e.field_64)
            sub_037cdc0(bs, &e.m_frame);
    }
}

// @func 0x00437250
// Execute: respawn pools, then per entry respawn the player at the frame or kill its process.
void Unk_NetEventPl47::vf_20(Unk_NetEventConnection*)
{
    Unk_NetMsgMark(1);
    SetRespawnPool(g_15d5d40, 0, field_3a0);
    SetRespawnPool(g_15d5d40, 1, field_3a4);
    for (U64 i = 0; i < field_14; i++) {
        Unk_NetPl47Entry& e = field_20[i];
        Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, e.field_60);
        Unk_NetMsgMark(1);
        if (!t)
            continue;
        Unk_TrkF<U8>(t, 0x2fc) = e.field_65;
        if (!t->vf_20(false))
            continue;
        if (e.field_64) {
            Unk_ProcessHandleRec* pRec = t->field_08;
            // Handle check without the access hooks [V 0x43732b..0x437348].
            if (pRec && t->field_10 && pRec->m_pProcess && pRec->m_pProcess->field_8c == t->field_10 &&
                !sub_0384e30(t) && !sub_0388c60(t))
                continue;
            NetRespawn(t, 0, true, &e.m_frame);
        } else {
            sub_0a7f5c0(t->field_08, t->field_10);
            Unk_TrkF<I32>(t, 0x27c) = 0;
            t->field_270 = 300;
            Unk_TrkF<I32>(t, 0x274) = 0;
        }
    }
}

// @func 0x004373d0
// Fill: respawn pools and, for each of the 8 trackers that pass vf_20(false), member id,
// +0x2fc and the frame of a live player that sub_0388c60 rejects.
void Unk_NetEventPl47::sub_04373d0()
{
    field_3a0 = GetRespawnPool(g_15d5d40, 0);
    field_3a4 = GetRespawnPool(g_15d5d40, 1);
    for (U32 k = 0; k != 8; k++) {
        U32 n = field_14;
        Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, k);
        if (!t || !t->vf_20(false))
            continue;
        Unk_NetPl47Entry& e = field_20[n];
        e.field_60 = t->vf_00();
        e.field_65 = Unk_TrkF<U8>(t, 0x2fc);
        Unk_ProcessHandleRec* pRec = t->field_08;
        if (!t->field_504 && !sub_0384e30(t) && pRec && t->field_10 && pRec->m_pProcess &&
            pRec->m_pProcess->field_8c == t->field_10) {
            bool r = sub_0388c60(t);
            e.field_64 = !r;
            if (!r) {
                // No NULL check before +0xd0 (original) [V 0x437549].
                Process* p = Unk_ProcessFromHandle(t->field_08, t->field_10);
                e.m_frame = *(BoundFrame*)((U8*)p + 0xd0);
            }
        } else {
            e.field_64 = false;
        }
        field_14++;
    }
}

// @func 0x00437590
void sub_0437590(I32 memberId)
{
    Unk_NetMsgMark(1);
    Unk_AllocContext ctxPush = { kAllocNet };
    PushAllocator(&ctxPush, "", 0, "");
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl47* ev = new (&ctxNew, 16) Unk_NetEventPl47;
    ev->sub_04373d0();
    sub_03f72e0(g_15d5d40, ev, memberId);
    if (memberId == -1)
        ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
    PopAllocator();
}

// ===========================================================================
// Type 0x4c
// ===========================================================================

// @func 0x004376f0 sym=_ZN16Unk_NetEventPl4cC2Ev
Unk_NetEventPl4c::Unk_NetEventPl4c()
    : Unk_NetEventPlBase(0x4c, 0, false, false)
{
}

// @func 0x00437720 sym=_ZN16Unk_NetEventPl4cC2Ejsaj
Unk_NetEventPl4c::Unk_NetEventPl4c(U32 memberId, int16_t a, int8_t b, U32 c)
    : Unk_NetEventPlBase(0x4c, 0, true, false)
{
    field_14 = memberId;
    field_18 = a;
    field_1a = b;
    field_1c = c;
}

// @func 0x00437760
void Unk_NetEventPl4c::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0bff9a0(&field_18);
    bs->sub_0bff960(&field_1a);
    field_1c = bs->sub_0bfe560(4);
}

// @func 0x004377b0
void Unk_NetEventPl4c::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfe9f0(field_18);
    bs->sub_0bfe810(field_1a);
    bs->sub_0bfe4b0(field_1c, 4, true);
}

// @func 0x00437810
// Execute: booster update; when the player's armor slots change, queue a model swap.
void Unk_NetEventPl4c::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    bool has = false;
    PlayerBase* pl = NULL;
    bool a1 = false, a0 = false;
    if (t) {
        pl = (PlayerBase*)sub_046ef40(Unk_ProcessFromHandle(t->field_08, t->field_10));
        if (pl) {
            a1 = pl->sub_046c6b0(1);
            a0 = pl->sub_046c6b0(0);
            has = true;
        } else {
            pl = NULL;
        }
    }
    sub_0404fe0(g_15dd368, field_14, field_18, field_1a, field_1c);
    if (has && !Unk_NetVSlot<bool (*)(PlayerBase*)>(pl, 0x6c0)(pl)) {
        bool b1 = pl->sub_046c6b0(1);
        bool b0 = pl->sub_046c6b0(0);
        if (a1 != b1 || a0 != b0)
            pl->sub_046c460();
    }
}

// @func 0x004379a0
// Send type 0x4c to the others and run it locally (no allocator push).
void sub_04379a0(U32 memberId, int16_t a, int8_t b, U32 c)
{
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl4c* ev = new (&ctxNew, 8) Unk_NetEventPl4c(memberId, a, b, c);
    sub_03f6e70(g_15d5d40, ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x5c
// ===========================================================================

// @func 0x00437a70
Unk_NetEventPl5c::Unk_NetEventPl5c()
    : Unk_NetEventPlBase(0x5c, 0, true, false)
{
}

// @func 0x00437aa0
void Unk_NetEventPl5c::vf_10(Unk_BitStream* bs)
{
    for (I32 i = 0; i < 8; i++) {
        bs->sub_0bff9e0(&field_14[i]);
        bs->sub_0bff940(&field_34[i]);
    }
}

// @func 0x00437b80
void Unk_NetEventPl5c::vf_18(Unk_BitStream* bs)
{
    for (I32 i = 0; i < 8; i++) {
        bs->sub_0bfedb0(field_14[i]);
        bs->sub_0bfe770(field_34[i]);
    }
}

// @func 0x00437c50
void Unk_NetEventPl5c::vf_20(Unk_NetEventConnection*)
{
    for (I32 i = 0; i < 8; i++) {
        Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14[i]);
        if (t)
            Unk_TrkF<U8>(t, 0x2fc) = field_34[i];
    }
}

// @func 0x00437d50
void Unk_NetEventPl5c::sub_0437d50()
{
    for (U32 i = 0; i < 8; i++) {
        Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
        if (t && t->vf_20(false)) {
            field_14[i] = t->vf_00();
            field_34[i] = Unk_TrkF<U8>(t, 0x2fc);
        } else {
            field_14[i] = -1;
        }
    }
}

// @func 0x00437dd0
void sub_0437dd0()
{
    Unk_AllocContext ctxPush = { kAllocNet };
    PushAllocator(&ctxPush, "", 0, "");
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl5c* ev = new (&ctxNew, 8) Unk_NetEventPl5c;
    ev->sub_0437d50();
    sub_03f6e70(g_15d5d40, ev);
    Unk_NetEventRelease(ev);
    PopAllocator();
}

// ===========================================================================
// Type 0x66
// ===========================================================================

// @func 0x00437f00 sym=_ZN16Unk_NetEventPl66C2Ev
Unk_NetEventPl66::Unk_NetEventPl66()
    : Unk_NetEventPlBase(0x66, 0, true, false)
{
    field_14 = 0;
    field_18 = 0;
    field_1c = 0;
    field_20 = 0;
    field_24.m_value = 0;
    field_28 = false;
}

// @func 0x00437f40
void Unk_NetEventPl66::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    field_18 = bs->sub_0bfe560(13);
    bs->sub_0c00d50(&field_1c);
    bs->sub_0bff9e0(&field_20);
    bs->sub_0bffb70((uint32_t*)&field_24.m_value);
    bs->sub_0bff920(&field_28);
}

// @func 0x00437fb0
void Unk_NetEventPl66::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfe4b0(field_18, 13, true);
    bs->sub_0c00d40(field_1c);
    bs->sub_0bfedb0(field_20);
    bs->sub_0bff910(&field_24.m_value);
    bs->sub_0bfe6b0(field_28);
}

// @func 0x00438020
void Unk_NetEventPl66::sub_0438020()
{
    field_24.m_value = *(I32*)(g_15c2aa0 + 0x10);
}

// @func 0x00438040
// Execute: the host stamps the frame and forwards; then IncrementDcNetStat on the net stats.
void Unk_NetEventPl66::vf_20(Unk_NetEventConnection*)
{
    if (*(I32*)(g_15d5d40 + 0x57a8) != 3)
        return;
    if (sub_03f3780(g_15d5d40)) {
        sub_0438020();
        sub_03f6e70(g_15d5d40, this);
    }
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (!t)
        return;
    Unk_NetPlayerTracker* o = field_18 ? sub_03f1850(g_15d5d40, field_18) : NULL;
    Unk_ProcessFrames time;
    time.m_value = field_24.m_value;
    IncrementDcNetStat(g_15c3b60 + 0x68, t, o, field_1c, field_20, &time, field_28);
}

// @func 0x00438110
void Unk_NetEventPl66::sub_0438110(U32 memberId, U32 otherId, U32 statId, I32 amount, bool flag)
{
    field_14 = memberId;
    field_18 = otherId;
    field_1c = statId;
    field_20 = amount;
    field_28 = flag;
}

// @func 0x00438130
// Stat event: run on the host, else send to the host.  pOther (optional) is a tracker.
void sub_0438130(Unk_NetPlayerTracker* t, const void* pOther, U32 eventId, I32 count)
{
    if (!t || *(I32*)(g_15d5d40 + 0x57a8) != 3)
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl66* ev = new (&ctxNew, 8) Unk_NetEventPl66;
    U32 id = t->vf_00();
    U32 otherId = pOther ? ((Unk_NetPlayerTracker*)pOther)->vf_00() : 0;
    ev->sub_0438110(id, otherId, eventId, count, Unk_TrkF<bool>(t, 0xabe));
    if (sub_03f3780(g_15d5d40)) {
        ev->sub_0438020();
        ev->vf_20(NULL);
    } else {
        sub_03f7660(g_15d5d40, ev);
    }
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x67
// ===========================================================================

// @func 0x00438270 sym=_ZN16Unk_NetEventPl67C2Ev
Unk_NetEventPl67::Unk_NetEventPl67()
    : Unk_NetEventPlBase(0x67, 0, true, false)
{
    field_14 = 0;
    field_18 = -1;
    field_1c = 0;
}

// @func 0x004382b0
void Unk_NetEventPl67::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0bff9e0(&field_18);
    bs->sub_0bff9e0(&field_1c);
}

// @func 0x004382f0
void Unk_NetEventPl67::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bfedb0(field_18);
    bs->sub_0bfedb0(field_1c);
}

// @func 0x00438330
void Unk_NetEventPl67::vf_20(Unk_NetEventConnection*)
{
    if (field_14) {
        sub_03d0620(g_15c3b60 + 0x68, sub_03f1850(g_15d5d40, field_14), field_1c);
        return;
    }
    sub_03d06a0(g_15c3b60 + 0x68, field_18, field_1c);
}

// @func 0x00438390
void Unk_NetEventPl67::sub_0438390(Unk_NetPlayerTracker* t, I32 amount)
{
    field_14 = t->vf_00();
    field_1c = amount;
}

// @func 0x004383c0
void Unk_NetEventPl67::sub_04383c0(I32 team, I32 amount)
{
    field_18 = team;
    field_1c = amount;
}

// @func 0x004383d0
// SendNetEventIncrementScore (player) [N assert function name].
void sub_04383d0(Unk_NetPlayerTracker* t, I32 amount)
{
    if (*(I32*)(g_15d5d40 + 0x57a8) != 3)
        return;
    RECON_ASSERT(t && sub_03f3780(g_15d5d40), "pTracker && g_netGameManager.IsHost()",
                 NET_EVENT_PLAYER_FILE, "SendNetEventIncrementScore", 0x5e4);
    if (!t || !sub_03f3780(g_15d5d40))
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl67* ev = new (&ctxNew, 8) Unk_NetEventPl67;
    ev->sub_0438390(t, amount);
    sub_03f6e70(g_15d5d40, ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// @func 0x00438520
// SendNetEventIncrementScore (team) [N assert function name].
void sub_0438520(U32 team, I32 amount)
{
    if (*(I32*)(g_15d5d40 + 0x57a8) != 3)
        return;
    RECON_ASSERT(team < 2, "team >= 0 && team < NetInfo::kMaxNetTeams", NET_EVENT_PLAYER_FILE,
                 "SendNetEventIncrementScore", 0x5f3);
    RECON_ASSERT(sub_03f3780(g_15d5d40), "g_netGameManager.IsHost()", NET_EVENT_PLAYER_FILE,
                 "SendNetEventIncrementScore", 0x5f4);
    if (!sub_03f3780(g_15d5d40))
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl67* ev = new (&ctxNew, 8) Unk_NetEventPl67;
    ev->sub_04383c0(team, amount);
    sub_03f6e70(g_15d5d40, ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x68
// ===========================================================================

// @func 0x00438680 sym=_ZN16Unk_NetEventPl68C2Ev
Unk_NetEventPl68::Unk_NetEventPl68()
    : Unk_NetEventPlBase(0x68, 0, true, false)
{
    field_14 = 0;
    field_18.m_value = 0;
    field_1c = false;
}

// @func 0x004386c0
void Unk_NetEventPl68::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0bffb70((uint32_t*)&field_18.m_value);
    bs->sub_0bff920(&field_1c);
}

// @func 0x00438700
void Unk_NetEventPl68::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0bff910(&field_18.m_value);
    bs->sub_0bfe6b0(field_1c);
}

// @func 0x00438740
void Unk_NetEventPl68::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (t)
        Unk_TrkF<bool>(t, 0xabe) = field_1c;
}

// @func 0x00438770
void Unk_NetEventPl68::sub_0438770(U32 memberId, bool exposed, const Unk_ProcessFrames* pTime)
{
    field_14 = memberId;
    field_18.m_value = pTime->m_value;
    field_1c = exposed;
}

// @func 0x00438780
void SendNetEventSetPlayerExposed(Unk_NetPlayerTracker* t, bool exposed, const Unk_ProcessFrames* pTime)
{
    RECON_ASSERT(t && sub_03f3780(g_15d5d40), "pTracker && g_netGameManager.IsHost()",
                 NET_EVENT_PLAYER_FILE, "SendNetEventSetPlayerExposed", 0x627);
    if (!t || !sub_03f3780(g_15d5d40))
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl68* ev = new (&ctxNew, 8) Unk_NetEventPl68;
    // Q14: the time is copied after the member id call and before the inlined stores [V 0x43885b],
    // as a by-value argument would be.  UNRESOLVED: whether 0x438770 takes it by value.
    U32 member = t->vf_00();
    Unk_ProcessFrames time(*pTime);
    ev->sub_0438770(member, exposed, &time);
    sub_03f6e70(g_15d5d40, ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x69
// ===========================================================================

// Process of a handle, checked without the access hooks (rec, id, process, pid) [V 0x438aca].
static inline Process* Unk_HandleProcessNoHooks(const Unk_ProcessHandle& h)
{
    if (h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c == h.m_id)
        return h.m_pRec->m_pProcess;
    return NULL;
}

// Snapshot (Process +0x80) when its type record has the NdGameObject snapshot bit (sub_07dc960),
// else NULL.  The result of sub_0a73a90 is not used and +0x80 is not NULL-checked [V 0x438b20].
static inline const U8* Unk_NetGoSnapshot(Process* p)
{
    sub_0a73a90((const ProcessSnapshot*)p->field_80);
    const U64 index = *(const U32*)((const U8*)sub_07dc960() + 0x14);
    const ProcessSnapshot* s = (const ProcessSnapshot*)p->field_80;
    if (((const U64*)((const U8*)s->m_pTypeRecord + 0x20))[index >> 6] & (1ull << (index & 63)))
        return (const U8*)s;
    return NULL;
}

// @func 0x004388c0 sym=_ZN16Unk_NetEventPl69C2Ev
Unk_NetEventPl69::Unk_NetEventPl69()
    : Unk_NetEventPlBase(0x69, 0, true, false)
{
    field_14 = 0;
    field_18 = 0;
    field_1c.m_value = 0;
}

// @func 0x00438900
void Unk_NetEventPl69::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0c00d50(&field_18);
    bs->sub_0bffb70((uint32_t*)&field_1c.m_value);
}

// @func 0x00438940
void Unk_NetEventPl69::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0c00d40(field_18);
    bs->sub_0bff910(&field_1c.m_value);
}

// @func 0x00438980
// Execute: sub_0389980 on the tracker; when sub_0418770(g_15dee08) holds and the character of
// field_18 exists, stat event 0x3da6c914 between the two trackers.
void Unk_NetEventPl69::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (!t)
        return;
    Unk_ProcessFrames time;
    time.m_value = field_1c.m_value;
    sub_0389980(t, field_18, &time);
    Process* c = (Process*)sub_07c99c0(g_1645d10, field_18);
    if (sub_0418770(g_15dee08) && c)
        sub_0438130(t, sub_03f4800(g_15d5d40, c), 0x3da6c914, 1);
}

// @func 0x00438a20
void Unk_NetEventPl69::sub_0438a20(U32 memberId, Unk_ProcessHandle h, const Unk_ProcessFrames* pTime)
{
    field_14 = memberId;
    field_1c.m_value = g_156a480->field_250 + pTime->m_value;
    field_18 = 0;
    Process* p = Unk_HandleProcessNoHooks(h);
    if (p)
        field_18 = *(const U32*)(Unk_NetGoSnapshot(p) + 0x20);
}

// @func 0x00438ab0
// When both handles are live and the snapshot of hA holds a tracker at +0x120: send type 0x69
// to the others and run it locally.
void sub_0438ab0(Unk_ProcessHandle hA, Unk_ProcessHandle hB, Unk_ProcessFrames time)
{
    Process* pa = Unk_HandleProcessNoHooks(hA);
    if (!pa || !Unk_HandleProcessNoHooks(hB))
        return;
    Unk_NetPlayerTracker* t = *(Unk_NetPlayerTracker* const*)(Unk_NetGoSnapshot(pa) + 0x120);
    if (!t)
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl69* ev = new (&ctxNew, 16) Unk_NetEventPl69;
    ev->sub_0438a20(t->vf_00(), hB, &time);
    sub_03f6e70(g_15d5d40, ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x6a
// ===========================================================================

// @func 0x00438cb0 sym=_ZN16Unk_NetEventPl6aC2Ev
Unk_NetEventPl6a::Unk_NetEventPl6a()
    : Unk_NetEventPlBase(0x6a, 0, true, false)
{
    field_14 = 0;
}

// @func 0x00438ce0 sym=_ZN16Unk_NetEventPl6aC2Ej
Unk_NetEventPl6a::Unk_NetEventPl6a(U32 memberId)
    : Unk_NetEventPlBase(0x6a, 0, true, false)
{
    field_14 = memberId;
}

// @func 0x00438d10
void Unk_NetEventPl6a::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
}

// @func 0x00438d40
void Unk_NetEventPl6a::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
}

// @func 0x00438d60
// Execute: sub_0388410 and +0x4d0 = -1 on the trackers of field_14 and field_14 + 0x1000.
void Unk_NetEventPl6a::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (Unk_NetMsgOn())
        Unk_NetMsgMark(1);
    if (t) {
        sub_0388410(t);
        Unk_TrkF<I32>(t, 0x4d0) = -1;
    }
    Unk_NetPlayerTracker* t2 = sub_03f1850(g_15d5d40, field_14 + 0x1000);
    if (t2) {
        sub_0388410(t2);
        Unk_TrkF<I32>(t2, 0x4d0) = -1;
    }
}

// @func 0x00438e00
void sub_0438e00(U32 memberId)
{
    Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!me)
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl6a* ev = new (&ctxNew, 8) Unk_NetEventPl6a(memberId);
    sub_03f72e0(g_15d5d40, ev, me->vf_00());
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x71
// ===========================================================================

// @func 0x00438ed0
// For the 13 customisation slots: request the mesh names of the part, and for its prop set
// (DC maps 0xd6888d82 / 0x6d97f76f) the names of each prop; then the two names of the
// type entry (sub_03e8220 table, 0x70 bytes each).  Requests go to sub_07a05b0 [I].
void sub_0438ed0(const Unk_NetPlRecord28* pConfig)
{
    const U8* p = (const U8*)pConfig;
    const Unk_DcMap* pSets = (const Unk_DcMap*)LookupPointerOrDefault(0xd6888d82, NULL);
    const Unk_DcMap* pProps = (const Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f, NULL);
    const I32 type = p[0];
    const I32 b = p[1];
    for (I32 slot = 0; slot != 13; slot++) {
        const Unk_CustomPart* part = GetPart(g_15d38c0, type, b, slot, p[sub_03e72e0(slot)], true);
        if (!part)
            continue;
        if (part->m_pMeshes) {
            for (I64 k = 0; k < part->m_pMeshes->m_count; k++)
                sub_07a05b0(g_1524a70.field_48, (const char*)part->m_pMeshes->m_items[k].field_00, true);
        }
        if (!pProps || !pSets || !part->m_propSetId)
            continue;
        const Unk_DcList<U32>* ids = (const Unk_DcList<U32>*)sub_0bc4820(pSets, part->m_propSetId);
        if (!ids || ids->m_count <= 0)
            continue;
        for (I64 j = 0; j < ids->m_count; j++) {
            const U8* const* e = (const U8* const*)sub_0bc4820(pProps, ids->m_items[j]);
            if (!e || !*e)
                continue;
            sub_07a05b0(g_1524a70.field_48, *(const char* const*)(*e + 0x30), true);
            if (*(const I32*)(*e + 0x40))
                sub_07a05b0(g_1524a70.field_48, *(const char* const*)(*e + 0x38), true);
            const U8* x = *(const U8* const*)(*e + 0x88);
            if (!x)
                continue;
            if (*(const I32*)(x + 0x08)) {
                sub_07a05b0(g_1524a70.field_48, *(const char* const*)x, true);
                x = *(const U8* const*)(*e + 0x88);
            }
            if (*(const I32*)(x + 0x18))
                sub_07a05b0(g_1524a70.field_48, *(const char* const*)(x + 0x10), true);
        }
    }
    const U8* table = *(const U8* const*)((const U8*)sub_03e8220(g_15d38c0) + 8);
    const U8* ent = table + p[0] * 0x70;
    if (*(const I32*)(ent + 0x48))
        sub_07a05b0(g_1524a70.field_48, *(const char* const*)(ent + 0x40), true);
    if (*(const I32*)(ent + 0x58))
        sub_07a05b0(g_1524a70.field_48, *(const char* const*)(ent + 0x50), true);
}

// @func 0x00439140 sym=_ZN16Unk_NetEventPl71C2Ev
Unk_NetEventPl71::Unk_NetEventPl71()
    : Unk_NetEventPlBase(0x71, 0, true, false)
{
    field_14 = 0;
    memset(&field_18, 0, sizeof(field_18));
}

// @func 0x00439180
void Unk_NetEventPl71::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    for (I32 i = 0; i < 10; i++)
        bs->sub_0bff9c0(&field_18.m[i]);
}

// @func 0x00439220
void Unk_NetEventPl71::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    for (I32 i = 0; i < 10; i++)
        bs->sub_0bfeb40(field_18.m[i]);
}

// @func 0x004392c0
// Execute: store the record in tracker slot +0x214 (0x28 bytes from +0x520), request its
// packages, then copy it to the player (+0x700) and rebuild the look (sub_046c460).
void Unk_NetEventPl71::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (!t)
        return;
    ((Unk_NetPlRecord28*)&Unk_TrkF<U8>(t, 0x520))[Unk_TrkF<I32>(t, 0x214)] = field_18;
    sub_0438ed0(&field_18);
    PlayerBase* pl = (PlayerBase*)sub_046ef40(Unk_ProcessFromHandle(t->field_08, t->field_10));
    if (!pl)
        return;
    *(Unk_NetPlRecord28*)&pl->m_custom = field_18;
    pl->sub_046c460();
}

// @func 0x004393d0
void Unk_NetEventPl71::sub_04393d0(U32 memberId, const Unk_NetPlRecord28* pConfig)
{
    field_14 = memberId;
    field_18 = *pConfig;
}

// @func 0x004393f0
void sub_04393f0(U32 memberId, const Unk_NetPlRecord28* pConfig)
{
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl71* ev = new (&ctxNew, 8) Unk_NetEventPl71;
    ev->sub_04393d0(memberId, pConfig);
    sub_03f6e70(g_15d5d40, ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Type 0x73
// ===========================================================================

// @func 0x004394c0 sym=_ZN16Unk_NetEventPl73C2Ev
Unk_NetEventPl73::Unk_NetEventPl73()
    : Unk_NetEventPlBase(0x73, 0, true, false)
{
    field_14 = 0;
    field_20 = Unk_Vec4(_mm_setzero_ps());
    field_30 = -1;
}

// @func 0x00439500
void Unk_NetEventPl73::vf_10(Unk_BitStream* bs)
{
    field_14 = bs->sub_0bfe560(13);
    bs->sub_0c00cb0(&field_20);
    bs->sub_0bff9e0(&field_30);
}

// @func 0x00439540
void Unk_NetEventPl73::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field_14, 13, true);
    bs->sub_0c00c40(field_20);
    bs->sub_0bfedb0(field_30);
}

// @func 0x00439580
void Unk_NetEventPl73::vf_20(Unk_NetEventConnection*)
{
    Unk_NetPlayerTracker* t = sub_03f1850(g_15d5d40, field_14);
    if (!t)
        return;
    PlayerBase* pl = (PlayerBase*)sub_046ef40(Unk_ProcessFromHandle(t->field_08, t->field_10));
    if (pl)
        pl->sub_046d650(&field_20, field_30);
}

// @func 0x00439640
void Unk_NetEventPl73::sub_0439640(U32 memberId, const Unk_Vec4* pDir, I32 armor)
{
    field_14 = memberId;
    field_20 = *pDir;
    field_30 = armor;
}

// @func 0x00439650
void sub_0439650(void* pDir, I32 armor)
{
    Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!me)
        return;
    Unk_AllocContext ctxNew = { kAllocNet };
    Unk_NetEventPl73* ev = new (&ctxNew, 16) Unk_NetEventPl73;
    ev->sub_0439640(me->vf_00(), (const Unk_Vec4*)pDir, armor);
    sub_03f6e70(g_15d5d40, ev);
    ev->vf_20(NULL);
    Unk_NetEventRelease(ev);
}

// ===========================================================================
// Destructors (D1 empty, D0 tail-calls operator delete 0xc81050), in vtable order
// ===========================================================================

// @func 0x000439750 sym=_ZN16Unk_NetEventPl1dD2Ev
// @func 0x000439760 sym=_ZN16Unk_NetEventPl1dD0Ev
Unk_NetEventPl1d::~Unk_NetEventPl1d()
{
}

// @func 0x000439770 sym=_ZN16Unk_NetEventPl1eD2Ev
// @func 0x000439780 sym=_ZN16Unk_NetEventPl1eD0Ev
Unk_NetEventPl1e::~Unk_NetEventPl1e()
{
}

// @func 0x000439790 sym=_ZN16Unk_NetEventPl2cD2Ev
// @func 0x0004397a0 sym=_ZN16Unk_NetEventPl2cD0Ev
Unk_NetEventPl2c::~Unk_NetEventPl2c()
{
}

// @func 0x0004397b0 sym=_ZN16Unk_NetEventPl36D2Ev
// @func 0x0004397c0 sym=_ZN16Unk_NetEventPl36D0Ev
Unk_NetEventPl36::~Unk_NetEventPl36()
{
}

// @func 0x0004397d0 sym=_ZN16Unk_NetEventPl39D2Ev
// @func 0x0004397e0 sym=_ZN16Unk_NetEventPl39D0Ev
Unk_NetEventPl39::~Unk_NetEventPl39()
{
}

// @func 0x0004397f0 sym=_ZN16Unk_NetEventPl3aD2Ev
// @func 0x000439800 sym=_ZN16Unk_NetEventPl3aD0Ev
Unk_NetEventPl3a::~Unk_NetEventPl3a()
{
}

// @func 0x000439810 sym=_ZN16Unk_NetEventPl41D2Ev
// @func 0x000439820 sym=_ZN16Unk_NetEventPl41D0Ev
Unk_NetEventPl41::~Unk_NetEventPl41()
{
}

// @func 0x000439830 sym=_ZN16Unk_NetEventPl42D2Ev
// @func 0x000439840 sym=_ZN16Unk_NetEventPl42D0Ev
Unk_NetEventPl42::~Unk_NetEventPl42()
{
}

// @func 0x000439850
// Execute of type 0x42: empty (vtable 0x14b4618 slot +0x20).
void Unk_NetEventPl42::vf_20(Unk_NetEventConnection*)
{
}

// @func 0x000439860 sym=_ZN16Unk_NetEventPl47D2Ev
// @func 0x000439870 sym=_ZN16Unk_NetEventPl47D0Ev
Unk_NetEventPl47::~Unk_NetEventPl47()
{
}

// @func 0x000439880 sym=_ZN16Unk_NetEventPl4cD2Ev
// @func 0x000439890 sym=_ZN16Unk_NetEventPl4cD0Ev
Unk_NetEventPl4c::~Unk_NetEventPl4c()
{
}

// @func 0x0004398a0 sym=_ZN16Unk_NetEventPl5cD2Ev
// @func 0x0004398b0 sym=_ZN16Unk_NetEventPl5cD0Ev
Unk_NetEventPl5c::~Unk_NetEventPl5c()
{
}

// @func 0x0004398c0 sym=_ZN16Unk_NetEventPl66D2Ev
// @func 0x0004398d0 sym=_ZN16Unk_NetEventPl66D0Ev
Unk_NetEventPl66::~Unk_NetEventPl66()
{
}

// @func 0x0004398e0 sym=_ZN16Unk_NetEventPl67D2Ev
// @func 0x0004398f0 sym=_ZN16Unk_NetEventPl67D0Ev
Unk_NetEventPl67::~Unk_NetEventPl67()
{
}

// @func 0x000439900 sym=_ZN16Unk_NetEventPl68D2Ev
// @func 0x000439910 sym=_ZN16Unk_NetEventPl68D0Ev
Unk_NetEventPl68::~Unk_NetEventPl68()
{
}

// @func 0x000439920 sym=_ZN16Unk_NetEventPl69D2Ev
// @func 0x000439930 sym=_ZN16Unk_NetEventPl69D0Ev
Unk_NetEventPl69::~Unk_NetEventPl69()
{
}

// @func 0x000439940 sym=_ZN16Unk_NetEventPl6aD2Ev
// @func 0x000439950 sym=_ZN16Unk_NetEventPl6aD0Ev
Unk_NetEventPl6a::~Unk_NetEventPl6a()
{
}

// @func 0x000439960 sym=_ZN16Unk_NetEventPl71D2Ev
// @func 0x000439970 sym=_ZN16Unk_NetEventPl71D0Ev
Unk_NetEventPl71::~Unk_NetEventPl71()
{
}

// @func 0x000439980 sym=_ZN16Unk_NetEventPl73D2Ev
// @func 0x000439990 sym=_ZN16Unk_NetEventPl73D0Ev
Unk_NetEventPl73::~Unk_NetEventPl73()
{
}
