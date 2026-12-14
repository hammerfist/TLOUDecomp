// TU 14 dependencies, pending6. Filter coefficients from reads at 0x1d1ac.
#pragma once
#include "unk/sfx-process.h"
struct Unk_Mix14 {U32 type;float coeff[9],gain;};
extern Unk_Mix14 g_15184d0;
extern U8 g_15666db,g_16006c0[];
extern float g_15666dc;
void sub_064a660();
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
float sub_0722820(Unk_1622210*,const char*);
void sub_0723a60(Unk_1622210*,U8,U32,U32,float,float,float);
void sub_0723b10(Unk_1622210*,U8,float);
void sub_0723a30(Unk_1622210*,bool,const void*);
