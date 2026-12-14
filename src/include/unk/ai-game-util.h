// Private views of opaque AI records for TU 119.
#pragma once
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/game-ai.h"
#include "unk/common-audio.h"
#include "unk/ndphys.h"
#include "unk/nav.h"
#include "unk/anim-layer.h"

U32 sub_0a7d650();
float sub_0c6f700();
U32 sub_0c6f800();
U64 sub_07e3dd0(NdGameObject*);
namespace AiGameUtil {
template<class T> inline T& at(void* p,int offset) {return *(T*)((U8*)p+offset);}
template<class R,class... Args> inline R slot(void* p,int offset,Args... args) {
    return ((R(*)(void*,Args...))(*(void***)p)[offset/8])(p,args...);
}
}
Process* sub_0a6f450(Process*,Process*);

#include "unk/game-interactable.h"
struct Unk_RenderCamera;
struct Unk_Vec4f;
void* sub_0aa82a0(U32);
bool sub_0aaa8a0(const Unk_RenderCamera*,const Unk_Vec4f*);
Locator sub_074a020(I32);
void sub_0becb40(void**,void*);
Process* sub_00bfa40(Character*,U32,I32,bool*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);

struct Unk_InteractNotifier;
void sub_07ad600(Unk_InteractNotifier*,Process*);
bool inZone119(const Unk_Zone*,const Unk_Vec4*,Unk_Vec4*,float)
    __asm__("_ZNK8Unk_Zone11sub_0860500EPK8Unk_Vec4PS0_f");

#include "unk/game-weapon.h"
#include "unk/game-net.h"
#include "unk/level.h"
#include "unk/startup.h"
#include <stdio.h>
const U8* sub_06c10f0(void*);
Unk_AiEntity* sub_021cab0(void*,Unk_ProcessHandle);
bool sub_037e1a0(const Unk_Vec4*,const float*);
void* sub_09f9630(void*);

#include "unk/state-script.h"
bool sub_0766040(float,SsInstance*,U32);
bool sub_0765e70(SsInstance*,U32,U32);
extern U8 g_156feb0[];
bool sub_0867170(Unk_NavCharacter*);
U32 sub_086b7c0(const Character*);

#include "unk/ai-controller.h"
#include <string.h>
bool sub_089ffa0(Unk_NavControl*,const Locator&,Process*,const Unk_Vec4&,
                 const Unk_Vec4&,Unk_NavId,Unk_NavId,Unk_PathFindResults*);
bool sub_06e0150(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
