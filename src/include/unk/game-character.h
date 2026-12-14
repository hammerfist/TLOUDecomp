// GameCharacter [N], game/ai/agent TU 104. NOT an original header. Owner pending3.
// [V] controller offsets and dispatch slots. [I] signatures, private field roles.
#pragma once
#include "unk/behavior-controller.h"
#include "unk/player-nav-actions.h"
void sub_08685c0(Character*);
Locator sub_086b930(Character*);
bool sub_06078f0(Unk_ProcessHandle,NdGameObject*,const void*);
#include "unk/ndphys.h"
#include "unk/joint-modifiers.h"
#include "unk/assert.h"
#include "unk/ailib.h"
void sub_0095410(void*, const char*, U32, U32, U32, U32, Process*, U32);
void sub_00954f0(void*);
void sub_09f8b50(void*, U32, const Unk_AnimStateLayerParams*);
void sub_09f8c60(void*, U32, U32, U32);
void sub_09f8d80(void*, U32, U32, U32);
void sub_09f8ea0(void*, U32, U32, U32);
AnimLayer* sub_09fa580(void*, U32, void*);
bool sub_06c13d0(void*);
bool sub_0c74440(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
I32 sub_008ee00(U32);

extern Unk_TypeRecord g_156f9e8, g_156fa78;
Character* sub_0092c90(Process*);
Character* sub_0092cd0(Process*);
void sub_0092d10(Character*);
void sub_0092d80(Character*);
I32 sub_0092e60(Character*,Unk_ProcessSpawnInfo*);
void sub_0092f20(Character*);
void sub_0092f50(Character*,I64,uintptr_t,uintptr_t);
void sub_0093000(Character*);
void sub_0093120(RigidBodyHandle*);
void sub_0093150(RigidBodyHandle*);
ProcessSnapshot* sub_0093240(ProcessSnapshot*);
void sub_0093280(Character*,bool);
void sub_0093380(Character*);
void sub_00933e0(Character*);
bool sub_0093490(Unk_AnimStateInstance*,Unk_AnimStateLayer*,void*);
bool sub_00934b0(Character*);
void sub_0093940(Character*,void*);
float sub_0094620(RigidBodyHandle*);
