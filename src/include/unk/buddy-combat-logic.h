// TU 218 private dependency declarations (pending2).
// The opaque handles, event parameters and generic pointer types are inferred.
#pragma once
#include "unk/ai-anim-controllers.h"
#include "unk/startup.h"
#include "unk/game-interactable.h"
#include "unk/behavior.h"
#include <string.h>
const U8* sub_05d4110(Process*);
Character* sub_05d51e0(void*);
I32 sub_04f4bd0(void*,I32,U32,I32);
extern U8 g_15eed78[];
void sub_0072af0(Unk_15198f8*);
void sub_0072b90(Unk_15198f8*);
void sub_0072cd0(Unk_15198f8*);
void sub_0072d00(Unk_15198f8*);
U32 sub_0bee150(U32);
U64 sub_07e3dd0(NdGameObject*);
bool sub_0106c50(Character*,I32);
#include "unk/ai-coordinator.h"
#include "unk/state-script.h"
bool sub_0118050(Character*);
bool sub_0200e90(AiThreatGroup*,bool);
I32 sub_0197c20(void*);
I32 sub_01061e0(NdGameObject*);
Unk_AiEntity* sub_021cab0(void*,Unk_ProcessHandle);
#include "unk/facts.h"
extern U8 g_1565d90[];
extern ConversationHandle g_16207d0;
void sub_0016fc0(void*,U32,const FactDictionary*,const ConversationHandle*,void*);
Unk_ProcessHandle sub_04aac30(I32);
void* sub_04d6c80();
extern U8* const g_1512a18;
const U8* sub_04b4140(U8*,void*,bool);
Locator sub_074a020(I32);
bool sub_0bc8af0(I32);
bool sub_06e0150(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
#include "unk/game-net.h"
bool sub_04aad00(I32,BoundFrame*);
#include "unk/dismemberment.h"
struct ProcessRagdoll;
ProcessRagdoll* sub_0044f60(Process*);
void sub_021e610(void*,AiThreatGroup*,I32,Unk_AiFrame*,float);
struct Unk_WeaponDefEntry;
struct Unk_ItemDropEntry;
struct Unk_ItemDropList;
struct Unk_AmmoDropList;
struct Unk_InvStore;
struct Unk_InvRecipe;
struct PlayerSnapshot;
const Unk_WeaponDefEntry* sub_004cc80(U32,bool);
const Unk_ItemDropEntry* sub_004daf0(const Unk_ItemDropList*,bool);
const Unk_ItemPickupEntry* sub_004e1c0(U32,I32);
I32 sub_06850c0(const Unk_AmmoDropList*);
U32 sub_004d610();
I32 sub_0089540(const Unk_InvStore*,U32);
const Unk_InvRecipe* sub_045b580(U32);
bool sub_04d7230(const PlayerSnapshot*,U32);
const ProcessRagdoll* sub_0044fa0(const Process*);
void initBuddyGive(Unk_GiveParams*) asm("_ZN12BehaviorGive6ParamsC2Ev");
class VoxCallbackContext;
#include "unk/ailib.h"
bool sub_02009d0(AiThreatGroup*,Unk_ProcessHandle);
bool sub_00b0c10(Character*);
Process* sub_049c630(int);
Character* sub_05d51c0(void*);
bool sub_05e2ec0(void*,Process*);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_0c85090(U32,U32);
extern "C" int snprintf(char*,size_t,const char*,...);
VoxCallbackContext* buddyCallback() asm("_ZN18VoxCallbackContext5AllocEv");
U32 sub_06c0f30(const void*);
