// t1ps4/src/game/net/net-event/net-event-pickup.cpp
// TU 448, 0x41c570..0x41f465, 74 functions. Reconstructed by net4.
// Path from assertion strings. Event names from g_14b1150 and vtable slots.
// Payload roles are inferred from the paired streams and their callers.
#include "unk/net-interaction-events.h"

using namespace Unk_InteractionEvents;
// Q14: Inline this helper to match its callers.

static inline void ReleasePickupEvent(Unk_GameNetEvent* event, Unk_AllocContext& releaseContext);

#define PICKUP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event/net-event-pickup.cpp"

// @func 0x0041c570 sym=_ZN24NetEventApprovedInteractC2Ev
NetEventApprovedInteract::NetEventApprovedInteract() : Unk_InteractionEvent(22, false)
{
}

// @func 0x0041c5a0 sym=_ZN24NetEventApprovedInteractC2Ejjj
NetEventApprovedInteract::NetEventApprovedInteract(U32 member, U32 who, U32 object) : Unk_InteractionEvent(22, false)
{
    m_14 = member;
    m_18 = who;
    m_1c = object;
    m_20 = *(I32*)(g_15c2aa0 + 0x10);
}

// @func 0x0041c5e0
void NetEventApprovedInteract::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_18);
    stream->sub_0bff9c0(&m_1c);
    stream->sub_0bff9e0(&m_20);
}

// @func 0x0041c630
void NetEventApprovedInteract::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfeb40(m_18);
    stream->sub_0bfeb40(m_1c);
    stream->sub_0bfedb0(m_20);
}

// @func 0x0041c680
void NetEventApprovedInteract::vf_20(Unk_NetEventConnection*)
{
    auto* t = sub_03f1850(g_15d5d40,m_14);
    if (g_151f734[0x1e])
        Mark();
    if (!t)
        return;
    auto* actor = Actor(t,m_18);
    auto* e = sub_0411b70(&g_15deb40,m_1c);
    auto* obj = e ? Unk_ProcessFromHandle(e->m_pRec,e->m_objId) : nullptr;
    if (obj) {
        void* control = Unk_NetVSlot<void*(*)(Process*)>(obj,0x1e8)(obj);
        Unk_NetVSlot<void(*)(void*,Process*,Process*,I32)>(control,0x30)(control,obj,actor,m_20);
    } else {
        Mark();
    }
}

// @func 0x0041c890
void sub_041c890(U32 member, U32 who, U32 object)
{
    Push();
    // Q14: the allocation context is this function's own local, below the inlined
    // Push/Release contexts in the frame [V].
    Unk_AllocContext context = {0x14};
    auto* event = new (&context, alignof(NetEventApprovedInteract)) NetEventApprovedInteract(member,who,object);
    auto* t = sub_03f1850(g_15d5d40,member);
    if (g_151f734[0x1e])
        Mark();
    if (t && t->vf_18())
        event->vf_20(nullptr);
    else
        sub_03f72e0(g_15d5d40,event,member);
    Release(event);
    PopAllocator();
}

// @func 0x0041c9d0 sym=_ZN22NetEventDeniedInteractC2Ev
NetEventDeniedInteract::NetEventDeniedInteract() : Unk_InteractionEvent(23, false)
{
}

// @func 0x0041ca00 sym=_ZN22NetEventDeniedInteractC2Ejjj
NetEventDeniedInteract::NetEventDeniedInteract(U32 member, U32 who, U32 object) : Unk_InteractionEvent(23, false)
{
    m_14 = member;
    m_18 = who;
    m_1c = object;
    if (auto* entry = sub_0411b70(&g_15deb40,object)) {
        m_20 = float(entry->m_ownerFrame) / 300.0f;
        m_24 = float(entry->m_addFrame) / 300.0f;
        m_28 = entry->m_owner0;
        m_2c = entry->m_owner1;
        m_30 = entry->m_locked;
        m_31 = true;
    } else {
        m_20 = m_24 = -1.0f;
        m_28 = m_2c = 0;
        m_30 = m_31 = false;
    }
}

// @func 0x0041cab0
void NetEventDeniedInteract::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_18);
    stream->sub_0bff9c0(&m_1c);
    stream->sub_0bffa00(&m_20);
    stream->sub_0bffa00(&m_24);
    m_28 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_2c);
    stream->sub_0bff920(&m_30);
    stream->sub_0bff920(&m_31);
}

// @func 0x0041cb40
void NetEventDeniedInteract::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfeb40(m_18);
    stream->sub_0bfeb40(m_1c);
    stream->sub_0bff020(m_20);
    stream->sub_0bff020(m_24);
    stream->sub_0bfe4b0(m_28, 13, true);
    stream->sub_0bfeb40(m_2c);
    stream->sub_0bfe6b0(m_30);
    stream->sub_0bfe6b0(m_31);
}

// @func 0x0041cbd0
void NetEventDeniedInteract::vf_20(Unk_NetEventConnection*)
{
    auto* t = sub_03f1850(g_15d5d40,m_14);
    auto* obj = sub_07eaa10(m_1c);
    if (g_151f734[0x1e] && t) {
        Mark();
        sub_03f1850(g_15d5d40,m_28);
        Mark();
        auto* owner = Owner(obj);
        if (!owner || !owner->vf_18()) {
            if (auto* e = sub_0411b70(&g_15deb40,m_1c))
                sub_03f1850(g_15d5d40,e->m_owner0);
            Mark();
        }
    }
    if (!t || !obj)
        return;
    if (auto* actor = Actor(t,m_18)) {
        Unk_BoxedValue result, args[4]{};
        sub_0a71ca0(&result,obj->m_pHandle,obj->field_8c,0x91a4997d,actor->m_pHandle,
                     actor->field_8c,args,args+1,args+2,args+3);
    }
}

// @func 0x0041ce80
void sub_041ce80(U32 member, U32 who, U32 object)
{
    Push();
    auto* event = Create<NetEventDeniedInteract>(member,who,object);
    sub_03f72e0(g_15d5d40,event,member);
    event->vf_20(nullptr);
    Release(event);
    PopAllocator();
}

// @func 0x0041cfe0 sym=_ZN23NetEventRequestInteractC2Ev
NetEventRequestInteract::NetEventRequestInteract() : Unk_InteractionEvent(21, false)
{
}

// @func 0x0041d010 sym=_ZN23NetEventRequestInteractC2Ejjj
NetEventRequestInteract::NetEventRequestInteract(U32 member, U32 who, U32 object) : Unk_InteractionEvent(21, false)
{
    m_14 = member;
    m_18 = who;
    m_1c = object;
}

// @func 0x0041d040
void NetEventRequestInteract::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_18);
    stream->sub_0bff9c0(&m_1c);
}

// @func 0x0041d080
void NetEventRequestInteract::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfeb40(m_18);
    stream->sub_0bfeb40(m_1c);
}

// @func 0x0041d0c0
void NetEventRequestInteract::vf_20(Unk_NetEventConnection*)
{
    Trace(m_14);
    if (sub_0411a30(&g_15deb40,m_1c,m_14,0)) {
        sub_0411ba0(&g_15deb40,m_1c,m_14,0);
        sub_041c890(m_14,m_18,m_1c);
    } else {
        sub_041ce80(m_14,m_18,m_1c);
        Trace(m_14);
    }
}

// @func 0x0041d1a0
void sub_041d1a0(Process* who, StringId32 id)
{
    auto* obj = sub_07eaa10(id);
    auto* owner = Owner(obj);
    auto* t = sub_03f42e0(g_15d5d40,who);
    if (!t)
        t = GetMeNetPlayerTracker(g_15d5d40,0);
    if (!owner || !t)
        return;
    U32 member = t->vf_00();
    U32 actor = ActorId(who);
    Push();
    auto* event = Create<NetEventRequestInteract>(member,actor,id);
    if (owner->vf_18()) {
        event->vf_20(nullptr);
    } else if (sub_0411a30(&g_15deb40,id,member,actor)) {
        if (auto* e = sub_0411b70(&g_15deb40,id))
            e->m_frame20 = g_156a480->field_250;
        auto h = Unk_NetHandleOf(who);
        Unk_BoxedValue args[4]{};
        Dispatch(h.m_pRec,h.m_id,0x53c09e85,args);
        if (g_151f734[0x1e])
            Mark();
        sub_03f74c0(g_15d5d40,event,obj);
    }
    Release(event);
    PopAllocator();
}

// @func 0x0041d480 sym=_ZN21NetEventAbortInteractC2Ev
NetEventAbortInteract::NetEventAbortInteract() : Unk_InteractionEvent(61, false)
{
}

// @func 0x0041d4b0 sym=_ZN21NetEventAbortInteractC2Ejjj
NetEventAbortInteract::NetEventAbortInteract(U32 member, U32 who, U32 object) : Unk_InteractionEvent(61, false)
{
    m_14 = member;
    m_18 = who;
    m_1c = object;
}

// @func 0x0041d4e0
void NetEventAbortInteract::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_18);
    stream->sub_0bff9c0(&m_1c);
}

// @func 0x0041d520
void NetEventAbortInteract::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfeb40(m_18);
    stream->sub_0bfeb40(m_1c);
}

// @func 0x0041d560
void NetEventAbortInteract::vf_20(Unk_NetEventConnection*)
{
    Trace(m_14);
    if (sub_0411a30(&g_15deb40,m_1c,m_14,m_18))
        sub_0411c20(&g_15deb40,m_1c);
}

// @func 0x0041d5e0
void sub_041d5e0(Process* who, U32 id)
{
    auto* obj = sub_07eaa10(id);
    auto* owner = Owner(obj);
    auto* t = sub_03f42e0(g_15d5d40,who);
    if (!t)
        t = GetMeNetPlayerTracker(g_15d5d40,0);
    if (!owner || !t)
        return;
    U32 member = t->vf_00();
    U32 actor = ActorId(who);
    Push();
    Unk_AllocContext releaseContext;
    Unk_AllocContext allocationContext = {0x14};
    auto* event = new (&allocationContext, alignof(NetEventAbortInteract)) NetEventAbortInteract(member,actor,id);
    if (auto* e = sub_0411b70(&g_15deb40,id))
        e->m_frame20 = 0;
    if (owner->vf_18()) {
        event->vf_20(nullptr);
    } else {
        if (g_151f734[0x1e])
            Mark();
        sub_03f74c0(g_15d5d40,event,obj);
    }
    ReleasePickupEvent(event, releaseContext);
    PopAllocator();
}

// @func 0x0041d7c0 sym=_ZN18NetEventOnInteractC2Ev
NetEventOnInteract::NetEventOnInteract() : Unk_InteractionEvent(24, false)
{
}

// @func 0x0041d7f0
void NetEventOnInteract::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    m_18 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_1c);
    stream->sub_0bff9c0(&m_20);
    stream->sub_0bffa00(&m_24);
}

// @func 0x0041d850
void NetEventOnInteract::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfe4b0(m_18, 13, true);
    stream->sub_0bfeb40(m_1c);
    stream->sub_0bfeb40(m_20);
    stream->sub_0bff020(m_24);
}

// @func 0x0041d8b0
void NetEventOnInteract::vf_20(Unk_NetEventConnection*)
{
    Forward(this,m_14);
    auto* t = sub_03f1850(g_15d5d40,m_18);
    if (g_151f734[0x1e])
        Mark();
    g_15deb40.SetLocked(m_20,true);
    auto* e = sub_0411b70(&g_15deb40,m_20);
    if (!e) {
        Mark();
        g_15deb40.RemoveNetInteractable(m_20,false);
        return;
    }
    if (t && t->vf_18())
        return;
    auto* obj = Unk_ProcessFromHandle(e->m_pRec,e->m_objId);
    // Original code calls through the resolved pointer without a further null check.
    void* control = Unk_NetVSlot<void*(*)(Process*)>(obj,0x1e8)(obj);
    Unk_NetVSlot<void(*)(void*,Process*,U32,float)>(control,0x38)(control,obj,m_18,m_24);
}

// @func 0x0041da50
void sub_041da50(NetEventOnInteract* event, U32 member, U32 owner, U32 id, U32 object, float delay)
{
    event->m_14 = member;
    event->m_18 = owner;
    event->m_1c = id;
    event->m_20 = object;
    event->m_24 = delay > -1.0f ? float(g_156a480->field_250) / 300.0f + delay : -1.0f;
}

// @func 0x0041da90
void sub_041da90(Process* who, StringId32 id, float delay)
{
    auto* obj = sub_07eaa10(id);
    auto* owner = Owner(obj);
    auto* t = sub_03f42e0(g_15d5d40,who);
    if (!t)
        t = GetMeNetPlayerTracker(g_15d5d40,0);
    if (!obj || !owner || !t)
        return;
    Push();
    Unk_AllocContext releaseContext;
    Unk_AllocContext allocationContext = {0x14};
    auto* event = new (&allocationContext, alignof(NetEventOnInteract)) NetEventOnInteract();
    U32 actor = ActorId(who);
    U32 member = owner->vf_00();
    sub_041da50(event,member,t->vf_00(),actor,id,delay);
    if (sub_07e6460(obj))
        event->vf_20(nullptr);
    else
        sub_03f72e0(g_15d5d40,event,owner->vf_00());
    ReleasePickupEvent(event, releaseContext);
    PopAllocator();
}

// @func 0x0041dc90 sym=_ZN19NetEventEndInteractC2Ev
NetEventEndInteract::NetEventEndInteract() : Unk_InteractionEvent(25, false)
{
}

// @func 0x0041dcc0
void NetEventEndInteract::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_18);
    stream->sub_0bff9e0(&m_1c);
}

// @func 0x0041dd00
void NetEventEndInteract::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfeb40(m_18);
    stream->sub_0bfedb0(m_1c);
}

// @func 0x0041dd40
void NetEventEndInteract::vf_20(Unk_NetEventConnection*)
{
    Forward(this,m_14);
    auto* e = sub_0411b70(&g_15deb40,m_18);
    if (g_151f734[0x1e])
        Mark();
    g_15deb40.SetLocked(m_18,false);
    if (e) {
        Unk_BoxedValue args[4]{};
        Dispatch(e->m_pRec,e->m_objId,0xb2f05c1d,args);
        args[0].m_type = 2;
        args[0].m_value = (U32)m_1c;
        Dispatch(e->m_pRec,e->m_objId,0x8932683e,args);
    }
}

// @func 0x0041def0
void sub_041def0(NetEventEndInteract* event, U32 member, U32 object, I32 value)
{
    event->m_14 = member;
    event->m_18 = object;
    event->m_1c = value;
}

// @func 0x0041df00
void sub_041df00(Character*, U32 id, I32 value)
{
    auto* obj = sub_07eaa10(id);
    if (!obj)
        return;
    auto* owner = Owner(obj);
    if (!owner)
        return;
    Push();
    Unk_AllocContext releaseContext;
    Unk_AllocContext allocationContext = {0x14};
    auto* event = new (&allocationContext, alignof(NetEventEndInteract)) NetEventEndInteract();
    sub_041def0(event,owner->vf_00(),id,value);
    if (sub_07e6460(obj))
        event->vf_20(nullptr);
    else
        sub_03f72e0(g_15d5d40,event,owner->vf_00());
    ReleasePickupEvent(event, releaseContext);
    PopAllocator();
}

// @func 0x0041e030 sym=_ZN30NetEventAddDroppedInteractableC2Ev
NetEventAddDroppedInteractable::NetEventAddDroppedInteractable() : Unk_InteractionEvent(26, true)
{
    m_14 = false;
    m_18 = m_1c = m_20 = 0;
    m_24 = ~0u;
    m_28 = m_2c = 0;
    m_30 = 0;
    m_31 = 0xff;
    m_40 = {{0,0,0,0},{0,0,0,1}};
    m_60 = m_64 = 0;
    m_68 = m_6a = 0;
}

// @func 0x0041e0b0
void NetEventAddDroppedInteractable::vf_10(Unk_BitStream* stream)
{
    stream->sub_0bff920(&m_14);
    m_18 = stream->sub_0bfe560(13);
    stream->sub_0c00d50(&m_1c);
    stream->sub_0bff9c0(&m_20);
    m_24 = stream->sub_0bfe560(2);
    stream->sub_0c00d50(&m_28);
    stream->sub_0c00d50(&m_2c);
    stream->sub_0bff960(&m_30);
    stream->sub_0bff940(&m_31);
    stream->sub_0c008c0(&m_40);
    stream->sub_0bffb70((U32*)&m_60);
    stream->sub_0c00d50(&m_64);
    stream->sub_0bff980(&m_68);
    stream->sub_0bff980(&m_6a);
    stream->sub_0c00d50(&m_6c);
}

// @func 0x0041e180
void NetEventAddDroppedInteractable::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe6b0(m_14);
    stream->sub_0bfe4b0(m_18, 13, true);
    stream->sub_0c00d40(m_1c);
    stream->sub_0bfeb40(m_20);
    stream->sub_0bfe4b0(m_24, 2, true);
    stream->sub_0c00d40(m_28);
    stream->sub_0c00d40(m_2c);
    stream->sub_0bfe810(m_30);
    stream->sub_0bfe770(m_31);
    stream->sub_0bffb90(&m_40);
    stream->sub_0bff910(&m_60);
    stream->sub_0c00d40(m_64);
    stream->sub_0bfe8b0(m_68);
    stream->sub_0bfe8b0(m_6a);
    stream->sub_0c00d40(m_6c);
}

// @func 0x0041e260
void NetEventAddDroppedInteractable::vf_20(Unk_NetEventConnection*)
{
    auto* t = sub_03f1850(g_15d5d40,m_18);
    if (sub_03f3780(g_15d5d40) && m_14)
        sub_03f6e70(g_15d5d40,this);
    if (!t || t->vf_18())
        return;

    Process* created = nullptr;
    switch (m_24) {
    case 0: {
        Unk_WeaponSpawnData data;
        data.m_78 = m_2c;
        data.m_7c = m_30;
        __builtin_memcpy(&data.m_00,&m_40,sizeof(m_40));
        data.m_61 = 1;
        data.m_a0 = m_6a;
        data.m_a2 = m_31;
        created = sub_06be8f0(&data);
        break;
    }
    case 1: {
        if (auto* spawner = sub_07a0730(g_1524a70.field_48,m_28)) {
            Unk_SpawnInfo_14ed1f0 info(0x683456b5u);
            info.field_58 = spawner;
            info.field_20 = &m_40;
            info.field_60 = m_6c;
            info.field_3c = 2;
            created = sub_0a80bb0(&info,nullptr);
        }
        break;
    }
    case 2: {
        // [V] Stack payload at rbp-0x108, pair at offsets 0x18 and 0x1a.
        U32 data[7] = {0,0,0,0,0x8ab68ecb,m_2c,U32(m_68) | (U32(m_6a)<<16)};
        Unk_SpawnInfo_14ed1f0 info(0x262e333bu);
        info.field_28 = data;
        info.field_20 = &m_40;
        info.field_60 = m_6c;
        created = sub_0a80bb0(&info,nullptr);
        break;
    }
    case 3: {
        U32 data[10] = {0,0,0,0,0x5013b188,m_2c,0,0,U32(m_30),0};
        Unk_SpawnInfo_14ed1f0 info(0x5904944au);
        info.field_20 = &m_40;
        info.field_28 = data;
        info.field_60 = m_6c;
        info.field_10 = g_1769bb0.field_c0;
        created = sub_0a80bb0(&info,nullptr);
        break;
    }
    default:
        RECON_ASSERT(false,"false",PICKUP_FILE,"Execute",0x2db);
    }
    sub_04116e0(&g_15deb40,m_18,m_20);
    if (!created) {
        RECON_ASSERT(false,"pNewObject",PICKUP_FILE,"Execute",0x2e2);
    } else {
        sub_0a802f0(created,m_1c);
        I32 frame = m_60;
        if (!g_15deb40.AddNetInteractable(created,&frame)) {
            Mark();
            RECON_ASSERTF(false,"false",PICKUP_FILE,"Execute",0x2eb,
                          "NetEventAddDroppedInteractable - failed to add weapon!\n");
        }
        if (sub_03f3780(g_15d5d40) && m_24 != 1)
            g_160e7d0.AddWeapon(Unk_NetHandleOf(created));
        if (m_64) {
            if (auto* level = sub_079f760(g_1524a70.field_48,m_64))
                sub_0a7f3f0(created,(void*)level);
        }
    }
    if (g_151f734[0x1e]) {
        Mark(6);
        Mark(6);
    }
}

// @func 0x0041e7b0
void sub_041e7b0(NetEventAddDroppedInteractable* event, Process* pickup,
                  const I32* frame, U32 member, U32 index)
{
    event->m_18 = member;
    event->m_1c = pickup->field_a8;
    event->m_20 = index;
    auto loc = ((BoundFrame*)((U8*)pickup+0xd0))->GetLocatorWs();
    __builtin_memcpy(&event->m_40,&loc,sizeof(loc));
    event->m_60 = *frame;
    if (auto* w = sub_06be870(pickup)) {
        event->m_24 = 0;
        event->m_2c = sub_06c0f30(w);
        event->m_30 = Unk_NetVSlot<I32(*)(ProcessWeaponBase*)>(w,0x6b8)(w);
        event->m_68 = 0;
        U32 packed = *(U32*)((U8*)w+0x710);
        event->m_6a = packed;
        event->m_31 = packed >> 16;
    } else if (auto* obj = sub_02da010(pickup)) {
        event->m_24 = 1;
        if (U8* data = Unk_NetVSlot<U8*(*)(PushObject*)>(obj,0x138)(obj))
            event->m_28 = *(U32*)(data+0x28);
    } else if (auto* p = (U8*)sub_06755c0(pickup)) {
        event->m_24 = 2;
        event->m_2c = *(U32*)(p+0x500);
        event->m_30 = p[0x518];
        U32 pair = *(U32*)(p+0x504);
        event->m_68 = pair;
        event->m_6a = pair >> 16;
    } else if (auto* p = (U8*)sub_02c0810(pickup)) {
        event->m_24 = 3;
        event->m_2c = *(U32*)(p+0x504);
        event->m_30 = p[0x508];
    }
    RECON_ASSERTF(event->m_24 != ~0u,"m_pickupType != kPickupTypeInvalid",PICKUP_FILE,"Fill",0x32f,
                  "NetEventAddDroppedInteractable - unsupported type %s",pickup->field_28);
    if (pickup->m_pLevel)
        event->m_64 = *(U32*)((U8*)pickup->m_pLevel+0x74);
    event->m_6c = Unk_NetVSlot<U32(*)(Process*)>(pickup,0x260)(pickup);
    if (g_151f734[0x1e]) {
        Mark(2);
        Mark(2);
    }
}

// @func 0x0041ea00
void sub_041ea00(NdGameObject* pickup)
{
    if (!pickup) {
        RECON_ASSERT(false,"pPickup",PICKUP_FILE,"SendNetEventAddDroppedInteractable",0x343);
        return;
    }
    auto* t = GetMeNetPlayerTracker(g_15d5d40,0);
    if (!t) {
        RECON_ASSERT(false,"pMeTracker",PICKUP_FILE,"SendNetEventAddDroppedInteractable",0x348);
        return;
    }
    auto* w = sub_06be870(pickup);
    if (w && (((U8*)w)[0x748] & 0x10))
        return;
    I32 frame = g_156a480->field_250;
    U32 index = sub_04116d0(&g_15deb40);
    sub_0a802f0(pickup,sub_04116e0(&g_15deb40,t->vf_00(),index));
    I32 stamp = frame;
    if (!g_15deb40.AddNetInteractable(pickup,&stamp)) {
        Mark();
        RECON_ASSERTF(false,"false",PICKUP_FILE,"SendNetEventAddDroppedInteractable",0x35b,
                      "NetEventAddDroppedInteractable - failed to add pickup\n");
    }
    Push();
    auto* event = Create<NetEventAddDroppedInteractable>();
    sub_041e7b0(event,pickup,&frame,t->vf_00(),index);
    if (sub_07e6460(pickup)) {
        sub_03f6e70(g_15d5d40,event);
    } else {
        event->m_14 = true;
        sub_03f7660(g_15d5d40,event);
    }
    Release(event);
    PopAllocator();
}

// @func 0x0041ecd0
void sub_041ecd0(U32 member)
{
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_f8,SendNetEventAddDroppedInteractable,(void*)(uintptr_t)member);
}

// @func 0x0041ecf0
bool SendNetEventAddDroppedInteractable(Process* obj, void* data)
{
    if (!sub_0a7f180(obj,0xff44a856) && !sub_0a7f180(obj,0x1a3fd7c7))
        return true;
    auto* w = (Process*)sub_06be870(obj);
    if (!w)
        return true;
    auto* entry = sub_0411b70(&g_15deb40,w->field_a8);
    if (!entry)
        return true;
    auto* me = GetMeNetPlayerTracker(g_15d5d40,0);
    if (!me) {
        RECON_ASSERT(false,"pMeTracker",PICKUP_FILE,"SendNetEventAddDroppedInteractable",0x375);
        return true;
    }
    Push();
    auto* event = Create<NetEventAddDroppedInteractable>();
    I32 stamp = entry->m_addFrame;
    sub_041e7b0(event,w,&stamp,me->vf_00(),0);
    sub_03f72e0(g_15d5d40,event,(U32)(uintptr_t)data);
    Release(event);
    PopAllocator();
    return true;
}

// @func 0x0041eee0 sym=_ZN26NetEventRemoveInteractableC2Ev
NetEventRemoveInteractable::NetEventRemoveInteractable() : Unk_InteractionEvent(27, false)
{
    m_14 = 0;
}

// @func 0x0041ef10
void NetEventRemoveInteractable::vf_10(Unk_BitStream* stream)
{
    stream->sub_0c00d50(&m_14);
}

// @func 0x0041ef20
void NetEventRemoveInteractable::vf_18(Unk_BitStream* stream)
{
    stream->sub_0c00d40(m_14);
}

// @func 0x0041ef30
void NetEventRemoveInteractable::vf_20(Unk_NetEventConnection*)
{
    if (g_151f734[0x1e])
        Mark();
    g_15deb40.RemoveNetInteractable(m_14,true);
}

// @func 0x0041ef80
void sub_041ef80(NetEventRemoveInteractable* event, U32 id)
{
    event->m_14 = id;
}

// @func 0x0041ef90
void sub_041ef90(U32 id)
{
    Push();
    auto* event = Create<NetEventRemoveInteractable>();
    event->m_14 = id;
    sub_03f6e70(g_15d5d40,event);
    event->vf_20(nullptr);
    Release(event);
    PopAllocator();
}

// @func 0x0041f060 sym=_ZN27NetEventSetInteractableAmmoC2Ev
NetEventSetInteractableAmmo::NetEventSetInteractableAmmo() : Unk_InteractionEvent(28, false)
{
    m_14 = m_18 = 0;
}

// @func 0x0041f090 sym=_ZN27NetEventSetInteractableAmmoC2Eji
NetEventSetInteractableAmmo::NetEventSetInteractableAmmo(U32 id, I32 ammo) : Unk_InteractionEvent(28, false)
{
    m_14 = id;
    m_18 = ammo;
}

// @func 0x0041f0c0
void NetEventSetInteractableAmmo::vf_10(Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&m_14);
    stream->sub_0bff9e0(&m_18);
}

// @func 0x0041f0f0
void NetEventSetInteractableAmmo::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfeb40(m_14);
    stream->sub_0bfedb0(m_18);
}

// @func 0x0041f120
void NetEventSetInteractableAmmo::vf_20(Unk_NetEventConnection*)
{
    auto* e = sub_0411b70(&g_15deb40,m_14);
    if (!e)
        return;
    // Q14: Guard both process ID loads with the record test.
    auto* obj = sub_06be870((e->m_pRec ? Unk_ProcessFromHandle(e->m_pRec,e->m_objId) : nullptr));
    if (obj) {
        Unk_NetVSlot<void(*)(ProcessWeaponBase*,I32,float)>(obj,0x6a8)(obj,m_18,1.0f);
    } else if (auto* other = sub_06755c0((e->m_pRec ? Unk_ProcessFromHandle(e->m_pRec,e->m_objId) : nullptr))) {
        *(I32*)((U8*)other+0x518) = m_18;
    }
}

// @func 0x0041f280
void sub_041f280(U32 id, I32 ammo)
{
    Push();
    // Q14: the allocation context is this function's own local, below the inlined
    // Push/Release contexts in the frame [V].
    Unk_AllocContext context = {0x14};
    auto* event = new (&context, alignof(NetEventSetInteractableAmmo)) NetEventSetInteractableAmmo(id,ammo);
    sub_03f6e70(g_15d5d40,event);
    Release(event);
    PopAllocator();
}

// @func 0x0041f350 sym=_ZN24NetEventApprovedInteractD2Ev
// @func 0x0041f360 sym=_ZN24NetEventApprovedInteractD0Ev
NetEventApprovedInteract::~NetEventApprovedInteract()
{
}

// @func 0x0041f370 sym=_ZN22NetEventDeniedInteractD2Ev
// @func 0x0041f380 sym=_ZN22NetEventDeniedInteractD0Ev
NetEventDeniedInteract::~NetEventDeniedInteract()
{
}

// @func 0x0041f390 sym=_ZN23NetEventRequestInteractD2Ev
// @func 0x0041f3a0 sym=_ZN23NetEventRequestInteractD0Ev
NetEventRequestInteract::~NetEventRequestInteract()
{
}

// @func 0x0041f3b0 sym=_ZN21NetEventAbortInteractD2Ev
// @func 0x0041f3c0 sym=_ZN21NetEventAbortInteractD0Ev
NetEventAbortInteract::~NetEventAbortInteract()
{
}

// @func 0x0041f3d0 sym=_ZN18NetEventOnInteractD2Ev
// @func 0x0041f3e0 sym=_ZN18NetEventOnInteractD0Ev
NetEventOnInteract::~NetEventOnInteract()
{
}

// @func 0x0041f3f0 sym=_ZN19NetEventEndInteractD2Ev
// @func 0x0041f400 sym=_ZN19NetEventEndInteractD0Ev
NetEventEndInteract::~NetEventEndInteract()
{
}

// @func 0x0041f410 sym=_ZN30NetEventAddDroppedInteractableD2Ev
// @func 0x0041f420 sym=_ZN30NetEventAddDroppedInteractableD0Ev
NetEventAddDroppedInteractable::~NetEventAddDroppedInteractable()
{
}

// @func 0x0041f430 sym=_ZN26NetEventRemoveInteractableD2Ev
// @func 0x0041f440 sym=_ZN26NetEventRemoveInteractableD0Ev
NetEventRemoveInteractable::~NetEventRemoveInteractable()
{
}

// @func 0x0041f450 sym=_ZN27NetEventSetInteractableAmmoD2Ev
// @func 0x0041f460 sym=_ZN27NetEventSetInteractableAmmoD0Ev
NetEventSetInteractableAmmo::~NetEventSetInteractableAmmo()
{
}
// Q14: Inline this helper to match its callers.

static inline void ReleasePickupEvent(Unk_GameNetEvent* event, Unk_AllocContext& releaseContext)
{
    if (--event->m_refCount == 0) {
        sub_0c7cfe0("",0,"");
        releaseContext.field_00 = 0x14;
        sub_0c7e290(&releaseContext);
        delete event;
    }
}
