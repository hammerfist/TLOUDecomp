#pragma once
#include "unk/ai-coordinator.h"
#include "unk/game-interactable.h"

struct Unk_Npc;
struct Unk_PolyHistory;

void sub_004a380(Unk_1569520*,U32);
void sub_00bc1a0(Unk_Npc*);
void sub_009f080(Character*,void*);
void sub_00a1c20(Unk_Npc*,void*,Unk_ProcessHandleRec*,U32,bool);
float sub_00a1200(Unk_Npc*,U32);
void* sub_00ac0e0(Process*);
bool sub_01abba0(Unk_PolyHistory*,const Unk_NavPoly*);
bool sub_01073e0(Process*,U32,float,float);
U8 sub_0062a90();
bool sub_00a0880(Character*);
extern U8 g_15790c8;
namespace Infected165 {
using V=Unk_Vec4;
using Vec=__m128;
template<class T> inline T& at(const void* p,int offset){return *(T*)((U8*)p+offset);}
template<class R,class... A> inline R slot(void* p,int offset,A... args){
    return ((R(*)(void*,A...))at<void**>(p,0)[offset/8])(p,args...);
}
inline I32 tick(void* p){return at<Clock*>(p,0xb0)->m_frame;}
inline const Unk_InfectedParams* params(void* p){return sub_0133640((Character*)p);}
constexpr I32 none=-1073741824;
inline Unk_AnimOverlays* overlays(void* n){return at<Unk_AnimOverlays*>(sub_07dcc00((NdGameObject*)n),0x48);}
inline U32 setId(void* n,const char* layer,const char* mode){return sub_0108c90(slot<const char*>(n,0xa80),layer,mode);}
}

bool sub_00a11b0(Character*);
bool sub_00a0ca0(Character*);
Unk_AiEntity* sub_00bab90(Character*,Unk_ProcessHandle);
I32 sub_020fb20(Unk_AiEntity*,const Unk_Vec4*);
float sub_0104ae0(float,float);
void* sub_0190750(const void*,U32) asm("_ZNK24Unk_AnimationControllers19GetScriptControllerEj");
struct Unk_05afd30;
struct Unk_05b12c0 { float distance; U32 valid; };
Unk_05b12c0 sub_05b12c0(Unk_05afd30*,Process*);
bool sub_07c0330(Character*);
U32 sub_0c6f800();

bool sub_0872970(const Unk_NavCharacter*);
#include "unk/msg.h"

#include "unk/dismemberment.h"
struct Unk_NetArmorDef;
struct Unk_NetAttack;
bool sub_003b240(const Unk_NetArmorDef*,U32);
void OnPiecewiseHealthDepleted(Character*,const Unk_NetAttack*,I32,bool);
void sub_01aba20(Unk_PolyHistory*);
Unk_NavPoly* sub_01abc40(Unk_PolyHistory*,const Unk_Vec4*,const Unk_NavControl*,float,float);
void sub_021e600(void*,AiThreatGroup*);
void sub_021eef0(void*,AiThreatGroup*);
bool sub_0136530(Unk_Npc*,void*);
bool sub_0136980(Unk_Npc*,void*);

#include "unk/cylinder.h"
bool sub_0c6f100(const Unk_Cylinder&,const Unk_Vec4&);
bool sub_0137410(Unk_Npc*,const Unk_Vec4*);

bool sub_01d1560(Character*,const Unk_Vec4*,StringId32,I32,float);
bool inZone119(const Unk_Zone*,const Unk_Vec4*,Unk_Vec4*,float)
    __asm__("_ZNK8Unk_Zone11sub_0860500EPK8Unk_Vec4PS0_f");
bool sub_004ace0(const Unk_Vec4*);
bool sub_07e4080(Process*,int,int,float);
const Locator* sub_09f6a80(void*,I32) __asm__("_Z11sub_09f6a80PK17Unk_AnimDataSub28j");
void* sub_09f88d0(void*);

I32 sub_00cb010(Unk_NpcManager*,Character*);
Unk_ProcessHandle sub_00d1380(Unk_NpcManager*,U32);

#include "unk/ndphys.h"
struct Unk_ArmorDamageList;
void sub_00a86c0(Unk_Npc*,Unk_Event*);
void sub_00a1e40(Character*,Unk_NetAttack*,Unk_ArmorDamageList*);
void OnKilledByPlayer(Character*,const Unk_NetAttack*);
void sub_00acb00(Character*,void*);
U32 sub_0a0c2a0(const void*);
U32 sub_09d4640(const void*);
const void* sub_0a0c330(const void*,U32);
extern U8 g_1565d90[];
extern ConversationHandle g_16207d0;
void sub_0017270(void*,U32,const U8*,const FactDictionary*,const ConversationHandle*,void*);
void addQuad165(void*,const Unk_Vec4*) __asm__("_ZN14Unk_CanvassMap11sub_01be6b0EPK8Unk_Vec4");

#include "unk/game-net.h"
