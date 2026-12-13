// Game backpack attachment and animation (TU 678). NOT an original header.
// Owner gp10. [V] addresses and calls, [I] unrecovered callee types.
#pragma once
#include "unk/game-weapon-pickups.h"
#include "unk/multi-attachable.h"
#include "unk/game-ai.h"
#include "unk/camera.h"

extern Unk_StateRecord g_160fd88;
extern Unk_TypeRecord g_160fda8;
extern U32 g_160fd80;
extern U8 g_15eed78[];

void* sub_07e05f0(Process*);
void* sub_07dea90(Process*);
bool sub_049e590(Process*);
bool sub_0c6e5d0(const Unk_Vec4&);
bool sub_0ad0150(struct IDrawControl*, I32);
Locator sub_09f6bc0(const Unk_AnimDataSub28*, U32);  // [V] sret 0x9f6bc0
// [V] 0x6ae475 passes a resolved holder in RDX, 0x3803a9 forwards all 64 bits.
void sub_0380350(void*, Process*, Process*);
