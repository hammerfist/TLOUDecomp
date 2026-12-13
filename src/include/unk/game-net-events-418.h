// TU 418, t1ps4/src/game/net/net-event.cpp. NOT an original header. Owner net1.
// [V] addresses, offsets and slot order. [I] signatures from call sites unless shared.
#ifndef UNK_GAME_NET_EVENT_H
#define UNK_GAME_NET_EVENT_H

#include "unk/game-net.h"
#include "unk/state-script.h"
#include "unk/ndlib-util.h"

extern const char* g_14b1150[];  // [V] type -> name
extern U32 g_15cc268;
void sub_03affd0();
void sub_03b0020(bool, I32, I32);
void sub_09967a0(U32 connection, U32 msg, U8* data, U32 size);
void sub_0649d20(U32 level, bool skip);
void sub_03f6990(void* mgr, const void* point);
void sub_03f6b20(void* mgr, U32 id);
void sub_03f6c80(U8* mgr);
void sub_03f6cc0(U8* mgr, const void* points);
void sub_03f6d00(void* mgr, const void* times);
void sub_03f6e50(void* mgr, const U16* flags);
NdGameObject* sub_07eaa10(StringId32);
bool sub_07e6480(NdGameObject*, Unk_NetPlayerTracker*);
void sub_03da7f0(NdGameObject*, U32);
void sub_03da900(NdGameObject*, U32);
void sub_03f74c0(void*, void*, NdGameObject*);
void sub_03f6ca0(U8*, void*);
void sub_03f6cf0(void*, void*);
void sub_03f6e40(void*, U16*);
float sub_03ff560(void*, U32);
void sub_03d9760(void*, U32, U32, U32, U32);
void sub_03d9eb0(SsInstance*, void*);
struct Unk_NetSetParam {
    U8 kind;
    U32 field_04, field_08, field_0c;
    U32 memberId;
};
static_assert(sizeof(Unk_NetSetParam) == 0x14, "net set queue element");
extern Unk_NetSetParam g_15cc270[];
extern I32 g_15d1270;
extern U8 g_15cc26c, g_1556124;
extern U8 g_15dcaf0[];
void sub_03daeb0(I32 count, Unk_NetSetParam** params, U32 memberId);
void sub_03d8a70();
void sub_03dafb0(U32 memberId);
void sub_03dab00(Process*, U32);
void sub_03dadd0(void*, U32, U32, I32, U32);
void sub_03db140(U32, U32, I32);
void sub_03d3fa0(U32, U32, float);
void sub_03d4070(U32, U32, U32);
void sub_03d3ff0(U32, U32, I32);
void sub_03d4030(U32, U32, bool);
Unk_NetPlayerTracker* sub_03f02f0(void*, Unk_NetPlayerTracker*);
void sub_03fe3c0(void*, U32, U32, I32, bool);
void sub_03fe730(void*, Process*);
void sub_03f8e20(void*, I32, U8, I32, I32);
void sub_03cc4f0(void*, Unk_NetPlayerTracker*, void*, U32, I32);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*, StringId32);
SsInstance* sub_0764c10(Process*);
bool sub_0764980(SsInstance*, StringId32, bool);
bool sub_0766220(SsInstance*, StringId32, I32);
struct NetEventEvent;
bool sub_03d8c20(NetEventEvent*, Unk_Event*, U32);

void sub_03db220();
void sub_03eb630(void*);
I32 sub_03f94f0(void*, void*);
I32* sub_03eda90(void*);
struct NetEventAssignTeam;
void sub_03d7f70(NetEventAssignTeam*);
extern Unk_ProcessHandle g_164a9c8;
void sub_03f6e80(void*, void*, U32);
bool sub_03d9470(void*, Process*, U32);

// Vtable 0x14b1518. The 120 entries match the switch bound in CreateNetEventByType.
struct Unk_NetEventStats {
    Unk_NetEventStats();
    virtual void vf_00();
    virtual void vf_08(I32 type, U32 size);
    virtual void vf_10();
    U32 count[120];
    U32 total[120];
    U32 maximum[120];
    U32 minimum[120];
};
extern Unk_NetEventStats g_15d1278;

// Layout view of Unk_NetEvent (unk/sce-net.h). The derived destructors here
// have no out-of-line base destructor call. The payload starts in tail padding.
struct Unk_GameNetEvent {
    virtual ~Unk_GameNetEvent() {}
    virtual void vf_10(Unk_BitStream* bs) = 0;
    virtual void vf_18(Unk_BitStream* bs) = 0;
    virtual void vf_20(Unk_NetEventConnection* conn) = 0;
    virtual void vf_28(Unk_NetEventConnection*, U32, const U16*);
    virtual void vf_30(Unk_NetEventConnection*, U64);
    virtual bool vf_38();
    virtual bool vf_40();
    U8 m_type, field_09, m_refCount;
    bool field_0b, field_0c, m_sendToObjectOwner;
    U32 field_10;

    // Storage of each derived type is sized by the factory. Offsets are
    // relative to the event, as in the paired virtual read and write methods.
    template<class T> T& field(size_t offset) {
        return *reinterpret_cast<T*>(reinterpret_cast<U8*>(this) + offset);
    }
};
static_assert(offsetof(Unk_GameNetEvent, field_10) == 0x10, "event header");

// Constructor entry points used by the event factory [V calls].
void sub_0429370(void*);
void sub_042aa90(void*);
void sub_042b460(void*);
void sub_042b650(void*);
void sub_042bdb0(void*);
void sub_042cfc0(void*);
void sub_04251d0(void*) __asm__("_ZN22Unk_NetEventCharMove_dC2Ev");
void sub_0426190(void*) __asm__("_ZN22Unk_NetEventCharMove_eC2Ev");
void sub_042e5b0(void*);
void sub_042f8a0(void*);
void sub_042d450(void*);
void sub_041cfe0(void*) __asm__("_ZN23NetEventRequestInteractC2Ev");
void sub_041c570(void*) __asm__("_ZN24NetEventApprovedInteractC2Ev");
void sub_041c9d0(void*) __asm__("_ZN22NetEventDeniedInteractC2Ev");
void sub_041d7c0(void*) __asm__("_ZN18NetEventOnInteractC2Ev");
void sub_041dc90(void*) __asm__("_ZN19NetEventEndInteractC2Ev");
void sub_041e030(void*) __asm__("_ZN30NetEventAddDroppedInteractableC2Ev");
void sub_041eee0(void*) __asm__("_ZN26NetEventRemoveInteractableC2Ev");
void sub_041f060(void*) __asm__("_ZN27NetEventSetInteractableAmmoC2Ev");
void sub_0433a30(void*) __asm__("_ZN16Unk_NetEventPl1dC2Ev");
void sub_0434570(void*) __asm__("_ZN16Unk_NetEventPl1eC2Ev");
void sub_041f470(void*) __asm__("_ZN25NetEventSecureCarryObjectC2Ev");
void sub_041fa00(void*) __asm__("_ZN24NetEventSecuredFlagScoreC2Ev");
void sub_041fe40(void*) __asm__("_ZN25NetEventStartPackOrDeployC2Ev");
void sub_0420140(void*) __asm__("_ZN24NetEventStopPackOrDeployC2Ev");
void sub_0420320(void*) __asm__("_ZN24NetEventSpawnCarryObjectC2Ev");
void sub_0420640(void*) __asm__("_ZN23NetEventCarryObjectDropC2Ev");
void sub_04213f0(void*) __asm__("_ZN27NetEventCarryObjectStopMoveC2Ev");
void sub_04271e0(void*);
void sub_0426cb0(void*);
void sub_0431cd0(void*);
void sub_0432460(void*);
void sub_04328d0(void*);
void sub_04330b0(void*);
void sub_0434990(void*) __asm__("_ZN16Unk_NetEventPl2cC2Ev");
void sub_0415290(void*);
void sub_0415950(void*);
void sub_0415e10(void*);
void sub_0426fd0(void*, Process*, I32);
void sub_0435a70(void*) __asm__("_ZN16Unk_NetEventPl36C2Ev");
void sub_0436060(void*) __asm__("_ZN16Unk_NetEventPl39C2Ev");
void sub_0436800(void*) __asm__("_ZN16Unk_NetEventPl3aC2Ev");
void sub_041d480(void*) __asm__("_ZN21NetEventAbortInteractC2Ev");
void sub_0436c50(void*) __asm__("_ZN16Unk_NetEventPl41C2Ev");
void sub_0436d70(void*) __asm__("_ZN16Unk_NetEventPl42C2Ev");
void sub_0421680(void*) __asm__("_ZN24NetEventSyncCarryObjectsC2Ev");
void sub_0422250(void*) __asm__("_ZN29NetEventSyncCarryObjectStandsC2Ev");
void sub_0430420(void*);
void sub_0433610(void*);
void sub_0437020(void*) __asm__("_ZN16Unk_NetEventPl47C2Ev");
void sub_04376f0(void*) __asm__("_ZN16Unk_NetEventPl4cC2Ev");
void sub_041ab70(void*);
void sub_041b910(void*);
void sub_04199c0(void*);
void sub_041a4c0(void*);
void sub_041a850(void*);
void sub_041bd20(void*);
void sub_041c1c0(void*);
void sub_0437a70(void*) __asm__("_ZN16Unk_NetEventPl5cC2Ev");
void sub_0427b70(void*);
void sub_0428180(void*);
void sub_0428660(void*);
void sub_04289a0(void*);
void sub_0428cf0(void*);
void sub_04226c0(void*);
void sub_0422c20(void*);
void sub_0437f00(void*) __asm__("_ZN16Unk_NetEventPl66C2Ev");
void sub_0438270(void*) __asm__("_ZN16Unk_NetEventPl67C2Ev");
void sub_0438680(void*) __asm__("_ZN16Unk_NetEventPl68C2Ev");
void sub_04388c0(void*) __asm__("_ZN16Unk_NetEventPl69C2Ev");
void sub_0438cb0(void*) __asm__("_ZN16Unk_NetEventPl6aC2Ev");
void sub_0428fb0(void*);
void sub_04308c0(void*);
void sub_0430a10(void*);
void sub_0430f90(void*);
void sub_0431270(void*);
void sub_0431920(void*);
void sub_0439140(void*) __asm__("_ZN16Unk_NetEventPl71C2Ev");
void sub_042a180(void*);
void sub_04394c0(void*) __asm__("_ZN16Unk_NetEventPl73C2Ev");

bool sub_0765d80(SsInstance*, StringId32, StringId32*);
bool sub_0765f50(SsInstance*, StringId32, float*);
void sub_03da6d0(Process*, U32, U32);

U32 StringToStringId(const char*, bool);
I32 sub_0a5c980(void*, U32);
void sub_03ec570(void*, I16, void*, U32);
void sub_03f9510(void*, I32, const void*);
extern U8 g_15c34c8[];
bool sub_0314600(void*);
void sub_03c1870();
I32 sub_03fb380(void*);
void sub_03fbe00(void*, I32, const I32*);
void sub_03f3470();
void sub_03c96e0(void*);
void sub_03fbd70(void*);
I32 sub_03eddf0(void*, U32);
Unk_NetPlayerTracker* sub_03f4190(void*, const char*, bool);
void AssignTeam(Unk_NetPlayerTracker*, I32, I32, I32);
Character* sub_046ef40(Process*);
U8* sub_03f4b10(void*);
class Unk_GameHud;
void sub_0612780(Unk_GameHud*, void*, uint32_t);
extern U8* const g_1512a10;
void sub_03f8ce0(void*, I32);
void sub_03f8450(void*, I32, I32, I32, I32*, U32, U32);
Process* sub_0796530(EntitySpawner*, void*, const Locator*, I16, U32, U32);
// [V] type 0x00, vtable 0x14b1540, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventStartConnection : Unk_GameNetEvent {
    ~NetEventStartConnection() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventStartConnection) == 0x18, "event allocation");

// [V] type 0x01, vtable 0x14b1598, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventConnectionDone : Unk_GameNetEvent {
    ~NetEventConnectionDone() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventConnectionDone) == 0x20, "event allocation");

// [V] type 0x02, vtable 0x14b15f0, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventLoadLevel : Unk_GameNetEvent {
    ~NetEventLoadLevel() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4c];
};
static_assert(sizeof(NetEventLoadLevel) == 0x60, "event allocation");

// [V] type 0x03, vtable 0x14b1648, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventReadyToStart : Unk_GameNetEvent {
    ~NetEventReadyToStart() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventReadyToStart) == 0x20, "event allocation");

// [V] type 0x04, vtable 0x14b16a0, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventStartGame : Unk_GameNetEvent {
    ~NetEventStartGame() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventStartGame) == 0x20, "event allocation");

// [V] type 0x05, vtable 0x14b16f8, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventEndGame : Unk_GameNetEvent {
    ~NetEventEndGame() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventEndGame) == 0x20, "event allocation");

// [V] type 0x06, vtable 0x14b1750, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventEndRound : Unk_GameNetEvent {
    ~NetEventEndRound() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventEndRound) == 0x20, "event allocation");

// [V] type 0x12, vtable 0x14b17a8, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventAssignTeam : Unk_GameNetEvent {
    ~NetEventAssignTeam() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x184];
};
static_assert(sizeof(NetEventAssignTeam) == 0x198, "event allocation");

// [V] type 0x13, vtable 0x14b1800, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventAssignTeamDesc : Unk_GameNetEvent {
    ~NetEventAssignTeamDesc() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x9c];
};
static_assert(sizeof(NetEventAssignTeamDesc) == 0xb0, "event allocation");

// [V] type 0x14, vtable 0x14b1858, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventAssignTeamDone : Unk_GameNetEvent {
    ~NetEventAssignTeamDone() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventAssignTeamDone) == 0x18, "event allocation");

// [V] type 0x2d, vtable 0x14b18b0, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventMessage : Unk_GameNetEvent {
    ~NetEventMessage() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x14];
};
static_assert(sizeof(NetEventMessage) == 0x28, "event allocation");

// [V] type 0x2e, vtable 0x14b1908, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventEvent : Unk_GameNetEvent {
    ~NetEventEvent() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x1c];
};
static_assert(sizeof(NetEventEvent) == 0x30, "event allocation");

// [V] type 0x32, vtable 0x14b1960, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventPlayVox : Unk_GameNetEvent {
    NetEventPlayVox() = default;
    NetEventPlayVox(Process* speaker, U32 id, I32 param, float a, float b, bool flag);
    ~NetEventPlayVox() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x1c];
};
static_assert(sizeof(NetEventPlayVox) == 0x30, "event allocation");

// [V] type 0x33, vtable 0x14b19b8, size/alignment from CreateNetEventByType.
struct alignas(16) NetEventSimpleSnapshot : Unk_GameNetEvent {
    ~NetEventSimpleSnapshot() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x7c];
};
static_assert(sizeof(NetEventSimpleSnapshot) == 0x90, "event allocation");

// [V] type 0x34, vtable 0x14b1a10, size/alignment from CreateNetEventByType.
struct alignas(16) NetEventSimpleSnapshotPhysFx : Unk_GameNetEvent {
    ~NetEventSimpleSnapshotPhysFx() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x3c];
};
static_assert(sizeof(NetEventSimpleSnapshotPhysFx) == 0x50, "event allocation");

// [V] type 0x5b, vtable 0x14b1a68, size/alignment from CreateNetEventByType.
struct alignas(16) NetEventPhaseSnapshot : Unk_GameNetEvent {
    ~NetEventPhaseSnapshot() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x8c];
};
static_assert(sizeof(NetEventPhaseSnapshot) == 0xa0, "event allocation");

// [V] type 0x37, vtable 0x14b1ac0, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventCompleteTask : Unk_GameNetEvent {
    ~NetEventCompleteTask() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x14];
};
static_assert(sizeof(NetEventCompleteTask) == 0x28, "event allocation");

// [V] type 0x38, vtable 0x14b1b18, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventStartNetTask : Unk_GameNetEvent {
    ~NetEventStartNetTask() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x3c];
};
static_assert(sizeof(NetEventStartNetTask) == 0x50, "event allocation");

// [V] type 0x3c, vtable 0x14b1b70, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventCoopTeamFailed : Unk_GameNetEvent {
    ~NetEventCoopTeamFailed() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventCoopTeamFailed) == 0x20, "event allocation");

// [V] type 0x3b, vtable 0x14b1bc8, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventKickGriefer : Unk_GameNetEvent {
    ~NetEventKickGriefer() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventKickGriefer) == 0x18, "event allocation");

// [V] type 0x3e, vtable 0x14b1c20, size/alignment from CreateNetEventByType.
struct alignas(16) NetEventSpawnEntity : Unk_GameNetEvent {
    ~NetEventSpawnEntity() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x7c];
};
static_assert(sizeof(NetEventSpawnEntity) == 0x90, "event allocation");

// [V] type 0x3f, vtable 0x14b1c78, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventKillEntity : Unk_GameNetEvent {
    ~NetEventKillEntity() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventKillEntity) == 0x18, "event allocation");

// [V] type 0x40, vtable 0x14b1cd0, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventAnimationSync : Unk_GameNetEvent {
    ~NetEventAnimationSync() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventAnimationSync) == 0x20, "event allocation");

// [V] type 0x49, vtable 0x14b1d28, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventTransferOwnership : Unk_GameNetEvent {
    ~NetEventTransferOwnership() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventTransferOwnership) == 0x20, "event allocation");

// [V] type 0x4a, vtable 0x14b1d80, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventDenyOwnershipRequest : Unk_GameNetEvent {
    ~NetEventDenyOwnershipRequest() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventDenyOwnershipRequest) == 0x18, "event allocation");

// [V] type 0x48, vtable 0x14b1dd8, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventRequestOwnership : Unk_GameNetEvent {
    ~NetEventRequestOwnership() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventRequestOwnership) == 0x20, "event allocation");

// [V] type 0x4b, vtable 0x14b1e30, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventNetGo : Unk_GameNetEvent {
    ~NetEventNetGo() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventNetGo) == 0x20, "event allocation");

// [V] type 0x58, vtable 0x14b1e88, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventClientNetGo : Unk_GameNetEvent {
    ~NetEventClientNetGo() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x14];
};
static_assert(sizeof(NetEventClientNetGo) == 0x28, "event allocation");

// [V] type 0x56, vtable 0x14b1ee0, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventNetSet : Unk_GameNetEvent {
    ~NetEventNetSet() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x14];
};
static_assert(sizeof(NetEventNetSet) == 0x28, "event allocation");

// [V] type 0x57, vtable 0x14b1f38, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventNetSetMulti : Unk_GameNetEvent {
    ~NetEventNetSetMulti() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xd4];
};
static_assert(sizeof(NetEventNetSetMulti) == 0xe8, "event allocation");

// [V] type 0x55, vtable 0x14b1f90, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventDebug : Unk_GameNetEvent {
    ~NetEventDebug() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventDebug) == 0x20, "event allocation");

// [V] type 0x54, vtable 0x14b1fe8, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventNpdStat : Unk_GameNetEvent {
    ~NetEventNpdStat() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventNpdStat) == 0x20, "event allocation");

// [V] type 0x59, vtable 0x14b2040, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventLateJoinSyncDone : Unk_GameNetEvent {
    ~NetEventLateJoinSyncDone() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventLateJoinSyncDone) == 0x18, "event allocation");

// [V] type 0x5a, vtable 0x14b2098, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventLateJoinSyncDoneHost : Unk_GameNetEvent {
    ~NetEventLateJoinSyncDoneHost() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventLateJoinSyncDoneHost) == 0x18, "event allocation");

// [V] type 0x5d, vtable 0x14b20f0, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventDebugCaption : Unk_GameNetEvent {
    ~NetEventDebugCaption() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x2c];
};
static_assert(sizeof(NetEventDebugCaption) == 0x40, "event allocation");

// [V] type 0x62, vtable 0x14b2148, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventSetTension : Unk_GameNetEvent {
    ~NetEventSetTension() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventSetTension) == 0x18, "event allocation");

// [V] type 0x74, vtable 0x14b21a0, size/alignment from CreateNetEventByType.
struct alignas(16) NetEventAddRespawnWeightPoint : Unk_GameNetEvent {
    ~NetEventAddRespawnWeightPoint() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4c];
};
static_assert(sizeof(NetEventAddRespawnWeightPoint) == 0x60, "event allocation");

// [V] type 0x75, vtable 0x14b21f8, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventClearRespawnWeightPoint : Unk_GameNetEvent {
    ~NetEventClearRespawnWeightPoint() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x4];
};
static_assert(sizeof(NetEventClearRespawnWeightPoint) == 0x18, "event allocation");

// [V] type 0x76, vtable 0x14b2250, size/alignment from CreateNetEventByType.
struct alignas(16) NetEventSyncRespawns : Unk_GameNetEvent {
    ~NetEventSyncRespawns() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0x30c];
};
static_assert(sizeof(NetEventSyncRespawns) == 0x320, "event allocation");

// [V] type 0x77, vtable 0x14b22a8, size/alignment from CreateNetEventByType.
struct alignas(8) NetEventSyncScriptMinRespawnWaitTimes : Unk_GameNetEvent {
    ~NetEventSyncScriptMinRespawnWaitTimes() override;
    void vf_10(Unk_BitStream* bs) override;
    void vf_18(Unk_BitStream* bs) override;
    void vf_20(Unk_NetEventConnection* conn) override;
    U8 payload[0xc];
};
static_assert(sizeof(NetEventSyncScriptMinRespawnWaitTimes) == 0x20, "event allocation");

#endif
