// game/anim declarations. Owner pending9. INFERRED types from call sites.
#pragma once
#include "unk/anim-gesture-layers.h"
#include <string.h>
extern void* vt_149b4f0[];
extern U8 g_15761d0[],g_15dee08[];
struct Cache315;
struct Pair315 { float x,y; };
struct Option315 { Pair315 value; bool valid; };
struct Vector315 { Unk_Vec4 value; bool valid; };
void sub_027b5d0(Cache315*);
void sub_027b680(Cache315*,Unk_AnimStateLayer*);
bool sub_027b760(Cache315*,U32,U32);
bool sub_027b860(Cache315*,U32,const Pair315&);
bool sub_027b8c0(Cache315*,U32,const Unk_Vec4&);
U32 sub_027b920(Cache315*,U32);
Option315 sub_027b970(Cache315*,U32);
Vector315* sub_027b9d0(Vector315*,Cache315*,U32);
void sub_027d690(void*,Process*);
void sub_027e8c0(void*,const Unk_Vec2&);
void sub_027e8f0(void*);
bool sub_027e940(NdGameObject*,const Unk_GestureDef*,const Unk_Vec4&);
Unk_Vec2 sub_0277b30(const Bounds312&,const Unk_Vec2&,const Unk_Vec2&);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
