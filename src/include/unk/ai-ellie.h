// Private declarations for TU 171.
#pragma once
#include "unk/ai-human-wet.h"
#include "unk/game-player.h"
#include "unk/game-faction.h"
#include "unk/nd-interactable.h"
#include "unk/script.h"
#include "unk/facts.h"
#include "unk/nav.h"

extern void* vt_148d740[],*vt_148e610[],*vt_148e728[],*vt_148e770[];
extern U8 g_1519c20[];
void sub_07ada70(NdInteractControl*) __asm__("_ZN17NdInteractControlC2Ev");
struct Unk_PropControl;
struct Unk_PropDef;
void sub_07a86f0(Unk_PropControl*,const Unk_PropDef*)
    __asm__("_ZN15Unk_PropControl18AddPropToSpawnListEPK11Unk_PropDef");
void sub_00c2d80(void*);
void sub_02326e0(void*,I32);
void sub_012eff0(Unk_Npc*,I64,uintptr_t,uintptr_t);
U32 sub_009e2b0(Character*,U64,const void*);
void sub_0becb40(void**,void*);
I32 sub_0becf70(const BoxedValue*,I32);

I32 sub_009ba10(Character*);
bool sub_009bae0(Character*);
Unk_TaskNode* sub_0835010(void*,U32);
bool sub_0837ad0(Unk_TaskNode*);

#include <stdio.h>
U32 sub_0c6f800();
void sub_00969a0(void*);

bool sub_00c3870(Character*);
struct Composite939;
struct Rag962;
struct Body962;
class RigidBody;
U32 sub_091e340(const Composite939*,U32);
void sub_0940550(Rag962*,Body962*);
void sub_0940810(Rag962*,bool);
void sub_0940a60(Rag962*,const RigidBody*);
void sub_0940f60(Rag962*,bool);
void sub_09429d0(Rag962*,U32,float);
void sub_0945680(Rag962*,U32,U32);
void sub_0945890(Rag962*);
U32 sub_08d2850(void*);
void sub_08d4b90(void*,U32);
void sub_08da760(void*,U32);   // 0x8da760 the byte is zero-extended in the callee [V 0x8da771]
