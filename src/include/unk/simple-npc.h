#pragma once
#include "unk/simple-steering.h"
#include "unk/level.h"
#include "unk/script.h"

extern U8 g_16155a0[],g_1512b50[];
extern U8 g_1520548[]; // [V] target of the relative relocation at 0x1512b50
extern U32 g_15204e0;
extern Unk_StateRecord g_15757f0;
extern void* vt_14808b0[],*vt_1480f58[];
extern I32 g_1519ac8;
void sub_06df7b0(void*,Character*,U32);
void sub_00e6bf0(void*,const Unk_Vec4*,float);
float sub_0104b10();
void sub_00ed460(Character*);
I32 sub_00f03f0(Character*,void*);
void sub_00f2790(Character*);
void sub_00f2fa0(Character*);
void sub_0bca4f0(U32,I32*,const I32*,U32,const I32*,float);
void sub_0bcb9e0(I32*,const I32*);
U8 sub_0062a70();
I32 propIndex115(const void*,U32) asm("_ZNK15Unk_PropControl11sub_07a96d0Ej");
Process* propAt115(const void*,I32) asm("_ZNK15Unk_PropControl11sub_07a9990Ei");
void closeProps115(void*) asm("_ZN15Unk_PropControl11sub_07a8c90Ev");
namespace Simple115 {
using namespace Steering118;
inline Clock* clock(void* p){return at<Clock*>(p,0xb0);}
inline I32 frame(void* p){return clock(p)->m_frame;}
inline void* settings(void* p){return Unk_ScriptPointerGet(&at<Unk_ScriptPointer>(p,0x3e0));}
inline U32 flags(void* p){return at<U16>(p,0x3b8) | (U32(at<U8>(p,0x3ba))<<16);}
inline void setFlags(void* p,U32 value){at<U16>(p,0x3b8)=value;at<U8>(p,0x3ba)=value>>16;}
inline U8* command(void* p,I32 i){
    I32 index=(at<I32>(p,0x430)+i)%at<I32>(p,0x448);
    return at<U8*>(p,0x440)+0x50*index;
}
inline Unk_SplineTracker* tracker(void* p){return at<Unk_SplineTracker*>(p,0x2c0);}
inline void* moveOf(void* p){return at<void*>(p,0x6f0);}
inline Unk_ScriptPointer& ref(void* p){return at<Unk_ScriptPointer>(p,0);}
}

U32 sub_09f8fa0(void*,U32);

#include "unk/gamelib-script.h"
#include "unk/msg.h"
const char* sub_0108ce0(U32);
const char* sub_00fd170(U32);
bool sub_001b080(StringIdSelection*,Unk_ProcessHandleRec*,U32);
void sub_00e7e20(void*,I32,I32,I32);
Character* sub_00fd3e0(void*,Character*,float);

U32 sub_00e6020(void*);
void sub_00e5980(void*,U32,float);
Process* sub_00ff570(void*);
void sub_00e5e40(void*,U32,bool);
void sub_00e61d0(void*,float);
U32 sub_0bee150(U32);
void sub_00fd390(void*,void*,U8,const Unk_Vec4*,float);
U8 sub_0062b70(U32);
bool append115(Process*,U64) asm("_ZN14DynamicIdGroup11sub_07b3800Em");
struct Unk_IdList;
StringId32 sub_07b60f0();
Process* sub_07b3f80(StringId32,Unk_IdList*);

#include "unk/game-weapon.h"
struct Unk_1495080;
struct Unk_DmSet;
struct Composite939;
void sub_01bdff0(Unk_1495080*,void*,I32,bool);
void sub_01ac740(const Unk_DmSet*,void*);
void* sub_01b0e70(Unk_ScriptPointer*);
void sub_00e9880(void*,const Unk_Vec4*);
void sub_0a07670(void*,Character*);
void sub_09f8b50(void*,U32,const Unk_AnimStateLayerParams*);
void sub_09f8a20(void*,U32,U32,U32,U32);
void sub_09f8ea0(void*,U32,U32,U32);
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);
extern Unk_SsManager g_1642b90;
bool sub_091c500(Composite939*,U32);
void initProps115(void*) asm("_ZN11Unk_1495080C1Ev");
void loadProps115(void*,const void*) asm("_ZN15Unk_PropControl11sub_07a8100EPKv");
void dropProp115(void*,Process*) asm("_ZN15Unk_PropControl11sub_07aa040EP7Process");
I32 giveProp115(void*,Process*,U32) asm("_ZN15Unk_PropControl8GivePropEP7Processj");

AnimLayer* sub_09fa580(void*,U32,void*);
void sub_07deaa0(NdGameObject*,const Unk_Vec4*);

#include "unk/facts.h"
void sub_09f6c30(Unk_AnimDataSub28*,U32,const Locator*);
void sub_07e83f0(void*,U8*,const Locator*);
void sub_07e94c0(U8*);
void sub_09206a0(Composite939*);
void UpdateCloth(Composite939*);
extern U8 g_1575574[];

#include "unk/render.h"
void relocateProps115(void*,intptr_t,uintptr_t,uintptr_t) asm("_ZN15Unk_PropControl11sub_07a8670Elmm");
U32 sub_00fd190(void*,Character*,float,float);
bool sub_00fd2f0(void*,Character*,U32,float,float);
void sub_00f39a0(Character*);
void sub_00f3ca0(Character*);
bool sub_00f3f50(Character*,bool);
void sub_00f4750(Character*);
void sub_00f4950(Character*);
struct IDrawControl;
void sub_0ad0180(IDrawControl*);
void sub_0ad0260(IDrawControl*);


struct Unk_NdPlayerCollision;
Character* GetPlayer(I32);
bool sub_04aefd0(Character*);
bool sub_07f9950(const Unk_NdPlayerCollision*);
Unk_Vec4 sub_07fce40(Unk_NdPlayerCollision*,const Unk_Vec4*,const Unk_Vec4*,bool,bool,Process*,bool);
void sub_00e72f0(void*,I32);
void sub_00e7f00(void*,bool);
extern U8 g_15207a0[];

void source115(Unk_Ray*,const Unk_Vec4&) asm("_ZN7Unk_Ray14SetSourcePosWsERK8Unk_Vec4");
void dest115(Unk_Ray*,const Unk_Vec4&) asm("_ZN7Unk_Ray12SetDestPosWsERK8Unk_Vec4");

bool sub_00fd670(void*,const Unk_Vec4*);
void sub_07e99a0(U8*);
void sub_00f4dc0(Character*);
RigidBody* hitBody115(const Unk_Ray*) asm("_ZNK7Unk_Ray10GetHitBodyEv");
void sub_0a6dec0(RigidBodyHandle*,const RigidBody*);
void sub_076ea40(Unk_SsAction*,Unk_ProcessHandleRec*,U32,U32);
extern float g_1121254;
extern U32 g_1575678;  // +0x1575678 [V] dword store in sub_00fb5d0
extern U8 g_1575680[];
void initPad115(void*) asm("_ZN16Unk_PlayerJoypadC1Ev");
extern Unk_ScriptNativeRecord g_1575818[];

void base115(void*) asm("_ZN12NdGameObjectC1Ev");
void sub_00ff640(void*);
Locator sub_00e8d90(void*,bool);
void sub_0101b80(Process*);
void sub_01020d0(Process*);
void sub_01020f0(Process*,void*);
void sub_0102b20(Process*,void*);
void sub_0103d10(Process*,void*);

void sub_07e27c0(NdGameObject*,bool);
void sub_091dc40(Composite939*,U32);
void sub_091dd60(void*,U32);
void sub_091e040(Composite939*,U32);
void sub_091e0a0(Composite939*,U64);
void sub_091e0f0(Composite939*,bool);
void sub_0921780(Composite939*,bool);
void sub_0921840(Composite939*,bool);
void sub_0921890(Composite939*,float);
U32 sub_0907650(const RigidBody*);
void sub_0909670(RigidBody*,U32);
void sub_0909800(RigidBody*,U64);
float sub_00c3ae0(float);

struct Unk_PlatformControl;
bool sub_08a1cd0(const Unk_PlatformControl*);
Process* sub_0a6c2d0(const RigidBody*);

#include "unk/game-net.h"
void sub_00ff410(void*,const Unk_Vec4*,U32,float,float);
void sub_00ff4f0(void*,U32,U32,float,float);
float sub_00e6240(void*,U32,float*);
extern void* vt_1481038[];
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
extern U8 g_15e1f70[];

bool sub_0ad0340(const IDrawControl*);
Unk_Vec4 sub_0924c90(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,Unk_Vec4*,Unk_Vec4*);
void sub_00fd340(void*,void*,Character*,const Unk_Vec4*,float);

I32 propNamed115(void*,U32) asm("_ZN15Unk_PropControl11sub_07a9710Ej");

void sub_07612c0(Unk_Event*,Unk_SsAnimateController*);

Unk_Vec4 sub_0c73ab0(const Unk_Vec4&,U32);

#include "unk/simple-vox.h"
struct Unk_07fde00;
struct HugGroundController;
struct ResolvedLook;
void sub_07fde00(Unk_07fde00*,U32,bool);
HugGroundController* CreateHugGroundController(NdGameObject*,U32);
void sub_0bee270(ResolvedLook*);
void* sub_0c81190(size_t,const Unk_AllocContext*);
void setupSpawn115(void*,void*) asm("_ZN12NpcSpawnInfo5SetupEP21Unk_SpawnInfo_14ed1f0");
void* archetype115(void*) asm("_ZN12NpcSpawnInfo11sub_01a78a0Ev");
void zone115(void*) asm("_ZN8Unk_ZoneC1Ev");
void ray115(void*) asm("_ZN15Unk_RayCaster20C1Ev");
void* blocker115(void*,Process*,I32,void*) asm("_ZN13NavBlockerMgr8AllocateEP7ProcessiPv");
bool setupProps115(void*,Process*,void*,I32) asm("_ZN15Unk_PropControl4InitEP7ProcessPK21Unk_SpawnInfo_14ed1f0i");
void syncProps115(void*) asm("_ZN15Unk_PropControl11sub_07a8840Ev");
void* sub_02794f0(Character*);
void sub_00ff3d0(void*);
I32 sub_00fd1b0(void*);
void sub_00e5410(void*,U32);
void sub_0776d40(Unk_SsManager*,const char*,...);
void sub_0a6ef30(Process*,const char*);
extern void* vt_1480fa0[];
U8 sub_0062b40();
U8 sub_0062a50();
bool sub_0062bb0(U8);

void initAnimate115(void*,Process*,U32) asm("_ZN9SsAnimateC2EP7Processj");
U32 sub_09f9160(void*,U32);
