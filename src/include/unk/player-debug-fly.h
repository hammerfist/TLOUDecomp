// TU 511. Player / DebugFly registered at 0x4e9ff0.
#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/gamelib-player.h"
#include "unk/camera.h"

extern Unk_StateRecord g_15eec48;
extern U8 g_15dee08[];
bool sub_04e96f0(Process*);
void* operator new(size_t);
void* operator new(size_t, void*);
void sub_0498530(void*, uint32_t, float, float, const BoundFrame*, int);
Clock* sub_0a74fc0();
void sub_0a7a870(Unk_ProcessMgr*, U32);
bool sub_07bd8a0();
