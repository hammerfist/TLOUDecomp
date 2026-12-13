// TU 584, script callbacks. Reconstruction by player9.
// Not an original header. [I] Types from the call sites in TU 584.
#pragma once
#include "unk/player-script-funcs.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/game-net.h"
#include "unk/anim-layer.h"
#include "unk/ndlib-io.h"
#include "unk/camera.h"
#include "unk/ndphys.h"

Character* sub_00431f0(ScriptArgIterator*, int, int, bool);
void sub_05e1970();
void sub_0c84610(U32);
void sub_0c84640(const char*, ...);
void sub_0bcbaa0(float*, const float*);
Unk_AiEntity* sub_00bab90(Character*, Unk_ProcessHandle);
bool sub_05d4840(Process*, Character*);
void sub_0514c30(Character*, void*, float, float, float);
bool sub_0388f20(Unk_NetPlayerTracker*);

bool sub_0bebb00(const Unk_TypeRecord*, U32);
Character* sub_0139a00(Process*);
bool sub_0136c90(Character*);
bool sub_009f640(Character*);

void* sub_05e3fa0();
bool sub_05ae050(Process*);
void* operator new(size_t, void*);
