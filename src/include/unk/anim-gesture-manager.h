// game/anim declarations. Owner pending9. INFERRED types from call sites.
#pragma once
#include "unk/anim-gesture-layers.h"
#include "unk/ndlib-io.h"
#include <string.h>
extern void* vt_149b3d8[],*vt_14eb838[];
extern U8 g_15761d0[];
void sub_0c84640(const char*,...);
void sub_0c84610(U32);
void sub_0ac55d0(Unk_WindowContext*,U32,float,float,float,float);
void sub_0badd90(Unk_WindowContext*,float,float,U32,const char*,...);
void* sub_09f9630(void*);
void* sub_07dea90(Process*);
using Lookup314=Unk_GestureDefHolder* (*)(void*,I32);
void* sub_0277eb0(I32,Lookup314);
void* sub_027ba40(I32,Lookup314);
struct Gesture325;
Gesture325* sub_027fb90();
void destroyIk314(void*) asm("_ZN16Unk_IkChainSetupD2Ev");
bool initIk314(void*,U32,void*) asm("_ZN16Unk_IkChainSetup4InitEjP12Unk_Skeleton");

class Character;
class Unk_PlayerMoveMode;
struct Unk_NavCharacter;
Character* sub_0095be0(Process*);
Character* sub_0095ba0(Process*);
Process* sub_049c950(Process*);
Process* sub_049c990(Process*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
U32 sub_08682a0(const Unk_NavCharacter*);
U32 sub_07e1a90(NdGameObject*);
void* sub_07dcc00(NdGameObject*);
const AnimLayer* sub_09fab70(const void*,U32);
const U8* sub_0472b10(void*);
U32 sub_0472ec0(void*);
bool sub_0472f10(Unk_PlayerMoveMode*);
const U8* gestureMovement(void*,U32) __asm__("_ZN18Unk_PlayerMoveMode19GetMovementSettingsEj");
bool sub_0a7f180(const Process*,StringId32);
U32 sub_0a7f240(const Process*);
