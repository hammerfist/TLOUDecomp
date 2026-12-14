#pragma once
#include "unk/spline.h"
#include "unk/level.h"
#include "unk/game-interactable.h"
void sub_02ce1f0(CarryObject*,Unk_Vec4*,Unk_Vec4*);
// spline.h omits the normalized parameter in xmm0. See the save at 0x786e3a,
// endpoint calls at 0x475d87 and 0x475db0, and closest parameter at 0x475d2c.
Unk_CatmullRomParam balanceParam(const Unk_CatmullRom*,float) __asm__("_Z11sub_0786e20PK14Unk_CatmullRomf");
