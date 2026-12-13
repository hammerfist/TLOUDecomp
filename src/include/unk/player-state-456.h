// TU 456, Player state registration and move controller.
#pragma once
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/gamelib-player.h"
#include "unk/corelib-memory.h"
void* operator new(size_t,void*);
extern void *vt_014b49e0[],*vt_014b4a60[],*vt_014e3a80[];
MoveActionController* sub_04399a0();
bool sub_0439a60(Character*);
bool sub_0439a50(Process*);
void sub_0a7d4a0(void*) __asm__("_ZN19Unk_ProcessStateObjD2Ev");
// game-player.h leaves these as void. Preserve the observed integer returns
// without changing that header or the declarations of existing derived states.
bool sub_0439c60(Unk_PlayerStateBase*) __asm__("_ZN19Unk_PlayerStateBase5vf_70Ev");
bool sub_0439c70(Unk_PlayerStateBase*) __asm__("_ZN19Unk_PlayerStateBase5vf_78Ev");
bool sub_0439c80(Unk_PlayerStateBase*) __asm__("_ZN19Unk_PlayerStateBase5vf_80Ev");
