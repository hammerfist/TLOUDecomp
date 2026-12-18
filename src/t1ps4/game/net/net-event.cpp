// t1ps4/src/game/net/net-event.cpp (TU 418, 0x3d7010..0x3e31b4).
// Path and factory name from 0x3dbaf8. Reconstructed by net1.
// All 275 addresses reconstructed. Event names from sub_03dd720 indexed by factory case. Class boundaries
// and slot roles inferred from vtables and the event connection callers.
// Empty virtual methods correspond to single-ret slots, including the complete
// destructors. Conditional logging calls are paired channel markers in the ELF.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "unk/game-net-events-418.h"
#include "unk/game-ai.h"
#include "unk/ndlib-io.h"
#include "unk/text.h"
#include "unk/game-trophy.h"
#include "unk/anim-layer.h"
#include "unk/assert.h"

#include "unk/corelib-memory.h"
#include "unk/msg.h"

#define NET_EVENT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event.cpp"

inline void* operator new(size_t, void* p) noexcept { return p; }
void operator delete(void*) noexcept;

// Channel 0x16 log sites retain these calls but no message body.
static inline void NetEventLog()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// Allocator context 0x14 is pushed by some senders in addition to the
// per-allocation tag. The final reference releases via deleting slot +8.
static inline void PushEventAllocator()
{
    Unk_AllocContext context = { 0x14 };
    PushAllocator(&context, "", 0, "");
}

template<class T>
static inline T* AllocateEvent(U8 type, U8 delivery, bool flagB, bool flagC)
{
    Unk_AllocContext context = { 0x14 };
    T* event = new (&context, alignof(T)) T;
    event->m_type = type;
    event->field_09 = delivery;
    event->m_refCount = 1;
    event->field_0b = flagB;
    event->field_0c = flagC;
    event->m_sendToObjectOwner = false;
    return event;
}

static inline void ReleaseEvent(Unk_GameNetEvent* event)
{
    if (--event->m_refCount == 0) {
        sub_0c7cfe0("", 0, "");
        Unk_AllocContext context = { 0x14 };
        sub_0c7e290(&context);
        delete event;
    }
}

static inline void SendToMember(Unk_GameNetEvent* event, U32 memberId)
{
    g_151dc30.vf_00((Unk_NetEvent*)event, memberId);
}

// A valid sender is accessed twice (including both sets of access hooks).
static inline U32 EventSenderId(Unk_Event* event)
{
    if (!Unk_ProcessFromHandle(event->m_senderRec, event->m_senderPid))
        return 0;
    Process* sender = event->m_senderRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(sender);
    if (g_177157d)
        RecordProcessAccess(sender, "", 0, "");
    __builtin_ia32_lfence();
    sender->field_46 = 1;
    __builtin_ia32_sfence();
    return sender->field_a8;
}

static inline void AddNetSet(U8 kind, U32 name, U32 id, U32 value, U32 memberId)
{
    RECON_ASSERT(g_15d1270 < 1024, "g_netSetQueueSize < kMaxNetSetQueue",
                 NET_EVENT_FILE, "AddNetSet", 0xbd7);
    Unk_NetSetParam& item = g_15cc270[g_15d1270++];
    item.kind = kind;
    item.field_04 = name;
    item.field_08 = id;
    item.field_0c = value;
    item.memberId = memberId;
}

// Other event classes live in separate translation units. Each constructor
// runs on a block whose size and alignment come from the corresponding case.
static inline Unk_NetEvent* ConstructEvent(size_t bytes, U32 alignment, void (*ctor)(void*))
{
    Unk_AllocContext context = { 0x14 };
    void* memory = ::operator new(bytes, &context, alignment);
    ctor(memory);
    return (Unk_NetEvent*)memory;
}

static inline void CheckEventCapacity(const Unk_Event& event)
{
    RECON_ASSERT(event.m_numParams < 64, "m_numParams < kMaxFixedParams",
                 "../../shared/src\\ndlib/process/event.h", "PushParam", 0xb8);
}

static inline void AppendEventParam(Unk_Event& event, U32 type, U32 value)
{
    CheckEventCapacity(event);
    Unk_BoxedValue& param = event.m_params[event.m_numParams++];
    memcpy(&param.m_value, &value, sizeof(value));
    param.m_type = type;
}

// @func 0x003d7010
bool LookupArtGroupAndIndex(U32* outGroup, I32* outIndex, U32 animation, const void* hint, U8* const* groups)
{
    const char* const* name = hint ? (const char* const*)((const U8*)hint + 0x38) : NULL;
    U32 key = name ? StringToStringId(*name, false) : 0;
    for (U32 i = 0; i < 8; ++i) {
        U8* group = groups[i];
        if (!group || (hint && *(U32*)(group + 0x18) != key))
            continue;
        U8* data = *(U8**)(group + 0x30);
        I32 index = sub_0a5c980(*(void**)(data + 0x10), animation);
        if (index == -1)
            continue;
        *outIndex = index;
        *outGroup = i;
        RECON_ASSERT((U32)index < 0x1000, "(animIndex & (~0U<<NetSnapshot::kAnimIdBits)) == 0",
                     NET_EVENT_FILE, "LookupArtGroupAndIndex", 0x50);
        return true;
    }
    if (name && *name) {
        U8* group = (U8*)sub_0a583f0(&g_1754d68, key, NULL);
        if (group) {
            U8* data = *(U8**)(group + 0x30);
            I32 index = sub_0a5c980(*(void**)(data + 0x10), animation);
            if (index != -1) {
                *outIndex = index;
                *outGroup = key;
                RECON_ASSERT((U32)index < 0x1000, "(animIndex & (~0U<<NetSnapshot::kAnimIdBits)) == 0",
                             NET_EVENT_FILE, "LookupArtGroupAndIndex", 0x5f);
                return true;
            }
        }
    }
    RECON_ASSERTF(false, "0", NET_EVENT_FILE, "LookupArtGroupAndIndex", 0x66,
                  "Can't find animation '%s' in net art groups!", "");
    return false;
}

// @func 0x003d7420
U32 sub_03d7420(Process* process)
{
    Process* player = sub_049c990(process);
    if (!player)
        return 0;
    return GetMeNetPlayerTracker(g_15d5d40, *(U32*)((U8*)player + 0x27d4))->vf_00();
}

// @func 0x003d7450
void sub_03d7450(U32 memberId)
{
    PushEventAllocator();
    NetEventStartConnection* event = AllocateEvent<NetEventStartConnection>(0x00, 0, false, false);
    SendToMember(event, memberId);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7510
void sub_03d7510(U32 memberId, bool flag, I32 a, I32 b)
{
    PushEventAllocator();
    NetEventConnectionDone* event = AllocateEvent<NetEventConnectionDone>(0x01, 0, false, false);
    event->field<bool>(0x14) = flag;
    event->field<I32>(0x18) = a;
    event->field<I32>(0x1c) = b;
    SendToMember(event, memberId);
    if (sub_0418450(g_15dee08))
        *(U32*)((U8*)sub_03a6f50(g_15c1f80) + 0x374) += b;
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7620
void sub_03d7620()
{
    PushEventAllocator();
    NetEventLoadLevel* event = AllocateEvent<NetEventLoadLevel>(0x02, 0, false, false);
    memset(&event->field<U8>(0x14), 0, 8);
    event->field<I32>(0x20) = 0;
    sub_03eb630(&event->field<U8>(0x24));
    memset(&event->field<U8>(0x38), 0, 0x28);
    event->field<U32>(0x3c) = 0xc0000000;
    memset(&event->field<U8>(0x18), 0, 12);
    event->field<I32>(0x14) = *(I16*)(g_15d5d40 + 0x5740);
    event->field<U32>(0x34) = *(U32*)(g_15d5d40 + 0x59f0);
    memcpy(&event->field<U8>(0x24), g_15d5d40 + 0x59e0, 16);
    event->field<U32>(0x38) = *(U32*)(g_15c2aa0 + 0x10);
    event->field<U32>(0x3c) = *(U32*)(g_15d5d40 + 0x5754);
    sub_03f8bd0(g_15d5d40, &event->field<I32>(0x18), &event->field<I32>(0x1c));
    event->field<I32>(0x40) = sub_03f94f0(g_15d5d40, &event->field<I32>(0x44));
    if (*(I32*)(g_151f734 + 0xc0) >= 0) {
        I32* limit = sub_03eda90(g_15d5d40);
        if (limit && *(I32*)(g_151f734 + 0xc0) < *limit)
            event->field<I32>(0x18) = *(I32*)(g_151f734 + 0xc0);
    }
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d77c0
void sub_03d77c0(U32 memberId)
{
    PushEventAllocator();
    NetEventLoadLevel* event = AllocateEvent<NetEventLoadLevel>(0x02, 0, false, false);
    memset(&event->field<U8>(0x14), 0, 8);
    event->field<I32>(0x20) = 0;
    sub_03eb630(&event->field<U8>(0x24));
    memset(&event->field<U8>(0x38), 0, 0x28);
    event->field<U32>(0x3c) = 0xc0000000;
    event->field<I32>(0x14) = *(I16*)(g_15d5d40 + 0x5740);
    event->field<U32>(0x34) = *(U32*)(g_15d5d40 + 0x59f0);
    memcpy(&event->field<U8>(0x24), g_15d5d40 + 0x59e0, 16);
    event->field<U32>(0x38) = *(U32*)(g_15c2aa0 + 0x10);
    event->field<U32>(0x3c) = *(U32*)(g_15d5d40 + 0x5754);
    sub_03f8bd0(g_15d5d40, &event->field<I32>(0x18), &event->field<I32>(0x1c));
    event->field<U32>(0x20) = *(U32*)(g_15d5d40 + 0x5764);
    event->field<I32>(0x40) = sub_03f94f0(g_15d5d40, &event->field<I32>(0x44));
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7930
void sub_03d7930(bool flag)
{
    sub_0c84ff0(0x16, 2);
    sub_0c84ff0(0x16, 0);
    PushEventAllocator();
    NetEventReadyToStart* event = AllocateEvent<NetEventReadyToStart>(0x03, 0, false, false);
    event->field<U32>(0x14) = 0;
    event->field<bool>(0x18) = false;
    if (Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0))
        event->field<U32>(0x14) = *(U32*)((U8*)me + 0x1e0);
    if (flag)
        event->field<bool>(0x18) = true;
    if (!sub_03f3780(g_15d5d40))
        sub_03f7660(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7a50
void sub_03d7a50(const U32* frame)
{
    PushEventAllocator();
    NetEventStartGame* event = AllocateEvent<NetEventStartGame>(0x04, 0, false, false);
    event->field<U32>(0x14) = *frame;
    event->field<bool>(0x18) = false;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7b30
void sub_03d7b30(U32 memberId)
{
    PushEventAllocator();
    NetEventStartGame* event = AllocateEvent<NetEventStartGame>(0x04, 0, false, false);
    event->field<U32>(0x14) = *(U32*)(g_15c2aa0 + 0x10) + 300;
    event->field<bool>(0x18) = true;
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7c10
void sub_03d7c10(U32 kind, const U32* frame, I32 value)
{
    PushEventAllocator();
    NetEventEndGame* event = AllocateEvent<NetEventEndGame>(0x05, 0, false, false);
    event->field<U32>(0x14) = kind;
    event->field<U32>(0x18) = *frame;
    event->field<I32>(0x1c) = value;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7d00
void sub_03d7d00(I32 a, I32 b)
{
    PushEventAllocator();
    NetEventEndRound* event = AllocateEvent<NetEventEndRound>(0x06, 0, false, false);
    event->field<I32>(0x14) = a;
    event->field<I32>(0x18) = b;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7de0
void sub_03d7de0()
{
    PushEventAllocator();
    NetEventAssignTeam* event = AllocateEvent<NetEventAssignTeam>(0x12, 0, false, false);
    event->field<U32>(0x14) = 0;
    event->field<bool>(0x18) = false;
    event->field<bool>(0x190) = false;
    memset(&event->field<U8>(0x19), 0, 8);
    memset(&event->field<U8>(0x24), 0, 0x150);
    sub_03d7f70(event);
    if (GetMeNetPlayerTracker(g_15d5d40, 0)) {
        Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
        U32 id = Unk_NetVSlot<U32 (*)(Unk_NetPlayerTracker*)>(me, 0x30)(me);
        g_159b218[0x34c] = id != *(U32*)((U8*)sub_03a6f50(g_15c1f80) + 0x1adc);
    }
    sub_03f6e70(g_15d5d40, event);
    *(U32*)(g_15d5d40 + 0x56e0) = event->field<U32>(0x14);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d7f70
void sub_03d7f70(NetEventAssignTeam* event)
{
    U32& count = event->field<U32>(0x14);
    count = 0;
    for (U32 i = 0; i < 8; ++i) {
        Unk_NetPlayerTracker* player = sub_03ec900(g_15d5d40, i);
        U8* p = (U8*)player;
        if (!p[0xe0] || !player->vf_00() || p[0x504] || !p[0x23b])
            continue;
        event->field<U8>(0x19 + count) = (U8)player->field_214;
        event->field<U32>(0x24 + count*4) = *(U32*)(p + 0x2f8);
        memcpy(&event->field<U8>(0x44 + count*36), p + 0x4d8, 36);
        event->field<bool>(0x164 + count) = *(U32*)(p + 0x1e4) != 0;
        event->field<U32>(0x16c + count*4) = *(U32*)(p + 0x1e0);
        if (g_151f734[0x1d])
            NetEventLog();
        ++count;
    }
    event->field<I32>(0x18c) = *(I32*)(g_15d5d40 + 0x5754);
}

// @func 0x003d80b0
void sub_03d80b0()
{
    PushEventAllocator();
    NetEventAssignTeam* event = AllocateEvent<NetEventAssignTeam>(0x12, 0, false, false);
    event->field<U32>(0x14) = 0;
    event->field<bool>(0x18) = false;
    event->field<bool>(0x190) = false;
    memset(&event->field<U8>(0x19), 0, 8);
    memset(&event->field<U8>(0x24), 0, 0x150);
    sub_03d7f70(event);
    event->field<bool>(0x18) = true;
    event->field<I32>(0x18c) = *(I32*)(g_15dee08 + 0x34);
    sub_03f6e70(g_15d5d40, event);
    *(U32*)(g_15d5d40 + 0x56e0) = event->field<U32>(0x14);
    sub_03f1eb0(g_15d5d40, 1, 0, 2, 0, 0);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d8220
void sub_03d8220(U32 memberId)
{
    PushEventAllocator();
    NetEventAssignTeam* event = AllocateEvent<NetEventAssignTeam>(0x12, 0, false, false);
    event->field<U32>(0x14) = 0;
    event->field<bool>(0x18) = false;
    event->field<bool>(0x190) = false;
    memset(&event->field<U8>(0x19), 0, 8);
    memset(&event->field<U8>(0x24), 0, 0x150);
    sub_03d7f70(event);
    event->field<bool>(0x18) = true;
    event->field<bool>(0x190) = true;
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d8360
void sub_03d8360()
{
    PushEventAllocator();
    sub_0c84ff0(0x16, 2);
    sub_0c84ff0(0x16, 0);
    for (U32 i = 0; i < 8; ++i) {
        Unk_NetPlayerTracker* player = sub_03ec900(g_15d5d40, i);
        bool active = player->vf_20(false);
        sub_0c84ff0(0x16, 2);
        sub_0c84ff0(0x16, 0);
        if (!active)
            continue;
        NetEventAssignTeamDesc* event = AllocateEvent<NetEventAssignTeamDesc>(0x13, 0, false, false);
        U8* p = (U8*)player;
        event->field<U32>(0x14) = player->vf_00();
        memcpy(&event->field<U8>(0x18), p + 0x520, 80);
        memcpy(&event->field<U8>(0x68), p + 0xa98, 32);
        for (U32 j = 0; j < 11; ++j) {
            event->field<U8>(0x88 + j) = p[0xa60 + 4*j];
            event->field<U8>(0x93 + j) = p[0x684 + 4*j];
        }
        event->field<U32>(0xa0) = *(U32*)(p + 0x1fc);
        event->field<U32>(0xa4) = *(U32*)(p + 0x200);
        event->field<U32>(0xa8) = *(U32*)(p + 0x300);
        event->field<U8>(0xac) = p[0x658];
        sub_03f6e70(g_15d5d40, event);
        event->vf_20(NULL);
        ReleaseEvent(event);
    }
    PopAllocator();
}

// @func 0x003d8690
void sub_03d8690(U32 memberId)
{
    PushEventAllocator();
    NetEventAssignTeamDone* event = AllocateEvent<NetEventAssignTeamDone>(0x14, 0, false, false);
    event->field<U32>(0x14) = memberId;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d8760
void sub_03d8760(U32 connIndex, U32 msg, const void* pData, U32 size)
{
    Unk_NpConnIface* peer = g_1524840->vf_48(connIndex);
    typedef bool (*Ready)(Unk_NpConnIface*);
    if (!peer || !Unk_NetVSlot<Ready>(peer, 0x78)(peer))
        return;
    PushEventAllocator();
    NetEventMessage* event = AllocateEvent<NetEventMessage>(0x2d, 0, false, false);
    event->field<U32>(0x14) = msg;
    event->field<U32>(0x20) = size;
    event->field<U8*>(0x18) = NULL;
    if (pData) {
        event->field<U8*>(0x18) = new U8[size];
        memcpy(event->field<U8*>(0x18), pData, size);
    }
    peer->vf_58()->sub_0998090((Unk_NetEvent*)event, 0, NULL, true);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d88a0
void sub_03d88a0(Unk_Event* pEvent, U32 userId, U32 c)
{
    sub_03d8a70();
    U32 senderId = EventSenderId(pEvent);
    NetEventEvent* event = AllocateEvent<NetEventEvent>(0x2e, 0, false, true);
    event->field<Unk_ProcessHandleRec*>(0x18) = NULL;
    event->field<U32>(0x20) = event->field<U32>(0x28) = event->field<U32>(0x2c) = 0;
    if (sub_03d8c20(event, pEvent, userId == 0xffb75566 ? senderId : userId)) {
        sub_03f6e70(g_15d5d40, event);
        if ((U8)c)
            event->vf_20(NULL);
    }
    ReleaseEvent(event);
}

// @func 0x003d8a70
void sub_03d8a70()
{
    if (!Unk_NetIsNetGame())
        return;
    sub_03dafb0(0xffffffff);
    for (U32 i = 0; i < 8; ++i) {
        Unk_NetPlayerTracker* player = sub_03ec900(g_15d5d40, i);
        if (player && player->vf_20(false))
            sub_03dafb0(player->vf_00());
    }
    g_15d1270 = 0;
}

// @func 0x003d8c20
bool sub_03d8c20(NetEventEvent* event, Unk_Event* source, U32 targetId)
{
    Process* copy = sub_0a754a0(source, 0);
    Unk_ProcessHandleRec* rec = copy ? copy->m_pHandle : NULL;
    U32 pid = copy ? copy->field_8c : 0;
    event->field<Unk_ProcessHandleRec*>(0x18) = rec;
    event->field<U32>(0x20) = pid;
    // Q14: Handle a missing record before testing its process and ID.
    if (!rec) {
        NetEventLog();
        return false;
    } else if (!pid || !rec->m_pProcess || rec->m_pProcess->field_8c != pid) {
        NetEventLog();
        return false;
    }
    event->field<U32>(0x28) = EventSenderId(source);
    event->field<U32>(0x2c) = targetId;
    if (g_151f734[0x1d])
        NetEventLog();
    return true;
}

// @func 0x003d8dc0
void sub_03d8dc0(U32 msg, Process* sender, bool local)
{
    Unk_Event event;
    sub_00134e0(&event, msg, sender ? sender->m_pHandle : NULL, sender ? sender->field_8c : 0);
    sub_03d88a0(&event, sender->field_a8, local);
    sub_0a72680(&event);
}

// @func 0x003d8e30
void sub_03d8e30(Process* speaker, U32 id, I32 param, float a, float b, bool flag)
{
    if (g_151f734[0x1d])
        NetEventLog();
    if (!speaker)
        return;
    Unk_AllocContext context = { 0x14 };
    auto* event = new (&context, 8) NetEventPlayVox(speaker, id, param, a, b, flag);
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
}

// @func 0x003d8f10
void sub_03d8f10(void* object)
{
    Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!object || !me)
        return;
    PushEventAllocator();
    NetEventSimpleSnapshot* event = AllocateEvent<NetEventSimpleSnapshot>(0x33, 2, true, true);
    U32 id = me->vf_00();
    new (&event->field<BoundFrame>(0x20)) BoundFrame;
    event->field<BoundFrame>(0x20) = *(BoundFrame*)((U8*)object + 0xd0);
    event->field<U32>(0x80) = *(U32*)((U8*)object + 0xa8);
    event->field<float>(0x84) = (float)g_156a480->field_250 / 300.0f;
    event->field<U32>(0x88) = id;
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d9050
void sub_03d9050(Process* object, U32 kind, const Unk_Vec4& pos, float value)
{
    Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!object || !me)
        return;
    PushEventAllocator();
    NetEventSimpleSnapshotPhysFx* event = AllocateEvent<NetEventSimpleSnapshotPhysFx>(0x34, 2, true, true);
    memset(&event->field<U8>(0x18), 0, 12);
    memset(&event->field<U8>(0x30), 0, 24);
    event->field<U32>(0x14) = me->vf_00();
    event->field<U32>(0x18) = object->field_a8;
    typedef Process* (*Related)(Process*);
    U32 other = 0;
    if (Unk_NetVSlot<Related>(object, 0x438)(object))
        other = Unk_NetVSlot<Related>(object, 0x438)(object)->field_a8;
    event->field<U32>(0x1c) = other;
    event->field<U32>(0x20) = kind;
    event->field<Unk_Vec4>(0x30) = pos;
    event->field<float>(0x40) = value;
    event->field<I32>(0x44) = *(I32*)(g_15c2aa0 + 0x10);
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d91e0
void sub_03d91e0(Process* object, U32 phase, float value, const BoundFrame* frame, bool flag)
{
    Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!object || !me)
        return;
    PushEventAllocator();
    NetEventPhaseSnapshot* event = AllocateEvent<NetEventPhaseSnapshot>(0x5b, 2, true, true);
    new (&event->field<BoundFrame>(0x30)) BoundFrame;
    U32 id = me->vf_00();
    event->field<U32>(0x1c) = object->field_a8;
    event->field<U32>(0x14) = phase;
    event->field<float>(0x18) = value;
    event->field<float>(0x20) = (float)g_156a480->field_250 / 300.0f;
    event->field<U32>(0x24) = id;
    event->field<bool>(0x90) = frame != NULL;
    if (frame)
        event->field<BoundFrame>(0x30) = *frame;
    event->field<bool>(0x91) = flag;
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d9360
void sub_03d9360(Process* object, Process* player, U32 mask)
{
    Unk_NetPlayerTracker* tracker = sub_03f42e0(g_15d5d40, player);
    if (!object || !tracker)
        return;
    PushEventAllocator();
    NetEventPhaseSnapshot* event = AllocateEvent<NetEventPhaseSnapshot>(0x5b, 2, true, true);
    new (&event->field<BoundFrame>(0x30)) BoundFrame;
    if (sub_03d9470(event, object, tracker->vf_00()))
        sub_03f6e80(g_15d5d40, event, mask);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d9470
bool sub_03d9470(void* dest, Process* object, U32 memberId)
{
    NetEventPhaseSnapshot* event = (NetEventPhaseSnapshot*)dest;
    void* control = sub_07dcc00((NdGameObject*)object);
    Unk_AnimSimpleInstance* anim = sub_09b5ef0(sub_09f9d20(control, 0x7339d08c));
    if (!anim)
        return false;
    event->field<U32>(0x1c) = 0x64a19a3c;
    event->field<U32>(0x14) = *(U32*)((U8*)anim + 0x68);
    event->field<float>(0x18) = sub_09e0140(anim);
    event->field<float>(0x20) = (float)g_156a480->field_250 / 300.0f;
    event->field<U32>(0x24) = memberId;
    event->field<bool>(0x91) = sub_09e03a0(anim);
    event->field<bool>(0x90) = false;
    if (sub_09d0780(anim)) {
        event->field<bool>(0x90) = true;
        event->field<BoundFrame>(0x30) = sub_09d07a0(anim);
    }
    return true;
}

// @func 0x003d9540
void sub_03d9540(bool flag, I32 a, I32 b)
{
    PushEventAllocator();
    NetEventCompleteTask* event = AllocateEvent<NetEventCompleteTask>(0x37, 0, false, false);
    event->field<I32>(0x14) = 0;
    I32 time[2];
    sub_03edb40(time, g_15d5d40);
    event->field<I32>(0x14) = (I32)((float)time[0] / 300.0f);
    event->field<bool>(0x18) = flag;
    event->field<I32>(0x1c) = a;
    event->field<I32>(0x20) = b;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d9650
void sub_03d9650(U32 a, U32 b, U32 c, U32 d)
{
    PushEventAllocator();
    NetEventStartNetTask* event = AllocateEvent<NetEventStartNetTask>(0x38, 0, true, false);
    event->field<I16>(0x14) = event->field<I16>(0x16) = event->field<I16>(0x18) = 0;
    event->field<U32>(0x48) = 0;
    sub_03d9760(event, a, b, c, d);
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d9760
void sub_03d9760(void* dest, U32 a, U32 b, U32 c, U32 mode)
{
    NetEventStartNetTask* event = (NetEventStartNetTask*)dest;
    event->field<I16>(0x14) = a;
    event->field<I16>(0x16) = b;
    event->field<I16>(0x18) = c;
    event->field<U32>(0x48) = mode;
    event->field<float>(0x1c) = (float)g_156a480->field_250 / 300.0f;
    memset(&event->field<U8>(0x20), 0, 40);
    U32 index = 0;
    for (U32 i = 0; i < 8 && index < 3; ++i) {
        Unk_NetPlayerTracker* player = sub_03ec900(g_15d5d40, i);
        if (!player || !player->vf_20(false))
            continue;
        if (sub_0384e30(player) || mode) {
            event->field<U32>(0x20 + index*4) = player->vf_00();
            U8* slot = &event->field<U8>(0x40 + index);
            *slot = *((U8*)player + 0x2fc);
            sub_03fec50(slot);
        }
        ++index;
    }
}

// @func 0x003d98c0
void sub_03d98c0()
{
    PushEventAllocator();
    NetEventCoopTeamFailed* event = AllocateEvent<NetEventCoopTeamFailed>(0x3c, 0, false, true);
    memcpy(&event->field<U32>(0x14), g_15d5d40 + 0x5a28, 8);
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d9990
void sub_03d9990(U32 id)
{
    PushEventAllocator();
    NetEventKickGriefer* event = AllocateEvent<NetEventKickGriefer>(0x3b, 0, false, false);
    event->field<U32>(0x14) = id;
    if (sub_03f3780(g_15d5d40))
        event->vf_20(NULL);
    else
        sub_03f7660(g_15d5d40, event);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003d9a70
U32 sub_03d9a70(U32 def, const BoundFrame* frame)
{
    I32 value = -1;
    U32 id = def;
    EntitySpawner* spawner = sub_07a0730(g_1524a70.field_48, def);
    if (spawner && (*(U16*)((U8*)spawner + 0x50) & 0x1000))
        id = sub_07dcc10(def, &value);
    NetEventSpawnEntity* event = AllocateEvent<NetEventSpawnEntity>(0x3e, 0, true, true);
    event->field<U32>(0x14) = id;
    event->field<U32>(0x18) = def;
    event->field<I32>(0x1c) = value;
    new (&event->field<BoundFrame>(0x20)) BoundFrame;
    event->field<bool>(0x80) = frame != NULL;
    if (frame)
        event->field<BoundFrame>(0x20) = *frame;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    return id;
}

// @func 0x003d9ba0
void sub_03d9ba0(U32 memberId, U32 id, U32 def, I32 value, const BoundFrame* frame)
{
    NetEventSpawnEntity* event = AllocateEvent<NetEventSpawnEntity>(0x3e, 0, true, true);
    event->field<U32>(0x14) = id;
    event->field<U32>(0x18) = def;
    event->field<I32>(0x1c) = value;
    new (&event->field<BoundFrame>(0x20)) BoundFrame;
    event->field<bool>(0x80) = frame != NULL;
    if (frame)
        event->field<BoundFrame>(0x20) = *frame;
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
}

// @func 0x003d9c90
void sub_03d9c90(U32 id)
{
    NetEventKillEntity* event = AllocateEvent<NetEventKillEntity>(0x3f, 0, true, true);
    event->field<U32>(0x14) = id;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
}

// @func 0x003d9d40
void sub_03d9d40(U32 memberId, U32 id)
{
    NetEventKillEntity* event = AllocateEvent<NetEventKillEntity>(0x3f, 0, true, true);
    event->field<U32>(0x14) = id;
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
}

// @func 0x003d9df0
void sub_03d9df0(U32 a, U32 b, Unk_AiFrame frame)
{
    NetEventAnimationSync* event = AllocateEvent<NetEventAnimationSync>(0x40, 0, false, false);
    event->field<U32>(0x14) = a;
    event->field<U32>(0x18) = b;
    event->field<I32>(0x1c) = frame.m_value;
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
}

// @func 0x003d9eb0
void sub_03d9eb0(SsInstance* instance, void* data)
{
    if (!sub_0763bc0(instance) || !sub_0763bc0(instance)->m_pOptions ||
        !((U8*)sub_0763bc0(instance)->m_pOptions)[0x30])
        return;
    U32 memberId = (U32)(uintptr_t)data;
    if (sub_0763bc0(instance)->m_pVars) {
        for (I32 i = 0; i < (I32)sub_0763bc0(instance)->m_pVars->m_count; ++i) {
            const Unk_SsVarDecl& var = sub_0763bc0(instance)->m_pVars->m_entries[i];
            if (!(var.m_flags & 1))
                continue;
            U8 kind;
            U32 value;
            switch (var.m_type) {
            case 0xc7cb275c: {
                I32 integer;
                sub_0766130(instance, var.m_name, &integer);
                value = integer;
                kind = 2;
                break;
            }
            case 0xc4ab6121:
                sub_0765d80(instance, var.m_name, &value);
                kind = 1;
                break;
            case 0x0f182ec3:
            case 0xe25b0c72: {
                float number;
                sub_0765f50(instance, var.m_name, &number);
                memcpy(&value, &number, sizeof(value));
                kind = 0;
                break;
            }
            case 0x8b4e76ff: {
                bool flag;
                sub_0766750(instance, var.m_name, &flag);
                value = flag;
                kind = 3;
                break;
            }
            default:
                continue;
            }
            Process* owner = instance->m_pOwnerRec->m_pProcess;
            if (g_177157b | g_177157c)
                CheckProcessAccessConflict(owner);
            if (g_177157d)
                RecordProcessAccess(owner, "", 0, "");
            __builtin_ia32_lfence();
            owner->field_46 = 1;
            __builtin_ia32_sfence();
            if (Unk_NetIsNetGame())
                AddNetSet(kind, owner->field_a8, var.m_name, value, memberId);
        }
    }
    Process* owner = Unk_ProcessFromHandle(instance->m_pOwnerRec, instance->m_ownerPid);
    sub_03da6d0(owner, instance->m_stateId, memberId);
}

// @func 0x003da400
void sub_03da400(U8 kind, U32 name, U32 id, I32 value, U32 memberId)
{
    if (Unk_NetIsNetGame())
        AddNetSet(kind, name, id, value, memberId);
}

// @func 0x003da4b0
void sub_03da4b0(U8 kind, U32 name, U32 id, U8 value, U32 memberId)
{
    if (Unk_NetIsNetGame())
        AddNetSet(kind, name, id, value, memberId);
}

// @func 0x003da560
void sub_03da560(U8 kind, U32 name, U32 id, float value, U32 memberId)
{
    U32 bits;
    memcpy(&bits, &value, sizeof(bits));
    if (Unk_NetIsNetGame())
        AddNetSet(kind, name, id, bits, memberId);
}

// @func 0x003da620
void sub_03da620(U8 kind, U32 name, U32 id, U32 value, U32 memberId)
{
    if (Unk_NetIsNetGame())
        AddNetSet(kind, name, id, value, memberId);
}

// @func 0x003da6d0
void sub_03da6d0(Process* process, U32 state, U32 memberId)
{
    sub_03d8a70();
    NetEventNetGo* event = AllocateEvent<NetEventNetGo>(0x4b, 0, true, true);
    if (process)
        event->field<U32>(0x14) = process->field_a8;
    else
        RECON_ASSERT(false, "pProcess", NET_EVENT_FILE, "NetEventNetGo", 0xaed);
    event->field<U32>(0x18) = state;
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
}

// @func 0x003da7d0
void sub_03da7d0(U32 id)
{
    sub_0777980(&g_1642b90, sub_03d9eb0, (void*)(uintptr_t)id);
}

// @func 0x003da7f0
void sub_03da7f0(NdGameObject* object, U32 memberId)
{
    PushEventAllocator();
    NetEventTransferOwnership* event = AllocateEvent<NetEventTransferOwnership>(0x49, 0, true, false);
    if (object) {
        event->field<U32>(0x14) = *(U32*)((U8*)object + 0xa8);
        Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, memberId);
        typedef Unk_NetPlayerTracker* (*Owner)(NdGameObject*);
        if (player != Unk_NetVSlot<Owner>(object, 0x4b8)(object)) {
            event->field<U32>(0x18) = memberId;
            sub_03f6e70(g_15d5d40, event);
            event->vf_20(NULL);
        }
    }
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003da900
void sub_03da900(NdGameObject* object, U32 memberId)
{
    PushEventAllocator();
    NetEventDenyOwnershipRequest* event = AllocateEvent<NetEventDenyOwnershipRequest>(0x4a, 0, true, false);
    if (object) {
        event->field<U32>(0x14) = *(U32*)((U8*)object + 0xa8);
        sub_03f72e0(g_15d5d40, event, memberId);
    }
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003da9e0
void sub_03da9e0(NdGameObject* object)
{
    PushEventAllocator();
    NetEventRequestOwnership* event = AllocateEvent<NetEventRequestOwnership>(0x48, 0, true, false);
    if (object) {
        event->field<U32>(0x14) = *(U32*)((U8*)object + 0xa8);
        Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
        typedef Unk_NetPlayerTracker* (*Owner)(NdGameObject*);
        if (me != Unk_NetVSlot<Owner>(object, 0x4b8)(object)) {
            event->field<U32>(0x18) = me->vf_00();
            sub_03f74c0(g_15d5d40, event, object);
            event->vf_20(NULL);
        }
    }
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003daaf0
void sub_03daaf0()
{
    // Single ret. Signature unresolved.
}

// @func 0x003dab00
void sub_03dab00(Process* process, U32 state)
{
    sub_03d8a70();
    NetEventNetGo* event = AllocateEvent<NetEventNetGo>(0x4b, 0, true, true);
    if (process)
        event->field<U32>(0x14) = process->field_a8;
    else
        RECON_ASSERT(false, "pProcess", NET_EVENT_FILE, "NetEventNetGo", 0xaed);
    event->field<U32>(0x18) = state;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
}

// @func 0x003dac00
void NetEventClientNetGo(Process* process, U32 state, U32 newState, U32 name, I32 value)
{
    struct NetEventClientNetGo* event = AllocateEvent<struct NetEventClientNetGo>(0x58, 0, true, true);
    if (process)
        event->field<U32>(0x14) = process->field_a8;
    else
        RECON_ASSERT(false, "pProcess", NET_EVENT_FILE, "NetEventClientNetGo", 0xb2e);
    event->field<U32>(0x18) = newState;
    event->field<U32>(0x1c) = state;
    event->field<U32>(0x20) = name;
    event->field<I32>(0x24) = value;
    if (sub_03f3780(g_15d5d40))
        event->vf_20(NULL);
    else
        sub_03f7660(g_15d5d40, event);
    ReleaseEvent(event);
}

// @func 0x003dad30
void sub_03dad30(U8 kind, U32 name, U32 id, U32 value, U32 memberId)
{
    AddNetSet(kind, name, id, value, memberId);
}

// @func 0x003dadd0
void sub_03dadd0(void*, U32 a, U32 b, I32 value, U32 memberId)
{
    if (!Unk_NetIsNetGame())
        return;
    NetEventNetSet* event = AllocateEvent<NetEventNetSet>(0x56, 0, true, true);
    event->field<U8>(0x14) = 2;
    event->field<U32>(0x18) = a;
    event->field<U32>(0x1c) = b;
    event->field<I32>(0x20) = value;
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
}

// @func 0x003daeb0
void sub_03daeb0(I32 count, Unk_NetSetParam** params, U32 memberId)
{
    if (!Unk_NetIsNetGame())
        return;
    NetEventNetSetMulti* event = AllocateEvent<NetEventNetSetMulti>(0x57, 0, false, true);
    event->field<I32>(0x14) = count;
    for (I32 i = 0; i < count; ++i) {
        event->field<U32>(0x68 + 4*i) = params[i]->field_08;
        event->field<U32>(0xa8 + 4*i) = params[i]->field_0c;
        event->field<U8>(0x18 + i) = params[i]->kind;
        event->field<U32>(0x28 + 4*i) = params[i]->field_04;
    }
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
}

// @func 0x003dafb0
void sub_03dafb0(U32 memberId)
{
    Unk_NetSetParam* batch[16];
    I32 count = 0;
    for (I32 i = 0; i < g_15d1270; ++i) {
        if (g_15cc270[i].memberId != memberId)
            continue;
        batch[count++] = &g_15cc270[i];
        if (count == 16) {
            sub_03daeb0(count, batch, memberId);
            count = 0;
        }
    }
    if (count > 0)   // signed: jle 0x3db02e
        sub_03daeb0(count, batch, memberId);
}

// @func 0x003db060
void sub_03db060(U32 kind, I32 value)
{
    if (((U8*)g_156a488)[0x2e3d])
        return;
    NetEventDebug* event = AllocateEvent<NetEventDebug>(0x55, 0, true, true);
    event->field<U32>(0x14) = kind;
    event->field<I32>(0x18) = value;
    event->field<U32>(0x1c) = *(U32*)(g_15c2aa0 + 0x10);
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
}

// @func 0x003db140
void sub_03db140(U32 memberId, U32 index, I32 delta)
{
    Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, memberId);
    if (!player)
        return;
    NetEventNpdStat* event = AllocateEvent<NetEventNpdStat>(0x54, 0, false, false);
    event->field<U8>(0x14) = *((U8*)player + 0x1e4);
    event->field<U32>(0x18) = index;
    event->field<I32>(0x1c) = delta;
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
}

// @func 0x003db220
void sub_03db220()
{
    NetEventLog();
    if (!GetMeNetPlayerTracker(g_15d5d40, 0))
        return;
    NetEventLog();
    NetEventLateJoinSyncDone* event = AllocateEvent<NetEventLateJoinSyncDone>(0x59, 0, false, false);
    event->field<U32>(0x14) = GetMeNetPlayerTracker(g_15d5d40, 0)->vf_00();
    GetMeNetPlayerTracker(g_15d5d40, 0)->field_511 = 1;
    *(float*)(g_15d5d40 + 0x28) = sub_03ff560(g_15d5d40, 0);
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
}

// @func 0x003db340
void sub_03db340(U32 memberId)
{
    NetEventLog();
    NetEventLateJoinSyncDoneHost* event = AllocateEvent<NetEventLateJoinSyncDoneHost>(0x5a, 0, false, false);
    sub_03f72e0(g_15d5d40, event, memberId);
    ReleaseEvent(event);
}

// @func 0x003db400
void sub_03db400(Process* source, const void* data, const U32* frame, U32 color)
{
    if (!Unk_NetIsNetGame())
        return;
    Character* character = sub_0095be0(source);
    if (character && !(*(U64*)((U8*)character + 0xcd0) & 0x4000))
        return;
    if (source->field_30 == 0xf2c86c22)
        return;
    PushEventAllocator();
    NetEventDebugCaption* event = AllocateEvent<NetEventDebugCaption>(0x5d, 0, true, false);
    event->field<U32>(0x18) = *frame;
    event->field<U32>(0x1c) = color;
    memcpy(&event->field<U8>(0x20), data, 32);
    Unk_NetPlayerTracker* player = sub_03f4800(g_15d5d40, source);
    event->field<U32>(0x14) = player ? player->vf_00() : source->field_a8;
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003db550
void sub_03db550(U32 level)
{
    PushEventAllocator();
    NetEventSetTension* event = AllocateEvent<NetEventSetTension>(0x62, 0, true, false);
    event->field<U32>(0x14) = level;
    sub_03f6e70(g_15d5d40, event);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003db610
void sub_03db610(U32 id, const Unk_Vec4& pos, float a, float b, I32 c, I32 d, I32 e)
{
    if (!sub_0418770(g_15dee08))
        return;
    PushEventAllocator();
    NetEventAddRespawnWeightPoint* event = AllocateEvent<NetEventAddRespawnWeightPoint>(0x74, 0, true, false);
    memset(&event->field<U8>(0x20), 0, 0x40);
    event->field<U32>(0x20) = id;
    event->field<Unk_Vec4>(0x30) = pos;
    event->field<float>(0x40) = a;
    event->field<float>(0x44) = b;
    event->field<I32>(0x48) = c;
    event->field<I32>(0x4c) = d;
    event->field<I32>(0x50) = e;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003db750
void sub_03db750(U32 id)
{
    if (!sub_0418770(g_15dee08))
        return;
    PushEventAllocator();
    NetEventClearRespawnWeightPoint* event = AllocateEvent<NetEventClearRespawnWeightPoint>(0x75, 0, true, false);
    event->field<U32>(0x14) = id;
    sub_03f6e70(g_15d5d40, event);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003db830
void sub_03db830(U32 memberId)
{
    if (!sub_0418770(g_15dee08))
        return;
    PushEventAllocator();
    NetEventSyncRespawns* event = AllocateEvent<NetEventSyncRespawns>(0x76, 0, true, false);
    memset(&event->field<U8>(0x20), 0, 0x300);
    sub_03f6ca0(g_15d5d40, &event->field<U8>(0x20));
    sub_03f72e0(g_15d5d40, event, memberId);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003db940
void sub_03db940(U32 memberId)
{
    if (!sub_0418770(g_15dee08))
        return;
    PushEventAllocator();
    NetEventSyncScriptMinRespawnWaitTimes* event = AllocateEvent<NetEventSyncScriptMinRespawnWaitTimes>(0x77, 0, true, false);
    memset(&event->field<U8>(0x14), 0, 10);
    sub_03f6cf0(g_15d5d40, &event->field<U8>(0x14));
    sub_03f6e40(g_15d5d40, &event->field<U16>(0x1c));
    if (memberId == 0xffffffff)
        sub_03f6e70(g_15d5d40, event);
    else
        sub_03f72e0(g_15d5d40, event, memberId);
    event->vf_20(NULL);
    ReleaseEvent(event);
    PopAllocator();
}

// @func 0x003dba60
Unk_NetEvent* CreateNetEventByType(U8 type)
{
    switch (type) {
    case 0x00: return (Unk_NetEvent*)AllocateEvent<NetEventStartConnection>(0x00, 0, false, false);
    case 0x01: return (Unk_NetEvent*)AllocateEvent<NetEventConnectionDone>(0x01, 0, false, false);
    case 0x02: {
        auto* event = AllocateEvent<NetEventLoadLevel>(0x02, 0, false, false);
        memset(&event->field<U8>(0x14), 0, 8);
        event->field<I32>(0x20) = 0;
        sub_03eb630(&event->field<U8>(0x24));
        memset(&event->field<U8>(0x38), 0, 0x28);
        event->field<U32>(0x3c) = 0xc0000000;
        return (Unk_NetEvent*)event;
    }
    case 0x03: {
        auto* event = AllocateEvent<NetEventReadyToStart>(0x03, 0, false, false);
        event->field<U32>(0x14) = 0;
        event->field<bool>(0x18) = false;
        if (Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0))
            event->field<U32>(0x14) = *(U32*)((U8*)me + 0x1e0);
        return (Unk_NetEvent*)event;
    }
    case 0x04: {
        auto* event = AllocateEvent<NetEventStartGame>(0x04, 0, false, false);
        event->field<U32>(0x14) = 0;
        event->field<bool>(0x18) = false;
        return (Unk_NetEvent*)event;
    }
    case 0x05: {
        auto* event = AllocateEvent<NetEventEndGame>(0x05, 0, false, false);
        memset(&event->field<U8>(0x14), 0, 8);
        event->field<I32>(0x1c) = -1;
        return (Unk_NetEvent*)event;
    }
    case 0x06: {
        auto* event = AllocateEvent<NetEventEndRound>(0x06, 0, false, false);
        event->field<I32>(0x14) = -1;
        event->field<I32>(0x18) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x07: return ConstructEvent(0x120, 16, sub_0429370);
    case 0x08: return ConstructEvent(0x60, 16, sub_042aa90);
    case 0x09: return ConstructEvent(0x18, 8, sub_042b460);
    case 0x0a: return ConstructEvent(0x50, 16, sub_042b650);
    case 0x0b: return ConstructEvent(0x140, 16, sub_042bdb0);
    case 0x0c: return ConstructEvent(0x20, 8, sub_042cfc0);
    case 0x0d: return ConstructEvent(0x380, 16, sub_04251d0);
    case 0x0e: return ConstructEvent(0x140, 16, sub_0426190);
    case 0x0f: return ConstructEvent(0x90, 16, sub_042e5b0);
    case 0x10: return ConstructEvent(0x50, 16, sub_042f8a0);
    case 0x11: return ConstructEvent(0x70, 16, sub_042d450);
    case 0x12: {
        auto* event = AllocateEvent<NetEventAssignTeam>(0x12, 0, false, false);
        event->field<U32>(0x14) = 0;
        event->field<bool>(0x18) = false;
        event->field<bool>(0x190) = false;
        memset(&event->field<U8>(0x19), 0, 8);
        memset(&event->field<U8>(0x24), 0, 0x150);
        return (Unk_NetEvent*)event;
    }
    case 0x13: return (Unk_NetEvent*)AllocateEvent<NetEventAssignTeamDesc>(0x13, 0, false, false);
    case 0x14: {
        auto* event = AllocateEvent<NetEventAssignTeamDone>(0x14, 0, false, false);
        event->field<I32>(0x14) = -1;
        return (Unk_NetEvent*)event;
    }
    case 0x15: return ConstructEvent(0x20, 8, sub_041cfe0);
    case 0x16: return ConstructEvent(0x28, 8, sub_041c570);
    case 0x17: return ConstructEvent(0x38, 8, sub_041c9d0);
    case 0x18: return ConstructEvent(0x28, 8, sub_041d7c0);
    case 0x19: return ConstructEvent(0x20, 8, sub_041dc90);
    case 0x1a: return ConstructEvent(0x70, 16, sub_041e030);
    case 0x1b: return ConstructEvent(0x18, 8, sub_041eee0);
    case 0x1c: return ConstructEvent(0x20, 8, sub_041f060);
    case 0x1d: return ConstructEvent(0xb0, 16, sub_0433a30);
    case 0x1e: return ConstructEvent(0x20, 8, sub_0434570);
    case 0x1f: return ConstructEvent(0x30, 8, sub_041f470);
    case 0x20: return ConstructEvent(0x20, 8, sub_041fa00);
    case 0x21: return ConstructEvent(0x28, 8, sub_041fe40);
    case 0x22: return ConstructEvent(0x20, 8, sub_0420140);
    case 0x23: return ConstructEvent(0x20, 16, sub_0420320);
    case 0x24: return ConstructEvent(0xa0, 16, sub_0420640);
    case 0x25: return ConstructEvent(0x80, 16, sub_04213f0);
    case 0x26: return ConstructEvent(0x50, 16, sub_04271e0);
    case 0x27: return ConstructEvent(0x20, 8, sub_0426cb0);
    case 0x28: return ConstructEvent(0x50, 16, sub_0431cd0);
    case 0x29: return ConstructEvent(0x90, 16, sub_0432460);
    case 0x2a: return ConstructEvent(0x60, 16, sub_04328d0);
    case 0x2b: return ConstructEvent(0xa0, 16, sub_04330b0);
    case 0x2c: return ConstructEvent(0xd0, 8, sub_0434990);
    case 0x2d: {
        auto* event = AllocateEvent<NetEventMessage>(0x2d, 0, false, false);
        event->field<U8*>(0x18) = NULL;
        return (Unk_NetEvent*)event;
    }
    case 0x2e: {
        auto* event = AllocateEvent<NetEventEvent>(0x2e, 0, false, true);
        event->field<Unk_ProcessHandleRec*>(0x18) = NULL;
        event->field<U32>(0x20) = event->field<U32>(0x28) = event->field<U32>(0x2c) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x2f: return ConstructEvent(0x20, 8, sub_0415290);
    case 0x30: return ConstructEvent(0x28, 8, sub_0415950);
    case 0x31: return ConstructEvent(0x28, 8, sub_0415e10);
    case 0x32: return (Unk_NetEvent*)AllocateEvent<NetEventPlayVox>(0x32, 2, true, true);
    case 0x33: {
        auto* event = AllocateEvent<NetEventSimpleSnapshot>(0x33, 2, true, true);
        new (&event->field<BoundFrame>(0x20)) BoundFrame;
        return (Unk_NetEvent*)event;
    }
    case 0x34: {
        auto* event = AllocateEvent<NetEventSimpleSnapshotPhysFx>(0x34, 2, true, true);
        memset(&event->field<U8>(0x18), 0, 12);
        memset(&event->field<U8>(0x30), 0, 24);
        return (Unk_NetEvent*)event;
    }
    case 0x35: {
        Unk_AllocContext context = { 0x14 };
        void* memory = ::operator new(0x20, &context, 8);
        sub_0426fd0(memory, 0, -1);
        return (Unk_NetEvent*)memory;
    }
    case 0x36: return ConstructEvent(0x50, 16, sub_0435a70);
    case 0x37: {
        auto* event = AllocateEvent<NetEventCompleteTask>(0x37, 0, false, false);
        event->field<I32>(0x14) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x38: {
        auto* event = AllocateEvent<NetEventStartNetTask>(0x38, 0, true, false);
        event->field<I16>(0x14) = event->field<I16>(0x16) = event->field<I16>(0x18) = 0;
        event->field<U32>(0x48) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x39: return ConstructEvent(0x38, 8, sub_0436060);
    case 0x3a: return ConstructEvent(0x28, 8, sub_0436800);
    case 0x3b: return (Unk_NetEvent*)AllocateEvent<NetEventKickGriefer>(0x3b, 0, false, false);
    case 0x3c: return (Unk_NetEvent*)AllocateEvent<NetEventCoopTeamFailed>(0x3c, 0, false, true);
    case 0x3d: return ConstructEvent(0x20, 8, sub_041d480);
    case 0x3e: {
        auto* event = AllocateEvent<NetEventSpawnEntity>(0x3e, 0, true, true);
        event->field<U32>(0x14) = 0;
        new (&event->field<BoundFrame>(0x20)) BoundFrame;
        return (Unk_NetEvent*)event;
    }
    case 0x3f: {
        auto* event = AllocateEvent<NetEventKillEntity>(0x3f, 0, true, true);
        event->field<U32>(0x14) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x40: {
        auto* event = AllocateEvent<NetEventAnimationSync>(0x40, 0, true, true);
        event->field<U32>(0x14) = event->field<U32>(0x1c) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x41: return ConstructEvent(0x20, 8, sub_0436c50);
    case 0x42: return ConstructEvent(0x18, 8, sub_0436d70);
    case 0x43: return ConstructEvent(0x820, 16, sub_0421680);
    case 0x44: return ConstructEvent(0x98, 8, sub_0422250);
    case 0x45: return ConstructEvent(0x418, 8, sub_0430420);
    case 0x46: return ConstructEvent(0x60, 8, sub_0433610);
    case 0x47: return ConstructEvent(0x3b0, 16, sub_0437020);
    case 0x48: return (Unk_NetEvent*)AllocateEvent<NetEventRequestOwnership>(0x48, 0, true, false);
    case 0x49: return (Unk_NetEvent*)AllocateEvent<NetEventTransferOwnership>(0x49, 0, true, false);
    case 0x4a: return (Unk_NetEvent*)AllocateEvent<NetEventDenyOwnershipRequest>(0x4a, 0, true, false);
    case 0x4b: {
        auto* event = AllocateEvent<NetEventNetGo>(0x4b, 0, true, true);
        memset(&event->field<U8>(0x14), 0, 8);
        return (Unk_NetEvent*)event;
    }
    case 0x4c: return ConstructEvent(0x20, 8, sub_04376f0);
    case 0x4d: return ConstructEvent(0x120, 16, sub_041ab70);
    case 0x4e: return ConstructEvent(0x28, 8, sub_041b910);
    case 0x4f: return ConstructEvent(0x40, 8, sub_04199c0);
    case 0x50: return ConstructEvent(0x28, 8, sub_041a4c0);
    case 0x51: return ConstructEvent(0x20, 8, sub_041a850);
    case 0x52: return ConstructEvent(0x20, 8, sub_041bd20);
    case 0x53: return ConstructEvent(0x20, 8, sub_041c1c0);
    case 0x54: return (Unk_NetEvent*)AllocateEvent<NetEventNpdStat>(0x54, 0, false, false);
    case 0x55: {
        auto* event = AllocateEvent<NetEventDebug>(0x55, 0, true, true);
        event->field<U32>(0x1c) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x56: {
        auto* event = AllocateEvent<NetEventNetSet>(0x56, 0, false, true);
        event->field<U32>(0x18) = event->field<U32>(0x1c) = event->field<U32>(0x20) = 0;
        event->field<U8>(0x14) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x57: {
        auto* event = AllocateEvent<NetEventNetSetMulti>(0x57, 0, false, true);
        event->field<I32>(0x14) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x58: {
        auto* event = AllocateEvent<struct NetEventClientNetGo>(0x58, 0, true, true);
        memset(&event->field<U8>(0x14), 0, 8);
        return (Unk_NetEvent*)event;
    }
    case 0x59: return (Unk_NetEvent*)AllocateEvent<NetEventLateJoinSyncDone>(0x59, 0, false, false);
    case 0x5a: return (Unk_NetEvent*)AllocateEvent<NetEventLateJoinSyncDoneHost>(0x5a, 0, false, false);
    case 0x5b: {
        auto* event = AllocateEvent<NetEventPhaseSnapshot>(0x5b, 2, true, true);
        new (&event->field<BoundFrame>(0x30)) BoundFrame;
        return (Unk_NetEvent*)event;
    }
    case 0x5c: return ConstructEvent(0x40, 8, sub_0437a70);
    case 0x5d: {
        auto* event = AllocateEvent<NetEventDebugCaption>(0x5d, 0, true, false);
        event->field<I32>(0x18) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x5e: return ConstructEvent(0x50, 16, sub_0427b70);
    case 0x5f: return ConstructEvent(0x50, 16, sub_0428180);
    case 0x60: return ConstructEvent(0x20, 8, sub_0428660);
    case 0x61: return ConstructEvent(0x60, 8, sub_04289a0);
    case 0x62: {
        auto* event = AllocateEvent<NetEventSetTension>(0x62, 0, true, false);
        event->field<U32>(0x14) = 2;
        return (Unk_NetEvent*)event;
    }
    case 0x63: return ConstructEvent(0x40, 16, sub_0428cf0);
    case 0x64: return ConstructEvent(0x28, 8, sub_04226c0);
    case 0x65: return ConstructEvent(0x20, 8, sub_0422c20);
    case 0x66: return ConstructEvent(0x30, 8, sub_0437f00);
    case 0x67: return ConstructEvent(0x20, 8, sub_0438270);
    case 0x68: return ConstructEvent(0x20, 8, sub_0438680);
    case 0x69: return ConstructEvent(0x20, 16, sub_04388c0);
    case 0x6a: return ConstructEvent(0x18, 8, sub_0438cb0);
    case 0x6b: return ConstructEvent(0x60, 16, sub_0428fb0);
    case 0x6c: return ConstructEvent(0x18, 8, sub_04308c0);
    case 0x6d: return ConstructEvent(0x90, 16, sub_0430a10);
    case 0x6e: return ConstructEvent(0x20, 16, sub_0430f90);
    case 0x6f: return ConstructEvent(0x30, 16, sub_0431270);
    case 0x70: return ConstructEvent(0x20, 16, sub_0431920);
    case 0x71: return ConstructEvent(0x40, 8, sub_0439140);
    case 0x72: return ConstructEvent(0x60, 16, sub_042a180);
    case 0x73: return ConstructEvent(0x40, 16, sub_04394c0);
    case 0x74: {
        auto* event = AllocateEvent<NetEventAddRespawnWeightPoint>(0x74, 0, true, false);
        memset(&event->field<U8>(0x20), 0, 0x40);
        return (Unk_NetEvent*)event;
    }
    case 0x75: {
        auto* event = AllocateEvent<NetEventClearRespawnWeightPoint>(0x75, 0, true, false);
        event->field<U32>(0x14) = 0;
        return (Unk_NetEvent*)event;
    }
    case 0x76: {
        auto* event = AllocateEvent<NetEventSyncRespawns>(0x76, 0, true, false);
        memset(&event->field<U8>(0x20), 0, 0x300);
        return (Unk_NetEvent*)event;
    }
    case 0x77: {
        auto* event = AllocateEvent<NetEventSyncScriptMinRespawnWaitTimes>(0x77, 0, true, false);
        memset(&event->field<U8>(0x14), 0, 10);
        return (Unk_NetEvent*)event;
    }
    default:
        RECON_ASSERT(false, "false", NET_EVENT_FILE, "CreateNetEventByType", 0xec3);
        return NULL;
    }
}

// @func 0x003dd720
const char* sub_03dd720(U32 type)
{
    return g_14b1150[type];
}

// @func 0x003dd730
Unk_NetEventStats::Unk_NetEventStats()
{
    vf_00();
}

// @func 0x003dd780
void Unk_NetEventStats::vf_00()
{
    memset(count, 0, sizeof(count));
    memset(total, 0, sizeof(total));
    memset(maximum, 0, sizeof(maximum));
    memset(minimum, 0xff, sizeof(minimum));
}

// @func 0x003dd7c0
void Unk_NetEventStats::vf_08(I32 type, U32 size)
{
    ++count[type];
    total[type] += size;
    if (maximum[type] < size)
        maximum[type] = size;
    if (minimum[type] > size)
        minimum[type] = size;
}

// @func 0x003dd7f0
void Unk_NetEventStats::vf_10()
{
    I32 time[2];
    sub_03edb40(time, g_15d5d40);
    for (int i = 0; i < 5; ++i)
        NetEventLog();
    for (int i = 0; i < 120; ++i)
        if (total[i])
            NetEventLog();
    for (int i = 0; i < 3; ++i)
        NetEventLog();
}

// Type 0x00, vtable 0x14b1540.
// @func 0x003dd930 sym=_ZN23NetEventStartConnectionD2Ev
// @func 0x003dd940 sym=_ZN23NetEventStartConnectionD0Ev
NetEventStartConnection::~NetEventStartConnection()
{
}

// @func 0x003dd950
void NetEventStartConnection::vf_10(Unk_BitStream* bs)
{
}

// @func 0x003dd960
void NetEventStartConnection::vf_18(Unk_BitStream* bs)
{
}

// @func 0x003dd970
void NetEventStartConnection::vf_20(Unk_NetEventConnection* conn)
{
    if (g_151f734[0x1d])
        NetEventLog();
    sub_03affd0();
}

// @func 0x003dd9b0
bool Unk_GameNetEvent::vf_38()
{
    return false;
}

// @func 0x003dd9c0
bool Unk_GameNetEvent::vf_40()
{
    return true;
}

// Type 0x01, vtable 0x14b1598.
// @func 0x003dd9d0 sym=_ZN22NetEventConnectionDoneD2Ev
// @func 0x003dd9e0 sym=_ZN22NetEventConnectionDoneD0Ev
NetEventConnectionDone::~NetEventConnectionDone()
{
}

// @func 0x003dd9f0
void NetEventConnectionDone::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff920(&field<bool>(0x14));
    bs->sub_0bff9e0(&field<I32>(0x18));
    bs->sub_0bff9e0(&field<I32>(0x1c));
}

// @func 0x003dda30
void NetEventConnectionDone::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(field<bool>(0x14));
    bs->sub_0bfedb0(field<I32>(0x18));
    bs->sub_0bfedb0(field<I32>(0x1c));
}

// @func 0x003dda70
void NetEventConnectionDone::vf_20(Unk_NetEventConnection* conn)
{
    if (g_151f734[0x1d])
        NetEventLog();
    sub_03b0020(field<bool>(0x14), field<I32>(0x18), field<I32>(0x1c));
}

// Type 0x02, vtable 0x14b15f0.
// @func 0x003ddac0 sym=_ZN17NetEventLoadLevelD2Ev
// @func 0x003ddad0 sym=_ZN17NetEventLoadLevelD0Ev
NetEventLoadLevel::~NetEventLoadLevel()
{
}

// @func 0x003ddae0
void NetEventLoadLevel::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&field<U32>(0x14));
    bs->sub_0bff9e0(&field<I32>(0x24));
    bs->sub_0bff9e0(&field<I32>(0x28));
    bs->sub_0bff9e0(&field<I32>(0x2c));
    bs->sub_0bff920(&field<bool>(0x30));
    bs->sub_0bff940(&field<U8>(0x31));
    bs->sub_0bff920(&field<bool>(0x32));
    bs->sub_0bff9e0(&field<I32>(0x34));
    bs->sub_0bff9e0(&field<I32>(0x18));
    bs->sub_0bff9e0(&field<I32>(0x1c));
    bs->sub_0bff9e0(&field<I32>(0x20));
    bs->sub_0bffb70(&field<U32>(0x38));
    bs->sub_0bffb70(&field<U32>(0x3c));
    bs->sub_0bff9e0(&field<I32>(0x40));
    // Q14: Use this loop form to match the index and address calculation.
    for (ptrdiff_t i = 0; i < field<I32>(0x40); ++i) {
        bs->sub_0bff9e0(&field<I32>(0x44 + i * 4));
    }
}

// @func 0x003ddbf0
void NetEventLoadLevel::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfeb40(field<U32>(0x14));
    bs->sub_0bfedb0(field<I32>(0x24));
    bs->sub_0bfedb0(field<I32>(0x28));
    bs->sub_0bfedb0(field<I32>(0x2c));
    bs->sub_0bfe6b0(field<bool>(0x30));
    bs->sub_0bfe770(field<U8>(0x31));
    bs->sub_0bfe6b0(field<bool>(0x32));
    bs->sub_0bfedb0(field<I32>(0x34));
    bs->sub_0bfedb0(field<I32>(0x18));
    bs->sub_0bfedb0(field<I32>(0x1c));
    bs->sub_0bfedb0(field<I32>(0x20));
    bs->sub_0bff910((const I32*)&field<U32>(0x38));
    bs->sub_0bff910((const I32*)&field<U32>(0x3c));
    bs->sub_0bfedb0(field<I32>(0x40));
    // Q14: Use this loop form to match the index and address calculation.
    for (ptrdiff_t i = 0; i < field<I32>(0x40); ++i) {
        bs->sub_0bfedb0(field<I32>(0x44 + i * 4));
    }
}

// @func 0x003ddcf0
void NetEventLoadLevel::vf_20(Unk_NetEventConnection* conn)
{
    if (g_151f734[0x1d])
        NetEventLog();
    Unk_MatchSession1af4() = 1;
    sub_03ec570(g_15d5d40, field<I16>(0x14), &field<U8>(0x24), 12);
    sub_03f8cd0(g_15d5d40, field<I32>(0x18), field<I32>(0x1c));
    *(I32*)(g_15d5d40 + 0x5794) = field<I32>(0x3c);
    sub_03f9510(g_15d5d40, field<I32>(0x40), &field<I32>(0x44));
    *(I32*)(g_15d5d40 + 0x5764) = field<I32>(0x20);
    *(I32*)(g_15c34c8 + 0x1c) = field<I32>(0x38);
    U8* settings = (U8*)sub_03ee260(g_15d5d40);
    if (settings && settings[0x51]) {
        for (U32 i = 0; i < 8; ++i) {
            if (Unk_NetPlayerTracker* player = sub_03ec900(g_15d5d40, i)) {
                sub_0382380(player, 0, -1, 0);
                sub_0382380(player, 1, -1, 0);
            }
        }
    }
    if (g_151f734[0x1d]) {
        I32* count = sub_03eda90(g_15d5d40);
        if (!count)
            return;
        for (I32 i = 0; i < *count; ++i) {
            if (i == field<I32>(0x18)) {
                NetEventLog();
            } else {
                for (I32 j = 0; j < field<I32>(0x40); ++j)
                    if (field<I32>(0x44 + 4*j) == i)
                        NetEventLog();
            }
        }
    }
}

// Type 0x03, vtable 0x14b1648.
// @func 0x003de080 sym=_ZN20NetEventReadyToStartD2Ev
// @func 0x003de090 sym=_ZN20NetEventReadyToStartD0Ev
NetEventReadyToStart::~NetEventReadyToStart()
{
}

// @func 0x003de0a0
void NetEventReadyToStart::vf_10(Unk_BitStream* bs)
{
    field<U32>(0x14) = bs->sub_0bfe560(12);
    bs->sub_0bff920(&field<bool>(0x18));
}

// @func 0x003de0d0
void NetEventReadyToStart::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field<U32>(0x14), 12, true);
    bs->sub_0bfe6b0(field<bool>(0x18));
}

// @func 0x003de110
void NetEventReadyToStart::vf_20(Unk_NetEventConnection* conn)
{
    sub_0c84ff0(0x16, 6);
    sub_0c84ff0(0x16, 0);
    bool found = false;
    for (U32 i = 0; i < 8; ++i) {
        U8* player = (U8*)sub_03ec900(g_15d5d40, i);
        if (*(U32*)(player + 0x1e0) != field<U32>(0x14))
            continue;
        player[field<bool>(0x18) ? 0x50c : 0x50d] = 1;
        found = true;
        if (g_151f734[0x1d])
            NetEventLog();
    }
    if (!found) {
        NetEventLog();
        for (U32 i = 0; i < 8; ++i) {
            if (sub_03ec900(g_15d5d40, i)) {
                NetEventLog();
                NetEventLog();
            }
        }
        NetEventLog();
        for (I32 i = 0; i < (I32)g_151dc30.sub_09a0c60(); ++i)
            if (g_151dc30.GetMemberByIndex(i))
                NetEventLog();
    }
    if (sub_03f3780(g_15d5d40))
        sub_03f6e70(g_15d5d40, this);
}

// Type 0x04, vtable 0x14b16a0.
// @func 0x003de2e0 sym=_ZN17NetEventStartGameD2Ev
// @func 0x003de2f0 sym=_ZN17NetEventStartGameD0Ev
NetEventStartGame::~NetEventStartGame()
{
}

// @func 0x003de300
void NetEventStartGame::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bffb70(&field<U32>(0x14));
    bs->sub_0bff920(&field<bool>(0x18));
}

// @func 0x003de330
void NetEventStartGame::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bff910((const I32*)&field<U32>(0x14));
    bs->sub_0bfe6b0(field<bool>(0x18));
}

// @func 0x003de360
void NetEventStartGame::vf_20(Unk_NetEventConnection* conn)
{
    *(U32*)(g_151f734 + 0xc0) = 0xffffffff;
    if (g_151f734[0x1d])
        NetEventLog();
    Unk_BoxedValue frame = { field<U32>(0x14), 0, 2 };
    Unk_BoxedValue b = {}, c = {}, d = {}, result;
    sub_0a71ca0(&result, NULL, 0, 0x6ba8328a, g_164a9c8.m_pRec, g_164a9c8.m_id,
                &frame, &b, &c, &d);
    if (field<bool>(0x18)) {
        Unk_BoxedValue a = {}, e = {}, f = {}, g = {};
        sub_0777390(&g_1642b90, 0xfe47bb9e, &a, &e, &f, &g);
    }
}

// Type 0x05, vtable 0x14b16f8.
// @func 0x003de4a0 sym=_ZN15NetEventEndGameD2Ev
// @func 0x003de4b0 sym=_ZN15NetEventEndGameD0Ev
NetEventEndGame::~NetEventEndGame()
{
}

// @func 0x003de4c0
void NetEventEndGame::vf_10(Unk_BitStream* bs)
{
    U8 value;
    bs->sub_0bff940(&value);
    field<U32>(0x14) = value;
    bs->sub_0bffb70(&field<U32>(0x18));
    bs->sub_0bff9e0(&field<I32>(0x1c));
}

// @func 0x003de510
void NetEventEndGame::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe770(field<U8>(0x14));
    bs->sub_0bff910((const I32*)&field<U32>(0x18));
    bs->sub_0bfedb0(field<I32>(0x1c));
}

// @func 0x003de550
void NetEventEndGame::vf_20(Unk_NetEventConnection* conn)
{
    if (g_151f734[0x1d])
        NetEventLog();
    if (sub_0314600(g_158d680)) {
        struct EndMessage {
            U32 memberId;
            U32 pad;
            U64 session;
        } message;
        message.memberId = g_151dc30.sub_09a02c0()->field_e8;
        message.session = Unk_NetInfo160();
        sub_03d8760(g_151dc30.sub_099ff80()->field_e8, 0x105, &message, sizeof(message));
        if (sub_0418450(g_15dee08)) {
            sub_03c1870();
            sub_0418460(g_15dee08, 1);
            if (sub_03fb450(g_15d5d40, sub_03fb380(g_15d5d40)) &&
                sub_03fb450(g_15d5d40, sub_03fb380(g_15d5d40))[0x5d]) {
                NetEventLog();
                sub_03afcc0(0x14, "NET_SM_START_MATCHMAKING");
            } else {
                NetEventLog();
                sub_03afcc0(0x12, "NET_SM_CLIENT_LOBBY");
            }
        }
        return;
    }
    for (U32 i = 0; i < 8; ++i) {
        Unk_NetPlayerTracker* player = sub_03ec900(g_15d5d40, i);
        if (player && player->vf_20(false)) {
            U32 stat = player->field_214 == field<I32>(0x1c) ? 0xa12ddaf4 : 0x46ea25e9;
            sub_03cc4f0(g_15c3b60 + 0x68, player, NULL, stat, 1);
        }
    }
    Unk_BoxedValue a = {}, b = {}, c = {}, d = {}, result;
    sub_0a71ca0(&result, NULL, 0, 0xbcc3b05b, g_164a9c8.m_pRec, g_164a9c8.m_id, &a, &b, &c, &d);
    Unk_BoxedValue team = { field<U32>(0x1c), 0, 2 }, e = {}, f = {}, g = {};
    sub_0777390(&g_1642b90, 0xbcc3b05b, &team, &e, &f, &g);
    I32 frame = field<I32>(0x18);
    sub_03fbe00(g_15d5d40, field<U32>(0x14), &frame);
    sub_03f3470();
    sub_03f0420(g_15d5d40);
    if (sub_03f0420(g_15d5d40) && field<U32>(0x14) == 3)
        g_15686f0.sub_0030ea0(sub_03eb200(g_15d5d40) ? 0x262374ef : 0xbbc99b08, 1);
    sub_03c96e0(g_15c3b60);
    *(I32*)(g_15d5d40 + 0x5750) = field<I32>(0x1c);
    sub_03fbd70(g_15d5d40);
    if (sub_03eddf0(g_15d5d40, 0) != -1 || field<U32>(0x14) == 2)
        *(float*)(g_15d5d40 + 0x2c) = sub_03ff560(g_15d5d40, 1);
}

// Type 0x06, vtable 0x14b1750.
// @func 0x003de900 sym=_ZN16NetEventEndRoundD2Ev
// @func 0x003de910 sym=_ZN16NetEventEndRoundD0Ev
NetEventEndRound::~NetEventEndRound()
{
}

// @func 0x003de920
void NetEventEndRound::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&field<I32>(0x14));
    bs->sub_0bff9e0(&field<I32>(0x18));
}

// @func 0x003de950
void NetEventEndRound::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfedb0(field<I32>(0x14));
    bs->sub_0bfedb0(field<I32>(0x18));
}

// @func 0x003de980
void NetEventEndRound::vf_20(Unk_NetEventConnection* conn)
{
    Unk_BoxedValue a = { (U32)field<I32>(0x14), 0, 2 };
    Unk_BoxedValue b = { (U32)field<I32>(0x18), 0, 2 };
    Unk_BoxedValue empty1 = {}, empty2 = {};
    sub_0777390(&g_1642b90, 0xcce15b4c, &a, &b, &empty1, &empty2);
}

// Type 0x12, vtable 0x14b17a8.
// @func 0x003de9f0 sym=_ZN18NetEventAssignTeamD2Ev
// @func 0x003dea00 sym=_ZN18NetEventAssignTeamD0Ev
NetEventAssignTeam::~NetEventAssignTeam()
{
}

// @func 0x003dea10
void NetEventAssignTeam::vf_10(Unk_BitStream* bs)
{
    field<U32>(0x14) = bs->sub_0bfe560(4);
    bs->sub_0bff920(&field<bool>(0x18));
    for (U32 i = 0; i < field<U32>(0x14); ++i) {
        bs->sub_0bff940(&field<U8>(0x19 + i));
        bs->sub_0bff9c0(&field<U32>(0x24 + i * 4));
        bs->sub_0bffad0(&field<U8>(0x44 + i * 36), 288);
        bs->sub_0bff920(&field<bool>(0x164 + i));
        bs->sub_0bff9c0(&field<U32>(0x16c + i * 4));
    }
    bs->sub_0bff9e0(&field<I32>(0x18c));
}

// @func 0x003dead0
void NetEventAssignTeam::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field<U32>(0x14), 4, true);
    bs->sub_0bfe6b0(field<bool>(0x18));
    for (U32 i = 0; i < field<U32>(0x14); ++i) {
        bs->sub_0bfe770(field<U8>(0x19 + i));
        bs->sub_0bfeb40(field<U32>(0x24 + i * 4));
        bs->sub_0bff2f0(&field<U8>(0x44 + i * 36), 288);
        bs->sub_0bfe6b0(field<bool>(0x164 + i));
        bs->sub_0bfeb40(field<U32>(0x16c + i * 4));
    }
    bs->sub_0bfedb0(field<I32>(0x18c));
}

// @func 0x003deb90
void NetEventAssignTeam::vf_20(Unk_NetEventConnection* conn)
{
    if (field<bool>(0x18)) {
        if (*(I16*)(g_15d5d40 + 0x5740) == -1)
            return;
    } else if (!sub_09a0b70(&g_151dc30)) {
        sub_03ec480(g_15d5d40);
    }
    *(U32*)(g_15d5d40 + 0x56e0) = field<U32>(0x14);
    NetEventLog();
    NetEventLog();
    for (U32 i = 0; i < field<U32>(0x14); ++i) {
        const char* name = &field<char>(0x44 + 36*i);
        Unk_NetPlayerTracker* player = sub_03f4190(g_15d5d40, name, field<bool>(0x164 + i));
        Unk_NetSessionMember* member = g_151dc30.sub_099fbe0(name);
        bool added = false;
        if (player && (!member || !((U8*)player)[0x504])) {
            if (field<bool>(0x18))
                continue;
        } else {
            if (!member)
                continue;
            NetEventLog();
            NetEventLog();
            player = AddOrUpdateNetPlayer(g_15d5d40, &g_151dc30, member, field<bool>(0x164 + i), false);
            ((U8*)player)[0x504] = 0;
            player->field_239 = 1;
            ((U8*)player)[0x650] = field<bool>(0x18) && !IsMeLateJoining();
            bool ready = field<bool>(0x18) && !IsMeLateJoining();
            ((U8*)player)[0x510] = ready;
            if (ready)
                sub_0841af0(g_15ffd10, 0x11e6a59e, sub_03f4080(g_15d5d40, player->vf_00()));
            added = true;
        }
        AssignTeam(player, field<U8>(0x19 + i), 0, field<U32>(0x24 + 4*i));
        if (added && field<bool>(0x18)) {
            AddPlayer(g_15c3b60 + 0x68, player);
            if (Unk_NpConnIface* peer = g_1524840->vf_48(player->field_4d0))
                peer->vf_60()->sub_09a3b90(false);
        }
        NetEventLog();
    }
    if (field<bool>(0x18)) {
        if (!IsMeLateJoining() || ((*(U32*)(g_15dee08 + 0x138) | 2) != 3 && Unk_NetInfo4cc() != 4)) {
            bool flag = *(U32*)(g_15d5d40 + 0x57a8) == 3 || IsMeLateJoining();
            sub_03f1eb0(g_15d5d40, flag, 0, 2, !IsMeLateJoining(), 0);
        }
        if (field<bool>(0x18) && IsMeLateJoining())
            *(I32*)(g_15d5d40 + 0x10) = field<I32>(0x18c);
    }
    if (GetMeNetPlayerTracker(g_15d5d40, 0)) {
        Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
        U32 id = Unk_NetVSlot<U32 (*)(Unk_NetPlayerTracker*)>(me, 0x30)(me);
        g_159b218[0x34c] = id != *(U32*)((U8*)sub_03a6f50(g_15c1f80) + 0x1adc);
        if (IsMeLateJoining()) {
            ((U8*)GetMeNetPlayerTracker(g_15d5d40, 0))[0x510] = 1;
            ((U8*)GetMeNetPlayerTracker(g_15d5d40, 0))[0x512] = 1;
        }
    }
}

// Type 0x13, vtable 0x14b1800.
// @func 0x003def60 sym=_ZN22NetEventAssignTeamDescD2Ev
// @func 0x003def70 sym=_ZN22NetEventAssignTeamDescD0Ev
NetEventAssignTeamDesc::~NetEventAssignTeamDesc()
{
}

// @func 0x003def80
void NetEventAssignTeamDesc::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&field<I32>(0x14));
    for (int i = 0; i < 20; ++i) {
        bs->sub_0bff9c0(&field<U32>(0x18 + i * 4));
    }
    bs->sub_0bffad0(&field<U8>(0x68), 256);
    for (int i = 0; i < 11; ++i) {
        bs->sub_0bff960(&field<int8_t>(0x88 + i));
        bs->sub_0bff940(&field<U8>(0x93 + i));
    }
    bs->sub_0bff9c0(&field<U32>(0xa0));
    bs->sub_0bff9c0(&field<U32>(0xa4));
    bs->sub_0bff9c0(&field<U32>(0xa8));
    field<U8>(0xac) = bs->sub_0bfe560(3);
}

// @func 0x003df230
void NetEventAssignTeamDesc::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfedb0(field<I32>(0x14));
    for (int i = 0; i < 20; ++i) {
        bs->sub_0bfeb40(field<U32>(0x18 + i * 4));
    }
    bs->sub_0bff2f0(&field<U8>(0x68), 256);
    for (int i = 0; i < 11; ++i) {
        bs->sub_0bfe810(field<int8_t>(0x88 + i));
        bs->sub_0bfe770(field<U8>(0x93 + i));
    }
    bs->sub_0bfeb40(field<U32>(0xa0));
    bs->sub_0bfeb40(field<U32>(0xa4));
    bs->sub_0bfeb40(field<U32>(0xa8));
    bs->sub_0bfe4b0(field<U8>(0xac), 3, true);
}

// @func 0x003df4d0
void NetEventAssignTeamDesc::vf_20(Unk_NetEventConnection* conn)
{
    Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, field<U32>(0x14));
    if (!player)
        return;
    U8* p = (U8*)player;
    memcpy(p + 0x520, &field<U8>(0x18), 80);
    bool flag = player->vf_18();
    if (g_15dee08[0x4ad] && !flag) {
        U8 zero[32] = {};
        sub_03882b0(player, zero);
    } else {
        sub_03882b0(player, &field<U8>(0x68));
    }
    for (int i = 0; i < 11; ++i)
        sub_0382380(player, i, field<int8_t>(0x88 + i), field<U8>(0x93 + i));
    *(U32*)(p + 0x1fc) = field<U32>(0xa0);
    *(U32*)(p + 0x200) = field<U32>(0xa4);
    *(U32*)(p + 0x300) = field<U32>(0xa8);
    p[0x239] = p[0x23a] = 1;
    p[0x658] = field<U8>(0xac);
    sub_0c84ff0(0x16, 6);
    sub_0c84ff0(0x16, 0);
}

// Type 0x14, vtable 0x14b1858.
// @func 0x003df700 sym=_ZN22NetEventAssignTeamDoneD2Ev
// @func 0x003df710 sym=_ZN22NetEventAssignTeamDoneD0Ev
NetEventAssignTeamDone::~NetEventAssignTeamDone()
{
}

// @func 0x003df720
void NetEventAssignTeamDone::vf_10(Unk_BitStream* bs)
{
}

// @func 0x003df730
void NetEventAssignTeamDone::vf_18(Unk_BitStream* bs)
{
}

// @func 0x003df740
void NetEventAssignTeamDone::vf_20(Unk_NetEventConnection* conn)
{
    g_15cc26c = 1;
    Unk_NetPlayerTracker* me = GetMeNetPlayerTracker(g_15d5d40, 0);
    if (!me || me->vf_00() == field<U32>(0x14) || *(U32*)(g_15d5d40 + 0x6dac) != 2) {
        if ((*(U32*)(g_15dee08 + 0x138) | 2) == 3 || Unk_NetInfo4cc() == 4)
            return;
    }
    bool flag = *(U32*)(g_15d5d40 + 0x57a8) == 3 || IsMeLateJoining();
    sub_03f1eb0(g_15d5d40, flag, 0, 2, !IsMeLateJoining(), 0);
}

// Type 0x2d, vtable 0x14b18b0.
// @func 0x003df7e0 sym=_ZN15NetEventMessageD2Ev
// @func 0x003df800 sym=_ZN15NetEventMessageD0Ev
NetEventMessage::~NetEventMessage()
{
    if (field<U8*>(0x18))
        delete[] field<U8*>(0x18);
}

// @func 0x003df840
void NetEventMessage::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&field<U32>(0x14));
    bs->sub_0bff9c0(&field<U32>(0x20));
    field<U8*>(0x18) = NULL;
    if (U32 size = field<U32>(0x20)) {
        field<U8*>(0x18) = new U8[size];
        bs->sub_0bffad0(field<U8*>(0x18), size * 8);
    }
}

// @func 0x003df8b0
void NetEventMessage::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfeb40(field<U32>(0x14));
    bs->sub_0bfeb40(field<U32>(0x20));
    if (U32 size = field<U32>(0x20)) {
        bs->sub_0bff2f0(field<U8*>(0x18), size * 8);
    }
}

// @func 0x003df900
void NetEventMessage::vf_20(Unk_NetEventConnection* conn)
{
    if (conn)
        sub_09967a0(*(U32*)((U8*)conn + 0x160), field<U32>(0x14),
                    field<U8*>(0x18), field<U32>(0x20));
}

// Type 0x2e, vtable 0x14b1908.
// @func 0x003df920 sym=_ZN13NetEventEventD2Ev
// @func 0x003df9b0 sym=_ZN13NetEventEventD0Ev
NetEventEvent::~NetEventEvent()
{
    if (Process* p = Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(0x18), field<U32>(0x20)))
        sub_0a7f5b0(p);
}

// @func 0x003dfa50
void NetEventEvent::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x2c));
    U32 message;
    bs->sub_0c00d50(&message);
    bs->sub_0c00d50(&field<U32>(0x28));
    Process* sender = sub_0a7a3d0(&g_1769bb0, field<U32>(0x28));
    Unk_Event event;
    sub_00134e0(&event, message, sender ? sender->m_pHandle : NULL, sender ? sender->field_8c : 0);
    for (U32 count = bs->sub_0bfe560(4); count; --count) {
        U32 type = bs->sub_0bfe560(4);
        U32 value;
        bs->sub_0bff9c0(&value);
        Unk_BoxedValue param;
        param.m_value = 0;
        switch (type) {
        case 1: param.m_value = value != 0; break;
        case 2:
        case 3:
        case 6: param.m_value = value; break;
        default:
            RECON_ASSERT(false, "0", NET_EVENT_FILE, "Read", 0x504);
            type = 0;
        }
        param.m_type = type;
        CheckEventCapacity(event);
        memcpy(&event.m_params[event.m_numParams++], &param, sizeof(param));
    }
    if (Process* old = Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(0x18), field<U32>(0x20)))
        sub_0a7f5b0(old);
    Process* copy = sub_0a754a0(&event, 0);
    field<Unk_ProcessHandleRec*>(0x18) = copy ? copy->m_pHandle : NULL;
    field<U32>(0x20) = copy ? copy->field_8c : 0;
    sub_0a72680(&event);
}

// @func 0x003dfd60
void NetEventEvent::vf_18(Unk_BitStream* bs)
{
    Process* copy = Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(0x18), field<U32>(0x20));
    Unk_Event* event = copy ? (Unk_Event*)((U8*)copy + 0xc8) : NULL;
    bs->sub_0c00d40(field<U32>(0x2c));
    bs->sub_0c00d40(event ? event->m_message : 0);
    bs->sub_0c00d40(field<U32>(0x28));
    bs->sub_0bfe4b0(event ? event->m_numParams : 0, 4, true);
    if (!event)
        return;
    for (I32 i = 0; i < event->m_numParams; ++i) {
        const Unk_BoxedValue& param = event->m_params[i];
        RECON_ASSERT(param.m_type == 1 || param.m_type == 2 || param.m_type == 3 || param.m_type == 6,
                     "0", NET_EVENT_FILE, "Write", 0x533);
        bs->sub_0bfe4b0(param.m_type, 4, true);
        bs->sub_0bfeb40((U32)param.m_value);
    }
}

// @func 0x003dff40
void NetEventEvent::vf_20(Unk_NetEventConnection* conn)
{
    Process* target = sub_0a7a3d0(&g_1769bb0, field<U32>(0x2c));
    Process* copy = Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(0x18), field<U32>(0x20));
    if (copy && target) {
        sub_0a72050((Unk_Event*)((U8*)copy + 0xc8), target, false);
        if (g_151f734[0x1d])
            NetEventLog();
    }
}

// @func 0x003e0020
NetEventPlayVox::NetEventPlayVox(Process* speaker, U32 id, I32 param, float a, float b, bool flag)
{
    m_type = 0x32;
    field_09 = 2;
    m_refCount = 1;
    field_0b = field_0c = true;
    m_sendToObjectOwner = false;
    field<bool>(0x14) = false;
    field<U32>(0x18) = 0;
    field<U32>(0x1c) = id;
    field<I32>(0x20) = param;
    field<float>(0x24) = a;
    field<float>(0x28) = b;
    field<bool>(0x2c) = flag;
    if (speaker->field_30 == 0xf2c86c22) {
        field<bool>(0x14) = true;
        field<U32>(0x18) = *(U32*)((U8*)speaker + 0x1024);
    } else if (speaker->field_30 == 0xa5a63e9b) {
        Unk_NetPlayerTracker* me = sub_03f42e0(g_15d5d40, speaker);
        if (me) {
            field<bool>(0x14) = true;
            field<U32>(0x18) = me->vf_00();
        } else {
            RECON_ASSERTF(false, "pMeTracker", NET_EVENT_FILE, "NetEventPlayVox", 0x597,
                          "NetEventPlayVox - no me NetPlayerTracker\n");
        }
    } else {
        U32 bit = *(U32*)(g_156feb0 + 0x14);
        U64* mask = (U64*)((U8*)speaker->field_38 + 0x20);
        if (mask[bit / 64] & (1ull << (bit % 64)))
            field<U32>(0x18) = speaker->field_a8;
        else
            RECON_ASSERTF(false, "false", NET_EVENT_FILE, "NetEventPlayVox", 0x5ab,
                          "NetEventPlayVox - invalid speaker type\n");
    }
}

// Type 0x32, vtable 0x14b1960.
// @func 0x003e01a0 sym=_ZN15NetEventPlayVoxD2Ev
// @func 0x003e01b0 sym=_ZN15NetEventPlayVoxD0Ev
NetEventPlayVox::~NetEventPlayVox()
{
}

// @func 0x003e01c0
void NetEventPlayVox::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff920(&field<bool>(0x14));
    field<U32>(0x18) = bs->sub_0bfe560(field<bool>(0x14) ? 13 : 32);
    bs->sub_0c00d50(&field<U32>(0x1c));
    bs->sub_0bff9e0(&field<I32>(0x20));
    bs->sub_0bffa00(&field<float>(0x24));
    bs->sub_0bffa00(&field<float>(0x28));
    bs->sub_0bff920(&field<bool>(0x2c));
}

// @func 0x003e0240
void NetEventPlayVox::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(field<bool>(0x14));
    bs->sub_0bfe4b0(field<U32>(0x18), field<bool>(0x14) ? 13 : 32, true);
    bs->sub_0c00d40(field<U32>(0x1c));
    bs->sub_0bfedb0(field<I32>(0x20));
    bs->sub_0bff020(field<float>(0x24));
    bs->sub_0bff020(field<float>(0x28));
    bs->sub_0bfe6b0(field<bool>(0x2c));
}

// @func 0x003e02c0
void NetEventPlayVox::vf_20(Unk_NetEventConnection* conn)
{
    if (g_151f734[0x1d])
        NetEventLog();
    Process* speaker = NULL;
    if (field<bool>(0x14)) {
        Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, field<U32>(0x18));
        typedef bool (*CanPlay)(Unk_NetPlayerTracker*);
        if (!player)
            NetEventLog();
        else if (!field<bool>(0x2c) || Unk_NetVSlot<CanPlay>(player, 0x38)(player))
            speaker = Unk_ProcessFromHandle(player->field_08, player->field_10);
    } else {
        const Unk_ProcessHandle* h = sub_03f5870(g_15d5d40, field<U32>(0x18));
        if (h)
            speaker = Unk_ProcessFromHandle(h->m_pRec, h->m_id);
        else
            NetEventLog();
    }
    if (!speaker) {
        NetEventLog();
        return;
    }
    Unk_Event event;
    sub_00134e0(&event, 0xa47b61b2, NULL, 0);
    AppendEventParam(event, 3, field<U32>(0x1c));
    AppendEventParam(event, 2, field<U32>(0x20));
    AppendEventParam(event, 6, field<U32>(0x24));
    AppendEventParam(event, 6, field<U32>(0x28));
    sub_0a72050(&event, speaker, false);
    sub_0a72680(&event);
}

// Type 0x33, vtable 0x14b19b8.
// @func 0x003e0620 sym=_ZN22NetEventSimpleSnapshotD2Ev
// @func 0x003e0630 sym=_ZN22NetEventSimpleSnapshotD0Ev
NetEventSimpleSnapshot::~NetEventSimpleSnapshot()
{
}

// @func 0x003e0640
void NetEventSimpleSnapshot::vf_10(Unk_BitStream* bs)
{
    sub_037cf60(bs, &field<BoundFrame>(0x20));
    bs->sub_0c00d50(&field<U32>(0x80));
    bs->sub_0c00ed0(&field<float>(0x84));
    field<U32>(0x88) = bs->sub_0bfe560(13);
}

// @func 0x003e0690
void NetEventSimpleSnapshot::vf_18(Unk_BitStream* bs)
{
    sub_037cdc0(bs, &field<BoundFrame>(0x20));
    bs->sub_0c00d40(field<U32>(0x80));
    bs->sub_0c00d70(field<float>(0x84));
    bs->sub_0bfe4b0(field<U32>(0x88), 13, true);
}

// @func 0x003e06f0
void NetEventSimpleSnapshot::vf_20(Unk_NetEventConnection* conn)
{
    NdGameObject* object = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, field<U32>(0x80)));
    if (!object)
        return;
    Unk_ProcessHandleRec* rec = object->m_pHandle;
    U32 pid = object->field_8c;
    Unk_BoxedValue time = { field<U32>(0x84), 0, 6 };
    Unk_BoxedValue frame = { 0, 0, 13 };
    sub_0becb40((void**)&frame.m_value, &field<BoundFrame>(0x20));
    Unk_BoxedValue id = { field<U32>(0x88), 0, 2 };
    Unk_BoxedValue empty = {}, result;
    sub_0a71ca0(&result, NULL, 0, 0x3b4cacd2, rec, pid, &time, &frame, &id, &empty);
}

// Type 0x34, vtable 0x14b1a10.
// @func 0x003e07c0 sym=_ZN28NetEventSimpleSnapshotPhysFxD2Ev
// @func 0x003e07d0 sym=_ZN28NetEventSimpleSnapshotPhysFxD0Ev
NetEventSimpleSnapshotPhysFx::~NetEventSimpleSnapshotPhysFx()
{
}

// @func 0x003e07e0
void NetEventSimpleSnapshotPhysFx::vf_10(Unk_BitStream* bs)
{
    field<U32>(0x14) = bs->sub_0bfe560(13);
    bs->sub_0c00d50(&field<U32>(0x18));
    bs->sub_0c00d50(&field<U32>(0x1c));
    bs->sub_0c00d50(&field<U32>(0x20));
    bs->sub_0c00b40(&field<Unk_Vec4>(0x30));
    bs->sub_0bffa00(&field<float>(0x40));
}

// @func 0x003e0840
void NetEventSimpleSnapshotPhysFx::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field<U32>(0x14), 13, true);
    bs->sub_0c00d40(field<U32>(0x18));
    bs->sub_0c00d40(field<U32>(0x1c));
    bs->sub_0c00d40(field<U32>(0x20));
    bs->sub_0c00250(field<Unk_Vec4>(0x30));
    bs->sub_0bff020(field<float>(0x40));
}

// @func 0x003e08a0
void NetEventSimpleSnapshotPhysFx::vf_20(Unk_NetEventConnection* conn)
{
    NdGameObject* object = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, field<U32>(0x18)));
    if (!object) {
        NetEventLog();
        return;
    }
    struct Snapshot {
        float time;
        U32 id;
        Unk_ProcessHandleRec* rec;
        U32 pid;
        U32 pad[3];
        Unk_Vec4 pos;
        float value;
    } snapshot;
    snapshot.time = (float)field<I32>(0x44) / 300.0f;
    snapshot.id = field<U32>(0x20);
    NdGameObject* other = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, field<U32>(0x1c)));
    snapshot.rec = other ? other->m_pHandle : NULL;
    snapshot.pid = other ? other->field_8c : 0;
    snapshot.pos = field<Unk_Vec4>(0x30);
    snapshot.value = field<float>(0x40);
    Unk_ProcessHandleRec* rec = object->m_pHandle;
    U32 pid = object->field_8c;
    Unk_BoxedValue id = { field<U32>(0x14), 0, 2 };
    Unk_BoxedValue data = { 0, 0, 9 };
    sub_0becb40((void**)&data.m_value, &snapshot);
    Unk_BoxedValue c = {}, d = {}, result;
    sub_0a71ca0(&result, NULL, 0, 0xfba06e04, rec, pid, &id, &data, &c, &d);
}

// Type 0x5b, vtable 0x14b1a68.
// @func 0x003e0a20 sym=_ZN21NetEventPhaseSnapshotD2Ev
// @func 0x003e0a30 sym=_ZN21NetEventPhaseSnapshotD0Ev
NetEventPhaseSnapshot::~NetEventPhaseSnapshot()
{
}

// @func 0x003e0a40
void NetEventPhaseSnapshot::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x1c));
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0bffa00(&field<float>(0x18));
    bs->sub_0c00ed0(&field<float>(0x20));
    field<U32>(0x24) = bs->sub_0bfe560(13);
    bs->sub_0bff920(&field<bool>(0x90));
    if (field<bool>(0x90)) {
        sub_037cf60(bs, &field<BoundFrame>(0x30));
    }
    bs->sub_0bff920(&field<bool>(0x91));
}

// @func 0x003e0ad0
void NetEventPhaseSnapshot::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x1c));
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0bff020(field<float>(0x18));
    bs->sub_0c00d70(field<float>(0x20));
    bs->sub_0bfe4b0(field<U32>(0x24), 13, true);
    bs->sub_0bfe6b0(field<bool>(0x90));
    if (field<bool>(0x90)) {
        sub_037cdc0(bs, &field<BoundFrame>(0x30));
    }
    bs->sub_0bfe6b0(field<bool>(0x91));
}

// @func 0x003e0b70
void NetEventPhaseSnapshot::vf_20(Unk_NetEventConnection* conn)
{
    Process* target = NULL;
    if (field<U32>(0x1c) == 0x64a19a3c) {
        Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, field<U32>(0x24));
        if (player) {
            Process* owner = Unk_ProcessFromHandle(player->field_08, player->field_10);
            if (Character* character = sub_046ef40(owner)) {
                Unk_ProcessHandle* h = (Unk_ProcessHandle*)((U8*)character + 0xff8);
                target = Unk_ProcessFromHandle(h->m_pRec, h->m_id);
            }
        }
    } else {
        target = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, field<U32>(0x1c)));
    }
    if (!target) {
        NetEventLog();
        return;
    }
    bool hasFrame = field<bool>(0x90);
    Unk_Event event;
    sub_00134e0(&event, 0xdb77172d, NULL, 0);
    AppendEventParam(event, 6, field<U32>(0x20));
    AppendEventParam(event, 3, field<U32>(0x14));
    AppendEventParam(event, 6, field<U32>(0x18));
    Unk_BoxedValue frame;
    frame.m_type = 13;
    sub_0becb40((void**)&frame.m_value, hasFrame ? &field<BoundFrame>(0x30) : NULL);
    CheckEventCapacity(event);
    memcpy(&event.m_params[event.m_numParams++], &frame, sizeof(frame));
    bool flag = field<bool>(0x91);
    CheckEventCapacity(event);
    Unk_BoxedValue& last = event.m_params[event.m_numParams++];
    last.m_type = 1;
    *(U8*)&last.m_value = flag;
    sub_0a72050(&event, target, false);
    sub_0a72680(&event);
}

// Type 0x37, vtable 0x14b1ac0.
// @func 0x003e0f90 sym=_ZN20NetEventCompleteTaskD2Ev
// @func 0x003e0fa0 sym=_ZN20NetEventCompleteTaskD0Ev
NetEventCompleteTask::~NetEventCompleteTask()
{
}

// @func 0x003e0fb0
void NetEventCompleteTask::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&field<I32>(0x14));
    bs->sub_0bff920(&field<bool>(0x18));
    bs->sub_0bff9e0(&field<I32>(0x1c));
    bs->sub_0bff9e0(&field<I32>(0x20));
}

// @func 0x003e1000
void NetEventCompleteTask::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfedb0(field<I32>(0x14));
    bs->sub_0bfe6b0(field<bool>(0x18));
    bs->sub_0bfedb0(field<I32>(0x1c));
    bs->sub_0bfedb0(field<I32>(0x20));
}

// @func 0x003e1040
void NetEventCompleteTask::vf_20(Unk_NetEventConnection* conn)
{
    if (g_151f734[0x1d])
        NetEventLog();
    for (U32 i = 0; i < 8; ++i) {
        Unk_NetPlayerTracker* player = sub_03ec900(g_15d5d40, i);
        if (player && player->vf_20(false)) {
            U32 stat = player->field_214 == field<I32>(0x1c) ? 0x5f57a9ef : 0x4346c293;
            sub_03cc4f0(g_15c3b60 + 0x68, player, NULL, stat, 1);
        }
    }
    sub_03f8e20(g_15d5d40, field<I32>(0x14), field<bool>(0x18), field<I32>(0x1c), field<I32>(0x20));
}

// Type 0x38, vtable 0x14b1b18.
// @func 0x003e1120 sym=_ZN20NetEventStartNetTaskD2Ev
// @func 0x003e1130 sym=_ZN20NetEventStartNetTaskD0Ev
NetEventStartNetTask::~NetEventStartNetTask()
{
}

// @func 0x003e1140
void NetEventStartNetTask::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9a0(&field<I16>(0x14));
    bs->sub_0bff9a0(&field<I16>(0x16));
    bs->sub_0bff9a0(&field<I16>(0x18));
    bs->sub_0bffa00(&field<float>(0x1c));
    for (int i = 0; i < 8; ++i) {
        field<U32>(0x20 + i * 4) = bs->sub_0bfe560(13);
        bs->sub_0bff940(&field<U8>(0x40 + i));
    }
    U8 value;
    bs->sub_0bff940(&value);
    field<U32>(0x48) = value;
}

// @func 0x003e1290
void NetEventStartNetTask::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe9f0(field<I16>(0x14));
    bs->sub_0bfe9f0(field<I16>(0x16));
    bs->sub_0bfe9f0(field<I16>(0x18));
    bs->sub_0bff020(field<float>(0x1c));
    for (int i = 0; i < 8; ++i) {
        bs->sub_0bfe4b0(field<U32>(0x20 + i * 4), 13, true);
        bs->sub_0bfe770(field<U8>(0x40 + i));
    }
    bs->sub_0bfe770(field<U8>(0x48));
}

// @func 0x003e13f0
void NetEventStartNetTask::vf_20(Unk_NetEventConnection* conn)
{
    if (g_151f734[0x1d])
        NetEventLog();
    if (g_15d5d40[0x59d0] && *(U32*)(g_15d5d40 + 0x5a28)) {
        U32 textId = *(U32*)(g_15d5d40 + 0x5a28);
        char formatted[256];
        const char* text;
        if (textId == 0x9d0c60a4) {
            U8* member = sub_03f4b10(g_15d5d40);
            if (member) {
                sub_0be51e0(&g_1a89460, formatted, 255, textId, (const char*)(member + 0xe0), NULL, NULL);
                text = formatted;
            } else {
                text = sub_0be50f0(&g_1a89460, 0xfc232dae);
            }
        } else {
            text = sub_0be50f0(&g_1a89460, textId);
        }
        U32 i = 0;
        do {
            if (GetMeNetPlayerTracker(g_15d5d40, i))
                sub_0612780((Unk_GameHud*)(g_1512a10 + 0x5f0*i), (void*)text, 0xffffffff);
            ++i;
        } while (i < (((U8*)g_156a488)[0x2ea1] ? 1u : 2u));
    }
    if (field<I32>(0x48) == 4)
        sub_03f8ce0(g_15d5d40, field<I16>(0x14));
    if (field<I32>(0x48)) {
        sub_03f8cd0(g_15d5d40, field<I16>(0x14), field<I16>(0x16));
        Unk_BoxedValue mode = { field<U32>(0x48), 0, 2 }, b = {}, c = {}, d = {}, result;
        sub_0a71ca0(&result, NULL, 0, 0x15f1cf05, g_164a9c8.m_pRec, g_164a9c8.m_id, &mode, &b, &c, &d);
    } else {
        I32 frame = (I32)(field<float>(0x1c) * 300.0f);
        sub_03f8450(g_15d5d40, field<I16>(0x14), field<I16>(0x16), field<I16>(0x18), &frame, 0, 0);
        for (int i = 0; i < 3; ++i) {
            U8* p = (U8*)sub_03f1850(g_15d5d40, field<U32>(0x20 + 4*i));
            if (p) {
                p[0x2fc] = field<U8>(0x40 + i);
                *(I32*)(p + 0x274) = (I32)((field<float>(0x1c) + 0.1f) * 300.0f);
                if (g_151f734[0x1d])
                    NetEventLog();
            }
        }
    }
}

// Type 0x3c, vtable 0x14b1b70.
// @func 0x003e1780 sym=_ZN22NetEventCoopTeamFailedD2Ev
// @func 0x003e1790 sym=_ZN22NetEventCoopTeamFailedD0Ev
NetEventCoopTeamFailed::~NetEventCoopTeamFailed()
{
}

// @func 0x003e17a0
void NetEventCoopTeamFailed::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0c00d50(&field<U32>(0x18));
}

// @func 0x003e17d0
void NetEventCoopTeamFailed::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0c00d40(field<U32>(0x18));
}

// @func 0x003e1800
void NetEventCoopTeamFailed::vf_20(Unk_NetEventConnection* conn)
{
    g_15d5d40[0x59d0] = 1;
    memcpy(g_15d5d40 + 0x5a28, &field<U32>(0x14), 8);
}

// Type 0x3b, vtable 0x14b1bc8.
// @func 0x003e1820 sym=_ZN19NetEventKickGrieferD2Ev
// @func 0x003e1830 sym=_ZN19NetEventKickGrieferD0Ev
NetEventKickGriefer::~NetEventKickGriefer()
{
}

// @func 0x003e1840
void NetEventKickGriefer::vf_10(Unk_BitStream* bs)
{
    field<U32>(0x14) = bs->sub_0bfe560(13);
}

// @func 0x003e1870
void NetEventKickGriefer::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field<U32>(0x14), 13, true);
}

// @func 0x003e1890
void NetEventKickGriefer::vf_20(Unk_NetEventConnection* conn)
{
    if (!sub_03f3780(g_15d5d40))
        return;
    if (sub_0418450(g_15dee08))
        sub_03db140(field<U32>(0x14), 0xd9, 1);
    g_151dc30.sub_09a09b0(field<U32>(0x14), true);
    sub_03f1850(g_15d5d40, field<U32>(0x14));
    NetEventLog();
}

// Type 0x3e, vtable 0x14b1c20.
// @func 0x003e1920 sym=_ZN19NetEventSpawnEntityD2Ev
// @func 0x003e1930 sym=_ZN19NetEventSpawnEntityD0Ev
NetEventSpawnEntity::~NetEventSpawnEntity()
{
}

// @func 0x003e1940
void NetEventSpawnEntity::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0c00d50(&field<U32>(0x18));
    bs->sub_0bff9e0(&field<I32>(0x1c));
    bs->sub_0bff920(&field<bool>(0x80));
    if (field<bool>(0x80)) {
        sub_037cf60(bs, &field<BoundFrame>(0x20));
    }
}

// @func 0x003e19b0
void NetEventSpawnEntity::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0c00d40(field<U32>(0x18));
    bs->sub_0bfedb0(field<I32>(0x1c));
    bs->sub_0bfe6b0(field<bool>(0x80));
    if (field<bool>(0x80)) {
        sub_037cdc0(bs, &field<BoundFrame>(0x20));
    }
}

// @func 0x003e1a10
void NetEventSpawnEntity::vf_20(Unk_NetEventConnection* conn)
{
    Process* process = sub_0a7a3d0(&g_1769bb0, field<U32>(0x14));
    U32 type;
    if (process) {
        type = process->field_30;
    } else {
        EntitySpawner* spawner = sub_07a0730(g_1524a70.field_48, field<U32>(0x18));
        if (!spawner || (((U8*)spawner)[0x50] & 8)) {
            sub_03fe3c0(g_15dcaf0, field<U32>(0x14), field<U32>(0x18), field<I32>(0x1c), false);
            return;
        }
        type = *(U32*)((U8*)spawner + 0x40);
        Unk_ProcessHandle* h = (Unk_ProcessHandle*)((U8*)spawner + 0x30);
        process = Unk_ProcessFromHandle(h->m_pRec, h->m_id);
        if ((*(U16*)((U8*)spawner + 0x50) & 0x1000) || !Unk_ProcessFromHandle(h->m_pRec, h->m_id)) {
            NetEventLog();
            Locator loc;
            const Locator* position = NULL;
            if (field<bool>(0x80)) {
                loc = field<BoundFrame>(0x20).GetLocatorWs();
                position = &loc;
            }
            if (!sub_0796530(spawner, NULL, position, 0, field<U32>(0x14), field<U32>(0x1c)))
                NetEventLog();
            process = NULL;
        }
    }
    if (process && field<bool>(0x80)) {
        U32 bit = *(U32*)(g_1646278 + 0x14);
        U64* mask = (U64*)((U8*)process->field_38 + 0x20);
        if (mask[bit / 64] & (1ull << (bit % 64)))
            ((NdLocatableObject*)process)->sub_07cddc0(field<BoundFrame>(0x20));
    }
    if (type != 0x262e333b && type != 0x5904944a)
        sub_03fe3c0(g_15dcaf0, field<U32>(0x14), field<U32>(0x18), field<I32>(0x1c), false);
}

// Type 0x3f, vtable 0x14b1c78.
// @func 0x003e1cf0 sym=_ZN18NetEventKillEntityD2Ev
// @func 0x003e1d00 sym=_ZN18NetEventKillEntityD0Ev
NetEventKillEntity::~NetEventKillEntity()
{
}

// @func 0x003e1d10
void NetEventKillEntity::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
}

// @func 0x003e1d20
void NetEventKillEntity::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
}

// @func 0x003e1d30
void NetEventKillEntity::vf_20(Unk_NetEventConnection* conn)
{
    U32 type;
    if (Process* process = sub_0a7a3d0(&g_1769bb0, field<U32>(0x14))) {
        type = process->field_30;
        if (U8* spawner = (U8*)process->vf_138())
            spawner[0x50] |= 4;
        sub_0a7f5b0(process);
    } else {
        U8* spawner = (U8*)sub_07a0730(g_1524a70.field_48, field<U32>(0x14));
        if (!spawner)
            return;
        type = *(U32*)(spawner + 0x40);
        *(U16*)(spawner + 0x50) |= 4;
    }
    if (type == 0x262e333b || type == 0x5904944a)
        sub_03fe3c0(g_15dcaf0, field<U32>(0x14), 0, -1, true);
}

// Type 0x40, vtable 0x14b1cd0.
// @func 0x003e1df0 sym=_ZN21NetEventAnimationSyncD2Ev
// @func 0x003e1e00 sym=_ZN21NetEventAnimationSyncD0Ev
NetEventAnimationSync::~NetEventAnimationSync()
{
}

// @func 0x003e1e10
void NetEventAnimationSync::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0c00d50(&field<U32>(0x18));
    bs->sub_0bffb70(&field<U32>(0x1c));
}

// @func 0x003e1e50
void NetEventAnimationSync::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0c00d40(field<U32>(0x18));
    bs->sub_0bff910((const I32*)&field<U32>(0x1c));
}

// @func 0x003e1e90
void NetEventAnimationSync::vf_20(Unk_NetEventConnection* conn)
{
    Process* target = sub_0a7a3d0(&g_1769bb0, field<U32>(0x14));
    if (target) {
        Unk_BoxedValue a = { field<U32>(0x18), 0, 3 };
        Unk_BoxedValue b = { field<U32>(0x1c), 0, 2 };
        Unk_BoxedValue c = {}, d = {}, result;
        sub_0a71ca0(&result, NULL, 0, 0x97345dc1, target->m_pHandle, target->field_8c,
                    &a, &b, &c, &d);
    }
}

// Type 0x49, vtable 0x14b1d28.
// @func 0x003e1f40 sym=_ZN25NetEventTransferOwnershipD2Ev
// @func 0x003e1f50 sym=_ZN25NetEventTransferOwnershipD0Ev
NetEventTransferOwnership::~NetEventTransferOwnership()
{
}

// @func 0x003e1f60
void NetEventTransferOwnership::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0bff9c0(&field<U32>(0x18));
}

// @func 0x003e1f90
void NetEventTransferOwnership::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0bfeb40(field<U32>(0x18));
}

// @func 0x003e1fc0
void NetEventTransferOwnership::vf_20(Unk_NetEventConnection* conn)
{
    NdGameObject* object = sub_07eaa10(field<U32>(0x14));
    Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, field<U32>(0x18));
    if (object && player)
        sub_07e6440(object, (U64)player);
}

// Type 0x4a, vtable 0x14b1d80.
// @func 0x003e2010 sym=_ZN28NetEventDenyOwnershipRequestD2Ev
// @func 0x003e2020 sym=_ZN28NetEventDenyOwnershipRequestD0Ev
NetEventDenyOwnershipRequest::~NetEventDenyOwnershipRequest()
{
}

// @func 0x003e2030
void NetEventDenyOwnershipRequest::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
}

// @func 0x003e2040
void NetEventDenyOwnershipRequest::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
}

// @func 0x003e2050
void NetEventDenyOwnershipRequest::vf_20(Unk_NetEventConnection* conn)
{
    if (NdGameObject* object = sub_07eaa10(field<U32>(0x14)))
        Unk_NetVSlot<void (*)(NdGameObject*)>(object, 0x4a8)(object);
}

// Type 0x48, vtable 0x14b1dd8.
// @func 0x003e2070 sym=_ZN24NetEventRequestOwnershipD2Ev
// @func 0x003e2080 sym=_ZN24NetEventRequestOwnershipD0Ev
NetEventRequestOwnership::~NetEventRequestOwnership()
{
}

// @func 0x003e2090
void NetEventRequestOwnership::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0bff9c0(&field<U32>(0x18));
}

// @func 0x003e20c0
void NetEventRequestOwnership::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0bfeb40(field<U32>(0x18));
}

// @func 0x003e20f0
void NetEventRequestOwnership::vf_20(Unk_NetEventConnection* conn)
{
    NdGameObject* object = sub_07eaa10(field<U32>(0x14));
    Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, field<U32>(0x18));
    if (!object || !player)
        return;
    if (U8(sub_07e6480(object, reinterpret_cast<U64>(player))))
        sub_03da7f0(object, field<U32>(0x18));
    else
        sub_03da900(object, field<U32>(0x18));
}

// Type 0x4b, vtable 0x14b1e30.
// @func 0x003e2150 sym=_ZN13NetEventNetGoD2Ev
// @func 0x003e2160 sym=_ZN13NetEventNetGoD0Ev
NetEventNetGo::~NetEventNetGo()
{
}

// @func 0x003e2170
void NetEventNetGo::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0c00d50(&field<U32>(0x18));
}

// @func 0x003e21a0
void NetEventNetGo::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0c00d40(field<U32>(0x18));
}

// @func 0x003e21d0
void NetEventNetGo::vf_20(Unk_NetEventConnection* conn)
{
    Process* process = sub_0a7a3d0(&g_1769bb0, field<U32>(0x14));
    sub_03fe730(g_15dcaf0, process);
    if (SsInstance* instance = sub_0764c10(process))
        sub_0764980(instance, field<U32>(0x18), false);
}

// Type 0x58, vtable 0x14b1e88.
// @func 0x003e2220 sym=_ZN19NetEventClientNetGoD2Ev
// @func 0x003e2230 sym=_ZN19NetEventClientNetGoD0Ev
NetEventClientNetGo::~NetEventClientNetGo()
{
}

// @func 0x003e2240
void NetEventClientNetGo::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
    bs->sub_0c00d50(&field<U32>(0x18));
    bs->sub_0c00d50(&field<U32>(0x1c));
    bs->sub_0c00d50(&field<U32>(0x20));
    bs->sub_0bff9e0(&field<I32>(0x24));
}

// @func 0x003e2290
void NetEventClientNetGo::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
    bs->sub_0c00d40(field<U32>(0x18));
    bs->sub_0c00d40(field<U32>(0x1c));
    bs->sub_0c00d40(field<U32>(0x20));
    bs->sub_0bfedb0(field<I32>(0x24));
}

// @func 0x003e22e0
void NetEventClientNetGo::vf_20(Unk_NetEventConnection* conn)
{
    RECON_ASSERT(sub_03f3780(g_15d5d40), "g_netGameManager.IsHost()", NET_EVENT_FILE, "Execute", 0xb4e);
    Process* process = sub_0a7a3d0(&g_1769bb0, field<U32>(0x14));
    SsInstance* instance = sub_0764c10(process);
    if (!instance || instance->m_stateId != field<U32>(0x1c))
        return;
    if (field<U32>(0x20)) {
        sub_0766220(instance, field<U32>(0x20), field<I32>(0x24));
        sub_03dadd0(NULL, field<U32>(0x14), field<U32>(0x20), field<I32>(0x24), 0xffffffff);
    }
    sub_03dab00(process, field<U32>(0x18));
}

// Type 0x56, vtable 0x14b1ee0.
// @func 0x003e2390 sym=_ZN14NetEventNetSetD2Ev
// @func 0x003e23a0 sym=_ZN14NetEventNetSetD0Ev
NetEventNetSet::~NetEventNetSet()
{
}

// @func 0x003e23b0
void NetEventNetSet::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff940(&field<U8>(0x14));
    bs->sub_0c00d50(&field<U32>(0x18));
    bs->sub_0c00d50(&field<U32>(0x1c));
    switch (field<U8>(0x14)) {
    case 0: bs->sub_0bffa00(&field<float>(0x20)); break;
    case 1: bs->sub_0bff9c0(&field<U32>(0x20)); break;
    case 3:
    case 2: bs->sub_0bff9e0(&field<I32>(0x20)); break;
    }
}

// @func 0x003e2440
void NetEventNetSet::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe770(field<U8>(0x14));
    bs->sub_0c00d40(field<U32>(0x18));
    bs->sub_0c00d40(field<U32>(0x1c));
    switch (field<U8>(0x14)) {
    case 0: bs->sub_0bff020(field<float>(0x20)); break;
    case 1: bs->sub_0bfeb40(field<U32>(0x20)); break;
    case 3:
    case 2: bs->sub_0bfedb0(field<I32>(0x20)); break;
    }
}

// @func 0x003e24c0
void NetEventNetSet::vf_20(Unk_NetEventConnection* conn)
{
    switch (field<U8>(0x14)) {
    case 0: sub_03d3fa0(field<U32>(0x1c), field<U32>(0x18), field<float>(0x20)); break;
    case 1: sub_03d4070(field<U32>(0x1c), field<U32>(0x18), field<U32>(0x20)); break;
    case 2: sub_03d3ff0(field<U32>(0x1c), field<U32>(0x18), field<I32>(0x20)); break;
    case 3: sub_03d4030(field<U32>(0x1c), field<U32>(0x18), field<I32>(0x20) != 0); break;
    }
}

// Type 0x57, vtable 0x14b1f38.
// @func 0x003e2530 sym=_ZN19NetEventNetSetMultiD2Ev
// @func 0x003e2540 sym=_ZN19NetEventNetSetMultiD0Ev
NetEventNetSetMulti::~NetEventNetSetMulti()
{
}

// @func 0x003e2550
void NetEventNetSetMulti::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&field<I32>(0x14));
    for (I32 i = 0; i < field<I32>(0x14); ++i) {
        bs->sub_0bff940(&field<U8>(0x18 + i));
        bs->sub_0c00d50(&field<U32>(0x68 + i * 4));
        bs->sub_0bff9c0(&field<U32>(0xa8 + i * 4));
        bs->sub_0c00d50(&field<U32>(0x28 + i * 4));
    }
}

// @func 0x003e25e0
void NetEventNetSetMulti::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfedb0(field<I32>(0x14));
    // Q14: Use this loop form to match the index and address calculation.
    for (ptrdiff_t i = 0; i < field<I32>(0x14); ++i) {
        bs->sub_0bfe770(field<U8>(0x18 + i));
        bs->sub_0c00d40(field<U32>(0x68 + i * 4));
        bs->sub_0bfeb40(field<U32>(0xa8 + i * 4));
        bs->sub_0c00d40(field<U32>(0x28 + i * 4));
    }
}

// @func 0x003e2660
void NetEventNetSetMulti::vf_20(Unk_NetEventConnection* conn)
{
    for (I32 i = 0; i < field<I32>(0x14); ++i) {
        U32 id = field<U32>(0x28 + 4*i);
        U32 name = field<U32>(0x68 + 4*i);
        switch (field<U8>(0x18 + i)) {
        case 0: sub_03d3fa0(name, id, field<float>(0xa8 + 4*i)); break;
        case 1: sub_03d4070(name, id, field<U32>(0xa8 + 4*i)); break;
        case 2: sub_03d3ff0(name, id, field<I32>(0xa8 + 4*i)); break;
        case 3: sub_03d4030(name, id, field<I32>(0xa8 + 4*i) != 0); break;
        }
    }
}

// Type 0x55, vtable 0x14b1f90.
// @func 0x003e2750 sym=_ZN13NetEventDebugD2Ev
// @func 0x003e2760 sym=_ZN13NetEventDebugD0Ev
NetEventDebug::~NetEventDebug()
{
}

// @func 0x003e2770
void NetEventDebug::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&field<U32>(0x14));
    bs->sub_0bff9e0(&field<I32>(0x18));
    bs->sub_0bffb70(&field<U32>(0x1c));
}

// @func 0x003e27b0
void NetEventDebug::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfeb40(field<U32>(0x14));
    bs->sub_0bfedb0(field<I32>(0x18));
    bs->sub_0bff910((const I32*)&field<U32>(0x1c));
}

// @func 0x003e27f0
void NetEventDebug::vf_20(Unk_NetEventConnection* conn)
{
    if (field<U32>(0x14) == 0 && g_151f734[0xac]) {
        I32 frame = field<I32>(0x1c);
        new (g_15c2aa0) Clock(frame, true);
        g_1556124 = 0;
        sub_0a30870(&g_1568970, field<I32>(0x18) != 0);
    }
}

// Type 0x54, vtable 0x14b1fe8.
// @func 0x003e2860 sym=_ZN15NetEventNpdStatD2Ev
// @func 0x003e2870 sym=_ZN15NetEventNpdStatD0Ev
NetEventNpdStat::~NetEventNpdStat()
{
}

// @func 0x003e2880
void NetEventNpdStat::vf_10(Unk_BitStream* bs)
{
    field<U8>(0x14) = bs->sub_0bfe560(1);
    bs->sub_0bff9c0(&field<U32>(0x18));
    bs->sub_0bff9e0(&field<I32>(0x1c));
}

// @func 0x003e28c0
void NetEventNpdStat::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(field<U8>(0x14), 1, true);
    bs->sub_0bfeb40(field<U32>(0x18));
    bs->sub_0bfedb0(field<I32>(0x1c));
}

// @func 0x003e2900
void NetEventNpdStat::vf_20(Unk_NetEventConnection* conn)
{
    U8* slot = (U8*)g_15c1f80 + 0xf170 * field<U8>(0x14);
    U32 index = field<U32>(0x18);
    I32 delta = field<I32>(0x1c);
    U32* stats = (U32*)sub_03a6f50(slot);
    stats[2 + (size_t)index] += delta;
}

// Type 0x59, vtable 0x14b2040.
// @func 0x003e2940 sym=_ZN24NetEventLateJoinSyncDoneD2Ev
// @func 0x003e2950 sym=_ZN24NetEventLateJoinSyncDoneD0Ev
NetEventLateJoinSyncDone::~NetEventLateJoinSyncDone()
{
}

// @func 0x003e2960
void NetEventLateJoinSyncDone::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&field<U32>(0x14));
}

// @func 0x003e2970
void NetEventLateJoinSyncDone::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfeb40(field<U32>(0x14));
}

// @func 0x003e2980
void NetEventLateJoinSyncDone::vf_20(Unk_NetEventConnection* conn)
{
    NetEventLog();
    if (Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, field<U32>(0x14))) {
        NetEventLog();
        player->field_511 = 1;
        if (sub_03f02f0(g_15d5d40, player))
            sub_03f02f0(g_15d5d40, player)->field_511 = 1;
    }
}

// Type 0x5a, vtable 0x14b2098.
// @func 0x003e2a10 sym=_ZN28NetEventLateJoinSyncDoneHostD2Ev
// @func 0x003e2a20 sym=_ZN28NetEventLateJoinSyncDoneHostD0Ev
NetEventLateJoinSyncDoneHost::~NetEventLateJoinSyncDoneHost()
{
}

// @func 0x003e2a30
void NetEventLateJoinSyncDoneHost::vf_10(Unk_BitStream* bs)
{
}

// @func 0x003e2a40
void NetEventLateJoinSyncDoneHost::vf_18(Unk_BitStream* bs)
{
}

// @func 0x003e2a50
void NetEventLateJoinSyncDoneHost::vf_20(Unk_NetEventConnection* conn)
{
    NetEventLog();
    if (IsMeLateJoining())
        sub_03db220();
}

// Type 0x5d, vtable 0x14b20f0.
// @func 0x003e2a80 sym=_ZN20NetEventDebugCaptionD2Ev
// @func 0x003e2a90 sym=_ZN20NetEventDebugCaptionD0Ev
NetEventDebugCaption::~NetEventDebugCaption()
{
}

// @func 0x003e2aa0
void NetEventDebugCaption::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&field<U32>(0x14));
    bs->sub_0bffb70(&field<U32>(0x18));
    bs->sub_0bff9c0(&field<U32>(0x1c));
    bs->sub_0bffad0(&field<U8>(0x20), 256);
}

// @func 0x003e2af0
void NetEventDebugCaption::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfeb40(field<U32>(0x14));
    bs->sub_0bff910((const I32*)&field<U32>(0x18));
    bs->sub_0bfeb40(field<U32>(0x1c));
    bs->sub_0bff2f0(&field<U8>(0x20), 256);
}

// @func 0x003e2b40
void NetEventDebugCaption::vf_20(Unk_NetEventConnection* conn)
{
    Unk_NetPlayerTracker* player = sub_03f1850(g_15d5d40, field<U32>(0x14));
    Process* target = player ? Unk_ProcessFromHandle(player->field_08, player->field_10) : NULL;
    if (!target) {
        const Unk_ProcessHandle* h = sub_03f5870(g_15d5d40, field<U32>(0x14));
        if (!h || !(target = Unk_ProcessFromHandle(h->m_pRec, h->m_id)))
            return;
    }
    I32 frame = field<I32>(0x18);
    U32 packed = field<U32>(0x1c);
    float color[4];
    for (U32 i = 0; i < 4; ++i) {
        float channel = ((packed >> (8*i)) & 255) * (1.0f / 255.0f);
        if (channel > 1.0f)
            channel = 1.0f;
        color[i] = ((U32)(channel * 255.0f) & 255) / 255.0f;
    }
    sub_0037890(target, &field<U8>(0x20), &frame, color);
}

// Type 0x62, vtable 0x14b2148.
// @func 0x003e2d30 sym=_ZN18NetEventSetTensionD2Ev
// @func 0x003e2d40 sym=_ZN18NetEventSetTensionD0Ev
NetEventSetTension::~NetEventSetTension()
{
}

// @func 0x003e2d50
void NetEventSetTension::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&field<U32>(0x14));
}

// @func 0x003e2d60
void NetEventSetTension::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfeb40(field<U32>(0x14));
}

// @func 0x003e2d70
void NetEventSetTension::vf_20(Unk_NetEventConnection* conn)
{
    sub_0649d20(field<U32>(0x14), false);
}

// Type 0x74, vtable 0x14b21a0.
// @func 0x003e2d80 sym=_ZN29NetEventAddRespawnWeightPointD2Ev
// @func 0x003e2d90 sym=_ZN29NetEventAddRespawnWeightPointD0Ev
NetEventAddRespawnWeightPoint::~NetEventAddRespawnWeightPoint()
{
}

// @func 0x003e2da0
void NetEventAddRespawnWeightPoint::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x20));
    bs->sub_0bff9e0(&field<I32>(0x48));
    bs->sub_0bff9e0(&field<I32>(0x4c));
    bs->sub_0bff9e0(&field<I32>(0x50));
    bs->sub_0c00b40(&field<Unk_Vec4>(0x30));
    bs->sub_0bffa00(&field<float>(0x40));
    bs->sub_0bffa00(&field<float>(0x44));
}

// @func 0x003e2e10
void NetEventAddRespawnWeightPoint::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x20));
    bs->sub_0bfedb0(field<I32>(0x48));
    bs->sub_0bfedb0(field<I32>(0x4c));
    bs->sub_0bfedb0(field<I32>(0x50));
    bs->sub_0c00250(field<Unk_Vec4>(0x30));
    bs->sub_0bff020(field<float>(0x40));
    bs->sub_0bff020(field<float>(0x44));
}

// @func 0x003e2e80
void NetEventAddRespawnWeightPoint::vf_20(Unk_NetEventConnection* conn)
{
    sub_03f6990(g_15d5d40, &field<U8>(0x20));
}

// Type 0x75, vtable 0x14b21f8.
// @func 0x003e2e90 sym=_ZN31NetEventClearRespawnWeightPointD2Ev
// @func 0x003e2ea0 sym=_ZN31NetEventClearRespawnWeightPointD0Ev
NetEventClearRespawnWeightPoint::~NetEventClearRespawnWeightPoint()
{
}

// @func 0x003e2eb0
void NetEventClearRespawnWeightPoint::vf_10(Unk_BitStream* bs)
{
    bs->sub_0c00d50(&field<U32>(0x14));
}

// @func 0x003e2ec0
void NetEventClearRespawnWeightPoint::vf_18(Unk_BitStream* bs)
{
    bs->sub_0c00d40(field<U32>(0x14));
}

// @func 0x003e2ed0
void NetEventClearRespawnWeightPoint::vf_20(Unk_NetEventConnection* conn)
{
    if (U32 id = field<U32>(0x14))
        sub_03f6b20(g_15d5d40, id);
    else
        sub_03f6c80(g_15d5d40);
}

// Type 0x76, vtable 0x14b2250.
// @func 0x003e2ef0 sym=_ZN20NetEventSyncRespawnsD2Ev
// @func 0x003e2f00 sym=_ZN20NetEventSyncRespawnsD0Ev
NetEventSyncRespawns::~NetEventSyncRespawns()
{
}

// @func 0x003e2f10
void NetEventSyncRespawns::vf_10(Unk_BitStream* bs)
{
    for (int i = 0; i < 12; ++i) {
        bs->sub_0c00d50(&field<U32>(0x20 + i * 64));
        bs->sub_0bff9e0(&field<I32>(0x48 + i * 64));
        bs->sub_0bff9e0(&field<I32>(0x4c + i * 64));
        bs->sub_0bff9e0(&field<I32>(0x50 + i * 64));
        bs->sub_0c00b40(&field<Unk_Vec4>(0x30 + i * 64));
        bs->sub_0bffa00(&field<float>(0x40 + i * 64));
        bs->sub_0bffa00(&field<float>(0x44 + i * 64));
    }
}

// @func 0x003e2fb0
void NetEventSyncRespawns::vf_18(Unk_BitStream* bs)
{
    for (int i = 0; i < 12; ++i) {
        bs->sub_0c00d40(field<U32>(0x20 + i * 64));
        bs->sub_0bfedb0(field<I32>(0x48 + i * 64));
        bs->sub_0bfedb0(field<I32>(0x4c + i * 64));
        bs->sub_0bfedb0(field<I32>(0x50 + i * 64));
        bs->sub_0c00250(field<Unk_Vec4>(0x30 + i * 64));
        bs->sub_0bff020(field<float>(0x40 + i * 64));
        bs->sub_0bff020(field<float>(0x44 + i * 64));
    }
}

// @func 0x003e3050
void NetEventSyncRespawns::vf_20(Unk_NetEventConnection* conn)
{
    sub_03f6c80(g_15d5d40);
    sub_03f6cc0(g_15d5d40, &field<U8>(0x20));
}

// Type 0x77, vtable 0x14b22a8.
// @func 0x003e3080 sym=_ZN37NetEventSyncScriptMinRespawnWaitTimesD2Ev
// @func 0x003e3090 sym=_ZN37NetEventSyncScriptMinRespawnWaitTimesD0Ev
NetEventSyncScriptMinRespawnWaitTimes::~NetEventSyncScriptMinRespawnWaitTimes()
{
}

// @func 0x003e30a0
void NetEventSyncScriptMinRespawnWaitTimes::vf_10(Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&field<I32>(0x14));
    bs->sub_0bff920(&field<bool>(0x1c));
    bs->sub_0bff9e0(&field<I32>(0x18));
    bs->sub_0bff920(&field<bool>(0x1d));
}

// @func 0x003e30f0
void NetEventSyncScriptMinRespawnWaitTimes::vf_18(Unk_BitStream* bs)
{
    bs->sub_0bfedb0(field<I32>(0x14));
    bs->sub_0bfe6b0(field<bool>(0x1c));
    bs->sub_0bfedb0(field<I32>(0x18));
    bs->sub_0bfe6b0(field<bool>(0x1d));
}

// @func 0x003e3130
void NetEventSyncScriptMinRespawnWaitTimes::vf_20(Unk_NetEventConnection* conn)
{
    sub_03f6d00(g_15d5d40, &field<U8>(0x14));
    sub_03f6e50(g_15d5d40, &field<U16>(0x1c));
}

// @func 0x003e3160
void sub_03e3160()
{
    g_15cc268 = 0;
    new (&g_15d1278) Unk_NetEventStats;
}
