// t1ps4/src/game/net/net-event, pickup and carry objects (TUs 448 and 449).
// NOT an original header. Owner net4. [V] addresses and offsets, [I] inferred roles.
#pragma once
#include "unk/game-net-events-418.h"
#include "unk/game-weapon.h"
#include "unk/bound-frame.h"
#include "unk/corelib-memory.h"
#include "unk/msg.h"
#include "unk/assert.h"

// Shared initialisation, before derived payload constructors (0x420640, 0x421680).
struct Unk_InteractionEvent : Unk_GameNetEvent {
    Unk_InteractionEvent(U8 type, bool flag) {
        field_09 = 0;
        m_type = type;
        m_refCount = 1;
        field_0b = true;
        field_0c = flag;
        m_sendToObjectOwner = false;
    }
};

// [V] Same 0x28 record as net-interactable-manager.cpp, dereferenced by 0x41ca00.
struct Unk_NetInteractableEntry {
    Unk_ProcessHandleRec* m_pRec;
    U32 m_objId, pad_0c;
    I32 m_ownerFrame, m_addFrame;
    U32 m_owner0, m_owner1;
    I32 m_frame20;
    U8 m_locked, pad_25[3];
};
Unk_NetInteractableEntry* sub_0411b70(NetInteractableManager*, U32)
    __asm__("_ZN22NetInteractableManager4FindEj");
struct Unk_NetCarrySync {
    U32 m_00, m_04, m_08, m_0c;
    BoundFrame m_frame;
    int8_t m_70;
    U32 m_74, m_78;
};
static_assert(sizeof(Unk_NetCarrySync) == 0x80, "sync stride");
struct Unk_NetCarryStand {
    U32 m_00;
    bool m_04;
};
static_assert(sizeof(Unk_NetCarryStand) == 8, "stand stride");

// [N] event 22 from g_14b1150, [V] vtable 0x14b3148 and paired stream slots.
struct alignas(8) NetEventApprovedInteract : Unk_InteractionEvent {
    NetEventApprovedInteract();
    NetEventApprovedInteract(U32 member, U32 who, U32 object);
    ~NetEventApprovedInteract() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    U32 m_1c;
    I32 m_20;
};
static_assert(sizeof(NetEventApprovedInteract) == 0x28, "event allocation");

// [N] event 23 from g_14b1150, [V] vtable 0x14b31a0 and paired stream slots.
struct alignas(8) NetEventDeniedInteract : Unk_InteractionEvent {
    NetEventDeniedInteract();
    NetEventDeniedInteract(U32 member, U32 who, U32 object);
    ~NetEventDeniedInteract() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    U32 m_1c;
    float m_20;
    float m_24;
    U32 m_28;
    U32 m_2c;
    bool m_30;
    bool m_31;
};
static_assert(sizeof(NetEventDeniedInteract) == 0x38, "event allocation");

// [N] event 21 from g_14b1150, [V] vtable 0x14b31f8 and paired stream slots.
struct alignas(8) NetEventRequestInteract : Unk_InteractionEvent {
    NetEventRequestInteract();
    NetEventRequestInteract(U32 member, U32 who, U32 object);
    ~NetEventRequestInteract() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    U32 m_1c;
};
static_assert(sizeof(NetEventRequestInteract) == 0x20, "event allocation");

// [N] event 61 from g_14b1150, [V] vtable 0x14b3250 and paired stream slots.
struct alignas(8) NetEventAbortInteract : Unk_InteractionEvent {
    NetEventAbortInteract();
    NetEventAbortInteract(U32 member, U32 who, U32 object);
    ~NetEventAbortInteract() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    U32 m_1c;
};
static_assert(sizeof(NetEventAbortInteract) == 0x20, "event allocation");

// [N] event 24 from g_14b1150, [V] vtable 0x14b32a8 and paired stream slots.
struct alignas(8) NetEventOnInteract : Unk_InteractionEvent {
    NetEventOnInteract();
    ~NetEventOnInteract() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    U32 m_1c;
    U32 m_20;
    float m_24;
};
static_assert(sizeof(NetEventOnInteract) == 0x28, "event allocation");

// [N] event 25 from g_14b1150, [V] vtable 0x14b3300 and paired stream slots.
struct alignas(8) NetEventEndInteract : Unk_InteractionEvent {
    NetEventEndInteract();
    ~NetEventEndInteract() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    I32 m_1c;
};
static_assert(sizeof(NetEventEndInteract) == 0x20, "event allocation");

// [N] event 26 from g_14b1150, [V] vtable 0x14b3358 and paired stream slots.
struct alignas(16) NetEventAddDroppedInteractable : Unk_InteractionEvent {
    NetEventAddDroppedInteractable();
    ~NetEventAddDroppedInteractable() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    bool m_14;
    U32 m_18;
    U32 m_1c;
    U32 m_20;
    U32 m_24;
    U32 m_28;
    U32 m_2c;
    int8_t m_30;
    U8 m_31;
    alignas(16) Unk_PosRot m_40;
    I32 m_60;
    U32 m_64;
    U16 m_68;
    U16 m_6a;
    U32 m_6c;
};
static_assert(sizeof(NetEventAddDroppedInteractable) == 0x70, "event allocation");

// [N] event 27 from g_14b1150, [V] vtable 0x14b33b0 and paired stream slots.
struct alignas(8) NetEventRemoveInteractable : Unk_InteractionEvent {
    NetEventRemoveInteractable();
    ~NetEventRemoveInteractable() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
};
static_assert(sizeof(NetEventRemoveInteractable) == 0x18, "event allocation");

// [N] event 28 from g_14b1150, [V] vtable 0x14b3408 and paired stream slots.
struct alignas(8) NetEventSetInteractableAmmo : Unk_InteractionEvent {
    NetEventSetInteractableAmmo();
    NetEventSetInteractableAmmo(U32 id, I32 ammo);
    ~NetEventSetInteractableAmmo() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    I32 m_18;
};
static_assert(sizeof(NetEventSetInteractableAmmo) == 0x20, "event allocation");

// [N] event 31 from g_14b1150, [V] vtable 0x14b3460 and paired stream slots.
struct alignas(8) NetEventSecureCarryObject : Unk_InteractionEvent {
    NetEventSecureCarryObject();
    NetEventSecureCarryObject(U32 member, U32 a, U32 b, U32 id, U32 c, U32 d);
    ~NetEventSecureCarryObject() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    U32 m_1c;
    U32 m_20;
    U32 m_24;
    U32 m_28;
};
static_assert(sizeof(NetEventSecureCarryObject) == 0x30, "event allocation");

// [N] event 32 from g_14b1150, [V] vtable 0x14b34b8 and paired stream slots.
struct alignas(8) NetEventSecuredFlagScore : Unk_InteractionEvent {
    NetEventSecuredFlagScore();
    NetEventSecuredFlagScore(U32 id, U32 member);
    ~NetEventSecuredFlagScore() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
};
static_assert(sizeof(NetEventSecuredFlagScore) == 0x20, "event allocation");

// [N] event 33 from g_14b1150, [V] vtable 0x14b3510 and paired stream slots.
struct alignas(8) NetEventStartPackOrDeploy : Unk_InteractionEvent {
    NetEventStartPackOrDeploy();
    NetEventStartPackOrDeploy(U32 member, U32 id, bool mode, float duration);
    ~NetEventStartPackOrDeploy() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    I32 m_1c;
    I32 m_20;
    bool m_24;
};
static_assert(sizeof(NetEventStartPackOrDeploy) == 0x28, "event allocation");

// [N] event 34 from g_14b1150, [V] vtable 0x14b3568 and paired stream slots.
struct alignas(8) NetEventStopPackOrDeploy : Unk_InteractionEvent {
    NetEventStopPackOrDeploy();
    NetEventStopPackOrDeploy(U32 member, U32 id);
    ~NetEventStopPackOrDeploy() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
};
static_assert(sizeof(NetEventStopPackOrDeploy) == 0x20, "event allocation");

// [N] event 35 from g_14b1150, [V] vtable 0x14b35c0 and paired stream slots.
struct alignas(8) NetEventSpawnCarryObject : Unk_InteractionEvent {
    NetEventSpawnCarryObject();
    NetEventSpawnCarryObject(U32 a, U32 b);
    ~NetEventSpawnCarryObject() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
};
static_assert(sizeof(NetEventSpawnCarryObject) == 0x20, "event allocation");

// [N] event 36 from g_14b1150, [V] vtable 0x14b3618 and paired stream slots.
struct alignas(16) NetEventCarryObjectDrop : Unk_InteractionEvent {
    NetEventCarryObjectDrop();
    NetEventCarryObjectDrop(U32 member, CarryObject* obj, U32 index, bool moving);
    ~NetEventCarryObjectDrop() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    U32 m_18;
    U32 m_1c;
    U32 m_20;
    BoundFrame m_30;
    float m_90;
    bool m_94;
};
static_assert(sizeof(NetEventCarryObjectDrop) == 0xa0, "event allocation");

// [N] event 37 from g_14b1150, [V] vtable 0x14b3670 and paired stream slots.
struct alignas(16) NetEventCarryObjectStopMove : Unk_InteractionEvent {
    NetEventCarryObjectStopMove();
    ~NetEventCarryObjectStopMove() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    BoundFrame m_20;
};
static_assert(sizeof(NetEventCarryObjectStopMove) == 0x80, "event allocation");

// [N] event 67 from g_14b1150, [V] vtable 0x14b36c8 and paired stream slots.
struct alignas(16) NetEventSyncCarryObjects : Unk_InteractionEvent {
    NetEventSyncCarryObjects();
    ~NetEventSyncCarryObjects() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    Unk_NetCarrySync m_entries[16];
};
static_assert(sizeof(NetEventSyncCarryObjects) == 0x820, "event allocation");

// [N] event 68 from g_14b1150, [V] vtable 0x14b3720 and paired stream slots.
struct alignas(8) NetEventSyncCarryObjectStands : Unk_InteractionEvent {
    NetEventSyncCarryObjectStands();
    ~NetEventSyncCarryObjectStands() override;
    void vf_10(Unk_BitStream* stream) override;
    void vf_18(Unk_BitStream* stream) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U32 m_14;
    Unk_NetCarryStand m_entries[16];
};
static_assert(sizeof(NetEventSyncCarryObjectStands) == 0x98, "event allocation");

#include "unk/game-interactable.h"

static_assert(offsetof(NetEventApprovedInteract,m_14) == 0x14, "event header");
static_assert(offsetof(NetEventAddDroppedInteractable,m_40) == 0x40, "dropped locator");
static_assert(offsetof(NetEventCarryObjectDrop,m_30) == 0x30, "drop frame");
static_assert(offsetof(NetEventSyncCarryObjects,m_entries) == 0x20, "sync records");
static_assert(offsetof(NetEventSyncCarryObjectStands,m_entries) == 0x18, "stand records");

namespace Unk_InteractionEvents {
inline void Push()
{
    Unk_AllocContext context = {0x14};
    PushAllocator(&context, "", 0, "");
}

template<class T, class... A> inline T* Create(A... args)
{
    Unk_AllocContext context = {0x14};
    return new (&context, alignof(T)) T(args...);
}

inline void Release(Unk_GameNetEvent* event)
{
    if (--event->m_refCount == 0) {
        sub_0c7cfe0("",0,"");
        Unk_AllocContext context = {0x14};
        sub_0c7e290(&context);
        delete event;
    }
}

inline void Mark(I32 kind = 1)
{
    sub_0c84ff0(0x16,kind);
    sub_0c84ff0(0x16,0);
}

inline void Dispatch(Unk_ProcessHandleRec* rec, U32 id, U32 message, const Unk_BoxedValue* params)
{
    Unk_BoxedValue result;
    sub_0a71ca0(&result,nullptr,0,message,rec,id,params,params+1,params+2,params+3);
}
inline bool Valid(const Unk_NetInteractableEntry* e)
{
    if (!e || !e->m_pRec || !e->m_objId)
        return false;
    auto* p = e->m_pRec->m_pProcess;
    return p && p->field_8c == e->m_objId;
}
}


// The second UNK_GAME_NET_OV_NET_1 block in game-net.h is guarded out.
void sub_03d0620(void*, Unk_NetPlayerTracker*, I32);
#include "unk/game-ai.h"
Process* sub_00d24c0(Unk_NpcManager*,U32);
bool sub_0411a30(NetInteractableManager*, U32, U32, U32)
    __asm__("_ZN22NetInteractableManager11sub_0411a30Ejjj");
void sub_0411ba0(NetInteractableManager*, U32, U32, U32)
    __asm__("_ZN22NetInteractableManager9SetOwnersEjjj");
void sub_0411c20(NetInteractableManager*, U32)
    __asm__("_ZN22NetInteractableManager11ClearOwnersEj");

namespace Unk_InteractionEvents {
inline Unk_NetPlayerTracker* Owner(NdGameObject* obj)
{
    // [V] Callers use the full pointer returned in RAX, not the low 32 bits.
    return obj ? Unk_NetVSlot<Unk_NetPlayerTracker*(*)(NdGameObject*)>(obj,0x4b8)(obj)
               : sub_03f4a70(g_15d5d40);
}

inline Process* Actor(Unk_NetPlayerTracker* tracker, U32 npc)
{
    if (npc) {
        Unk_NpcManagerAccess access;
        return sub_00d24c0(access.m_pMgr,npc);
    }
    return Unk_ProcessFromHandle(tracker->field_08,tracker->field_10);
}

inline U32 ActorId(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,g_156feb0) ? p->field_a8 : 0;
}

inline void Trace(U32 member)
{
    if (g_151f734[0x1e]) {
        sub_03f1850(g_15d5d40,member);
        Mark();
    }
}

inline void Forward(Unk_GameNetEvent* event, U32 member)
{
    auto* t = sub_03f1850(g_15d5d40,member);
    if (t && t->vf_18())
        sub_03f6e70(g_15d5d40,event);
}
}

const U8* sub_079f760(const Unk_LevelMgr*, StringId32);
U32 sub_04116d0(NetInteractableManager*) __asm__("_ZN22NetInteractableManager6NextIdEv");
U32 sub_04116e0(NetInteractableManager*,I32,I32) __asm__("_ZN22NetInteractableManager8MakeNameEii");
bool SendNetEventAddDroppedInteractable(Process*,void*);

#include "unk/level.h"
bool sub_03f4960(void*,U32);
bool sub_0421d80(Process*,void*);
bool WalkFillCarryObjects(Process*,void*);
bool WalkFillCarryObjectStands(Process*,void*);
