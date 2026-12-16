#pragma once
#include "unk/player-script-funcs.h"
#include "unk/game-weapon.h"

bool sub_04a5350(I32);
void sub_06517a0();
extern U8 g_15f7698;

void sub_0479060(float);
class Unk_PlayerDismemberment;
struct Unk_DismembermentHit;
bool sub_01ad890(Unk_PlayerDismemberment*, const Unk_DismembermentHit*);
bool sub_01ad8d0(Unk_PlayerDismemberment*, const Unk_DismembermentHit*);

int sub_08147e0(int);   // full 32-bit result (net-script.h) [V 0x3d2340, 0x3d4f05]
// [V] 0x52385a consumes AL. TU 818's older void declaration needs reconciliation.
bool sub_07e29d0(NdGameObject*, U32);
void sub_05e2ff0(void*);
extern void* const g_14b3110[];
void sub_003d290(Unk_NetAttack*, NdGameObject*);
