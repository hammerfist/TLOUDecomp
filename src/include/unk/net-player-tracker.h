// Network player tracker (t1ps4/src/game/net, TU 397). NOT an original header.
// net6. [V] Field offsets from loads and stores. [I] Roles and external types.
#pragma once
#include "unk/game-net.h"
#include "unk/bound-frame.h"
#include "unk/startup.h"

class Character;
using Unk_Tracker = Unk_NetPlayerTracker;
struct Unk_NetDamageHistory {
    U8 sequence;
    struct Record { U8 sequence; I32 amount; float time; I32 slot; } list[8];
};
static_assert(sizeof(Unk_NetDamageHistory)==0x84, "damage history");
struct Unk_NetFactor { float peak, current, limit; };
extern U8 g_1598b2d[], g_15989c0[];
const void* LookupPointerOrDefault(U32,const void*);
const void* LookupPointer(U32);
void sub_06503d0(void*);
void sub_0becb40(void**,void*);
bool sub_0403710(void*);
U32 sub_0403780(void*,I32);
bool sub_03f6e60(void*);

#include "unk/msg.h"
#include "unk/assert.h"
extern Unk_ProcessHandle g_164a9c8;
void sub_03fcbb0(I32*,void*,I32);
void sub_0434850(Unk_Tracker*,bool,const I32*);
I32 sub_03fcae0(void*,I32);
void* sub_03f2950(void*);
void sub_037e660(void*,Unk_Tracker*);
void sub_037e670(void*,I32,Unk_Tracker*);
Unk_Vec4 sub_03880f0(Unk_Tracker*);
bool sub_07c0330(Character*);
bool IsRagdollPhysicalized(Character*);
extern bool g_159a0b0;
struct Unk_DcMap;
const void* LookupPointerInModule(U32,U32);
uint64_t sub_0bc4820(const Unk_DcMap*,U32);
#include "unk/anim-layer.h"
#include <stdio.h>
extern U8 g_1598b30[],g_15995f0[],g_1598a90[];
extern I32 g_15989b0,g_15989b4,g_15989b8,g_15989bc;
extern char g_1598a10[];
void sub_0650350(void*);
void* sub_07e05f0(Process*);
bool sub_0a053b0(void*,void*,U32);
void sub_07b8330(void*,U32,U32,BoundFrame*,I32,Process*);
void* sub_07dcc00(Process*);
I16 sub_09c78a0(void*,StringId32);
const Locator* sub_09f6a80(void*,I32) __asm__("_Z11sub_09f6a80PK17Unk_AnimDataSub28j");
const void* sub_0bc4d50(U32,U32,const void*);
U32 sub_0402c90(void*,I32,I32,I32);
struct Unk_NetSelectionTable {
    I32 count;
    struct Row { const U8* data; I32 count; }* rows;
};
struct Unk_NetLoadoutItem { I32 slot; U32 id; I32 index; };
struct Unk_NetLoadoutRow { I32 id,count; Unk_NetLoadoutItem* entries; };
Unk_NetLoadoutItem* sub_038acf0(void*,I32);
inline void* operator new(size_t,void* p) noexcept { return p; }
extern void* vt_14aff90[];
struct Unk_CastJob;
void sub_0935bc0(Unk_CastJob*);
#include "unk/level.h"
extern U8 g_1598b2a[];
Level* sub_03fd830(void*);
U32 sub_03f4ce0(void*,Unk_Tracker*,bool);
bool sub_0bebb00(const void*,U32);
void sub_091dd60(void*,U32);
U32 sub_0907650(const RigidBody*);
bool sub_0908d70(RigidBody*,U32);
bool sub_03835e0(Unk_Tracker*,U32);
U32 GetInGameStoreBoosterId(void*,U32,I32,I32);
U32 sub_06c3fc0(U32);
I32 sub_045a070(U32);
void SetUpgradeState(void*,U32,U8*);
void sub_0402b90(void*,U32);
void sub_04ac3b0(U32,void*,void*,bool);
I32 sub_0403760(void*,U32);
void sub_04379a0(U32,int16_t,int8_t,U32);
void sub_02d82f0(bool);
#include "unk/game-object.h"
#include "unk/camera.h"
extern "C" float fmodf(float,float);
Character* sub_046ef40(Process*);
bool sub_054f350(U32,I32,I32,U32,I32*,I32*);
void sub_03f8a80(void*);
void sub_0bca190(float*,const float*,U32,void*,float);
void sub_0bccc20(bool);
extern float g_1a89180;
extern U8 g_1588a50[],g_1a85e50[];
extern float g_1526220;
extern void* g_1520380[];
bool sub_03919c0(void*,BoundFrame*,float*);
bool sub_0391d60(void*,U8*,U32*,U32*,U32*,U32*);
void sub_0610e20(void*,U32,float,float,float);
void sub_0af4740(void*,U32);
void sub_0bca690(U32,float*,const float*,U32,const I32*,float);
#include "unk/game-ai.h"
#include "unk/state-script.h"
void SendNetEventSetPlayerExposed(Unk_Tracker*,bool,const Unk_ProcessFrames*);
extern U8 g_15eed78[];
extern U8* const g_1512a10;
extern I32 g_151b7ec[];
void sub_06126a0(void*);
RigidBody* sub_07e54d0(NdGameObject*);
void* sub_03f2a10(void*,void*);
struct Unk_PlayerNetAppearance;
Character* NetSpawnPlayer(I32,U32,const Locator*,const Locator*,I32,I32,I32,const Unk_PlayerNetAppearance*,U64,const void*);
U8 sub_0062b00(U32);
void sub_04b0b80(Process*);
void sub_03ec930(void*,Unk_Tracker*);
void sub_0736d10(I32);
U32 sub_0be8750(U32,I32,bool);
void sub_04f5690(void*,U32,const void*,U32,U64,U64);
#include "unk/text.h"
#include "unk/render.h"
extern U8 g_1565d90[];
extern ConversationHandle g_16207d0;
struct FactDictionary;
void sub_00172b0(void*,U32,const Process*,const Process*,const FactDictionary*,const ConversationHandle*,void*);
void* sub_06a1f70(Process*);
bool sub_0612d50(struct Unk_GameHud*,I32,void*,void*,I32,const I32*);
#include "unk/ndphys.h"
I32 sub_0390960(void*,float);
void sub_046e830(Character*,I32);
U32 GetProjectileLimitCount();
struct ProjectileProcess;
ProjectileProcess* GetLimitedProjectile(U32);
const void* sub_0677350(ProjectileProcess*);
#include <stdlib.h>
I32* sub_03eede0(I32*);
I32 sub_03edb60(void*);
void sub_03a5e30(void*);
struct Unk_Joypad;
bool sub_0a44b40(Unk_Joypad*,U32,bool);
void sub_054f2c0(void*);
struct Unk_InvSelection;
struct Unk_InvWeaponSlotInfo;
struct Unk_InvHudPages;
struct Unk_InvPurchase;
void sub_045ae10(Unk_InvHudPages*,const Unk_InvSelection*,const Unk_InvWeaponSlotInfo*);
void sub_045ab00(U32,Unk_Joypad*,Unk_InvSelection*,const Unk_InvWeaponSlotInfo*,Unk_InvPurchase*);
bool sub_0a750e0(const I32*);
void sub_0a75080(I32*,float);
float sub_09a3670();
void sub_04343a0(Unk_Tracker*,const BoundFrame*);
float sub_0bed080(const BoxedValue*,float);
bool sub_0becf20(const BoxedValue*,bool);
void sub_03ee520(void*,U32,Unk_Tracker*);
struct Unk_TrackerLoads { const char* names[128]; I32 count; U32 pad; U64 extra[2]; };
void sub_0793270(Unk_LoadRegistry*,Unk_TrackerLoads*,I32);
