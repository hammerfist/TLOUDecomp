// t1ps4/src/game/net/net-event/net-event-carry-object.cpp
// TU 449, 0x41f470..0x4226b5, 75 functions. Reconstructed by net4.
// Path from assertion strings. Event names from g_14b1150 and vtable slots.
// Payload roles are inferred from the paired streams and their callers.
#include "unk/net-interaction-events.h"

using namespace Unk_InteractionEvents;

#define CARRY_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event/net-event-carry-object.cpp"

static inline __m128 UnitAxis(__m128 v)
{
    return v * UnkV_RsqrtNR(UnkV_Dot3(v,v));
}

static inline bool AxisAgrees(__m128 axis, __m128 a, __m128 b)
{
    __m128 cross = _mm_permute_ps(a*_mm_permute_ps(b,9) - b*_mm_permute_ps(a,9),9);
    __m128 dot = UnkV_Dot3(axis,UnitAxis(cross));
    return _mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(0.99939084f),dot)) == 15;
}

// Quaternion basis and the three cyclic cross-product checks in 0x420670 and 0x420b90.
static inline bool IsOrthogonal(const Locator& loc)
{
    __m128 q = loc.m_rot.m;
    __m128 twice = q + q;
    __m128 squares = q * twice;
    __m128 diag = _mm_set1_ps(1.0f) - _mm_permute_ps(squares,9) - _mm_permute_ps(squares,0x12);
    __m128 yzx = _mm_permute_ps(q,9), zxy = _mm_permute_ps(q,0x12);
    __m128 w = _mm_permute_ps(twice,0xff);
    __m128 plus = zxy*twice + yzx*w;
    __m128 minus = yzx*twice - zxy*w;
    __m128 x = UnitAxis((__m128){diag[0],plus[1],minus[2],0});
    __m128 y = UnitAxis((__m128){minus[0],diag[1],plus[2],0});
    __m128 z = UnitAxis((__m128){plus[0],minus[1],diag[2],0});
    return AxisAgrees(x,y,z) && AxisAgrees(y,z,x) && AxisAgrees(z,x,y);
}

static inline void AddCarry(CarryObject* object)
{
    I32 frame = 0;
    if (!g_15deb40.AddNetInteractable(object,&frame))
        Mark();
}

static inline void SetCarryOwner(CarryObject* object, Process* owner)
{
    object->field_640 = (U64)owner->m_pHandle;
    object->field_648 = owner->field_8c;
}

// @func 0x0041f470 sym=_ZN25NetEventSecureCarryObjectC2Ev
NetEventSecureCarryObject::NetEventSecureCarryObject() : Unk_InteractionEvent(31, false)
{
    m_14 = 0;
    m_18 = 0;
    m_1c = 0;
    m_24 = 0;
    m_28 = 0;
}

// @func 0x0041f4c0 sym=_ZN25NetEventSecureCarryObjectC2Ejjjjjj
NetEventSecureCarryObject::NetEventSecureCarryObject(U32 member, U32 a, U32 b, U32 id, U32 c, U32 d) : Unk_InteractionEvent(31, false)
{
    m_14 = member;
    m_18 = a;
    m_1c = b;
    m_20 = id;
    m_24 = c;
    m_28 = d;
}

// @func 0x0041f510
void NetEventSecureCarryObject::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0c00d50(&m_18);
    stream->sub_0c00d50(&m_1c);
    stream->sub_0bff9c0(&m_20);
    stream->sub_0c00d50(&m_24);
    stream->sub_0c00d50(&m_28);
}

// @func 0x0041f570
void NetEventSecureCarryObject::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0c00d40(m_18);
    stream->sub_0c00d40(m_1c);
    stream->sub_0bfeb40(m_20);
    stream->sub_0c00d40(m_24);
    stream->sub_0c00d40(m_28);
}

// @func 0x0041f5d0
void NetEventSecureCarryObject::vf_20(Unk_NetEventConnection*)
{
    if (*(U32*)(g_15d5d40+0x57ac))
        return;
    if (sub_03f3780(g_15d5d40))
        sub_03f6e70(g_15d5d40,this);
    if (g_151f734[0x1d])
        Mark();
    if (m_18 && sub_0411b70(&g_15deb40,m_18))
        g_15deb40.RemoveNetInteractable(m_18,true);
    sub_04116e0(&g_15deb40,m_14,m_20);
    auto* spawner = sub_07a0730(g_1524a70.field_48,m_24);
    auto* owner = sub_07eaa10(m_28);
    if (!spawner || !owner)
        return;

    Unk_SpawnInfo_14ed1f0 info(0x310f465e,g_1769bb0.field_f8);
    info.field_58 = spawner;
    Locator loc = owner->m_boundFrame.GetLocatorWs();
    info.field_20 = &loc;
    info.field_3c = 1;
    auto* obj = (CarryObject*)sub_0a80bb0(&info,nullptr);
    if (!obj)
        return;
    sub_0a802f0(obj,m_1c);
    obj->sub_07cddc0(owner->m_boundFrame);
    SetCarryOwner(obj,owner);
    AddCarry(obj);

    U32 member = 0;
    I32 index = -1;
    if (auto* t = sub_03f1850(g_15d5d40,m_14)) {
        obj->field_634 = t->field_214;
        member = t->vf_00();
        index = t->field_214;
    }
    Unk_BoxedValue args[4] = {{obj->vf_d0(),0,3},{member,0,2},{U32(index),0,2},{}};
    sub_0777390(&g_1642b90,0xab4ca7c8,args,args+1,args+2,args+3);
}

// @func 0x0041f870
void sub_041f870(Character* player, Process* object, Process* owner)
{
    auto* t = sub_03f42e0(g_15d5d40,player);
    if (!owner || !object || !t)
        return;
    U32 index = sub_04116d0(&g_15deb40);
    U32 name = sub_04116e0(&g_15deb40,t->vf_00(),index);
    Push();
    // Event allocation precedes the virtual queries.
    auto* event = Create<NetEventSecureCarryObject>();
    event->m_14 = t->vf_00();
    event->m_18 = object->field_a8;
    event->m_1c = name;
    event->m_20 = index;
    event->m_24 = ((CarryObject*)object)->vf_190();
    event->m_28 = owner->field_a8;
    if (sub_03f3780(g_15d5d40))
        event->vf_20(nullptr);
    else
        sub_03f7660(g_15d5d40,event);
    Release(event);
    PopAllocator();
}

// @func 0x0041fa00 sym=_ZN24NetEventSecuredFlagScoreC2Ev
NetEventSecuredFlagScore::NetEventSecuredFlagScore() : Unk_InteractionEvent(32, true)
{
    m_14 = m_18 = 0;
}

// @func 0x0041fa30 sym=_ZN24NetEventSecuredFlagScoreC2Ejj
NetEventSecuredFlagScore::NetEventSecuredFlagScore(U32 id, U32 member) : Unk_InteractionEvent(32, true)
{
    m_14 = id;
    m_18 = member;
}

// @func 0x0041fa60
void NetEventSecuredFlagScore::vf_10(Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&m_14);
    m_18 = stream->sub_0bfe560(13);
}

// @func 0x0041fa90
void NetEventSecuredFlagScore::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfeb40(m_14);
    stream->sub_0bfe4b0(m_18, 13, true);
}

// @func 0x0041fad0
void NetEventSecuredFlagScore::vf_20(Unk_NetEventConnection*)
{
    if (auto* tracker = sub_03f1850(g_15d5d40,m_18))
        sub_03d0620(g_15c3b60+0x68,tracker,m_14);
}

// @func 0x0041fb10
void sub_041fb10(U32 amount, I32 index)
{
    if (*(I32*)(g_15d5d40 + 0x57a8) != 3)
        return;
    U32 member = 0;
    for (U32 i=0; i<8; ++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (t && ((U8*)t)[0xe0] && t->field_214 == index)
            member = t->vf_00();
    }
    if (!member)
        return;
    auto* event = Create<NetEventSecuredFlagScore>(amount,member);
    sub_03f6e70(g_15d5d40,event);
    event->vf_20(nullptr);
    Release(event);
}

// @func 0x0041fd70
CarryObject* sub_041fd70(U32 member, U32 object)
{
    if (auto* t = sub_03f1850(g_15d5d40,member)) {
        // Q14: Test the record before loading its process ID.
        auto* p = sub_03aded0((t->field_08 ? Unk_ProcessFromHandle(t->field_08,t->field_10) : nullptr));
        if (p) {
            auto* carry = Unk_NetVSlot<CarryObject*(*)(Process*)>(p,0x9a8)(p);
            if (carry)
                return carry;
        }
    }
    return sub_02c1ad0((Process*)sub_07eaa10(object));
}

// @func 0x0041fe40 sym=_ZN25NetEventStartPackOrDeployC2Ev
NetEventStartPackOrDeploy::NetEventStartPackOrDeploy() : Unk_InteractionEvent(33, false)
{
    m_1c = m_20 = 0;
}

// @func 0x0041fe70 sym=_ZN25NetEventStartPackOrDeployC2Ejjbf
NetEventStartPackOrDeploy::NetEventStartPackOrDeploy(U32 member, U32 id, bool mode, float duration) : Unk_InteractionEvent(33, false)
{
    m_14 = member;
    m_18 = id;
    m_24 = mode;
    m_1c = g_156a480->field_250;
    m_20 = m_1c + I32(duration * 300.0f);
}

// @func 0x0041fee0
void NetEventStartPackOrDeploy::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0c00d50(&m_18);
    stream->sub_0bffb70((U32*)&m_1c);
    stream->sub_0bffb70((U32*)&m_20);
    stream->sub_0bff920(&m_24);
}

// @func 0x0041ff40
void NetEventStartPackOrDeploy::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0c00d40(m_18);
    stream->sub_0bff910(&m_1c);
    stream->sub_0bff910(&m_20);
    stream->sub_0bfe6b0(m_24);
}

// @func 0x0041ffa0
void NetEventStartPackOrDeploy::vf_20(Unk_NetEventConnection*)
{
    if (auto* obj = sub_041fd70(m_14,m_18)) {
        I32 start = m_1c, end = m_20;
        obj->sub_02c94a0(m_24,&start,&end);
    }
}

// @func 0x0041fff0
void sub_041fff0(Character* player, Process* object, bool mode, float duration)
{
    auto* t = sub_03f4800(g_15d5d40,(Process*)player);
    if (!object || !t)
        return;
    Unk_AllocContext context = {0x14};
    auto* event = new (&context, 8) NetEventStartPackOrDeploy(t->vf_00(),object->field_a8,mode,duration);
    sub_03f6e70(g_15d5d40,event);
    Release(event);
    I32 start = g_156a480->field_250;
    I32 end = start + I32(duration * 300.0f);
    ((CarryObject*)object)->sub_02c94a0(mode,&start,&end);
}

// @func 0x00420140 sym=_ZN24NetEventStopPackOrDeployC2Ev
NetEventStopPackOrDeploy::NetEventStopPackOrDeploy() : Unk_InteractionEvent(34, false)
{
}

// @func 0x00420170 sym=_ZN24NetEventStopPackOrDeployC2Ejj
NetEventStopPackOrDeploy::NetEventStopPackOrDeploy(U32 member, U32 id) : Unk_InteractionEvent(34, false)
{
    m_14 = member;
    m_18 = id;
}

// @func 0x004201a0
void NetEventStopPackOrDeploy::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_18);
}

// @func 0x004201d0
void NetEventStopPackOrDeploy::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfeb40(m_18);
}

// @func 0x00420210
void NetEventStopPackOrDeploy::vf_20(Unk_NetEventConnection*)
{
    if (auto* obj = sub_041fd70(m_14,m_18))
        obj->sub_02c9500();
}

// @func 0x00420240
void sub_0420240(Character* player, Process* object)
{
    auto* t = sub_03f4800(g_15d5d40,(Process*)player);
    if (!object || !t)
        return;
    Unk_AllocContext context = {0x14};
    auto* event = new (&context, 8) NetEventStopPackOrDeploy(t->vf_00(),object->field_a8);
    sub_03f6e70(g_15d5d40,event);
    Release(event);
    ((CarryObject*)object)->sub_02c9500();
}

// @func 0x00420320 sym=_ZN24NetEventSpawnCarryObjectC2Ev
NetEventSpawnCarryObject::NetEventSpawnCarryObject() : Unk_InteractionEvent(35, false)
{
}

// @func 0x00420350 sym=_ZN24NetEventSpawnCarryObjectC2Ejj
NetEventSpawnCarryObject::NetEventSpawnCarryObject(U32 a, U32 b) : Unk_InteractionEvent(35, false)
{
    m_14 = a;
    m_18 = b;
}

// @func 0x00420380
void NetEventSpawnCarryObject::vf_10(Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&m_14);
    stream->sub_0bff9c0(&m_18);
}

// @func 0x004203b0
void NetEventSpawnCarryObject::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfeb40(m_14);
    stream->sub_0bfeb40(m_18);
}

// @func 0x004203e0
void NetEventSpawnCarryObject::vf_20(Unk_NetEventConnection*)
{
    if (g_151f734[0x1d])
        Mark();
    if (!m_14)
        return;
    auto* spawner = sub_07a0730(g_1524a70.field_48,m_14);
    if (!spawner)
        return;
    if (auto* old = Unk_ProcessFromHandle(spawner->m_hProcess,spawner->m_processId))
        g_15deb40.RemoveNetInteractable(old->field_a8,true);
    if (!m_18) {
        sub_0796530(spawner,nullptr,nullptr,0,0,~0u);
    } else if (auto* source = sub_07a0730(g_1524a70.field_48,m_18)) {
        auto loc = sub_0795d20(source);
        auto* obj = (NdLocatableObject*)sub_0796530(spawner,nullptr,&loc,0,0,~0u);
        obj->sub_07cddc0(sub_0796fb0(source));
    }
}

// @func 0x00420560
void sub_0420560(U32 a, U32 b)
{
    Push();
    // Q14: the allocation context is this function's own local, below the inlined
    // Push/Release contexts in the frame [V].
    Unk_AllocContext context = {0x14};
    // The allocation asks for 16-byte alignment [V 0x420598]; the header layout of
    // NetEventSpawnCarryObject is only 8-aligned.  UNRESOLVED: the 16-aligned member.
    auto* event = new (&context, 16) NetEventSpawnCarryObject(a,b);
    sub_03f6e70(g_15d5d40,event);
    event->vf_20(nullptr);
    Release(event);
    PopAllocator();
}

// @func 0x00420640 sym=_ZN23NetEventCarryObjectDropC2Ev
NetEventCarryObjectDrop::NetEventCarryObjectDrop() : Unk_InteractionEvent(36, false)
{
}

// @func 0x00420670 sym=_ZN23NetEventCarryObjectDropC2EjP11CarryObjectjb
NetEventCarryObjectDrop::NetEventCarryObjectDrop(U32 member, CarryObject* obj, U32 index, bool moving)
    : Unk_InteractionEvent(36,false)
{
    m_14 = member;
    m_18 = obj->field_a8;
    m_1c = index;
    m_20 = obj->vf_190();
    m_90 = float(g_156a480->field_250) / 300.0f;
    m_30 = obj->m_boundFrame;
    m_94 = moving;
    auto loc = m_30.GetLocatorWs();
    RECON_ASSERT(IsOrthogonal(loc),"IsOrthogonal(&xForm)",CARRY_FILE,"NetEventCarryObjectDrop",0x1b7);
}

// @func 0x00420aa0
void NetEventCarryObjectDrop::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(13);
    stream->sub_0bff9c0(&m_18);
    stream->sub_0bff9c0(&m_1c);
    stream->sub_0bff9c0(&m_20);
    sub_037cf60(stream, &m_30);
    stream->sub_0bffa00(&m_90);
    stream->sub_0bff920(&m_94);
}

// @func 0x00420b10
void NetEventCarryObjectDrop::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14, 13, true);
    stream->sub_0bfeb40(m_18);
    stream->sub_0bfeb40(m_1c);
    stream->sub_0bfeb40(m_20);
    sub_037cdc0(stream, &m_30);
    stream->sub_0bff020(m_90);
    stream->sub_0bfe6b0(m_94);
}

// @func 0x00420b90
void NetEventCarryObjectDrop::vf_20(Unk_NetEventConnection*)
{
    if (sub_03f3780(g_15d5d40))
        sub_03f6e70(g_15d5d40,this);
    if (g_151f734[0x1d])
        Mark();
    if (sub_03f4960(g_15d5d40,m_14))
        return;
    auto* spawner = sub_07a0730(g_1524a70.field_48,m_20);
    if (!spawner)
        return;
    Unk_SpawnInfo_14ed1f0 info(0x310f465e,g_1769bb0.field_f8);
    info.field_58 = spawner;
    auto loc = m_30.GetLocatorWs();
    info.field_20 = &loc;
    info.field_3c = 1;
    RECON_ASSERT(IsOrthogonal(loc),"IsOrthogonal(&xForm)",CARRY_FILE,"Execute",0x1ec);
    sub_04116e0(&g_15deb40,m_14,m_1c);
    auto* obj = (CarryObject*)sub_0a80bb0(&info,nullptr);
    if (!obj)
        return;
    sub_0a802f0(obj,m_18);
    AddCarry(obj);
    auto h = Unk_NetHandleOf(obj);
    Unk_BoxedValue args[4]{};
    if (m_94) {
        args[0].m_type = 6;
        __builtin_memcpy(&args[0].m_value,&m_90,4);
        args[1].m_type = 13;
        sub_0becb40((void**)&args[1].m_value,&m_30);
        args[2].m_type = 2;
        args[2].m_value = m_14;
        Dispatch(h.m_pRec,h.m_id,0xccbc8ae1,args);
    } else {
        args[0].m_type = 13;
        sub_0becb40((void**)&args[0].m_value,&m_30);
        Dispatch(h.m_pRec,h.m_id,0x58d035eb,args);
    }
    Unk_BoxedValue notice[4] = {{obj->vf_d0(),0,3},{},{},{}};
    sub_0777390(&g_1642b90,0x90f6b6a2,notice,notice+1,notice+2,notice+3);
}

// @func 0x00421260
void sub_0421260(Process* player, CarryObject* obj, U32 moving)
{
    auto* t = sub_03f42e0(g_15d5d40,player);
    if (!obj || !t)
        return;
    U32 index = sub_04116d0(&g_15deb40);
    U32 name = sub_04116e0(&g_15deb40,t->vf_00(),index);
    g_15deb40.RemoveNetInteractable(obj->field_a8,false);
    sub_0a802f0(obj,name);
    AddCarry(obj);
    Push();
    Unk_AllocContext context = {0x14};
    auto* event = new (&context,16) NetEventCarryObjectDrop(t->vf_00(),obj,index,(bool)(U8)moving);
    if (sub_03f3780(g_15d5d40))
        event->vf_20(nullptr);
    else
        sub_03f7660(g_15d5d40,event);
    Release(event);
    PopAllocator();
}

// @func 0x004213f0 sym=_ZN27NetEventCarryObjectStopMoveC2Ev
NetEventCarryObjectStopMove::NetEventCarryObjectStopMove() : Unk_InteractionEvent(37, true)
{
}

// @func 0x00421420
void NetEventCarryObjectStopMove::vf_10(Unk_BitStream* stream)
{
    stream->sub_0bff9c0(&m_14);
    sub_037cf60(stream, &m_20);
}

// @func 0x00421450
void NetEventCarryObjectStopMove::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfeb40(m_14);
    sub_037cdc0(stream, &m_20);
}

// @func 0x00421480
void NetEventCarryObjectStopMove::vf_20(Unk_NetEventConnection*)
{
    auto* e = sub_0411b70(&g_15deb40,m_14);
    if (Valid(e)) {
        Unk_BoxedValue args[4]{};
        args[0].m_type = 13;
        sub_0becb40((void**)&args[0].m_value,&m_20);
        Dispatch(e->m_pRec,e->m_objId,0x58d035eb,args);
    }
}

// @func 0x00421570
void sub_0421570(CarryObject* object)
{
    if (!object)
        return;
    auto* frame = (BoundFrame*)((U8*)object+0xd0);
    frame->GetLocatorWs();
    frame->GetLocatorWs();
    Push();
    // The allocation is written here: its context sits below the inlined Push() context
    // [V 0x4215c6].
    Unk_AllocContext context = {0x14};
    auto* event = new (&context, alignof(NetEventCarryObjectStopMove)) NetEventCarryObjectStopMove();
    event->m_14 = ((Process*)object)->field_a8;
    event->m_20 = *frame;
    sub_03f6e70(g_15d5d40,event);
    Release(event);
    PopAllocator();
}

// @func 0x00421680 sym=_ZN24NetEventSyncCarryObjectsC2Ev
NetEventSyncCarryObjects::NetEventSyncCarryObjects() : Unk_InteractionEvent(67, false), m_14(0)
{
    __builtin_memset(m_entries,0,sizeof(m_entries));
}

// @func 0x00421790
void NetEventSyncCarryObjects::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(5);
    for (U32 i=0; i<m_14; ++i) {
        auto& e = m_entries[i];
        alignas(16) U8 temp[sizeof(BoundFrame)];
        sub_0a7b8e0((BoundFrame*)temp);
        e.m_frame = *(BoundFrame*)temp;
        stream->sub_0c00d50(&e.m_00);
        stream->sub_0c00d50(&e.m_04);
        stream->sub_0bff960(&e.m_70);
        stream->sub_0c00d50(&e.m_74);
        e.m_78 = stream->sub_0bfe560(13);
        e.m_08 = stream->sub_0bfe560(4);
        if (e.m_08 == 1 || e.m_08 == 2)
            sub_037cf60(stream,&e.m_frame);
        else if (e.m_08 == 4)
            stream->sub_0c00d50(&e.m_0c);
    }
}

// @func 0x004218a0
void NetEventSyncCarryObjects::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14,5,true);
    // Q14: Use this loop form to match the index and address calculation.
    for (size_t i=0; i<m_14; ++i) {
        auto& e = m_entries[i];
        stream->sub_0c00d40(e.m_00);
        stream->sub_0c00d40(e.m_04);
        stream->sub_0bfe810(e.m_70);
        stream->sub_0c00d40(e.m_74);
        stream->sub_0bfe4b0(e.m_78,13,true);
        stream->sub_0bfe4b0(e.m_08,4,true);
        if (e.m_08 == 1 || e.m_08 == 2)
            sub_037cdc0(stream,&e.m_frame);
        else if (e.m_08 == 4)
            stream->sub_0c00d40(e.m_0c);
    }
}

// @func 0x00421980
void NetEventSyncCarryObjects::vf_20(Unk_NetEventConnection*)
{
    Mark();
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_f8,sub_0421d80,this);
    for (U32 i=0; i<m_14; ++i) {
        auto& e = m_entries[i];
        if (!e.m_08 || e.m_08 == 3)
            continue;
        auto* spawner = sub_07a0730(g_1524a70.field_48,e.m_00);
        if (!spawner)
            continue;
        Unk_SpawnInfo_14ed1f0 info(0x310f465e,g_1769bb0.field_f8);
        info.field_58 = spawner;
        auto loc = e.m_frame.GetLocatorWs();
        info.field_20 = &loc;
        auto* obj = (CarryObject*)sub_0a80bb0(&info,nullptr);
        if (!obj)
            continue;
        sub_0a802f0(obj,e.m_04);
        obj->vf_1b0((U64)&e.m_frame);
        AddCarry(obj);
        auto h = Unk_NetHandleOf(obj);
        Unk_BoxedValue args[4]{};
        if (e.m_08 == 1) {
            args[0].m_type = 13;
            sub_0becb40((void**)&args[0].m_value,&e.m_frame);
            Dispatch(h.m_pRec,h.m_id,0x58d035eb,args);
        } else {
            Dispatch(h.m_pRec,h.m_id,0xccbc8ae1,args);
        }
        if (e.m_08 == 4) {
            Unk_BoxedValue params[4] = {{e.m_0c,0,2},{},{},{}};
            Dispatch(obj->m_pHandle,obj->field_8c,0x84dbd1a8,params);
        }
        obj->field_634 = e.m_70;
        if (auto* owner = sub_07eaa10(e.m_74))
            SetCarryOwner(obj,owner);
    }
}

// @func 0x00421d80
bool sub_0421d80(Process* p, void* data)
{
    if (p->field_30 != 0x310f465e)
        return true;
    auto* event = (NetEventSyncCarryObjects*)data;
    bool keep = false;
    for (U32 i=0; i<event->m_14; ++i) {
        auto& e = event->m_entries[i];
        if (((CarryObject*)p)->vf_190() == e.m_00 && e.m_08 == 3)
            keep = true;
    }
    if (!keep) {
        Unk_BoxedValue args[4]{};
        Dispatch(p->m_pHandle,p->field_8c,0x82ba9c1a,args);
    }
    return true;
}

// @func 0x00421e90
void sub_0421e90(NetEventSyncCarryObjects* event)
{
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_f8,WalkFillCarryObjects,event);
}

// @func 0x00421eb0
bool WalkFillCarryObjects(Process* p, void* data)
{
    if (p->field_30 != 0x310f465e)
        return true;
    auto* obj = (CarryObject*)p;
    auto* event = (NetEventSyncCarryObjects*)data;
    RECON_ASSERT(event->m_14 < 16,"pEvent->m_numCarryRecords < NetEventSyncCarryObjects::kMaxCarryRecords",
                 CARRY_FILE,"WalkFillCarryObjects",0x2ef);
    auto& e = event->m_entries[event->m_14];
    e.m_04 = p->field_a8;
    e.m_00 = obj->vf_190();
    e.m_frame = obj->m_boundFrame;
    e.m_70 = obj->field_634;
    e.m_74 = 0;
    if (auto* owner = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)obj->field_640,obj->field_648))
        e.m_74 = owner->field_a8;
    switch (sub_0a7f240(p)) {
    case 0x8957b53b: e.m_08 = 0; break;
    case 0xc82fa912: e.m_08 = 1; break;
    case 0xc8d65d10:
    case 0x0822885e: e.m_08 = 2; break;
    case 0xe27caa84:
        if (auto* npc = Unk_ProcessFromHandle(obj->field_708.m_rec,obj->field_708.m_pid)) {
            e.m_08 = 4;
            e.m_0c = npc->field_a8;
        } else {
            e.m_08 = 2;
        }
        break;
    default:
        RECON_ASSERTF(false,"false",CARRY_FILE,"WalkFillCarryObjects",0x314,
                      "NetEventSyncCarryObjects - unsupported object state\n");
    }
    if (!obj->field_608)
        e.m_08 = 3;
    ++event->m_14;
    return true;
}

// @func 0x00422170
void sub_0422170(U32 member)
{
    Mark();
    Push();
    // Q14: the allocation context is this function's own local, below the inlined Push and
    // Release contexts [V 0x4221b5 rbp-0x28 vs 0x4221a0 rbp-0x20].
    Unk_AllocContext context = {0x14};
    auto* event = new (&context, alignof(NetEventSyncCarryObjects)) NetEventSyncCarryObjects();
    sub_0421e90(event);
    sub_03f72e0(g_15d5d40,event,member);
    Release(event);
    PopAllocator();
}

// @func 0x00422250 sym=_ZN29NetEventSyncCarryObjectStandsC2Ev
NetEventSyncCarryObjectStands::NetEventSyncCarryObjectStands() : Unk_InteractionEvent(68, false)
{
    m_14 = 0;
}

// @func 0x00422280
void NetEventSyncCarryObjectStands::vf_10(Unk_BitStream* stream)
{
    m_14 = stream->sub_0bfe560(5);
    for (U32 i=0; i<m_14; ++i) {
        stream->sub_0c00d50(&m_entries[i].m_00);
        stream->sub_0bff920(&m_entries[i].m_04);
    }
}

// @func 0x004222e0
void NetEventSyncCarryObjectStands::vf_18(Unk_BitStream* stream)
{
    stream->sub_0bfe4b0(m_14,5,true);
    for (U32 i=0; i<m_14; ++i) {
        stream->sub_0c00d40(m_entries[i].m_00);
        stream->sub_0bfe6b0(m_entries[i].m_04);
    }
}

// @func 0x00422340
void NetEventSyncCarryObjectStands::vf_20(Unk_NetEventConnection*)
{
    Mark();
    for (U32 i=0; i<m_14; ++i)
        g_15deb40.SetLocked(m_entries[i].m_00,m_entries[i].m_04);
}

// @func 0x004223b0
void sub_04223b0(NetEventSyncCarryObjectStands* event)
{
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_c0,WalkFillCarryObjectStands,event);
}

// @func 0x004223d0
bool WalkFillCarryObjectStands(Process* p, void* data)
{
    if (p->field_30 != 0x738bd683)
        return true;
    auto* event = (NetEventSyncCarryObjectStands*)data;
    RECON_ASSERT(event->m_14 < 16,"pEvent->m_numStandRecords < NetEventSyncCarryObjectStands::kMaxStandRecords",
                 CARRY_FILE,"WalkFillCarryObjectStands",0x361);
    auto* pickup = sub_0411b70(&g_15deb40,p->field_a8);
    RECON_ASSERT(pickup,"pPickup",CARRY_FILE,"WalkFillCarryObjectStands",0x364);
    auto& e = event->m_entries[event->m_14];
    e.m_00 = p->field_a8;
    // Q14: Copy the stored lock byte directly into the event flag.
    memcpy(&e.m_04, &pickup->m_locked, sizeof(e.m_04));
    ++event->m_14;
    return true;
}

// @func 0x004224a0
void sub_04224a0(U32 member)
{
    Mark();
    Push();
    // Q14: the allocation context is this function's own local, below the inlined
    // Push/Release contexts in the frame [V].
    Unk_AllocContext context = {0x14};
    auto* event = new (&context, alignof(NetEventSyncCarryObjectStands)) NetEventSyncCarryObjectStands();
    sub_04223b0(event);
    sub_03f72e0(g_15d5d40,event,member);
    Release(event);
    PopAllocator();
}

// @func 0x004225a0 sym=_ZN25NetEventSecureCarryObjectD2Ev
// @func 0x004225b0 sym=_ZN25NetEventSecureCarryObjectD0Ev
NetEventSecureCarryObject::~NetEventSecureCarryObject()
{
}

// @func 0x004225c0 sym=_ZN24NetEventSecuredFlagScoreD2Ev
// @func 0x004225d0 sym=_ZN24NetEventSecuredFlagScoreD0Ev
NetEventSecuredFlagScore::~NetEventSecuredFlagScore()
{
}

// @func 0x004225e0 sym=_ZN25NetEventStartPackOrDeployD2Ev
// @func 0x004225f0 sym=_ZN25NetEventStartPackOrDeployD0Ev
NetEventStartPackOrDeploy::~NetEventStartPackOrDeploy()
{
}

// @func 0x00422600 sym=_ZN24NetEventStopPackOrDeployD2Ev
// @func 0x00422610 sym=_ZN24NetEventStopPackOrDeployD0Ev
NetEventStopPackOrDeploy::~NetEventStopPackOrDeploy()
{
}

// @func 0x00422620 sym=_ZN24NetEventSpawnCarryObjectD2Ev
// @func 0x00422630 sym=_ZN24NetEventSpawnCarryObjectD0Ev
NetEventSpawnCarryObject::~NetEventSpawnCarryObject()
{
}

// @func 0x00422640 sym=_ZN23NetEventCarryObjectDropD2Ev
// @func 0x00422650 sym=_ZN23NetEventCarryObjectDropD0Ev
NetEventCarryObjectDrop::~NetEventCarryObjectDrop()
{
}

// @func 0x00422660 sym=_ZN27NetEventCarryObjectStopMoveD2Ev
// @func 0x00422670 sym=_ZN27NetEventCarryObjectStopMoveD0Ev
NetEventCarryObjectStopMove::~NetEventCarryObjectStopMove()
{
}

// @func 0x00422680 sym=_ZN24NetEventSyncCarryObjectsD2Ev
// @func 0x00422690 sym=_ZN24NetEventSyncCarryObjectsD0Ev
NetEventSyncCarryObjects::~NetEventSyncCarryObjects()
{
}

// @func 0x004226a0 sym=_ZN29NetEventSyncCarryObjectStandsD2Ev
// @func 0x004226b0 sym=_ZN29NetEventSyncCarryObjectStandsD0Ev
NetEventSyncCarryObjectStands::~NetEventSyncCarryObjectStands()
{
}
